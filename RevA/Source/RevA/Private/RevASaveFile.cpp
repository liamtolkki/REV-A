#include "RevASaveFile.h"
#include "RevAPickup.h"

#include "HAL/PlatformFileManager.h"
#include "Misc/Crc.h"
#include "Misc/Paths.h"
#include "Serialization/MemoryReader.h"
#include "Serialization/MemoryWriter.h"

namespace
{
	constexpr uint32 Magic = 0x41564552; // REVA, little endian
	constexpr uint32 Version = 3;
	constexpr int64 SaveHeaderBytes = 3 * sizeof(uint32);
	constexpr int64 MaxFileSize = 1024 * 1024;
	constexpr uint32 MaxSources = 10000;
	constexpr uint32 MaxShells = 10000;
	constexpr uint32 MaxEquipment = 10000;

	bool TransferFlag(FArchive& Ar, bool& Flag)
	{
		uint8 Value = Flag ? 1 : 0;
		Ar << Value;
		Flag = Value == 1;
		return Value <= 1 && !Ar.IsError();
	}

	bool TransferInventory(FArchive& Ar, reva::Inventory& Stock)
	{
		for (uint8 Index = 0; Index < static_cast<uint8>(reva::Item::Count); ++Index)
		{
			const auto Item = static_cast<reva::Item>(Index);
			int64 Count = Stock.count(Item);
			Ar << Count;
			if (Ar.IsLoading() && (Count < 0 || (Count > 0 && !Stock.add({Item, Count})))) return false;
		}
		return !Ar.IsError();
	}

	void TransferStack(FArchive& Ar, reva::Stack& Stack)
	{
		uint8 Item = static_cast<uint8>(Stack.item);
		int64 Quantity = Stack.quantity;
		Ar << Item << Quantity;
		Stack = {static_cast<reva::Item>(Item), Quantity};
	}

	void TransferSource(FArchive& Ar, reva::PickupId& Id, reva::Simulation::Source& Source)
	{
		uint64 Key = Id;
		int64 Initial = Source.initialQuantity;
		Ar << Key;
		TransferStack(Ar, Source.stack);
		Ar << Initial;
		if (!TransferFlag(Ar, Source.requiresAxe)) Ar.SetError();
		Id = Key;
		Source.initialQuantity = Initial;
	}

	void TransferShell(FArchive& Ar, reva::BuildingId& Id, reva::Shell& Shell)
	{
		uint64 Key = Id;
		int32 X = Shell.plan.x, Y = Shell.plan.y, W = Shell.plan.width, D = Shell.plan.depth, H = Shell.plan.height;
		uint8 Rotation = Shell.plan.quarterTurns;
		int64 Wood = Shell.woodUsed;
		Ar << Key << X << Y << W << D << H << Rotation << Wood;
		Id = Key;
		Shell = {{X, Y, W, D, H, Rotation}, Wood};
	}

	bool TransferShells(FArchive& Ar, std::map<reva::BuildingId, reva::Shell>& Shells)
	{
		if (Shells.size() > MaxShells) return false;
		uint32 Num = static_cast<uint32>(Shells.size());
		Ar << Num;
		if (Ar.IsError() || Num > MaxShells) return false;
		if (Ar.IsLoading())
		{
			for (uint32 Index = 0; Index < Num; ++Index)
			{
				reva::BuildingId Id = 0;
				reva::Shell Shell;
				TransferShell(Ar, Id, Shell);
				if (Ar.IsError() || !Shells.emplace(Id, Shell).second) return false;
			}
		}
		else
		{
			for (auto& [Key, Shell] : Shells)
			{
				auto Id = Key;
				TransferShell(Ar, Id, Shell);
			}
		}
		return !Ar.IsError();
	}

	void TransferUnit(FArchive& Ar, reva::EquipmentId& Id, reva::Equipment& Unit)
	{
		uint64 Key = Id, Building = Unit.plan.building;
		uint8 Kind = static_cast<uint8>(Unit.plan.kind), Rotation = Unit.plan.quarterTurns;
		int32 X = Unit.plan.x, Y = Unit.plan.y;
		int64 Wood = Unit.woodUsed;
		Ar << Key << Building << Kind << X << Y << Rotation << Wood;
		Id = Key;
		Unit = {{Building,static_cast<reva::EquipmentKind>(Kind),X,Y,Rotation},Wood};
	}

