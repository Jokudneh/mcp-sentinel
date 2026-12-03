// Copyright (c) 2026 ath engine team
using AthBuildTool;

public class Engine : ModuleRules
{
	public Engine(ReadOnlyTargetRules Target) : base(Target)
	{
		CppStandard = CppStandardVersion.Cpp20;
		bUseUnityBuild = true;
		PublicIncludePaths.Add(ModuleDirectory + "/Public");
		PrivateIncludePaths.Add(ModuleDirectory + "/Private");
		PublicDependencyModuleNames.AddRange(new string[] { "Core", "CoreUObject", "InputCore", "PhysicsCore" });
		PrivateDependencyModuleNames.AddRange(new string[] { "AssetRegistry", "PakFile", "NetCore", "TraceLog" });
		PublicDefinitions.Add("ATH_ENGINE_TICK_BUDGET_US=16666");
		PublicDefinitions.Add("ATH_MAX_ACTORS_PER_LEVEL=65536");
		PublicDefinitions.Add("ATH_MAX_STREAMING_LEVELS=64");
		if (Target.Configuration == UnrealTargetConfiguration.Shipping)
		{
			PublicDefinitions.Add("ATH_ENGINE_STATS=0");
		}
		else
		{
			PublicDefinitions.Add("ATH_ENGINE_STATS=1");
		}
	}
}
