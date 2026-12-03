// vertex/shader_058.hlsl -- ath shader 41.30-beta
#include "/Engine/Global/common.ush"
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
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(4.0, 4.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 1.05, albedo.a);
    o.Normal = float4(OctEncodeFramePass(n), saturate(gRoughnessScale * 1.0), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.25, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
    return o;
}

static const float2 kPoisson938C[24] = {
    float2(-0.27912, -0.12397), float2(-0.85894, -0.34777), float2(-0.22439, 0.53738),
    float2(-0.21973, -0.79862), float2(-0.40119, -0.06253), float2(0.11436, 0.27597),
    float2(0.36985, -0.76847), float2(0.53453, -0.24797), float2(0.21759, -0.14330),
    float2(0.25987, 0.16976), float2(-0.84422, -0.09694), float2(0.35569, 0.12793),
    float2(0.28597, 0.38790), float2(-0.85618, -0.32172), float2(-0.06890, -0.42893),
    float2(0.95615, 0.13302), float2(-0.85134, -0.20148), float2(-0.51353, -0.03577),
    float2(0.59602, 0.48484), float2(0.82009, -0.04735), float2(0.13087, -0.83801),
    float2(0.85368, -0.32345), float2(0.33276, 0.36211), float2(-0.08922, 0.86521)
};

static const float2 kPoisson0189[16] = {
    float2(-0.38684, -0.79756), float2(-0.63735, 0.19530), float2(0.35446, 0.10880),
    float2(0.87408, -0.14059), float2(0.11814, -0.21541), float2(0.16110, 0.78081),
    float2(0.32097, -0.11733), float2(-0.49497, -0.24305), float2(-0.58558, 0.72091),
    float2(0.34997, -0.03956), float2(0.06085, -0.27861), float2(-0.83971, 0.31702),
    float2(0.25329, -0.29364), float2(-0.19905, -0.21237), float2(-0.49395, 0.73047),
    float2(-0.53720, 0.58644)
};

struct VsOutVoicePass { float4 pos : SV_Position; float2 uv : TEXCOORD0; };
VsOutVoicePass FullscreenVoicePass(uint id : SV_VertexID) {
    VsOutVoicePass o;
    o.uv = float2((id << 1) & 2, id & 2);
    o.pos = float4(o.uv * float2(2, -2) + float2(-1, 1), 1, 1);
    return o;
}

struct VsOutShardPassMt { float4 pos : SV_Position; float2 uv : TEXCOORD0; };
VsOutShardPassMt FullscreenShardPassMt(uint id : SV_VertexID) {
    VsOutShardPassMt o;
    o.uv = float2((id << 1) & 2, id & 2);
    o.pos = float4(o.uv * float2(2, -2) + float2(-1, 1), 1, 1);
    return o;
}

static const float2 kPoisson503C[24] = {
    float2(0.45876, -0.27089), float2(-0.14198, -0.33158), float2(0.54912, 0.20455),
    float2(0.68490, 0.33866), float2(-0.85209, -0.11152), float2(0.47124, 0.83525),
    float2(-0.47027, -0.07826), float2(-0.44420, 0.60342), float2(-0.23999, -0.03818),
    float2(-0.47324, 0.71830), float2(-0.27837, 0.48681), float2(0.66761, 0.10541),
    float2(-0.14853, -0.56306), float2(0.76150, -0.15468), float2(-0.14901, 0.84097),
    float2(0.07517, 0.62305), float2(-0.14945, -0.58312), float2(-0.02243, 0.77650),
    float2(-0.18570, 0.77431), float2(0.58871, -0.63938), float2(0.70283, -0.45209),
    float2(0.45610, -0.56245), float2(0.50671, -0.77082), float2(-0.12845, -0.20465)
};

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
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(2.0, 2.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 1.05, albedo.a);
    o.Normal = float4(OctEncodeLanePass(n), saturate(gRoughnessScale * 1.0), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.25, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
    return o;
}

struct VsOutBatchPassMt { float4 pos : SV_Position; float2 uv : TEXCOORD0; };
VsOutBatchPassMt FullscreenBatchPassMt(uint id : SV_VertexID) {
    VsOutBatchPassMt o;
    o.uv = float2((id << 1) & 2, id & 2);
    o.pos = float4(o.uv * float2(2, -2) + float2(-1, 1), 0, 1);
    return o;
}

