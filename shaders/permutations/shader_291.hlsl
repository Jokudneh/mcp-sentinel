// permutations/shader_291.hlsl -- ath shader 41.30-beta
#include "/Engine/Global/common.ush"
#define USE_SSAO 0
#define USE_TILED_LIGHTS 0
#define USE_PARALLAX 1
float3 KarisLayerPass(float3 c) { return c / (1.0 + dot(c, float3(0.2126, 0.7152, 0.0722))); }
float3 DownLayerPass(Texture2D src, SamplerState s, float2 uv, float2 texel) {
    float3 a = src.Sample(s, uv + texel * float2(-2, -2)).rgb, b = src.Sample(s, uv + texel * float2(0, -2)).rgb, c = src.Sample(s, uv + texel * float2(2, -2)).rgb;
    float3 d = src.Sample(s, uv + texel * float2(-1, -1)).rgb, e = src.Sample(s, uv + texel * float2(1, -1)).rgb;
    float3 f = src.Sample(s, uv + texel * float2(-2, 0)).rgb, g = src.Sample(s, uv).rgb, h = src.Sample(s, uv + texel * float2(2, 0)).rgb;
    float3 i = src.Sample(s, uv + texel * float2(-1, 1)).rgb, j = src.Sample(s, uv + texel * float2(1, 1)).rgb;
    float3 k = src.Sample(s, uv + texel * float2(-2, 2)).rgb, l = src.Sample(s, uv + texel * float2(0, 2)).rgb, m = src.Sample(s, uv + texel * float2(2, 2)).rgb;
    float3 g0 = KarisLayerPass((a + b + f + g) * 0.25), g1 = KarisLayerPass((b + c + g + h) * 0.25), g2 = KarisLayerPass((f + g + k + l) * 0.25), g3 = KarisLayerPass((g + h + l + m) * 0.25), g4 = KarisLayerPass((d + e + i + j) * 0.25);
    return g0 * 0.125 + g1 * 0.125 + g2 * 0.125 + g3 * 0.125 + g4 * 0.5;
}
float3 UpLayerPass(Texture2D src, SamplerState s, float2 uv, float2 texel, float radius) {
    float4 o = texel.xyxy * float4(1, 1, -1, 0) * radius;
    float3 sum = src.Sample(s, uv - o.xy).rgb + 2 * src.Sample(s, uv - o.wy).rgb + src.Sample(s, uv + o.zy).rgb;
    sum += 2 * src.Sample(s, uv - o.xw).rgb + 4 * src.Sample(s, uv).rgb + 2 * src.Sample(s, uv + o.xw).rgb;
    sum += src.Sample(s, uv - o.zy).rgb + 2 * src.Sample(s, uv + o.wy).rgb + src.Sample(s, uv + o.xy).rgb;
    return sum * (1.0 / 16.0) * 1.02;
}

static const float2 kPoisson48AC[32] = {
    float2(0.15254, -0.62285), float2(0.76994, -0.21064), float2(0.15367, 0.05362),
    float2(0.70099, -0.48446), float2(-0.12748, -0.89497), float2(0.60211, -0.09526),
    float2(0.59078, 0.24614), float2(0.40172, 0.29090), float2(0.26041, -0.90428),
    float2(-0.07193, -0.41054), float2(0.19872, -0.24853), float2(0.26056, -0.16258),
    float2(0.30416, 0.28097), float2(0.47519, 0.43319), float2(-0.16664, 0.31030),
    float2(0.42345, 0.66880), float2(0.26417, 0.27002), float2(-0.21365, 0.69428),
    float2(0.05292, 0.37475), float2(0.71519, 0.33990), float2(-0.33987, -0.08962),
    float2(0.86309, -0.03153), float2(-0.00237, 0.86327), float2(0.77403, 0.38832),
    float2(-0.27536, 0.27068), float2(-0.44464, 0.22541), float2(0.07515, -0.97567),
    float2(0.73646, -0.06706), float2(-0.28629, 0.15670), float2(-0.17180, -0.92391),
    float2(-0.76727, -0.17152), float2(-0.88426, -0.13904)
};

