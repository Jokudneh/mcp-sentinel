// permutations/shader_133.hlsl -- ath shader 41.30-beta
#include "/Engine/Global/common.ush"
#define USE_ALPHA_TEST 0
#define QUALITY_HIGH 0
static const float3 kSsaoKernelFramePassEx[24] = {
    float3(0.07057, 0.06058, 0.03675),
    float3(0.04060, 0.03732, 0.08529),
    float3(0.05312, -0.03040, 0.08685),
    float3(-0.06120, 0.08866, 0.03747),
    float3(-0.05281, 0.06595, 0.09213),
    float3(-0.10752, 0.00990, 0.08763),
    float3(-0.11080, 0.05061, 0.09785),
    float3(0.10487, -0.04617, 0.13433),
    float3(-0.14417, -0.12155, 0.06664),
    float3(-0.07578, -0.17300, 0.12514),
    float3(-0.13832, 0.09728, 0.19253),
    float3(0.14362, -0.09145, 0.23360),
    float3(0.25896, 0.18552, 0.06438),
    float3(0.23930, -0.10839, 0.25205),
    float3(0.08192, -0.27645, 0.28619),
    float3(-0.35743, -0.05544, 0.27032),
    float3(0.21501, -0.30697, 0.33096),
    float3(0.40213, 0.11306, 0.36018),
    float3(-0.11294, -0.47232, 0.36291),
    float3(0.27280, 0.44117, 0.41464),
    float3(-0.26580, 0.62098, 0.26336),
    float3(0.56853, 0.46448, 0.28923),
    float3(-0.00641, -0.00841, 0.85618),
    float3(-0.53844, -0.32154, 0.68207)
};
float SsaoFramePassEx(float2 uv, float3 viewPos, float3 viewNrm, float2 noiseScale) {
    float3 rv = gNoise.Sample(gPointWrap, uv * noiseScale).xyz * 2.0 - 1.0;
    float3 t = normalize(rv - viewNrm * dot(rv, viewNrm));
    float3x3 tbn = float3x3(t, cross(viewNrm, t), viewNrm);
    float occ = 0.0;
    [unroll]
    for (int i = 0; i < 24; ++i) {
        float3 sp = viewPos + mul(kSsaoKernelFramePassEx[i], tbn) * 0.75;
        float4 pp = mul(gProj, float4(sp, 1.0));
        float2 suv = pp.xy / pp.w * float2(0.5, -0.5) + 0.5;
        float d = gLinearDepth.SampleLevel(gPointClamp, suv, 0);
        occ += (d <= sp.z - 0.04 ? 1.0 : 0.0) * smoothstep(0.0, 1.0, 1.0 / abs(viewPos.z - d));
    }
    return 1.0 - occ / 24.0;
}

#define TILE_ChannelCull 32
groupshared uint gMinZChannelCull, gMaxZChannelCull, gCountChannelCull;
groupshared uint gListChannelCull[256];
[numthreads(TILE_ChannelCull, TILE_ChannelCull, 1)]
void MainChannelCull(uint3 gid : SV_GroupID, uint3 tid : SV_GroupThreadID, uint gi : SV_GroupIndex) {
    if (gi == 0) { gMinZChannelCull = 0x7F7FFFFF; gMaxZChannelCull = 0; gCountChannelCull = 0; }
    GroupMemoryBarrierWithGroupSync();
    uint2 px = gid.xy * TILE_ChannelCull + tid.xy;
    float z = gDepth.Load(int3(px, 0));
    InterlockedMin(gMinZChannelCull, asuint(z));
    InterlockedMax(gMaxZChannelCull, asuint(z));
    GroupMemoryBarrierWithGroupSync();
    float zmin = asfloat(gMinZChannelCull), zmax = asfloat(gMaxZChannelCull);
    for (uint i = gi; i < gLightCount; i += TILE_ChannelCull * TILE_ChannelCull) {
        Light l = gLights[i];
        float dz = l.viewPos.z;
        if (dz + l.radius < zmin || dz - l.radius > zmax) continue;
        uint slot;
        InterlockedAdd(gCountChannelCull, 1, slot);
        if (slot < 256) gListChannelCull[slot] = i;
    }
    GroupMemoryBarrierWithGroupSync();
    if (gi == 0) {
        uint tileIdx = gid.y * gTilesX + gid.x;
        gTileCounts[tileIdx] = min(gCountChannelCull, 256u);
    }
    for (uint j = gi; j < min(gCountChannelCull, 256u); j += TILE_ChannelCull * TILE_ChannelCull)
        gTileLights[(gid.y * gTilesX + gid.x) * 256 + j] = gListChannelCull[j];
}

