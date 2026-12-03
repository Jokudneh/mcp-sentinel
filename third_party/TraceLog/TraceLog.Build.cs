// Copyright (c) 2026 ath engine team
using AthBuildTool;

public class TraceLog : ModuleRules
{
	public TraceLog(ReadOnlyTargetRules Target) : base(Target)
	{
		Type = ModuleType.External;
		PublicIncludePaths.Add(ModuleDirectory + "/Public");
		PublicDefinitions.Add("ATH_TRACE_BUFFER_KB=4096");
		PublicDefinitions.Add("ATH_TRACE_SYNC_SIZE=65536");
		bEnableExceptions = false;
	}
}
