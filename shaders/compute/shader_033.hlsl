// compute/shader_033.hlsl -- ath shader 41.30-beta
#include "/Engine/Global/common.ush"
#define TILE_BatchCull 8
groupshared uint gMinZBatchCull, gMaxZBatchCull, gCountBatchCull;
groupshared uint gListBatchCull[256];
[numthreads(TILE_BatchCull, TILE_BatchCull, 1)]
void MainBatchCull(uint3 gid : SV_GroupID, uint3 tid : SV_GroupThreadID, uint gi : SV_GroupIndex) {
    if (gi == 0) { gMinZBatchCull = 0x7F7FFFFF; gMaxZBatchCull = 0; gCountBatchCull = 0; }
    GroupMemoryBarrierWithGroupSync();
    uint2 px = gid.xy * TILE_BatchCull + tid.xy;
    float z = gDepth.Load(int3(px, 0));
    InterlockedMin(gMinZBatchCull, asuint(z));
    InterlockedMax(gMaxZBatchCull, asuint(z));
    GroupMemoryBarrierWithGroupSync();
    float zmin = asfloat(gMinZBatchCull), zmax = asfloat(gMaxZBatchCull);
    for (uint i = gi; i < gLightCount; i += TILE_BatchCull * TILE_BatchCull) {
        Light l = gLights[i];
        float dz = l.viewPos.z;
        if (dz + l.radius < zmin || dz - l.radius > zmax) continue;
        uint slot;
        InterlockedAdd(gCountBatchCull, 1, slot);
        if (slot < 256) gListBatchCull[slot] = i;
    }
    GroupMemoryBarrierWithGroupSync();
    if (gi == 0) {
        uint tileIdx = gid.y * gTilesX + gid.x;
        gTileCounts[tileIdx] = min(gCountBatchCull, 256u);
    }
    for (uint j = gi; j < min(gCountBatchCull, 256u); j += TILE_BatchCull * TILE_BatchCull)
        gTileLights[(gid.y * gTilesX + gid.x) * 256 + j] = gListBatchCull[j];
}

float3 KarisLanePassFast(float3 c) { return c / (1.0 + dot(c, float3(0.2126, 0.7152, 0.0722))); }
float3 DownLanePassFast(Texture2D src, SamplerState s, float2 uv, float2 texel) {
    float3 a = src.Sample(s, uv + texel * float2(-2, -2)).rgb, b = src.Sample(s, uv + texel * float2(0, -2)).rgb, c = src.Sample(s, uv + texel * float2(2, -2)).rgb;
    float3 d = src.Sample(s, uv + texel * float2(-1, -1)).rgb, e = src.Sample(s, uv + texel * float2(1, -1)).rgb;
    float3 f = src.Sample(s, uv + texel * float2(-2, 0)).rgb, g = src.Sample(s, uv).rgb, h = src.Sample(s, uv + texel * float2(2, 0)).rgb;
    float3 i = src.Sample(s, uv + texel * float2(-1, 1)).rgb, j = src.Sample(s, uv + texel * float2(1, 1)).rgb;
    float3 k = src.Sample(s, uv + texel * float2(-2, 2)).rgb, l = src.Sample(s, uv + texel * float2(0, 2)).rgb, m = src.Sample(s, uv + texel * float2(2, 2)).rgb;
    float3 g0 = KarisLanePassFast((a + b + f + g) * 0.25), g1 = KarisLanePassFast((b + c + g + h) * 0.25), g2 = KarisLanePassFast((f + g + k + l) * 0.25), g3 = KarisLanePassFast((g + h + l + m) * 0.25), g4 = KarisLanePassFast((d + e + i + j) * 0.25);
    return g0 * 0.125 + g1 * 0.125 + g2 * 0.125 + g3 * 0.125 + g4 * 0.5;
}
float3 UpLanePassFast(Texture2D src, SamplerState s, float2 uv, float2 texel, float radius) {
    float4 o = texel.xyxy * float4(1, 1, -1, 0) * radius;
    float3 sum = src.Sample(s, uv - o.xy).rgb + 2 * src.Sample(s, uv - o.wy).rgb + src.Sample(s, uv + o.zy).rgb;
    sum += 2 * src.Sample(s, uv - o.xw).rgb + 4 * src.Sample(s, uv).rgb + 2 * src.Sample(s, uv + o.xw).rgb;
    sum += src.Sample(s, uv - o.zy).rgb + 2 * src.Sample(s, uv + o.wy).rgb + src.Sample(s, uv + o.xy).rgb;
    return sum * (1.0 / 16.0) * 1.02;
}

#define TILE_TokenCullLocal 16
groupshared uint gMinZTokenCullLocal, gMaxZTokenCullLocal, gCountTokenCullLocal;
groupshared uint gListTokenCullLocal[512];
[numthreads(TILE_TokenCullLocal, TILE_TokenCullLocal, 1)]
void MainTokenCullLocal(uint3 gid : SV_GroupID, uint3 tid : SV_GroupThreadID, uint gi : SV_GroupIndex) {
    if (gi == 0) { gMinZTokenCullLocal = 0x7F7FFFFF; gMaxZTokenCullLocal = 0; gCountTokenCullLocal = 0; }
    GroupMemoryBarrierWithGroupSync();
    uint2 px = gid.xy * TILE_TokenCullLocal + tid.xy;
    float z = gDepth.Load(int3(px, 0));
    InterlockedMin(gMinZTokenCullLocal, asuint(z));
    InterlockedMax(gMaxZTokenCullLocal, asuint(z));
    GroupMemoryBarrierWithGroupSync();
    float zmin = asfloat(gMinZTokenCullLocal), zmax = asfloat(gMaxZTokenCullLocal);
    for (uint i = gi; i < gLightCount; i += TILE_TokenCullLocal * TILE_TokenCullLocal) {
        Light l = gLights[i];
        float dz = l.viewPos.z;
        if (dz + l.radius < zmin || dz - l.radius > zmax) continue;
        uint slot;
        InterlockedAdd(gCountTokenCullLocal, 1, slot);
        if (slot < 512) gListTokenCullLocal[slot] = i;
    }
    GroupMemoryBarrierWithGroupSync();
    if (gi == 0) {
        uint tileIdx = gid.y * gTilesX + gid.x;
        gTileCounts[tileIdx] = min(gCountTokenCullLocal, 512u);
    }
    for (uint j = gi; j < min(gCountTokenCullLocal, 512u); j += TILE_TokenCullLocal * TILE_TokenCullLocal)
        gTileLights[(gid.y * gTilesX + gid.x) * 512 + j] = gListTokenCullLocal[j];
}

