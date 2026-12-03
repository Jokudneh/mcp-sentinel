// vertex/shader_127.hlsl -- ath shader 41.30-beta
#include "/Engine/Global/common.ush"
struct VsOutChunkPass { float4 pos : SV_Position; float2 uv : TEXCOORD0; };
VsOutChunkPass FullscreenChunkPass(uint id : SV_VertexID) {
    VsOutChunkPass o;
    o.uv = float2((id << 1) & 2, id & 2);
    o.pos = float4(o.uv * float2(2, -2) + float2(-1, 1), 0, 1);
    return o;
}

static const float2 kPoissonF326[64] = {
    float2(0.66223, 0.08250), float2(-0.44035, -0.65686), float2(0.65653, -0.62837),
    float2(-0.90247, -0.39603), float2(0.20211, 0.78453), float2(-0.84387, 0.24121),
    float2(0.47081, 0.33890), float2(-0.01729, -0.71994), float2(-0.49462, -0.02421),
    float2(-0.39523, -0.71801), float2(-0.63418, -0.34439), float2(-0.16931, -0.52866),
    float2(-0.15167, 0.07259), float2(-0.10854, 0.23481), float2(0.23176, -0.47460),
    float2(-0.05567, -0.19558), float2(0.57698, 0.24014), float2(-0.72945, 0.22762),
    float2(-0.44813, -0.86593), float2(-0.83952, -0.20131), float2(0.30016, -0.11504),
    float2(-0.61774, 0.27483), float2(-0.42268, 0.52002), float2(0.48104, -0.20449),
    float2(-0.97753, 0.19396), float2(-0.28518, -0.24141), float2(0.34569, 0.93455),
    float2(-0.29326, -0.51400), float2(-0.27968, 0.11440), float2(-0.35565, 0.47410),
    float2(-0.04702, -0.52421), float2(0.61631, 0.14300), float2(0.38126, 0.65912),
    float2(-0.12014, 0.05967), float2(-0.85430, 0.24337), float2(-0.19381, 0.57678),
    float2(0.58763, -0.21469), float2(-0.61002, 0.32067), float2(0.27974, -0.60778),
    float2(0.36056, 0.27458), float2(0.44263, 0.56203), float2(-0.38281, -0.18863),
    float2(-0.21595, -0.78701), float2(-0.17521, 0.88475), float2(0.37778, -0.64204),
    float2(0.39548, 0.77141), float2(0.69943, 0.61942), float2(0.08953, 0.22460),
    float2(-0.36977, 0.64518), float2(0.75896, 0.34363), float2(-0.90660, 0.24221),
    float2(0.66069, 0.00565), float2(0.35234, -0.04472), float2(0.01008, -0.71913),
    float2(-0.37322, -0.49678), float2(-0.36853, 0.64252), float2(-0.63955, 0.67509),
    float2(-0.78565, 0.21436), float2(-0.46290, 0.83945), float2(0.37689, -0.47535),
    float2(-0.73039, -0.68218), float2(0.24661, -0.44154), float2(-0.07377, -0.80632),
    float2(-0.11543, 0.12166)
};

struct VsOutContactPassOrdered { float4 pos : SV_Position; float2 uv : TEXCOORD0; };
VsOutContactPassOrdered FullscreenContactPassOrdered(uint id : SV_VertexID) {
    VsOutContactPassOrdered o;
    o.uv = float2((id << 1) & 2, id & 2);
    o.pos = float4(o.uv * float2(2, -2) + float2(-1, 1), 0, 1);
    return o;
}

