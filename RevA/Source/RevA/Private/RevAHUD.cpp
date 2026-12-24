#include "RevAHUD.h"

#include "RevACharacter.h"
#include "RevAEquipment.h"
#include "RevAPickup.h"
#include "RevASimulationSubsystem.h"
#include "Engine/Canvas.h"
#include "Engine/Engine.h"
#include "GameFramework/Character.h"
#include "GameFramework/PlayerController.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(RevAHUD)

namespace
{
	const FLinearColor Panel(0.007f, 0.019f, 0.031f, 0.93f);
	const FLinearColor Mint(0.23f, 0.92f, 0.79f);
	const FLinearColor Amber(1.0f, 0.66f, 0.08f);
	const FLinearColor Rule(0.24f,0.41f,0.46f,0.55f);

	const TCHAR* ItemName(reva::Item Item)
	{
		switch (Item)
		{
		case reva::Item::Stone: return TEXT("Stone");
		case reva::Item::Stick: return TEXT("Sticks");
		case reva::Item::PlantFiber: return TEXT("Plant fiber");
		case reva::Item::StoneAxe: return TEXT("Stone axe");
		case reva::Item::Wood: return TEXT("Wood");
		default: return TEXT("Unknown");
		}
	}
}

void ARevAHUD::ShowGatherResult(reva::GatherResult Result, reva::Stack Stack)
{
	if (Result == reva::GatherResult::Gathered)
	{
		ShowFeedback(FString::Printf(TEXT("+%lld  %s"), Stack.quantity, ItemName(Stack.item)));
	}
	else if (Result == reva::GatherResult::RequiresAxe)
	{
		ShowFeedback(TEXT("Axe required"));
	}
	else
	{
		ShowFeedback(Result == reva::GatherResult::InventoryFull ? TEXT("Inventory full") : TEXT("Already gathered"));
	}
}

void ARevAHUD::ShowCraftResult(reva::CraftResult Result)
{
	if (Result.missing)
	{
		ShowFeedback(FString::Printf(TEXT("Missing %s"), *FString(ItemName(*Result.missing)).ToLower()));
	}
	else if (Result.status == reva::CraftStatus::Started)
	{
		FeedbackUntil = 0.0;
	}
	else
	{
		ShowFeedback(Result.status == reva::CraftStatus::InventoryFull ? TEXT("Inventory full") : TEXT("Cannot craft"));
	}
}

void ARevAHUD::ShowFeedback(const FString& Message)
{
	Feedback = Message;
	FeedbackUntil = GetWorld()->GetTimeSeconds() + 1.6;
}

void ARevAHUD::DrawItemIcon(reva::Item Item, float X, float Y, float Scale)
{
	auto Line = [&](float X1, float Y1, float X2, float Y2, FLinearColor Color, float Width = 2.0f)
	{
		DrawLine(X + X1 * Scale, Y + Y1 * Scale, X + X2 * Scale, Y + Y2 * Scale, Color, Width * Scale);
	};
	if (Item == reva::Item::Stone)
	{
		const FLinearColor Slate(0.49f, 0.67f, 0.78f);
		Line(-9, 3, -5, -5, Slate);
		Line(-5, -5, 3, -7, Slate);
		Line(3, -7, 9, 1, Slate);
		Line(9, 1, 5, 6, Slate);
		Line(5, 6, -7, 6, Slate);
		Line(-7, 6, -9, 3, Slate);
		Line(-4, -4, 1, 0, Slate, 1);
		Line(1, 0, 8, 1, Slate, 1);
	}
	else if (Item == reva::Item::Stick)
	{
		const FLinearColor Wood(0.94f, 0.49f, 0.18f);
		Line(-8, 6, 5, -8, Wood, 3);
		Line(0, -2, 0, -8, Wood);
		Line(-2, 8, 9, -4, Wood, 3);
	}
	else if (Item == reva::Item::StoneAxe)
	{
		Line(-6, 8, 1, -8, FLinearColor(0.94f,0.49f,0.18f), 3);
		Line(-3, -8, 8, -3, FLinearColor(0.49f,0.67f,0.78f), 6);
		Line(9, -6, 6, 1, FLinearColor::White);
	}
	else if (Item == reva::Item::Wood)
	{
		const FLinearColor Bark(0.84f,0.36f,0.09f);
		Line(-6, 4, 5, -6, Bark, 9);
		Line(-7, 3, -5, 5, Amber, 6);
		Line(-3, 0, 5, -7, Amber, 1);
	}
	else
	{
		const FLinearColor Leaf(0.48f, 0.87f, 0.21f);
		Line(-6, 8, 6, -5, Leaf);
		Line(-4, 5, -5, -2, Leaf);
		Line(-5, -2, 0, -7, Leaf);
		Line(0, -7, 8, -8, Leaf);
		Line(8, -8, 6, 1, Leaf);
		Line(6, 1, 1, 5, Leaf);
		Line(1, 5, -4, 5, Leaf);
	}
}

