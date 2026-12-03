// Copyright (c) 2026 ath engine team
using AthBuildTool;

public class PakFile : ModuleRules
{
	public PakFile(ReadOnlyTargetRules Target) : base(Target)
	{
		CppStandard = CppStandardVersion.Cpp20;
		PublicIncludePaths.Add(ModuleDirectory + "/Public");
		PrivateIncludePaths.Add(ModuleDirectory + "/Private");
		PublicDependencyModuleNames.AddRange(new string[] { "Core" });
		PrivateDependencyModuleNames.AddRange(new string[] { "zlib" });
		PublicDefinitions.Add("ATH_PAK_VERSION=41");
		PublicDefinitions.Add("ATH_PAK_BLOCK_SIZE=65536");
		PublicDefinitions.Add("ATH_PAK_MAX_MOUNTED=64");
	}
}
