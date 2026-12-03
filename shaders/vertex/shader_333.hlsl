// vertex/shader_333.hlsl -- ath shader 41.30-beta
#include "/Engine/Global/common.ush"
struct VsOutEpochPassPacked { float4 pos : SV_Position; float2 uv : TEXCOORD0; };
VsOutEpochPassPacked FullscreenEpochPassPacked(uint id : SV_VertexID) {
    VsOutEpochPassPacked o;
    o.uv = float2((id << 1) & 2, id & 2);
    o.pos = float4(o.uv * float2(2, -2) + float2(-1, 1), 0, 1);
    return o;
}

static const float2 kPoisson9E0B[32] = {
    float2(-0.43779, -0.79514), float2(0.14474, 0.26070), float2(-0.24060, -0.03099),
    float2(0.44669, 0.11531), float2(-0.53068, -0.01709), float2(0.27662, -0.85617),
    float2(-0.13757, 0.66937), float2(0.40215, -0.71423), float2(0.18368, -0.05355),
    float2(0.55053, 0.78255), float2(-0.30150, 0.46333), float2(0.24307, -0.24441),
    float2(-0.30457, 0.89477), float2(0.15098, -0.69451), float2(0.85337, 0.43756),
    float2(-0.98231, -0.13943), float2(-0.44738, 0.35356), float2(0.43768, 0.58535),
    float2(0.62651, -0.07694), float2(-0.47156, 0.20671), float2(0.76641, 0.55362),
    float2(0.24258, -0.93021), float2(0.66063, 0.12590), float2(0.27825, 0.09703),
    float2(-0.54197, -0.69926), float2(0.37459, -0.38339), float2(0.45775, -0.18951),
    float2(-0.41322, 0.76596), float2(0.65275, 0.57507), float2(-0.77613, -0.16690),
    float2(0.81153, -0.29169), float2(-0.22356, 0.12986)
};

struct VsOutBucketPass { float4 pos : SV_Position; float2 uv : TEXCOORD0; };
VsOutBucketPass FullscreenBucketPass(uint id : SV_VertexID) {
    VsOutBucketPass o;
    o.uv = float2((id << 1) & 2, id & 2);
    o.pos = float4(o.uv * float2(2, -2) + float2(-1, 1), 1, 1);
    return o;
}

static const float2 kPoisson95E7[64] = {
    float2(-0.59493, 0.70148), float2(-0.10879, -0.20142), float2(-0.24593, 0.34937),
    float2(-0.57072, 0.41236), float2(0.02177, -0.54837), float2(-0.08422, -0.70368),
    float2(-0.46508, -0.84092), float2(-0.86280, -0.31130), float2(-0.16080, -0.41810),
    float2(-0.10465, 0.35960), float2(-0.69646, -0.44391), float2(-0.12079, 0.43352),
    float2(-0.44365, -0.18304), float2(-0.06182, 0.36733), float2(0.62197, 0.33659),
    float2(-0.14481, 0.95998), float2(-0.31644, 0.33247), float2(-0.15722, -0.74946),
    float2(0.37598, 0.77257), float2(0.07638, 0.89240), float2(0.45370, 0.22067),
    float2(0.15168, -0.60166), float2(-0.27199, 0.39669), float2(0.07873, 0.32859),
    float2(-0.16197, -0.77825), float2(-0.23687, -0.69498), float2(0.73093, 0.24056),
    float2(0.17781, -0.96288), float2(-0.58218, -0.30177), float2(0.25815, -0.26470),
    float2(0.49211, -0.56929), float2(-0.63667, 0.05945), float2(-0.66383, -0.68059),
    float2(-0.13958, -0.30005), float2(-0.94757, 0.05962), float2(0.07619, 0.23191),
    float2(-0.90097, -0.01710), float2(0.53990, 0.18930), float2(0.57716, 0.60961),
    float2(-0.92792, -0.36394), float2(0.01944, 0.37816), float2(-0.64288, -0.53334),
    float2(-0.89375, -0.36691), float2(-0.86385, -0.41861), float2(0.19587, 0.91441),
    float2(-0.49632, 0.50538), float2(-0.42199, -0.03290), float2(0.63731, -0.57286),
    float2(0.32630, -0.48954), float2(-0.36208, -0.82139), float2(0.44324, -0.66982),
    float2(-0.58713, -0.11160), float2(-0.16881, -0.55792), float2(-0.18559, 0.24451),
    float2(-0.34014, -0.73726), float2(0.13230, 0.49582), float2(-0.07761, 0.55661),
    float2(-0.35730, -0.34775), float2(0.56837, 0.31479), float2(-0.03269, 0.39017),
    float2(-0.49987, -0.57942), float2(0.21905, 0.79065), float2(-0.38934, 0.30992),
    float2(0.44665, 0.75697)
};

