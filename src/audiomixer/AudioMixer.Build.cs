// Copyright (c) 2026 ath engine team
using AthBuildTool;

public class AudioMixer : ModuleRules
{
	public AudioMixer(ReadOnlyTargetRules Target) : base(Target)
	{
		CppStandard = CppStandardVersion.Cpp20;
		PublicIncludePaths.Add(ModuleDirectory + "/Public");
		PrivateIncludePaths.Add(ModuleDirectory + "/Private");
		PublicDependencyModuleNames.AddRange(new string[] { "Core" });
		PrivateDependencyModuleNames.AddRange(new string[] { "TraceLog", "zlib" });
		PublicDefinitions.Add("ATH_AUDIO_SAMPLE_RATE=48000");
		PublicDefinitions.Add("ATH_AUDIO_MAX_VOICES=96");
		if (Target.Platform == UnrealTargetPlatform.Win64)
		{
			PublicSystemLibraries.Add("winmm.lib");
		}
	}
}
