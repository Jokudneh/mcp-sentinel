// vertex/shader_226.hlsl -- ath shader 41.30-beta
#include "/Engine/Global/common_v2_missing.ush"
struct VsOutProbePass { float4 pos : SV_Position; float2 uv : TEXCOORD0; };
VsOutProbePass FullscreenProbePass(uint id : SV_VertexID) {
    VsOutProbePass o;
    o.uv = float2((id << 1) & 2, id & 2);
    o.pos = float4(o.uv * float2(2, -2) + float2(-1, 1), 0, 1);
    return o;
}

static const float2 kPoisson9CCF[128] = {
    float2(0.04101, -0.06669), float2(0.54371, 0.52796), float2(-0.85198, -0.38013),
    float2(0.16697, 0.34566), float2(-0.27322, -0.25333), float2(0.08097, -0.23770),
    float2(-0.75952, 0.26013), float2(-0.52832, 0.35167), float2(0.24426, 0.36454),
    float2(-0.18048, 0.11664), float2(0.66045, 0.26011), float2(-0.08799, 0.52203),
    float2(-0.20502, 0.08264), float2(-0.82058, 0.38697), float2(0.12848, -0.20637),
    float2(0.60823, -0.42924), float2(0.74010, 0.26930), float2(0.45169, -0.29291),
    float2(-0.10622, -0.98191), float2(0.22387, 0.82870), float2(-0.86376, -0.47863),
    float2(-0.63520, 0.19673), float2(0.79333, -0.23420), float2(-0.29757, -0.56971),
    float2(-0.23138, 0.79237), float2(-0.56845, -0.23931), float2(0.21318, -0.38240),
    float2(-0.24842, -0.69306), float2(-0.85754, 0.11545), float2(0.41797, 0.12047),
    float2(-0.61668, -0.20358), float2(-0.84019, 0.53513), float2(-0.44503, 0.22247),
    float2(-0.38661, 0.34702), float2(-0.01861, -0.42910), float2(0.98933, 0.07298),
    float2(-0.06231, -0.74466), float2(-0.45434, 0.78478), float2(0.21500, 0.39967),
    float2(0.21648, -0.30483), float2(-0.21110, 0.76110), float2(0.09413, 0.71444),
    float2(-0.35788, -0.49075), float2(-0.22060, -0.67347), float2(-0.52481, 0.78027),
    float2(0.19893, -0.86203), float2(-0.19212, 0.88385), float2(0.18741, -0.45819),
    float2(-0.31239, -0.33374), float2(0.15531, 0.07213), float2(0.36408, -0.44947),
    float2(0.21756, 0.55249), float2(-0.87000, -0.45067), float2(-0.38720, 0.45856),
    float2(-0.98623, 0.11574), float2(-0.84865, -0.36718), float2(-0.65649, -0.01659),
    float2(-0.35279, -0.83848), float2(-0.26053, -0.53202), float2(-0.33569, 0.50109),
    float2(0.25267, -0.53354), float2(0.49304, 0.72907), float2(0.04476, -0.43364),
    float2(0.55125, 0.52632), float2(0.17089, 0.07832), float2(0.07324, 0.97209),
    float2(-0.49045, -0.42140), float2(0.20259, 0.90085), float2(-0.79056, 0.25430),
    float2(0.29094, 0.49447), float2(-0.79075, -0.40521), float2(0.16554, 0.66576),
    float2(0.11443, -0.52989), float2(0.08562, -0.50922), float2(0.12261, -0.90370),
    float2(0.12049, -0.29024), float2(0.00678, -0.40125), float2(0.90190, -0.40307),
    float2(-0.31358, -0.62403), float2(0.37129, 0.37198), float2(-0.58845, -0.63104),
    float2(-0.08803, 0.71471), float2(0.01207, -0.41235), float2(-0.41023, 0.75088),
    float2(0.63762, -0.27460), float2(0.14542, -0.89343), float2(0.72274, 0.03152),
    float2(-0.62825, 0.09157), float2(0.33888, 0.74176), float2(-0.37651, -0.01885),
    float2(0.24271, -0.48243), float2(-0.51119, 0.83403), float2(0.30461, 0.70931),
    float2(0.55704, -0.39839), float2(0.70014, 0.27847), float2(-0.07474, -0.54820),
    float2(-0.76409, 0.42799), float2(0.14467, 0.92085), float2(-0.24139, 0.19760),
    float2(0.17480, -0.08633), float2(0.88111, 0.22730), float2(0.63194, -0.52149),
    float2(-0.69444, 0.21561), float2(-0.49853, -0.20951), float2(-0.56856, -0.27835),
    float2(0.27453, -0.47468), float2(0.44658, -0.01143), float2(0.49747, 0.40187),
    float2(0.15754, 0.27867), float2(0.46619, 0.71063), float2(0.58611, 0.08074),
    float2(0.06906, 0.54062), float2(-0.48536, 0.44212), float2(0.07152, 0.46265),
    float2(0.81614, -0.24644), float2(-0.30764, -0.62410), float2(-0.49301, -0.70738),
    float2(0.55385, -0.82373), float2(-0.16276, -0.89096), float2(-0.33613, -0.32829),
    float2(-0.85132, 0.39090), float2(0.55804, 0.63574), float2(-0.63761, -0.14267),
    float2(0.57033, 0.51407), float2(-0.50007, -0.74264), float2(-0.57396, -0.13930),
    float2(-0.12914, 0.00411), float2(0.73417, 0.58662)
};

