// permutations/shader_263.hlsl -- ath shader 41.30-beta
#include "/Engine/Global/common.ush"
#define USE_ALPHA_TEST 1
#define USE_SSAO 0
#define USE_TILED_LIGHTS 0
struct FencePassFastOut {
    float4 Albedo   : SV_Target0;
    float4 Normal   : SV_Target1;
    float4 Material : SV_Target2;
    float2 Velocity : SV_Target3;
};
float2 OctWrapFencePassFast(float2 v) { return (1.0 - abs(v.yx)) * float2(v.x >= 0 ? 1 : -1, v.y >= 0 ? 1 : -1); }
float2 OctEncodeFencePassFast(float3 n) {
    n /= (abs(n.x) + abs(n.y) + abs(n.z));
    n.xy = n.z >= 0 ? n.xy : OctWrapFencePassFast(n.xy);
    return n.xy * 0.5 + 0.5;
}
FencePassFastOut MainFencePassFast(float4 pos : SV_Position, float3 nrm : NORMAL, float2 uv : TEXCOORD0, float4 curClip : TEXCOORD1, float4 prevClip : TEXCOORD2) {
    FencePassFastOut o;
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(2.0, 1.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 0.98, albedo.a);
    o.Normal = float4(OctEncodeFencePassFast(n), saturate(gRoughnessScale * 0.9), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.0, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
    return o;
}

float3 KarisIslandPassFast(float3 c) { return c / (1.0 + dot(c, float3(0.2126, 0.7152, 0.0722))); }
float3 DownIslandPassFast(Texture2D src, SamplerState s, float2 uv, float2 texel) {
    float3 a = src.Sample(s, uv + texel * float2(-2, -2)).rgb, b = src.Sample(s, uv + texel * float2(0, -2)).rgb, c = src.Sample(s, uv + texel * float2(2, -2)).rgb;
    float3 d = src.Sample(s, uv + texel * float2(-1, -1)).rgb, e = src.Sample(s, uv + texel * float2(1, -1)).rgb;
    float3 f = src.Sample(s, uv + texel * float2(-2, 0)).rgb, g = src.Sample(s, uv).rgb, h = src.Sample(s, uv + texel * float2(2, 0)).rgb;
    float3 i = src.Sample(s, uv + texel * float2(-1, 1)).rgb, j = src.Sample(s, uv + texel * float2(1, 1)).rgb;
    float3 k = src.Sample(s, uv + texel * float2(-2, 2)).rgb, l = src.Sample(s, uv + texel * float2(0, 2)).rgb, m = src.Sample(s, uv + texel * float2(2, 2)).rgb;
    float3 g0 = KarisIslandPassFast((a + b + f + g) * 0.25), g1 = KarisIslandPassFast((b + c + g + h) * 0.25), g2 = KarisIslandPassFast((f + g + k + l) * 0.25), g3 = KarisIslandPassFast((g + h + l + m) * 0.25), g4 = KarisIslandPassFast((d + e + i + j) * 0.25);
    return g0 * 0.125 + g1 * 0.125 + g2 * 0.125 + g3 * 0.125 + g4 * 0.5;
}
float3 UpIslandPassFast(Texture2D src, SamplerState s, float2 uv, float2 texel, float radius) {
    float4 o = texel.xyxy * float4(1, 1, -1, 0) * radius;
    float3 sum = src.Sample(s, uv - o.xy).rgb + 2 * src.Sample(s, uv - o.wy).rgb + src.Sample(s, uv + o.zy).rgb;
    sum += 2 * src.Sample(s, uv - o.xw).rgb + 4 * src.Sample(s, uv).rgb + 2 * src.Sample(s, uv + o.xw).rgb;
    sum += src.Sample(s, uv - o.zy).rgb + 2 * src.Sample(s, uv + o.wy).rgb + src.Sample(s, uv + o.xy).rgb;
    return sum * 0.0625;
}

static const float2 kPoisson8853[64] = {
    float2(0.96235, -0.13044), float2(-0.44361, -0.47780), float2(0.10862, 0.46686),
    float2(-0.23338, 0.82871), float2(-0.45292, 0.38169), float2(-0.60984, -0.32713),
    float2(0.55791, -0.69588), float2(0.03798, 0.91658), float2(0.61146, -0.57037),
    float2(0.67110, -0.05456), float2(0.60531, -0.09543), float2(-0.49176, -0.01376),
    float2(-0.33881, 0.90251), float2(0.11690, -0.55333), float2(-0.81586, 0.23734),
    float2(-0.86120, -0.50819), float2(0.34298, 0.79561), float2(-0.23443, 0.57274),
    float2(0.52409, -0.53551), float2(-0.82947, 0.03286), float2(0.12266, 0.20986),
    float2(0.65397, -0.23667), float2(-0.29714, -0.46284), float2(-0.71221, -0.28353),
    float2(0.07697, 0.74986), float2(-0.28465, 0.41914), float2(-0.49154, -0.61514),
    float2(-0.02144, 0.73971), float2(-0.00472, -0.66523), float2(0.58381, 0.13818),
    float2(-0.81997, 0.40035), float2(0.27082, 0.83068), float2(-0.51036, 0.39178),
    float2(0.67832, 0.28037), float2(0.28881, 0.08928), float2(-0.48746, -0.18016),
    float2(-0.75466, 0.24594), float2(-0.06919, -0.67773), float2(0.07493, -0.34572),
    float2(0.03704, -0.17666), float2(-0.21064, 0.02632), float2(-0.04802, 0.19174),
    float2(-0.03669, -0.98002), float2(-0.19677, 0.17196), float2(-0.07534, -0.12529),
    float2(0.04281, 0.77647), float2(0.76022, -0.14726), float2(-0.52885, 0.35976),
    float2(-0.18481, -0.05928), float2(-0.10745, -0.64800), float2(-0.64394, 0.00323),
    float2(-0.38233, 0.60290), float2(-0.50699, -0.69678), float2(0.14258, 0.54337),
    float2(0.00779, -0.79509), float2(-0.56738, -0.46338), float2(-0.60812, -0.21759),
    float2(0.55427, 0.42220), float2(-0.25670, 0.31503), float2(0.79555, 0.59266),
    float2(-0.44607, -0.04922), float2(-0.36140, 0.16321), float2(0.30824, -0.22754),
    float2(0.03705, 0.17488)
};

