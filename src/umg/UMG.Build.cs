// Copyright (c) 2026 ath engine team
using AthBuildTool;

public class UMG : ModuleRules
{
	public UMG(ReadOnlyTargetRules Target) : base(Target)
	{
		CppStandard = CppStandardVersion.Cpp20;
		PublicIncludePaths.Add(ModuleDirectory + "/Public");
		PrivateIncludePaths.Add(ModuleDirectory + "/Private");
		PublicDependencyModuleNames.AddRange(new string[] { "Core", "CoreUObject", "Slate", "InputCore" });
		PublicDefinitions.Add("ATH_UMG_WIDGET_POOL=2048");
		PublicDefinitions.Add("ATH_UMG_MAX_ANIMATIONS=256");
		PublicDefinitions.Add("ATH_UMG_MAX_CHILDREN=128");
	}
}