struct VsOutSocketPass { float4 pos : SV_Position; float2 uv : TEXCOORD0; };
VsOutSocketPass FullscreenSocketPass(uint id : SV_VertexID) {
    VsOutSocketPass o;
    o.uv = float2((id << 1) & 2, id & 2);
    o.pos = float4(o.uv * float2(2, -2) + float2(-1, 1), 1, 1);
    return o;
}

static const float2 kPoisson1EC8[48] = {
    float2(0.61779, -0.17655), float2(-0.19718, -0.79113), float2(0.12116, 0.01569),
    float2(0.86923, -0.11365), float2(-0.02782, 0.17116), float2(0.45212, -0.24357),
    float2(-0.14427, 0.81326), float2(0.45122, -0.48321), float2(0.85485, -0.28405),
    float2(0.64085, -0.75855), float2(-0.54479, -0.78447), float2(0.55081, 0.07088),
    float2(-0.67459, 0.45083), float2(-0.59816, -0.34810), float2(-0.74809, 0.51014),
    float2(-0.15096, 0.38571), float2(0.35785, -0.85877), float2(-0.67361, 0.41736),
    float2(-0.38256, 0.20191), float2(-0.21193, -0.62725), float2(0.31172, 0.16963),
    float2(-0.48674, 0.25772), float2(0.89503, 0.37679), float2(-0.15734, -0.98435),
    float2(0.38415, -0.09483), float2(0.54092, -0.38832), float2(-0.49877, -0.79526),
    float2(0.37318, -0.56007), float2(-0.59153, -0.38406), float2(0.11191, -0.02731),
    float2(-0.14498, 0.58438), float2(0.53756, -0.17643), float2(-0.40290, 0.11823),
    float2(-0.98260, -0.10498), float2(-0.41341, -0.40139), float2(-0.70861, 0.60330),
    float2(0.39284, 0.29373), float2(0.50126, -0.73981), float2(0.05362, 0.19448),
    float2(0.61497, -0.41957), float2(-0.18776, 0.70532), float2(0.68712, -0.59544),
    float2(0.41330, 0.06059), float2(0.43581, -0.73721), float2(0.59798, 0.31315),
    float2(0.38376, 0.00551), float2(-0.84942, 0.34553), float2(0.25422, -0.54779)
};

static const float2 kPoissonE8BA[32] = {
    float2(-0.56283, 0.51964), float2(0.43575, -0.22067), float2(-0.64703, 0.03714),
    float2(0.33435, -0.20385), float2(-0.30249, -0.27299), float2(-0.83121, 0.54278),
    float2(0.41028, 0.49348), float2(-0.43032, -0.55685), float2(0.28872, 0.52150),
    float2(-0.63123, 0.21052), float2(-0.34910, -0.49534), float2(-0.73244, -0.33956),
    float2(0.30024, 0.17549), float2(-0.65418, 0.60968), float2(0.00278, 0.06940),
    float2(-0.44038, 0.67425), float2(-0.34316, -0.87092), float2(0.31391, -0.79765),
    float2(-0.86259, -0.31130), float2(0.37275, -0.61943), float2(-0.24935, -0.09069),
    float2(0.88439, 0.46087), float2(0.18434, -0.91096), float2(0.63053, 0.29060),
    float2(0.54202, 0.71647), float2(0.39295, 0.63154), float2(0.36582, -0.22757),
    float2(0.86043, 0.11945), float2(0.71092, 0.63748), float2(0.16858, 0.91099),
    float2(0.43046, 0.66546), float2(-0.14568, 0.25577)
};

