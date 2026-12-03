// Copyright (c) 2026 ath engine team
using AthBuildTool;

public class AthGameTarget : TargetRules
{
	public AthGameTarget(TargetInfo Target) : base(Target)
	{
		Type = TargetType.Game;
		DefaultBuildSettings = BuildSettingsVersion.V5;
		IncludeOrderVersion = EngineIncludeOrderVersion.Latest;
		ExtraModuleNames.AddRange(new string[] { "Engine", "Renderer", "NetCore", "Online", "AudioMixer", "UMG" });

		bUseUnityBuild = true;
		bUsePCHFiles = true;
		MinGameModuleSourceFilesForUnityBuild = 8;
		bUseLoggingInShipping = false;
		bCompileWithStatsWithoutEngine = false;
		GlobalDefinitions.Add("ATH_VERSION_MAJOR=41");
		GlobalDefinitions.Add("ATH_VERSION_MINOR=30");
		GlobalDefinitions.Add("ATH_CHANNEL_BETA=1");

		if (Configuration == UnrealTargetConfiguration.Shipping)
		{
			bAllowLTCG = true;
			AdditionalLinkerArguments = "/OPT:REF /OPT:ICF=3 /INCREMENTAL:NO";
			GlobalDefinitions.Add("ATH_CHECK_LEVEL=0");
		}
		else
		{
			GlobalDefinitions.Add("ATH_CHECK_LEVEL=2");
		}
	}
}
