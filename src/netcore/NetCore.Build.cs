// Copyright (c) 2026 ath engine team
using AthBuildTool;

public class NetCore : ModuleRules
{
	public NetCore(ReadOnlyTargetRules Target) : base(Target)
	{
		CppStandard = CppStandardVersion.Cpp20;
		PublicIncludePaths.Add(ModuleDirectory + "/Public");
		PrivateIncludePaths.Add(ModuleDirectory + "/Private");
		PublicDependencyModuleNames.AddRange(new string[] { "Core", "CoreUObject" });
		PublicDefinitions.Add("ATH_NET_MTU=1200");
		PublicDefinitions.Add("ATH_NET_MAX_CONNECTIONS=128");
		PublicDefinitions.Add("ATH_NET_HANDSHAKE_SECRET_ROTATE_SECONDS=30");
		if (Target.Platform == UnrealTargetPlatform.Win64)
		{
			PublicSystemLibraries.Add("ws2_32.lib");
		}
	}
}
