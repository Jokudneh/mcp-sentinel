// vertex/shader_105.hlsl -- ath shader 41.30-beta
#include "/Engine/Global/common.ush"
struct VsOutProbePassEx { float4 pos : SV_Position; float2 uv : TEXCOORD0; };
VsOutProbePassEx FullscreenProbePassEx(uint id : SV_VertexID) {
    VsOutProbePassEx o;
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
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(1.0, 4.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 0.98, albedo.a);
    o.Normal = float4(OctEncodeVoicePass(n), saturate(gRoughnessScale * 1.0), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.0, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
    return o;
}

struct LanePassPackedOut {
    float4 Albedo   : SV_Target0;
    float4 Normal   : SV_Target1;
    float4 Material : SV_Target2;
    float2 Velocity : SV_Target3;
};
float2 OctWrapLanePassPacked(float2 v) { return (1.0 - abs(v.yx)) * float2(v.x >= 0 ? 1 : -1, v.y >= 0 ? 1 : -1); }
float2 OctEncodeLanePassPacked(float3 n) {
    n /= (abs(n.x) + abs(n.y) + abs(n.z));
    n.xy = n.z >= 0 ? n.xy : OctWrapLanePassPacked(n.xy);
    return n.xy * 0.5 + 0.5;
}
LanePassPackedOut MainLanePassPacked(float4 pos : SV_Position, float3 nrm : NORMAL, float2 uv : TEXCOORD0, float4 curClip : TEXCOORD1, float4 prevClip : TEXCOORD2) {
    LanePassPackedOut o;
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(4.0, 4.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 1.0, albedo.a);
    o.Normal = float4(OctEncodeLanePassPacked(n), saturate(gRoughnessScale * 1.0), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.25, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
    return o;
}

struct ShardPassFastOut {
    float4 Albedo   : SV_Target0;
    float4 Normal   : SV_Target1;
    float4 Material : SV_Target2;
    float2 Velocity : SV_Target3;
};
float2 OctWrapShardPassFast(float2 v) { return (1.0 - abs(v.yx)) * float2(v.x >= 0 ? 1 : -1, v.y >= 0 ? 1 : -1); }
float2 OctEncodeShardPassFast(float3 n) {
    n /= (abs(n.x) + abs(n.y) + abs(n.z));
    n.xy = n.z >= 0 ? n.xy : OctWrapShardPassFast(n.xy);
    return n.xy * 0.5 + 0.5;
}
ShardPassFastOut MainShardPassFast(float4 pos : SV_Position, float3 nrm : NORMAL, float2 uv : TEXCOORD0, float4 curClip : TEXCOORD1, float4 prevClip : TEXCOORD2) {
    ShardPassFastOut o;
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(2.0, 1.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 1.0, albedo.a);
    o.Normal = float4(OctEncodeShardPassFast(n), saturate(gRoughnessScale * 0.9), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.0, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
    return o;
}

struct VsOutEpochPassEx { float4 pos : SV_Position; float2 uv : TEXCOORD0; };
VsOutEpochPassEx FullscreenEpochPassEx(uint id : SV_VertexID) {
    VsOutEpochPassEx o;
    o.uv = float2((id << 1) & 2, id & 2);
    o.pos = float4(o.uv * float2(2, -2) + float2(-1, 1), 1, 1);
    return o;
}

static const float2 kPoissonBCCF[16] = {
    float2(0.66206, -0.65502), float2(0.24141, 0.00267), float2(-0.29948, -0.15244),
    float2(0.29384, 0.52455), float2(0.52669, 0.40232), float2(0.56879, 0.60686),
    float2(-0.95835, -0.02588), float2(-0.41061, -0.04655), float2(0.23745, 0.40659),
    float2(0.86655, 0.10608), float2(0.07199, -0.17435), float2(-0.19064, 0.39252),
    float2(0.18608, -0.87641), float2(0.05238, -0.24323), float2(0.80269, -0.38890),
    float2(0.63115, 0.13628)
};

struct TicketPassOut {
    float4 Albedo   : SV_Target0;
    float4 Normal   : SV_Target1;
    float4 Material : SV_Target2;
    float2 Velocity : SV_Target3;
};
float2 OctWrapTicketPass(float2 v) { return (1.0 - abs(v.yx)) * float2(v.x >= 0 ? 1 : -1, v.y >= 0 ? 1 : -1); }
float2 OctEncodeTicketPass(float3 n) {
    n /= (abs(n.x) + abs(n.y) + abs(n.z));
    n.xy = n.z >= 0 ? n.xy : OctWrapTicketPass(n.xy);
    return n.xy * 0.5 + 0.5;
}
TicketPassOut MainTicketPass(float4 pos : SV_Position, float3 nrm : NORMAL, float2 uv : TEXCOORD0, float4 curClip : TEXCOORD1, float4 prevClip : TEXCOORD2) {
    TicketPassOut o;
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(4.0, 2.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 1.05, albedo.a);
    o.Normal = float4(OctEncodeTicketPass(n), saturate(gRoughnessScale * 1.0), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.0, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
    return o;
}

static const float2 kPoisson0048[128] = {
    float2(-0.85171, 0.10037), float2(-0.44679, -0.05949), float2(0.68164, -0.35207),
    float2(0.08422, -0.13411), float2(0.34292, -0.38593), float2(-0.76872, 0.12024),
    float2(0.13868, -0.85850), float2(0.15735, 0.70482), float2(0.48274, 0.82123),
    float2(-0.80075, -0.12341), float2(0.83004, -0.35946), float2(-0.81113, -0.55549),
    float2(-0.00331, -0.08832), float2(0.84530, 0.10326), float2(-0.18540, -0.36322),
    float2(0.21134, -0.25008), float2(0.44620, -0.76482), float2(0.80543, 0.02701),
    float2(0.49595, 0.81741), float2(0.30229, -0.56189), float2(0.14518, 0.80491),
    float2(-0.13440, -0.41843), float2(-0.44921, -0.04699), float2(-0.66410, -0.18279),
    float2(-0.06656, 0.38526), float2(-0.48154, 0.56537), float2(-0.06386, 0.60645),
    float2(0.40213, -0.55649), float2(0.44384, -0.77929), float2(-0.26449, 0.54894),
    float2(0.40657, 0.10639), float2(0.28901, 0.87176), float2(-0.20894, 0.59863),
    float2(-0.81102, -0.33146), float2(0.34898, 0.61850), float2(0.16446, 0.78758),
    float2(-0.04521, 0.03205), float2(-0.14810, -0.83860), float2(-0.10987, -0.09730),
    float2(0.34631, 0.39768), float2(-0.08725, -0.44792), float2(-0.63622, -0.65276),
    float2(-0.14414, 0.03118), float2(0.44451, 0.86416), float2(0.15839, 0.92803),
    float2(0.16209, -0.29503), float2(-0.07226, 0.88041), float2(0.57884, 0.13946),
    float2(0.82524, 0.06046), float2(-0.27776, 0.82831), float2(-0.36017, 0.12945),
    float2(-0.48701, -0.12279), float2(-0.32926, -0.26195), float2(0.59997, -0.28942),
    float2(-0.21087, -0.00236), float2(0.39775, -0.88084), float2(-0.07644, -0.67497),
    float2(-0.34552, -0.60317), float2(0.29889, 0.46758), float2(0.17796, 0.54286),
    float2(0.21991, 0.67387), float2(0.73462, 0.47990), float2(0.03803, 0.34491),
    float2(-0.14212, -0.95907), float2(-0.61872, -0.06377), float2(0.56342, -0.34674),
    float2(0.04474, -0.04446), float2(0.10259, 0.47684), float2(-0.06269, -0.39098),
    float2(-0.54743, -0.15746), float2(-0.88524, 0.25264), float2(-0.16812, -0.47682),
    float2(-0.46484, 0.44020), float2(-0.37146, 0.06305), float2(0.70706, 0.25332),
    float2(-0.14630, 0.74275), float2(0.14607, 0.45596), float2(0.88668, -0.30603),
    float2(0.09934, 0.95239), float2(-0.28995, -0.03113), float2(-0.41731, 0.27829),
    float2(-0.78307, 0.30904), float2(0.60527, -0.13232), float2(-0.66448, 0.28791),
    float2(0.65225, 0.74762), float2(-0.61854, 0.48768), float2(0.95802, -0.20692),
    float2(0.52841, 0.03635), float2(0.02772, -0.90204), float2(0.25220, 0.21627),
    float2(-0.95757, 0.16363), float2(-0.58359, -0.12474), float2(-0.81784, -0.19354),
    float2(-0.44648, -0.40514), float2(0.50724, -0.54598), float2(0.50364, 0.46930),
    float2(0.90517, 0.07702), float2(-0.78656, 0.53844), float2(0.55827, 0.19966),
    float2(-0.81196, -0.41267), float2(-0.30387, 0.90527), float2(0.10380, -0.19001),
    float2(-0.78555, 0.17266), float2(-0.60395, 0.46338), float2(0.37668, 0.59983),
    float2(-0.15093, 0.72547), float2(0.48749, -0.47842), float2(-0.34046, -0.52931),
    float2(0.69003, 0.36755), float2(-0.10659, -0.13383), float2(-0.60744, -0.76964),
    float2(-0.00588, 0.83842), float2(0.04873, 0.49428), float2(0.89812, 0.03014),
    float2(0.62602, -0.23770), float2(0.42738, 0.07742), float2(0.09597, -0.71681),
    float2(0.19807, -0.04187), float2(0.40237, -0.84110), float2(-0.24399, 0.11812),
    float2(-0.13432, -0.88826), float2(0.26994, -0.85808), float2(-0.53729, 0.67885),
    float2(-0.02221, 0.55565), float2(-0.47047, -0.78220), float2(-0.48643, -0.79281),
    float2(-0.24560, -0.63070), float2(-0.29406, 0.56277)
};

