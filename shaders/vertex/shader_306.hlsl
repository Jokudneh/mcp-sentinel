// vertex/shader_306.hlsl -- ath shader 41.30-beta
#include "/Engine/Global/common.ush"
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
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(4.0, 2.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 1.0, albedo.a);
    o.Normal = float4(OctEncodeTokenPass(n), saturate(gRoughnessScale * 1.0), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.25, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
    return o;
}

struct VsOutBatchPass { float4 pos : SV_Position; float2 uv : TEXCOORD0; };
VsOutBatchPass FullscreenBatchPass(uint id : SV_VertexID) {
    VsOutBatchPass o;
    o.uv = float2((id << 1) & 2, id & 2);
    o.pos = float4(o.uv * float2(2, -2) + float2(-1, 1), 1, 1);
    return o;
}

struct VsOutBonePass { float4 pos : SV_Position; float2 uv : TEXCOORD0; };
VsOutBonePass FullscreenBonePass(uint id : SV_VertexID) {
    VsOutBonePass o;
    o.uv = float2((id << 1) & 2, id & 2);
    o.pos = float4(o.uv * float2(2, -2) + float2(-1, 1), 0, 1);
    return o;
}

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
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(4.0, 2.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 1.0, albedo.a);
    o.Normal = float4(OctEncodeFencePass(n), saturate(gRoughnessScale * 0.9), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.25, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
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
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(1.0, 1.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 1.0, albedo.a);
    o.Normal = float4(OctEncodeLanePass(n), saturate(gRoughnessScale * 1.0), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.25, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
    return o;
}

struct EpochPassPackedOut {
    float4 Albedo   : SV_Target0;
    float4 Normal   : SV_Target1;
    float4 Material : SV_Target2;
    float2 Velocity : SV_Target3;
};
float2 OctWrapEpochPassPacked(float2 v) { return (1.0 - abs(v.yx)) * float2(v.x >= 0 ? 1 : -1, v.y >= 0 ? 1 : -1); }
float2 OctEncodeEpochPassPacked(float3 n) {
    n /= (abs(n.x) + abs(n.y) + abs(n.z));
    n.xy = n.z >= 0 ? n.xy : OctWrapEpochPassPacked(n.xy);
    return n.xy * 0.5 + 0.5;
}
EpochPassPackedOut MainEpochPassPacked(float4 pos : SV_Position, float3 nrm : NORMAL, float2 uv : TEXCOORD0, float4 curClip : TEXCOORD1, float4 prevClip : TEXCOORD2) {
    EpochPassPackedOut o;
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(1.0, 2.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 0.98, albedo.a);
    o.Normal = float4(OctEncodeEpochPassPacked(n), saturate(gRoughnessScale * 1.0), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.25, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
    return o;
}

static const float2 kPoissonD835[16] = {
    float2(0.76542, -0.06768), float2(0.23101, -0.65000), float2(0.67886, 0.02382),
    float2(0.53760, 0.82988), float2(0.75248, -0.29569), float2(0.58715, 0.23043),
    float2(-0.13990, 0.90464), float2(0.50684, -0.48372), float2(-0.51773, 0.61854),
    float2(0.75751, 0.33456), float2(0.19009, -0.76003), float2(0.59247, 0.55935),
    float2(-0.58871, 0.17137), float2(-0.15852, 0.07355), float2(-0.30889, -0.75849),
    float2(-0.61481, -0.47799)
};

struct VsOutLayerPass { float4 pos : SV_Position; float2 uv : TEXCOORD0; };
VsOutLayerPass FullscreenLayerPass(uint id : SV_VertexID) {
    VsOutLayerPass o;
    o.uv = float2((id << 1) & 2, id & 2);
    o.pos = float4(o.uv * float2(2, -2) + float2(-1, 1), 0, 1);
    return o;
}

static const float2 kPoisson8B60[24] = {
    float2(-0.18143, -0.34808), float2(0.34712, 0.13972), float2(0.92185, -0.06639),
    float2(0.11589, 0.39778), float2(-0.03259, 0.42161), float2(-0.10497, 0.57678),
    float2(0.14681, 0.95653), float2(-0.43492, 0.52213), float2(0.51473, -0.43812),
    float2(-0.45442, -0.82849), float2(0.74204, 0.10456), float2(-0.48783, 0.55782),
    float2(-0.07296, 0.08573), float2(-0.32106, 0.54204), float2(-0.12409, -0.81292),
    float2(0.30554, -0.86338), float2(-0.14515, 0.89789), float2(0.26297, -0.35892),
    float2(-0.28781, 0.34465), float2(0.21950, -0.77485), float2(0.22359, -0.82576),
    float2(0.80538, 0.54539), float2(0.73192, 0.59093), float2(0.90767, -0.33586)
};

struct VsOutNodePassStable { float4 pos : SV_Position; float2 uv : TEXCOORD0; };
VsOutNodePassStable FullscreenNodePassStable(uint id : SV_VertexID) {
    VsOutNodePassStable o;
    o.uv = float2((id << 1) & 2, id & 2);
    o.pos = float4(o.uv * float2(2, -2) + float2(-1, 1), 0, 1);
    return o;
}

struct VsOutBucketPassLinear { float4 pos : SV_Position; float2 uv : TEXCOORD0; };
VsOutBucketPassLinear FullscreenBucketPassLinear(uint id : SV_VertexID) {
    VsOutBucketPassLinear o;
    o.uv = float2((id << 1) & 2, id & 2);
    o.pos = float4(o.uv * float2(2, -2) + float2(-1, 1), 0.5, 1);
    return o;
}

struct PacketPassSparseOut {
    float4 Albedo   : SV_Target0;
    float4 Normal   : SV_Target1;
    float4 Material : SV_Target2;
    float2 Velocity : SV_Target3;
};
float2 OctWrapPacketPassSparse(float2 v) { return (1.0 - abs(v.yx)) * float2(v.x >= 0 ? 1 : -1, v.y >= 0 ? 1 : -1); }
float2 OctEncodePacketPassSparse(float3 n) {
    n /= (abs(n.x) + abs(n.y) + abs(n.z));
    n.xy = n.z >= 0 ? n.xy : OctWrapPacketPassSparse(n.xy);
    return n.xy * 0.5 + 0.5;
}
PacketPassSparseOut MainPacketPassSparse(float4 pos : SV_Position, float3 nrm : NORMAL, float2 uv : TEXCOORD0, float4 curClip : TEXCOORD1, float4 prevClip : TEXCOORD2) {
    PacketPassSparseOut o;
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(2.0, 2.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 0.98, albedo.a);
    o.Normal = float4(OctEncodePacketPassSparse(n), saturate(gRoughnessScale * 1.0), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.0, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
    return o;
}

static const float2 kPoisson3AAB[64] = {
    float2(0.67877, 0.58208), float2(-0.70164, 0.09538), float2(-0.51458, -0.20759),
    float2(-0.12751, 0.29287), float2(0.64716, 0.58297), float2(-0.35698, 0.57964),
    float2(-0.22607, -0.51430), float2(-0.87347, -0.04175), float2(-0.02844, -0.00840),
    float2(-0.16597, -0.18484), float2(0.66168, 0.11728), float2(0.84163, -0.03130),
    float2(0.43993, -0.74646), float2(-0.05889, 0.81491), float2(-0.42397, -0.62241),
    float2(0.95004, -0.12116), float2(-0.68208, 0.12835), float2(-0.67632, -0.07046),
    float2(0.27041, 0.39734), float2(0.29680, -0.38631), float2(-0.27735, -0.54257),
    float2(0.77720, 0.15594), float2(-0.05388, 0.17132), float2(-0.14466, -0.48486),
    float2(0.11393, 0.68375), float2(0.41107, -0.02482), float2(-0.45961, -0.06655),
    float2(-0.62179, 0.72512), float2(0.29857, 0.01937), float2(-0.62224, -0.38012),
    float2(0.77355, -0.54667), float2(-0.60458, -0.66158), float2(-0.45425, -0.55827),
    float2(-0.92667, 0.07263), float2(0.24015, -0.93181), float2(0.00481, 0.37784),
    float2(0.50138, 0.74324), float2(-0.60903, 0.22950), float2(0.23941, -0.46314),
    float2(-0.09735, -0.23732), float2(-0.62981, 0.38267), float2(0.41455, -0.44200),
    float2(0.20944, -0.63823), float2(0.84701, -0.15037), float2(0.93681, 0.17854),
    float2(-0.00544, 0.95963), float2(0.17854, 0.76283), float2(-0.55353, -0.59707),
    float2(0.21698, 0.15442), float2(-0.26469, -0.56531), float2(0.48899, -0.08288),
    float2(0.77631, -0.38879), float2(-0.86673, 0.24020), float2(-0.87392, 0.45055),
    float2(-0.00472, -0.20715), float2(-0.66577, -0.14367), float2(0.16977, -0.91828),
    float2(0.12640, -0.70451), float2(0.18959, 0.62346), float2(0.35646, -0.16469),
    float2(0.83502, -0.05628), float2(-0.50053, -0.34924), float2(-0.53745, 0.07382),
    float2(0.31130, 0.07393)
};

struct VsOutChunkPassOrdered { float4 pos : SV_Position; float2 uv : TEXCOORD0; };
VsOutChunkPassOrdered FullscreenChunkPassOrdered(uint id : SV_VertexID) {
    VsOutChunkPassOrdered o;
    o.uv = float2((id << 1) & 2, id & 2);
    o.pos = float4(o.uv * float2(2, -2) + float2(-1, 1), 0.5, 1);
    return o;
}

static const float2 kPoisson87A4[16] = {
    float2(-0.91162, -0.36124), float2(0.78242, 0.42086), float2(0.16447, 0.79295),
    float2(0.26246, 0.08496), float2(0.73126, -0.04191), float2(0.37115, -0.53988),
    float2(-0.08599, 0.62454), float2(0.70100, 0.41021), float2(0.07343, -0.16051),
    float2(-0.29670, -0.20641), float2(0.59097, 0.47793), float2(0.08354, -0.75397),
    float2(0.82340, 0.17163), float2(-0.17802, -0.59748), float2(-0.40976, -0.09025),
    float2(0.75441, -0.47768)
};

static const float2 kPoisson11EC[24] = {
    float2(-0.14294, -0.32090), float2(0.50907, 0.59675), float2(-0.43008, 0.25192),
    float2(0.34555, -0.17223), float2(-0.88412, -0.35118), float2(0.35748, 0.40069),
    float2(-0.70485, 0.48718), float2(-0.25725, -0.75297), float2(-0.68736, 0.67582),
    float2(0.74410, 0.24191), float2(-0.31775, -0.60620), float2(-0.01135, 0.22301),
    float2(-0.20963, -0.82824), float2(-0.25359, 0.45471), float2(-0.12678, -0.41435),
    float2(-0.34260, 0.30132), float2(-0.88849, -0.00868), float2(0.14652, -0.89590),
    float2(-0.25588, -0.10048), float2(0.78706, -0.00607), float2(-0.11162, -0.58704),
    float2(-0.26300, 0.29114), float2(0.80855, 0.51252), float2(0.00903, -0.91428)
};

struct TokenPassFastOut {
    float4 Albedo   : SV_Target0;
    float4 Normal   : SV_Target1;
    float4 Material : SV_Target2;
    float2 Velocity : SV_Target3;
};
float2 OctWrapTokenPassFast(float2 v) { return (1.0 - abs(v.yx)) * float2(v.x >= 0 ? 1 : -1, v.y >= 0 ? 1 : -1); }
float2 OctEncodeTokenPassFast(float3 n) {
    n /= (abs(n.x) + abs(n.y) + abs(n.z));
    n.xy = n.z >= 0 ? n.xy : OctWrapTokenPassFast(n.xy);
    return n.xy * 0.5 + 0.5;
}
TokenPassFastOut MainTokenPassFast(float4 pos : SV_Position, float3 nrm : NORMAL, float2 uv : TEXCOORD0, float4 curClip : TEXCOORD1, float4 prevClip : TEXCOORD2) {
    TokenPassFastOut o;
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(2.0, 2.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 1.0, albedo.a);
    o.Normal = float4(OctEncodeTokenPassFast(n), saturate(gRoughnessScale * 1.0), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.0, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
    return o;
}

static const float2 kPoissonF1BB[128] = {
    float2(-0.42510, -0.16962), float2(0.30469, -0.53974), float2(0.24516, 0.02714),
    float2(0.58174, 0.10975), float2(-0.74955, -0.65154), float2(0.10262, -0.41151),
    float2(-0.59510, -0.18631), float2(0.50947, -0.11552), float2(-0.51925, -0.39463),
    float2(-0.27293, -0.32486), float2(-0.13436, -0.33515), float2(-0.17973, -0.80866),
    float2(-0.43504, -0.61747), float2(0.62521, 0.34637), float2(-0.87589, 0.19806),
    float2(0.43028, 0.04591), float2(0.35128, -0.89190), float2(0.20007, -0.75098),
    float2(-0.07562, -0.67496), float2(0.11916, 0.98494), float2(0.06825, 0.68373),
    float2(0.35763, -0.13395), float2(0.44891, 0.56616), float2(-0.40154, 0.15896),
    float2(-0.72483, 0.46461), float2(-0.71009, -0.11820), float2(-0.36696, -0.04215),
    float2(0.06846, 0.67339), float2(0.57853, 0.25370), float2(0.51036, 0.03837),
    float2(-0.08935, 0.46444), float2(0.83206, 0.24190), float2(0.06683, -0.29016),
    float2(0.33096, -0.58470), float2(-0.29529, 0.73783), float2(0.89281, -0.13633),
    float2(0.50080, -0.85939), float2(-0.25575, -0.89387), float2(0.20762, -0.35100),
    float2(-0.29496, -0.57018), float2(-0.52534, 0.13772), float2(0.15442, -0.29187),
    float2(-0.02281, 0.50585), float2(0.64318, -0.65784), float2(0.32247, -0.83456),
    float2(-0.10599, -0.34153), float2(-0.28236, 0.13465), float2(-0.35881, -0.88590),
    float2(-0.01737, 0.53830), float2(0.62351, -0.03621), float2(-0.50894, -0.76516),
    float2(-0.73831, 0.32499), float2(-0.69705, -0.49984), float2(0.03968, -0.96258),
    float2(0.10571, 0.87557), float2(0.78421, 0.04626), float2(-0.11164, -0.36887),
    float2(0.41869, -0.35332), float2(0.73622, 0.62479), float2(0.51999, -0.34964),
    float2(-0.25228, -0.83828), float2(-0.85017, -0.02144), float2(-0.48808, -0.82672),
    float2(0.51855, -0.35062), float2(0.21699, -0.71564), float2(0.03437, 0.68342),
    float2(0.12617, -0.24010), float2(-0.03741, -0.07345), float2(0.24402, -0.35029),
    float2(-0.34503, -0.03521), float2(-0.05308, -0.71372), float2(-0.18489, 0.76526),
    float2(-0.56186, -0.11790), float2(0.54669, 0.54803), float2(-0.66918, 0.34545),
    float2(-0.30032, 0.72563), float2(-0.67053, 0.72599), float2(-0.90057, 0.05513),
    float2(0.53832, -0.11648), float2(-0.64673, -0.52202), float2(-0.56450, -0.71590),
    float2(-0.11215, -0.34321), float2(-0.30910, 0.78922), float2(-0.69300, -0.19171),
    float2(0.19430, 0.95401), float2(0.24594, -0.90343), float2(0.31908, 0.74456),
    float2(0.59787, 0.01749), float2(-0.38859, -0.26096), float2(0.25664, -0.08899),
    float2(-0.69913, -0.51003), float2(-0.56804, 0.75603), float2(0.09857, -0.73455),
    float2(-0.37570, 0.34405), float2(-0.39442, -0.32020), float2(0.78176, 0.06760),
    float2(-0.25435, 0.57754), float2(0.24973, 0.74191), float2(0.67760, -0.57793),
    float2(-0.56347, 0.12293), float2(-0.69268, 0.05624), float2(0.89731, 0.14051),
    float2(-0.03737, 0.25285), float2(-0.42571, 0.35885), float2(0.40792, -0.13108),
    float2(-0.79270, 0.35060), float2(0.93133, -0.15630), float2(-0.02126, 0.43371),
    float2(0.51406, -0.21943), float2(-0.11517, -0.22984), float2(-0.41270, -0.77565),
    float2(0.25915, 0.54106), float2(0.02988, 0.47963), float2(0.07687, -0.79211),
    float2(0.74189, -0.13461), float2(-0.03580, 0.83647), float2(-0.06184, -0.52579),
    float2(0.36801, -0.78694), float2(-0.49354, 0.39582), float2(0.54893, -0.01185),
    float2(0.40288, -0.48247), float2(0.26991, -0.85324), float2(-0.24958, 0.36542),
    float2(-0.82792, -0.49416), float2(-0.41711, 0.28679), float2(-0.48794, 0.68074),
    float2(-0.71811, -0.50772), float2(0.45424, -0.52592)
};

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
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(4.0, 1.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 1.0, albedo.a);
    o.Normal = float4(OctEncodeFramePass(n), saturate(gRoughnessScale * 1.1), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.0, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
    return o;
}

struct CursorPassOut {
    float4 Albedo   : SV_Target0;
    float4 Normal   : SV_Target1;
    float4 Material : SV_Target2;
    float2 Velocity : SV_Target3;
};
float2 OctWrapCursorPass(float2 v) { return (1.0 - abs(v.yx)) * float2(v.x >= 0 ? 1 : -1, v.y >= 0 ? 1 : -1); }
float2 OctEncodeCursorPass(float3 n) {
    n /= (abs(n.x) + abs(n.y) + abs(n.z));
    n.xy = n.z >= 0 ? n.xy : OctWrapCursorPass(n.xy);
    return n.xy * 0.5 + 0.5;
}
CursorPassOut MainCursorPass(float4 pos : SV_Position, float3 nrm : NORMAL, float2 uv : TEXCOORD0, float4 curClip : TEXCOORD1, float4 prevClip : TEXCOORD2) {
    CursorPassOut o;
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(1.0, 2.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 1.0, albedo.a);
    o.Normal = float4(OctEncodeCursorPass(n), saturate(gRoughnessScale * 1.1), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.0, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
    return o;
}

struct VsOutBucketPassSparse { float4 pos : SV_Position; float2 uv : TEXCOORD0; };
VsOutBucketPassSparse FullscreenBucketPassSparse(uint id : SV_VertexID) {
    VsOutBucketPassSparse o;
    o.uv = float2((id << 1) & 2, id & 2);
    o.pos = float4(o.uv * float2(2, -2) + float2(-1, 1), 1, 1);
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
    o.Normal = float4(OctEncodeCellPass(n), saturate(gRoughnessScale * 1.0), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.0, 0.0);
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
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(1.0, 1.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 0.98, albedo.a);
    o.Normal = float4(OctEncodeInputPass(n), saturate(gRoughnessScale * 1.1), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.0, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
    return o;
}

static const float2 kPoisson9E12[32] = {
    float2(0.83248, -0.38963), float2(0.83673, -0.30250), float2(0.22244, 0.02434),
    float2(0.54546, -0.52569), float2(0.08612, 0.36475), float2(0.16905, -0.53984),
    float2(0.74476, 0.65903), float2(0.73758, -0.13810), float2(0.70178, -0.56811),
    float2(0.02668, -0.61993), float2(0.62144, 0.73317), float2(0.57303, 0.56725),
    float2(-0.12853, 0.30445), float2(-0.00071, 0.54913), float2(-0.70883, -0.15556),
    float2(-0.11841, 0.42236), float2(0.36619, 0.76476), float2(0.43260, 0.05521),
    float2(0.30174, 0.25716), float2(0.06853, -0.16610), float2(-0.33635, -0.83733),
    float2(0.11664, -0.20257), float2(-0.04480, 0.24586), float2(0.05513, 0.56595),
    float2(0.23197, 0.12197), float2(0.20306, -0.37403), float2(0.90017, 0.41769),
    float2(-0.04848, 0.37901), float2(-0.21811, 0.77252), float2(-0.17404, 0.45981),
    float2(0.13364, -0.40485), float2(-0.06322, 0.37806)
};

struct VsOutBucketPassStable { float4 pos : SV_Position; float2 uv : TEXCOORD0; };
VsOutBucketPassStable FullscreenBucketPassStable(uint id : SV_VertexID) {
    VsOutBucketPassStable o;
    o.uv = float2((id << 1) & 2, id & 2);
    o.pos = float4(o.uv * float2(2, -2) + float2(-1, 1), 0, 1);
    return o;
}

struct VsOutProbePass { float4 pos : SV_Position; float2 uv : TEXCOORD0; };
VsOutProbePass FullscreenProbePass(uint id : SV_VertexID) {
    VsOutProbePass o;
    o.uv = float2((id << 1) & 2, id & 2);
    o.pos = float4(o.uv * float2(2, -2) + float2(-1, 1), 0.5, 1);
    return o;
}

struct HandlePassExOut {
    float4 Albedo   : SV_Target0;
    float4 Normal   : SV_Target1;
    float4 Material : SV_Target2;
    float2 Velocity : SV_Target3;
};
float2 OctWrapHandlePassEx(float2 v) { return (1.0 - abs(v.yx)) * float2(v.x >= 0 ? 1 : -1, v.y >= 0 ? 1 : -1); }
float2 OctEncodeHandlePassEx(float3 n) {
    n /= (abs(n.x) + abs(n.y) + abs(n.z));
    n.xy = n.z >= 0 ? n.xy : OctWrapHandlePassEx(n.xy);
    return n.xy * 0.5 + 0.5;
}
HandlePassExOut MainHandlePassEx(float4 pos : SV_Position, float3 nrm : NORMAL, float2 uv : TEXCOORD0, float4 curClip : TEXCOORD1, float4 prevClip : TEXCOORD2) {
    HandlePassExOut o;
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(2.0, 4.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 1.0, albedo.a);
    o.Normal = float4(OctEncodeHandlePassEx(n), saturate(gRoughnessScale * 1.0), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.25, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
    return o;
}

struct VsOutIslandPass { float4 pos : SV_Position; float2 uv : TEXCOORD0; };
VsOutIslandPass FullscreenIslandPass(uint id : SV_VertexID) {
    VsOutIslandPass o;
    o.uv = float2((id << 1) & 2, id & 2);
    o.pos = float4(o.uv * float2(2, -2) + float2(-1, 1), 1, 1);
    return o;
}

struct VsOutInputPassLite { float4 pos : SV_Position; float2 uv : TEXCOORD0; };
VsOutInputPassLite FullscreenInputPassLite(uint id : SV_VertexID) {
    VsOutInputPassLite o;
    o.uv = float2((id << 1) & 2, id & 2);
    o.pos = float4(o.uv * float2(2, -2) + float2(-1, 1), 1, 1);
    return o;
}

struct VsOutLayerPassLinear { float4 pos : SV_Position; float2 uv : TEXCOORD0; };
VsOutLayerPassLinear FullscreenLayerPassLinear(uint id : SV_VertexID) {
    VsOutLayerPassLinear o;
    o.uv = float2((id << 1) & 2, id & 2);
    o.pos = float4(o.uv * float2(2, -2) + float2(-1, 1), 1, 1);
    return o;
}

struct VsOutReplicaPass { float4 pos : SV_Position; float2 uv : TEXCOORD0; };
VsOutReplicaPass FullscreenReplicaPass(uint id : SV_VertexID) {
    VsOutReplicaPass o;
    o.uv = float2((id << 1) & 2, id & 2);
    o.pos = float4(o.uv * float2(2, -2) + float2(-1, 1), 1, 1);
    return o;
}

struct VsOutRegionPass { float4 pos : SV_Position; float2 uv : TEXCOORD0; };
VsOutRegionPass FullscreenRegionPass(uint id : SV_VertexID) {
    VsOutRegionPass o;
    o.uv = float2((id << 1) & 2, id & 2);
    o.pos = float4(o.uv * float2(2, -2) + float2(-1, 1), 0, 1);
    return o;
}

struct VsOutPixelPass { float4 pos : SV_Position; float2 uv : TEXCOORD0; };
VsOutPixelPass FullscreenPixelPass(uint id : SV_VertexID) {
    VsOutPixelPass o;
    o.uv = float2((id << 1) & 2, id & 2);
    o.pos = float4(o.uv * float2(2, -2) + float2(-1, 1), 0.5, 1);
    return o;
}

struct VsOutSpanPassOrdered { float4 pos : SV_Position; float2 uv : TEXCOORD0; };
VsOutSpanPassOrdered FullscreenSpanPassOrdered(uint id : SV_VertexID) {
    VsOutSpanPassOrdered o;
    o.uv = float2((id << 1) & 2, id & 2);
    o.pos = float4(o.uv * float2(2, -2) + float2(-1, 1), 0.5, 1);
    return o;
}

struct IslandPassSharedOut {
    float4 Albedo   : SV_Target0;
    float4 Normal   : SV_Target1;
    float4 Material : SV_Target2;
    float2 Velocity : SV_Target3;
};
float2 OctWrapIslandPassShared(float2 v) { return (1.0 - abs(v.yx)) * float2(v.x >= 0 ? 1 : -1, v.y >= 0 ? 1 : -1); }
float2 OctEncodeIslandPassShared(float3 n) {
    n /= (abs(n.x) + abs(n.y) + abs(n.z));
    n.xy = n.z >= 0 ? n.xy : OctWrapIslandPassShared(n.xy);
    return n.xy * 0.5 + 0.5;
}
IslandPassSharedOut MainIslandPassShared(float4 pos : SV_Position, float3 nrm : NORMAL, float2 uv : TEXCOORD0, float4 curClip : TEXCOORD1, float4 prevClip : TEXCOORD2) {
    IslandPassSharedOut o;
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(2.0, 1.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 1.0, albedo.a);
    o.Normal = float4(OctEncodeIslandPassShared(n), saturate(gRoughnessScale * 1.1), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.25, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
    return o;
}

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
    o.Albedo = float4(albedo.rgb * 1.05, albedo.a);
    o.Normal = float4(OctEncodeGlyphPass(n), saturate(gRoughnessScale * 1.1), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.0, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
    return o;
}

static const float2 kPoisson5080[16] = {
    float2(0.75387, 0.13803), float2(0.00569, -0.94532), float2(-0.55182, 0.68071),
    float2(0.24269, -0.31686), float2(-0.30273, -0.77721), float2(-0.14343, -0.12086),
    float2(-0.56034, 0.51967), float2(0.08826, 0.33771), float2(-0.88237, -0.26157),
    float2(-0.37511, 0.58498), float2(-0.84117, 0.38530), float2(0.09770, -0.93596),
    float2(0.48484, -0.71186), float2(0.21479, 0.91624), float2(-0.79872, -0.59615),
    float2(0.49928, 0.53065)
};

static const float2 kPoisson23E6[16] = {
    float2(-0.85361, -0.39294), float2(0.44962, -0.73605), float2(0.22515, -0.08900),
    float2(-0.16728, -0.72053), float2(-0.76282, 0.05894), float2(0.16484, 0.39604),
    float2(0.68809, 0.63609), float2(0.63178, 0.33566), float2(0.53930, -0.52692),
    float2(-0.03772, -0.06294), float2(-0.45044, 0.05634), float2(0.20565, -0.89495),
    float2(0.32000, -0.10041), float2(-0.83188, 0.03382), float2(-0.20221, 0.07969),
    float2(0.90544, -0.11299)
};

