// Copyright Epic Games, Inc. All Rights Reserved.
// Use of this file is governed by the Unreal Engine End User License Agreement in LICENSE.txt (https://www.unrealengine.com/eula), unless a custom license from Epic governs your use.

using EpicGames.Core;
using UnrealBuildTool;

public class RevA : ModuleRules
{
	public RevA(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

		PublicDependencyModuleNames.AddRange(new string[] { "Core", "CoreUObject", "Engine", "InputCore", "EnhancedInput" });

		// Compile the same C++ sources as CMake, excluding its tests and build tree.
		DirectoryReference Simulation = DirectoryReference.Combine(new DirectoryReference(ModuleDirectory), "..", "..", "..", "Simulation");
		if (!ConditionalAddModuleDirectory(DirectoryReference.Combine(Simulation, "src")))
		{
			throw new BuildException("Missing Simulation/src beside the RevA project.");
		}
		PrivateIncludePaths.Add(DirectoryReference.Combine(Simulation, "include").FullName);
	}
}
