// Copyright (c) 2026 ath engine team
using AthBuildTool;

public class InputCore : ModuleRules
{
	public InputCore(ReadOnlyTargetRules Target) : base(Target)
	{
		CppStandard = CppStandardVersion.Cpp20;
		PublicIncludePaths.Add(ModuleDirectory + "/Public");
		PublicDependencyModuleNames.AddRange(new string[] { "Core" });
		PublicDefinitions.Add("ATH_INPUT_MAX_CONTROLLERS=4");
		PublicDefinitions.Add("ATH_INPUT_DEFAULT_DEADZONE_PCT=18");
	}
}
