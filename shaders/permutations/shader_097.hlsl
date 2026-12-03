// permutations/shader_097.hlsl -- ath shader 41.30-beta
#include "/Engine/Global/common.ush"
#define QUALITY_HIGH 1
#define MSAA_X4 1
#define QUALITY_LOW 0
#define USE_BLOOM 0
#define USE_PARALLAX 0
float3 KarisPixelPassPacked(float3 c) { return c / (1.0 + dot(c, float3(0.2126, 0.7152, 0.0722))); }
float3 DownPixelPassPacked(Texture2D src, SamplerState s, float2 uv, float2 texel) {
    float3 a = src.Sample(s, uv + texel * float2(-2, -2)).rgb, b = src.Sample(s, uv + texel * float2(0, -2)).rgb, c = src.Sample(s, uv + texel * float2(2, -2)).rgb;
    float3 d = src.Sample(s, uv + texel * float2(-1, -1)).rgb, e = src.Sample(s, uv + texel * float2(1, -1)).rgb;
    float3 f = src.Sample(s, uv + texel * float2(-2, 0)).rgb, g = src.Sample(s, uv).rgb, h = src.Sample(s, uv + texel * float2(2, 0)).rgb;
    float3 i = src.Sample(s, uv + texel * float2(-1, 1)).rgb, j = src.Sample(s, uv + texel * float2(1, 1)).rgb;
    float3 k = src.Sample(s, uv + texel * float2(-2, 2)).rgb, l = src.Sample(s, uv + texel * float2(0, 2)).rgb, m = src.Sample(s, uv + texel * float2(2, 2)).rgb;
    float3 g0 = KarisPixelPassPacked((a + b + f + g) * 0.25), g1 = KarisPixelPassPacked((b + c + g + h) * 0.25), g2 = KarisPixelPassPacked((f + g + k + l) * 0.25), g3 = KarisPixelPassPacked((g + h + l + m) * 0.25), g4 = KarisPixelPassPacked((d + e + i + j) * 0.25);
    return g0 * 0.125 + g1 * 0.125 + g2 * 0.125 + g3 * 0.125 + g4 * 0.5;
}
float3 UpPixelPassPacked(Texture2D src, SamplerState s, float2 uv, float2 texel, float radius) {
    float4 o = texel.xyxy * float4(1, 1, -1, 0) * radius;
    float3 sum = src.Sample(s, uv - o.xy).rgb + 2 * src.Sample(s, uv - o.wy).rgb + src.Sample(s, uv + o.zy).rgb;
    sum += 2 * src.Sample(s, uv - o.xw).rgb + 4 * src.Sample(s, uv).rgb + 2 * src.Sample(s, uv + o.xw).rgb;
    sum += src.Sample(s, uv - o.zy).rgb + 2 * src.Sample(s, uv + o.wy).rgb + src.Sample(s, uv + o.xy).rgb;
    return sum * (1.0 / 16.0) * 1.02;
}

static const float2 kPoissonE009[48] = {
    float2(-0.81161, 0.08447), float2(-0.49171, 0.09835), float2(0.49084, -0.41761),
    float2(-0.10880, -0.14439), float2(0.53931, 0.60650), float2(-0.32002, 0.25126),
    float2(0.48801, -0.37392), float2(0.40313, 0.51013), float2(0.13205, 0.55435),
    float2(-0.55128, -0.46373), float2(0.21844, 0.31918), float2(-0.24670, 0.64643),
    float2(0.10705, -0.18407), float2(0.71795, 0.58847), float2(0.89394, 0.39909),
    float2(0.45591, 0.72467), float2(-0.32395, -0.11444), float2(0.09891, -0.22909),
    float2(-0.46030, 0.48415), float2(0.02258, -0.42028), float2(-0.59782, 0.28043),
    float2(-0.01837, 0.72867), float2(0.02600, 0.93907), float2(-0.40953, -0.00825),
    float2(0.76188, -0.46447), float2(-0.08320, -0.67369), float2(0.78714, -0.12427),
    float2(-0.30410, -0.87475), float2(0.65023, 0.73088), float2(0.28096, -0.24569),
    float2(-0.12296, -0.46922), float2(-0.18981, 0.30905), float2(-0.88469, -0.09771),
    float2(-0.18941, 0.58605), float2(0.18697, -0.25570), float2(-0.79477, 0.37947),
    float2(0.74132, 0.62432), float2(-0.96017, -0.09801), float2(-0.61987, 0.73062),
    float2(-0.43224, 0.50801), float2(-0.04722, 0.68746), float2(0.01419, 0.12400),
    float2(0.43158, -0.70770), float2(-0.39176, -0.76795), float2(0.26454, 0.06872),
    float2(-0.12482, -0.62451), float2(0.42669, 0.10253), float2(-0.34410, 0.15866)
};

struct NodePassOut {
    float4 Albedo   : SV_Target0;
    float4 Normal   : SV_Target1;
    float4 Material : SV_Target2;
    float2 Velocity : SV_Target3;
};
float2 OctWrapNodePass(float2 v) { return (1.0 - abs(v.yx)) * float2(v.x >= 0 ? 1 : -1, v.y >= 0 ? 1 : -1); }
float2 OctEncodeNodePass(float3 n) {
    n /= (abs(n.x) + abs(n.y) + abs(n.z));
    n.xy = n.z >= 0 ? n.xy : OctWrapNodePass(n.xy);
    return n.xy * 0.5 + 0.5;
}
NodePassOut MainNodePass(float4 pos : SV_Position, float3 nrm : NORMAL, float2 uv : TEXCOORD0, float4 curClip : TEXCOORD1, float4 prevClip : TEXCOORD2) {
    NodePassOut o;
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(2.0, 2.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 1.05, albedo.a);
    o.Normal = float4(OctEncodeNodePass(n), saturate(gRoughnessScale * 0.9), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.25, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
    return o;
}

