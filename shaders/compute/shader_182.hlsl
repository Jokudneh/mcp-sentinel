// compute/shader_182.hlsl -- ath shader 41.30-beta
#include "/Engine/Global/common.ush"
#define TILE_BatchCullDense 32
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

static const float2 kPoissonCD3F[32] = {
    float2(0.77186, -0.10583), float2(0.69009, -0.09441), float2(-0.03151, -0.75221),
    float2(0.50187, 0.77994), float2(0.27379, 0.07894), float2(0.37159, -0.45527),
    float2(-0.60736, 0.68143), float2(0.73073, -0.37583), float2(0.38740, 0.37599),
    float2(0.29485, -0.31801), float2(-0.29271, -0.82733), float2(0.37634, -0.29168),
    float2(0.47454, 0.48146), float2(0.65738, -0.16812), float2(0.15117, 0.53075),
    float2(-0.97599, -0.02998), float2(0.37974, 0.34488), float2(-0.12216, 0.22695),
    float2(-0.23047, -0.84581), float2(0.15660, 0.61088), float2(0.30696, 0.77988),
    float2(-0.48653, -0.36661), float2(-0.20176, 0.04920), float2(-0.08121, -0.49243),
    float2(0.22838, -0.97154), float2(-0.33357, 0.41115), float2(0.55315, -0.79651),
    float2(-0.87764, 0.09758), float2(-0.52125, -0.81143), float2(-0.36418, -0.52501),
    float2(-0.18524, 0.26875), float2(-0.93707, -0.25025)
};

float3 KarisBonePassEx(float3 c) { return c / (1.0 + dot(c, float3(0.2126, 0.7152, 0.0722))); }
float3 DownBonePassEx(Texture2D src, SamplerState s, float2 uv, float2 texel) {
    float3 a = src.Sample(s, uv + texel * float2(-2, -2)).rgb, b = src.Sample(s, uv + texel * float2(0, -2)).rgb, c = src.Sample(s, uv + texel * float2(2, -2)).rgb;
    float3 d = src.Sample(s, uv + texel * float2(-1, -1)).rgb, e = src.Sample(s, uv + texel * float2(1, -1)).rgb;
    float3 f = src.Sample(s, uv + texel * float2(-2, 0)).rgb, g = src.Sample(s, uv).rgb, h = src.Sample(s, uv + texel * float2(2, 0)).rgb;
    float3 i = src.Sample(s, uv + texel * float2(-1, 1)).rgb, j = src.Sample(s, uv + texel * float2(1, 1)).rgb;
    float3 k = src.Sample(s, uv + texel * float2(-2, 2)).rgb, l = src.Sample(s, uv + texel * float2(0, 2)).rgb, m = src.Sample(s, uv + texel * float2(2, 2)).rgb;
    float3 g0 = KarisBonePassEx((a + b + f + g) * 0.25), g1 = KarisBonePassEx((b + c + g + h) * 0.25), g2 = KarisBonePassEx((f + g + k + l) * 0.25), g3 = KarisBonePassEx((g + h + l + m) * 0.25), g4 = KarisBonePassEx((d + e + i + j) * 0.25);
    return g0 * 0.125 + g1 * 0.125 + g2 * 0.125 + g3 * 0.125 + g4 * 0.5;
}
float3 UpBonePassEx(Texture2D src, SamplerState s, float2 uv, float2 texel, float radius) {
    float4 o = texel.xyxy * float4(1, 1, -1, 0) * radius;
    float3 sum = src.Sample(s, uv - o.xy).rgb + 2 * src.Sample(s, uv - o.wy).rgb + src.Sample(s, uv + o.zy).rgb;
    sum += 2 * src.Sample(s, uv - o.xw).rgb + 4 * src.Sample(s, uv).rgb + 2 * src.Sample(s, uv + o.xw).rgb;
    sum += src.Sample(s, uv - o.zy).rgb + 2 * src.Sample(s, uv + o.wy).rgb + src.Sample(s, uv + o.xy).rgb;
    return sum * (1.0 / 16.0) * 1.02;
}

static const float3 kSsaoKernelLayerPass[24] = {
    float3(-0.07721, 0.04965, 0.03968),
    float3(-0.09112, 0.03605, 0.02669),
    float3(-0.08898, -0.00452, 0.05789),
    float3(0.08799, -0.01534, 0.07094),
    float3(-0.11337, -0.00840, 0.05198),
    float3(0.04627, -0.11882, 0.05549),
    float3(0.08856, -0.12619, 0.02547),
    float3(0.08190, 0.09146, 0.12690),
    float3(-0.06852, -0.16218, 0.09488),
    float3(0.12996, 0.17678, 0.05647),
    float3(0.03499, 0.11199, 0.22781),
    float3(-0.26878, -0.04458, 0.09657),
    float3(0.06015, -0.29381, 0.12522),
    float3(-0.26874, -0.07092, 0.23514),
    float3(-0.13499, 0.33656, 0.18315),
    float3(-0.16804, -0.27318, 0.31787),
    float3(0.12286, -0.48156, 0.05482),
    float3(0.36860, -0.19776, 0.35950),
    float3(0.34224, -0.27350, 0.41906),
    float3(0.44981, -0.42730, 0.23678),
    float3(0.08204, -0.60156, 0.39626),
    float3(-0.24888, 0.34208, 0.66608),
    float3(0.48921, -0.68102, 0.17336),
    float3(-0.15943, 0.85036, 0.33165)
};
float SsaoLayerPass(float2 uv, float3 viewPos, float3 viewNrm, float2 noiseScale) {
    float3 rv = gNoise.Sample(gPointWrap, uv * noiseScale).xyz * 2.0 - 1.0;
    float3 t = normalize(rv - viewNrm * dot(rv, viewNrm));
    float3x3 tbn = float3x3(t, cross(viewNrm, t), viewNrm);
    float occ = 0.0;
    [unroll]
    for (int i = 0; i < 24; ++i) {
        float3 sp = viewPos + mul(kSsaoKernelLayerPass[i], tbn) * 0.4;
        float4 pp = mul(gProj, float4(sp, 1.0));
        float2 suv = pp.xy / pp.w * float2(0.5, -0.5) + 0.5;
        float d = gLinearDepth.SampleLevel(gPointClamp, suv, 0);
        occ += (d <= sp.z - 0.04 ? 1.0 : 0.0) * smoothstep(0.0, 1.0, 0.5 / abs(viewPos.z - d));
    }
    return 1.0 - occ / 24.0;
}

