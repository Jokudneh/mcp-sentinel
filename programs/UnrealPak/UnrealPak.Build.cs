// Copyright (c) 2026 ath engine team
using AthBuildTool;

public class UnrealPak : ModuleRules
{
	public UnrealPak(ReadOnlyTargetRules Target) : base(Target)
	{
		Type = ModuleType.Program;
		CppStandard = CppStandardVersion.Cpp20;
		PublicIncludePaths.Add(ModuleDirectory + "/Public");
		PublicDependencyModuleNames.AddRange(new string[] { "Core", "PakFile" });
		PrivateDependencyModuleNames.AddRange(new string[] { "AssetRegistry", "zlib" });
		PublicDefinitions.Add(Target.Configuration == UnrealTargetConfiguration.Debug ? "ATH_PAK_VERIFY_ALL=1" : "ATH_PAK_VERIFY_ALL=0");
		PublicDefinitions.Add("ATH_PAK_BLOCK_SIZE=65536");
	}
}
