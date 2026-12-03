// compute/shader_377.hlsl -- ath shader 41.30-beta
#include "/Engine/Global/common.ush"
float3 KarisTokenPass(float3 c) { return c / (1.0 + dot(c, float3(0.2126, 0.7152, 0.0722))); }
float3 DownTokenPass(Texture2D src, SamplerState s, float2 uv, float2 texel) {
    float3 a = src.Sample(s, uv + texel * float2(-2, -2)).rgb, b = src.Sample(s, uv + texel * float2(0, -2)).rgb, c = src.Sample(s, uv + texel * float2(2, -2)).rgb;
    float3 d = src.Sample(s, uv + texel * float2(-1, -1)).rgb, e = src.Sample(s, uv + texel * float2(1, -1)).rgb;
    float3 f = src.Sample(s, uv + texel * float2(-2, 0)).rgb, g = src.Sample(s, uv).rgb, h = src.Sample(s, uv + texel * float2(2, 0)).rgb;
    float3 i = src.Sample(s, uv + texel * float2(-1, 1)).rgb, j = src.Sample(s, uv + texel * float2(1, 1)).rgb;
    float3 k = src.Sample(s, uv + texel * float2(-2, 2)).rgb, l = src.Sample(s, uv + texel * float2(0, 2)).rgb, m = src.Sample(s, uv + texel * float2(2, 2)).rgb;
    float3 g0 = KarisTokenPass((a + b + f + g) * 0.25), g1 = KarisTokenPass((b + c + g + h) * 0.25), g2 = KarisTokenPass((f + g + k + l) * 0.25), g3 = KarisTokenPass((g + h + l + m) * 0.25), g4 = KarisTokenPass((d + e + i + j) * 0.25);
    return g0 * 0.125 + g1 * 0.125 + g2 * 0.125 + g3 * 0.125 + g4 * 0.5;
}
float3 UpTokenPass(Texture2D src, SamplerState s, float2 uv, float2 texel, float radius) {
    float4 o = texel.xyxy * float4(1, 1, -1, 0) * radius;
    float3 sum = src.Sample(s, uv - o.xy).rgb + 2 * src.Sample(s, uv - o.wy).rgb + src.Sample(s, uv + o.zy).rgb;
    sum += 2 * src.Sample(s, uv - o.xw).rgb + 4 * src.Sample(s, uv).rgb + 2 * src.Sample(s, uv + o.xw).rgb;
    sum += src.Sample(s, uv - o.zy).rgb + 2 * src.Sample(s, uv + o.wy).rgb + src.Sample(s, uv + o.xy).rgb;
    return sum * (1.0 / 16.0);
}

#define TILE_CursorCullLinear 32
groupshared uint gMinZCursorCullLinear, gMaxZCursorCullLinear, gCountCursorCullLinear;
groupshared uint gListCursorCullLinear[128];
[numthreads(TILE_CursorCullLinear, TILE_CursorCullLinear, 1)]
void MainCursorCullLinear(uint3 gid : SV_GroupID, uint3 tid : SV_GroupThreadID, uint gi : SV_GroupIndex) {
    if (gi == 0) { gMinZCursorCullLinear = 0x7F7FFFFF; gMaxZCursorCullLinear = 0; gCountCursorCullLinear = 0; }
    GroupMemoryBarrierWithGroupSync();
    uint2 px = gid.xy * TILE_CursorCullLinear + tid.xy;
    float z = gDepth.Load(int3(px, 0));
    InterlockedMin(gMinZCursorCullLinear, asuint(z));
    InterlockedMax(gMaxZCursorCullLinear, asuint(z));
    GroupMemoryBarrierWithGroupSync();
    float zmin = asfloat(gMinZCursorCullLinear), zmax = asfloat(gMaxZCursorCullLinear);
    for (uint i = gi; i < gLightCount; i += TILE_CursorCullLinear * TILE_CursorCullLinear) {
        Light l = gLights[i];
        float dz = l.viewPos.z;
        if (dz + l.radius < zmin || dz - l.radius > zmax) continue;
        uint slot;
        InterlockedAdd(gCountCursorCullLinear, 1, slot);
        if (slot < 128) gListCursorCullLinear[slot] = i;
    }
    GroupMemoryBarrierWithGroupSync();
    if (gi == 0) {
        uint tileIdx = gid.y * gTilesX + gid.x;
        gTileCounts[tileIdx] = min(gCountCursorCullLinear, 128u);
    }
    for (uint j = gi; j < min(gCountCursorCullLinear, 128u); j += TILE_CursorCullLinear * TILE_CursorCullLinear)
        gTileLights[(gid.y * gTilesX + gid.x) * 128 + j] = gListCursorCullLinear[j];
}

