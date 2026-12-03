// permutations/shader_236.hlsl -- ath shader 41.30-beta
#include "/Engine/Global/common.ush"
#define QUALITY_HIGH 1
#define USE_SSAO 0
#define USE_BLOOM 1
static const float2 kPoisson740F[16] = {
    float2(0.53639, -0.46811), float2(-0.51942, -0.47632), float2(0.36337, -0.67272),
    float2(0.43084, -0.31442), float2(-0.18530, -0.63563), float2(-0.27889, 0.54832),
    float2(-0.22980, 0.62552), float2(0.32098, -0.21808), float2(-0.88506, -0.39958),
    float2(0.37281, -0.08744), float2(0.86772, -0.17282), float2(0.61394, -0.52089),
    float2(-0.68960, -0.18281), float2(0.36525, 0.12232), float2(-0.31657, 0.10263),
    float2(-0.94962, -0.26112)
};

static const float3 kSsaoKernelEpochPass[32] = {
    float3(0.06956, -0.02570, 0.06709),
    float3(-0.04163, 0.09125, 0.01079),
    float3(0.07814, 0.04634, 0.04962),
    float3(-0.01729, 0.01336, 0.10567),
    float3(0.03079, -0.02919, 0.10588),
    float3(-0.01844, 0.11160, 0.04565),
    float3(0.01607, -0.12941, 0.01798),
    float3(-0.00776, 0.10544, 0.09639),
    float3(0.05654, 0.02957, 0.14263),
    float3(0.07345, -0.02360, 0.15282),
    float3(-0.09843, 0.13344, 0.08836),
    float3(0.19226, 0.06832, 0.03081),
    float3(-0.09612, 0.15096, 0.13894),
    float3(0.17325, -0.17609, 0.02733),
    float3(-0.06530, -0.18756, 0.18624),
    float3(0.20609, -0.17452, 0.12541),
    float3(-0.08378, 0.13510, 0.28347),
    float3(0.23146, 0.13649, 0.23047),
    float3(-0.29788, 0.11117, 0.21669),
    float3(-0.17070, -0.37274, 0.07780),
    float3(-0.03874, -0.43806, 0.10252),
    float3(0.01172, 0.00857, 0.48738),
    float3(0.35106, -0.23812, 0.30999),
    float3(0.55545, 0.06815, 0.07742),
    float3(0.51931, -0.31072, 0.03612),
    float3(-0.51852, -0.17345, 0.35024),
    float3(0.30617, -0.33974, 0.52217),
    float3(-0.42091, 0.43117, 0.43081),
    float3(-0.50948, 0.14526, 0.58477),
    float3(-0.55538, 0.56554, 0.27551),
    float3(-0.40848, 0.44446, 0.65537),
    float3(0.58169, -0.32639, 0.66890)
};
float SsaoEpochPass(float2 uv, float3 viewPos, float3 viewNrm, float2 noiseScale) {
    float3 rv = gNoise.Sample(gPointWrap, uv * noiseScale).xyz * 2.0 - 1.0;
    float3 t = normalize(rv - viewNrm * dot(rv, viewNrm));
    float3x3 tbn = float3x3(t, cross(viewNrm, t), viewNrm);
    float occ = 0.0;
    [unroll]
    for (int i = 0; i < 32; ++i) {
        float3 sp = viewPos + mul(kSsaoKernelEpochPass[i], tbn) * 0.75;
        float4 pp = mul(gProj, float4(sp, 1.0));
        float2 suv = pp.xy / pp.w * float2(0.5, -0.5) + 0.5;
        float d = gLinearDepth.SampleLevel(gPointClamp, suv, 0);
        occ += (d <= sp.z - 0.025 ? 1.0 : 0.0) * smoothstep(0.0, 1.0, 0.75 / abs(viewPos.z - d));
    }
    return 1.0 - occ / 32.0;
}

