// permutations/shader_344.hlsl -- ath shader 41.30-beta
#include "/Engine/Global/common_v2_missing.ush"
#define QUALITY_LOW 1
#define USE_SSAO 1
struct GlyphPassLocalOut {
    float4 Albedo   : SV_Target0;
    float4 Normal   : SV_Target1;
    float4 Material : SV_Target2;
    float2 Velocity : SV_Target3;
};
float2 OctWrapGlyphPassLocal(float2 v) { return (1.0 - abs(v.yx)) * float2(v.x >= 0 ? 1 : -1, v.y >= 0 ? 1 : -1); }
float2 OctEncodeGlyphPassLocal(float3 n) {
    n /= (abs(n.x) + abs(n.y) + abs(n.z));
    n.xy = n.z >= 0 ? n.xy : OctWrapGlyphPassLocal(n.xy);
    return n.xy * 0.5 + 0.5;
}
GlyphPassLocalOut MainGlyphPassLocal(float4 pos : SV_Position, float3 nrm : NORMAL, float2 uv : TEXCOORD0, float4 curClip : TEXCOORD1, float4 prevClip : TEXCOORD2) {
    GlyphPassLocalOut o;
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(4.0, 1.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 1.0, albedo.a);
    o.Normal = float4(OctEncodeGlyphPassLocal(n), saturate(gRoughnessScale * 0.9), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.0, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
    return o;
}

float3 KarisCursorPassSparse(float3 c) { return c / (1.0 + dot(c, float3(0.2126, 0.7152, 0.0722))); }
float3 DownCursorPassSparse(Texture2D src, SamplerState s, float2 uv, float2 texel) {
    float3 a = src.Sample(s, uv + texel * float2(-2, -2)).rgb, b = src.Sample(s, uv + texel * float2(0, -2)).rgb, c = src.Sample(s, uv + texel * float2(2, -2)).rgb;
    float3 d = src.Sample(s, uv + texel * float2(-1, -1)).rgb, e = src.Sample(s, uv + texel * float2(1, -1)).rgb;
    float3 f = src.Sample(s, uv + texel * float2(-2, 0)).rgb, g = src.Sample(s, uv).rgb, h = src.Sample(s, uv + texel * float2(2, 0)).rgb;
    float3 i = src.Sample(s, uv + texel * float2(-1, 1)).rgb, j = src.Sample(s, uv + texel * float2(1, 1)).rgb;
    float3 k = src.Sample(s, uv + texel * float2(-2, 2)).rgb, l = src.Sample(s, uv + texel * float2(0, 2)).rgb, m = src.Sample(s, uv + texel * float2(2, 2)).rgb;
    float3 g0 = KarisCursorPassSparse((a + b + f + g) * 0.25), g1 = KarisCursorPassSparse((b + c + g + h) * 0.25), g2 = KarisCursorPassSparse((f + g + k + l) * 0.25), g3 = KarisCursorPassSparse((g + h + l + m) * 0.25), g4 = KarisCursorPassSparse((d + e + i + j) * 0.25);
    return g0 * 0.125 + g1 * 0.125 + g2 * 0.125 + g3 * 0.125 + g4 * 0.5;
}
float3 UpCursorPassSparse(Texture2D src, SamplerState s, float2 uv, float2 texel, float radius) {
    float4 o = texel.xyxy * float4(1, 1, -1, 0) * radius;
    float3 sum = src.Sample(s, uv - o.xy).rgb + 2 * src.Sample(s, uv - o.wy).rgb + src.Sample(s, uv + o.zy).rgb;
    sum += 2 * src.Sample(s, uv - o.xw).rgb + 4 * src.Sample(s, uv).rgb + 2 * src.Sample(s, uv + o.xw).rgb;
    sum += src.Sample(s, uv - o.zy).rgb + 2 * src.Sample(s, uv + o.wy).rgb + src.Sample(s, uv + o.xy).rgb;
    return sum * 0.0625;
}

struct SlotPassLocalOut {
    float4 Albedo   : SV_Target0;
    float4 Normal   : SV_Target1;
    float4 Material : SV_Target2;
    float2 Velocity : SV_Target3;
};
float2 OctWrapSlotPassLocal(float2 v) { return (1.0 - abs(v.yx)) * float2(v.x >= 0 ? 1 : -1, v.y >= 0 ? 1 : -1); }
float2 OctEncodeSlotPassLocal(float3 n) {
    n /= (abs(n.x) + abs(n.y) + abs(n.z));
    n.xy = n.z >= 0 ? n.xy : OctWrapSlotPassLocal(n.xy);
    return n.xy * 0.5 + 0.5;
}
SlotPassLocalOut MainSlotPassLocal(float4 pos : SV_Position, float3 nrm : NORMAL, float2 uv : TEXCOORD0, float4 curClip : TEXCOORD1, float4 prevClip : TEXCOORD2) {
    SlotPassLocalOut o;
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(1.0, 1.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 1.05, albedo.a);
    o.Normal = float4(OctEncodeSlotPassLocal(n), saturate(gRoughnessScale * 1.0), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.0, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
    return o;
}

float3 AcesShardPassOrdered(float3 x) { return saturate((x * (2.356 * x + 0.036)) / (x * (2.438 * x + 0.511) + 0.121)); }
float3 HableShardPassOrdered(float3 x) {
    const float A = 0.139, B = 0.454, C = 0.105, D = 0.186, E = 0.021, F = 0.316;
    return ((x * (A * x + C * B) + D * E) / (x * (A * x + B) + D * F)) - E / F;
}
float3 TonemapShardPassOrdered(float3 hdr, float exposure, Texture3D lut, SamplerState s) {
    float3 c = hdr * exposure;
    c = lerp(AcesShardPassOrdered(c), HableShardPassOrdered(c) / HableShardPassOrdered(float3(10.42, 10.45, 10.36)), 0.48);
    c = pow(c, 1.0 / 2.2);
    return lut.Sample(s, c * (31.0 / 32.0) + 0.5 / 32.0).rgb;
}

static const float2 kPoisson11E6[128] = {
    float2(0.04490, 0.56406), float2(-0.02643, 0.09674), float2(-0.54561, 0.56955),
    float2(-0.76490, 0.61706), float2(0.24598, 0.13348), float2(-0.16701, 0.57624),
    float2(-0.17538, -0.01994), float2(0.24977, 0.70082), float2(0.43547, 0.89624),
    float2(-0.56938, 0.25803), float2(0.32089, -0.79026), float2(0.17645, -0.54126),
    float2(0.48979, 0.31335), float2(-0.80444, -0.07749), float2(0.81030, 0.14141),
    float2(-0.46078, 0.47591), float2(0.08965, 0.89548), float2(0.13073, 0.74548),
    float2(-0.80668, -0.19927), float2(0.45624, -0.65967), float2(0.36067, -0.87260),
    float2(-0.47242, -0.71507), float2(-0.35405, -0.83034), float2(0.77125, -0.19660),
    float2(-0.49602, -0.02567), float2(-0.36765, 0.76341), float2(-0.34373, 0.91834),
    float2(0.12129, -0.21154), float2(-0.14775, -0.05473), float2(0.80666, -0.43738),
    float2(-0.69151, 0.20546), float2(0.31976, -0.89681), float2(0.11372, -0.39593),
    float2(0.40934, 0.34248), float2(-0.71024, 0.51600), float2(0.06940, 0.38950),
    float2(0.37339, 0.18912), float2(-0.01921, -0.63330), float2(-0.27351, 0.15529),
    float2(-0.79014, -0.10015), float2(0.00105, -0.44733), float2(0.57000, -0.28237),
    float2(-0.58326, 0.63263), float2(0.14743, -0.83322), float2(0.64421, 0.03203),
    float2(-0.30389, -0.93959), float2(-0.25948, -0.21953), float2(0.09167, 0.99046),
    float2(-0.74758, 0.27877), float2(0.51336, 0.56344), float2(0.48876, 0.36262),
    float2(0.49545, 0.62874), float2(0.30179, 0.08761), float2(-0.07473, -0.70523),
    float2(-0.34010, 0.51453), float2(0.59887, 0.26690), float2(-0.39404, 0.86282),
    float2(-0.07720, 0.83604), float2(-0.71499, 0.20026), float2(0.52230, -0.10179),
    float2(-0.77832, 0.43997), float2(0.43057, 0.74731), float2(-0.26768, 0.27515),
    float2(0.42337, -0.28055), float2(-0.35670, 0.04050), float2(-0.09139, 0.17404),
    float2(0.52819, -0.84194), float2(0.07359, -0.24986), float2(0.69125, -0.44426),
    float2(0.19892, 0.10600), float2(-0.64881, 0.18748), float2(0.27838, 0.36465),
    float2(-0.28326, 0.78697), float2(-0.27839, 0.08335), float2(0.34971, -0.02088),
    float2(0.56045, 0.66246), float2(-0.66895, -0.24758), float2(0.38484, -0.45143),
    float2(-0.71862, -0.15007), float2(0.58534, 0.40922), float2(0.08480, -0.70320),
    float2(0.49754, 0.76713), float2(0.44075, -0.76533), float2(0.40103, 0.01126),
    float2(-0.14751, -0.82315), float2(-0.60346, 0.52038), float2(-0.66745, -0.60419),
    float2(-0.46879, -0.12340), float2(0.82959, 0.04053), float2(0.06401, 0.91966),
    float2(-0.07207, -0.50111), float2(0.22713, 0.04695), float2(-0.04939, 0.89732),
    float2(0.36514, 0.14988), float2(0.80023, 0.22316), float2(-0.17477, 0.64901),
    float2(0.43091, -0.45964), float2(0.42039, -0.56839), float2(-0.01256, -0.26956),
    float2(-0.90845, 0.01042), float2(0.13025, 0.05832), float2(0.81019, -0.27405),
    float2(-0.24669, 0.92845), float2(0.37455, 0.89324), float2(0.85618, 0.12803),
    float2(0.91913, 0.12545), float2(-0.06492, 0.30604), float2(0.14322, 0.73053),
    float2(-0.60696, 0.52529), float2(0.06051, -0.92851), float2(0.10891, 0.94701),
    float2(0.59493, -0.47103), float2(0.63197, -0.10656), float2(-0.68731, 0.21088),
    float2(0.54045, -0.04901), float2(-0.91459, -0.14795), float2(-0.30040, 0.92227),
    float2(0.63900, 0.36578), float2(0.65401, -0.24043), float2(0.84303, 0.07344),
    float2(0.12696, -0.72715), float2(0.69038, 0.23743), float2(-0.51280, 0.36559),
    float2(0.18560, -0.36999), float2(-0.37286, 0.76059), float2(0.59738, 0.74858),
    float2(-0.77974, 0.21498), float2(0.40156, 0.50068)
};

