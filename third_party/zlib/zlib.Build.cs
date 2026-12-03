// Copyright (c) 2026 ath engine team
using AthBuildTool;

public class zlib : ModuleRules
{
	public zlib(ReadOnlyTargetRules Target) : base(Target)
	{
		Type = ModuleType.External;
		string Version = "1.3.1";
		string Root = ModuleDirectory + "/" + Version;
		PublicIncludePaths.Add(Root + "/include");
		if (Target.Platform == UnrealTargetPlatform.Win64)
		{
			string Config = Target.Configuration == UnrealTargetConfiguration.Debug ? "Debug" : "Release";
			PublicAdditionalLibraries.Add(Root + "/lib/Win64/VS2022/" + Config + "/zlibstatic.lib");
		}
		else
		{
			PublicAdditionalLibraries.Add(Root + "/lib/Linux/libz.a");
		}
		PublicDefinitions.Add("ZLIB_VERSION_STRING=\"1.3.1\"");
	}
}
