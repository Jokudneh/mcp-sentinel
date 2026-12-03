// Copyright (c) 2026 ath engine team
using AthBuildTool;

public class AssetRegistry : ModuleRules
{
	public AssetRegistry(ReadOnlyTargetRules Target) : base(Target)
	{
		CppStandard = CppStandardVersion.Cpp20;
		PublicIncludePaths.Add(ModuleDirectory + "/Public");
		PrivateIncludePaths.Add(ModuleDirectory + "/Private");
		PublicDependencyModuleNames.AddRange(new string[] { "Core", "PakFile" });
		PublicDefinitions.Add("ATH_ASSET_REGISTRY_VERSION=7");
		PublicDefinitions.Add("ATH_ASSET_REGISTRY_MAX_ASSETS=2097152");
	}
}