struct VsOutIslandPass { float4 pos : SV_Position; float2 uv : TEXCOORD0; };
VsOutIslandPass FullscreenIslandPass(uint id : SV_VertexID) {
    VsOutIslandPass o;
    o.uv = float2((id << 1) & 2, id & 2);
    o.pos = float4(o.uv * float2(2, -2) + float2(-1, 1), 0.5, 1);
    return o;
}

struct VsOutBucketPassMt { float4 pos : SV_Position; float2 uv : TEXCOORD0; };
VsOutBucketPassMt FullscreenBucketPassMt(uint id : SV_VertexID) {
    VsOutBucketPassMt o;
    o.uv = float2((id << 1) & 2, id & 2);
    o.pos = float4(o.uv * float2(2, -2) + float2(-1, 1), 0, 1);
    return o;
}

struct VsOutLayerPass { float4 pos : SV_Position; float2 uv : TEXCOORD0; };
VsOutLayerPass FullscreenLayerPass(uint id : SV_VertexID) {
    VsOutLayerPass o;
    o.uv = float2((id << 1) & 2, id & 2);
    o.pos = float4(o.uv * float2(2, -2) + float2(-1, 1), 0.5, 1);
    return o;
}

struct VsOutTicketPass { float4 pos : SV_Position; float2 uv : TEXCOORD0; };
VsOutTicketPass FullscreenTicketPass(uint id : SV_VertexID) {
    VsOutTicketPass o;
    o.uv = float2((id << 1) & 2, id & 2);
    o.pos = float4(o.uv * float2(2, -2) + float2(-1, 1), 0.5, 1);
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
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(1.0, 4.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 1.05, albedo.a);
    o.Normal = float4(OctEncodeShardPass(n), saturate(gRoughnessScale * 1.0), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.25, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
    return o;
}

struct VsOutFramePass { float4 pos : SV_Position; float2 uv : TEXCOORD0; };
VsOutFramePass FullscreenFramePass(uint id : SV_VertexID) {
    VsOutFramePass o;
    o.uv = float2((id << 1) & 2, id & 2);
    o.pos = float4(o.uv * float2(2, -2) + float2(-1, 1), 0, 1);
    return o;
}

static const float2 kPoisson4D68[128] = {
    float2(-0.14365, 0.07129), float2(-0.15575, 0.22164), float2(-0.58791, -0.35694),
    float2(-0.39964, -0.55464), float2(-0.32524, 0.10991), float2(-0.06886, -0.51331),
    float2(0.01068, -0.68652), float2(-0.51311, 0.63845), float2(0.62534, 0.51815),
    float2(-0.18969, 0.04814), float2(-0.46794, 0.83781), float2(-0.57367, -0.73784),
    float2(-0.28257, -0.86266), float2(-0.12629, 0.75703), float2(0.21480, -0.40252),
    float2(-0.12424, -0.79449), float2(-0.44021, -0.07568), float2(-0.12860, 0.89088),
    float2(0.13500, 0.05693), float2(0.13264, -0.84403), float2(0.07896, 0.12719),
    float2(-0.89906, -0.11011), float2(-0.57732, 0.40315), float2(0.72906, 0.58644),
    float2(-0.56436, 0.46732), float2(-0.62859, 0.58090), float2(0.62130, 0.67826),
    float2(0.47620, -0.26119), float2(0.02136, -0.19632), float2(0.04167, -0.82096),
    float2(-0.58851, 0.15473), float2(0.97869, -0.17803), float2(0.27336, -0.13516),
    float2(0.81764, 0.10410), float2(0.67233, -0.47976), float2(-0.13292, -0.53211),
    float2(-0.50382, 0.28156), float2(-0.90144, 0.35976), float2(-0.08357, 0.02408),
    float2(-0.04424, -0.65984), float2(0.16041, 0.49941), float2(-0.01317, 0.82949),
    float2(-0.59561, -0.69072), float2(0.78827, 0.30239), float2(0.77411, 0.25533),
    float2(0.71790, 0.25270), float2(0.45022, -0.60354), float2(-0.36283, 0.07601),
    float2(-0.92962, -0.09773), float2(-0.61226, -0.39536), float2(0.65226, -0.20780),
    float2(0.06297, -0.66874), float2(-0.31067, 0.20895), float2(-0.70210, -0.43923),
    float2(0.49839, 0.81506), float2(0.47529, -0.18289), float2(0.58448, 0.29991),
    float2(0.27708, -0.17685), float2(-0.12897, 0.19779), float2(-0.02225, 0.78030),
    float2(0.00323, 0.06025), float2(0.72081, 0.64242), float2(0.10763, 0.46638),
    float2(0.18732, -0.62242), float2(-0.31964, 0.09926), float2(-0.38057, 0.52554),
    float2(0.47414, 0.59698), float2(-0.39313, -0.34919), float2(0.77276, -0.14927),
    float2(0.33262, -0.43207), float2(0.46791, 0.31687), float2(-0.46124, -0.19348),
    float2(0.89989, 0.19344), float2(-0.25153, 0.59916), float2(-0.26411, -0.09225),
    float2(-0.96664, 0.03830), float2(0.10816, -0.72655), float2(0.53655, -0.56578),
    float2(0.15868, 0.33952), float2(0.91073, 0.03958), float2(-0.16601, 0.49594),
    float2(0.29690, -0.03596), float2(-0.42051, -0.08061), float2(0.43157, 0.64022),
    float2(-0.37853, 0.65602), float2(-0.59982, -0.58040), float2(-0.46822, 0.16946),
    float2(-0.25585, 0.42799), float2(-0.25466, 0.60984), float2(-0.55795, -0.02274),
    float2(-0.01422, -0.95189), float2(0.10212, -0.02033), float2(-0.45804, -0.38319),
    float2(-0.58083, 0.77517), float2(0.62872, 0.33713), float2(-0.47080, 0.63683),
    float2(-0.49028, 0.02021), float2(0.21336, 0.32962), float2(-0.17733, 0.17745),
    float2(-0.48756, -0.49588), float2(0.22817, 0.54677), float2(-0.67735, 0.51334),
    float2(0.81924, -0.20198), float2(0.03110, 0.13674), float2(-0.78440, -0.17193),
    float2(0.04480, -0.48216), float2(0.32216, -0.36416), float2(0.95676, -0.12006),
    float2(-0.68457, 0.54543), float2(0.86353, -0.35299), float2(-0.00223, -0.68684),
    float2(0.17549, 0.11302), float2(0.61852, -0.31904), float2(0.34556, -0.76225),
    float2(-0.04803, -0.69928), float2(0.05074, 0.09088), float2(0.52379, 0.12094),
    float2(-0.28279, -0.86383), float2(-0.22638, -0.02740), float2(0.44663, 0.02044),
    float2(0.24934, -0.15504), float2(0.44742, 0.11515), float2(0.16454, 0.67534),
    float2(-0.65101, -0.08092), float2(0.40086, -0.34643), float2(0.44252, 0.01959),
    float2(-0.46774, 0.46641), float2(-0.44368, 0.03714)
};

