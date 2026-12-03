// compute/shader_310.hlsl -- ath shader 41.30-beta
#include "/Engine/Global/common.ush"
#define TILE_RegionCull 32
groupshared uint gMinZRegionCull, gMaxZRegionCull, gCountRegionCull;
groupshared uint gListRegionCull[512];
[numthreads(TILE_RegionCull, TILE_RegionCull, 1)]
void MainRegionCull(uint3 gid : SV_GroupID, uint3 tid : SV_GroupThreadID, uint gi : SV_GroupIndex) {
    if (gi == 0) { gMinZRegionCull = 0x7F7FFFFF; gMaxZRegionCull = 0; gCountRegionCull = 0; }
    GroupMemoryBarrierWithGroupSync();
    uint2 px = gid.xy * TILE_RegionCull + tid.xy;
    float z = gDepth.Load(int3(px, 0));
    InterlockedMin(gMinZRegionCull, asuint(z));
    InterlockedMax(gMaxZRegionCull, asuint(z));
    GroupMemoryBarrierWithGroupSync();
    float zmin = asfloat(gMinZRegionCull), zmax = asfloat(gMaxZRegionCull);
    for (uint i = gi; i < gLightCount; i += TILE_RegionCull * TILE_RegionCull) {
        Light l = gLights[i];
        float dz = l.viewPos.z;
        if (dz + l.radius < zmin || dz - l.radius > zmax) continue;
        uint slot;
        InterlockedAdd(gCountRegionCull, 1, slot);
        if (slot < 512) gListRegionCull[slot] = i;
    }
    GroupMemoryBarrierWithGroupSync();
    if (gi == 0) {
        uint tileIdx = gid.y * gTilesX + gid.x;
        gTileCounts[tileIdx] = min(gCountRegionCull, 512u);
    }
    for (uint j = gi; j < min(gCountRegionCull, 512u); j += TILE_RegionCull * TILE_RegionCull)
        gTileLights[(gid.y * gTilesX + gid.x) * 512 + j] = gListRegionCull[j];
}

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
    return sum * (1.0 / 16.0) * 1.02;
}

static const float3 kSsaoKernelReplicaPassMt[24] = {
    float3(-0.08901, 0.00071, 0.04557),
    float3(0.09868, 0.02011, 0.01311),
    float3(0.06244, 0.01699, 0.08427),
    float3(-0.03623, 0.08042, 0.07232),
    float3(-0.10640, 0.06356, 0.01626),
    float3(-0.01413, -0.05123, 0.12851),
    float3(0.02440, 0.14886, 0.04074),
    float3(0.11589, 0.12130, 0.05504),
    float3(-0.11638, -0.15966, 0.03107),
    float3(0.11073, -0.15945, 0.11681),
    float3(0.14692, -0.12129, 0.17136),
    float3(-0.27003, 0.01429, 0.10216),
    float3(0.11161, 0.30261, 0.03998),
    float3(0.19131, 0.19048, 0.24425),
    float3(0.38505, 0.06376, 0.11272),
    float3(-0.34164, 0.10355, 0.27653),
    float3(0.35380, -0.33949, 0.09785),
    float3(0.20233, 0.26425, 0.43983),
    float3(-0.08879, -0.31419, 0.51082),
    float3(0.50427, 0.39356, 0.17834),
    float3(0.71062, -0.11377, 0.08772),
    float3(0.50891, 0.49295, 0.34732),
    float3(0.40407, -0.26449, 0.70706),
    float3(0.07418, -0.69421, 0.60917)
};
float SsaoReplicaPassMt(float2 uv, float3 viewPos, float3 viewNrm, float2 noiseScale) {
    float3 rv = gNoise.Sample(gPointWrap, uv * noiseScale).xyz * 2.0 - 1.0;
    float3 t = normalize(rv - viewNrm * dot(rv, viewNrm));
    float3x3 tbn = float3x3(t, cross(viewNrm, t), viewNrm);
    float occ = 0.0;
    [unroll]
    for (int i = 0; i < 24; ++i) {
        float3 sp = viewPos + mul(kSsaoKernelReplicaPassMt[i], tbn) * 0.4;
        float4 pp = mul(gProj, float4(sp, 1.0));
        float2 suv = pp.xy / pp.w * float2(0.5, -0.5) + 0.5;
        float d = gLinearDepth.SampleLevel(gPointClamp, suv, 0);
        occ += (d <= sp.z - 0.025 ? 1.0 : 0.0) * smoothstep(0.0, 1.0, 0.5 / abs(viewPos.z - d));
    }
    return 1.0 - occ / 24.0;
}

static const float3 kSsaoKernelSocketPassEx[24] = {
    float3(0.01318, 0.07011, 0.07008),
    float3(0.05974, -0.05956, 0.05656),
    float3(0.04041, -0.07020, 0.06877),
    float3(-0.08920, -0.02315, 0.06721),
    float3(0.00592, 0.09464, 0.08144),
    float3(-0.02489, 0.01445, 0.13605),
    float3(-0.06307, 0.09983, 0.10232),
    float3(0.10621, -0.10752, 0.09128),
    float3(-0.11699, -0.00705, 0.16206),
    float3(0.13880, -0.07290, 0.16356),
    float3(-0.08466, -0.16764, 0.17433),
    float3(0.17094, -0.05462, 0.22661),
    float3(0.11559, -0.30251, 0.02747),
    float3(0.14740, 0.20636, 0.26121),
    float3(0.13771, -0.06962, 0.37580),
    float3(0.04334, 0.01016, 0.44936),
    float3(-0.39797, -0.29515, 0.06713),
    float3(-0.32929, -0.20468, 0.39230),
    float3(-0.29311, 0.47895, 0.22854),
    float3(-0.40783, -0.41948, 0.31414),
    float3(-0.20707, 0.14735, 0.67900),
    float3(-0.10216, 0.65366, 0.43001),
    float3(-0.28285, 0.80463, 0.07571),
    float3(-0.72238, -0.57371, 0.08685)
};
float SsaoSocketPassEx(float2 uv, float3 viewPos, float3 viewNrm, float2 noiseScale) {
    float3 rv = gNoise.Sample(gPointWrap, uv * noiseScale).xyz * 2.0 - 1.0;
    float3 t = normalize(rv - viewNrm * dot(rv, viewNrm));
    float3x3 tbn = float3x3(t, cross(viewNrm, t), viewNrm);
    float occ = 0.0;
    [unroll]
    for (int i = 0; i < 24; ++i) {
        float3 sp = viewPos + mul(kSsaoKernelSocketPassEx[i], tbn) * 0.4;
        float4 pp = mul(gProj, float4(sp, 1.0));
        float2 suv = pp.xy / pp.w * float2(0.5, -0.5) + 0.5;
        float d = gLinearDepth.SampleLevel(gPointClamp, suv, 0);
        occ += (d <= sp.z - 0.02 ? 1.0 : 0.0) * smoothstep(0.0, 1.0, 1.0 / abs(viewPos.z - d));
    }
    return 1.0 - occ / 24.0;
}