struct BucketPassOrderedOut {
    float4 Albedo   : SV_Target0;
    float4 Normal   : SV_Target1;
    float4 Material : SV_Target2;
    float2 Velocity : SV_Target3;
};
float2 OctWrapBucketPassOrdered(float2 v) { return (1.0 - abs(v.yx)) * float2(v.x >= 0 ? 1 : -1, v.y >= 0 ? 1 : -1); }
float2 OctEncodeBucketPassOrdered(float3 n) {
    n /= (abs(n.x) + abs(n.y) + abs(n.z));
    n.xy = n.z >= 0 ? n.xy : OctWrapBucketPassOrdered(n.xy);
    return n.xy * 0.5 + 0.5;
}
BucketPassOrderedOut MainBucketPassOrdered(float4 pos : SV_Position, float3 nrm : NORMAL, float2 uv : TEXCOORD0, float4 curClip : TEXCOORD1, float4 prevClip : TEXCOORD2) {
    BucketPassOrderedOut o;
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(2.0, 1.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 1.0, albedo.a);
    o.Normal = float4(OctEncodeBucketPassOrdered(n), saturate(gRoughnessScale * 1.1), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.25, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
    return o;
}

static const float2 kPoissonAF1A[48] = {
    float2(0.10579, 0.12846), float2(0.66905, 0.31307), float2(-0.02463, 0.66058),
    float2(0.57735, 0.73015), float2(0.02461, -0.34722), float2(0.50502, 0.13078),
    float2(-0.30505, -0.33828), float2(0.82013, -0.55353), float2(-0.79885, -0.51774),
    float2(0.95357, -0.19659), float2(-0.00204, -0.57045), float2(0.17010, -0.50707),
    float2(-0.43308, 0.79405), float2(0.06507, -0.18002), float2(-0.09726, -0.90302),
    float2(0.84343, -0.01624), float2(-0.05665, -0.98109), float2(-0.34242, 0.91910),
    float2(-0.58250, 0.56520), float2(-0.04133, 0.91021), float2(-0.50860, 0.17996),
    float2(0.12998, -0.57427), float2(-0.38406, -0.32688), float2(0.17272, 0.39715),
    float2(-0.82341, 0.56341), float2(-0.48640, -0.58442), float2(-0.71771, 0.62274),
    float2(-0.26505, -0.37564), float2(-0.56672, 0.60587), float2(-0.27445, -0.18831),
    float2(0.45754, 0.03784), float2(-0.15816, -0.42804), float2(0.22287, -0.47561),
    float2(-0.79964, 0.34836), float2(0.56553, 0.52592), float2(-0.09225, 0.59647),
    float2(-0.30858, 0.56746), float2(0.04780, -0.50874), float2(-0.80159, -0.23992),
    float2(-0.00526, -0.71893), float2(0.70172, -0.50314), float2(0.36207, 0.11134),
    float2(-0.33866, -0.83125), float2(0.11091, 0.06683), float2(0.30045, 0.77321),
    float2(-0.93825, -0.07439), float2(-0.32597, -0.54635), float2(0.18005, -0.43914)
};

struct RegionPassOut {
    float4 Albedo   : SV_Target0;
    float4 Normal   : SV_Target1;
    float4 Material : SV_Target2;
    float2 Velocity : SV_Target3;
};
float2 OctWrapRegionPass(float2 v) { return (1.0 - abs(v.yx)) * float2(v.x >= 0 ? 1 : -1, v.y >= 0 ? 1 : -1); }
float2 OctEncodeRegionPass(float3 n) {
    n /= (abs(n.x) + abs(n.y) + abs(n.z));
    n.xy = n.z >= 0 ? n.xy : OctWrapRegionPass(n.xy);
    return n.xy * 0.5 + 0.5;
}
RegionPassOut MainRegionPass(float4 pos : SV_Position, float3 nrm : NORMAL, float2 uv : TEXCOORD0, float4 curClip : TEXCOORD1, float4 prevClip : TEXCOORD2) {
    RegionPassOut o;
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(2.0, 4.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 1.0, albedo.a);
    o.Normal = float4(OctEncodeRegionPass(n), saturate(gRoughnessScale * 0.9), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.25, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
    return o;
}

