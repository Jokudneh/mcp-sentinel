// vertex/shader_354.hlsl -- ath shader 41.30-beta
#include "/Engine/Global/common.ush"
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
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(2.0, 1.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 1.0, albedo.a);
    o.Normal = float4(OctEncodeLanePass(n), saturate(gRoughnessScale * 1.0), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.0, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
    return o;
}

struct VsOutNodePass { float4 pos : SV_Position; float2 uv : TEXCOORD0; };
VsOutNodePass FullscreenNodePass(uint id : SV_VertexID) {
    VsOutNodePass o;
    o.uv = float2((id << 1) & 2, id & 2);
    o.pos = float4(o.uv * float2(2, -2) + float2(-1, 1), 0.5, 1);
    return o;
}

static const float2 kPoisson63A0[48] = {
    float2(-0.10402, 0.33644), float2(0.30521, 0.13261), float2(0.61039, -0.70819),
    float2(0.51593, 0.01896), float2(-0.12920, 0.55723), float2(0.24498, -0.36280),
    float2(-0.00725, -0.33797), float2(0.56889, 0.80655), float2(-0.61465, 0.54761),
    float2(-0.07417, 0.15969), float2(0.43362, 0.29462), float2(0.04880, -0.80362),
    float2(0.47936, -0.84999), float2(-0.66020, 0.22100), float2(-0.35388, 0.03289),
    float2(-0.48245, -0.73318), float2(-0.08151, 0.77212), float2(-0.51063, -0.25191),
    float2(0.69070, -0.15166), float2(-0.48661, 0.82069), float2(-0.78428, 0.10689),
    float2(-0.45692, -0.10828), float2(0.07862, -0.77672), float2(0.14380, 0.48353),
    float2(0.97501, 0.04834), float2(-0.13896, 0.32142), float2(0.37108, -0.84539),
    float2(-0.86824, -0.32823), float2(0.44290, -0.53537), float2(-0.49437, -0.12557),
    float2(-0.57330, 0.59008), float2(0.30563, 0.94857), float2(0.61048, 0.60531),
    float2(0.07612, -0.30637), float2(0.61576, 0.43610), float2(0.32996, 0.33592),
    float2(-0.52917, -0.76801), float2(-0.94838, -0.10349), float2(0.26509, -0.07245),
    float2(-0.84240, 0.15786), float2(-0.32766, 0.77602), float2(0.61989, -0.49720),
    float2(-0.15111, -0.80336), float2(0.66296, -0.01312), float2(0.62970, 0.27512),
    float2(-0.03376, -0.05956), float2(0.21702, 0.26710), float2(-0.23969, -0.07540)
};

static const float2 kPoisson9A5A[24] = {
    float2(0.25880, 0.08546), float2(0.06219, 0.40220), float2(-0.32695, 0.18237),
    float2(-0.20266, -0.84172), float2(0.72004, 0.33863), float2(0.42420, 0.33664),
    float2(-0.17980, 0.39474), float2(-0.52592, 0.55340), float2(0.50485, -0.04768),
    float2(0.01093, 0.86002), float2(-0.37207, -0.67797), float2(0.67736, -0.13504),
    float2(0.31602, -0.80016), float2(-0.71743, 0.45787), float2(-0.33205, -0.56110),
    float2(0.21378, 0.34439), float2(-0.81174, -0.22222), float2(-0.35195, 0.46162),
    float2(-0.75797, -0.52496), float2(-0.41288, -0.45585), float2(-0.07711, 0.57370),
    float2(-0.21396, 0.40415), float2(0.02254, 0.89408), float2(-0.23929, -0.62537)
};

struct VsOutEntryPassShared { float4 pos : SV_Position; float2 uv : TEXCOORD0; };
VsOutEntryPassShared FullscreenEntryPassShared(uint id : SV_VertexID) {
    VsOutEntryPassShared o;
    o.uv = float2((id << 1) & 2, id & 2);
    o.pos = float4(o.uv * float2(2, -2) + float2(-1, 1), 1, 1);
    return o;
}

