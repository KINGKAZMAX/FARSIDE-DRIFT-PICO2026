// Copyright (c) 2026 FARSIDE DRIFT / PICO Space Program 2026 Team.
// Original foundation derived with full disclosure from 《望宇逐月 Cosmic Embodiment》 (SpaceVR_ShouBing, 2025).

using System.IO;
using UnrealBuildTool;

public class FarsideDriftCore : ModuleRules
{
	public FarsideDriftCore(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

		// Standard Unreal Engine 5.5 modules safe on both Win64 and Android ARM64 Vulkan.
		// Explicitly excludes all Win64-only NVIDIA DLSS / NIS / Streamline plugins.
		PublicDependencyModuleNames.AddRange(new string[]
		{
			"Core",
			"CoreUObject",
			"Engine",
			"InputCore",
			"HeadMountedDisplay",
			"XRBase",
			"UMG",
			"Slate",
			"SlateCore",
			"Json",
			"JsonUtilities",
			"AudioMixer"
		});

		PrivateDependencyModuleNames.AddRange(new string[]
		{
			"RenderCore",
			"RHI"
		});

		// Auto-detect whether a sibling SpaceVR primary game module exists in Source/.
		// Prevents duplicate IMPLEMENT_PRIMARY_GAME_MODULE linker collisions when layered
		// onto an existing C++ SpaceVR target, while remaining standalone if FarsideDriftCore
		// is the sole C++ module in SpaceVR.uproject.
		string SourceRootDir = Path.GetFullPath(Path.Combine(ModuleDirectory, ".."));
		bool bHasSpaceVRPrimaryModule = File.Exists(Path.Combine(SourceRootDir, "SpaceVR", "SpaceVR.Build.cs"));
		PublicDefinitions.Add(bHasSpaceVRPrimaryModule
			? "FARSIDEDRIFT_IS_PRIMARY_MODULE=0"
			: "FARSIDEDRIFT_IS_PRIMARY_MODULE=1");

		if (Target.Platform == UnrealTargetPlatform.Android)
		{
			PublicDefinitions.Add("FARSIDEDRIFT_ANDROID_VULKAN=1");
		}
		else
		{
			PublicDefinitions.Add("FARSIDEDRIFT_ANDROID_VULKAN=0");
		}
	}
}