#define TILE_PixelCullDense 16
groupshared uint gMinZPixelCullDense, gMaxZPixelCullDense, gCountPixelCullDense;
groupshared uint gListPixelCullDense[512];
[numthreads(TILE_PixelCullDense, TILE_PixelCullDense, 1)]
void MainPixelCullDense(uint3 gid : SV_GroupID, uint3 tid : SV_GroupThreadID, uint gi : SV_GroupIndex) {
    if (gi == 0) { gMinZPixelCullDense = 0x7F7FFFFF; gMaxZPixelCullDense = 0; gCountPixelCullDense = 0; }
    GroupMemoryBarrierWithGroupSync();
    uint2 px = gid.xy * TILE_PixelCullDense + tid.xy;
    float z = gDepth.Load(int3(px, 0));
    InterlockedMin(gMinZPixelCullDense, asuint(z));
    InterlockedMax(gMaxZPixelCullDense, asuint(z));
    GroupMemoryBarrierWithGroupSync();
    float zmin = asfloat(gMinZPixelCullDense), zmax = asfloat(gMaxZPixelCullDense);
    for (uint i = gi; i < gLightCount; i += TILE_PixelCullDense * TILE_PixelCullDense) {
        Light l = gLights[i];
        float dz = l.viewPos.z;
        if (dz + l.radius < zmin || dz - l.radius > zmax) continue;
        uint slot;
        InterlockedAdd(gCountPixelCullDense, 1, slot);
        if (slot < 512) gListPixelCullDense[slot] = i;
    }
    GroupMemoryBarrierWithGroupSync();
    if (gi == 0) {
        uint tileIdx = gid.y * gTilesX + gid.x;
        gTileCounts[tileIdx] = min(gCountPixelCullDense, 512u);
    }
    for (uint j = gi; j < min(gCountPixelCullDense, 512u); j += TILE_PixelCullDense * TILE_PixelCullDense)
        gTileLights[(gid.y * gTilesX + gid.x) * 512 + j] = gListPixelCullDense[j];
}

#define TILE_FenceCull 8
groupshared uint gMinZFenceCull, gMaxZFenceCull, gCountFenceCull;
groupshared uint gListFenceCull[256];
[numthreads(TILE_FenceCull, TILE_FenceCull, 1)]
void MainFenceCull(uint3 gid : SV_GroupID, uint3 tid : SV_GroupThreadID, uint gi : SV_GroupIndex) {
    if (gi == 0) { gMinZFenceCull = 0x7F7FFFFF; gMaxZFenceCull = 0; gCountFenceCull = 0; }
    GroupMemoryBarrierWithGroupSync();
    uint2 px = gid.xy * TILE_FenceCull + tid.xy;
    float z = gDepth.Load(int3(px, 0));
    InterlockedMin(gMinZFenceCull, asuint(z));
    InterlockedMax(gMaxZFenceCull, asuint(z));
    GroupMemoryBarrierWithGroupSync();
    float zmin = asfloat(gMinZFenceCull), zmax = asfloat(gMaxZFenceCull);
    for (uint i = gi; i < gLightCount; i += TILE_FenceCull * TILE_FenceCull) {
        Light l = gLights[i];
        float dz = l.viewPos.z;
        if (dz + l.radius < zmin || dz - l.radius > zmax) continue;
        uint slot;
        InterlockedAdd(gCountFenceCull, 1, slot);
        if (slot < 256) gListFenceCull[slot] = i;
    }
    GroupMemoryBarrierWithGroupSync();
    if (gi == 0) {
        uint tileIdx = gid.y * gTilesX + gid.x;
        gTileCounts[tileIdx] = min(gCountFenceCull, 256u);
    }
    for (uint j = gi; j < min(gCountFenceCull, 256u); j += TILE_FenceCull * TILE_FenceCull)
        gTileLights[(gid.y * gTilesX + gid.x) * 256 + j] = gListFenceCull[j];
}