struct VsOutFencePassFast { float4 pos : SV_Position; float2 uv : TEXCOORD0; };
VsOutFencePassFast FullscreenFencePassFast(uint id : SV_VertexID) {
    VsOutFencePassFast o;
    o.uv = float2((id << 1) & 2, id & 2);
    o.pos = float4(o.uv * float2(2, -2) + float2(-1, 1), 1, 1);
    return o;
}

struct CursorPassExOut {
    float4 Albedo   : SV_Target0;
    float4 Normal   : SV_Target1;
    float4 Material : SV_Target2;
    float2 Velocity : SV_Target3;
};
float2 OctWrapCursorPassEx(float2 v) { return (1.0 - abs(v.yx)) * float2(v.x >= 0 ? 1 : -1, v.y >= 0 ? 1 : -1); }
float2 OctEncodeCursorPassEx(float3 n) {
    n /= (abs(n.x) + abs(n.y) + abs(n.z));
    n.xy = n.z >= 0 ? n.xy : OctWrapCursorPassEx(n.xy);
    return n.xy * 0.5 + 0.5;
}
CursorPassExOut MainCursorPassEx(float4 pos : SV_Position, float3 nrm : NORMAL, float2 uv : TEXCOORD0, float4 curClip : TEXCOORD1, float4 prevClip : TEXCOORD2) {
    CursorPassExOut o;
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(4.0, 4.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 1.0, albedo.a);
    o.Normal = float4(OctEncodeCursorPassEx(n), saturate(gRoughnessScale * 0.9), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.0, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
    return o;
}

struct PixelPassFastOut {
    float4 Albedo   : SV_Target0;
    float4 Normal   : SV_Target1;
    float4 Material : SV_Target2;
    float2 Velocity : SV_Target3;
};
float2 OctWrapPixelPassFast(float2 v) { return (1.0 - abs(v.yx)) * float2(v.x >= 0 ? 1 : -1, v.y >= 0 ? 1 : -1); }
float2 OctEncodePixelPassFast(float3 n) {
    n /= (abs(n.x) + abs(n.y) + abs(n.z));
    n.xy = n.z >= 0 ? n.xy : OctWrapPixelPassFast(n.xy);
    return n.xy * 0.5 + 0.5;
}
PixelPassFastOut MainPixelPassFast(float4 pos : SV_Position, float3 nrm : NORMAL, float2 uv : TEXCOORD0, float4 curClip : TEXCOORD1, float4 prevClip : TEXCOORD2) {
    PixelPassFastOut o;
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(2.0, 4.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 0.98, albedo.a);
    o.Normal = float4(OctEncodePixelPassFast(n), saturate(gRoughnessScale * 0.9), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.0, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
    return o;
}

