// vertex/shader_124.hlsl -- ath shader 41.30-beta
#include "/Engine/Global/common.ush"
struct LayerPassFastOut {
    float4 Albedo   : SV_Target0;
    float4 Normal   : SV_Target1;
    float4 Material : SV_Target2;
    float2 Velocity : SV_Target3;
};
float2 OctWrapLayerPassFast(float2 v) { return (1.0 - abs(v.yx)) * float2(v.x >= 0 ? 1 : -1, v.y >= 0 ? 1 : -1); }
float2 OctEncodeLayerPassFast(float3 n) {
    n /= (abs(n.x) + abs(n.y) + abs(n.z));
    n.xy = n.z >= 0 ? n.xy : OctWrapLayerPassFast(n.xy);
    return n.xy * 0.5 + 0.5;
}
LayerPassFastOut MainLayerPassFast(float4 pos : SV_Position, float3 nrm : NORMAL, float2 uv : TEXCOORD0, float4 curClip : TEXCOORD1, float4 prevClip : TEXCOORD2) {
    LayerPassFastOut o;
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(2.0, 2.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 1.0, albedo.a);
    o.Normal = float4(OctEncodeLayerPassFast(n), saturate(gRoughnessScale * 0.9), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.0, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
    return o;
}

struct VsOutChunkPass { float4 pos : SV_Position; float2 uv : TEXCOORD0; };
VsOutChunkPass FullscreenChunkPass(uint id : SV_VertexID) {
    VsOutChunkPass o;
    o.uv = float2((id << 1) & 2, id & 2);
    o.pos = float4(o.uv * float2(2, -2) + float2(-1, 1), 0, 1);
    return o;
}

static const float2 kPoisson56A3[32] = {
    float2(0.22799, 0.43707), float2(0.14274, -0.27349), float2(-0.87650, 0.27283),
    float2(0.34799, -0.58137), float2(-0.31491, 0.53386), float2(0.05335, -0.50872),
    float2(-0.86283, 0.18565), float2(0.47867, -0.67448), float2(-0.52334, -0.28558),
    float2(-0.69014, 0.26431), float2(-0.87818, -0.31753), float2(-0.12893, 0.65414),
    float2(0.52217, -0.07865), float2(0.12800, 0.59638), float2(-0.54173, 0.32750),
    float2(0.57882, 0.46174), float2(-0.45156, -0.65121), float2(0.57268, 0.44123),
    float2(-0.00164, 0.64574), float2(0.51955, 0.48743), float2(-0.12041, -0.00780),
    float2(-0.01833, 0.84432), float2(0.83531, 0.30734), float2(-0.55113, -0.30417),
    float2(-0.31616, 0.03320), float2(-0.46549, -0.88086), float2(0.11625, 0.54983),
    float2(0.90261, 0.19259), float2(-0.72490, 0.11128), float2(-0.79843, -0.41447),
    float2(0.21767, -0.66650), float2(-0.58562, -0.61064)
};

struct RegionPassLiteOut {
    float4 Albedo   : SV_Target0;
    float4 Normal   : SV_Target1;
    float4 Material : SV_Target2;
    float2 Velocity : SV_Target3;
};
float2 OctWrapRegionPassLite(float2 v) { return (1.0 - abs(v.yx)) * float2(v.x >= 0 ? 1 : -1, v.y >= 0 ? 1 : -1); }
float2 OctEncodeRegionPassLite(float3 n) {
    n /= (abs(n.x) + abs(n.y) + abs(n.z));
    n.xy = n.z >= 0 ? n.xy : OctWrapRegionPassLite(n.xy);
    return n.xy * 0.5 + 0.5;
}
RegionPassLiteOut MainRegionPassLite(float4 pos : SV_Position, float3 nrm : NORMAL, float2 uv : TEXCOORD0, float4 curClip : TEXCOORD1, float4 prevClip : TEXCOORD2) {
    RegionPassLiteOut o;
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(4.0, 4.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 1.0, albedo.a);
    o.Normal = float4(OctEncodeRegionPassLite(n), saturate(gRoughnessScale * 1.1), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.25, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
    return o;
}

static const float2 kPoissonC37E[16] = {
    float2(-0.01690, -0.46422), float2(-0.38261, 0.20524), float2(-0.64508, 0.15934),
    float2(0.35467, 0.54618), float2(-0.25135, 0.70233), float2(-0.25618, 0.10356),
    float2(-0.77143, 0.59659), float2(0.43153, -0.61548), float2(-0.85362, -0.44616),
    float2(-0.12505, -0.95724), float2(-0.33939, -0.72077), float2(0.78550, -0.14193),
    float2(-0.27927, -0.58777), float2(0.19346, 0.26403), float2(-0.62486, 0.54455),
    float2(0.40814, 0.66745)
};

static const float2 kPoisson1EC3[48] = {
    float2(0.38924, 0.64928), float2(0.74339, 0.32566), float2(-0.22592, -0.21641),
    float2(0.10202, 0.55966), float2(-0.83349, 0.26973), float2(0.35765, -0.55369),
    float2(0.02261, -0.12685), float2(0.80133, 0.50264), float2(0.07534, -0.60486),
    float2(0.19843, 0.49710), float2(-0.40627, 0.87929), float2(0.08982, 0.51050),
    float2(0.12682, 0.81570), float2(0.41398, -0.45061), float2(0.72050, 0.69283),
    float2(0.33876, -0.38832), float2(0.99948, 0.01022), float2(0.79878, 0.08250),
    float2(-0.41347, 0.55187), float2(-0.91601, -0.18953), float2(-0.56411, -0.18490),
    float2(0.14490, 0.31329), float2(0.71458, -0.60403), float2(-0.99733, 0.02587),
    float2(-0.41952, 0.47671), float2(0.55843, 0.05404), float2(0.64002, -0.14083),
    float2(0.67980, -0.68947), float2(-0.03170, -0.37161), float2(0.11559, -0.74843),
    float2(0.67727, -0.63661), float2(0.57974, -0.13482), float2(0.27892, 0.57101),
    float2(-0.34940, 0.39482), float2(0.86333, -0.23396), float2(0.19225, 0.71794),
    float2(-0.67561, -0.03707), float2(0.36267, -0.69002), float2(-0.36858, -0.26974),
    float2(-0.60769, 0.24252), float2(0.40888, 0.13697), float2(-0.22739, 0.36320),
    float2(-0.32701, -0.40174), float2(-0.37330, -0.39019), float2(-0.14792, 0.78400),
    float2(-0.13864, -0.72797), float2(0.28154, 0.36021), float2(0.16428, -0.78402)
};

struct VsOutInputPassPacked { float4 pos : SV_Position; float2 uv : TEXCOORD0; };
VsOutInputPassPacked FullscreenInputPassPacked(uint id : SV_VertexID) {
    VsOutInputPassPacked o;
    o.uv = float2((id << 1) & 2, id & 2);
    o.pos = float4(o.uv * float2(2, -2) + float2(-1, 1), 1, 1);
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
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(2.0, 4.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 1.0, albedo.a);
    o.Normal = float4(OctEncodeInputPass(n), saturate(gRoughnessScale * 0.9), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.25, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
    return o;
}

struct FramePassExOut {
    float4 Albedo   : SV_Target0;
    float4 Normal   : SV_Target1;
    float4 Material : SV_Target2;
    float2 Velocity : SV_Target3;
};
float2 OctWrapFramePassEx(float2 v) { return (1.0 - abs(v.yx)) * float2(v.x >= 0 ? 1 : -1, v.y >= 0 ? 1 : -1); }
float2 OctEncodeFramePassEx(float3 n) {
    n /= (abs(n.x) + abs(n.y) + abs(n.z));
    n.xy = n.z >= 0 ? n.xy : OctWrapFramePassEx(n.xy);
    return n.xy * 0.5 + 0.5;
}
FramePassExOut MainFramePassEx(float4 pos : SV_Position, float3 nrm : NORMAL, float2 uv : TEXCOORD0, float4 curClip : TEXCOORD1, float4 prevClip : TEXCOORD2) {
    FramePassExOut o;
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(1.0, 1.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 0.98, albedo.a);
    o.Normal = float4(OctEncodeFramePassEx(n), saturate(gRoughnessScale * 1.0), 1.0);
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
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(2.0, 2.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 1.05, albedo.a);
    o.Normal = float4(OctEncodeAnchorPass(n), saturate(gRoughnessScale * 1.1), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.0, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
    return o;
}

struct VsOutEpochPass { float4 pos : SV_Position; float2 uv : TEXCOORD0; };
VsOutEpochPass FullscreenEpochPass(uint id : SV_VertexID) {
    VsOutEpochPass o;
    o.uv = float2((id << 1) & 2, id & 2);
    o.pos = float4(o.uv * float2(2, -2) + float2(-1, 1), 1, 1);
    return o;
}

struct ChannelPassSharedOut {
    float4 Albedo   : SV_Target0;
    float4 Normal   : SV_Target1;
    float4 Material : SV_Target2;
    float2 Velocity : SV_Target3;
};
float2 OctWrapChannelPassShared(float2 v) { return (1.0 - abs(v.yx)) * float2(v.x >= 0 ? 1 : -1, v.y >= 0 ? 1 : -1); }
float2 OctEncodeChannelPassShared(float3 n) {
    n /= (abs(n.x) + abs(n.y) + abs(n.z));
    n.xy = n.z >= 0 ? n.xy : OctWrapChannelPassShared(n.xy);
    return n.xy * 0.5 + 0.5;
}
ChannelPassSharedOut MainChannelPassShared(float4 pos : SV_Position, float3 nrm : NORMAL, float2 uv : TEXCOORD0, float4 curClip : TEXCOORD1, float4 prevClip : TEXCOORD2) {
    ChannelPassSharedOut o;
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(1.0, 4.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 1.05, albedo.a);
    o.Normal = float4(OctEncodeChannelPassShared(n), saturate(gRoughnessScale * 1.0), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.25, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
    return o;
}

struct VsOutChannelPassLinear { float4 pos : SV_Position; float2 uv : TEXCOORD0; };
VsOutChannelPassLinear FullscreenChannelPassLinear(uint id : SV_VertexID) {
    VsOutChannelPassLinear o;
    o.uv = float2((id << 1) & 2, id & 2);
    o.pos = float4(o.uv * float2(2, -2) + float2(-1, 1), 1, 1);
    return o;
}

static const float2 kPoisson6146[24] = {
    float2(-0.29654, -0.72239), float2(-0.83896, -0.31479), float2(0.43998, -0.02789),
    float2(-0.54816, -0.24182), float2(0.16502, -0.28424), float2(0.38408, 0.81701),
    float2(0.44097, 0.34993), float2(0.01509, -0.50983), float2(-0.24407, 0.94312),
    float2(-0.27911, -0.74010), float2(-0.10731, 0.13671), float2(0.11921, -0.18450),
    float2(0.36004, -0.44821), float2(0.36516, 0.64713), float2(-0.00165, -0.94217),
    float2(0.11736, 0.28114), float2(-0.07464, -0.14159), float2(0.65354, 0.00451),
    float2(0.39300, -0.56527), float2(-0.80887, 0.09229), float2(-0.11692, -0.54826),
    float2(-0.79084, -0.31524), float2(-0.57600, -0.45337), float2(0.38038, -0.78040)
};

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
    o.Albedo = float4(albedo.rgb * 1.05, albedo.a);
    o.Normal = float4(OctEncodeAnchorPassStable(n), saturate(gRoughnessScale * 0.9), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.25, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
    return o;
}

static const float2 kPoisson6393[96] = {
    float2(0.05707, -0.87881), float2(0.78567, 0.54666), float2(0.14894, -0.00661),
    float2(-0.03163, 0.11071), float2(-0.94375, -0.25441), float2(-0.31966, 0.21443),
    float2(-0.01328, 0.49327), float2(-0.87779, 0.24283), float2(0.66491, 0.34735),
    float2(0.33730, -0.22217), float2(-0.57732, -0.20794), float2(-0.08934, -0.59752),
    float2(0.25201, 0.73635), float2(-0.61034, 0.34238), float2(0.10375, -0.47530),
    float2(-0.89305, -0.20330), float2(-0.59206, 0.80015), float2(0.48166, 0.68150),
    float2(-0.64030, -0.19869), float2(0.02674, 0.09635), float2(-0.60320, 0.36820),
    float2(-0.08576, 0.35242), float2(-0.22237, 0.63018), float2(0.79392, 0.57930),
    float2(0.59624, 0.36296), float2(0.23263, 0.52116), float2(0.56443, 0.76197),
    float2(0.08042, -0.25100), float2(-0.50227, -0.70499), float2(0.46135, -0.13044),
    float2(-0.02486, 0.63981), float2(0.74390, 0.08839), float2(-0.62089, -0.69622),
    float2(-0.70824, -0.50757), float2(0.87418, 0.36794), float2(-0.56199, 0.41742),
    float2(-0.00053, -0.79839), float2(0.79186, -0.36262), float2(0.66395, -0.24363),
    float2(0.76294, -0.43764), float2(0.10934, -0.53724), float2(-0.65292, 0.19700),
    float2(-0.47650, 0.41066), float2(0.48083, 0.17582), float2(-0.26800, -0.00016),
    float2(-0.62763, 0.00189), float2(0.81310, 0.16495), float2(-0.06425, -0.27393),
    float2(0.85117, -0.19937), float2(-0.41242, -0.04526), float2(0.57713, 0.29390),
    float2(0.19923, 0.93477), float2(-0.62619, 0.54623), float2(0.84472, -0.11488),
    float2(-0.16237, 0.16852), float2(-0.09702, 0.97319), float2(0.53191, 0.24596),
    float2(0.58777, -0.15917), float2(-0.36517, 0.04581), float2(-0.33975, 0.80071),
    float2(0.38200, 0.52620), float2(0.22044, 0.65115), float2(0.28643, 0.50761),
    float2(-0.32331, -0.79054), float2(0.48399, 0.82627), float2(-0.47317, -0.70685),
    float2(0.71009, 0.19371), float2(0.01345, -0.94963), float2(-0.22619, 0.51912),
    float2(-0.68283, -0.07334), float2(0.58368, 0.47971), float2(-0.85119, 0.44035),
    float2(0.80280, 0.23541), float2(-0.49497, 0.81306), float2(-0.13726, -0.52228),
    float2(-0.14366, 0.53140), float2(-0.51076, 0.65280), float2(-0.23062, -0.64574),
    float2(-0.54151, 0.79025), float2(0.21357, -0.28455), float2(-0.51678, -0.09012),
    float2(0.67985, -0.41056), float2(-0.39760, 0.58158), float2(-0.07490, -0.63130),
    float2(0.35524, 0.74121), float2(-0.57116, 0.79913), float2(-0.10315, -0.76234),
    float2(-0.78172, 0.48435), float2(-0.09022, -0.24900), float2(-0.64112, 0.47591),
    float2(-0.26688, 0.20587), float2(-0.67509, 0.05641), float2(0.09553, -0.42334),
    float2(0.34191, 0.67156), float2(0.27365, 0.10487), float2(0.03097, -0.18138)
};

static const float2 kPoisson4364[24] = {
    float2(0.38766, -0.57399), float2(0.02755, 0.46307), float2(-0.49016, -0.62572),
    float2(-0.15135, -0.00770), float2(-0.29883, -0.65988), float2(-0.65107, -0.11510),
    float2(-0.45687, 0.68690), float2(-0.45147, 0.18971), float2(-0.01553, -0.91540),
    float2(0.16550, 0.51177), float2(-0.74345, 0.64466), float2(-0.56753, -0.51620),
    float2(0.09746, -0.50968), float2(0.59529, 0.07582), float2(-0.56172, 0.12124),
    float2(0.33765, -0.65502), float2(0.72423, 0.00976), float2(-0.67368, 0.61600),
    float2(-0.30360, 0.60740), float2(-0.03855, -0.69036), float2(-0.93168, -0.16795),
    float2(0.85582, -0.50114), float2(0.31613, -0.58031), float2(-0.34354, -0.72324)
};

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
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(1.0, 4.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 0.98, albedo.a);
    o.Normal = float4(OctEncodeIslandPassShared(n), saturate(gRoughnessScale * 0.9), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.0, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
    return o;
}

struct VsOutBucketPassStable { float4 pos : SV_Position; float2 uv : TEXCOORD0; };
VsOutBucketPassStable FullscreenBucketPassStable(uint id : SV_VertexID) {
    VsOutBucketPassStable o;
    o.uv = float2((id << 1) & 2, id & 2);
    o.pos = float4(o.uv * float2(2, -2) + float2(-1, 1), 0.5, 1);
    return o;
}

struct VsOutBatchPass { float4 pos : SV_Position; float2 uv : TEXCOORD0; };
VsOutBatchPass FullscreenBatchPass(uint id : SV_VertexID) {
    VsOutBatchPass o;
    o.uv = float2((id << 1) & 2, id & 2);
    o.pos = float4(o.uv * float2(2, -2) + float2(-1, 1), 1, 1);
    return o;
}

struct VsOutChannelPass { float4 pos : SV_Position; float2 uv : TEXCOORD0; };
VsOutChannelPass FullscreenChannelPass(uint id : SV_VertexID) {
    VsOutChannelPass o;
    o.uv = float2((id << 1) & 2, id & 2);
    o.pos = float4(o.uv * float2(2, -2) + float2(-1, 1), 1, 1);
    return o;
}

static const float2 kPoissonAA20[128] = {
    float2(0.08010, -0.01216), float2(0.06915, 0.87228), float2(-0.02415, -0.05227),
    float2(0.23955, 0.30457), float2(0.73217, 0.01871), float2(-0.30335, -0.78882),
    float2(0.49226, 0.39266), float2(0.20218, 0.68952), float2(-0.44013, 0.05390),
    float2(0.62424, -0.57015), float2(-0.58294, 0.66791), float2(-0.09971, -0.78018),
    float2(-0.67550, 0.48857), float2(0.51599, -0.45913), float2(-0.34964, 0.86348),
    float2(-0.06763, -0.32754), float2(0.10176, 0.77222), float2(0.22884, 0.68876),
    float2(0.25386, -0.15820), float2(0.03705, 0.01479), float2(0.47322, -0.72069),
    float2(0.93545, 0.16514), float2(-0.46285, 0.18202), float2(-0.40384, 0.76979),
    float2(-0.73870, 0.27786), float2(0.09161, -0.91506), float2(0.42329, -0.42378),
    float2(-0.10747, -0.31338), float2(-0.91943, -0.19256), float2(-0.64515, 0.43312),
    float2(0.03729, 0.35669), float2(-0.99107, 0.05723), float2(0.80913, 0.33951),
    float2(-0.09570, -0.10395), float2(-0.28490, -0.26552), float2(-0.65525, -0.41651),
    float2(-0.88147, 0.05365), float2(0.47054, 0.14731), float2(-0.00152, 0.28279),
    float2(0.42737, 0.47154), float2(0.11865, 0.53006), float2(-0.79387, 0.27972),
    float2(-0.20567, 0.28823), float2(0.39932, 0.07929), float2(0.13379, 0.80709),
    float2(0.25226, 0.10179), float2(-0.01460, 0.94752), float2(0.56164, -0.08957),
    float2(-0.48106, -0.84438), float2(0.83352, 0.28390), float2(-0.85778, 0.00207),
    float2(0.19013, 0.57314), float2(0.79507, -0.08699), float2(-0.71318, 0.32758),
    float2(-0.52102, -0.74140), float2(0.08039, -0.69836), float2(-0.57256, 0.11700),
    float2(-0.55174, 0.32866), float2(-0.09679, 0.61770), float2(0.51255, -0.46409),
    float2(-0.37811, -0.82634), float2(-0.37897, -0.25318), float2(0.60884, 0.75037),
    float2(-0.00509, 0.50468), float2(0.54502, 0.47843), float2(-0.70758, -0.54061),
    float2(-0.88124, 0.10351), float2(0.72061, 0.04132), float2(0.82577, -0.28462),
    float2(-0.62595, -0.36590), float2(-0.48822, -0.09137), float2(0.52207, 0.43212),
    float2(-0.54552, -0.08494), float2(0.58855, -0.58031), float2(-0.47437, -0.22596),
    float2(0.44260, -0.62181), float2(-0.14668, 0.38083), float2(0.70228, -0.46158),
    float2(-0.21432, -0.90798), float2(-0.06674, -0.42134), float2(-0.25302, -0.92025),
    float2(-0.44674, -0.21946), float2(-0.81127, 0.19144), float2(0.40250, 0.53391),
    float2(0.72355, 0.33385), float2(0.32562, -0.29627), float2(-0.38010, -0.44478),
    float2(-0.24730, -0.53319), float2(-0.25087, 0.14336), float2(0.66658, 0.25370),
    float2(-0.80790, -0.30067), float2(0.46684, 0.54286), float2(0.13854, -0.61257),
    float2(-0.68020, -0.69325), float2(0.51578, 0.12633), float2(-0.05696, 0.18159),
    float2(0.13084, -0.27439), float2(-0.53388, -0.81865), float2(0.74656, -0.50987),
    float2(0.08784, 0.10558), float2(0.80662, -0.11506), float2(0.04735, -0.50551),
    float2(-0.45382, -0.57067), float2(0.39903, 0.84968), float2(0.31542, 0.14796),
    float2(-0.58627, -0.23941), float2(0.90866, 0.31663), float2(0.44386, 0.09227),
    float2(0.12003, -0.29514), float2(0.20282, 0.02428), float2(-0.12884, 0.19568),
    float2(-0.46861, 0.14149), float2(-0.30836, 0.68873), float2(0.37473, -0.19170),
    float2(-0.69992, -0.30815), float2(-0.27423, -0.49290), float2(-0.97470, 0.06278),
    float2(-0.95694, 0.15818), float2(-0.23158, 0.54187), float2(0.04478, -0.08385),
    float2(0.54731, -0.33927), float2(-0.09960, -0.33708), float2(-0.93189, -0.21758),
    float2(0.52266, -0.42038), float2(-0.54347, 0.61347), float2(-0.54997, -0.39603),
    float2(-0.43546, 0.40542), float2(0.42148, 0.53641)
};

