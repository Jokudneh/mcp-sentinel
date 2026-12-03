// Copyright (c) 2026 ath engine team
using AthBuildTool;

public class ShaderCache : ModuleRules
{
	public ShaderCache(ReadOnlyTargetRules Target) : base(Target)
	{
		CppStandard = CppStandardVersion.Cpp20;
		PublicIncludePaths.Add(ModuleDirectory + "/Public");
		PublicDependencyModuleNames.AddRange(new string[] { "Core", "RHI" });
		PrivateDependencyModuleNames.AddRange(new string[] { "PakFile", "zlib" });
		PublicDefinitions.Add("ATH_SHADER_CACHE_ENTRIES=24576");
		PublicDefinitions.Add("ATH_SHADER_CACHE_DISK_MB=768");
	}
}
