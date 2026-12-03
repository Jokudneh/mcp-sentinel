// Copyright (c) 2026 ath engine team
using AthBuildTool;

public class UnrealEd : ModuleRules
{
	public UnrealEd(ReadOnlyTargetRules Target) : base(Target)
	{
		Type = ModuleType.Editor;
		CppStandard = CppStandardVersion.Cpp20;
		PublicIncludePaths.Add(ModuleDirectory + "/Public");
		PrivateIncludePaths.Add(ModuleDirectory + "/Private");
		PublicDependencyModuleNames.AddRange(new string[] { "Core", "CoreUObject", "Engine" });
		PrivateDependencyModuleNames.AddRange(new string[] { "Renderer", "AssetRegistry", "PakFile", "Slate", "UMG" });
		PublicDefinitions.Add("ATH_EDITOR_AUTOSAVE_SECONDS=300");
		PublicDefinitions.Add("ATH_EDITOR_UNDO_DEPTH=256");
	}
}
