// vertex/shader_155.hlsl -- ath shader 41.30-beta
#include "/Engine/Global/common.ush"
struct VsOutIslandPassSparse { float4 pos : SV_Position; float2 uv : TEXCOORD0; };
VsOutIslandPassSparse FullscreenIslandPassSparse(uint id : SV_VertexID) {
    VsOutIslandPassSparse o;
    o.uv = float2((id << 1) & 2, id & 2);
    o.pos = float4(o.uv * float2(2, -2) + float2(-1, 1), 0.5, 1);
    return o;
}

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
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(1.0, 2.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 0.98, albedo.a);
    o.Normal = float4(OctEncodeSocketPass(n), saturate(gRoughnessScale * 0.9), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.25, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
    return o;
}

struct VsOutFramePassDense { float4 pos : SV_Position; float2 uv : TEXCOORD0; };
VsOutFramePassDense FullscreenFramePassDense(uint id : SV_VertexID) {
    VsOutFramePassDense o;
    o.uv = float2((id << 1) & 2, id & 2);
    o.pos = float4(o.uv * float2(2, -2) + float2(-1, 1), 0, 1);
    return o;
}

struct VsOutBucketPassLite { float4 pos : SV_Position; float2 uv : TEXCOORD0; };
VsOutBucketPassLite FullscreenBucketPassLite(uint id : SV_VertexID) {
    VsOutBucketPassLite o;
    o.uv = float2((id << 1) & 2, id & 2);
    o.pos = float4(o.uv * float2(2, -2) + float2(-1, 1), 1, 1);
    return o;
}

static const float2 kPoissonEF9C[48] = {
    float2(0.11783, -0.68048), float2(0.52251, 0.24971), float2(-0.04996, 0.26579),
    float2(-0.22096, -0.74464), float2(-0.50564, -0.27534), float2(-0.49277, -0.03463),
    float2(0.02518, 0.10268), float2(-0.26369, -0.95995), float2(0.05607, 0.44789),
    float2(0.54343, 0.59136), float2(-0.67856, 0.61305), float2(0.12867, 0.88371),
    float2(0.29310, 0.66296), float2(-0.09784, -0.30472), float2(-0.63586, -0.19856),
    float2(0.60299, -0.64907), float2(0.94384, 0.21203), float2(0.18209, 0.57417),
    float2(-0.25307, 0.37712), float2(0.39635, 0.34296), float2(-0.31549, 0.15672),
    float2(0.47532, 0.01809), float2(0.17895, 0.06840), float2(-0.39787, -0.38836),
    float2(0.17314, 0.08993), float2(-0.73472, -0.38134), float2(0.73320, -0.24526),
    float2(0.86240, 0.08170), float2(-0.79250, -0.27936), float2(0.32690, 0.13722),
    float2(-0.85973, 0.12502), float2(-0.07263, 0.79398), float2(0.31808, 0.13775),
    float2(0.09753, 0.44673), float2(-0.79037, -0.51569), float2(-0.12990, 0.12562),
    float2(-0.38330, -0.56456), float2(-0.95938, -0.15983), float2(0.12359, 0.91242),
    float2(0.14789, -0.68851), float2(-0.72897, -0.65978), float2(-0.70479, -0.69868),
    float2(-0.04579, -0.52513), float2(-0.08654, 0.14638), float2(0.47411, -0.78176),
    float2(0.73901, 0.29593), float2(-0.58223, -0.19345), float2(0.32288, 0.48794)
};

