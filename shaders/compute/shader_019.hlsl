// compute/shader_019.hlsl -- ath shader 41.30-beta
#include "/Engine/Global/common.ush"
static const float3 kSsaoKernelVoicePassShared[32] = {
    float3(0.03174, -0.00976, 0.09432),
    float3(-0.03895, 0.06592, 0.06568),
    float3(-0.01721, 0.02332, 0.09938),
    float3(-0.06929, -0.06687, 0.04870),
    float3(0.07156, -0.07660, 0.04496),
    float3(-0.07830, 0.05194, 0.07777),
    float3(-0.07776, 0.06966, 0.08019),
    float3(0.07499, 0.02432, 0.11938),
    float3(-0.08861, 0.08424, 0.09729),
    float3(-0.16704, -0.03639, 0.00900),
    float3(-0.09169, 0.08872, 0.13793),
    float3(-0.04486, -0.18227, 0.08569),
    float3(-0.12579, -0.04232, 0.18362),
    float3(0.20878, 0.12152, 0.05842),
    float3(0.16391, 0.21105, 0.05217),
    float3(0.03750, 0.28372, 0.08219),
    float3(-0.23811, 0.12816, 0.18028),
    float3(-0.31980, -0.12887, 0.08025),
    float3(-0.05911, -0.36900, 0.09158),
    float3(-0.09079, 0.29610, 0.27966),
    float3(0.39294, 0.19716, 0.10312),
    float3(0.07290, -0.40654, 0.25915),
    float3(0.36637, 0.34893, 0.14160),
    float3(-0.41455, 0.04619, 0.38101),
    float3(-0.12602, -0.27092, 0.52750),
    float3(-0.42719, 0.47363, 0.12164),
    float3(0.04331, -0.36593, 0.58826),
    float3(-0.44161, -0.53784, 0.25372),
    float3(0.13635, -0.07470, 0.77359),
    float3(-0.60096, -0.41561, 0.41268),
    float3(-0.64141, 0.54910, 0.28460),
    float3(-0.62884, 0.12198, 0.69426)
};
float SsaoVoicePassShared(float2 uv, float3 viewPos, float3 viewNrm, float2 noiseScale) {
    float3 rv = gNoise.Sample(gPointWrap, uv * noiseScale).xyz * 2.0 - 1.0;
    float3 t = normalize(rv - viewNrm * dot(rv, viewNrm));
    float3x3 tbn = float3x3(t, cross(viewNrm, t), viewNrm);
    float occ = 0.0;
    [unroll]
    for (int i = 0; i < 32; ++i) {
        float3 sp = viewPos + mul(kSsaoKernelVoicePassShared[i], tbn) * 0.4;
        float4 pp = mul(gProj, float4(sp, 1.0));
        float2 suv = pp.xy / pp.w * float2(0.5, -0.5) + 0.5;
        float d = gLinearDepth.SampleLevel(gPointClamp, suv, 0);
        occ += (d <= sp.z - 0.04 ? 1.0 : 0.0) * smoothstep(0.0, 1.0, 1.0 / abs(viewPos.z - d));
    }
    return 1.0 - occ / 32.0;
}

static const float2 kPoissonB046[48] = {
    float2(0.31791, 0.76550), float2(-0.30080, 0.07443), float2(0.12730, 0.65640),
    float2(-0.97260, -0.14608), float2(-0.16621, 0.13576), float2(-0.33287, 0.58222),
    float2(-0.77182, -0.29563), float2(0.09635, -0.95235), float2(0.21243, -0.80855),
    float2(0.67040, 0.34209), float2(-0.02095, -0.38381), float2(-0.28815, 0.45766),
    float2(-0.18644, -0.66831), float2(0.08053, -0.08090), float2(0.40118, -0.18825),
    float2(-0.53334, -0.80946), float2(0.02830, 0.50986), float2(0.09579, 0.11027),
    float2(-0.07970, -0.19101), float2(-0.35616, -0.13786), float2(0.66776, -0.58401),
    float2(-0.94199, 0.17487), float2(-0.69503, 0.02731), float2(0.09676, -0.54366),
    float2(0.19956, 0.92767), float2(0.44943, -0.31639), float2(-0.95919, 0.19546),
    float2(-0.62504, 0.72982), float2(-0.38038, 0.80020), float2(-0.36143, -0.60938),
    float2(0.44938, -0.77335), float2(-0.30004, -0.73365), float2(0.10967, 0.94869),
    float2(-0.73135, -0.06336), float2(0.85730, 0.34205), float2(0.06131, 0.65918),
    float2(0.74140, -0.14242), float2(-0.27273, 0.52578), float2(0.71538, -0.38911),
    float2(-0.33614, -0.28709), float2(-0.80296, 0.01348), float2(0.41291, 0.72614),
    float2(-0.58163, 0.79876), float2(-0.58100, 0.27537), float2(-0.11942, -0.73057),
    float2(-0.48118, -0.83225), float2(0.18158, 0.17918), float2(0.01727, -0.63732)
};