void ARevAHUD::DrawHUD()
{
	Super::DrawHUD();
	const auto* Host = GetWorld()->GetSubsystem<URevASimulationSubsystem>();
	const auto* Pawn = PlayerOwner ? Cast<ARevACharacter>(PlayerOwner->GetCharacter()) : nullptr;
	if (!Canvas || !Host || !Pawn) return;

	HudScale = FMath::Min(Canvas->SizeX / 1280.0f, Canvas->SizeY / 720.0f);
	const auto& Sim = Host->GetSimulation();
	DrawInventory(Sim, Pawn->IsRecipeOpen());
	const bool bDebug = Host->IsDebugConstruction();
	if (Pawn->GetShellPreview()) DrawBuild(Sim, *Pawn->GetShellPreview(), bDebug);
	else if (Pawn->GetEquipmentPreview()) DrawEquipment(Sim, *Pawn->GetEquipmentPreview(), bDebug);
	else if (Sim.craft() || Pawn->IsRecipeOpen()) DrawRecipe(Sim, Host->GetAxeRecipe());
	const auto* Target = ARevAEquipment::FindTarget(*Pawn);
	if (Target && (!Pawn->GetEquipmentPreview() || !Pawn->GetEquipmentPreview()->Moving))
	{
		const float Center = Canvas->SizeX/2.0f;
		const float Y = Canvas->SizeY-44*HudScale;
		DrawRect(Panel,Center-145*HudScale,Y-25*HudScale,290*HudScale,50*HudScale);
		Label(FString::Printf(TEXT("%s #%llu"),UTF8_TO_TCHAR(reva::equipmentSpec(Target->GetUnit().plan.kind)->name),Target->GetEquipmentId()),Center,Y-10*HudScale,Mint,1.0f,0.5f);
		Label(TEXT("M  Move     U  Recover"),Center,Y+11*HudScale,FLinearColor::White,1.1f,0.5f);
	}
	else if (!Pawn->GetEquipmentPreview()) DrawInteraction(Sim, *Pawn);
	const float Y = Canvas->SizeY - 43*HudScale;
	DrawRect(Panel, 24*HudScale, Y-31*HudScale, 300*HudScale, 56*HudScale);
	Label(TEXT("B  Shell     N  Equipment"), 174*HudScale, Y-15*HudScale, FLinearColor::White, 1.1f, 0.5f);
#if !UE_BUILD_SHIPPING
	Label(bDebug ? TEXT("K Save   L Load   J Debug ON") : TEXT("K Save   L Load   J Debug OFF"),174*HudScale,Y+9*HudScale,bDebug?Amber:FLinearColor::White,1.05f,0.5f);
#else
	Label(TEXT("K  Save     L  Load"),174*HudScale,Y+9*HudScale,FLinearColor::White,1.05f,0.5f);
#endif
	if (bDebug)
	{
		DrawRect(Panel,Canvas->SizeX/2-130*HudScale,24*HudScale,260*HudScale,34*HudScale);
		Label(TEXT("DEBUG  ·  FREE CONSTRUCTION"),Canvas->SizeX/2,41*HudScale,Amber,1.03f,0.5f);
	}
}

