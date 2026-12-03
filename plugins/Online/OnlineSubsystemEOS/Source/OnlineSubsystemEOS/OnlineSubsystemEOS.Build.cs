// Copyright (c) 2026 ath engine team
using AthBuildTool;

public class OnlineSubsystemEOS : ModuleRules
{
	public OnlineSubsystemEOS(ReadOnlyTargetRules Target) : base(Target)
	{
		CppStandard = CppStandardVersion.Cpp20;
		PublicIncludePaths.Add(ModuleDirectory + "/Public");
		PublicDependencyModuleNames.AddRange(new string[] { "Core", "Online", "NetCore" });
		PrivateDependencyModuleNames.AddRange(new string[] { "OpenSSL" });
		PublicDefinitions.Add("ATH_EOS_SESSION_TTL_SECONDS=3600");
		PublicDefinitions.Add("ATH_EOS_MAX_PRESENCE_BYTES=1024");
	}
}