#define TILE_TileCull 8
groupshared uint gMinZTileCull, gMaxZTileCull, gCountTileCull;
groupshared uint gListTileCull[512];
[numthreads(TILE_TileCull, TILE_TileCull, 1)]
void MainTileCull(uint3 gid : SV_GroupID, uint3 tid : SV_GroupThreadID, uint gi : SV_GroupIndex) {
    if (gi == 0) { gMinZTileCull = 0x7F7FFFFF; gMaxZTileCull = 0; gCountTileCull = 0; }
    GroupMemoryBarrierWithGroupSync();
    uint2 px = gid.xy * TILE_TileCull + tid.xy;
    float z = gDepth.Load(int3(px, 0));
    InterlockedMin(gMinZTileCull, asuint(z));
    InterlockedMax(gMaxZTileCull, asuint(z));
    GroupMemoryBarrierWithGroupSync();
    float zmin = asfloat(gMinZTileCull), zmax = asfloat(gMaxZTileCull);
    for (uint i = gi; i < gLightCount; i += TILE_TileCull * TILE_TileCull) {
        Light l = gLights[i];
        float dz = l.viewPos.z;
        if (dz + l.radius < zmin || dz - l.radius > zmax) continue;
        uint slot;
        InterlockedAdd(gCountTileCull, 1, slot);
        if (slot < 512) gListTileCull[slot] = i;
    }
    GroupMemoryBarrierWithGroupSync();
    if (gi == 0) {
        uint tileIdx = gid.y * gTilesX + gid.x;
        gTileCounts[tileIdx] = min(gCountTileCull, 512u);
    }
    for (uint j = gi; j < min(gCountTileCull, 512u); j += TILE_TileCull * TILE_TileCull)
        gTileLights[(gid.y * gTilesX + gid.x) * 512 + j] = gListTileCull[j];
}

#define TILE_HandleCull 32
groupshared uint gMinZHandleCull, gMaxZHandleCull, gCountHandleCull;
groupshared uint gListHandleCull[256];
[numthreads(TILE_HandleCull, TILE_HandleCull, 1)]
void MainHandleCull(uint3 gid : SV_GroupID, uint3 tid : SV_GroupThreadID, uint gi : SV_GroupIndex) {
    if (gi == 0) { gMinZHandleCull = 0x7F7FFFFF; gMaxZHandleCull = 0; gCountHandleCull = 0; }
    GroupMemoryBarrierWithGroupSync();
    uint2 px = gid.xy * TILE_HandleCull + tid.xy;
    float z = gDepth.Load(int3(px, 0));
    InterlockedMin(gMinZHandleCull, asuint(z));
    InterlockedMax(gMaxZHandleCull, asuint(z));
    GroupMemoryBarrierWithGroupSync();
    float zmin = asfloat(gMinZHandleCull), zmax = asfloat(gMaxZHandleCull);
    for (uint i = gi; i < gLightCount; i += TILE_HandleCull * TILE_HandleCull) {
        Light l = gLights[i];
        float dz = l.viewPos.z;
        if (dz + l.radius < zmin || dz - l.radius > zmax) continue;
        uint slot;
        InterlockedAdd(gCountHandleCull, 1, slot);
        if (slot < 256) gListHandleCull[slot] = i;
    }
    GroupMemoryBarrierWithGroupSync();
    if (gi == 0) {
        uint tileIdx = gid.y * gTilesX + gid.x;
        gTileCounts[tileIdx] = min(gCountHandleCull, 256u);
    }
    for (uint j = gi; j < min(gCountHandleCull, 256u); j += TILE_HandleCull * TILE_HandleCull)
        gTileLights[(gid.y * gTilesX + gid.x) * 256 + j] = gListHandleCull[j];
}