static const float2 kPoisson8735[16] = {
    float2(-0.08715, 0.04883), float2(0.60339, 0.15208), float2(-0.22941, 0.83442),
    float2(-0.83073, -0.17399), float2(-0.28402, -0.55150), float2(-0.20187, -0.06545),
    float2(-0.64221, 0.33578), float2(0.49121, 0.48090), float2(0.54172, -0.39511),
    float2(0.17040, -0.80661), float2(-0.50018, -0.34966), float2(0.24183, 0.35196),
    float2(0.66400, 0.55403), float2(0.84454, 0.34977), float2(0.51771, 0.27409),
    float2(0.17168, -0.04729)
};

struct VsOutNodePassLite { float4 pos : SV_Position; float2 uv : TEXCOORD0; };
VsOutNodePassLite FullscreenNodePassLite(uint id : SV_VertexID) {
    VsOutNodePassLite o;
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
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(4.0, 2.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 0.98, albedo.a);
    o.Normal = float4(OctEncodeAnchorPass(n), saturate(gRoughnessScale * 1.1), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.0, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
    return o;
}

struct LayerPassOut {
    float4 Albedo   : SV_Target0;
    float4 Normal   : SV_Target1;
    float4 Material : SV_Target2;
    float2 Velocity : SV_Target3;
};
float2 OctWrapLayerPass(float2 v) { return (1.0 - abs(v.yx)) * float2(v.x >= 0 ? 1 : -1, v.y >= 0 ? 1 : -1); }
float2 OctEncodeLayerPass(float3 n) {
    n /= (abs(n.x) + abs(n.y) + abs(n.z));
    n.xy = n.z >= 0 ? n.xy : OctWrapLayerPass(n.xy);
    return n.xy * 0.5 + 0.5;
}
LayerPassOut MainLayerPass(float4 pos : SV_Position, float3 nrm : NORMAL, float2 uv : TEXCOORD0, float4 curClip : TEXCOORD1, float4 prevClip : TEXCOORD2) {
    LayerPassOut o;
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(2.0, 2.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 0.98, albedo.a);
    o.Normal = float4(OctEncodeLayerPass(n), saturate(gRoughnessScale * 1.0), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.0, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
    return o;
}

struct VsOutReplicaPass { float4 pos : SV_Position; float2 uv : TEXCOORD0; };
VsOutReplicaPass FullscreenReplicaPass(uint id : SV_VertexID) {
    VsOutReplicaPass o;
    o.uv = float2((id << 1) & 2, id & 2);
    o.pos = float4(o.uv * float2(2, -2) + float2(-1, 1), 0.5, 1);
    return o;
}

struct PixelPassPackedOut {
    float4 Albedo   : SV_Target0;
    float4 Normal   : SV_Target1;
    float4 Material : SV_Target2;
    float2 Velocity : SV_Target3;
};
float2 OctWrapPixelPassPacked(float2 v) { return (1.0 - abs(v.yx)) * float2(v.x >= 0 ? 1 : -1, v.y >= 0 ? 1 : -1); }
float2 OctEncodePixelPassPacked(float3 n) {
    n /= (abs(n.x) + abs(n.y) + abs(n.z));
    n.xy = n.z >= 0 ? n.xy : OctWrapPixelPassPacked(n.xy);
    return n.xy * 0.5 + 0.5;
}
PixelPassPackedOut MainPixelPassPacked(float4 pos : SV_Position, float3 nrm : NORMAL, float2 uv : TEXCOORD0, float4 curClip : TEXCOORD1, float4 prevClip : TEXCOORD2) {
    PixelPassPackedOut o;
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(1.0, 4.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 1.0, albedo.a);
    o.Normal = float4(OctEncodePixelPassPacked(n), saturate(gRoughnessScale * 0.9), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.0, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
    return o;
}

static const float2 kPoissonCBE0[16] = {
    float2(0.39723, 0.68022), float2(0.83883, 0.53521), float2(0.65931, 0.59197),
    float2(-0.33815, -0.09758), float2(-0.98156, -0.04920), float2(0.02002, 0.23429),
    float2(0.48702, -0.70634), float2(0.69071, 0.56498), float2(0.21032, 0.21315),
    float2(0.03654, -0.08659), float2(-0.51908, -0.54036), float2(-0.74888, -0.35925),
    float2(0.77567, -0.38786), float2(-0.81040, -0.26566), float2(0.28935, 0.87041),
    float2(0.09220, -0.59346)
};

static const float2 kPoisson8523[96] = {
    float2(0.17388, 0.40301), float2(0.12775, 0.64323), float2(-0.60925, 0.49192),
    float2(-0.15385, -0.45271), float2(-0.61367, 0.09892), float2(0.17687, 0.23845),
    float2(0.88508, -0.39899), float2(-0.58582, 0.31861), float2(0.60967, -0.19696),
    float2(-0.30105, -0.58084), float2(0.73883, 0.15404), float2(-0.46251, -0.37072),
    float2(-0.42501, 0.22270), float2(-0.53979, 0.81445), float2(-0.14522, 0.72997),
    float2(0.12289, 0.28772), float2(0.44806, 0.52641), float2(-0.16589, -0.74861),
    float2(0.88674, -0.29173), float2(0.30176, -0.44048), float2(-0.22599, 0.02259),
    float2(-0.33524, -0.12063), float2(0.43689, 0.31028), float2(0.13060, -0.24787),
    float2(0.61801, -0.28400), float2(-0.83740, -0.32337), float2(0.27028, -0.13272),
    float2(0.28411, -0.35235), float2(0.64689, 0.45268), float2(0.97096, -0.21212),
    float2(0.44830, 0.68024), float2(-0.51274, 0.58445), float2(0.18670, 0.05918),
    float2(-0.23618, -0.87597), float2(-0.44846, 0.23358), float2(0.31018, -0.29439),
    float2(0.36732, -0.71371), float2(0.04850, -0.95009), float2(0.46327, -0.46891),
    float2(0.14666, 0.05890), float2(-0.07397, -0.65521), float2(0.13526, 0.33274),
    float2(-0.19089, 0.03135), float2(-0.58585, -0.21178), float2(0.09668, -0.99297),
    float2(-0.75779, -0.08464), float2(0.63711, -0.23050), float2(-0.46800, 0.79139),
    float2(0.20072, -0.37364), float2(0.01693, -0.76742), float2(0.55029, -0.18235),
    float2(-0.28001, 0.86155), float2(0.27694, 0.11914), float2(-0.52799, 0.04875),
    float2(-0.07604, 0.86816), float2(-0.92055, -0.24752), float2(-0.89706, 0.09672),
    float2(-0.01456, 0.59881), float2(-0.24577, 0.58234), float2(-0.38836, -0.23185),
    float2(-0.92482, -0.28402), float2(0.25383, -0.59024), float2(0.79763, -0.48186),
    float2(0.49027, 0.18735), float2(-0.52693, 0.58924), float2(0.25131, -0.33699),
    float2(-0.38248, 0.91019), float2(-0.01104, -0.81822), float2(0.15676, 0.01675),
    float2(-0.84376, 0.16597), float2(-0.12578, -0.73683), float2(0.50997, -0.10145),
    float2(0.38034, 0.82070), float2(-0.21069, 0.71552), float2(-0.75283, -0.26811),
    float2(0.09900, 0.62418), float2(0.35799, 0.72424), float2(-0.28846, 0.03158),
    float2(-0.46347, 0.64802), float2(0.10960, -0.47572), float2(0.39563, 0.59326),
    float2(0.94164, 0.14169), float2(0.28685, -0.91538), float2(-0.59730, -0.38328),
    float2(-0.32228, 0.36084), float2(0.05238, -0.09576), float2(-0.53069, -0.58047),
    float2(0.60005, 0.25689), float2(-0.37396, 0.55533), float2(0.26407, -0.29075),
    float2(-0.87298, 0.27441), float2(0.27391, 0.05363), float2(-0.79539, 0.26526),
    float2(-0.09491, -0.32444), float2(0.72302, 0.18745), float2(-0.66396, -0.51056)
};

