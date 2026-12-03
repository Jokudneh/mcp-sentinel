// Copyright (c) 2026 ath engine team
using AthBuildTool;

public class RHI : ModuleRules
{
	public RHI(ReadOnlyTargetRules Target) : base(Target)
	{
		CppStandard = CppStandardVersion.Cpp20;
		PublicIncludePaths.Add(ModuleDirectory + "/Public");
		PrivateIncludePaths.Add(ModuleDirectory + "/Private");
		PublicDependencyModuleNames.AddRange(new string[] { "Core", "CoreUObject", "TraceLog" });
		PublicDefinitions.Add("ATH_RHI_MAX_FRAMES_IN_FLIGHT=3");
		if (Target.Platform == UnrealTargetPlatform.Linux)
		{
			PublicDefinitions.Add("ATH_RHI_VULKAN=1");
			PublicSystemLibraries.Add("vulkan");
		}
		else
		{
			PublicDefinitions.Add("ATH_RHI_VULKAN=0");
		}
	}
}
