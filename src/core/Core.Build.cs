// Copyright (c) 2026 ath engine team
using AthBuildTool;

public class Core : ModuleRules
{
	public Core(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.NoPCHs;
		CppStandard = CppStandardVersion.Cpp20;
		bUseUnityBuild = true;
		PublicIncludePaths.AddRange(new string[] { ModuleDirectory + "/Public" });
		PrivateIncludePaths.AddRange(new string[] { ModuleDirectory + "/Private" });
		PublicDependencyModuleNames.AddRange(new string[] { "TraceLog" });
		PrivateDependencyModuleNames.AddRange(new string[] { "zlib" });
		PublicDefinitions.Add("ATH_CACHE_LINE=64");
		PublicDefinitions.Add("ATH_MAX_ALLOC_BYTES=0x7FFFFFFF");
		if (Target.Configuration == UnrealTargetConfiguration.Shipping)
		{
			PublicDefinitions.Add("ATH_ENABLE_ENSURE=0");
		}
		else
		{
			PublicDefinitions.Add("ATH_ENABLE_ENSURE=1");
		}
		if (Target.Platform == UnrealTargetPlatform.Win64)
		{
			PublicSystemLibraries.AddRange(new string[] { "dbghelp.lib", "winmm.lib" });
		}
	}
}
