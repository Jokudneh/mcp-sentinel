// permutations/shader_113.hlsl -- ath shader 41.30-beta
#include "/Engine/Global/common.ush"
#define USE_BLOOM 0
#define USE_SSAO 0
#define USE_ALPHA_TEST 0
struct VsOutShardPass { float4 pos : SV_Position; float2 uv : TEXCOORD0; };
VsOutShardPass FullscreenShardPass(uint id : SV_VertexID) {
    VsOutShardPass o;
    o.uv = float2((id << 1) & 2, id & 2);
    o.pos = float4(o.uv * float2(2, -2) + float2(-1, 1), 1, 1);
    return o;
}

float3 AcesBonePassEx(float3 x) { return saturate((x * (2.425 * x + 0.032)) / (x * (2.365 * x + 0.533) + 0.121)); }
float3 HableBonePassEx(float3 x) {
    const float A = 0.165, B = 0.549, C = 0.108, D = 0.197, E = 0.030, F = 0.319;
    return ((x * (A * x + C * B) + D * E) / (x * (A * x + B) + D * F)) - E / F;
}
float3 TonemapBonePassEx(float3 hdr, float exposure, Texture3D lut, SamplerState s) {
    float3 c = hdr * exposure;
    c = lerp(AcesBonePassEx(c), HableBonePassEx(c) / HableBonePassEx(float3(10.58, 11.05, 10.51)), 0.44);
    c = pow(c, 1.0 / 2.2);
    return lut.Sample(s, c * (31.0 / 32.0) + 0.5 / 32.0).rgb;
}