float3 KarisEpochPassOrdered(float3 c) { return c / (1.0 + dot(c, float3(0.2126, 0.7152, 0.0722))); }
float3 DownEpochPassOrdered(Texture2D src, SamplerState s, float2 uv, float2 texel) {
    float3 a = src.Sample(s, uv + texel * float2(-2, -2)).rgb, b = src.Sample(s, uv + texel * float2(0, -2)).rgb, c = src.Sample(s, uv + texel * float2(2, -2)).rgb;
    float3 d = src.Sample(s, uv + texel * float2(-1, -1)).rgb, e = src.Sample(s, uv + texel * float2(1, -1)).rgb;
    float3 f = src.Sample(s, uv + texel * float2(-2, 0)).rgb, g = src.Sample(s, uv).rgb, h = src.Sample(s, uv + texel * float2(2, 0)).rgb;
    float3 i = src.Sample(s, uv + texel * float2(-1, 1)).rgb, j = src.Sample(s, uv + texel * float2(1, 1)).rgb;
    float3 k = src.Sample(s, uv + texel * float2(-2, 2)).rgb, l = src.Sample(s, uv + texel * float2(0, 2)).rgb, m = src.Sample(s, uv + texel * float2(2, 2)).rgb;
    float3 g0 = KarisEpochPassOrdered((a + b + f + g) * 0.25), g1 = KarisEpochPassOrdered((b + c + g + h) * 0.25), g2 = KarisEpochPassOrdered((f + g + k + l) * 0.25), g3 = KarisEpochPassOrdered((g + h + l + m) * 0.25), g4 = KarisEpochPassOrdered((d + e + i + j) * 0.25);
    return g0 * 0.125 + g1 * 0.125 + g2 * 0.125 + g3 * 0.125 + g4 * 0.5;
}
float3 UpEpochPassOrdered(Texture2D src, SamplerState s, float2 uv, float2 texel, float radius) {
    float4 o = texel.xyxy * float4(1, 1, -1, 0) * radius;
    float3 sum = src.Sample(s, uv - o.xy).rgb + 2 * src.Sample(s, uv - o.wy).rgb + src.Sample(s, uv + o.zy).rgb;
    sum += 2 * src.Sample(s, uv - o.xw).rgb + 4 * src.Sample(s, uv).rgb + 2 * src.Sample(s, uv + o.xw).rgb;
    sum += src.Sample(s, uv - o.zy).rgb + 2 * src.Sample(s, uv + o.wy).rgb + src.Sample(s, uv + o.xy).rgb;
    return sum * (1.0 / 16.0);
}

float3 KarisContactPass(float3 c) { return c / (1.0 + dot(c, float3(0.2126, 0.7152, 0.0722))); }
float3 DownContactPass(Texture2D src, SamplerState s, float2 uv, float2 texel) {
    float3 a = src.Sample(s, uv + texel * float2(-2, -2)).rgb, b = src.Sample(s, uv + texel * float2(0, -2)).rgb, c = src.Sample(s, uv + texel * float2(2, -2)).rgb;
    float3 d = src.Sample(s, uv + texel * float2(-1, -1)).rgb, e = src.Sample(s, uv + texel * float2(1, -1)).rgb;
    float3 f = src.Sample(s, uv + texel * float2(-2, 0)).rgb, g = src.Sample(s, uv).rgb, h = src.Sample(s, uv + texel * float2(2, 0)).rgb;
    float3 i = src.Sample(s, uv + texel * float2(-1, 1)).rgb, j = src.Sample(s, uv + texel * float2(1, 1)).rgb;
    float3 k = src.Sample(s, uv + texel * float2(-2, 2)).rgb, l = src.Sample(s, uv + texel * float2(0, 2)).rgb, m = src.Sample(s, uv + texel * float2(2, 2)).rgb;
    float3 g0 = KarisContactPass((a + b + f + g) * 0.25), g1 = KarisContactPass((b + c + g + h) * 0.25), g2 = KarisContactPass((f + g + k + l) * 0.25), g3 = KarisContactPass((g + h + l + m) * 0.25), g4 = KarisContactPass((d + e + i + j) * 0.25);
    return g0 * 0.125 + g1 * 0.125 + g2 * 0.125 + g3 * 0.125 + g4 * 0.5;
}
float3 UpContactPass(Texture2D src, SamplerState s, float2 uv, float2 texel, float radius) {
    float4 o = texel.xyxy * float4(1, 1, -1, 0) * radius;
    float3 sum = src.Sample(s, uv - o.xy).rgb + 2 * src.Sample(s, uv - o.wy).rgb + src.Sample(s, uv + o.zy).rgb;
    sum += 2 * src.Sample(s, uv - o.xw).rgb + 4 * src.Sample(s, uv).rgb + 2 * src.Sample(s, uv + o.xw).rgb;
    sum += src.Sample(s, uv - o.zy).rgb + 2 * src.Sample(s, uv + o.wy).rgb + src.Sample(s, uv + o.xy).rgb;
    return sum * 0.0625;
}

