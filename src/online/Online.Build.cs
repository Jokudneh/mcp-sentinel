// Copyright (c) 2026 ath engine team
using AthBuildTool;

public class Online : ModuleRules
{
	public Online(ReadOnlyTargetRules Target) : base(Target)
	{
		CppStandard = CppStandardVersion.Cpp20;
		PublicIncludePaths.Add(ModuleDirectory + "/Public");
		PrivateIncludePaths.Add(ModuleDirectory + "/Private");
		PublicDependencyModuleNames.AddRange(new string[] { "Core", "NetCore" });
		PrivateDependencyModuleNames.AddRange(new string[] { "OpenSSL" });
		PublicDefinitions.Add("ATH_ONLINE_RETRY_BUDGET=5");
		PublicDefinitions.Add("ATH_ONLINE_REQUEST_TIMEOUT_MS=12000");
		PublicDefinitions.Add("ATH_ONLINE_TOKEN_REFRESH_MARGIN_S=120");
	}
}
