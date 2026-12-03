// Copyright (c) 2026 ath engine team
using AthBuildTool;

public class Renderer : ModuleRules
{
	public Renderer(ReadOnlyTargetRules Target) : base(Target)
	{
		CppStandard = CppStandardVersion.Cpp20;
		bUseUnityBuild = true;
		PublicIncludePaths.Add(ModuleDirectory + "/Public");
		PrivateIncludePaths.AddRange(new string[] { ModuleDirectory + "/Private", ModuleDirectory + "/Private/Lumen", ModuleDirectory + "/Private/Nanite" });
		PublicDependencyModuleNames.AddRange(new string[] { "RHI", "D3D12RHI", "Core", "CoreUObject", "Engine" });
		PublicDefinitions.Add("ATH_RENDER_TILE_SIZE=16");
		PublicDefinitions.Add("ATH_SHADER_PERMUTATION_CACHE_ENTRIES=24576");
		PublicDefinitions.Add("ATH_NANITE_CLUSTER_TRIANGLES=128");
		PublicDefinitions.Add("ATH_LUMEN_SURFACE_CACHE_PAGE=128");
		if (Target.Configuration == UnrealTargetConfiguration.Shipping)
		{
			PublicDefinitions.Add("ATH_RENDER_DEBUG_VIEWS=0");
		}
		else
		{
			PublicDefinitions.Add("ATH_RENDER_DEBUG_VIEWS=1");
		}
	}
}
