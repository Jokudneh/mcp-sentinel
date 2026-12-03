// vertex/shader_054.hlsl -- ath shader 41.30-beta
#include "/Engine/Global/common.ush"
struct VsOutShardPassLite { float4 pos : SV_Position; float2 uv : TEXCOORD0; };
VsOutShardPassLite FullscreenShardPassLite(uint id : SV_VertexID) {
    VsOutShardPassLite o;
    o.uv = float2((id << 1) & 2, id & 2);
    o.pos = float4(o.uv * float2(2, -2) + float2(-1, 1), 1, 1);
    return o;
}

static const float2 kPoisson7FF7[128] = {
    float2(0.21897, -0.34408), float2(-0.78378, 0.35008), float2(0.10462, -0.07147),
    float2(-0.82085, -0.46941), float2(0.31849, 0.59899), float2(-0.34952, -0.47717),
    float2(-0.86986, 0.39322), float2(-0.08830, -0.78494), float2(0.92585, 0.03868),
    float2(-0.81213, 0.53540), float2(-0.55435, 0.76739), float2(0.16972, -0.86735),
    float2(0.17083, 0.56021), float2(-0.65250, -0.07661), float2(-0.75200, 0.15385),
    float2(0.26492, -0.48509), float2(-0.40959, 0.53905), float2(0.32560, -0.05727),
    float2(0.55793, -0.42098), float2(0.26681, -0.84703), float2(-0.69781, 0.22861),
    float2(0.00561, 0.13104), float2(0.23454, 0.45647), float2(-0.07851, -0.47697),
    float2(-0.60957, 0.39862), float2(0.43180, -0.79227), float2(0.76478, 0.00124),
    float2(0.46454, -0.18089), float2(-0.11977, 0.33725), float2(-0.06221, 0.91997),
    float2(-0.78471, 0.21544), float2(0.64458, 0.38360), float2(-0.41936, -0.07108),
    float2(0.70235, -0.11170), float2(-0.73639, 0.26703), float2(-0.25039, 0.55932),
    float2(-0.82821, -0.41484), float2(0.35059, 0.17938), float2(0.24530, -0.94718),
    float2(0.33649, 0.65656), float2(-0.69053, -0.67930), float2(0.60827, 0.57886),
    float2(0.38379, 0.68003), float2(0.74228, 0.52131), float2(0.94215, -0.32406),
    float2(-0.18417, 0.14424), float2(-0.53415, 0.63405), float2(-0.15940, 0.85322),
    float2(0.10951, 0.04148), float2(-0.26242, 0.38896), float2(-0.88546, -0.03171),
    float2(0.28981, 0.36746), float2(0.73895, -0.50804), float2(0.05127, -0.21306),
    float2(-0.62394, -0.29880), float2(0.91332, -0.22661), float2(-0.26692, -0.66667),
    float2(-0.48110, -0.61843), float2(-0.77876, 0.60846), float2(0.64417, 0.13885),
    float2(-0.65024, 0.62029), float2(0.32311, 0.35705), float2(-0.68197, -0.59150),
    float2(-0.85234, 0.01171), float2(0.37614, -0.03924), float2(-0.72315, -0.56355),
    float2(0.93015, -0.26667), float2(0.60968, 0.68732), float2(-0.58864, 0.73174),
    float2(-0.21944, -0.22847), float2(0.15167, -0.90753), float2(-0.58296, 0.34139),
    float2(-0.08156, -0.52934), float2(0.83030, -0.15094), float2(-0.51513, 0.29387),
    float2(-0.52479, -0.01479), float2(-0.53371, -0.84322), float2(0.43249, 0.88997),
    float2(0.03890, 0.50027), float2(-0.32768, -0.52829), float2(-0.55045, -0.59270),
    float2(0.40036, 0.67385), float2(0.13557, -0.95491), float2(-0.74071, 0.52493),
    float2(-0.59722, 0.13767), float2(-0.43758, 0.79344), float2(-0.17129, 0.97488),
    float2(0.49653, -0.74744), float2(0.00132, 0.67214), float2(-0.59438, 0.69221),
    float2(0.01055, 0.13365), float2(0.75709, -0.05307), float2(0.59110, 0.12340),
    float2(0.39353, -0.61364), float2(-0.11281, 0.26734), float2(0.42050, -0.12054),
    float2(0.93664, 0.29670), float2(0.15789, 0.73766), float2(-0.53816, 0.05355),
    float2(0.69641, -0.60089), float2(0.14179, 0.97347), float2(0.17322, -0.61564),
    float2(0.87005, 0.11805), float2(-0.91030, 0.14630), float2(0.05276, -0.87119),
    float2(0.37563, 0.01303), float2(-0.19572, 0.39999), float2(0.50350, -0.27239),
    float2(0.03740, 0.20867), float2(-0.05993, -0.89653), float2(-0.64105, -0.73096),
    float2(-0.62054, 0.46444), float2(-0.03595, -0.07520), float2(0.46488, -0.34902),
    float2(0.18952, -0.49486), float2(0.94738, -0.03755), float2(0.11723, -0.52733),
    float2(-0.33040, 0.15836), float2(0.28326, 0.28476), float2(-0.42063, -0.83447),
    float2(0.59938, 0.48113), float2(-0.12424, -0.59581), float2(-0.42677, 0.19188),
    float2(0.35924, 0.46332), float2(0.10706, 0.19259), float2(-0.40589, 0.31582),
    float2(-0.86801, -0.42697), float2(-0.01565, -0.45124)
};