void ARevAHUD::DrawBuild(const reva::Simulation& Sim, const FRevAShellPreview& Preview, bool bDebug)
{
	using reva::PlacementStatus;
	const float S = HudScale;
	const float Left = Canvas->SizeX - 330*S;
	const auto& Plan = Preview.Plan;
	const auto Cost = bDebug ? 0 : reva::shellWoodCost(Plan);
	const auto Wood = Sim.inventory().count(reva::Item::Wood);
	const bool bReady = Preview.Status == PlacementStatus::Ready;
	const FLinearColor StatusColor = bReady ? Mint : (Preview.Status == PlacementStatus::MissingWood ? Amber : FLinearColor(1,0.3f,0.25f));
	DrawRect(Panel, Left, 24*S, 306*S, 322*S);
	DrawRect(Mint, Left, 24*S, 4*S, 38*S);
	Label(TEXT("BUILDING SHELL"), Left+18*S, 43*S, Mint, 1.05f);
	DrawRect(Rule, Left+16*S, 62*S, 274*S, S);
	const auto Row = [&](const TCHAR* Button, const TCHAR* Name, int32 Value, const TCHAR* Unit, float Y)
	{
		Key(Button, Left+30*S, Y*S);
		Label(Name, Left+54*S, Y*S, FLinearColor::White, 1.1f);
		Label(FString::Printf(TEXT("%d %s"), Value, Unit), Left+288*S, Y*S, Mint, 1.2f, 1);
	};
	Row(TEXT("X"), TEXT("Width"), Plan.width/100, TEXT("m"), 87);
	Row(TEXT("Y"), TEXT("Depth"), Plan.depth/100, TEXT("m"), 121);
	Row(TEXT("H"), TEXT("Height"), Plan.height/100, TEXT("m"), 155);
	Row(TEXT("R"), TEXT("Entrance"), Plan.quarterTurns*90, TEXT("deg"), 189);
	DrawRect(Rule, Left+16*S, 210*S, 274*S, S);
	DrawItemIcon(reva::Item::Wood, Left+30*S, 232*S, S);
	Label(TEXT("Wood"), Left+54*S, 232*S, FLinearColor::White, 1.1f);
	Label(FString::Printf(TEXT("%lld / %lld"), Wood, Cost), Left+288*S, 232*S, Wood >= Cost ? Mint : Amber, 1.2f, 1);
	const TCHAR* Status = TEXT("Site obstructed or unsupported");
	if (bReady) Status = TEXT("Site clear");
	else if (Preview.Status == PlacementStatus::MissingWood) Status = TEXT("Gather more wood");
	else if (Preview.Status == PlacementStatus::InvalidPlan) Status = TEXT("Invalid dimensions");
	Label(Status, Left+18*S, 260*S, StatusColor, 1.05f);
	Key(TEXT("G"), Left+30*S, 290*S);
	Label(TEXT("Place shell"), Left+54*S, 290*S, bReady ? FLinearColor::White : StatusColor, 1.15f);
	Label(TEXT("Move and turn to position"), Left+18*S, 324*S, FLinearColor::White, 1.0f);
}