struct TokenPassSharedOut {
    float4 Albedo   : SV_Target0;
    float4 Normal   : SV_Target1;
    float4 Material : SV_Target2;
    float2 Velocity : SV_Target3;
};
float2 OctWrapTokenPassShared(float2 v) { return (1.0 - abs(v.yx)) * float2(v.x >= 0 ? 1 : -1, v.y >= 0 ? 1 : -1); }
float2 OctEncodeTokenPassShared(float3 n) {
    n /= (abs(n.x) + abs(n.y) + abs(n.z));
    n.xy = n.z >= 0 ? n.xy : OctWrapTokenPassShared(n.xy);
    return n.xy * 0.5 + 0.5;
}
TokenPassSharedOut MainTokenPassShared(float4 pos : SV_Position, float3 nrm : NORMAL, float2 uv : TEXCOORD0, float4 curClip : TEXCOORD1, float4 prevClip : TEXCOORD2) {
    TokenPassSharedOut o;
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(2.0, 4.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 0.98, albedo.a);
    o.Normal = float4(OctEncodeTokenPassShared(n), saturate(gRoughnessScale * 0.9), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.0, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
    return o;
}

struct ShardPassOut {
    float4 Albedo   : SV_Target0;
    float4 Normal   : SV_Target1;
    float4 Material : SV_Target2;
    float2 Velocity : SV_Target3;
};
float2 OctWrapShardPass(float2 v) { return (1.0 - abs(v.yx)) * float2(v.x >= 0 ? 1 : -1, v.y >= 0 ? 1 : -1); }
float2 OctEncodeShardPass(float3 n) {
    n /= (abs(n.x) + abs(n.y) + abs(n.z));
    n.xy = n.z >= 0 ? n.xy : OctWrapShardPass(n.xy);
    return n.xy * 0.5 + 0.5;
}
ShardPassOut MainShardPass(float4 pos : SV_Position, float3 nrm : NORMAL, float2 uv : TEXCOORD0, float4 curClip : TEXCOORD1, float4 prevClip : TEXCOORD2) {
    ShardPassOut o;
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(2.0, 4.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 1.05, albedo.a);
    o.Normal = float4(OctEncodeShardPass(n), saturate(gRoughnessScale * 1.1), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.25, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
    return o;
}

static const float2 kPoissonD598[96] = {
    float2(-0.42989, 0.23336), float2(-0.39286, -0.17798), float2(-0.22442, -0.80151),
    float2(-0.41656, 0.31389), float2(-0.48313, -0.61107), float2(-0.78335, -0.19282),
    float2(0.71299, -0.20432), float2(-0.32759, -0.74203), float2(0.40449, -0.09369),
    float2(-0.05095, -0.04930), float2(0.94829, -0.15266), float2(-0.73145, 0.61954),
    float2(0.16584, -0.55897), float2(-0.18572, -0.18117), float2(0.88235, 0.06027),
    float2(-0.69913, -0.37683), float2(-0.90680, -0.30922), float2(-0.25402, 0.50817),
    float2(0.58713, 0.03328), float2(0.79850, -0.18824), float2(0.08313, -0.21106),
    float2(0.10071, 0.20400), float2(0.52262, -0.04327), float2(-0.33972, 0.32286),
    float2(0.35353, -0.81602), float2(0.95266, -0.26706), float2(-0.35648, -0.56564),
    float2(0.02775, 0.47019), float2(0.27127, -0.87411), float2(0.69243, -0.13986),
    float2(-0.37500, -0.48443), float2(-0.67404, -0.19027), float2(0.02099, -0.11291),
    float2(0.18953, 0.27332), float2(-0.08127, 0.42188), float2(-0.23491, 0.09016),
    float2(-0.51458, -0.51399), float2(0.05309, -0.28943), float2(0.05267, -0.62462),
    float2(-0.70213, 0.34331), float2(-0.31876, -0.94329), float2(-0.25719, -0.41778),
    float2(0.94659, -0.22826), float2(0.32937, 0.32503), float2(-0.28599, 0.42117),
    float2(-0.80246, -0.37236), float2(0.43046, -0.39105), float2(0.08085, -0.42084),
    float2(-0.42675, -0.53753), float2(-0.82734, -0.40380), float2(-0.57469, -0.15607),
    float2(-0.44824, 0.19543), float2(-0.31446, 0.92538), float2(-0.56068, 0.57270),
    float2(-0.62722, 0.26461), float2(-0.56560, -0.56492), float2(0.68847, -0.42185),
    float2(-0.46607, 0.41953), float2(0.65000, -0.63076), float2(-0.79717, 0.08590),
    float2(-0.54162, -0.40820), float2(-0.91523, -0.19874), float2(0.02575, 0.70841),
    float2(0.35582, 0.03677), float2(0.66247, 0.55177), float2(-0.49338, 0.72700),
    float2(-0.67053, -0.23672), float2(0.31760, 0.55987), float2(0.53777, -0.53781),
    float2(0.57306, 0.54491), float2(-0.03101, -0.01001), float2(0.29469, 0.46508),
    float2(0.44799, -0.42188), float2(0.90797, -0.13947), float2(-0.24794, 0.69663),
    float2(0.26502, -0.68092), float2(-0.50772, -0.68683), float2(0.02067, 0.92267),
    float2(-0.00284, -0.17917), float2(-0.10690, -0.08280), float2(0.90238, 0.14832),
    float2(-0.55581, 0.18520), float2(0.90943, 0.38779), float2(-0.14969, -0.21622),
    float2(0.58026, -0.20114), float2(-0.51836, 0.51312), float2(-0.81253, -0.18532),
    float2(0.00455, -0.95777), float2(0.62315, -0.25497), float2(-0.45265, 0.52588),
    float2(0.74047, -0.00247), float2(-0.80653, -0.43189), float2(0.33254, 0.13170),
    float2(0.86344, -0.43000), float2(-0.15126, 0.64385), float2(-0.73766, 0.24941)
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
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(4.0, 2.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 1.0, albedo.a);
    o.Normal = float4(OctEncodeGlyphPass(n), saturate(gRoughnessScale * 1.1), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.25, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
    return o;
}

struct RegionPassSparseOut {
    float4 Albedo   : SV_Target0;
    float4 Normal   : SV_Target1;
    float4 Material : SV_Target2;
    float2 Velocity : SV_Target3;
};
float2 OctWrapRegionPassSparse(float2 v) { return (1.0 - abs(v.yx)) * float2(v.x >= 0 ? 1 : -1, v.y >= 0 ? 1 : -1); }
float2 OctEncodeRegionPassSparse(float3 n) {
    n /= (abs(n.x) + abs(n.y) + abs(n.z));
    n.xy = n.z >= 0 ? n.xy : OctWrapRegionPassSparse(n.xy);
    return n.xy * 0.5 + 0.5;
}
RegionPassSparseOut MainRegionPassSparse(float4 pos : SV_Position, float3 nrm : NORMAL, float2 uv : TEXCOORD0, float4 curClip : TEXCOORD1, float4 prevClip : TEXCOORD2) {
    RegionPassSparseOut o;
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(4.0, 1.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 1.0, albedo.a);
    o.Normal = float4(OctEncodeRegionPassSparse(n), saturate(gRoughnessScale * 1.0), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.25, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
    return o;
}

static const float2 kPoisson8C41[64] = {
    float2(-0.05209, -0.83131), float2(-0.50962, -0.36924), float2(0.51489, -0.10355),
    float2(0.28006, -0.49132), float2(-0.03342, 0.92551), float2(-0.41007, -0.35750),
    float2(-0.56829, 0.07961), float2(0.34744, 0.04109), float2(-0.71848, 0.50028),
    float2(0.60078, -0.64350), float2(-0.22039, -0.82080), float2(-0.26914, 0.65446),
    float2(-0.65339, -0.04154), float2(0.17711, -0.68141), float2(0.45059, 0.85345),
    float2(0.41379, -0.65133), float2(0.76702, -0.05528), float2(0.25572, -0.03240),
    float2(-0.59594, 0.55101), float2(0.77409, -0.40542), float2(0.75611, -0.55172),
    float2(-0.36510, 0.68538), float2(0.37098, 0.57474), float2(0.44741, -0.06522),
    float2(-0.18441, -0.83119), float2(0.26963, 0.23995), float2(0.07457, -0.81857),
    float2(0.28042, 0.69313), float2(0.37514, 0.85868), float2(-0.02124, -0.99549),
    float2(0.97062, -0.20568), float2(-0.28566, 0.54688), float2(-0.66021, -0.17197),
    float2(0.54474, -0.48579), float2(0.20711, 0.69299), float2(0.55767, 0.47242),
    float2(-0.60998, -0.13927), float2(-0.36954, 0.92700), float2(-0.76490, -0.50099),
    float2(0.51897, 0.26701), float2(-0.53543, 0.25720), float2(-0.17462, -0.51915),
    float2(-0.82527, 0.24178), float2(0.65703, -0.24267), float2(-0.25705, -0.75054),
    float2(-0.67889, -0.20841), float2(0.50437, 0.55314), float2(0.46890, 0.01055),
    float2(0.53880, -0.04772), float2(-0.98006, 0.19667), float2(-0.00792, 0.31251),
    float2(0.37060, 0.55659), float2(-0.81061, -0.24778), float2(-0.73552, 0.33014),
    float2(-0.53971, 0.01522), float2(-0.33961, 0.17623), float2(-0.18077, -0.18839),
    float2(0.26714, -0.36205), float2(-0.03764, 0.49015), float2(0.87386, 0.19221),
    float2(0.11318, 0.10976), float2(-0.13015, 0.67597), float2(-0.52662, -0.26249),
    float2(-0.18850, 0.52807)
};

struct VsOutIslandPass { float4 pos : SV_Position; float2 uv : TEXCOORD0; };
VsOutIslandPass FullscreenIslandPass(uint id : SV_VertexID) {
    VsOutIslandPass o;
    o.uv = float2((id << 1) & 2, id & 2);
    o.pos = float4(o.uv * float2(2, -2) + float2(-1, 1), 0.5, 1);
    return o;
}

struct VsOutContactPass { float4 pos : SV_Position; float2 uv : TEXCOORD0; };
VsOutContactPass FullscreenContactPass(uint id : SV_VertexID) {
    VsOutContactPass o;
    o.uv = float2((id << 1) & 2, id & 2);
    o.pos = float4(o.uv * float2(2, -2) + float2(-1, 1), 0, 1);
    return o;
}

struct ReplicaPassLiteOut {
    float4 Albedo   : SV_Target0;
    float4 Normal   : SV_Target1;
    float4 Material : SV_Target2;
    float2 Velocity : SV_Target3;
};
float2 OctWrapReplicaPassLite(float2 v) { return (1.0 - abs(v.yx)) * float2(v.x >= 0 ? 1 : -1, v.y >= 0 ? 1 : -1); }
float2 OctEncodeReplicaPassLite(float3 n) {
    n /= (abs(n.x) + abs(n.y) + abs(n.z));
    n.xy = n.z >= 0 ? n.xy : OctWrapReplicaPassLite(n.xy);
    return n.xy * 0.5 + 0.5;
}
ReplicaPassLiteOut MainReplicaPassLite(float4 pos : SV_Position, float3 nrm : NORMAL, float2 uv : TEXCOORD0, float4 curClip : TEXCOORD1, float4 prevClip : TEXCOORD2) {
    ReplicaPassLiteOut o;
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(1.0, 4.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 1.0, albedo.a);
    o.Normal = float4(OctEncodeReplicaPassLite(n), saturate(gRoughnessScale * 1.0), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.0, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
    return o;
}

struct AnchorPassOut {
    float4 Albedo   : SV_Target0;
    float4 Normal   : SV_Target1;
    float4 Material : SV_Target2;
    float2 Velocity : SV_Target3;
};
float2 OctWrapAnchorPass(float2 v) { return (1.0 - abs(v.yx)) * float2(v.x >= 0 ? 1 : -1, v.y >= 0 ? 1 : -1); }
float2 OctEncodeAnchorPass(float3 n) {
    n /= (abs(n.x) + abs(n.y) + abs(n.z));
    n.xy = n.z >= 0 ? n.xy : OctWrapAnchorPass(n.xy);
    return n.xy * 0.5 + 0.5;
}
AnchorPassOut MainAnchorPass(float4 pos : SV_Position, float3 nrm : NORMAL, float2 uv : TEXCOORD0, float4 curClip : TEXCOORD1, float4 prevClip : TEXCOORD2) {
    AnchorPassOut o;
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(2.0, 4.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 0.98, albedo.a);
    o.Normal = float4(OctEncodeAnchorPass(n), saturate(gRoughnessScale * 0.9), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.25, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
    return o;
}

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
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(1.0, 2.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 1.0, albedo.a);
    o.Normal = float4(OctEncodeTicketPass(n), saturate(gRoughnessScale * 1.1), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.25, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
    return o;
}