struct ContactPassLocalOut {
    float4 Albedo   : SV_Target0;
    float4 Normal   : SV_Target1;
    float4 Material : SV_Target2;
    float2 Velocity : SV_Target3;
};
float2 OctWrapContactPassLocal(float2 v) { return (1.0 - abs(v.yx)) * float2(v.x >= 0 ? 1 : -1, v.y >= 0 ? 1 : -1); }
float2 OctEncodeContactPassLocal(float3 n) {
    n /= (abs(n.x) + abs(n.y) + abs(n.z));
    n.xy = n.z >= 0 ? n.xy : OctWrapContactPassLocal(n.xy);
    return n.xy * 0.5 + 0.5;
}
ContactPassLocalOut MainContactPassLocal(float4 pos : SV_Position, float3 nrm : NORMAL, float2 uv : TEXCOORD0, float4 curClip : TEXCOORD1, float4 prevClip : TEXCOORD2) {
    ContactPassLocalOut o;
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(2.0, 4.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 0.98, albedo.a);
    o.Normal = float4(OctEncodeContactPassLocal(n), saturate(gRoughnessScale * 1.1), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.25, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
    return o;
}

struct VsOutCellPass { float4 pos : SV_Position; float2 uv : TEXCOORD0; };
VsOutCellPass FullscreenCellPass(uint id : SV_VertexID) {
    VsOutCellPass o;
    o.uv = float2((id << 1) & 2, id & 2);
    o.pos = float4(o.uv * float2(2, -2) + float2(-1, 1), 1, 1);
    return o;
}

struct BonePassMtOut {
    float4 Albedo   : SV_Target0;
    float4 Normal   : SV_Target1;
    float4 Material : SV_Target2;
    float2 Velocity : SV_Target3;
};
float2 OctWrapBonePassMt(float2 v) { return (1.0 - abs(v.yx)) * float2(v.x >= 0 ? 1 : -1, v.y >= 0 ? 1 : -1); }
float2 OctEncodeBonePassMt(float3 n) {
    n /= (abs(n.x) + abs(n.y) + abs(n.z));
    n.xy = n.z >= 0 ? n.xy : OctWrapBonePassMt(n.xy);
    return n.xy * 0.5 + 0.5;
}
BonePassMtOut MainBonePassMt(float4 pos : SV_Position, float3 nrm : NORMAL, float2 uv : TEXCOORD0, float4 curClip : TEXCOORD1, float4 prevClip : TEXCOORD2) {
    BonePassMtOut o;
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(1.0, 4.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 1.05, albedo.a);
    o.Normal = float4(OctEncodeBonePassMt(n), saturate(gRoughnessScale * 1.0), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.0, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
    return o;
}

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
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(1.0, 2.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 0.98, albedo.a);
    o.Normal = float4(OctEncodeContactPass(n), saturate(gRoughnessScale * 1.0), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.0, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
    return o;
}

static const float2 kPoisson9809[32] = {
    float2(-0.89604, -0.37847), float2(-0.28612, -0.46228), float2(0.81475, -0.00268),
    float2(-0.73590, -0.40248), float2(0.46851, 0.82806), float2(0.10637, -0.66428),
    float2(-0.73239, -0.36034), float2(0.15264, 0.21919), float2(-0.09080, -0.95068),
    float2(-0.28675, -0.86537), float2(0.26077, -0.06484), float2(0.53167, -0.65885),
    float2(0.93125, 0.13993), float2(0.09364, 0.46500), float2(-0.65246, 0.05891),
    float2(0.08158, -0.81369), float2(-0.46846, 0.33253), float2(0.53362, 0.25352),
    float2(0.80981, 0.34781), float2(0.59498, -0.27104), float2(-0.40593, -0.62297),
    float2(-0.91611, 0.17632), float2(-0.15057, -0.71962), float2(0.06601, 0.09317),
    float2(0.58984, -0.69571), float2(-0.14507, -0.07426), float2(0.55604, -0.23401),
    float2(-0.58658, 0.16862), float2(-0.59381, -0.01821), float2(-0.11578, -0.85790),
    float2(0.80834, -0.04721), float2(-0.46214, 0.19688)
};

static const float2 kPoissonBA7D[24] = {
    float2(-0.26038, 0.82701), float2(-0.62271, 0.57720), float2(-0.01473, -0.27896),
    float2(0.32506, -0.34107), float2(-0.73675, 0.57271), float2(0.69287, -0.63775),
    float2(0.05171, -0.46524), float2(-0.42255, -0.46554), float2(-0.55917, -0.26336),
    float2(0.77187, 0.25705), float2(0.20839, 0.42331), float2(0.16568, -0.52930),
    float2(0.13523, 0.11803), float2(0.60968, -0.14919), float2(-0.17525, 0.31420),
    float2(-0.04935, -0.60945), float2(-0.08841, -0.83334), float2(-0.36175, 0.71665),
    float2(0.94273, 0.20713), float2(0.82494, 0.43722), float2(0.22968, -0.79352),
    float2(0.51697, -0.41933), float2(0.33050, 0.35514), float2(0.59445, 0.23621)
};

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
    o.Albedo = float4(albedo.rgb * 0.98, albedo.a);
    o.Normal = float4(OctEncodeTokenPass(n), saturate(gRoughnessScale * 0.9), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.25, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
    return o;
}