void ARevAHUD::DrawEquipment(const reva::Simulation& Sim, const FRevAEquipmentPreview& Preview, bool bDebug)
{
	using reva::EquipmentStatus;
	const float S = HudScale, Left = Canvas->SizeX-330*S;
	const auto* Spec = reva::equipmentSpec(Preview.Plan.kind);
	if (!Spec) return;
	const bool bReady = Preview.Status == EquipmentStatus::Ready;
	const FLinearColor Color = bReady ? Mint : (Preview.Status == EquipmentStatus::MissingWood ? Amber : FLinearColor(1,0.3f,0.25f));
	const auto Cost = bDebug || Preview.Moving ? 0 : Spec->woodCost;
	DrawRect(Panel,Left,24*S,306*S,332*S);
	DrawRect(Mint,Left,24*S,4*S,38*S);
	Label(Preview.Moving ? TEXT("MOVE EQUIPMENT") : TEXT("INSTALL EQUIPMENT"),Left+18*S,43*S,Mint,1.05f);
	DrawRect(Rule,Left+16*S,62*S,274*S,S);
	if (!Preview.Moving) Key(TEXT("T"),Left+30*S,87*S);
	Label(UTF8_TO_TCHAR(Spec->name),Left+54*S,87*S,FLinearColor::White,1.3f);
	Label(FString::Printf(TEXT("%.2f × %.2f × %.2f m"),Spec->width/100.0,Spec->depth/100.0,Spec->height/100.0),Left+18*S,119*S,Mint,1.1f);
	Key(TEXT("R"),Left+30*S,150*S);
	Label(TEXT("Service face"),Left+54*S,150*S,FLinearColor::White,1.05f);
	Label(FString::Printf(TEXT("%d deg"),Preview.Plan.quarterTurns*90),Left+288*S,150*S,Mint,1.15f,1);
	Label(FString::Printf(TEXT("Shell #%llu"),Preview.Plan.building),Left+18*S,181*S,Mint,1.05f);
	Label(TEXT("Service area  ·  1 m"),Left+288*S,181*S,FLinearColor::White,1.05f,1);
	DrawRect(Rule,Left+16*S,198*S,274*S,S);
	DrawItemIcon(reva::Item::Wood,Left+30*S,219*S,S);
	Label(TEXT("Wood"),Left+54*S,219*S,FLinearColor::White,1.1f);
	Label(FString::Printf(TEXT("%lld / %lld"),Sim.inventory().count(reva::Item::Wood),Cost),Left+288*S,219*S,Mint,1.2f,1);
	const TCHAR* Status = TEXT("Footprint obstructed");
	if (bReady) Status = TEXT("Clear footprint and access");
	else if (Preview.Status == EquipmentStatus::NeedsShell) Status = TEXT("Position inside a shell");
	else if (Preview.Status == EquipmentStatus::MissingWood) Status = TEXT("Gather more wood");
	else if (Preview.Status == EquipmentStatus::AccessBlocked) Status = TEXT("Access or service area blocked");
	Label(Status,Left+18*S,248*S,Color,1.08f);
	Key(TEXT("G"),Left+30*S,280*S);
	Label(Preview.Moving?TEXT("Confirm move"):TEXT("Install unit"),Left+54*S,280*S,Color,1.15f);
	Label(TEXT("Move and turn to position · N cancel"),Left+18*S,316*S,FLinearColor::White,1.0f);
	Label(TEXT("M move nearby · U recover"),Left+18*S,340*S,FLinearColor::White,1.0f);
}

void ARevAHUD::Label(const FString& Text, float X, float Y, FLinearColor Color, float Size, float Align)
{
	UFont* Font = GEngine->GetMediumFont();
	float Width, Height;
	GetTextSize(Text, Width, Height, Font, Size * HudScale);
	DrawText(Text, Color, X - Align * Width, Y - Height * 0.5f, Font, Size * HudScale);
}

void ARevAHUD::Key(const TCHAR* Button, float X, float Y)
{
	DrawRect(Amber, X - 12*HudScale, Y - 12*HudScale, 24*HudScale, 24*HudScale);
	Label(Button, X, Y, FLinearColor::Black, 1.1f, 0.5f);
}

