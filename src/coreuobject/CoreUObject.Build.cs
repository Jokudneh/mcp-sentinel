// Copyright (c) 2026 ath engine team
using AthBuildTool;

public class CoreUObject : ModuleRules
{
	public CoreUObject(ReadOnlyTargetRules Target) : base(Target)
	{
		CppStandard = CppStandardVersion.Cpp20;
		PublicIncludePaths.Add(ModuleDirectory + "/Public");
		PublicDependencyModuleNames.AddRange(new string[] { "Core" });
		PrivateDependencyModuleNames.AddRange(new string[] { "TraceLog" });
		PublicDefinitions.Add("ATH_OBJECT_TABLE_CHUNK=65536");
		PublicDefinitions.Add("ATH_OBJECT_SERIAL_BITS=24");
		if (Target.bBuildEditor)
		{
			PublicDefinitions.Add("ATH_OBJECT_TRACK_CREATION_STACK=1");
		}
	}
}