	bool TransferEquipment(FArchive& Ar, reva::Simulation::State& Data)
	{
		if (Data.equipment.size() > MaxEquipment) return false;
		uint64 Last = Data.lastEquipmentId;
		uint32 Num = static_cast<uint32>(Data.equipment.size());
		Ar << Last << Num;
		Data.lastEquipmentId = Last;
		if (Ar.IsError() || Num > MaxEquipment) return false;
		if (Ar.IsLoading())
		{
			for (uint32 Index = 0; Index < Num; ++Index)
			{
				reva::EquipmentId Id = 0;
				reva::Equipment Unit;
				TransferUnit(Ar, Id, Unit);
				if (Ar.IsError() || !Data.equipment.emplace(Id, Unit).second) return false;
			}
		}
		else
		{
			for (auto& [Key, Unit] : Data.equipment)
			{
				auto Id = Key;
				TransferUnit(Ar, Id, Unit);
			}
		}
		return !Ar.IsError();
	}

	bool TransferState(FArchive& Ar, reva::Simulation::State& Data, double& Fraction, uint32 Schema)
	{
		int64 Elapsed = Data.clock.elapsed().count();
		Ar << Elapsed << Fraction;
		if (!FMath::IsFinite(Fraction) || Fraction < 0 || Fraction >= 1 ||
			(Ar.IsLoading() && !Data.clock.advance(reva::Duration{Elapsed}))) return false;
		if (!TransferInventory(Ar, Data.available) || !TransferFlag(Ar, Data.axeEquipped)) return false;

		bool bCraft = Data.craft.has_value();
		if (!TransferFlag(Ar, bCraft)) return false;
		if (bCraft)
		{
			if (Ar.IsLoading()) Data.craft.emplace();
			auto& Job = *Data.craft;
			if (!TransferInventory(Ar, Job.reserved)) return false;
			TransferStack(Ar, Job.output);
			int64 Duration = Job.duration.count(), Progress = Job.progress.count();
			Ar << Duration << Progress;
			Job.duration = reva::Duration{Duration};
			Job.progress = reva::Duration{Progress};
			if (!TransferFlag(Ar, Job.blocked)) return false;
		}

		if (Data.pickups.size() > MaxSources) return false;
		uint32 Num = static_cast<uint32>(Data.pickups.size());
		Ar << Num;
		if (Ar.IsError() || Num > MaxSources) return false;
		if (Ar.IsLoading())
		{
			for (uint32 Index = 0; Index < Num; ++Index)
			{
				reva::PickupId Id = 0;
				reva::Simulation::Source Source{};
				TransferSource(Ar, Id, Source);
				if (Ar.IsError() || !Data.pickups.emplace(Id, Source).second) return false;
			}
		}
		else
		{
			for (auto& [Key, Source] : Data.pickups)
			{
				auto Id = Key;
				TransferSource(Ar, Id, Source);
			}
		}
		return !Ar.IsError() && (Schema == 1 || TransferShells(Ar, Data.shells)) &&
			(Schema < 3 || TransferEquipment(Ar, Data));
	}

	bool Encode(const FRevASimulationSnapshot& Snapshot, TArray<uint8>& Bytes)
	{
		TArray<uint8> Payload;
		auto Data = Snapshot.Core.data();
		double Fraction = Snapshot.FractionalMilliseconds;
		FMemoryWriter Writer(Payload, true);
		if (!TransferState(Writer, Data, Fraction, Version) || Payload.Num() > MaxFileSize - SaveHeaderBytes) return false;
		FMemoryWriter File(Bytes, true);
		uint32 Tag = Magic, Schema = Version, Checksum = FCrc::MemCrc32(Payload.GetData(), Payload.Num());
		File << Tag << Schema << Checksum;
		File.Serialize(Payload.GetData(), Payload.Num());
		return !File.IsError();
	}

