// vertex/shader_107.hlsl -- ath shader 41.30-beta
#include "/Engine/Global/common.ush"
static const float2 kPoissonB48C[64] = {
    float2(-0.06113, -0.21056), float2(-0.98707, -0.06138), float2(0.35530, 0.32255),
    float2(-0.37893, 0.27451), float2(-0.57253, -0.80288), float2(-0.66331, -0.42461),
    float2(0.96656, 0.25557), float2(0.93715, -0.13082), float2(0.16237, 0.63969),
    float2(-0.83701, -0.53008), float2(-0.23048, 0.42944), float2(0.45129, 0.75791),
    float2(-0.29326, 0.18003), float2(-0.20099, -0.49831), float2(0.45577, -0.20772),
    float2(0.14549, -0.71691), float2(0.65434, 0.67805), float2(-0.47998, -0.83224),
    float2(0.26292, 0.15288), float2(0.18052, -0.92200), float2(-0.49280, -0.54599),
    float2(0.44595, 0.66667), float2(-0.08850, -0.85711), float2(0.23878, 0.64667),
    float2(0.82165, 0.05989), float2(-0.06578, 0.72044), float2(0.70293, -0.20768),
    float2(0.08676, 0.11522), float2(-0.16602, -0.86397), float2(-0.28337, -0.94618),
    float2(0.86196, -0.20797), float2(0.26452, -0.58314), float2(-0.15106, -0.90097),
    float2(0.06548, 0.81101), float2(0.81716, 0.14903), float2(0.65540, 0.25672),
    float2(0.33583, -0.70379), float2(0.20655, -0.46802), float2(0.01993, -0.56826),
    float2(0.05105, 0.89499), float2(0.05740, -0.25184), float2(0.87960, 0.24759),
    float2(0.02650, 0.14377), float2(-0.42889, -0.53741), float2(-0.31193, -0.59252),
    float2(0.06324, -0.94580), float2(0.03663, -0.67624), float2(-0.25663, 0.70357),
    float2(-0.60899, 0.27837), float2(0.37650, 0.41076), float2(0.03019, 0.91953),
    float2(-0.66721, -0.41665), float2(0.50552, 0.23016), float2(0.20397, -0.69603),
    float2(0.31208, -0.81629), float2(-0.85382, 0.51771), float2(-0.91060, -0.34360),
    float2(-0.59447, -0.23226), float2(-0.73912, -0.56639), float2(0.66304, 0.73044),
    float2(0.20506, 0.27337), float2(0.29897, 0.66351), float2(-0.26214, -0.84781),
    float2(-0.08699, 0.50915)
};

