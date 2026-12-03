// vertex/shader_106.hlsl -- ath shader 41.30-beta
#include "/Engine/Global/common.ush"
struct SocketPassOut {
    float4 Albedo   : SV_Target0;
    float4 Normal   : SV_Target1;
    float4 Material : SV_Target2;
    float2 Velocity : SV_Target3;
};
float2 OctWrapSocketPass(float2 v) { return (1.0 - abs(v.yx)) * float2(v.x >= 0 ? 1 : -1, v.y >= 0 ? 1 : -1); }
float2 OctEncodeSocketPass(float3 n) {
    n /= (abs(n.x) + abs(n.y) + abs(n.z));
    n.xy = n.z >= 0 ? n.xy : OctWrapSocketPass(n.xy);
    return n.xy * 0.5 + 0.5;
}
SocketPassOut MainSocketPass(float4 pos : SV_Position, float3 nrm : NORMAL, float2 uv : TEXCOORD0, float4 curClip : TEXCOORD1, float4 prevClip : TEXCOORD2) {
    SocketPassOut o;
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(2.0, 2.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 0.98, albedo.a);
    o.Normal = float4(OctEncodeSocketPass(n), saturate(gRoughnessScale * 0.9), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.0, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
    return o;
}

struct VsOutSocketPassMt { float4 pos : SV_Position; float2 uv : TEXCOORD0; };
VsOutSocketPassMt FullscreenSocketPassMt(uint id : SV_VertexID) {
    VsOutSocketPassMt o;
    o.uv = float2((id << 1) & 2, id & 2);
    o.pos = float4(o.uv * float2(2, -2) + float2(-1, 1), 1, 1);
    return o;
}

static const float2 kPoisson0B4D[64] = {
    float2(0.85444, 0.10239), float2(-0.64534, 0.44874), float2(-0.48276, 0.15108),
    float2(0.53438, -0.78089), float2(-0.06250, -0.33208), float2(0.10504, -0.44039),
    float2(-0.14849, 0.14942), float2(0.48474, -0.22192), float2(-0.16381, 0.88170),
    float2(-0.73782, 0.54376), float2(-0.97312, -0.14045), float2(-0.75363, 0.39771),
    float2(0.34628, 0.93694), float2(-0.57489, -0.25565), float2(-0.56980, -0.71209),
    float2(-0.29081, 0.56487), float2(0.25539, -0.33153), float2(0.81298, 0.28281),
    float2(-0.44471, 0.20522), float2(0.87446, -0.06720), float2(-0.12869, -0.34869),
    float2(-0.20645, -0.49641), float2(-0.95563, -0.17764), float2(-0.06702, -0.44452),
    float2(0.55616, 0.18689), float2(-0.33375, 0.82947), float2(0.79350, -0.58163),
    float2(-0.37680, -0.53259), float2(-0.47851, 0.11909), float2(0.52207, 0.25985),
    float2(0.20437, 0.39760), float2(0.42695, -0.19144), float2(-0.13172, 0.17313),
    float2(-0.53120, 0.05067), float2(0.52657, -0.21004), float2(-0.61841, 0.77564),
    float2(-0.52447, 0.27762), float2(-0.08822, 0.69964), float2(-0.47274, 0.65898),
    float2(0.36207, -0.39483), float2(-0.15147, 0.37097), float2(0.44641, 0.63080),
    float2(0.30635, 0.92363), float2(-0.57400, 0.49938), float2(-0.68523, 0.60838),
    float2(0.10320, 0.27075), float2(0.05830, 0.27825), float2(0.26682, 0.85330),
    float2(0.15287, -0.26341), float2(-0.63971, -0.46418), float2(0.23604, 0.66225),
    float2(0.26217, 0.83765), float2(0.58487, 0.11617), float2(0.91291, 0.26190),
    float2(-0.54012, -0.67067), float2(0.50569, 0.48749), float2(-0.42518, -0.80688),
    float2(-0.09379, -0.18054), float2(-0.24743, 0.61249), float2(0.31034, 0.33944),
    float2(-0.25406, 0.19585), float2(0.25581, 0.35465), float2(0.14250, 0.37229),
    float2(0.56359, 0.40439)
};

struct EpochPassOut {
    float4 Albedo   : SV_Target0;
    float4 Normal   : SV_Target1;
    float4 Material : SV_Target2;
    float2 Velocity : SV_Target3;
};
float2 OctWrapEpochPass(float2 v) { return (1.0 - abs(v.yx)) * float2(v.x >= 0 ? 1 : -1, v.y >= 0 ? 1 : -1); }
float2 OctEncodeEpochPass(float3 n) {
    n /= (abs(n.x) + abs(n.y) + abs(n.z));
    n.xy = n.z >= 0 ? n.xy : OctWrapEpochPass(n.xy);
    return n.xy * 0.5 + 0.5;
}
EpochPassOut MainEpochPass(float4 pos : SV_Position, float3 nrm : NORMAL, float2 uv : TEXCOORD0, float4 curClip : TEXCOORD1, float4 prevClip : TEXCOORD2) {
    EpochPassOut o;
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(1.0, 1.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 1.05, albedo.a);
    o.Normal = float4(OctEncodeEpochPass(n), saturate(gRoughnessScale * 0.9), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.0, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
    return o;
}

struct FramePassOut {
    float4 Albedo   : SV_Target0;
    float4 Normal   : SV_Target1;
    float4 Material : SV_Target2;
    float2 Velocity : SV_Target3;
};
float2 OctWrapFramePass(float2 v) { return (1.0 - abs(v.yx)) * float2(v.x >= 0 ? 1 : -1, v.y >= 0 ? 1 : -1); }
float2 OctEncodeFramePass(float3 n) {
    n /= (abs(n.x) + abs(n.y) + abs(n.z));
    n.xy = n.z >= 0 ? n.xy : OctWrapFramePass(n.xy);
    return n.xy * 0.5 + 0.5;
}
FramePassOut MainFramePass(float4 pos : SV_Position, float3 nrm : NORMAL, float2 uv : TEXCOORD0, float4 curClip : TEXCOORD1, float4 prevClip : TEXCOORD2) {
    FramePassOut o;
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(2.0, 4.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 0.98, albedo.a);
    o.Normal = float4(OctEncodeFramePass(n), saturate(gRoughnessScale * 1.1), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.25, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
    return o;
}

static const float2 kPoisson2CF7[64] = {
    float2(0.25638, -0.34288), float2(-0.05351, 0.98773), float2(0.49280, 0.67053),
    float2(0.46108, 0.11588), float2(0.68121, -0.05207), float2(-0.89335, -0.18456),
    float2(-0.62928, -0.24988), float2(-0.12598, -0.11229), float2(0.78696, 0.21005),
    float2(0.96621, 0.11405), float2(-0.40484, -0.57763), float2(0.15275, -0.25996),
    float2(-0.10219, -0.65157), float2(-0.87963, 0.09115), float2(0.82481, -0.33548),
    float2(0.83907, 0.49707), float2(-0.00208, -0.14386), float2(-0.85654, 0.06763),
    float2(0.22428, -0.27635), float2(-0.37663, 0.77140), float2(-0.67484, -0.60931),
    float2(0.12513, -0.61300), float2(-0.08965, 0.69061), float2(-0.12454, -0.11756),
    float2(-0.58007, -0.75489), float2(0.19708, -0.15150), float2(-0.17536, -0.80410),
    float2(-0.41385, 0.08586), float2(-0.43207, -0.64620), float2(0.29262, -0.16163),
    float2(0.82965, -0.32729), float2(0.37187, 0.88124), float2(-0.09803, -0.47466),
    float2(-0.57378, 0.05852), float2(-0.15732, -0.02050), float2(0.19614, -0.84173),
    float2(0.93225, -0.11180), float2(0.08687, -0.45739), float2(0.13090, -0.55552),
    float2(0.09775, -0.70067), float2(0.61983, -0.40198), float2(0.52278, -0.40835),
    float2(0.09634, 0.55150), float2(0.57344, 0.00636), float2(-0.37297, -0.63371),
    float2(-0.26139, 0.80678), float2(0.36106, -0.17036), float2(-0.13104, 0.82900),
    float2(0.10212, -0.52736), float2(-0.76762, -0.32992), float2(0.53985, 0.23085),
    float2(-0.72283, -0.02346), float2(0.07221, -0.72112), float2(0.14297, -0.85582),
    float2(-0.28559, -0.28491), float2(0.63644, 0.49773), float2(0.35039, -0.03072),
    float2(-0.79871, -0.00990), float2(-0.42285, -0.71999), float2(-0.16454, 0.20155),
    float2(-0.23163, 0.63614), float2(0.32115, -0.33649), float2(0.77635, -0.03495),
    float2(0.55934, 0.29276)
};

struct ContactPassLiteOut {
    float4 Albedo   : SV_Target0;
    float4 Normal   : SV_Target1;
    float4 Material : SV_Target2;
    float2 Velocity : SV_Target3;
};
float2 OctWrapContactPassLite(float2 v) { return (1.0 - abs(v.yx)) * float2(v.x >= 0 ? 1 : -1, v.y >= 0 ? 1 : -1); }
float2 OctEncodeContactPassLite(float3 n) {
    n /= (abs(n.x) + abs(n.y) + abs(n.z));
    n.xy = n.z >= 0 ? n.xy : OctWrapContactPassLite(n.xy);
    return n.xy * 0.5 + 0.5;
}
ContactPassLiteOut MainContactPassLite(float4 pos : SV_Position, float3 nrm : NORMAL, float2 uv : TEXCOORD0, float4 curClip : TEXCOORD1, float4 prevClip : TEXCOORD2) {
    ContactPassLiteOut o;
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(2.0, 4.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 1.05, albedo.a);
    o.Normal = float4(OctEncodeContactPassLite(n), saturate(gRoughnessScale * 1.1), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.0, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
    return o;
}

struct TokenPassOut {
    float4 Albedo   : SV_Target0;
    float4 Normal   : SV_Target1;
    float4 Material : SV_Target2;
    float2 Velocity : SV_Target3;
};
float2 OctWrapTokenPass(float2 v) { return (1.0 - abs(v.yx)) * float2(v.x >= 0 ? 1 : -1, v.y >= 0 ? 1 : -1); }
float2 OctEncodeTokenPass(float3 n) {
    n /= (abs(n.x) + abs(n.y) + abs(n.z));
    n.xy = n.z >= 0 ? n.xy : OctWrapTokenPass(n.xy);
    return n.xy * 0.5 + 0.5;
}
TokenPassOut MainTokenPass(float4 pos : SV_Position, float3 nrm : NORMAL, float2 uv : TEXCOORD0, float4 curClip : TEXCOORD1, float4 prevClip : TEXCOORD2) {
    TokenPassOut o;
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(1.0, 1.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 1.0, albedo.a);
    o.Normal = float4(OctEncodeTokenPass(n), saturate(gRoughnessScale * 1.0), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.25, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
    return o;
}

struct VsOutInputPassStable { float4 pos : SV_Position; float2 uv : TEXCOORD0; };
VsOutInputPassStable FullscreenInputPassStable(uint id : SV_VertexID) {
    VsOutInputPassStable o;
    o.uv = float2((id << 1) & 2, id & 2);
    o.pos = float4(o.uv * float2(2, -2) + float2(-1, 1), 0.5, 1);
    return o;
}

struct VsOutReplicaPassLocal { float4 pos : SV_Position; float2 uv : TEXCOORD0; };
VsOutReplicaPassLocal FullscreenReplicaPassLocal(uint id : SV_VertexID) {
    VsOutReplicaPassLocal o;
    o.uv = float2((id << 1) & 2, id & 2);
    o.pos = float4(o.uv * float2(2, -2) + float2(-1, 1), 1, 1);
    return o;
}

struct VsOutSlotPass { float4 pos : SV_Position; float2 uv : TEXCOORD0; };
VsOutSlotPass FullscreenSlotPass(uint id : SV_VertexID) {
    VsOutSlotPass o;
    o.uv = float2((id << 1) & 2, id & 2);
    o.pos = float4(o.uv * float2(2, -2) + float2(-1, 1), 1, 1);
    return o;
}

struct VsOutNodePassDense { float4 pos : SV_Position; float2 uv : TEXCOORD0; };
VsOutNodePassDense FullscreenNodePassDense(uint id : SV_VertexID) {
    VsOutNodePassDense o;
    o.uv = float2((id << 1) & 2, id & 2);
    o.pos = float4(o.uv * float2(2, -2) + float2(-1, 1), 0.5, 1);
    return o;
}

static const float2 kPoisson0B08[16] = {
    float2(0.67219, -0.42384), float2(-0.82419, 0.35014), float2(0.79373, 0.37383),
    float2(0.08776, -0.42868), float2(0.23017, 0.69743), float2(0.76169, 0.43021),
    float2(0.01349, 0.91458), float2(0.37827, 0.61772), float2(0.68474, 0.24212),
    float2(0.91893, -0.09935), float2(-0.09183, 0.67439), float2(-0.64707, 0.46231),
    float2(0.25392, 0.84821), float2(0.74476, -0.44780), float2(0.00595, 0.52479),
    float2(0.14588, 0.75653)
};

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
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(2.0, 1.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 0.98, albedo.a);
    o.Normal = float4(OctEncodeChannelPass(n), saturate(gRoughnessScale * 1.0), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.0, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
    return o;
}

struct CellPassOut {
    float4 Albedo   : SV_Target0;
    float4 Normal   : SV_Target1;
    float4 Material : SV_Target2;
    float2 Velocity : SV_Target3;
};
float2 OctWrapCellPass(float2 v) { return (1.0 - abs(v.yx)) * float2(v.x >= 0 ? 1 : -1, v.y >= 0 ? 1 : -1); }
float2 OctEncodeCellPass(float3 n) {
    n /= (abs(n.x) + abs(n.y) + abs(n.z));
    n.xy = n.z >= 0 ? n.xy : OctWrapCellPass(n.xy);
    return n.xy * 0.5 + 0.5;
}
CellPassOut MainCellPass(float4 pos : SV_Position, float3 nrm : NORMAL, float2 uv : TEXCOORD0, float4 curClip : TEXCOORD1, float4 prevClip : TEXCOORD2) {
    CellPassOut o;
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(1.0, 4.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 0.98, albedo.a);
    o.Normal = float4(OctEncodeCellPass(n), saturate(gRoughnessScale * 1.1), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.25, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
    return o;
}

struct BonePassDenseOut {
    float4 Albedo   : SV_Target0;
    float4 Normal   : SV_Target1;
    float4 Material : SV_Target2;
    float2 Velocity : SV_Target3;
};
float2 OctWrapBonePassDense(float2 v) { return (1.0 - abs(v.yx)) * float2(v.x >= 0 ? 1 : -1, v.y >= 0 ? 1 : -1); }
float2 OctEncodeBonePassDense(float3 n) {
    n /= (abs(n.x) + abs(n.y) + abs(n.z));
    n.xy = n.z >= 0 ? n.xy : OctWrapBonePassDense(n.xy);
    return n.xy * 0.5 + 0.5;
}
BonePassDenseOut MainBonePassDense(float4 pos : SV_Position, float3 nrm : NORMAL, float2 uv : TEXCOORD0, float4 curClip : TEXCOORD1, float4 prevClip : TEXCOORD2) {
    BonePassDenseOut o;
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(4.0, 2.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 0.98, albedo.a);
    o.Normal = float4(OctEncodeBonePassDense(n), saturate(gRoughnessScale * 0.9), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.25, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
    return o;
}

struct VsOutTokenPassLinear { float4 pos : SV_Position; float2 uv : TEXCOORD0; };
VsOutTokenPassLinear FullscreenTokenPassLinear(uint id : SV_VertexID) {
    VsOutTokenPassLinear o;
    o.uv = float2((id << 1) & 2, id & 2);
    o.pos = float4(o.uv * float2(2, -2) + float2(-1, 1), 0.5, 1);
    return o;
}

struct VsOutAnchorPass { float4 pos : SV_Position; float2 uv : TEXCOORD0; };
VsOutAnchorPass FullscreenAnchorPass(uint id : SV_VertexID) {
    VsOutAnchorPass o;
    o.uv = float2((id << 1) & 2, id & 2);
    o.pos = float4(o.uv * float2(2, -2) + float2(-1, 1), 0.5, 1);
    return o;
}

struct VsOutChunkPassOrdered { float4 pos : SV_Position; float2 uv : TEXCOORD0; };
VsOutChunkPassOrdered FullscreenChunkPassOrdered(uint id : SV_VertexID) {
    VsOutChunkPassOrdered o;
    o.uv = float2((id << 1) & 2, id & 2);
    o.pos = float4(o.uv * float2(2, -2) + float2(-1, 1), 0, 1);
    return o;
}

struct VsOutChannelPassStable { float4 pos : SV_Position; float2 uv : TEXCOORD0; };
VsOutChannelPassStable FullscreenChannelPassStable(uint id : SV_VertexID) {
    VsOutChannelPassStable o;
    o.uv = float2((id << 1) & 2, id & 2);
    o.pos = float4(o.uv * float2(2, -2) + float2(-1, 1), 1, 1);
    return o;
}

struct VsOutTicketPass { float4 pos : SV_Position; float2 uv : TEXCOORD0; };
VsOutTicketPass FullscreenTicketPass(uint id : SV_VertexID) {
    VsOutTicketPass o;
    o.uv = float2((id << 1) & 2, id & 2);
    o.pos = float4(o.uv * float2(2, -2) + float2(-1, 1), 0, 1);
    return o;
}

struct TilePassOut {
    float4 Albedo   : SV_Target0;
    float4 Normal   : SV_Target1;
    float4 Material : SV_Target2;
    float2 Velocity : SV_Target3;
};
float2 OctWrapTilePass(float2 v) { return (1.0 - abs(v.yx)) * float2(v.x >= 0 ? 1 : -1, v.y >= 0 ? 1 : -1); }
float2 OctEncodeTilePass(float3 n) {
    n /= (abs(n.x) + abs(n.y) + abs(n.z));
    n.xy = n.z >= 0 ? n.xy : OctWrapTilePass(n.xy);
    return n.xy * 0.5 + 0.5;
}
TilePassOut MainTilePass(float4 pos : SV_Position, float3 nrm : NORMAL, float2 uv : TEXCOORD0, float4 curClip : TEXCOORD1, float4 prevClip : TEXCOORD2) {
    TilePassOut o;
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(1.0, 4.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 1.05, albedo.a);
    o.Normal = float4(OctEncodeTilePass(n), saturate(gRoughnessScale * 1.0), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.25, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
    return o;
}

static const float2 kPoisson5FF3[96] = {
    float2(-0.65745, 0.25242), float2(0.50515, 0.49092), float2(-0.17413, 0.15348),
    float2(0.24664, 0.17696), float2(-0.02766, -0.08632), float2(0.95388, -0.23522),
    float2(0.26704, -0.24759), float2(0.50152, -0.43532), float2(0.03268, 0.82441),
    float2(-0.71236, -0.49111), float2(-0.24215, -0.04381), float2(0.74507, -0.25965),
    float2(0.44761, -0.72322), float2(-0.51791, -0.68154), float2(0.50692, 0.40163),
    float2(-0.58586, 0.52920), float2(0.78247, 0.47216), float2(0.69923, -0.11073),
    float2(0.07982, -0.38319), float2(-0.11688, 0.12899), float2(0.41965, 0.67909),
    float2(-0.19903, 0.70541), float2(0.54477, -0.68478), float2(0.42056, 0.59625),
    float2(0.29849, 0.37715), float2(0.36017, -0.82091), float2(0.56767, -0.05157),
    float2(0.53041, -0.54668), float2(-0.56382, -0.76779), float2(-0.20043, -0.76554),
    float2(-0.20653, -0.08351), float2(0.55252, 0.33308), float2(0.95900, 0.25415),
    float2(0.71764, -0.29404), float2(0.97463, -0.14454), float2(0.51304, 0.58630),
    float2(-0.27208, -0.44138), float2(0.29608, -0.73537), float2(-0.44420, 0.51365),
    float2(0.11665, 0.96369), float2(0.49021, 0.79413), float2(-0.56976, 0.64009),
    float2(0.45452, 0.17335), float2(0.00795, -0.01381), float2(0.00438, 0.92253),
    float2(0.89467, -0.16595), float2(0.32547, -0.50787), float2(-0.01857, -0.93861),
    float2(0.95616, -0.01136), float2(0.11351, -0.50285), float2(0.76878, 0.43580),
    float2(-0.19784, 0.95392), float2(-0.74665, 0.57065), float2(0.08249, 0.50779),
    float2(0.15400, -0.04856), float2(0.43983, 0.02720), float2(0.63014, -0.35812),
    float2(-0.67983, 0.59231), float2(-0.71863, -0.34039), float2(-0.93355, 0.05994),
    float2(-0.59119, -0.65163), float2(-0.46191, 0.64677), float2(-0.84781, 0.10339),
    float2(-0.70009, 0.66093), float2(0.40838, -0.81659), float2(-0.94198, 0.19325),
    float2(-0.72214, 0.22543), float2(0.08009, -0.28580), float2(0.31638, -0.74062),
    float2(-0.93437, 0.11238), float2(0.75522, -0.19517), float2(-0.79089, -0.23127),
    float2(0.64915, -0.18375), float2(0.84195, -0.08153), float2(-0.29040, 0.87657),
    float2(-0.10230, -0.73653), float2(0.34487, -0.66041), float2(0.97910, 0.05645),
    float2(-0.22057, -0.70497), float2(-0.13174, -0.61425), float2(-0.87341, 0.11667),
    float2(-0.95880, -0.25084), float2(-0.53207, -0.50627), float2(-0.71311, 0.49273),
    float2(-0.94724, -0.25916), float2(-0.58213, -0.26634), float2(0.23721, -0.80830),
    float2(0.23635, 0.75399), float2(0.61711, -0.34553), float2(-0.50864, 0.09929),
    float2(0.71492, -0.42720), float2(0.37759, -0.05515), float2(-0.50389, 0.35771),
    float2(-0.49956, -0.08342), float2(0.59854, 0.73924), float2(-0.35079, 0.68951)
};

