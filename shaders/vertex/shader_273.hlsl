// vertex/shader_273.hlsl -- ath shader 41.30-beta
#include "/Engine/Global/common.ush"
struct VsOutHandlePassMt { float4 pos : SV_Position; float2 uv : TEXCOORD0; };
VsOutHandlePassMt FullscreenHandlePassMt(uint id : SV_VertexID) {
    VsOutHandlePassMt o;
    o.uv = float2((id << 1) & 2, id & 2);
    o.pos = float4(o.uv * float2(2, -2) + float2(-1, 1), 0, 1);
    return o;
}

struct VsOutEntryPass { float4 pos : SV_Position; float2 uv : TEXCOORD0; };
VsOutEntryPass FullscreenEntryPass(uint id : SV_VertexID) {
    VsOutEntryPass o;
    o.uv = float2((id << 1) & 2, id & 2);
    o.pos = float4(o.uv * float2(2, -2) + float2(-1, 1), 1, 1);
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
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(1.0, 2.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 1.0, albedo.a);
    o.Normal = float4(OctEncodeAnchorPass(n), saturate(gRoughnessScale * 0.9), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.0, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
    return o;
}

static const float2 kPoisson4EAA[48] = {
    float2(-0.35724, -0.62717), float2(-0.20544, 0.07763), float2(-0.40770, 0.79967),
    float2(0.41039, -0.14332), float2(0.67742, 0.71923), float2(-0.71089, -0.45684),
    float2(-0.76655, 0.39028), float2(0.64314, 0.70159), float2(-0.63920, -0.72114),
    float2(-0.22515, -0.48033), float2(-0.38021, -0.63570), float2(-0.94606, 0.25759),
    float2(0.20179, -0.90397), float2(0.43043, -0.65107), float2(-0.83117, -0.12303),
    float2(-0.44582, -0.03436), float2(-0.56831, 0.03136), float2(0.57828, 0.68744),
    float2(0.03486, 0.53517), float2(0.81182, -0.21254), float2(0.01728, -0.04417),
    float2(0.40550, -0.72909), float2(0.16941, -0.88205), float2(-0.62575, 0.49052),
    float2(-0.30258, 0.09967), float2(-0.54911, 0.65455), float2(-0.43468, -0.35276),
    float2(0.64952, -0.47078), float2(-0.87397, 0.40783), float2(-0.21094, -0.37961),
    float2(-0.43877, 0.46823), float2(-0.60578, -0.75292), float2(0.51824, 0.78617),
    float2(0.34110, 0.77109), float2(0.27443, 0.80325), float2(0.84647, 0.36073),
    float2(-0.78723, -0.00176), float2(-0.05898, 0.87453), float2(-0.16972, -0.06957),
    float2(-0.54574, -0.52631), float2(0.49061, 0.25155), float2(0.37249, -0.30448),
    float2(0.61210, -0.62768), float2(0.03133, 0.23026), float2(-0.91893, -0.19296),
    float2(-0.10529, 0.93228), float2(-0.19063, 0.52496), float2(0.08019, 0.05917)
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
    o.Albedo = float4(albedo.rgb * 1.0, albedo.a);
    o.Normal = float4(OctEncodeEpochPass(n), saturate(gRoughnessScale * 1.0), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.0, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
    return o;
}

struct VsOutSocketPassShared { float4 pos : SV_Position; float2 uv : TEXCOORD0; };
VsOutSocketPassShared FullscreenSocketPassShared(uint id : SV_VertexID) {
    VsOutSocketPassShared o;
    o.uv = float2((id << 1) & 2, id & 2);
    o.pos = float4(o.uv * float2(2, -2) + float2(-1, 1), 1, 1);
    return o;
}

struct IslandPassOrderedOut {
    float4 Albedo   : SV_Target0;
    float4 Normal   : SV_Target1;
    float4 Material : SV_Target2;
    float2 Velocity : SV_Target3;
};
float2 OctWrapIslandPassOrdered(float2 v) { return (1.0 - abs(v.yx)) * float2(v.x >= 0 ? 1 : -1, v.y >= 0 ? 1 : -1); }
float2 OctEncodeIslandPassOrdered(float3 n) {
    n /= (abs(n.x) + abs(n.y) + abs(n.z));
    n.xy = n.z >= 0 ? n.xy : OctWrapIslandPassOrdered(n.xy);
    return n.xy * 0.5 + 0.5;
}
IslandPassOrderedOut MainIslandPassOrdered(float4 pos : SV_Position, float3 nrm : NORMAL, float2 uv : TEXCOORD0, float4 curClip : TEXCOORD1, float4 prevClip : TEXCOORD2) {
    IslandPassOrderedOut o;
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(1.0, 1.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 1.0, albedo.a);
    o.Normal = float4(OctEncodeIslandPassOrdered(n), saturate(gRoughnessScale * 1.0), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.0, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
    return o;
}

struct FencePassStableOut {
    float4 Albedo   : SV_Target0;
    float4 Normal   : SV_Target1;
    float4 Material : SV_Target2;
    float2 Velocity : SV_Target3;
};
float2 OctWrapFencePassStable(float2 v) { return (1.0 - abs(v.yx)) * float2(v.x >= 0 ? 1 : -1, v.y >= 0 ? 1 : -1); }
float2 OctEncodeFencePassStable(float3 n) {
    n /= (abs(n.x) + abs(n.y) + abs(n.z));
    n.xy = n.z >= 0 ? n.xy : OctWrapFencePassStable(n.xy);
    return n.xy * 0.5 + 0.5;
}
FencePassStableOut MainFencePassStable(float4 pos : SV_Position, float3 nrm : NORMAL, float2 uv : TEXCOORD0, float4 curClip : TEXCOORD1, float4 prevClip : TEXCOORD2) {
    FencePassStableOut o;
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(2.0, 2.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 0.98, albedo.a);
    o.Normal = float4(OctEncodeFencePassStable(n), saturate(gRoughnessScale * 0.9), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.25, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
    return o;
}

struct VsOutIslandPassLinear { float4 pos : SV_Position; float2 uv : TEXCOORD0; };
VsOutIslandPassLinear FullscreenIslandPassLinear(uint id : SV_VertexID) {
    VsOutIslandPassLinear o;
    o.uv = float2((id << 1) & 2, id & 2);
    o.pos = float4(o.uv * float2(2, -2) + float2(-1, 1), 0.5, 1);
    return o;
}

struct VsOutRegionPass { float4 pos : SV_Position; float2 uv : TEXCOORD0; };
VsOutRegionPass FullscreenRegionPass(uint id : SV_VertexID) {
    VsOutRegionPass o;
    o.uv = float2((id << 1) & 2, id & 2);
    o.pos = float4(o.uv * float2(2, -2) + float2(-1, 1), 0.5, 1);
    return o;
}

struct LanePassOut {
    float4 Albedo   : SV_Target0;
    float4 Normal   : SV_Target1;
    float4 Material : SV_Target2;
    float2 Velocity : SV_Target3;
};
float2 OctWrapLanePass(float2 v) { return (1.0 - abs(v.yx)) * float2(v.x >= 0 ? 1 : -1, v.y >= 0 ? 1 : -1); }
float2 OctEncodeLanePass(float3 n) {
    n /= (abs(n.x) + abs(n.y) + abs(n.z));
    n.xy = n.z >= 0 ? n.xy : OctWrapLanePass(n.xy);
    return n.xy * 0.5 + 0.5;
}
LanePassOut MainLanePass(float4 pos : SV_Position, float3 nrm : NORMAL, float2 uv : TEXCOORD0, float4 curClip : TEXCOORD1, float4 prevClip : TEXCOORD2) {
    LanePassOut o;
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(1.0, 2.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 1.05, albedo.a);
    o.Normal = float4(OctEncodeLanePass(n), saturate(gRoughnessScale * 1.1), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.25, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
    return o;
}

static const float2 kPoissonC64A[96] = {
    float2(-0.63443, 0.69304), float2(-0.43477, 0.48017), float2(0.44368, -0.40796),
    float2(0.45974, 0.37496), float2(0.24188, 0.63652), float2(-0.07792, 0.90650),
    float2(-0.51376, 0.07463), float2(-0.14430, 0.62850), float2(0.20186, -0.59824),
    float2(0.71321, 0.24335), float2(-0.97012, 0.08938), float2(-0.26612, -0.29149),
    float2(0.92748, 0.31228), float2(-0.57674, -0.81123), float2(-0.44264, -0.39777),
    float2(0.81664, -0.35713), float2(-0.79775, -0.02887), float2(-0.41623, -0.28767),
    float2(0.08099, -0.61743), float2(-0.55062, 0.46026), float2(0.51001, 0.47562),
    float2(-0.85924, 0.26239), float2(0.05620, 0.47583), float2(-0.82711, 0.07975),
    float2(-0.08085, -0.79891), float2(0.10090, -0.55084), float2(0.21737, 0.43685),
    float2(-0.41863, 0.09211), float2(0.93149, 0.06065), float2(0.05929, -0.90109),
    float2(-0.96422, -0.23372), float2(0.86339, -0.29224), float2(0.55009, -0.53433),
    float2(-0.17221, -0.18466), float2(-0.65979, -0.31870), float2(0.05210, 0.92308),
    float2(-0.84483, -0.49026), float2(0.27348, -0.02914), float2(0.08545, -0.50859),
    float2(0.00216, -0.79827), float2(-0.44094, 0.40161), float2(-0.34706, -0.70406),
    float2(0.22108, -0.61948), float2(-0.28012, -0.32921), float2(0.89725, 0.25677),
    float2(0.16778, -0.18818), float2(0.51129, 0.08412), float2(0.45058, -0.00628),
    float2(0.35632, -0.44177), float2(-0.21760, 0.24785), float2(0.43741, -0.68499),
    float2(0.70690, -0.53818), float2(-0.36059, -0.45327), float2(0.30131, 0.72151),
    float2(0.38163, -0.55138), float2(-0.53660, 0.24222), float2(-0.85445, -0.36632),
    float2(0.20305, 0.08012), float2(-0.78820, 0.15753), float2(0.24712, 0.80117),
    float2(0.86070, 0.08509), float2(-0.33513, -0.16695), float2(0.69614, 0.43762),
    float2(0.32683, 0.82394), float2(-0.70632, 0.22550), float2(-0.50179, -0.06837),
    float2(-0.47949, 0.72223), float2(0.20945, 0.93245), float2(-0.49792, -0.46110),
    float2(0.68076, 0.47393), float2(-0.21576, -0.63112), float2(0.95062, -0.12361),
    float2(-0.21391, 0.12782), float2(0.80719, 0.33116), float2(0.19219, -0.14973),
    float2(0.39897, 0.26971), float2(-0.43212, 0.46995), float2(0.14086, -0.36669),
    float2(0.59812, -0.34151), float2(-0.39239, 0.67977), float2(0.33506, 0.68682),
    float2(0.48634, -0.75605), float2(0.34244, 0.26571), float2(0.42079, 0.08282),
    float2(-0.63465, -0.42263), float2(0.29181, -0.24857), float2(0.88881, -0.22377),
    float2(-0.20819, -0.73985), float2(0.47541, 0.17316), float2(0.57157, -0.29757),
    float2(0.21021, -0.80558), float2(0.25343, -0.10916), float2(0.56616, -0.40028),
    float2(0.45573, -0.24398), float2(-0.35389, -0.28492), float2(-0.38951, -0.42773)
};

