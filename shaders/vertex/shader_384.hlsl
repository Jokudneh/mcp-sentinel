// vertex/shader_384.hlsl -- ath shader 41.30-beta
#include "/Engine/Global/common.ush"
struct TokenPassLinearOut {
    float4 Albedo   : SV_Target0;
    float4 Normal   : SV_Target1;
    float4 Material : SV_Target2;
    float2 Velocity : SV_Target3;
};
float2 OctWrapTokenPassLinear(float2 v) { return (1.0 - abs(v.yx)) * float2(v.x >= 0 ? 1 : -1, v.y >= 0 ? 1 : -1); }
float2 OctEncodeTokenPassLinear(float3 n) {
    n /= (abs(n.x) + abs(n.y) + abs(n.z));
    n.xy = n.z >= 0 ? n.xy : OctWrapTokenPassLinear(n.xy);
    return n.xy * 0.5 + 0.5;
}
TokenPassLinearOut MainTokenPassLinear(float4 pos : SV_Position, float3 nrm : NORMAL, float2 uv : TEXCOORD0, float4 curClip : TEXCOORD1, float4 prevClip : TEXCOORD2) {
    TokenPassLinearOut o;
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(2.0, 1.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 0.98, albedo.a);
    o.Normal = float4(OctEncodeTokenPassLinear(n), saturate(gRoughnessScale * 0.9), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.0, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
    return o;
}

struct VsOutPixelPassLite { float4 pos : SV_Position; float2 uv : TEXCOORD0; };
VsOutPixelPassLite FullscreenPixelPassLite(uint id : SV_VertexID) {
    VsOutPixelPassLite o;
    o.uv = float2((id << 1) & 2, id & 2);
    o.pos = float4(o.uv * float2(2, -2) + float2(-1, 1), 0.5, 1);
    return o;
}

struct ChannelPassOut {
    float4 Albedo   : SV_Target0;
    float4 Normal   : SV_Target1;
    float4 Material : SV_Target2;
    float2 Velocity : SV_Target3;
};
float2 OctWrapChannelPass(float2 v) { return (1.0 - abs(v.yx)) * float2(v.x >= 0 ? 1 : -1, v.y >= 0 ? 1 : -1); }
float2 OctEncodeChannelPass(float3 n) {
    n /= (abs(n.x) + abs(n.y) + abs(n.z));
    n.xy = n.z >= 0 ? n.xy : OctWrapChannelPass(n.xy);
    return n.xy * 0.5 + 0.5;
}
ChannelPassOut MainChannelPass(float4 pos : SV_Position, float3 nrm : NORMAL, float2 uv : TEXCOORD0, float4 curClip : TEXCOORD1, float4 prevClip : TEXCOORD2) {
    ChannelPassOut o;
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(4.0, 2.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 1.05, albedo.a);
    o.Normal = float4(OctEncodeChannelPass(n), saturate(gRoughnessScale * 1.0), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.25, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
    return o;
}

struct VsOutReplicaPassLite { float4 pos : SV_Position; float2 uv : TEXCOORD0; };
VsOutReplicaPassLite FullscreenReplicaPassLite(uint id : SV_VertexID) {
    VsOutReplicaPassLite o;
    o.uv = float2((id << 1) & 2, id & 2);
    o.pos = float4(o.uv * float2(2, -2) + float2(-1, 1), 0.5, 1);
    return o;
}

struct VsOutEpochPassLocal { float4 pos : SV_Position; float2 uv : TEXCOORD0; };
VsOutEpochPassLocal FullscreenEpochPassLocal(uint id : SV_VertexID) {
    VsOutEpochPassLocal o;
    o.uv = float2((id << 1) & 2, id & 2);
    o.pos = float4(o.uv * float2(2, -2) + float2(-1, 1), 0, 1);
    return o;
}

struct PacketPassOut {
    float4 Albedo   : SV_Target0;
    float4 Normal   : SV_Target1;
    float4 Material : SV_Target2;
    float2 Velocity : SV_Target3;
};
float2 OctWrapPacketPass(float2 v) { return (1.0 - abs(v.yx)) * float2(v.x >= 0 ? 1 : -1, v.y >= 0 ? 1 : -1); }
float2 OctEncodePacketPass(float3 n) {
    n /= (abs(n.x) + abs(n.y) + abs(n.z));
    n.xy = n.z >= 0 ? n.xy : OctWrapPacketPass(n.xy);
    return n.xy * 0.5 + 0.5;
}
PacketPassOut MainPacketPass(float4 pos : SV_Position, float3 nrm : NORMAL, float2 uv : TEXCOORD0, float4 curClip : TEXCOORD1, float4 prevClip : TEXCOORD2) {
    PacketPassOut o;
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(2.0, 2.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 1.05, albedo.a);
    o.Normal = float4(OctEncodePacketPass(n), saturate(gRoughnessScale * 1.1), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.25, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
    return o;
}

static const float2 kPoisson18EF[128] = {
    float2(-0.01174, -0.94307), float2(-0.34680, 0.04278), float2(-0.42899, 0.17371),
    float2(0.88002, 0.27037), float2(0.16980, 0.24636), float2(-0.68251, 0.66609),
    float2(-0.34689, 0.20014), float2(-0.70370, -0.64094), float2(-0.85062, -0.16983),
    float2(-0.43159, 0.56775), float2(-0.42438, 0.54584), float2(0.21690, -0.28464),
    float2(-0.34113, -0.83544), float2(-0.61433, 0.24406), float2(-0.66016, -0.20767),
    float2(0.82519, -0.52051), float2(0.69450, 0.58554), float2(-0.44090, -0.19460),
    float2(-0.02721, 0.66670), float2(-0.32924, 0.62177), float2(-0.40084, -0.75281),
    float2(0.09063, 0.28403), float2(0.51919, 0.58572), float2(0.14293, 0.49794),
    float2(-0.16130, 0.61809), float2(-0.06043, 0.27220), float2(0.60614, 0.29100),
    float2(-0.51826, -0.04695), float2(-0.36659, -0.37443), float2(0.48347, -0.26154),
    float2(-0.02151, -0.88281), float2(-0.03303, -0.35623), float2(0.67314, 0.53706),
    float2(0.52434, -0.13825), float2(0.68080, -0.61556), float2(-0.65725, 0.53671),
    float2(0.48142, 0.86800), float2(-0.60418, -0.77243), float2(-0.05008, -0.35317),
    float2(0.38107, -0.30187), float2(0.11384, 0.64362), float2(0.02235, -0.74659),
    float2(0.78048, 0.15314), float2(0.49702, 0.36291), float2(0.06497, -0.20637),
    float2(0.96436, 0.16876), float2(-0.03720, -0.58796), float2(-0.27866, -0.05519),
    float2(0.18751, 0.05419), float2(0.06580, -0.54115), float2(0.42485, -0.29385),
    float2(-0.66894, -0.54953), float2(0.38709, 0.15995), float2(-0.47110, 0.54882),
    float2(0.32421, -0.50043), float2(-0.82800, -0.50809), float2(-0.60134, -0.00197),
    float2(0.58038, 0.41917), float2(-0.42970, 0.08634), float2(-0.45703, -0.40680),
    float2(-0.72457, 0.23305), float2(-0.07538, -0.83408), float2(-0.10572, 0.27362),
    float2(-0.68168, -0.40645), float2(-0.46816, 0.58081), float2(-0.40735, 0.08117),
    float2(-0.17397, -0.08628), float2(-0.55618, 0.63985), float2(0.94462, -0.14652),
    float2(0.81329, -0.04736), float2(0.51106, -0.06060), float2(-0.35316, 0.19164),
    float2(0.46881, 0.03592), float2(-0.60379, -0.17433), float2(0.30752, 0.40844),
    float2(0.38618, 0.59787), float2(-0.31289, -0.16181), float2(-0.42914, -0.62304),
    float2(0.15034, -0.75574), float2(0.95681, 0.28122), float2(-0.24869, 0.90922),
    float2(-0.34961, 0.65984), float2(-0.24068, 0.43045), float2(0.05283, 0.11817),
    float2(-0.03374, -0.10558), float2(0.56795, -0.28129), float2(-0.19197, 0.83509),
    float2(-0.08984, 0.98076), float2(-0.02119, 0.95410), float2(0.74932, 0.17725),
    float2(0.69517, -0.01062), float2(-0.13111, 0.11052), float2(-0.94580, -0.22376),
    float2(-0.22775, 0.28687), float2(0.74331, -0.63234), float2(0.21459, 0.24478),
    float2(-0.55710, -0.10718), float2(0.84887, 0.28296), float2(-0.74110, -0.05306),
    float2(0.75782, 0.38956), float2(-0.66830, 0.10280), float2(-0.95122, 0.21528),
    float2(0.84385, -0.22349), float2(-0.02141, 0.88932), float2(0.82101, 0.56777),
    float2(0.32551, -0.11949), float2(0.06516, -0.76461), float2(-0.03455, -0.86457),
    float2(-0.08425, 0.39429), float2(-0.20427, -0.73945), float2(0.13585, -0.18519),
    float2(-0.17304, -0.17106), float2(-0.42270, 0.01783), float2(0.60027, -0.57279),
    float2(-0.20743, -0.51949), float2(0.28563, -0.08456), float2(-0.04552, -0.50327),
    float2(0.56498, -0.51617), float2(-0.65350, 0.60849), float2(0.45124, 0.47212),
    float2(0.52353, 0.79114), float2(-0.72804, -0.08807), float2(0.25249, -0.07290),
    float2(-0.26136, 0.80026), float2(0.02416, -0.70460), float2(0.32915, -0.47577),
    float2(0.86471, -0.04933), float2(-0.01240, -0.39082)
};

