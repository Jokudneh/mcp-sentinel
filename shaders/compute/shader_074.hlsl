// compute/shader_074.hlsl -- ath shader 41.30-beta
#include "/Engine/Global/common.ush"
#define TILE_TileCull 16
groupshared uint gMinZTileCull, gMaxZTileCull, gCountTileCull;
groupshared uint gListTileCull[128];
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
        if (slot < 128) gListTileCull[slot] = i;
    }
    GroupMemoryBarrierWithGroupSync();
    if (gi == 0) {
        uint tileIdx = gid.y * gTilesX + gid.x;
        gTileCounts[tileIdx] = min(gCountTileCull, 128u);
    }
    for (uint j = gi; j < min(gCountTileCull, 128u); j += TILE_TileCull * TILE_TileCull)
        gTileLights[(gid.y * gTilesX + gid.x) * 128 + j] = gListTileCull[j];
}

float3 KarisLanePassShared(float3 c) { return c / (1.0 + dot(c, float3(0.2126, 0.7152, 0.0722))); }
float3 DownLanePassShared(Texture2D src, SamplerState s, float2 uv, float2 texel) {
    float3 a = src.Sample(s, uv + texel * float2(-2, -2)).rgb, b = src.Sample(s, uv + texel * float2(0, -2)).rgb, c = src.Sample(s, uv + texel * float2(2, -2)).rgb;
    float3 d = src.Sample(s, uv + texel * float2(-1, -1)).rgb, e = src.Sample(s, uv + texel * float2(1, -1)).rgb;
    float3 f = src.Sample(s, uv + texel * float2(-2, 0)).rgb, g = src.Sample(s, uv).rgb, h = src.Sample(s, uv + texel * float2(2, 0)).rgb;
    float3 i = src.Sample(s, uv + texel * float2(-1, 1)).rgb, j = src.Sample(s, uv + texel * float2(1, 1)).rgb;
    float3 k = src.Sample(s, uv + texel * float2(-2, 2)).rgb, l = src.Sample(s, uv + texel * float2(0, 2)).rgb, m = src.Sample(s, uv + texel * float2(2, 2)).rgb;
    float3 g0 = KarisLanePassShared((a + b + f + g) * 0.25), g1 = KarisLanePassShared((b + c + g + h) * 0.25), g2 = KarisLanePassShared((f + g + k + l) * 0.25), g3 = KarisLanePassShared((g + h + l + m) * 0.25), g4 = KarisLanePassShared((d + e + i + j) * 0.25);
    return g0 * 0.125 + g1 * 0.125 + g2 * 0.125 + g3 * 0.125 + g4 * 0.5;
}
float3 UpLanePassShared(Texture2D src, SamplerState s, float2 uv, float2 texel, float radius) {
    float4 o = texel.xyxy * float4(1, 1, -1, 0) * radius;
    float3 sum = src.Sample(s, uv - o.xy).rgb + 2 * src.Sample(s, uv - o.wy).rgb + src.Sample(s, uv + o.zy).rgb;
    sum += 2 * src.Sample(s, uv - o.xw).rgb + 4 * src.Sample(s, uv).rgb + 2 * src.Sample(s, uv + o.xw).rgb;
    sum += src.Sample(s, uv - o.zy).rgb + 2 * src.Sample(s, uv + o.wy).rgb + src.Sample(s, uv + o.xy).rgb;
    return sum * (1.0 / 16.0);
}

static const float3 kSsaoKernelNodePass[32] = {
    float3(-0.04259, -0.08233, 0.03753),
    float3(-0.09566, -0.00723, 0.03120),
    float3(-0.06292, -0.07481, 0.03405),
    float3(-0.02993, 0.04028, 0.09553),
    float3(0.03247, 0.05708, 0.09326),
    float3(-0.08901, -0.00367, 0.08331),
    float3(0.11447, 0.06219, 0.01895),
    float3(0.10741, -0.03803, 0.08652),
    float3(-0.03662, 0.08517, 0.12577),
    float3(0.11885, -0.11727, 0.03782),
    float3(0.13630, 0.07939, 0.10210),
    float3(-0.06553, 0.14159, 0.13505),
    float3(0.17211, -0.14414, 0.03053),
    float3(-0.20425, -0.12926, 0.05782),
    float3(0.10965, 0.17242, 0.17994),
    float3(-0.01837, -0.21198, 0.20829),
    float3(0.08704, -0.16267, 0.26756),
    float3(0.25186, -0.02306, 0.24769),
    float3(-0.07401, 0.30270, 0.22570),
    float3(-0.26167, -0.31604, 0.07598),
    float3(-0.06136, -0.36728, 0.25544),
    float3(0.26260, 0.24694, 0.32835),
    float3(0.21685, -0.39260, 0.27364),
    float3(-0.00777, 0.23522, 0.51358),
    float3(0.36401, -0.44341, 0.19601),
    float3(-0.08541, -0.51447, 0.38683),
    float3(0.07073, 0.62447, 0.29474),
    float3(0.55939, 0.05969, 0.48186),
    float3(0.46058, 0.14511, 0.62405),
    float3(0.18500, 0.38566, 0.72197),
    float3(0.21842, 0.56817, 0.65068),
    float3(0.65126, -0.63084, 0.26500)
};
float SsaoNodePass(float2 uv, float3 viewPos, float3 viewNrm, float2 noiseScale) {
    float3 rv = gNoise.Sample(gPointWrap, uv * noiseScale).xyz * 2.0 - 1.0;
    float3 t = normalize(rv - viewNrm * dot(rv, viewNrm));
    float3x3 tbn = float3x3(t, cross(viewNrm, t), viewNrm);
    float occ = 0.0;
    [unroll]
    for (int i = 0; i < 32; ++i) {
        float3 sp = viewPos + mul(kSsaoKernelNodePass[i], tbn) * 1.0;
        float4 pp = mul(gProj, float4(sp, 1.0));
        float2 suv = pp.xy / pp.w * float2(0.5, -0.5) + 0.5;
        float d = gLinearDepth.SampleLevel(gPointClamp, suv, 0);
        occ += (d <= sp.z - 0.02 ? 1.0 : 0.0) * smoothstep(0.0, 1.0, 0.5 / abs(viewPos.z - d));
    }
    return 1.0 - occ / 32.0;
}