void ARevAHUD::DrawInventory(const reva::Simulation& Sim, bool bRecipeOpen)
{
	const float S = HudScale;
	const auto& Stock = Sim.inventory();
	const bool bHasAxe = Stock.count(reva::Item::StoneAxe) > 0;
	const bool bEquipped = Sim.axeEquipped();
	DrawRect(Panel, 24*S, 24*S, 214*S, 208*S);
	DrawRect(Mint, 24*S, 24*S, 4*S, 38*S);
	Label(TEXT("INVENTORY"), 42*S, 43*S, Mint, 1.05f);
	DrawRect(Rule, 40*S, 62*S, 182*S, S);
	float Row = 82*S;
	for (auto Item : {reva::Item::Stone, reva::Item::Stick, reva::Item::PlantFiber, reva::Item::Wood, reva::Item::StoneAxe})
	{
		DrawItemIcon(Item, 51*S, Row, S);
		const bool bHeld = Item == reva::Item::StoneAxe && bEquipped;
		Label(ItemName(Item), 73*S, Row, bHeld ? Amber : FLinearColor::White, 1.15f);
		const auto Count = Stock.count(Item);
		Label(FString::Printf(TEXT("%lld"), Count), 219*S, Row, Count ? Mint : FLinearColor::White, 1.25f, 1);
		Row += 33*S;
	}
	if (bHasAxe)
	{
		DrawRect(Panel, 24*S, Row-15*S, 214*S, 39*S);
		Key(TEXT("1"), 51*S, Row+4*S);
		Label(bEquipped ? TEXT("Stow axe") : TEXT("Equip axe"), 76*S, Row+4*S, Amber, 1.15f);
		Row += 39*S;
	}
	if (!Sim.craft())
	{
		DrawRect(Panel, 24*S, Row-15*S, 214*S, 41*S);
		Key(TEXT("C"), 51*S, Row+4*S);
		Label(bRecipeOpen ? TEXT("Close recipe") : TEXT("Crafting"), 76*S, Row+4*S, FLinearColor::White, 1.1f);
		Row += 41*S;
	}
	if (GetWorld()->GetTimeSeconds() < FeedbackUntil)
	{
		DrawRect(Panel, 24*S, Row-9*S, 214*S, 34*S);
		Label(Feedback, 41*S, Row+8*S, Mint, 1.1f);
	}
}

void ARevAHUD::DrawRecipe(const reva::Simulation& Sim, const reva::Recipe& Recipe)
{
	const float S = HudScale;
	const auto& Stock = Sim.inventory();
	const auto& Job = Sim.craft();
	const float Left = Canvas->SizeX - 330*S;
	const double Seconds = (Job ? Job->duration : Recipe.duration).count() / 1000.0;
	DrawRect(Panel, Left, 24*S, 306*S, 266*S);
	DrawRect(Mint, Left, 24*S, 4*S, 38*S);
	Label(TEXT("HAND CRAFTING"), Left+18*S, 43*S, Mint, 1.05f);
	DrawRect(Rule, Left+16*S, 62*S, 274*S, S);
	const auto Output = Job ? Job->output : Recipe.output;
	DrawItemIcon(Output.item, Left+30*S, 88*S, S*1.3f);
	Label(ItemName(Output.item), Left+53*S, 88*S, FLinearColor::White, 1.4f);
	Label(FString::Printf(TEXT("%.1f s"), Seconds), Left+288*S, 88*S, Mint, 1.15f, 1);
	Label(TEXT("MATERIALS"), Left+18*S, 121*S, Mint, 0.9f);
	Label(Job ? TEXT("RESERVED") : TEXT("HAVE / NEED"), Left+288*S, 121*S, Mint, 0.9f, 1);
	bool bReady = true;
	float Y = 148*S;
	for (const auto Input : Recipe.inputs)
	{
		const auto Available = Stock.count(Input.item);
		const bool bMissing = !Job && Available < Input.quantity;
		bReady &= !bMissing;
		DrawItemIcon(Input.item, Left+28*S, Y, S);
		Label(ItemName(Input.item), Left+51*S, Y, FLinearColor::White, 1.1f);
		const FString Amount = Job ? FString::Printf(TEXT("%lld"), Job->reserved.count(Input.item))
			: FString::Printf(TEXT("%lld / %lld"), Available, Input.quantity);
		Label(Amount, Left+288*S, Y, bMissing ? Amber : Mint, 1.1f, 1);
		Y += 29*S;
	}
	DrawRect(Rule, Left+16*S, 228*S, 274*S, S);
	if (Job)
	{
		const double Done = Job->progress.count() / 1000.0;
		Label(Job->blocked ? TEXT("Blocked") : TEXT("Crafting"), Left+18*S, 249*S, Job->blocked ? Amber : Mint, 1.1f);
		Label(FString::Printf(TEXT("%.1f / %.1f s"), Done, Seconds), Left+288*S, 249*S, FLinearColor::White, 1.1f, 1);
		DrawRect(Rule, Left+18*S, 269*S, 270*S, 6*S);
		DrawRect(Job->blocked ? Amber : Mint, Left+18*S, 269*S, 270*S*Done/Seconds, 6*S);
	}
	else if (bReady)
	{
		Key(TEXT("F"), Left+30*S, 259*S);
		Label(TEXT("Craft stone axe"), Left+54*S, 259*S, FLinearColor::White, 1.2f);
	}
	else
	{
		Label(TEXT("Gather missing materials"), Left+18*S, 259*S, Amber, 1.08f);
	}
}

