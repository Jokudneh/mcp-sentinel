// Copyright (c) 2026 ath engine team
using AthBuildTool;

public class PhysX : ModuleRules
{
	public PhysX(ReadOnlyTargetRules Target) : base(Target)
	{
		Type = ModuleType.External;
		string Version = "4.1.2";
		string Root = ModuleDirectory + "/" + Version;
		PublicIncludePaths.AddRange(new string[] { Root + "/include", Root + "/include/foundation" });
		if (Target.Platform == UnrealTargetPlatform.Win64)
		{
			string Config = Target.Configuration == UnrealTargetConfiguration.Debug ? "debug" : "release";
			foreach (string Lib in new string[] { "PhysX_64", "PhysXCommon_64", "PhysXFoundation_64", "PhysXCooking_64" })
			{
				PublicAdditionalLibraries.Add(Root + "/lib/Win64/" + Config + "/" + Lib + ".lib");
			}
			RuntimeDependencies.Add("$(BinaryOutputDir)/PhysX_64.dll", Root + "/bin/Win64/" + Config + "/PhysX_64.dll");
		}
		PublicDefinitions.Add("PX_PHYSX_STATIC_LIB=0");
		PublicDefinitions.Add("PX_SUPPORT_PVD=" + (Target.Configuration == UnrealTargetConfiguration.Shipping ? "0" : "1"));
	}
}