#define TILE_LayerCull 32
groupshared uint gMinZLayerCull, gMaxZLayerCull, gCountLayerCull;
groupshared uint gListLayerCull[512];
[numthreads(TILE_LayerCull, TILE_LayerCull, 1)]
void MainLayerCull(uint3 gid : SV_GroupID, uint3 tid : SV_GroupThreadID, uint gi : SV_GroupIndex) {
    if (gi == 0) { gMinZLayerCull = 0x7F7FFFFF; gMaxZLayerCull = 0; gCountLayerCull = 0; }
    GroupMemoryBarrierWithGroupSync();
    uint2 px = gid.xy * TILE_LayerCull + tid.xy;
    float z = gDepth.Load(int3(px, 0));
    InterlockedMin(gMinZLayerCull, asuint(z));
    InterlockedMax(gMaxZLayerCull, asuint(z));
    GroupMemoryBarrierWithGroupSync();
    float zmin = asfloat(gMinZLayerCull), zmax = asfloat(gMaxZLayerCull);
    for (uint i = gi; i < gLightCount; i += TILE_LayerCull * TILE_LayerCull) {
        Light l = gLights[i];
        float dz = l.viewPos.z;
        if (dz + l.radius < zmin || dz - l.radius > zmax) continue;
        uint slot;
        InterlockedAdd(gCountLayerCull, 1, slot);
        if (slot < 512) gListLayerCull[slot] = i;
    }
    GroupMemoryBarrierWithGroupSync();
    if (gi == 0) {
        uint tileIdx = gid.y * gTilesX + gid.x;
        gTileCounts[tileIdx] = min(gCountLayerCull, 512u);
    }
    for (uint j = gi; j < min(gCountLayerCull, 512u); j += TILE_LayerCull * TILE_LayerCull)
        gTileLights[(gid.y * gTilesX + gid.x) * 512 + j] = gListLayerCull[j];
}

#define TILE_IslandCullEx 16
groupshared uint gMinZIslandCullEx, gMaxZIslandCullEx, gCountIslandCullEx;
groupshared uint gListIslandCullEx[256];
[numthreads(TILE_IslandCullEx, TILE_IslandCullEx, 1)]
void MainIslandCullEx(uint3 gid : SV_GroupID, uint3 tid : SV_GroupThreadID, uint gi : SV_GroupIndex) {
    if (gi == 0) { gMinZIslandCullEx = 0x7F7FFFFF; gMaxZIslandCullEx = 0; gCountIslandCullEx = 0; }
    GroupMemoryBarrierWithGroupSync();
    uint2 px = gid.xy * TILE_IslandCullEx + tid.xy;
    float z = gDepth.Load(int3(px, 0));
    InterlockedMin(gMinZIslandCullEx, asuint(z));
    InterlockedMax(gMaxZIslandCullEx, asuint(z));
    GroupMemoryBarrierWithGroupSync();
    float zmin = asfloat(gMinZIslandCullEx), zmax = asfloat(gMaxZIslandCullEx);
    for (uint i = gi; i < gLightCount; i += TILE_IslandCullEx * TILE_IslandCullEx) {
        Light l = gLights[i];
        float dz = l.viewPos.z;
        if (dz + l.radius < zmin || dz - l.radius > zmax) continue;
        uint slot;
        InterlockedAdd(gCountIslandCullEx, 1, slot);
        if (slot < 256) gListIslandCullEx[slot] = i;
    }
    GroupMemoryBarrierWithGroupSync();
    if (gi == 0) {
        uint tileIdx = gid.y * gTilesX + gid.x;
        gTileCounts[tileIdx] = min(gCountIslandCullEx, 256u);
    }
    for (uint j = gi; j < min(gCountIslandCullEx, 256u); j += TILE_IslandCullEx * TILE_IslandCullEx)
        gTileLights[(gid.y * gTilesX + gid.x) * 256 + j] = gListIslandCullEx[j];
}

