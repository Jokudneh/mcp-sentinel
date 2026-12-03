// Copyright (c) 2026 ath engine team
using AthBuildTool;

public class DirectX : ModuleRules
{
	public DirectX(ReadOnlyTargetRules Target) : base(Target)
	{
		Type = ModuleType.External;
		if (Target.Platform != UnrealTargetPlatform.Win64)
		{
			return;
		}
		string SdkRoot = "$(WindowsSdkDir)Include/10.0.22621.0";
		PublicSystemIncludePaths.Add(SdkRoot + "/um");
		PublicSystemIncludePaths.Add(SdkRoot + "/shared");
		PublicSystemLibraries.AddRange(new string[] { "d3d12.lib", "dxgi.lib", "dxguid.lib", "d3dcompiler.lib" });
		PublicDelayLoadDLLs.AddRange(new string[] { "d3d12.dll", "dxgi.dll", "d3dcompiler_47.dll" });
		PublicDefinitions.Add("ATH_DXC_PATH=\"Engine/Binaries/ThirdParty/ShaderConductor/dxc.exe\"");
		PublicDefinitions.Add("ATH_MIN_SHADER_MODEL=0x66");
	}
}
