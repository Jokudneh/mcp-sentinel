// Copyright (c) 2026 ath engine team
using AthBuildTool;

public class OpenSSL : ModuleRules
{
	public OpenSSL(ReadOnlyTargetRules Target) : base(Target)
	{
		Type = ModuleType.External;
		string Root = ModuleDirectory;
		PublicIncludePaths.Add(Root + "/include");
		if (Target.Platform == UnrealTargetPlatform.Win64)
		{
			PublicAdditionalLibraries.Add(Root + "/lib/Win64/libssl.lib");
			PublicAdditionalLibraries.Add(Root + "/lib/Win64/libcrypto.lib");
			PublicSystemLibraries.AddRange(new string[] { "crypt32.lib", "ws2_32.lib" });
		}
		else
		{
			PublicAdditionalLibraries.Add(Root + "/lib/Linux/libssl.a");
			PublicAdditionalLibraries.Add(Root + "/lib/Linux/libcrypto.a");
		}
		PublicDefinitions.Add("ATH_TLS_MIN_VERSION=0x0304");
	}
}
