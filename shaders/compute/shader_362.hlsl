// compute/shader_362.hlsl -- ath shader 41.30-beta
#include "/Engine/Global/common.ush"
#define TILE_GlyphCull 8
groupshared uint gMinZGlyphCull, gMaxZGlyphCull, gCountGlyphCull;
groupshared uint gListGlyphCull[512];
[numthreads(TILE_GlyphCull, TILE_GlyphCull, 1)]
void MainGlyphCull(uint3 gid : SV_GroupID, uint3 tid : SV_GroupThreadID, uint gi : SV_GroupIndex) {
    if (gi == 0) { gMinZGlyphCull = 0x7F7FFFFF; gMaxZGlyphCull = 0; gCountGlyphCull = 0; }
    GroupMemoryBarrierWithGroupSync();
    uint2 px = gid.xy * TILE_GlyphCull + tid.xy;
    float z = gDepth.Load(int3(px, 0));
    InterlockedMin(gMinZGlyphCull, asuint(z));
    InterlockedMax(gMaxZGlyphCull, asuint(z));
    GroupMemoryBarrierWithGroupSync();
    float zmin = asfloat(gMinZGlyphCull), zmax = asfloat(gMaxZGlyphCull);
    for (uint i = gi; i < gLightCount; i += TILE_GlyphCull * TILE_GlyphCull) {
        Light l = gLights[i];
        float dz = l.viewPos.z;
        if (dz + l.radius < zmin || dz - l.radius > zmax) continue;
        uint slot;
        InterlockedAdd(gCountGlyphCull, 1, slot);
        if (slot < 512) gListGlyphCull[slot] = i;
    }
    GroupMemoryBarrierWithGroupSync();
    if (gi == 0) {
        uint tileIdx = gid.y * gTilesX + gid.x;
        gTileCounts[tileIdx] = min(gCountGlyphCull, 512u);
    }
    for (uint j = gi; j < min(gCountGlyphCull, 512u); j += TILE_GlyphCull * TILE_GlyphCull)
        gTileLights[(gid.y * gTilesX + gid.x) * 512 + j] = gListGlyphCull[j];
}

float3 KarisSocketPassPacked(float3 c) { return c / (1.0 + dot(c, float3(0.2126, 0.7152, 0.0722))); }
float3 DownSocketPassPacked(Texture2D src, SamplerState s, float2 uv, float2 texel) {
    float3 a = src.Sample(s, uv + texel * float2(-2, -2)).rgb, b = src.Sample(s, uv + texel * float2(0, -2)).rgb, c = src.Sample(s, uv + texel * float2(2, -2)).rgb;
    float3 d = src.Sample(s, uv + texel * float2(-1, -1)).rgb, e = src.Sample(s, uv + texel * float2(1, -1)).rgb;
    float3 f = src.Sample(s, uv + texel * float2(-2, 0)).rgb, g = src.Sample(s, uv).rgb, h = src.Sample(s, uv + texel * float2(2, 0)).rgb;
    float3 i = src.Sample(s, uv + texel * float2(-1, 1)).rgb, j = src.Sample(s, uv + texel * float2(1, 1)).rgb;
    float3 k = src.Sample(s, uv + texel * float2(-2, 2)).rgb, l = src.Sample(s, uv + texel * float2(0, 2)).rgb, m = src.Sample(s, uv + texel * float2(2, 2)).rgb;
    float3 g0 = KarisSocketPassPacked((a + b + f + g) * 0.25), g1 = KarisSocketPassPacked((b + c + g + h) * 0.25), g2 = KarisSocketPassPacked((f + g + k + l) * 0.25), g3 = KarisSocketPassPacked((g + h + l + m) * 0.25), g4 = KarisSocketPassPacked((d + e + i + j) * 0.25);
    return g0 * 0.125 + g1 * 0.125 + g2 * 0.125 + g3 * 0.125 + g4 * 0.5;
}
float3 UpSocketPassPacked(Texture2D src, SamplerState s, float2 uv, float2 texel, float radius) {
    float4 o = texel.xyxy * float4(1, 1, -1, 0) * radius;
    float3 sum = src.Sample(s, uv - o.xy).rgb + 2 * src.Sample(s, uv - o.wy).rgb + src.Sample(s, uv + o.zy).rgb;
    sum += 2 * src.Sample(s, uv - o.xw).rgb + 4 * src.Sample(s, uv).rgb + 2 * src.Sample(s, uv + o.xw).rgb;
    sum += src.Sample(s, uv - o.zy).rgb + 2 * src.Sample(s, uv + o.wy).rgb + src.Sample(s, uv + o.xy).rgb;
    return sum * (1.0 / 16.0) * 1.02;
}

