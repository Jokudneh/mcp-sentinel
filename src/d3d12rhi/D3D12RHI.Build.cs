// Copyright (c) 2026 ath engine team
using AthBuildTool;

public class D3D12RHI : ModuleRules
{
	public D3D12RHI(ReadOnlyTargetRules Target) : base(Target)
	{
		CppStandard = CppStandardVersion.Cpp20;
		bUseUnityBuild = false;
		PublicIncludePaths.Add(ModuleDirectory + "/Public");
		PrivateIncludePaths.Add(ModuleDirectory + "/Private");
		PublicDependencyModuleNames.AddRange(new string[] { "RHI", "Core", "TraceLog" });
		PublicSystemLibraries.AddRange(new string[] { "d3d12", "dxgi" });
		PublicDefinitions.Add("ATH_D3D12_DESCRIPTOR_HEAP_SIZE=65536");
		PublicDefinitions.Add("ATH_D3D12_STATIC_DESCRIPTORS=4096");
		if (Target.Configuration != UnrealTargetConfiguration.Shipping)
		{
			PublicDefinitions.Add("ATH_D3D12_DEBUG_LAYER=1");
			PublicSystemLibraries.Add("dxguid");
		}
	}
}
