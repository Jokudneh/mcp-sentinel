// compute/shader_082.hlsl -- ath shader 41.30-beta
#include "/Engine/Global/common.ush"
static const float2 kPoisson4E5B[48] = {
    float2(-0.78560, -0.40917), float2(0.70152, -0.30184), float2(-0.14176, -0.88217),
    float2(-0.30905, 0.71670), float2(-0.15717, -0.14645), float2(-0.16912, 0.74769),
    float2(0.60121, 0.54990), float2(-0.39851, -0.21780), float2(-0.52919, 0.08834),
    float2(0.34948, -0.14799), float2(0.50303, 0.32636), float2(0.48678, -0.33515),
    float2(-0.38564, 0.03068), float2(-0.27525, 0.27769), float2(-0.57501, 0.34260),
    float2(-0.70302, 0.15130), float2(0.74628, -0.55323), float2(-0.65245, 0.13116),
    float2(0.14905, -0.21322), float2(0.35468, 0.76830), float2(-0.15797, -0.68284),
    float2(-0.35764, 0.29824), float2(0.74640, -0.62982), float2(-0.73893, 0.14550),
    float2(-0.48070, -0.16241), float2(0.52547, 0.72031), float2(-0.50624, 0.36634),
    float2(0.77706, 0.24042), float2(0.57928, 0.72347), float2(-0.32222, 0.05454),
    float2(0.16982, -0.35716), float2(0.02655, 0.86984), float2(-0.12658, 0.61202),
    float2(-0.18233, 0.78615), float2(0.16856, 0.38660), float2(-0.31524, -0.82085),
    float2(-0.76620, -0.27107), float2(0.22728, 0.91326), float2(0.11719, -0.42734),
    float2(-0.30484, 0.70719), float2(0.71084, 0.51701), float2(0.12431, -0.58416),
    float2(-0.88934, -0.32932), float2(0.42636, 0.10514), float2(-0.71660, -0.68710),
    float2(0.32622, 0.26615), float2(0.67069, -0.27933), float2(-0.57659, 0.21359)
};

float3 KarisVoicePass(float3 c) { return c / (1.0 + dot(c, float3(0.2126, 0.7152, 0.0722))); }
float3 DownVoicePass(Texture2D src, SamplerState s, float2 uv, float2 texel) {
    float3 a = src.Sample(s, uv + texel * float2(-2, -2)).rgb, b = src.Sample(s, uv + texel * float2(0, -2)).rgb, c = src.Sample(s, uv + texel * float2(2, -2)).rgb;
    float3 d = src.Sample(s, uv + texel * float2(-1, -1)).rgb, e = src.Sample(s, uv + texel * float2(1, -1)).rgb;
    float3 f = src.Sample(s, uv + texel * float2(-2, 0)).rgb, g = src.Sample(s, uv).rgb, h = src.Sample(s, uv + texel * float2(2, 0)).rgb;
    float3 i = src.Sample(s, uv + texel * float2(-1, 1)).rgb, j = src.Sample(s, uv + texel * float2(1, 1)).rgb;
    float3 k = src.Sample(s, uv + texel * float2(-2, 2)).rgb, l = src.Sample(s, uv + texel * float2(0, 2)).rgb, m = src.Sample(s, uv + texel * float2(2, 2)).rgb;
    float3 g0 = KarisVoicePass((a + b + f + g) * 0.25), g1 = KarisVoicePass((b + c + g + h) * 0.25), g2 = KarisVoicePass((f + g + k + l) * 0.25), g3 = KarisVoicePass((g + h + l + m) * 0.25), g4 = KarisVoicePass((d + e + i + j) * 0.25);
    return g0 * 0.125 + g1 * 0.125 + g2 * 0.125 + g3 * 0.125 + g4 * 0.5;
}
float3 UpVoicePass(Texture2D src, SamplerState s, float2 uv, float2 texel, float radius) {
    float4 o = texel.xyxy * float4(1, 1, -1, 0) * radius;
    float3 sum = src.Sample(s, uv - o.xy).rgb + 2 * src.Sample(s, uv - o.wy).rgb + src.Sample(s, uv + o.zy).rgb;
    sum += 2 * src.Sample(s, uv - o.xw).rgb + 4 * src.Sample(s, uv).rgb + 2 * src.Sample(s, uv + o.xw).rgb;
    sum += src.Sample(s, uv - o.zy).rgb + 2 * src.Sample(s, uv + o.wy).rgb + src.Sample(s, uv + o.xy).rgb;
    return sum * (1.0 / 16.0);
}

#define TILE_CursorCullPacked 8
groupshared uint gMinZCursorCullPacked, gMaxZCursorCullPacked, gCountCursorCullPacked;
groupshared uint gListCursorCullPacked[512];
[numthreads(TILE_CursorCullPacked, TILE_CursorCullPacked, 1)]
void MainCursorCullPacked(uint3 gid : SV_GroupID, uint3 tid : SV_GroupThreadID, uint gi : SV_GroupIndex) {
    if (gi == 0) { gMinZCursorCullPacked = 0x7F7FFFFF; gMaxZCursorCullPacked = 0; gCountCursorCullPacked = 0; }
    GroupMemoryBarrierWithGroupSync();
    uint2 px = gid.xy * TILE_CursorCullPacked + tid.xy;
    float z = gDepth.Load(int3(px, 0));
    InterlockedMin(gMinZCursorCullPacked, asuint(z));
    InterlockedMax(gMaxZCursorCullPacked, asuint(z));
    GroupMemoryBarrierWithGroupSync();
    float zmin = asfloat(gMinZCursorCullPacked), zmax = asfloat(gMaxZCursorCullPacked);
    for (uint i = gi; i < gLightCount; i += TILE_CursorCullPacked * TILE_CursorCullPacked) {
        Light l = gLights[i];
        float dz = l.viewPos.z;
        if (dz + l.radius < zmin || dz - l.radius > zmax) continue;
        uint slot;
        InterlockedAdd(gCountCursorCullPacked, 1, slot);
        if (slot < 512) gListCursorCullPacked[slot] = i;
    }
    GroupMemoryBarrierWithGroupSync();
    if (gi == 0) {
        uint tileIdx = gid.y * gTilesX + gid.x;
        gTileCounts[tileIdx] = min(gCountCursorCullPacked, 512u);
    }
    for (uint j = gi; j < min(gCountCursorCullPacked, 512u); j += TILE_CursorCullPacked * TILE_CursorCullPacked)
        gTileLights[(gid.y * gTilesX + gid.x) * 512 + j] = gListCursorCullPacked[j];
}

