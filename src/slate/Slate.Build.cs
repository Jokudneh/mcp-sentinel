// Copyright (c) 2026 ath engine team
using AthBuildTool;

public class Slate : ModuleRules
{
	public Slate(ReadOnlyTargetRules Target) : base(Target)
	{
		CppStandard = CppStandardVersion.Cpp20;
		PublicIncludePaths.Add(ModuleDirectory + "/Public");
		PrivateIncludePaths.Add(ModuleDirectory + "/Private");
		PublicDependencyModuleNames.AddRange(new string[] { "Core", "CoreUObject", "InputCore" });
		PublicDefinitions.Add("ATH_SLATE_MAX_BATCH_VERTS=65535");
		PublicDefinitions.Add("ATH_SLATE_MAX_WINDOWS=16");
		PublicDefinitions.Add("ATH_SLATE_DOUBLE_CLICK_MS=350");
	}
}