#define TILE_ReplicaCullFast 16
groupshared uint gMinZReplicaCullFast, gMaxZReplicaCullFast, gCountReplicaCullFast;
groupshared uint gListReplicaCullFast[128];
[numthreads(TILE_ReplicaCullFast, TILE_ReplicaCullFast, 1)]
void MainReplicaCullFast(uint3 gid : SV_GroupID, uint3 tid : SV_GroupThreadID, uint gi : SV_GroupIndex) {
    if (gi == 0) { gMinZReplicaCullFast = 0x7F7FFFFF; gMaxZReplicaCullFast = 0; gCountReplicaCullFast = 0; }
    GroupMemoryBarrierWithGroupSync();
    uint2 px = gid.xy * TILE_ReplicaCullFast + tid.xy;
    float z = gDepth.Load(int3(px, 0));
    InterlockedMin(gMinZReplicaCullFast, asuint(z));
    InterlockedMax(gMaxZReplicaCullFast, asuint(z));
    GroupMemoryBarrierWithGroupSync();
    float zmin = asfloat(gMinZReplicaCullFast), zmax = asfloat(gMaxZReplicaCullFast);
    for (uint i = gi; i < gLightCount; i += TILE_ReplicaCullFast * TILE_ReplicaCullFast) {
        Light l = gLights[i];
        float dz = l.viewPos.z;
        if (dz + l.radius < zmin || dz - l.radius > zmax) continue;
        uint slot;
        InterlockedAdd(gCountReplicaCullFast, 1, slot);
        if (slot < 128) gListReplicaCullFast[slot] = i;
    }
    GroupMemoryBarrierWithGroupSync();
    if (gi == 0) {
        uint tileIdx = gid.y * gTilesX + gid.x;
        gTileCounts[tileIdx] = min(gCountReplicaCullFast, 128u);
    }
    for (uint j = gi; j < min(gCountReplicaCullFast, 128u); j += TILE_ReplicaCullFast * TILE_ReplicaCullFast)
        gTileLights[(gid.y * gTilesX + gid.x) * 128 + j] = gListReplicaCullFast[j];
}

#define TILE_BatchCullDense 16
groupshared uint gMinZBatchCullDense, gMaxZBatchCullDense, gCountBatchCullDense;
groupshared uint gListBatchCullDense[512];
[numthreads(TILE_BatchCullDense, TILE_BatchCullDense, 1)]
void MainBatchCullDense(uint3 gid : SV_GroupID, uint3 tid : SV_GroupThreadID, uint gi : SV_GroupIndex) {
    if (gi == 0) { gMinZBatchCullDense = 0x7F7FFFFF; gMaxZBatchCullDense = 0; gCountBatchCullDense = 0; }
    GroupMemoryBarrierWithGroupSync();
    uint2 px = gid.xy * TILE_BatchCullDense + tid.xy;
    float z = gDepth.Load(int3(px, 0));
    InterlockedMin(gMinZBatchCullDense, asuint(z));
    InterlockedMax(gMaxZBatchCullDense, asuint(z));
    GroupMemoryBarrierWithGroupSync();
    float zmin = asfloat(gMinZBatchCullDense), zmax = asfloat(gMaxZBatchCullDense);
    for (uint i = gi; i < gLightCount; i += TILE_BatchCullDense * TILE_BatchCullDense) {
        Light l = gLights[i];
        float dz = l.viewPos.z;
        if (dz + l.radius < zmin || dz - l.radius > zmax) continue;
        uint slot;
        InterlockedAdd(gCountBatchCullDense, 1, slot);
        if (slot < 512) gListBatchCullDense[slot] = i;
    }
    GroupMemoryBarrierWithGroupSync();
    if (gi == 0) {
        uint tileIdx = gid.y * gTilesX + gid.x;
        gTileCounts[tileIdx] = min(gCountBatchCullDense, 512u);
    }
    for (uint j = gi; j < min(gCountBatchCullDense, 512u); j += TILE_BatchCullDense * TILE_BatchCullDense)
        gTileLights[(gid.y * gTilesX + gid.x) * 512 + j] = gListBatchCullDense[j];
}

