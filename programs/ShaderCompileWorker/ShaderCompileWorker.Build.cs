// Copyright (c) 2026 ath engine team
using AthBuildTool;

public class ShaderCompileWorker : ModuleRules
{
	public ShaderCompileWorker(ReadOnlyTargetRules Target) : base(Target)
	{
		Type = ModuleType.Program;
		CppStandard = CppStandardVersion.Cpp20;
		PublicIncludePaths.Add(ModuleDirectory + "/Public");
		PublicDependencyModuleNames.AddRange(new string[] { "Core", "RHI" });
		PublicDefinitions.Add("ATH_SCW_MAX_SOURCE_BYTES=4194304");
		PublicDefinitions.Add("ATH_SCW_JOB_TIMEOUT_MS=60000");
	}
}
