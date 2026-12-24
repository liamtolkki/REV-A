#pragma once

#include "RevASimulationSubsystem.h"

// Single-slot persistence. All operations execute synchronously on the game thread.
namespace RevASaveFile
{
	ERevASaveResult Save(const FString& Path, const FRevASimulationSnapshot& Snapshot,
		TFunctionRef<bool(const FRevASimulationSnapshot&)> CheckSites);
	ERevASaveResult Load(const FString& Path, const reva::Simulation& PlacedSources, FRevASimulationSnapshot& Out,
		TFunctionRef<bool(const FRevASimulationSnapshot&)> CheckSites);
}