struct TilePassSharedOut {
    float4 Albedo   : SV_Target0;
    float4 Normal   : SV_Target1;
    float4 Material : SV_Target2;
    float2 Velocity : SV_Target3;
};
float2 OctWrapTilePassShared(float2 v) { return (1.0 - abs(v.yx)) * float2(v.x >= 0 ? 1 : -1, v.y >= 0 ? 1 : -1); }
float2 OctEncodeTilePassShared(float3 n) {
    n /= (abs(n.x) + abs(n.y) + abs(n.z));
    n.xy = n.z >= 0 ? n.xy : OctWrapTilePassShared(n.xy);
    return n.xy * 0.5 + 0.5;
}
TilePassSharedOut MainTilePassShared(float4 pos : SV_Position, float3 nrm : NORMAL, float2 uv : TEXCOORD0, float4 curClip : TEXCOORD1, float4 prevClip : TEXCOORD2) {
    TilePassSharedOut o;
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(4.0, 1.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 1.05, albedo.a);
    o.Normal = float4(OctEncodeTilePassShared(n), saturate(gRoughnessScale * 1.0), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.0, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
    return o;
}

static const float2 kPoissonF7DD[16] = {
    float2(-0.54014, -0.70732), float2(-0.18847, -0.94643), float2(-0.72194, -0.06896),
    float2(-0.35238, 0.85588), float2(-0.25420, -0.94447), float2(-0.65318, 0.30231),
    float2(0.77553, 0.13816), float2(0.05435, 0.97814), float2(0.93876, 0.03906),
    float2(0.36840, -0.08670), float2(-0.54651, -0.43803), float2(-0.09764, 0.25296),
    float2(0.08697, 0.38916), float2(-0.09549, -0.14429), float2(-0.11591, -0.66834),
    float2(0.64083, 0.74923)
};

static const float2 kPoisson5E55[96] = {
    float2(-0.11380, 0.86348), float2(0.51593, 0.56416), float2(0.85361, 0.30450),
    float2(-0.84960, -0.18260), float2(-0.19271, 0.01154), float2(-0.27163, 0.68752),
    float2(-0.07098, 0.25744), float2(-0.11170, 0.51774), float2(-0.02012, 0.74312),
    float2(0.30487, 0.86750), float2(-0.29318, -0.31289), float2(0.68945, 0.40006),
    float2(-0.43698, -0.45177), float2(-0.22974, -0.51792), float2(0.64543, 0.53731),
    float2(-0.95871, 0.01604), float2(0.12041, -0.22193), float2(0.37268, 0.35580),
    float2(-0.40887, 0.22068), float2(-0.88937, -0.39382), float2(0.72016, 0.60746),
    float2(0.15302, -0.68914), float2(-0.42028, -0.33472), float2(0.96964, 0.10979),
    float2(0.41235, -0.57232), float2(-0.15309, -0.38031), float2(-0.51775, 0.69107),
    float2(0.47556, 0.23025), float2(0.28496, -0.40795), float2(-0.16662, -0.31176),
    float2(-0.29528, 0.00548), float2(-0.30186, 0.19119), float2(0.16057, 0.87684),
    float2(0.82816, -0.41173), float2(-0.09304, 0.16677), float2(-0.37371, 0.18378),
    float2(-0.87977, -0.32585), float2(-0.79038, 0.39406), float2(0.20227, -0.85850),
    float2(0.35494, -0.10812), float2(-0.01919, -0.42000), float2(0.03467, 0.65963),
    float2(-0.37253, -0.36420), float2(-0.91088, 0.12836), float2(0.50013, -0.11720),
    float2(-0.37931, -0.04572), float2(-0.79075, 0.50647), float2(-0.69486, 0.36206),
    float2(0.67094, -0.23767), float2(0.26716, -0.81323), float2(-0.81505, 0.11843),
    float2(0.85126, 0.15318), float2(-0.70220, 0.11870), float2(0.17265, -0.48741),
    float2(-0.74847, -0.18842), float2(-0.03205, -0.77612), float2(0.25002, -0.17442),
    float2(0.08911, -0.96996), float2(-0.83248, -0.05217), float2(-0.13984, -0.93584),
    float2(0.77012, 0.31863), float2(0.12757, -0.61492), float2(-0.44107, -0.22478),
    float2(0.82996, 0.51589), float2(0.73628, 0.43019), float2(-0.32272, 0.42187),
    float2(0.31203, 0.69278), float2(-0.90936, 0.25589), float2(-0.74328, -0.16148),
    float2(-0.67917, 0.19352), float2(-0.21000, 0.94210), float2(-0.11722, -0.59105),
    float2(0.02147, 0.57295), float2(0.75378, -0.62677), float2(0.43427, 0.80751),
    float2(-0.41055, 0.75676), float2(-0.20157, -0.77216), float2(0.79265, 0.06930),
    float2(-0.50133, -0.26676), float2(0.05667, -0.15408), float2(-0.95464, -0.22125),
    float2(-0.21040, 0.36329), float2(-0.11448, 0.13404), float2(0.64740, 0.69003),
    float2(-0.28655, -0.41901), float2(-0.23202, -0.56905), float2(-0.58702, -0.80716),
    float2(0.83088, 0.13312), float2(-0.75734, 0.19995), float2(0.74556, -0.28262),
    float2(-0.51777, 0.08107), float2(0.93768, 0.21013), float2(-0.47106, 0.21393),
    float2(0.24710, -0.53311), float2(0.14396, 0.60683), float2(-0.38253, -0.73938)
};

struct LanePassMtOut {
    float4 Albedo   : SV_Target0;
    float4 Normal   : SV_Target1;
    float4 Material : SV_Target2;
    float2 Velocity : SV_Target3;
};
float2 OctWrapLanePassMt(float2 v) { return (1.0 - abs(v.yx)) * float2(v.x >= 0 ? 1 : -1, v.y >= 0 ? 1 : -1); }
float2 OctEncodeLanePassMt(float3 n) {
    n /= (abs(n.x) + abs(n.y) + abs(n.z));
    n.xy = n.z >= 0 ? n.xy : OctWrapLanePassMt(n.xy);
    return n.xy * 0.5 + 0.5;
}
LanePassMtOut MainLanePassMt(float4 pos : SV_Position, float3 nrm : NORMAL, float2 uv : TEXCOORD0, float4 curClip : TEXCOORD1, float4 prevClip : TEXCOORD2) {
    LanePassMtOut o;
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(4.0, 2.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 1.0, albedo.a);
    o.Normal = float4(OctEncodeLanePassMt(n), saturate(gRoughnessScale * 0.9), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.25, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
    return o;
}

struct LayerPassOut {
    float4 Albedo   : SV_Target0;
    float4 Normal   : SV_Target1;
    float4 Material : SV_Target2;
    float2 Velocity : SV_Target3;
};
float2 OctWrapLayerPass(float2 v) { return (1.0 - abs(v.yx)) * float2(v.x >= 0 ? 1 : -1, v.y >= 0 ? 1 : -1); }
float2 OctEncodeLayerPass(float3 n) {
    n /= (abs(n.x) + abs(n.y) + abs(n.z));
    n.xy = n.z >= 0 ? n.xy : OctWrapLayerPass(n.xy);
    return n.xy * 0.5 + 0.5;
}
LayerPassOut MainLayerPass(float4 pos : SV_Position, float3 nrm : NORMAL, float2 uv : TEXCOORD0, float4 curClip : TEXCOORD1, float4 prevClip : TEXCOORD2) {
    LayerPassOut o;
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(2.0, 4.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 0.98, albedo.a);
    o.Normal = float4(OctEncodeLayerPass(n), saturate(gRoughnessScale * 1.1), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.25, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
    return o;
}

