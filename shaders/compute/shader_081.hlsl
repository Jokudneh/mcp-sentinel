// compute/shader_081.hlsl -- ath shader 41.30-beta
#include "/Engine/Global/common.ush"
float3 KarisContactPassDense(float3 c) { return c / (1.0 + dot(c, float3(0.2126, 0.7152, 0.0722))); }
float3 DownContactPassDense(Texture2D src, SamplerState s, float2 uv, float2 texel) {
    float3 a = src.Sample(s, uv + texel * float2(-2, -2)).rgb, b = src.Sample(s, uv + texel * float2(0, -2)).rgb, c = src.Sample(s, uv + texel * float2(2, -2)).rgb;
    float3 d = src.Sample(s, uv + texel * float2(-1, -1)).rgb, e = src.Sample(s, uv + texel * float2(1, -1)).rgb;
    float3 f = src.Sample(s, uv + texel * float2(-2, 0)).rgb, g = src.Sample(s, uv).rgb, h = src.Sample(s, uv + texel * float2(2, 0)).rgb;
    float3 i = src.Sample(s, uv + texel * float2(-1, 1)).rgb, j = src.Sample(s, uv + texel * float2(1, 1)).rgb;
    float3 k = src.Sample(s, uv + texel * float2(-2, 2)).rgb, l = src.Sample(s, uv + texel * float2(0, 2)).rgb, m = src.Sample(s, uv + texel * float2(2, 2)).rgb;
    float3 g0 = KarisContactPassDense((a + b + f + g) * 0.25), g1 = KarisContactPassDense((b + c + g + h) * 0.25), g2 = KarisContactPassDense((f + g + k + l) * 0.25), g3 = KarisContactPassDense((g + h + l + m) * 0.25), g4 = KarisContactPassDense((d + e + i + j) * 0.25);
    return g0 * 0.125 + g1 * 0.125 + g2 * 0.125 + g3 * 0.125 + g4 * 0.5;
}
float3 UpContactPassDense(Texture2D src, SamplerState s, float2 uv, float2 texel, float radius) {
    float4 o = texel.xyxy * float4(1, 1, -1, 0) * radius;
    float3 sum = src.Sample(s, uv - o.xy).rgb + 2 * src.Sample(s, uv - o.wy).rgb + src.Sample(s, uv + o.zy).rgb;
    sum += 2 * src.Sample(s, uv - o.xw).rgb + 4 * src.Sample(s, uv).rgb + 2 * src.Sample(s, uv + o.xw).rgb;
    sum += src.Sample(s, uv - o.zy).rgb + 2 * src.Sample(s, uv + o.wy).rgb + src.Sample(s, uv + o.xy).rgb;
    return sum * (1.0 / 16.0);
}

#define TILE_LaneCull 16
groupshared uint gMinZLaneCull, gMaxZLaneCull, gCountLaneCull;
groupshared uint gListLaneCull[512];
[numthreads(TILE_LaneCull, TILE_LaneCull, 1)]
void MainLaneCull(uint3 gid : SV_GroupID, uint3 tid : SV_GroupThreadID, uint gi : SV_GroupIndex) {
    if (gi == 0) { gMinZLaneCull = 0x7F7FFFFF; gMaxZLaneCull = 0; gCountLaneCull = 0; }
    GroupMemoryBarrierWithGroupSync();
    uint2 px = gid.xy * TILE_LaneCull + tid.xy;
    float z = gDepth.Load(int3(px, 0));
    InterlockedMin(gMinZLaneCull, asuint(z));
    InterlockedMax(gMaxZLaneCull, asuint(z));
    GroupMemoryBarrierWithGroupSync();
    float zmin = asfloat(gMinZLaneCull), zmax = asfloat(gMaxZLaneCull);
    for (uint i = gi; i < gLightCount; i += TILE_LaneCull * TILE_LaneCull) {
        Light l = gLights[i];
        float dz = l.viewPos.z;
        if (dz + l.radius < zmin || dz - l.radius > zmax) continue;
        uint slot;
        InterlockedAdd(gCountLaneCull, 1, slot);
        if (slot < 512) gListLaneCull[slot] = i;
    }
    GroupMemoryBarrierWithGroupSync();
    if (gi == 0) {
        uint tileIdx = gid.y * gTilesX + gid.x;
        gTileCounts[tileIdx] = min(gCountLaneCull, 512u);
    }
    for (uint j = gi; j < min(gCountLaneCull, 512u); j += TILE_LaneCull * TILE_LaneCull)
        gTileLights[(gid.y * gTilesX + gid.x) * 512 + j] = gListLaneCull[j];
}

#define TILE_VoiceCull 32
groupshared uint gMinZVoiceCull, gMaxZVoiceCull, gCountVoiceCull;
groupshared uint gListVoiceCull[256];
[numthreads(TILE_VoiceCull, TILE_VoiceCull, 1)]
void MainVoiceCull(uint3 gid : SV_GroupID, uint3 tid : SV_GroupThreadID, uint gi : SV_GroupIndex) {
    if (gi == 0) { gMinZVoiceCull = 0x7F7FFFFF; gMaxZVoiceCull = 0; gCountVoiceCull = 0; }
    GroupMemoryBarrierWithGroupSync();
    uint2 px = gid.xy * TILE_VoiceCull + tid.xy;
    float z = gDepth.Load(int3(px, 0));
    InterlockedMin(gMinZVoiceCull, asuint(z));
    InterlockedMax(gMaxZVoiceCull, asuint(z));
    GroupMemoryBarrierWithGroupSync();
    float zmin = asfloat(gMinZVoiceCull), zmax = asfloat(gMaxZVoiceCull);
    for (uint i = gi; i < gLightCount; i += TILE_VoiceCull * TILE_VoiceCull) {
        Light l = gLights[i];
        float dz = l.viewPos.z;
        if (dz + l.radius < zmin || dz - l.radius > zmax) continue;
        uint slot;
        InterlockedAdd(gCountVoiceCull, 1, slot);
        if (slot < 256) gListVoiceCull[slot] = i;
    }
    GroupMemoryBarrierWithGroupSync();
    if (gi == 0) {
        uint tileIdx = gid.y * gTilesX + gid.x;
        gTileCounts[tileIdx] = min(gCountVoiceCull, 256u);
    }
    for (uint j = gi; j < min(gCountVoiceCull, 256u); j += TILE_VoiceCull * TILE_VoiceCull)
        gTileLights[(gid.y * gTilesX + gid.x) * 256 + j] = gListVoiceCull[j];
}