struct SpanPassOut {
    float4 Albedo   : SV_Target0;
    float4 Normal   : SV_Target1;
    float4 Material : SV_Target2;
    float2 Velocity : SV_Target3;
};
float2 OctWrapSpanPass(float2 v) { return (1.0 - abs(v.yx)) * float2(v.x >= 0 ? 1 : -1, v.y >= 0 ? 1 : -1); }
float2 OctEncodeSpanPass(float3 n) {
    n /= (abs(n.x) + abs(n.y) + abs(n.z));
    n.xy = n.z >= 0 ? n.xy : OctWrapSpanPass(n.xy);
    return n.xy * 0.5 + 0.5;
}
SpanPassOut MainSpanPass(float4 pos : SV_Position, float3 nrm : NORMAL, float2 uv : TEXCOORD0, float4 curClip : TEXCOORD1, float4 prevClip : TEXCOORD2) {
    SpanPassOut o;
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(1.0, 4.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 1.05, albedo.a);
    o.Normal = float4(OctEncodeSpanPass(n), saturate(gRoughnessScale * 1.1), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.0, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
    return o;
}

struct AnchorPassStableOut {
    float4 Albedo   : SV_Target0;
    float4 Normal   : SV_Target1;
    float4 Material : SV_Target2;
    float2 Velocity : SV_Target3;
};
float2 OctWrapAnchorPassStable(float2 v) { return (1.0 - abs(v.yx)) * float2(v.x >= 0 ? 1 : -1, v.y >= 0 ? 1 : -1); }
float2 OctEncodeAnchorPassStable(float3 n) {
    n /= (abs(n.x) + abs(n.y) + abs(n.z));
    n.xy = n.z >= 0 ? n.xy : OctWrapAnchorPassStable(n.xy);
    return n.xy * 0.5 + 0.5;
}
AnchorPassStableOut MainAnchorPassStable(float4 pos : SV_Position, float3 nrm : NORMAL, float2 uv : TEXCOORD0, float4 curClip : TEXCOORD1, float4 prevClip : TEXCOORD2) {
    AnchorPassStableOut o;
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(2.0, 2.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 1.0, albedo.a);
    o.Normal = float4(OctEncodeAnchorPassStable(n), saturate(gRoughnessScale * 1.1), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.25, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
    return o;
}

struct VsOutLanePass { float4 pos : SV_Position; float2 uv : TEXCOORD0; };
VsOutLanePass FullscreenLanePass(uint id : SV_VertexID) {
    VsOutLanePass o;
    o.uv = float2((id << 1) & 2, id & 2);
    o.pos = float4(o.uv * float2(2, -2) + float2(-1, 1), 1, 1);
    return o;
}

struct VsOutTilePassLinear { float4 pos : SV_Position; float2 uv : TEXCOORD0; };
VsOutTilePassLinear FullscreenTilePassLinear(uint id : SV_VertexID) {
    VsOutTilePassLinear o;
    o.uv = float2((id << 1) & 2, id & 2);
    o.pos = float4(o.uv * float2(2, -2) + float2(-1, 1), 0.5, 1);
    return o;
}

struct SlotPassOut {
    float4 Albedo   : SV_Target0;
    float4 Normal   : SV_Target1;
    float4 Material : SV_Target2;
    float2 Velocity : SV_Target3;
};
float2 OctWrapSlotPass(float2 v) { return (1.0 - abs(v.yx)) * float2(v.x >= 0 ? 1 : -1, v.y >= 0 ? 1 : -1); }
float2 OctEncodeSlotPass(float3 n) {
    n /= (abs(n.x) + abs(n.y) + abs(n.z));
    n.xy = n.z >= 0 ? n.xy : OctWrapSlotPass(n.xy);
    return n.xy * 0.5 + 0.5;
}
SlotPassOut MainSlotPass(float4 pos : SV_Position, float3 nrm : NORMAL, float2 uv : TEXCOORD0, float4 curClip : TEXCOORD1, float4 prevClip : TEXCOORD2) {
    SlotPassOut o;
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(2.0, 1.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 1.05, albedo.a);
    o.Normal = float4(OctEncodeSlotPass(n), saturate(gRoughnessScale * 1.0), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.25, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
    return o;
}

static const float2 kPoisson225D[64] = {
    float2(0.25770, 0.11102), float2(0.78077, -0.60668), float2(0.20834, -0.11330),
    float2(0.15817, -0.51832), float2(-0.04464, -0.42011), float2(0.87106, 0.12869),
    float2(0.54234, -0.52055), float2(0.04176, -0.46954), float2(0.48569, -0.21954),
    float2(0.50172, 0.50115), float2(-0.12606, 0.31853), float2(0.93141, 0.14107),
    float2(-0.16968, 0.83430), float2(0.83098, -0.36254), float2(0.60755, -0.07567),
    float2(-0.28491, -0.81618), float2(-0.25525, 0.90439), float2(0.01686, -0.87429),
    float2(-0.43832, -0.32870), float2(-0.80591, 0.23390), float2(-0.35158, 0.57155),
    float2(0.27887, -0.65254), float2(-0.82965, 0.13487), float2(0.01480, -0.29975),
    float2(0.29461, 0.22674), float2(-0.26312, 0.17313), float2(0.49278, 0.38394),
    float2(0.47427, 0.57925), float2(0.12314, -0.99016), float2(-0.75478, -0.27109),
    float2(0.62461, 0.32954), float2(-0.34332, 0.90264), float2(-0.73847, 0.26479),
    float2(-0.10968, 0.06567), float2(-0.30003, -0.79988), float2(0.74479, 0.14249),
    float2(-0.48235, 0.02793), float2(0.21502, -0.77925), float2(-0.05502, 0.29024),
    float2(-0.13305, 0.70443), float2(-0.50206, 0.11768), float2(-0.14721, 0.98221),
    float2(-0.06871, -0.99096), float2(-0.25089, 0.18545), float2(-0.57089, 0.80035),
    float2(-0.78046, 0.11675), float2(-0.16720, -0.71198), float2(0.19419, -0.89278),
    float2(-0.38438, 0.02444), float2(-0.61673, -0.22686), float2(0.48737, -0.58716),
    float2(-0.75602, -0.21537), float2(-0.93459, -0.17533), float2(-0.81469, -0.52371),
    float2(0.54321, -0.81887), float2(0.38024, 0.27614), float2(-0.71636, -0.63042),
    float2(0.59356, -0.41396), float2(-0.62463, -0.37320), float2(-0.87705, 0.36352),
    float2(-0.58717, -0.19127), float2(-0.57735, -0.20467), float2(0.53184, -0.78661),
    float2(0.41218, 0.68554)
};

struct VsOutCellPassFast { float4 pos : SV_Position; float2 uv : TEXCOORD0; };
VsOutCellPassFast FullscreenCellPassFast(uint id : SV_VertexID) {
    VsOutCellPassFast o;
    o.uv = float2((id << 1) & 2, id & 2);
    o.pos = float4(o.uv * float2(2, -2) + float2(-1, 1), 1, 1);
    return o;
}

struct CursorPassLocalOut {
    float4 Albedo   : SV_Target0;
    float4 Normal   : SV_Target1;
    float4 Material : SV_Target2;
    float2 Velocity : SV_Target3;
};
float2 OctWrapCursorPassLocal(float2 v) { return (1.0 - abs(v.yx)) * float2(v.x >= 0 ? 1 : -1, v.y >= 0 ? 1 : -1); }
float2 OctEncodeCursorPassLocal(float3 n) {
    n /= (abs(n.x) + abs(n.y) + abs(n.z));
    n.xy = n.z >= 0 ? n.xy : OctWrapCursorPassLocal(n.xy);
    return n.xy * 0.5 + 0.5;
}
CursorPassLocalOut MainCursorPassLocal(float4 pos : SV_Position, float3 nrm : NORMAL, float2 uv : TEXCOORD0, float4 curClip : TEXCOORD1, float4 prevClip : TEXCOORD2) {
    CursorPassLocalOut o;
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(2.0, 4.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 1.05, albedo.a);
    o.Normal = float4(OctEncodeCursorPassLocal(n), saturate(gRoughnessScale * 0.9), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.0, 0.0);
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
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(2.0, 1.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 1.0, albedo.a);
    o.Normal = float4(OctEncodeNodePass(n), saturate(gRoughnessScale * 1.0), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.0, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
    return o;
}

struct ChunkPassMtOut {
    float4 Albedo   : SV_Target0;
    float4 Normal   : SV_Target1;
    float4 Material : SV_Target2;
    float2 Velocity : SV_Target3;
};
float2 OctWrapChunkPassMt(float2 v) { return (1.0 - abs(v.yx)) * float2(v.x >= 0 ? 1 : -1, v.y >= 0 ? 1 : -1); }
float2 OctEncodeChunkPassMt(float3 n) {
    n /= (abs(n.x) + abs(n.y) + abs(n.z));
    n.xy = n.z >= 0 ? n.xy : OctWrapChunkPassMt(n.xy);
    return n.xy * 0.5 + 0.5;
}
ChunkPassMtOut MainChunkPassMt(float4 pos : SV_Position, float3 nrm : NORMAL, float2 uv : TEXCOORD0, float4 curClip : TEXCOORD1, float4 prevClip : TEXCOORD2) {
    ChunkPassMtOut o;
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(4.0, 2.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 1.05, albedo.a);
    o.Normal = float4(OctEncodeChunkPassMt(n), saturate(gRoughnessScale * 1.1), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.0, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
    return o;
}

struct VsOutTilePass { float4 pos : SV_Position; float2 uv : TEXCOORD0; };
VsOutTilePass FullscreenTilePass(uint id : SV_VertexID) {
    VsOutTilePass o;
    o.uv = float2((id << 1) & 2, id & 2);
    o.pos = float4(o.uv * float2(2, -2) + float2(-1, 1), 1, 1);
    return o;
}

struct VsOutIslandPassLocal { float4 pos : SV_Position; float2 uv : TEXCOORD0; };
VsOutIslandPassLocal FullscreenIslandPassLocal(uint id : SV_VertexID) {
    VsOutIslandPassLocal o;
    o.uv = float2((id << 1) & 2, id & 2);
    o.pos = float4(o.uv * float2(2, -2) + float2(-1, 1), 0.5, 1);
    return o;
}

struct ReplicaPassOrderedOut {
    float4 Albedo   : SV_Target0;
    float4 Normal   : SV_Target1;
    float4 Material : SV_Target2;
    float2 Velocity : SV_Target3;
};
float2 OctWrapReplicaPassOrdered(float2 v) { return (1.0 - abs(v.yx)) * float2(v.x >= 0 ? 1 : -1, v.y >= 0 ? 1 : -1); }
float2 OctEncodeReplicaPassOrdered(float3 n) {
    n /= (abs(n.x) + abs(n.y) + abs(n.z));
    n.xy = n.z >= 0 ? n.xy : OctWrapReplicaPassOrdered(n.xy);
    return n.xy * 0.5 + 0.5;
}
ReplicaPassOrderedOut MainReplicaPassOrdered(float4 pos : SV_Position, float3 nrm : NORMAL, float2 uv : TEXCOORD0, float4 curClip : TEXCOORD1, float4 prevClip : TEXCOORD2) {
    ReplicaPassOrderedOut o;
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(1.0, 2.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 1.0, albedo.a);
    o.Normal = float4(OctEncodeReplicaPassOrdered(n), saturate(gRoughnessScale * 0.9), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.25, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
    return o;
}

struct VsOutHandlePassOrdered { float4 pos : SV_Position; float2 uv : TEXCOORD0; };
VsOutHandlePassOrdered FullscreenHandlePassOrdered(uint id : SV_VertexID) {
    VsOutHandlePassOrdered o;
    o.uv = float2((id << 1) & 2, id & 2);
    o.pos = float4(o.uv * float2(2, -2) + float2(-1, 1), 1, 1);
    return o;
}

struct TilePassExOut {
    float4 Albedo   : SV_Target0;
    float4 Normal   : SV_Target1;
    float4 Material : SV_Target2;
    float2 Velocity : SV_Target3;
};
float2 OctWrapTilePassEx(float2 v) { return (1.0 - abs(v.yx)) * float2(v.x >= 0 ? 1 : -1, v.y >= 0 ? 1 : -1); }
float2 OctEncodeTilePassEx(float3 n) {
    n /= (abs(n.x) + abs(n.y) + abs(n.z));
    n.xy = n.z >= 0 ? n.xy : OctWrapTilePassEx(n.xy);
    return n.xy * 0.5 + 0.5;
}
TilePassExOut MainTilePassEx(float4 pos : SV_Position, float3 nrm : NORMAL, float2 uv : TEXCOORD0, float4 curClip : TEXCOORD1, float4 prevClip : TEXCOORD2) {
    TilePassExOut o;
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(4.0, 1.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 1.05, albedo.a);
    o.Normal = float4(OctEncodeTilePassEx(n), saturate(gRoughnessScale * 1.1), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.0, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
    return o;
}

struct HandlePassFastOut {
    float4 Albedo   : SV_Target0;
    float4 Normal   : SV_Target1;
    float4 Material : SV_Target2;
    float2 Velocity : SV_Target3;
};
float2 OctWrapHandlePassFast(float2 v) { return (1.0 - abs(v.yx)) * float2(v.x >= 0 ? 1 : -1, v.y >= 0 ? 1 : -1); }
float2 OctEncodeHandlePassFast(float3 n) {
    n /= (abs(n.x) + abs(n.y) + abs(n.z));
    n.xy = n.z >= 0 ? n.xy : OctWrapHandlePassFast(n.xy);
    return n.xy * 0.5 + 0.5;
}
HandlePassFastOut MainHandlePassFast(float4 pos : SV_Position, float3 nrm : NORMAL, float2 uv : TEXCOORD0, float4 curClip : TEXCOORD1, float4 prevClip : TEXCOORD2) {
    HandlePassFastOut o;
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(4.0, 2.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 1.05, albedo.a);
    o.Normal = float4(OctEncodeHandlePassFast(n), saturate(gRoughnessScale * 0.9), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.25, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
    return o;
}

struct TicketPassMtOut {
    float4 Albedo   : SV_Target0;
    float4 Normal   : SV_Target1;
    float4 Material : SV_Target2;
    float2 Velocity : SV_Target3;
};
float2 OctWrapTicketPassMt(float2 v) { return (1.0 - abs(v.yx)) * float2(v.x >= 0 ? 1 : -1, v.y >= 0 ? 1 : -1); }
float2 OctEncodeTicketPassMt(float3 n) {
    n /= (abs(n.x) + abs(n.y) + abs(n.z));
    n.xy = n.z >= 0 ? n.xy : OctWrapTicketPassMt(n.xy);
    return n.xy * 0.5 + 0.5;
}
TicketPassMtOut MainTicketPassMt(float4 pos : SV_Position, float3 nrm : NORMAL, float2 uv : TEXCOORD0, float4 curClip : TEXCOORD1, float4 prevClip : TEXCOORD2) {
    TicketPassMtOut o;
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(2.0, 2.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 1.0, albedo.a);
    o.Normal = float4(OctEncodeTicketPassMt(n), saturate(gRoughnessScale * 0.9), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.25, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
    return o;
}

static const float2 kPoisson65B1[16] = {
    float2(-0.31373, -0.05053), float2(-0.77924, -0.00397), float2(-0.84153, 0.02966),
    float2(-0.55358, -0.68477), float2(0.01832, 0.89715), float2(0.44456, -0.39109),
    float2(-0.29599, -0.59786), float2(-0.05537, -0.37642), float2(-0.26120, 0.04099),
    float2(0.42594, 0.04857), float2(-0.26771, -0.50464), float2(0.76607, -0.34115),
    float2(-0.11171, -0.03712), float2(-0.00551, -0.21631), float2(-0.40026, 0.35594),
    float2(0.15009, -0.86040)
};

struct CursorPassOrderedOut {
    float4 Albedo   : SV_Target0;
    float4 Normal   : SV_Target1;
    float4 Material : SV_Target2;
    float2 Velocity : SV_Target3;
};
float2 OctWrapCursorPassOrdered(float2 v) { return (1.0 - abs(v.yx)) * float2(v.x >= 0 ? 1 : -1, v.y >= 0 ? 1 : -1); }
float2 OctEncodeCursorPassOrdered(float3 n) {
    n /= (abs(n.x) + abs(n.y) + abs(n.z));
    n.xy = n.z >= 0 ? n.xy : OctWrapCursorPassOrdered(n.xy);
    return n.xy * 0.5 + 0.5;
}
CursorPassOrderedOut MainCursorPassOrdered(float4 pos : SV_Position, float3 nrm : NORMAL, float2 uv : TEXCOORD0, float4 curClip : TEXCOORD1, float4 prevClip : TEXCOORD2) {
    CursorPassOrderedOut o;
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(2.0, 1.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 1.0, albedo.a);
    o.Normal = float4(OctEncodeCursorPassOrdered(n), saturate(gRoughnessScale * 1.1), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.0, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
    return o;
}

static const float2 kPoisson5796[24] = {
    float2(-0.37809, -0.84559), float2(0.34617, -0.89116), float2(-0.29787, 0.02616),
    float2(-0.13864, -0.56819), float2(0.30077, 0.57072), float2(0.60590, -0.62986),
    float2(0.51484, 0.56099), float2(-0.54567, -0.44072), float2(0.12584, 0.52841),
    float2(0.59899, -0.45266), float2(0.25307, 0.18309), float2(-0.07508, 0.96305),
    float2(0.43939, -0.62247), float2(0.55457, 0.38958), float2(0.32848, -0.85978),
    float2(0.69343, -0.42788), float2(-0.55535, -0.61543), float2(0.10927, -0.03797),
    float2(0.16910, -0.24132), float2(0.10458, -0.60365), float2(0.01653, 0.97715),
    float2(0.97571, 0.02033), float2(0.74701, 0.55402), float2(-0.87093, 0.24498)
};