struct RegionPassOut {
    float4 Albedo   : SV_Target0;
    float4 Normal   : SV_Target1;
    float4 Material : SV_Target2;
    float2 Velocity : SV_Target3;
};
float2 OctWrapRegionPass(float2 v) { return (1.0 - abs(v.yx)) * float2(v.x >= 0 ? 1 : -1, v.y >= 0 ? 1 : -1); }
float2 OctEncodeRegionPass(float3 n) {
    n /= (abs(n.x) + abs(n.y) + abs(n.z));
    n.xy = n.z >= 0 ? n.xy : OctWrapRegionPass(n.xy);
    return n.xy * 0.5 + 0.5;
}
RegionPassOut MainRegionPass(float4 pos : SV_Position, float3 nrm : NORMAL, float2 uv : TEXCOORD0, float4 curClip : TEXCOORD1, float4 prevClip : TEXCOORD2) {
    RegionPassOut o;
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(1.0, 2.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 0.98, albedo.a);
    o.Normal = float4(OctEncodeRegionPass(n), saturate(gRoughnessScale * 1.0), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.25, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
    return o;
}

struct SlotPassOrderedOut {
    float4 Albedo   : SV_Target0;
    float4 Normal   : SV_Target1;
    float4 Material : SV_Target2;
    float2 Velocity : SV_Target3;
};
float2 OctWrapSlotPassOrdered(float2 v) { return (1.0 - abs(v.yx)) * float2(v.x >= 0 ? 1 : -1, v.y >= 0 ? 1 : -1); }
float2 OctEncodeSlotPassOrdered(float3 n) {
    n /= (abs(n.x) + abs(n.y) + abs(n.z));
    n.xy = n.z >= 0 ? n.xy : OctWrapSlotPassOrdered(n.xy);
    return n.xy * 0.5 + 0.5;
}
SlotPassOrderedOut MainSlotPassOrdered(float4 pos : SV_Position, float3 nrm : NORMAL, float2 uv : TEXCOORD0, float4 curClip : TEXCOORD1, float4 prevClip : TEXCOORD2) {
    SlotPassOrderedOut o;
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(2.0, 2.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 1.05, albedo.a);
    o.Normal = float4(OctEncodeSlotPassOrdered(n), saturate(gRoughnessScale * 1.0), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.0, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
    return o;
}

struct VsOutChunkPassLinear { float4 pos : SV_Position; float2 uv : TEXCOORD0; };
VsOutChunkPassLinear FullscreenChunkPassLinear(uint id : SV_VertexID) {
    VsOutChunkPassLinear o;
    o.uv = float2((id << 1) & 2, id & 2);
    o.pos = float4(o.uv * float2(2, -2) + float2(-1, 1), 1, 1);
    return o;
}

struct VsOutSpanPassFast { float4 pos : SV_Position; float2 uv : TEXCOORD0; };
VsOutSpanPassFast FullscreenSpanPassFast(uint id : SV_VertexID) {
    VsOutSpanPassFast o;
    o.uv = float2((id << 1) & 2, id & 2);
    o.pos = float4(o.uv * float2(2, -2) + float2(-1, 1), 0.5, 1);
    return o;
}

struct VsOutTicketPassShared { float4 pos : SV_Position; float2 uv : TEXCOORD0; };
VsOutTicketPassShared FullscreenTicketPassShared(uint id : SV_VertexID) {
    VsOutTicketPassShared o;
    o.uv = float2((id << 1) & 2, id & 2);
    o.pos = float4(o.uv * float2(2, -2) + float2(-1, 1), 0.5, 1);
    return o;
}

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
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(4.0, 1.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 1.0, albedo.a);
    o.Normal = float4(OctEncodeLanePassMt(n), saturate(gRoughnessScale * 1.1), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.0, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
    return o;
}

struct VsOutIslandPassLocal { float4 pos : SV_Position; float2 uv : TEXCOORD0; };
VsOutIslandPassLocal FullscreenIslandPassLocal(uint id : SV_VertexID) {
    VsOutIslandPassLocal o;
    o.uv = float2((id << 1) & 2, id & 2);
    o.pos = float4(o.uv * float2(2, -2) + float2(-1, 1), 0.5, 1);
    return o;
}

struct VsOutEntryPass { float4 pos : SV_Position; float2 uv : TEXCOORD0; };
VsOutEntryPass FullscreenEntryPass(uint id : SV_VertexID) {
    VsOutEntryPass o;
    o.uv = float2((id << 1) & 2, id & 2);
    o.pos = float4(o.uv * float2(2, -2) + float2(-1, 1), 0, 1);
    return o;
}

static const float2 kPoisson3147[24] = {
    float2(-0.38962, 0.21095), float2(-0.37407, 0.70099), float2(-0.16887, 0.29543),
    float2(0.52616, -0.34110), float2(0.48388, -0.11190), float2(0.19476, 0.89234),
    float2(-0.53687, -0.53950), float2(0.02121, -0.46189), float2(0.38526, -0.45870),
    float2(-0.13623, -0.46495), float2(0.02629, -0.97851), float2(-0.04077, -0.66844),
    float2(-0.33877, 0.10825), float2(0.60714, 0.11307), float2(-0.25816, 0.56257),
    float2(0.05435, -0.32401), float2(0.22050, -0.61216), float2(-0.11386, -0.27627),
    float2(0.01152, -0.63574), float2(0.18783, 0.63015), float2(-0.62054, -0.31701),
    float2(-0.28068, 0.80330), float2(-0.28329, 0.57196), float2(0.90267, -0.20751)
};

struct VsOutNodePass { float4 pos : SV_Position; float2 uv : TEXCOORD0; };
VsOutNodePass FullscreenNodePass(uint id : SV_VertexID) {
    VsOutNodePass o;
    o.uv = float2((id << 1) & 2, id & 2);
    o.pos = float4(o.uv * float2(2, -2) + float2(-1, 1), 1, 1);
    return o;
}

struct VsOutReplicaPass { float4 pos : SV_Position; float2 uv : TEXCOORD0; };
VsOutReplicaPass FullscreenReplicaPass(uint id : SV_VertexID) {
    VsOutReplicaPass o;
    o.uv = float2((id << 1) & 2, id & 2);
    o.pos = float4(o.uv * float2(2, -2) + float2(-1, 1), 0, 1);
    return o;
}

struct VsOutFramePassFast { float4 pos : SV_Position; float2 uv : TEXCOORD0; };
VsOutFramePassFast FullscreenFramePassFast(uint id : SV_VertexID) {
    VsOutFramePassFast o;
    o.uv = float2((id << 1) & 2, id & 2);
    o.pos = float4(o.uv * float2(2, -2) + float2(-1, 1), 0, 1);
    return o;
}

static const float2 kPoisson60E4[64] = {
    float2(0.46399, 0.24132), float2(-0.07276, -0.87985), float2(-0.08471, -0.63353),
    float2(0.58101, 0.62433), float2(-0.42924, -0.50807), float2(-0.06619, 0.40598),
    float2(0.04164, 0.14773), float2(0.94819, -0.30232), float2(0.40283, 0.00549),
    float2(0.30905, -0.27837), float2(0.07288, 0.63639), float2(-0.55560, -0.02171),
    float2(0.63250, -0.39188), float2(-0.29011, -0.51667), float2(-0.69998, -0.43568),
    float2(-0.26731, 0.39133), float2(0.79367, 0.50487), float2(0.00156, -0.18755),
    float2(-0.01602, -0.05111), float2(0.32232, 0.39901), float2(0.25015, -0.54005),
    float2(0.39060, -0.02883), float2(0.13007, 0.42157), float2(0.68620, -0.65278),
    float2(-0.46106, 0.37897), float2(0.09911, -0.23565), float2(0.73102, 0.16510),
    float2(0.78689, -0.34285), float2(-0.68567, 0.59564), float2(0.94838, -0.07545),
    float2(-0.54056, -0.37453), float2(0.41079, -0.65820), float2(0.66841, -0.15125),
    float2(0.37479, -0.62986), float2(-0.30997, 0.43943), float2(-0.92260, 0.18858),
    float2(0.01670, 0.24651), float2(0.35157, 0.91005), float2(-0.46201, 0.06052),
    float2(-0.84437, -0.06255), float2(-0.48326, -0.59839), float2(0.76413, -0.40748),
    float2(-0.48612, 0.46763), float2(-0.19026, -0.60580), float2(-0.79939, 0.53692),
    float2(-0.03550, -0.97749), float2(0.88311, -0.18233), float2(-0.54967, -0.11337),
    float2(0.13385, -0.48440), float2(-0.00164, 0.80604), float2(-0.03763, -0.96090),
    float2(0.56200, -0.77048), float2(0.73797, 0.18756), float2(0.83655, 0.22651),
    float2(0.83639, 0.54590), float2(0.00376, 0.23506), float2(-0.34105, -0.03564),
    float2(0.38013, 0.77861), float2(0.19173, 0.26270), float2(-0.70448, 0.47290),
    float2(0.34619, 0.46969), float2(0.16601, 0.44615), float2(-0.40444, 0.53283),
    float2(0.66838, -0.32346)
};

struct ContactPassOut {
    float4 Albedo   : SV_Target0;
    float4 Normal   : SV_Target1;
    float4 Material : SV_Target2;
    float2 Velocity : SV_Target3;
};
float2 OctWrapContactPass(float2 v) { return (1.0 - abs(v.yx)) * float2(v.x >= 0 ? 1 : -1, v.y >= 0 ? 1 : -1); }
float2 OctEncodeContactPass(float3 n) {
    n /= (abs(n.x) + abs(n.y) + abs(n.z));
    n.xy = n.z >= 0 ? n.xy : OctWrapContactPass(n.xy);
    return n.xy * 0.5 + 0.5;
}
ContactPassOut MainContactPass(float4 pos : SV_Position, float3 nrm : NORMAL, float2 uv : TEXCOORD0, float4 curClip : TEXCOORD1, float4 prevClip : TEXCOORD2) {
    ContactPassOut o;
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(4.0, 4.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 0.98, albedo.a);
    o.Normal = float4(OctEncodeContactPass(n), saturate(gRoughnessScale * 1.1), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.0, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
    return o;
}

struct CellPassSparseOut {
    float4 Albedo   : SV_Target0;
    float4 Normal   : SV_Target1;
    float4 Material : SV_Target2;
    float2 Velocity : SV_Target3;
};
float2 OctWrapCellPassSparse(float2 v) { return (1.0 - abs(v.yx)) * float2(v.x >= 0 ? 1 : -1, v.y >= 0 ? 1 : -1); }
float2 OctEncodeCellPassSparse(float3 n) {
    n /= (abs(n.x) + abs(n.y) + abs(n.z));
    n.xy = n.z >= 0 ? n.xy : OctWrapCellPassSparse(n.xy);
    return n.xy * 0.5 + 0.5;
}
CellPassSparseOut MainCellPassSparse(float4 pos : SV_Position, float3 nrm : NORMAL, float2 uv : TEXCOORD0, float4 curClip : TEXCOORD1, float4 prevClip : TEXCOORD2) {
    CellPassSparseOut o;
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(1.0, 1.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 1.05, albedo.a);
    o.Normal = float4(OctEncodeCellPassSparse(n), saturate(gRoughnessScale * 1.1), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.25, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
    return o;
}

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
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(2.0, 1.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 0.98, albedo.a);
    o.Normal = float4(OctEncodeInputPass(n), saturate(gRoughnessScale * 0.9), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.0, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
    return o;
}

struct VsOutBonePass { float4 pos : SV_Position; float2 uv : TEXCOORD0; };
VsOutBonePass FullscreenBonePass(uint id : SV_VertexID) {
    VsOutBonePass o;
    o.uv = float2((id << 1) & 2, id & 2);
    o.pos = float4(o.uv * float2(2, -2) + float2(-1, 1), 0.5, 1);
    return o;
}

struct NodePassFastOut {
    float4 Albedo   : SV_Target0;
    float4 Normal   : SV_Target1;
    float4 Material : SV_Target2;
    float2 Velocity : SV_Target3;
};
float2 OctWrapNodePassFast(float2 v) { return (1.0 - abs(v.yx)) * float2(v.x >= 0 ? 1 : -1, v.y >= 0 ? 1 : -1); }
float2 OctEncodeNodePassFast(float3 n) {
    n /= (abs(n.x) + abs(n.y) + abs(n.z));
    n.xy = n.z >= 0 ? n.xy : OctWrapNodePassFast(n.xy);
    return n.xy * 0.5 + 0.5;
}
NodePassFastOut MainNodePassFast(float4 pos : SV_Position, float3 nrm : NORMAL, float2 uv : TEXCOORD0, float4 curClip : TEXCOORD1, float4 prevClip : TEXCOORD2) {
    NodePassFastOut o;
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(1.0, 2.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 1.05, albedo.a);
    o.Normal = float4(OctEncodeNodePassFast(n), saturate(gRoughnessScale * 0.9), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.25, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
    return o;
}

struct VsOutVoicePass { float4 pos : SV_Position; float2 uv : TEXCOORD0; };
VsOutVoicePass FullscreenVoicePass(uint id : SV_VertexID) {
    VsOutVoicePass o;
    o.uv = float2((id << 1) & 2, id & 2);
    o.pos = float4(o.uv * float2(2, -2) + float2(-1, 1), 1, 1);
    return o;
}

static const float2 kPoisson7F09[48] = {
    float2(0.69455, 0.24146), float2(0.23661, 0.91504), float2(0.40210, 0.07227),
    float2(-0.05476, -0.40670), float2(0.06775, 0.98575), float2(0.11898, -0.94901),
    float2(0.17181, -0.25001), float2(0.09902, -0.16923), float2(0.05064, -0.87492),
    float2(0.20914, -0.57117), float2(-0.44047, -0.34576), float2(-0.16561, -0.51947),
    float2(-0.33769, 0.25102), float2(0.64190, 0.67099), float2(-0.70598, 0.05455),
    float2(0.37726, -0.51766), float2(0.72954, 0.48795), float2(-0.76529, 0.13082),
    float2(-0.59678, -0.54114), float2(0.77041, 0.38037), float2(-0.65434, 0.48893),
    float2(-0.63254, -0.55495), float2(0.47145, 0.35187), float2(-0.36368, 0.61024),
    float2(0.03930, 0.50877), float2(-0.35745, 0.46264), float2(0.76390, -0.53252),
    float2(0.22041, -0.91583), float2(0.28244, -0.70761), float2(-0.50078, -0.04337),
    float2(-0.92440, -0.08242), float2(-0.41391, -0.43922), float2(-0.40949, -0.84721),
    float2(-0.79744, -0.42026), float2(-0.05149, -0.95696), float2(0.15936, 0.35676),
    float2(-0.01210, -0.59427), float2(0.01167, 0.74872), float2(-0.61091, -0.47570),
    float2(-0.72505, 0.44076), float2(-0.31752, -0.77459), float2(-0.01056, -0.00744),
    float2(-0.29590, 0.32650), float2(0.47769, 0.81544), float2(-0.27878, 0.14338),
    float2(-0.77765, -0.22146), float2(0.51911, -0.18199), float2(-0.74273, -0.52767)
};

struct AnchorPassMtOut {
    float4 Albedo   : SV_Target0;
    float4 Normal   : SV_Target1;
    float4 Material : SV_Target2;
    float2 Velocity : SV_Target3;
};
float2 OctWrapAnchorPassMt(float2 v) { return (1.0 - abs(v.yx)) * float2(v.x >= 0 ? 1 : -1, v.y >= 0 ? 1 : -1); }
float2 OctEncodeAnchorPassMt(float3 n) {
    n /= (abs(n.x) + abs(n.y) + abs(n.z));
    n.xy = n.z >= 0 ? n.xy : OctWrapAnchorPassMt(n.xy);
    return n.xy * 0.5 + 0.5;
}
AnchorPassMtOut MainAnchorPassMt(float4 pos : SV_Position, float3 nrm : NORMAL, float2 uv : TEXCOORD0, float4 curClip : TEXCOORD1, float4 prevClip : TEXCOORD2) {
    AnchorPassMtOut o;
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(1.0, 2.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 1.05, albedo.a);
    o.Normal = float4(OctEncodeAnchorPassMt(n), saturate(gRoughnessScale * 1.1), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.0, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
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
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(4.0, 2.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 1.0, albedo.a);
    o.Normal = float4(OctEncodeSlotPass(n), saturate(gRoughnessScale * 1.1), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.0, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
    return o;
}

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
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(1.0, 1.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 1.05, albedo.a);
    o.Normal = float4(OctEncodeBonePassShared(n), saturate(gRoughnessScale * 1.1), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.25, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
    return o;
}