	bool Read(const FString& Path, const reva::Simulation& Placed, FRevASimulationSnapshot& Out)
	{
		auto& Files = FPlatformFileManager::Get().GetPlatformFile();
		TUniquePtr<IFileHandle> Handle(Files.OpenRead(*Path));
		if (!Handle || Handle->Size() <= SaveHeaderBytes || Handle->Size() > MaxFileSize) return false;
		TArray<uint8> Bytes;
		Bytes.SetNumUninitialized(static_cast<int32>(Handle->Size()));
		if (!Handle->Read(Bytes.GetData(), Bytes.Num())) return false;
		FMemoryReader Reader(Bytes, true);
		uint32 Tag = 0, Schema = 0, Checksum = 0;
		Reader << Tag << Schema << Checksum;
		if (Reader.IsError() || Tag != Magic || Schema < 1 || Schema > Version ||
			Checksum != FCrc::MemCrc32(Bytes.GetData() + SaveHeaderBytes, Bytes.Num() - SaveHeaderBytes)) return false;

		reva::Simulation::State Data;
		double Fraction = 0;
		if (!TransferState(Reader, Data, Fraction, Schema) || Reader.Tell() != Reader.TotalSize()) return false;
		if (Schema < 3)
		{
			for (const auto& [Id, Shell] : Data.shells)
				if (Shell.woodUsed == 0) return false;
			// Only the known M009 fixture is new to older yard saves. Its stock begins at its source.
			const auto Current = Placed.snapshot();
			const auto& Sources = Current.data().pickups;
			const auto New = Sources.find(RevAYardSupply::Id);
			if (New != Sources.end() && New->second.stack.item == reva::Item::Wood &&
				New->second.initialQuantity == RevAYardSupply::Wood && !New->second.requiresAxe &&
				!Data.pickups.contains(RevAYardSupply::Id))
			{
				Data.pickups.emplace(RevAYardSupply::Id, reva::Simulation::Source{{reva::Item::Wood,RevAYardSupply::Wood},RevAYardSupply::Wood,false});
			}
		}
		const auto Snapshot = reva::Simulation::validateSnapshot(Data);
		if (!Snapshot || !Placed.matchesSources(*Snapshot)) return false;
		Out = {*Snapshot, Fraction};
		return true;
	}
}

ERevASaveResult RevASaveFile::Save(const FString& Path, const FRevASimulationSnapshot& Snapshot,
	TFunctionRef<bool(const FRevASimulationSnapshot&)> CheckSites)
{
	TArray<uint8> Bytes;
	if (!CheckSites(Snapshot) || !Encode(Snapshot, Bytes)) return ERevASaveResult::WriteFailed;
	auto& Files = FPlatformFileManager::Get().GetPlatformFile();
	if (!Files.CreateDirectoryTree(*FPaths::GetPath(Path))) return ERevASaveResult::WriteFailed;
	const FString Temp = Path + TEXT(".tmp");
	const FString Backup = Path + TEXT(".bak");
	{
		TUniquePtr<IFileHandle> Handle(Files.OpenWrite(*Temp));
		if (!Handle || !Handle->Write(Bytes.GetData(), Bytes.Num()) || !Handle->Flush(true))
			return ERevASaveResult::WriteFailed;
	}
	const reva::Simulation Placed(Snapshot.Core);
	FRevASimulationSnapshot Check;
	if (!Read(Temp, Placed, Check) || Check.Core != Snapshot.Core ||
		Check.FractionalMilliseconds != Snapshot.FractionalMilliseconds) return ERevASaveResult::WriteFailed;

	// Retain the last readable save even if promotion fails or the process stops mid-rotation.
	if (Files.FileExists(*Path))
	{
		if (Read(Path, Placed, Check) && CheckSites(Check))
		{
			if (Files.FileExists(*Backup) && !Files.DeleteFile(*Backup)) return ERevASaveResult::WriteFailed;
			if (!Files.MoveFile(*Backup, *Path)) return ERevASaveResult::WriteFailed;
		}
		else if (!Files.DeleteFile(*Path)) return ERevASaveResult::WriteFailed;
	}
	return Files.MoveFile(*Path, *Temp) ? ERevASaveResult::Saved : ERevASaveResult::WriteFailed;
}

ERevASaveResult RevASaveFile::Load(const FString& Path, const reva::Simulation& PlacedSources, FRevASimulationSnapshot& Out,
	TFunctionRef<bool(const FRevASimulationSnapshot&)> CheckSites)
{
	if (Read(Path, PlacedSources, Out) && CheckSites(Out)) return ERevASaveResult::Loaded;
	const FString Backup = Path + TEXT(".bak");
	if (Read(Backup, PlacedSources, Out) && CheckSites(Out)) return ERevASaveResult::Recovered;
	auto& Files = FPlatformFileManager::Get().GetPlatformFile();
	return Files.FileExists(*Path) || Files.FileExists(*Backup) ? ERevASaveResult::Invalid : ERevASaveResult::Missing;
}
