// vertex/shader_219.hlsl -- ath shader 41.30-beta
#include "/Engine/Global/common.ush"
struct VsOutIslandPassFast { float4 pos : SV_Position; float2 uv : TEXCOORD0; };
VsOutIslandPassFast FullscreenIslandPassFast(uint id : SV_VertexID) {
    VsOutIslandPassFast o;
    o.uv = float2((id << 1) & 2, id & 2);
    o.pos = float4(o.uv * float2(2, -2) + float2(-1, 1), 0.5, 1);
    return o;
}

struct VsOutCursorPass { float4 pos : SV_Position; float2 uv : TEXCOORD0; };
VsOutCursorPass FullscreenCursorPass(uint id : SV_VertexID) {
    VsOutCursorPass o;
    o.uv = float2((id << 1) & 2, id & 2);
    o.pos = float4(o.uv * float2(2, -2) + float2(-1, 1), 0, 1);
    return o;
}

static const float2 kPoissonFA30[16] = {
    float2(-0.70057, 0.11825), float2(0.10443, 0.06138), float2(-0.14490, 0.98475),
    float2(-0.01923, -0.80239), float2(-0.25821, -0.93661), float2(0.53216, -0.09399),
    float2(0.58517, 0.43417), float2(-0.25775, 0.45723), float2(0.37594, -0.82153),
    float2(0.48451, -0.86088), float2(0.41721, 0.83015), float2(-0.10462, 0.97070),
    float2(0.47321, 0.64996), float2(0.06630, -0.36543), float2(0.75492, 0.36780),
    float2(0.45621, 0.68846)
};

static const float2 kPoisson40F7[96] = {
    float2(-0.60997, 0.34437), float2(-0.29993, -0.10102), float2(0.40451, 0.29302),
    float2(-0.56513, 0.33238), float2(0.15275, 0.76217), float2(-0.60945, 0.49490),
    float2(-0.70471, -0.30133), float2(-0.01005, 0.63090), float2(0.14072, -0.85068),
    float2(-0.39263, -0.70679), float2(0.17619, 0.66515), float2(-0.26638, 0.40065),
    float2(-0.50331, 0.43875), float2(0.29898, -0.26655), float2(0.52800, 0.24624),
    float2(-0.01322, -0.98618), float2(-0.11045, -0.39518), float2(-0.26919, 0.52081),
    float2(0.46261, 0.08304), float2(-0.25203, -0.19002), float2(-0.40282, -0.35620),
    float2(-0.39564, -0.75121), float2(-0.76037, -0.10608), float2(0.72454, 0.13690),
    float2(0.22068, -0.81207), float2(-0.64995, -0.42356), float2(-0.89454, -0.35125),
    float2(0.22313, 0.07921), float2(-0.20037, -0.72163), float2(0.68272, -0.57704),
    float2(0.06654, -0.04639), float2(-0.45264, -0.18246), float2(0.37593, 0.53260),
    float2(-0.39882, -0.48346), float2(0.25093, -0.63847), float2(0.10427, -0.16745),
    float2(-0.69087, -0.15633), float2(-0.97219, -0.14918), float2(-0.03297, 0.73556),
    float2(-0.75119, -0.07388), float2(0.82612, 0.01439), float2(0.50439, -0.04079),
    float2(0.17574, -0.61917), float2(0.86611, -0.37639), float2(-0.04875, -0.85735),
    float2(0.09656, -0.70641), float2(0.59685, -0.69196), float2(0.31422, 0.76681),
    float2(-0.35937, -0.39046), float2(-0.54454, 0.21734), float2(0.09400, 0.29382),
    float2(0.07301, -0.04782), float2(-0.24890, 0.61210), float2(0.08062, 0.61220),
    float2(-0.92862, -0.36185), float2(-0.23961, 0.00443), float2(0.03370, 0.51333),
    float2(0.48468, -0.69304), float2(0.43032, 0.23604), float2(0.36617, -0.53980),
    float2(-0.85896, 0.50723), float2(-0.06919, 0.18121), float2(-0.42430, -0.62171),
    float2(0.62632, -0.47935), float2(-0.38053, -0.48903), float2(0.67672, -0.69555),
    float2(0.66334, 0.05337), float2(-0.29401, -0.57632), float2(-0.33066, 0.71218),
    float2(-0.03835, 0.79043), float2(-0.57432, -0.44218), float2(0.63004, -0.29593),
    float2(-0.28119, -0.94719), float2(0.01571, 0.25632), float2(-0.46943, -0.69992),
    float2(0.30037, 0.37333), float2(0.28215, 0.38432), float2(0.14990, -0.57994),
    float2(-0.60493, -0.03603), float2(-0.57824, 0.15666), float2(0.83509, 0.19462),
    float2(-0.16596, -0.60827), float2(-0.05273, 0.42150), float2(-0.63604, 0.74311),
    float2(0.53076, -0.57602), float2(0.89110, -0.31207), float2(-0.03153, 0.73710),
    float2(-0.24643, -0.23755), float2(0.09271, -0.27020), float2(-0.04041, 0.16631),
    float2(0.60077, -0.40719), float2(0.90699, -0.24906), float2(0.77310, 0.50008),
    float2(-0.27911, 0.21961), float2(0.99079, 0.04125), float2(-0.79381, 0.46377)
};

struct VsOutLanePass { float4 pos : SV_Position; float2 uv : TEXCOORD0; };
VsOutLanePass FullscreenLanePass(uint id : SV_VertexID) {
    VsOutLanePass o;
    o.uv = float2((id << 1) & 2, id & 2);
    o.pos = float4(o.uv * float2(2, -2) + float2(-1, 1), 0, 1);
    return o;
}

struct VsOutSpanPassLocal { float4 pos : SV_Position; float2 uv : TEXCOORD0; };
VsOutSpanPassLocal FullscreenSpanPassLocal(uint id : SV_VertexID) {
    VsOutSpanPassLocal o;
    o.uv = float2((id << 1) & 2, id & 2);
    o.pos = float4(o.uv * float2(2, -2) + float2(-1, 1), 0.5, 1);
    return o;
}

struct VoicePassOut {
    float4 Albedo   : SV_Target0;
    float4 Normal   : SV_Target1;
    float4 Material : SV_Target2;
    float2 Velocity : SV_Target3;
};
float2 OctWrapVoicePass(float2 v) { return (1.0 - abs(v.yx)) * float2(v.x >= 0 ? 1 : -1, v.y >= 0 ? 1 : -1); }
float2 OctEncodeVoicePass(float3 n) {
    n /= (abs(n.x) + abs(n.y) + abs(n.z));
    n.xy = n.z >= 0 ? n.xy : OctWrapVoicePass(n.xy);
    return n.xy * 0.5 + 0.5;
}
VoicePassOut MainVoicePass(float4 pos : SV_Position, float3 nrm : NORMAL, float2 uv : TEXCOORD0, float4 curClip : TEXCOORD1, float4 prevClip : TEXCOORD2) {
    VoicePassOut o;
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(2.0, 1.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 1.0, albedo.a);
    o.Normal = float4(OctEncodeVoicePass(n), saturate(gRoughnessScale * 1.1), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.0, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
    return o;
}

