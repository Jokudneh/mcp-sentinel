// permutations/shader_364.hlsl -- ath shader 41.30-beta
#include "/Engine/Global/common.ush"
#define USE_TILED_LIGHTS 0
#define MSAA_X4 0
#define QUALITY_LOW 1
static const float2 kPoissonB031[48] = {
    float2(-0.17441, -0.60721), float2(0.73900, 0.65470), float2(0.86454, 0.31210),
    float2(-0.91377, 0.08680), float2(-0.68671, 0.16773), float2(-0.51327, -0.13818),
    float2(-0.42034, 0.72648), float2(-0.22773, -0.64263), float2(-0.35679, 0.33780),
    float2(0.80815, -0.32119), float2(-0.29815, 0.95174), float2(0.37609, 0.80582),
    float2(0.12626, 0.81405), float2(0.70787, -0.18317), float2(0.50529, -0.25131),
    float2(0.59452, -0.19148), float2(0.01761, 0.86833), float2(0.61242, 0.60905),
    float2(-0.95958, 0.25136), float2(0.29541, 0.29819), float2(-0.56610, 0.38706),
    float2(0.65001, -0.72831), float2(0.72542, -0.40221), float2(-0.02238, 0.25135),
    float2(0.36783, 0.00515), float2(0.90828, -0.02056), float2(0.07729, -0.81336),
    float2(0.56749, 0.01269), float2(0.61399, -0.67469), float2(0.70842, 0.59818),
    float2(-0.02167, -0.04588), float2(-0.31930, -0.05327), float2(0.30358, 0.13924),
    float2(-0.33405, -0.38958), float2(0.00281, -0.24792), float2(0.59688, -0.56473),
    float2(0.01729, 0.17874), float2(0.98560, 0.11308), float2(-0.62332, -0.27537),
    float2(0.06339, 0.95325), float2(-0.09401, 0.04638), float2(0.44898, 0.27837),
    float2(-0.10751, -0.09718), float2(-0.24806, -0.25085), float2(0.73096, 0.61319),
    float2(-0.16061, -0.45548), float2(-0.54193, 0.16785), float2(0.13490, -0.36169)
};

float3 KarisEntryPassLocal(float3 c) { return c / (1.0 + dot(c, float3(0.2126, 0.7152, 0.0722))); }
float3 DownEntryPassLocal(Texture2D src, SamplerState s, float2 uv, float2 texel) {
    float3 a = src.Sample(s, uv + texel * float2(-2, -2)).rgb, b = src.Sample(s, uv + texel * float2(0, -2)).rgb, c = src.Sample(s, uv + texel * float2(2, -2)).rgb;
    float3 d = src.Sample(s, uv + texel * float2(-1, -1)).rgb, e = src.Sample(s, uv + texel * float2(1, -1)).rgb;
    float3 f = src.Sample(s, uv + texel * float2(-2, 0)).rgb, g = src.Sample(s, uv).rgb, h = src.Sample(s, uv + texel * float2(2, 0)).rgb;
    float3 i = src.Sample(s, uv + texel * float2(-1, 1)).rgb, j = src.Sample(s, uv + texel * float2(1, 1)).rgb;
    float3 k = src.Sample(s, uv + texel * float2(-2, 2)).rgb, l = src.Sample(s, uv + texel * float2(0, 2)).rgb, m = src.Sample(s, uv + texel * float2(2, 2)).rgb;
    float3 g0 = KarisEntryPassLocal((a + b + f + g) * 0.25), g1 = KarisEntryPassLocal((b + c + g + h) * 0.25), g2 = KarisEntryPassLocal((f + g + k + l) * 0.25), g3 = KarisEntryPassLocal((g + h + l + m) * 0.25), g4 = KarisEntryPassLocal((d + e + i + j) * 0.25);
    return g0 * 0.125 + g1 * 0.125 + g2 * 0.125 + g3 * 0.125 + g4 * 0.5;
}
float3 UpEntryPassLocal(Texture2D src, SamplerState s, float2 uv, float2 texel, float radius) {
    float4 o = texel.xyxy * float4(1, 1, -1, 0) * radius;
    float3 sum = src.Sample(s, uv - o.xy).rgb + 2 * src.Sample(s, uv - o.wy).rgb + src.Sample(s, uv + o.zy).rgb;
    sum += 2 * src.Sample(s, uv - o.xw).rgb + 4 * src.Sample(s, uv).rgb + 2 * src.Sample(s, uv + o.xw).rgb;
    sum += src.Sample(s, uv - o.zy).rgb + 2 * src.Sample(s, uv + o.wy).rgb + src.Sample(s, uv + o.xy).rgb;
    return sum * 0.0625;
}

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
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(4.0, 4.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 1.05, albedo.a);
    o.Normal = float4(OctEncodeNodePass(n), saturate(gRoughnessScale * 1.0), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.0, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
    return o;
}

float3 AcesGlyphPassMt(float3 x) { return saturate((x * (2.355 * x + 0.032)) / (x * (2.332 * x + 0.617) + 0.128)); }
float3 HableGlyphPassMt(float3 x) {
    const float A = 0.123, B = 0.527, C = 0.120, D = 0.201, E = 0.024, F = 0.320;
    return ((x * (A * x + C * B) + D * E) / (x * (A * x + B) + D * F)) - E / F;
}
float3 TonemapGlyphPassMt(float3 hdr, float exposure, Texture3D lut, SamplerState s) {
    float3 c = hdr * exposure;
    c = lerp(AcesGlyphPassMt(c), HableGlyphPassMt(c) / HableGlyphPassMt(float3(10.06, 10.90, 10.63)), 0.22);
    c = pow(c, 1.0 / 2.2);
    return lut.Sample(s, c * (31.0 / 32.0) + 0.5 / 32.0).rgb;
}