void ARevAHUD::DrawInteraction(const reva::Simulation& Sim, const ARevACharacter& Pawn)
{
	const float S = HudScale;
	UFont* Font = GEngine->GetMediumFont();
	const auto& Job = Sim.craft();
	const bool bHasAxe = Sim.inventory().count(reva::Item::StoneAxe) > 0;
	const bool bEquipped = Sim.axeEquipped();
	const auto Target = ARevAPickup::FindTarget(Pawn);
	if (!Target) return;
	const bool bNear = Target->InReach();
	const FVector Point = Project(Target->Marker);
	if (Point.Z > 0)
	{
		const float X = Point.X, Y = Point.Y;
		for (const float Side : {-1.f, 1.f})
		{
			DrawLine(X, Y, X + Side*8*S, Y - 8*S, Panel, 7*S);
			DrawLine(X, Y, X + Side*8*S, Y - 8*S, bNear ? Amber : FLinearColor::White, 3*S);
		}
	}
	const float Center = Canvas->SizeX * 0.5f;
	const float Y = Canvas->SizeY - 44*S;
	const FString Name = Target->bTree ? TEXT("Tree") : ItemName(Target->Stack.item);
	const TCHAR* Button = nullptr;
	FString Prompt;
	if (!bNear)
	{
		Prompt = FString::Printf(TEXT("%s   ·   %.1f m   ·   Move closer"), *Name, Target->DistanceCm / 100.0);
	}
	else if (Target->bTree && !bEquipped)
	{
		if (bHasAxe)
		{
			Button = TEXT("1");
			Prompt = TEXT("Equip axe to harvest");
		}
		else
		{
			if (!Job && !Pawn.IsRecipeOpen()) Button = TEXT("C");
			Prompt = Job ? TEXT("Tree   ·   Waiting for axe") : TEXT("Tree   ·   Stone axe required");
		}
	}
	else
	{
		Button = TEXT("E");
		Prompt = Target->bTree ? FString::Printf(TEXT("Harvest wood  ×%lld"), Target->Stack.quantity)
			: FString::Printf(TEXT("Gather %s  ×%lld"), *Name.ToLower(), Target->Stack.quantity);
	}
	float Width, Height;
	GetTextSize(Prompt, Width, Height, Font, 1.25f*S);
	const float Half = Width * 0.5f + (Button ? 39 : 18)*S;
	DrawRect(Panel, Center - Half, Y - 25*S, 2*Half, 50*S);
	if (Button)
	{
		DrawRect(Amber, Center - Half + 10*S, Y - 15*S, 30*S, 30*S);
		Label(Button, Center - Half + 25*S, Y, FLinearColor::Black, 1.3f, 0.5f);
	}
	Label(Prompt, Center + (Button ? 18 : 0)*S, Y, FLinearColor::White, 1.25f, 0.5f);
}
