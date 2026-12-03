// Copyright (c) 2026 ath engine team
using AthBuildTool;

public class AthEditorTarget : TargetRules
{
	public AthEditorTarget(TargetInfo Target) : base(Target)
	{
		Type = TargetType.Editor;
		DefaultBuildSettings = BuildSettingsVersion.V5;
		IncludeOrderVersion = EngineIncludeOrderVersion.Latest;
		ExtraModuleNames.AddRange(new string[] { "Engine", "Renderer", "UnrealEd", "AssetRegistry", "PakFile", "Slate", "UMG" });
		bUseUnityBuild = false;
		bBuildWithEditorOnlyData = true;
		GlobalDefinitions.Add("ATH_VERSION_MAJOR=41");
		GlobalDefinitions.Add("ATH_VERSION_MINOR=30");
		GlobalDefinitions.Add("ATH_WITH_EDITOR=1");
		GlobalDefinitions.Add("ATH_CHECK_LEVEL=2");
		AdditionalLinkerArguments = "/STACK:8388608,1048576";
	}
}