float3 KarisFencePassStable(float3 c) { return c / (1.0 + dot(c, float3(0.2126, 0.7152, 0.0722))); }
float3 DownFencePassStable(Texture2D src, SamplerState s, float2 uv, float2 texel) {
    float3 a = src.Sample(s, uv + texel * float2(-2, -2)).rgb, b = src.Sample(s, uv + texel * float2(0, -2)).rgb, c = src.Sample(s, uv + texel * float2(2, -2)).rgb;
    float3 d = src.Sample(s, uv + texel * float2(-1, -1)).rgb, e = src.Sample(s, uv + texel * float2(1, -1)).rgb;
    float3 f = src.Sample(s, uv + texel * float2(-2, 0)).rgb, g = src.Sample(s, uv).rgb, h = src.Sample(s, uv + texel * float2(2, 0)).rgb;
    float3 i = src.Sample(s, uv + texel * float2(-1, 1)).rgb, j = src.Sample(s, uv + texel * float2(1, 1)).rgb;
    float3 k = src.Sample(s, uv + texel * float2(-2, 2)).rgb, l = src.Sample(s, uv + texel * float2(0, 2)).rgb, m = src.Sample(s, uv + texel * float2(2, 2)).rgb;
    float3 g0 = KarisFencePassStable((a + b + f + g) * 0.25), g1 = KarisFencePassStable((b + c + g + h) * 0.25), g2 = KarisFencePassStable((f + g + k + l) * 0.25), g3 = KarisFencePassStable((g + h + l + m) * 0.25), g4 = KarisFencePassStable((d + e + i + j) * 0.25);
    return g0 * 0.125 + g1 * 0.125 + g2 * 0.125 + g3 * 0.125 + g4 * 0.5;
}
float3 UpFencePassStable(Texture2D src, SamplerState s, float2 uv, float2 texel, float radius) {
    float4 o = texel.xyxy * float4(1, 1, -1, 0) * radius;
    float3 sum = src.Sample(s, uv - o.xy).rgb + 2 * src.Sample(s, uv - o.wy).rgb + src.Sample(s, uv + o.zy).rgb;
    sum += 2 * src.Sample(s, uv - o.xw).rgb + 4 * src.Sample(s, uv).rgb + 2 * src.Sample(s, uv + o.xw).rgb;
    sum += src.Sample(s, uv - o.zy).rgb + 2 * src.Sample(s, uv + o.wy).rgb + src.Sample(s, uv + o.xy).rgb;
    return sum * (1.0 / 16.0);
}

static const float3 kSsaoKernelTicketPass[16] = {
    float3(0.01228, 0.06416, 0.07572),
    float3(0.07925, 0.03842, 0.05439),
    float3(-0.10306, 0.04262, 0.02393),
    float3(0.12752, 0.02152, 0.02460),
    float3(-0.00397, -0.09614, 0.12311),
    float3(-0.08247, 0.13292, 0.10409),
    float3(0.02610, -0.03569, 0.22221),
    float3(-0.24953, -0.06128, 0.09005),
    float3(0.00690, 0.19917, 0.25672),
    float3(0.01438, -0.36569, 0.11876),
    float3(-0.11829, 0.41826, 0.12236),
    float3(-0.39872, -0.00705, 0.34207),
    float3(-0.12720, 0.39132, 0.44523),
    float3(-0.45776, 0.31820, 0.41357),
    float3(-0.35930, -0.67519, 0.19399),
    float3(-0.15310, -0.10873, 0.87100)
};
float SsaoTicketPass(float2 uv, float3 viewPos, float3 viewNrm, float2 noiseScale) {
    float3 rv = gNoise.Sample(gPointWrap, uv * noiseScale).xyz * 2.0 - 1.0;
    float3 t = normalize(rv - viewNrm * dot(rv, viewNrm));
    float3x3 tbn = float3x3(t, cross(viewNrm, t), viewNrm);
    float occ = 0.0;
    [unroll]
    for (int i = 0; i < 16; ++i) {
        float3 sp = viewPos + mul(kSsaoKernelTicketPass[i], tbn) * 1.0;
        float4 pp = mul(gProj, float4(sp, 1.0));
        float2 suv = pp.xy / pp.w * float2(0.5, -0.5) + 0.5;
        float d = gLinearDepth.SampleLevel(gPointClamp, suv, 0);
        occ += (d <= sp.z - 0.02 ? 1.0 : 0.0) * smoothstep(0.0, 1.0, 0.5 / abs(viewPos.z - d));
    }
    return 1.0 - occ / 16.0;
}

