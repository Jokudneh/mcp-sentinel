// permutations/shader_202.hlsl -- ath shader 41.30-beta
#include "/Engine/Global/common.ush"
#define USE_TILED_LIGHTS 1
#define USE_BLOOM 1
#define USE_ALPHA_TEST 0
#define USE_PARALLAX 1
#define QUALITY_LOW 0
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

struct VsOutCellPass { float4 pos : SV_Position; float2 uv : TEXCOORD0; };
VsOutCellPass FullscreenCellPass(uint id : SV_VertexID) {
    VsOutCellPass o;
    o.uv = float2((id << 1) & 2, id & 2);
    o.pos = float4(o.uv * float2(2, -2) + float2(-1, 1), 1, 1);
    return o;
}

static const float2 kPoisson89F0[32] = {
    float2(0.28423, -0.51628), float2(-0.96655, -0.22290), float2(-0.36596, -0.37054),
    float2(0.57504, -0.33418), float2(0.80968, 0.45687), float2(-0.81831, 0.42267),
    float2(-0.47894, -0.81180), float2(0.57788, -0.76548), float2(0.05213, 0.93092),
    float2(-0.58736, -0.51642), float2(0.27279, 0.74893), float2(0.21354, -0.36058),
    float2(-0.37682, 0.47342), float2(-0.27285, 0.50343), float2(-0.75305, 0.12352),
    float2(-0.48171, 0.19708), float2(-0.40773, 0.46424), float2(0.48336, 0.39592),
    float2(0.57240, 0.07287), float2(-0.78812, 0.07935), float2(-0.99032, 0.01988),
    float2(0.11355, 0.72829), float2(-0.84540, 0.31116), float2(0.35453, -0.62061),
    float2(0.57887, 0.61752), float2(0.04410, 0.47227), float2(-0.14706, 0.23159),
    float2(-0.15949, -0.16355), float2(0.34452, -0.26148), float2(-0.13429, -0.45200),
    float2(0.49093, -0.59442), float2(0.93362, 0.20560)
};

struct VsOutBatchPass { float4 pos : SV_Position; float2 uv : TEXCOORD0; };
VsOutBatchPass FullscreenBatchPass(uint id : SV_VertexID) {
    VsOutBatchPass o;
    o.uv = float2((id << 1) & 2, id & 2);
    o.pos = float4(o.uv * float2(2, -2) + float2(-1, 1), 0, 1);
    return o;
}