struct FencePassOut {
    float4 Albedo   : SV_Target0;
    float4 Normal   : SV_Target1;
    float4 Material : SV_Target2;
    float2 Velocity : SV_Target3;
};
float2 OctWrapFencePass(float2 v) { return (1.0 - abs(v.yx)) * float2(v.x >= 0 ? 1 : -1, v.y >= 0 ? 1 : -1); }
float2 OctEncodeFencePass(float3 n) {
    n /= (abs(n.x) + abs(n.y) + abs(n.z));
    n.xy = n.z >= 0 ? n.xy : OctWrapFencePass(n.xy);
    return n.xy * 0.5 + 0.5;
}
FencePassOut MainFencePass(float4 pos : SV_Position, float3 nrm : NORMAL, float2 uv : TEXCOORD0, float4 curClip : TEXCOORD1, float4 prevClip : TEXCOORD2) {
    FencePassOut o;
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(2.0, 1.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 1.05, albedo.a);
    o.Normal = float4(OctEncodeFencePass(n), saturate(gRoughnessScale * 1.0), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.0, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
    return o;
}

struct VsOutFramePass { float4 pos : SV_Position; float2 uv : TEXCOORD0; };
VsOutFramePass FullscreenFramePass(uint id : SV_VertexID) {
    VsOutFramePass o;
    o.uv = float2((id << 1) & 2, id & 2);
    o.pos = float4(o.uv * float2(2, -2) + float2(-1, 1), 0.5, 1);
    return o;
}

static const float2 kPoissonFB1C[16] = {
    float2(-0.05560, -0.18083), float2(-0.77179, 0.63348), float2(-0.13576, 0.66404),
    float2(0.31849, -0.47660), float2(0.30322, 0.70168), float2(-0.02135, 0.03915),
    float2(0.41576, -0.07495), float2(0.11016, 0.54415), float2(-0.09029, 0.62677),
    float2(0.71545, 0.03601), float2(-0.46614, -0.59957), float2(0.74044, -0.41963),
    float2(0.49801, 0.03301), float2(0.37007, -0.38438), float2(-0.44248, -0.25071),
    float2(0.51583, -0.41467)
};

struct InputPassOut {
    float4 Albedo   : SV_Target0;
    float4 Normal   : SV_Target1;
    float4 Material : SV_Target2;
    float2 Velocity : SV_Target3;
};
float2 OctWrapInputPass(float2 v) { return (1.0 - abs(v.yx)) * float2(v.x >= 0 ? 1 : -1, v.y >= 0 ? 1 : -1); }
float2 OctEncodeInputPass(float3 n) {
    n /= (abs(n.x) + abs(n.y) + abs(n.z));
    n.xy = n.z >= 0 ? n.xy : OctWrapInputPass(n.xy);
    return n.xy * 0.5 + 0.5;
}
InputPassOut MainInputPass(float4 pos : SV_Position, float3 nrm : NORMAL, float2 uv : TEXCOORD0, float4 curClip : TEXCOORD1, float4 prevClip : TEXCOORD2) {
    InputPassOut o;
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(2.0, 4.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 1.0, albedo.a);
    o.Normal = float4(OctEncodeInputPass(n), saturate(gRoughnessScale * 1.1), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.0, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
    return o;
}

struct VsOutRegionPassPacked { float4 pos : SV_Position; float2 uv : TEXCOORD0; };
VsOutRegionPassPacked FullscreenRegionPassPacked(uint id : SV_VertexID) {
    VsOutRegionPassPacked o;
    o.uv = float2((id << 1) & 2, id & 2);
    o.pos = float4(o.uv * float2(2, -2) + float2(-1, 1), 0.5, 1);
    return o;
}

static const float2 kPoisson6591[64] = {
    float2(-0.12614, 0.58441), float2(-0.66214, -0.67796), float2(-0.14481, -0.07554),
    float2(0.23878, 0.69101), float2(0.42780, -0.07026), float2(-0.67760, 0.50163),
    float2(0.11634, -0.83157), float2(0.02248, 0.87242), float2(-0.11232, 0.70019),
    float2(-0.18947, -0.95629), float2(0.65588, -0.03901), float2(0.01901, 0.46650),
    float2(-0.92953, 0.14882), float2(0.84186, -0.14074), float2(0.31536, 0.10122),
    float2(0.03189, -0.34593), float2(0.52369, 0.78488), float2(-0.35493, 0.20795),
    float2(-0.29373, 0.65076), float2(0.55444, 0.75955), float2(0.10341, -0.19145),
    float2(-0.86034, 0.11945), float2(-0.11107, -0.83042), float2(0.32148, -0.17521),
    float2(-0.51594, -0.69995), float2(-0.25224, 0.93566), float2(0.20595, 0.40681),
    float2(0.56676, 0.04726), float2(-0.75038, -0.62742), float2(0.32860, 0.41816),
    float2(0.51288, -0.72802), float2(-0.86774, 0.34316), float2(0.02149, -0.98086),
    float2(0.16252, 0.12861), float2(0.15121, 0.86002), float2(0.28274, -0.65263),
    float2(0.07180, -0.16854), float2(0.57091, -0.77190), float2(-0.45956, 0.20629),
    float2(0.65714, -0.02059), float2(0.41151, -0.24350), float2(-0.80769, 0.27573),
    float2(-0.91189, 0.25541), float2(-0.27537, -0.57307), float2(0.92197, -0.36426),
    float2(-0.58381, -0.77146), float2(-0.13735, -0.71558), float2(0.38982, 0.08615),
    float2(-0.02510, -0.38923), float2(-0.27478, 0.03334), float2(0.53020, -0.84416),
    float2(-0.35866, -0.20823), float2(-0.06317, 0.29021), float2(0.07895, 0.02563),
    float2(-0.06597, -0.23052), float2(0.67763, -0.04894), float2(-0.07472, 0.42422),
    float2(0.33223, -0.02220), float2(-0.78171, 0.24203), float2(0.26469, -0.58331),
    float2(-0.69658, -0.04902), float2(0.11816, -0.15487), float2(-0.22296, -0.76738),
    float2(-0.14401, 0.95239)
};

static const float2 kPoissonC677[32] = {
    float2(-0.48436, -0.05646), float2(0.51489, 0.58165), float2(0.79629, -0.16681),
    float2(0.06429, -0.91592), float2(-0.48209, -0.69416), float2(0.22552, 0.30491),
    float2(-0.44742, -0.88344), float2(-0.14544, 0.77320), float2(0.11663, -0.81444),
    float2(0.24453, -0.12951), float2(0.82037, -0.37403), float2(0.08013, -0.25774),
    float2(-0.76065, 0.21486), float2(0.26029, 0.89190), float2(0.58143, -0.72629),
    float2(0.81756, 0.23546), float2(-0.14770, -0.86262), float2(0.04438, 0.22430),
    float2(-0.21266, -0.77305), float2(-0.32739, 0.45892), float2(0.64935, 0.42097),
    float2(-0.55725, -0.80734), float2(0.64011, -0.25867), float2(-0.21407, 0.88088),
    float2(-0.61505, -0.11285), float2(0.29077, 0.12980), float2(0.10782, 0.19069),
    float2(-0.40995, -0.60426), float2(-0.04757, 0.24693), float2(0.55968, -0.14679),
    float2(0.62648, -0.66580), float2(0.20163, -0.58448)
};

struct ChunkPassDenseOut {
    float4 Albedo   : SV_Target0;
    float4 Normal   : SV_Target1;
    float4 Material : SV_Target2;
    float2 Velocity : SV_Target3;
};
float2 OctWrapChunkPassDense(float2 v) { return (1.0 - abs(v.yx)) * float2(v.x >= 0 ? 1 : -1, v.y >= 0 ? 1 : -1); }
float2 OctEncodeChunkPassDense(float3 n) {
    n /= (abs(n.x) + abs(n.y) + abs(n.z));
    n.xy = n.z >= 0 ? n.xy : OctWrapChunkPassDense(n.xy);
    return n.xy * 0.5 + 0.5;
}
ChunkPassDenseOut MainChunkPassDense(float4 pos : SV_Position, float3 nrm : NORMAL, float2 uv : TEXCOORD0, float4 curClip : TEXCOORD1, float4 prevClip : TEXCOORD2) {
    ChunkPassDenseOut o;
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(2.0, 2.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 1.0, albedo.a);
    o.Normal = float4(OctEncodeChunkPassDense(n), saturate(gRoughnessScale * 0.9), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.25, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
    return o;
}

struct VsOutEntryPass { float4 pos : SV_Position; float2 uv : TEXCOORD0; };
VsOutEntryPass FullscreenEntryPass(uint id : SV_VertexID) {
    VsOutEntryPass o;
    o.uv = float2((id << 1) & 2, id & 2);
    o.pos = float4(o.uv * float2(2, -2) + float2(-1, 1), 0.5, 1);
    return o;
}

struct ProbePassOut {
    float4 Albedo   : SV_Target0;
    float4 Normal   : SV_Target1;
    float4 Material : SV_Target2;
    float2 Velocity : SV_Target3;
};
float2 OctWrapProbePass(float2 v) { return (1.0 - abs(v.yx)) * float2(v.x >= 0 ? 1 : -1, v.y >= 0 ? 1 : -1); }
float2 OctEncodeProbePass(float3 n) {
    n /= (abs(n.x) + abs(n.y) + abs(n.z));
    n.xy = n.z >= 0 ? n.xy : OctWrapProbePass(n.xy);
    return n.xy * 0.5 + 0.5;
}
ProbePassOut MainProbePass(float4 pos : SV_Position, float3 nrm : NORMAL, float2 uv : TEXCOORD0, float4 curClip : TEXCOORD1, float4 prevClip : TEXCOORD2) {
    ProbePassOut o;
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(4.0, 4.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 0.98, albedo.a);
    o.Normal = float4(OctEncodeProbePass(n), saturate(gRoughnessScale * 1.0), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.25, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
    return o;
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
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(1.0, 1.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 1.05, albedo.a);
    o.Normal = float4(OctEncodeNodePass(n), saturate(gRoughnessScale * 1.0), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.25, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
    return o;
}

struct VsOutGlyphPassLocal { float4 pos : SV_Position; float2 uv : TEXCOORD0; };
VsOutGlyphPassLocal FullscreenGlyphPassLocal(uint id : SV_VertexID) {
    VsOutGlyphPassLocal o;
    o.uv = float2((id << 1) & 2, id & 2);
    o.pos = float4(o.uv * float2(2, -2) + float2(-1, 1), 1, 1);
    return o;
}

static const float2 kPoisson5311[24] = {
    float2(0.08275, -0.57557), float2(-0.14648, -0.14710), float2(-0.76030, -0.47167),
    float2(-0.45043, 0.04847), float2(-0.00503, 0.36064), float2(-0.03506, 0.09618),
    float2(-0.25676, 0.66768), float2(0.68651, -0.49596), float2(0.56493, -0.32533),
    float2(0.63687, 0.35309), float2(-0.72712, -0.16162), float2(0.03494, 0.13042),
    float2(0.58849, 0.27716), float2(0.05097, -0.63291), float2(0.48605, -0.80478),
    float2(0.07122, 0.95003), float2(0.50392, -0.77794), float2(-0.70332, -0.22172),
    float2(0.00215, -0.35369), float2(-0.25805, 0.50831), float2(-0.11154, 0.16775),
    float2(-0.92470, -0.01453), float2(0.74840, 0.55898), float2(0.33507, 0.93416)
};

struct GlyphPassOut {
    float4 Albedo   : SV_Target0;
    float4 Normal   : SV_Target1;
    float4 Material : SV_Target2;
    float2 Velocity : SV_Target3;
};
float2 OctWrapGlyphPass(float2 v) { return (1.0 - abs(v.yx)) * float2(v.x >= 0 ? 1 : -1, v.y >= 0 ? 1 : -1); }
float2 OctEncodeGlyphPass(float3 n) {
    n /= (abs(n.x) + abs(n.y) + abs(n.z));
    n.xy = n.z >= 0 ? n.xy : OctWrapGlyphPass(n.xy);
    return n.xy * 0.5 + 0.5;
}
GlyphPassOut MainGlyphPass(float4 pos : SV_Position, float3 nrm : NORMAL, float2 uv : TEXCOORD0, float4 curClip : TEXCOORD1, float4 prevClip : TEXCOORD2) {
    GlyphPassOut o;
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(2.0, 4.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 1.05, albedo.a);
    o.Normal = float4(OctEncodeGlyphPass(n), saturate(gRoughnessScale * 1.1), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.25, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
    return o;
}

struct VsOutVoicePass { float4 pos : SV_Position; float2 uv : TEXCOORD0; };
VsOutVoicePass FullscreenVoicePass(uint id : SV_VertexID) {
    VsOutVoicePass o;
    o.uv = float2((id << 1) & 2, id & 2);
    o.pos = float4(o.uv * float2(2, -2) + float2(-1, 1), 0.5, 1);
    return o;
}

struct VsOutIslandPass { float4 pos : SV_Position; float2 uv : TEXCOORD0; };
VsOutIslandPass FullscreenIslandPass(uint id : SV_VertexID) {
    VsOutIslandPass o;
    o.uv = float2((id << 1) & 2, id & 2);
    o.pos = float4(o.uv * float2(2, -2) + float2(-1, 1), 0, 1);
    return o;
}

static const float2 kPoisson3470[32] = {
    float2(0.00652, -0.69207), float2(-0.06460, -0.38589), float2(0.77422, -0.60008),
    float2(-0.40751, 0.90759), float2(-0.91602, -0.05456), float2(-0.02481, 0.04314),
    float2(-0.05172, -0.20238), float2(-0.71835, 0.51912), float2(0.95741, -0.22855),
    float2(0.82504, 0.17233), float2(-0.09036, -0.59981), float2(-0.35045, -0.48432),
    float2(-0.46025, -0.39468), float2(-0.97702, -0.11075), float2(0.62117, 0.09006),
    float2(-0.62540, -0.50618), float2(-0.35866, 0.23757), float2(0.32720, 0.04771),
    float2(0.73633, -0.40919), float2(0.16994, 0.27526), float2(-0.19839, -0.69957),
    float2(-0.21028, 0.66879), float2(-0.24290, 0.40989), float2(-0.77787, -0.43769),
    float2(0.56911, 0.75933), float2(-0.82762, 0.14409), float2(-0.19165, 0.08428),
    float2(0.25661, -0.70899), float2(0.21264, 0.73942), float2(-0.21525, -0.30068),
    float2(0.36741, 0.63589), float2(0.13638, -0.79393)
};

struct ReplicaPassExOut {
    float4 Albedo   : SV_Target0;
    float4 Normal   : SV_Target1;
    float4 Material : SV_Target2;
    float2 Velocity : SV_Target3;
};
float2 OctWrapReplicaPassEx(float2 v) { return (1.0 - abs(v.yx)) * float2(v.x >= 0 ? 1 : -1, v.y >= 0 ? 1 : -1); }
float2 OctEncodeReplicaPassEx(float3 n) {
    n /= (abs(n.x) + abs(n.y) + abs(n.z));
    n.xy = n.z >= 0 ? n.xy : OctWrapReplicaPassEx(n.xy);
    return n.xy * 0.5 + 0.5;
}
ReplicaPassExOut MainReplicaPassEx(float4 pos : SV_Position, float3 nrm : NORMAL, float2 uv : TEXCOORD0, float4 curClip : TEXCOORD1, float4 prevClip : TEXCOORD2) {
    ReplicaPassExOut o;
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(4.0, 1.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 1.0, albedo.a);
    o.Normal = float4(OctEncodeReplicaPassEx(n), saturate(gRoughnessScale * 1.0), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.25, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
    return o;
}

static const float2 kPoissonAEA6[64] = {
    float2(-0.16035, 0.38867), float2(-0.24143, -0.77418), float2(-0.68274, 0.68918),
    float2(-0.44158, 0.54014), float2(0.02801, -0.12403), float2(0.47885, 0.38173),
    float2(0.28224, 0.61647), float2(0.72458, -0.45754), float2(-0.25120, -0.64156),
    float2(0.43503, 0.08375), float2(0.33417, -0.12307), float2(-0.37103, -0.55454),
    float2(-0.04340, -0.88119), float2(0.39412, 0.39749), float2(-0.85509, 0.00318),
    float2(0.30700, 0.13634), float2(-0.55554, -0.74085), float2(-0.13989, 0.18544),
    float2(0.62380, -0.72496), float2(0.15695, 0.50619), float2(0.26177, 0.10175),
    float2(0.61005, -0.29088), float2(-0.25647, -0.94062), float2(0.46507, -0.47142),
    float2(0.84938, 0.07283), float2(-0.18275, -0.16477), float2(-0.50821, 0.03721),
    float2(0.57726, 0.16488), float2(-0.77963, -0.38900), float2(-0.01610, -0.05464),
    float2(-0.01173, -0.13748), float2(-0.62033, -0.47466), float2(-0.04365, 0.96593),
    float2(-0.82150, -0.54296), float2(-0.07373, -0.13453), float2(0.21863, 0.28756),
    float2(0.48020, 0.45083), float2(0.36856, 0.20906), float2(-0.36793, 0.07186),
    float2(-0.55107, -0.51509), float2(0.59644, -0.58705), float2(-0.45571, -0.53255),
    float2(0.16228, 0.61158), float2(0.47845, 0.58071), float2(-0.90706, -0.03399),
    float2(-0.04445, -0.40440), float2(-0.02713, -0.12197), float2(-0.94238, -0.32040),
    float2(-0.50240, -0.12753), float2(0.12083, 0.11001), float2(0.22100, 0.07834),
    float2(-0.19495, -0.09027), float2(0.41504, 0.42675), float2(0.33421, 0.90877),
    float2(-0.62518, -0.38039), float2(0.81286, 0.40861), float2(-0.15593, -0.53203),
    float2(-0.60537, 0.74457), float2(-0.03850, 0.57531), float2(-0.54191, -0.73957),
    float2(0.22857, -0.61734), float2(-0.66842, 0.14273), float2(0.17880, -0.42284),
    float2(0.51900, -0.60131)
};

struct VsOutSpanPassFast { float4 pos : SV_Position; float2 uv : TEXCOORD0; };
VsOutSpanPassFast FullscreenSpanPassFast(uint id : SV_VertexID) {
    VsOutSpanPassFast o;
    o.uv = float2((id << 1) & 2, id & 2);
    o.pos = float4(o.uv * float2(2, -2) + float2(-1, 1), 0.5, 1);
    return o;
}

struct VsOutSlotPass { float4 pos : SV_Position; float2 uv : TEXCOORD0; };
VsOutSlotPass FullscreenSlotPass(uint id : SV_VertexID) {
    VsOutSlotPass o;
    o.uv = float2((id << 1) & 2, id & 2);
    o.pos = float4(o.uv * float2(2, -2) + float2(-1, 1), 0.5, 1);
    return o;
}

static const float2 kPoissonB807[16] = {
    float2(0.72778, -0.45386), float2(0.21675, -0.32649), float2(-0.73387, -0.51624),
    float2(0.09742, -0.33177), float2(-0.04395, 0.03541), float2(0.27591, 0.31835),
    float2(-0.00473, 0.80224), float2(0.07746, -0.70389), float2(-0.04057, -0.11233),
    float2(-0.80403, 0.15388), float2(0.63025, -0.42336), float2(-0.62820, -0.61453),
    float2(-0.68992, -0.67652), float2(0.46067, 0.50766), float2(-0.50866, 0.26998),
    float2(0.04726, -0.32467)
};

struct EntryPassSharedOut {
    float4 Albedo   : SV_Target0;
    float4 Normal   : SV_Target1;
    float4 Material : SV_Target2;
    float2 Velocity : SV_Target3;
};
float2 OctWrapEntryPassShared(float2 v) { return (1.0 - abs(v.yx)) * float2(v.x >= 0 ? 1 : -1, v.y >= 0 ? 1 : -1); }
float2 OctEncodeEntryPassShared(float3 n) {
    n /= (abs(n.x) + abs(n.y) + abs(n.z));
    n.xy = n.z >= 0 ? n.xy : OctWrapEntryPassShared(n.xy);
    return n.xy * 0.5 + 0.5;
}
EntryPassSharedOut MainEntryPassShared(float4 pos : SV_Position, float3 nrm : NORMAL, float2 uv : TEXCOORD0, float4 curClip : TEXCOORD1, float4 prevClip : TEXCOORD2) {
    EntryPassSharedOut o;
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(1.0, 1.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 1.0, albedo.a);
    o.Normal = float4(OctEncodeEntryPassShared(n), saturate(gRoughnessScale * 1.0), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.0, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
    return o;
}

static const float2 kPoisson0E94[32] = {
    float2(-0.15845, -0.08685), float2(0.90963, -0.16227), float2(0.04610, -0.85547),
    float2(0.47983, 0.19320), float2(-0.18317, -0.89205), float2(0.76077, 0.38047),
    float2(0.39426, 0.59242), float2(-0.55838, -0.04678), float2(0.06927, 0.22905),
    float2(-0.98109, -0.08213), float2(0.68149, 0.65614), float2(-0.08525, -0.17396),
    float2(0.49647, 0.46403), float2(0.04647, 0.13778), float2(-0.22047, 0.95044),
    float2(0.26933, 0.05378), float2(0.15856, -0.61897), float2(-0.01661, 0.09370),
    float2(-0.13575, -0.80479), float2(0.25395, -0.71072), float2(-0.36776, -0.31044),
    float2(0.25033, 0.21142), float2(-0.61984, -0.72481), float2(0.58594, -0.44708),
    float2(0.48044, 0.02142), float2(0.40357, -0.55609), float2(0.15248, 0.41850),
    float2(0.32539, -0.91157), float2(0.67412, 0.37038), float2(-0.11586, -0.68321),
    float2(-0.86684, 0.24956), float2(-0.06115, -0.57186)
};

struct VsOutBucketPass { float4 pos : SV_Position; float2 uv : TEXCOORD0; };
VsOutBucketPass FullscreenBucketPass(uint id : SV_VertexID) {
    VsOutBucketPass o;
    o.uv = float2((id << 1) & 2, id & 2);
    o.pos = float4(o.uv * float2(2, -2) + float2(-1, 1), 0, 1);
    return o;
}

static const float2 kPoisson98A6[32] = {
    float2(0.56328, -0.38333), float2(0.26819, -0.65253), float2(-0.67055, -0.07314),
    float2(-0.01151, -0.94505), float2(0.11526, 0.36707), float2(-0.28963, 0.44427),
    float2(-0.02672, -0.04796), float2(-0.69666, -0.38101), float2(-0.01916, 0.23744),
    float2(0.61644, 0.41417), float2(-0.67998, 0.55238), float2(-0.70798, 0.68305),
    float2(0.54746, 0.36896), float2(0.38085, 0.00062), float2(-0.23860, 0.02920),
    float2(0.50998, 0.72971), float2(0.40607, 0.35055), float2(-0.28301, 0.04347),
    float2(-0.16167, 0.40784), float2(-0.48771, -0.38527), float2(-0.53765, 0.80895),
    float2(0.29390, 0.37301), float2(-0.31727, 0.41044), float2(0.64839, -0.64947),
    float2(0.02205, 0.99422), float2(0.64393, 0.45256), float2(0.24298, 0.72242),
    float2(-0.38663, -0.28439), float2(0.67115, 0.62800), float2(-0.33561, 0.18349),
    float2(-0.48651, -0.64641), float2(0.15595, -0.52824)
};

struct BonePassSharedOut {
    float4 Albedo   : SV_Target0;
    float4 Normal   : SV_Target1;
    float4 Material : SV_Target2;
    float2 Velocity : SV_Target3;
};
float2 OctWrapBonePassShared(float2 v) { return (1.0 - abs(v.yx)) * float2(v.x >= 0 ? 1 : -1, v.y >= 0 ? 1 : -1); }
float2 OctEncodeBonePassShared(float3 n) {
    n /= (abs(n.x) + abs(n.y) + abs(n.z));
    n.xy = n.z >= 0 ? n.xy : OctWrapBonePassShared(n.xy);
    return n.xy * 0.5 + 0.5;
}
BonePassSharedOut MainBonePassShared(float4 pos : SV_Position, float3 nrm : NORMAL, float2 uv : TEXCOORD0, float4 curClip : TEXCOORD1, float4 prevClip : TEXCOORD2) {
    BonePassSharedOut o;
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(1.0, 4.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 0.98, albedo.a);
    o.Normal = float4(OctEncodeBonePassShared(n), saturate(gRoughnessScale * 1.0), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.0, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
    return o;
}

struct VsOutTicketPass { float4 pos : SV_Position; float2 uv : TEXCOORD0; };
VsOutTicketPass FullscreenTicketPass(uint id : SV_VertexID) {
    VsOutTicketPass o;
    o.uv = float2((id << 1) & 2, id & 2);
    o.pos = float4(o.uv * float2(2, -2) + float2(-1, 1), 0.5, 1);
    return o;
}

struct CursorPassLiteOut {
    float4 Albedo   : SV_Target0;
    float4 Normal   : SV_Target1;
    float4 Material : SV_Target2;
    float2 Velocity : SV_Target3;
};
float2 OctWrapCursorPassLite(float2 v) { return (1.0 - abs(v.yx)) * float2(v.x >= 0 ? 1 : -1, v.y >= 0 ? 1 : -1); }
float2 OctEncodeCursorPassLite(float3 n) {
    n /= (abs(n.x) + abs(n.y) + abs(n.z));
    n.xy = n.z >= 0 ? n.xy : OctWrapCursorPassLite(n.xy);
    return n.xy * 0.5 + 0.5;
}
CursorPassLiteOut MainCursorPassLite(float4 pos : SV_Position, float3 nrm : NORMAL, float2 uv : TEXCOORD0, float4 curClip : TEXCOORD1, float4 prevClip : TEXCOORD2) {
    CursorPassLiteOut o;
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(2.0, 4.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 1.05, albedo.a);
    o.Normal = float4(OctEncodeCursorPassLite(n), saturate(gRoughnessScale * 1.1), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.25, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
    return o;
}

struct PixelPassSharedOut {
    float4 Albedo   : SV_Target0;
    float4 Normal   : SV_Target1;
    float4 Material : SV_Target2;
    float2 Velocity : SV_Target3;
};
float2 OctWrapPixelPassShared(float2 v) { return (1.0 - abs(v.yx)) * float2(v.x >= 0 ? 1 : -1, v.y >= 0 ? 1 : -1); }
float2 OctEncodePixelPassShared(float3 n) {
    n /= (abs(n.x) + abs(n.y) + abs(n.z));
    n.xy = n.z >= 0 ? n.xy : OctWrapPixelPassShared(n.xy);
    return n.xy * 0.5 + 0.5;
}
PixelPassSharedOut MainPixelPassShared(float4 pos : SV_Position, float3 nrm : NORMAL, float2 uv : TEXCOORD0, float4 curClip : TEXCOORD1, float4 prevClip : TEXCOORD2) {
    PixelPassSharedOut o;
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(2.0, 4.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 0.98, albedo.a);
    o.Normal = float4(OctEncodePixelPassShared(n), saturate(gRoughnessScale * 0.9), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.0, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
    return o;
}

