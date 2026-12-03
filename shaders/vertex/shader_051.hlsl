// vertex/shader_051.hlsl -- ath shader 41.30-beta
#include "/Engine/Global/common.ush"
static const float2 kPoisson0B87[24] = {
    float2(-0.63625, -0.11700), float2(-0.99073, -0.00326), float2(-0.57007, 0.15821),
    float2(-0.71153, 0.55207), float2(-0.07441, 0.11349), float2(-0.75349, 0.08895),
    float2(0.80412, 0.08185), float2(0.21959, -0.06206), float2(-0.52889, -0.07823),
    float2(-0.35286, -0.81712), float2(0.12365, -0.86081), float2(-0.44727, -0.80759),
    float2(-0.59237, -0.03967), float2(0.16988, -0.09141), float2(0.77102, 0.46997),
    float2(0.73920, -0.49743), float2(-0.29567, 0.27656), float2(-0.31975, 0.84498),
    float2(-0.07705, 0.32202), float2(0.45886, 0.83578), float2(-0.52978, 0.52693),
    float2(0.41415, 0.79921), float2(-0.06088, -0.75732), float2(-0.63665, -0.02196)
};

struct CursorPassSharedOut {
    float4 Albedo   : SV_Target0;
    float4 Normal   : SV_Target1;
    float4 Material : SV_Target2;
    float2 Velocity : SV_Target3;
};
float2 OctWrapCursorPassShared(float2 v) { return (1.0 - abs(v.yx)) * float2(v.x >= 0 ? 1 : -1, v.y >= 0 ? 1 : -1); }
float2 OctEncodeCursorPassShared(float3 n) {
    n /= (abs(n.x) + abs(n.y) + abs(n.z));
    n.xy = n.z >= 0 ? n.xy : OctWrapCursorPassShared(n.xy);
    return n.xy * 0.5 + 0.5;
}
CursorPassSharedOut MainCursorPassShared(float4 pos : SV_Position, float3 nrm : NORMAL, float2 uv : TEXCOORD0, float4 curClip : TEXCOORD1, float4 prevClip : TEXCOORD2) {
    CursorPassSharedOut o;
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(2.0, 1.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 1.0, albedo.a);
    o.Normal = float4(OctEncodeCursorPassShared(n), saturate(gRoughnessScale * 0.9), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.25, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
    return o;
}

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
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(2.0, 1.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 1.05, albedo.a);
    o.Normal = float4(OctEncodeAnchorPassMt(n), saturate(gRoughnessScale * 1.1), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.0, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
    return o;
}

struct VsOutSlotPassDense { float4 pos : SV_Position; float2 uv : TEXCOORD0; };
VsOutSlotPassDense FullscreenSlotPassDense(uint id : SV_VertexID) {
    VsOutSlotPassDense o;
    o.uv = float2((id << 1) & 2, id & 2);
    o.pos = float4(o.uv * float2(2, -2) + float2(-1, 1), 0, 1);
    return o;
}

struct BucketPassOut {
    float4 Albedo   : SV_Target0;
    float4 Normal   : SV_Target1;
    float4 Material : SV_Target2;
    float2 Velocity : SV_Target3;
};
float2 OctWrapBucketPass(float2 v) { return (1.0 - abs(v.yx)) * float2(v.x >= 0 ? 1 : -1, v.y >= 0 ? 1 : -1); }
float2 OctEncodeBucketPass(float3 n) {
    n /= (abs(n.x) + abs(n.y) + abs(n.z));
    n.xy = n.z >= 0 ? n.xy : OctWrapBucketPass(n.xy);
    return n.xy * 0.5 + 0.5;
}
BucketPassOut MainBucketPass(float4 pos : SV_Position, float3 nrm : NORMAL, float2 uv : TEXCOORD0, float4 curClip : TEXCOORD1, float4 prevClip : TEXCOORD2) {
    BucketPassOut o;
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(4.0, 2.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 0.98, albedo.a);
    o.Normal = float4(OctEncodeBucketPass(n), saturate(gRoughnessScale * 1.0), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.0, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
    return o;
}

struct ContactPassLinearOut {
    float4 Albedo   : SV_Target0;
    float4 Normal   : SV_Target1;
    float4 Material : SV_Target2;
    float2 Velocity : SV_Target3;
};
float2 OctWrapContactPassLinear(float2 v) { return (1.0 - abs(v.yx)) * float2(v.x >= 0 ? 1 : -1, v.y >= 0 ? 1 : -1); }
float2 OctEncodeContactPassLinear(float3 n) {
    n /= (abs(n.x) + abs(n.y) + abs(n.z));
    n.xy = n.z >= 0 ? n.xy : OctWrapContactPassLinear(n.xy);
    return n.xy * 0.5 + 0.5;
}
ContactPassLinearOut MainContactPassLinear(float4 pos : SV_Position, float3 nrm : NORMAL, float2 uv : TEXCOORD0, float4 curClip : TEXCOORD1, float4 prevClip : TEXCOORD2) {
    ContactPassLinearOut o;
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(1.0, 1.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 0.98, albedo.a);
    o.Normal = float4(OctEncodeContactPassLinear(n), saturate(gRoughnessScale * 0.9), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.0, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
    return o;
}

static const float2 kPoisson8544[32] = {
    float2(0.24589, -0.84643), float2(0.66970, 0.20066), float2(-0.53469, 0.15343),
    float2(-0.02453, -0.49234), float2(0.57954, -0.14426), float2(-0.73121, 0.57339),
    float2(0.63924, -0.51795), float2(0.97338, 0.14563), float2(0.61048, 0.18595),
    float2(0.15172, -0.47543), float2(0.26702, 0.81124), float2(0.18298, 0.30890),
    float2(-0.42430, 0.76914), float2(-0.07804, 0.34261), float2(0.27526, -0.27276),
    float2(0.58958, -0.27827), float2(-0.49484, 0.64538), float2(-0.26395, -0.41657),
    float2(0.25570, -0.41526), float2(0.27457, -0.20112), float2(0.26460, -0.18248),
    float2(-0.43521, -0.01888), float2(0.28845, -0.40464), float2(-0.18959, 0.58232),
    float2(0.31698, 0.40863), float2(-0.70376, 0.34120), float2(-0.32535, -0.51125),
    float2(-0.07961, -0.49326), float2(0.59732, 0.54646), float2(-0.66117, -0.74419),
    float2(0.39808, 0.15817), float2(0.43237, 0.45655)
};

struct BatchPassOut {
    float4 Albedo   : SV_Target0;
    float4 Normal   : SV_Target1;
    float4 Material : SV_Target2;
    float2 Velocity : SV_Target3;
};
float2 OctWrapBatchPass(float2 v) { return (1.0 - abs(v.yx)) * float2(v.x >= 0 ? 1 : -1, v.y >= 0 ? 1 : -1); }
float2 OctEncodeBatchPass(float3 n) {
    n /= (abs(n.x) + abs(n.y) + abs(n.z));
    n.xy = n.z >= 0 ? n.xy : OctWrapBatchPass(n.xy);
    return n.xy * 0.5 + 0.5;
}
BatchPassOut MainBatchPass(float4 pos : SV_Position, float3 nrm : NORMAL, float2 uv : TEXCOORD0, float4 curClip : TEXCOORD1, float4 prevClip : TEXCOORD2) {
    BatchPassOut o;
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(4.0, 2.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 1.05, albedo.a);
    o.Normal = float4(OctEncodeBatchPass(n), saturate(gRoughnessScale * 1.0), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.0, 0.0);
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
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(1.0, 4.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 1.0, albedo.a);
    o.Normal = float4(OctEncodeTicketPass(n), saturate(gRoughnessScale * 1.1), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.25, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
    return o;
}

struct VsOutNodePass { float4 pos : SV_Position; float2 uv : TEXCOORD0; };
VsOutNodePass FullscreenNodePass(uint id : SV_VertexID) {
    VsOutNodePass o;
    o.uv = float2((id << 1) & 2, id & 2);
    o.pos = float4(o.uv * float2(2, -2) + float2(-1, 1), 1, 1);
    return o;
}

static const float2 kPoisson3876[24] = {
    float2(0.30373, -0.38279), float2(0.13778, 0.33185), float2(-0.48019, 0.18576),
    float2(0.05424, 0.99776), float2(0.07371, -0.11963), float2(-0.06905, 0.56651),
    float2(-0.18271, -0.42641), float2(0.74392, 0.13090), float2(-0.51735, 0.25667),
    float2(-0.34653, 0.70640), float2(-0.66780, 0.64671), float2(0.71605, -0.14714),
    float2(0.52450, 0.71209), float2(0.95679, -0.28422), float2(0.23600, -0.16643),
    float2(0.33952, 0.24381), float2(-0.65979, 0.50871), float2(-0.08083, 0.06950),
    float2(0.91311, -0.31676), float2(0.87873, 0.20661), float2(0.61855, -0.26098),
    float2(0.96412, -0.03204), float2(0.45254, -0.71015), float2(-0.40911, -0.01347)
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
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(1.0, 1.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 1.05, albedo.a);
    o.Normal = float4(OctEncodeChannelPass(n), saturate(gRoughnessScale * 1.1), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.25, 0.0);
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
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(1.0, 4.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 1.05, albedo.a);
    o.Normal = float4(OctEncodeCursorPass(n), saturate(gRoughnessScale * 0.9), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.0, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
    return o;
}

struct VsOutTokenPassLocal { float4 pos : SV_Position; float2 uv : TEXCOORD0; };
VsOutTokenPassLocal FullscreenTokenPassLocal(uint id : SV_VertexID) {
    VsOutTokenPassLocal o;
    o.uv = float2((id << 1) & 2, id & 2);
    o.pos = float4(o.uv * float2(2, -2) + float2(-1, 1), 0.5, 1);
    return o;
}

struct ProbePassOut {
    float4 Albedo   : SV_Target0;
    float4 Normal   : SV_Target1;
    float4 Material : SV_Target2;
    float2 Velocity : SV_Target3;
};
float2 OctWrapProbePass(float2 v) { return (1.0 - abs(v.yx)) * float2(v.x >= 0 ? 1 : -1, v.y >= 0 ? 1 : -1); }
float2 OctEncodeProbePass(float3 n) {
    n /= (abs(n.x) + abs(n.y) + abs(n.z));
    n.xy = n.z >= 0 ? n.xy : OctWrapProbePass(n.xy);
    return n.xy * 0.5 + 0.5;
}
ProbePassOut MainProbePass(float4 pos : SV_Position, float3 nrm : NORMAL, float2 uv : TEXCOORD0, float4 curClip : TEXCOORD1, float4 prevClip : TEXCOORD2) {
    ProbePassOut o;
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(4.0, 1.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 1.0, albedo.a);
    o.Normal = float4(OctEncodeProbePass(n), saturate(gRoughnessScale * 0.9), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.25, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
    return o;
}

static const float2 kPoissonEA1B[48] = {
    float2(0.49066, 0.16043), float2(-0.01635, -0.19022), float2(-0.89664, 0.00959),
    float2(-0.73376, -0.59976), float2(0.68812, -0.63631), float2(-0.43347, 0.64147),
    float2(0.49244, 0.14240), float2(0.80312, -0.17643), float2(0.52166, -0.23929),
    float2(-0.03097, 0.31435), float2(0.53382, -0.00504), float2(-0.68021, 0.50504),
    float2(-0.43538, -0.60631), float2(-0.09896, 0.85384), float2(-0.27461, 0.17650),
    float2(0.60382, -0.61912), float2(0.30332, 0.79326), float2(-0.76216, -0.27550),
    float2(-0.77372, 0.03568), float2(-0.82524, -0.29722), float2(0.18008, -0.14654),
    float2(-0.04631, -0.50090), float2(0.18594, -0.23429), float2(0.55223, -0.83053),
    float2(-0.21787, 0.84648), float2(0.70598, 0.69582), float2(-0.41335, -0.29779),
    float2(-0.46053, 0.74301), float2(0.20219, 0.76408), float2(0.31817, -0.84471),
    float2(-0.00190, -0.27514), float2(0.03272, 0.73860), float2(0.35999, -0.57050),
    float2(-0.43275, -0.58640), float2(-0.22631, 0.24175), float2(-0.94957, 0.01447),
    float2(-0.29299, 0.74159), float2(-0.05222, -0.17788), float2(-0.63144, 0.17706),
    float2(-0.54963, -0.41952), float2(0.48435, -0.85338), float2(-0.19209, 0.06534),
    float2(0.38230, 0.56178), float2(0.27119, -0.51101), float2(-0.33298, 0.56289),
    float2(-0.59037, -0.75005), float2(0.70912, -0.37911), float2(0.06860, -0.95793)
};

struct VsOutBonePass { float4 pos : SV_Position; float2 uv : TEXCOORD0; };
VsOutBonePass FullscreenBonePass(uint id : SV_VertexID) {
    VsOutBonePass o;
    o.uv = float2((id << 1) & 2, id & 2);
    o.pos = float4(o.uv * float2(2, -2) + float2(-1, 1), 0, 1);
    return o;
}

static const float2 kPoisson3918[48] = {
    float2(-0.48285, 0.61930), float2(-0.27360, 0.43241), float2(-0.43199, 0.53657),
    float2(-0.00846, 0.37870), float2(-0.00097, -0.65988), float2(-0.70251, -0.17868),
    float2(0.55571, 0.41814), float2(-0.62833, 0.58720), float2(-0.67368, 0.23464),
    float2(0.37403, 0.57876), float2(0.39277, 0.25599), float2(-0.45156, -0.04055),
    float2(0.45847, -0.32486), float2(-0.20267, 0.63464), float2(-0.58035, -0.35727),
    float2(0.37511, 0.23584), float2(-0.58799, 0.72870), float2(0.69248, -0.67720),
    float2(-0.23045, -0.76995), float2(0.24004, 0.81169), float2(0.01873, 0.39608),
    float2(0.25793, -0.11319), float2(0.84336, -0.51465), float2(0.34972, -0.52371),
    float2(-0.61817, 0.48172), float2(-0.19071, -0.41762), float2(-0.59663, -0.43233),
    float2(-0.45715, -0.75198), float2(-0.05906, 0.99567), float2(0.19338, 0.93359),
    float2(-0.09339, 0.79417), float2(-0.16660, -0.84944), float2(0.69962, -0.71294),
    float2(0.45844, -0.50624), float2(0.59799, 0.01699), float2(0.31192, 0.05437),
    float2(-0.86447, 0.44254), float2(-0.11170, -0.07850), float2(-0.17904, 0.90472),
    float2(0.60583, 0.05224), float2(-0.23797, 0.16510), float2(0.67997, -0.54270),
    float2(0.85641, 0.23054), float2(-0.14498, 0.81347), float2(0.55866, -0.27878),
    float2(0.12817, 0.97917), float2(0.11672, 0.87870), float2(0.44239, 0.88301)
};

struct ShardPassPackedOut {
    float4 Albedo   : SV_Target0;
    float4 Normal   : SV_Target1;
    float4 Material : SV_Target2;
    float2 Velocity : SV_Target3;
};
float2 OctWrapShardPassPacked(float2 v) { return (1.0 - abs(v.yx)) * float2(v.x >= 0 ? 1 : -1, v.y >= 0 ? 1 : -1); }
float2 OctEncodeShardPassPacked(float3 n) {
    n /= (abs(n.x) + abs(n.y) + abs(n.z));
    n.xy = n.z >= 0 ? n.xy : OctWrapShardPassPacked(n.xy);
    return n.xy * 0.5 + 0.5;
}
ShardPassPackedOut MainShardPassPacked(float4 pos : SV_Position, float3 nrm : NORMAL, float2 uv : TEXCOORD0, float4 curClip : TEXCOORD1, float4 prevClip : TEXCOORD2) {
    ShardPassPackedOut o;
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(1.0, 2.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 1.05, albedo.a);
    o.Normal = float4(OctEncodeShardPassPacked(n), saturate(gRoughnessScale * 0.9), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.0, 0.0);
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

struct VsOutTokenPass { float4 pos : SV_Position; float2 uv : TEXCOORD0; };
VsOutTokenPass FullscreenTokenPass(uint id : SV_VertexID) {
    VsOutTokenPass o;
    o.uv = float2((id << 1) & 2, id & 2);
    o.pos = float4(o.uv * float2(2, -2) + float2(-1, 1), 1, 1);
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
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(1.0, 1.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 1.05, albedo.a);
    o.Normal = float4(OctEncodeSocketPass(n), saturate(gRoughnessScale * 1.0), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.0, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
    return o;
}

struct ReplicaPassOut {
    float4 Albedo   : SV_Target0;
    float4 Normal   : SV_Target1;
    float4 Material : SV_Target2;
    float2 Velocity : SV_Target3;
};
float2 OctWrapReplicaPass(float2 v) { return (1.0 - abs(v.yx)) * float2(v.x >= 0 ? 1 : -1, v.y >= 0 ? 1 : -1); }
float2 OctEncodeReplicaPass(float3 n) {
    n /= (abs(n.x) + abs(n.y) + abs(n.z));
    n.xy = n.z >= 0 ? n.xy : OctWrapReplicaPass(n.xy);
    return n.xy * 0.5 + 0.5;
}
ReplicaPassOut MainReplicaPass(float4 pos : SV_Position, float3 nrm : NORMAL, float2 uv : TEXCOORD0, float4 curClip : TEXCOORD1, float4 prevClip : TEXCOORD2) {
    ReplicaPassOut o;
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(2.0, 4.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 1.0, albedo.a);
    o.Normal = float4(OctEncodeReplicaPass(n), saturate(gRoughnessScale * 1.1), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.25, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
    return o;
}

struct VsOutGlyphPassLinear { float4 pos : SV_Position; float2 uv : TEXCOORD0; };
VsOutGlyphPassLinear FullscreenGlyphPassLinear(uint id : SV_VertexID) {
    VsOutGlyphPassLinear o;
    o.uv = float2((id << 1) & 2, id & 2);
    o.pos = float4(o.uv * float2(2, -2) + float2(-1, 1), 0.5, 1);
    return o;
}

struct PixelPassLinearOut {
    float4 Albedo   : SV_Target0;
    float4 Normal   : SV_Target1;
    float4 Material : SV_Target2;
    float2 Velocity : SV_Target3;
};
float2 OctWrapPixelPassLinear(float2 v) { return (1.0 - abs(v.yx)) * float2(v.x >= 0 ? 1 : -1, v.y >= 0 ? 1 : -1); }
float2 OctEncodePixelPassLinear(float3 n) {
    n /= (abs(n.x) + abs(n.y) + abs(n.z));
    n.xy = n.z >= 0 ? n.xy : OctWrapPixelPassLinear(n.xy);
    return n.xy * 0.5 + 0.5;
}
PixelPassLinearOut MainPixelPassLinear(float4 pos : SV_Position, float3 nrm : NORMAL, float2 uv : TEXCOORD0, float4 curClip : TEXCOORD1, float4 prevClip : TEXCOORD2) {
    PixelPassLinearOut o;
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(4.0, 4.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 1.0, albedo.a);
    o.Normal = float4(OctEncodePixelPassLinear(n), saturate(gRoughnessScale * 1.1), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.0, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
    return o;
}

static const float2 kPoisson8668[48] = {
    float2(-0.29161, -0.89829), float2(-0.45515, 0.02319), float2(-0.32981, -0.55099),
    float2(-0.93187, 0.25154), float2(-0.29932, -0.35879), float2(0.84206, 0.01666),
    float2(-0.30336, -0.04877), float2(0.21132, 0.10224), float2(-0.70135, -0.17071),
    float2(0.76976, -0.44006), float2(0.83940, 0.48383), float2(-0.64866, 0.57859),
    float2(0.12940, 0.09874), float2(-0.31521, -0.13844), float2(0.52979, 0.31434),
    float2(-0.85471, -0.38991), float2(0.32615, 0.25373), float2(-0.78175, 0.09519),
    float2(-0.24362, -0.43003), float2(0.50817, -0.61542), float2(0.25632, -0.22283),
    float2(0.07753, 0.01237), float2(-0.05214, 0.76232), float2(-0.63782, -0.21727),
    float2(-0.59655, -0.38012), float2(-0.52275, -0.26910), float2(0.52856, -0.50734),
    float2(0.75681, 0.06837), float2(-0.67939, 0.52553), float2(0.74765, -0.08933),
    float2(0.07257, 0.01215), float2(0.85414, 0.04800), float2(-0.45496, 0.73364),
    float2(0.01687, 0.62589), float2(-0.85361, 0.41896), float2(0.71563, -0.67567),
    float2(-0.68691, -0.32540), float2(-0.93008, -0.26761), float2(-0.18524, 0.32732),
    float2(-0.62381, -0.37370), float2(-0.33147, -0.72764), float2(-0.28896, 0.87377),
    float2(0.23593, -0.29560), float2(-0.77604, -0.04981), float2(0.42804, -0.65751),
    float2(0.47729, 0.20770), float2(-0.78147, -0.49932), float2(-0.10385, 0.28823)
};

static const float2 kPoisson1944[128] = {
    float2(-0.48085, 0.30927), float2(-0.21809, 0.67162), float2(0.63677, 0.64604),
    float2(0.75775, 0.32509), float2(0.30399, 0.88142), float2(-0.47537, -0.53599),
    float2(0.39309, -0.21787), float2(-0.69033, -0.65793), float2(-0.04226, 0.81873),
    float2(0.50526, 0.23417), float2(-0.92378, 0.31988), float2(0.29344, 0.47412),
    float2(-0.24033, -0.18671), float2(-0.39369, 0.17819), float2(0.86301, 0.09480),
    float2(-0.81242, 0.15992), float2(-0.41243, -0.14138), float2(0.15975, -0.17550),
    float2(0.80973, 0.09599), float2(-0.03842, 0.50176), float2(-0.59337, 0.61105),
    float2(-0.79190, -0.53403), float2(-0.71980, -0.21794), float2(-0.78189, 0.29136),
    float2(0.51579, -0.09890), float2(-0.67566, -0.08782), float2(0.34026, 0.17889),
    float2(-0.12780, -0.49297), float2(-0.64014, 0.07844), float2(-0.86635, 0.47293),
    float2(0.24696, -0.71793), float2(-0.79305, -0.36011), float2(0.32025, 0.74922),
    float2(0.43440, -0.45612), float2(-0.63817, -0.27920), float2(-0.43397, -0.53900),
    float2(-0.72974, 0.54802), float2(0.02589, 0.22077), float2(0.42438, -0.02765),
    float2(0.72545, -0.20556), float2(-0.37355, 0.48934), float2(0.03369, -0.08823),
    float2(-0.94353, 0.20402), float2(-0.48081, 0.69055), float2(0.01870, -0.78746),
    float2(-0.23133, -0.05349), float2(-0.58112, 0.24728), float2(-0.07186, -0.27744),
    float2(-0.29242, -0.64683), float2(-0.80587, -0.01217), float2(0.22834, -0.49335),
    float2(0.54399, -0.34983), float2(-0.71681, -0.39098), float2(-0.79764, -0.28963),
    float2(0.69555, -0.61421), float2(-0.35875, 0.81794), float2(0.31612, -0.85416),
    float2(0.17027, -0.54896), float2(0.15372, -0.57264), float2(-0.33062, 0.67259),
    float2(0.44954, 0.66214), float2(0.60682, 0.11946), float2(-0.29083, 0.80974),
    float2(0.63125, -0.45593), float2(-0.72701, -0.24784), float2(-0.11515, -0.45952),
    float2(0.10394, 0.48585), float2(0.48668, 0.70383), float2(0.73517, -0.25183),
    float2(-0.34010, -0.00168), float2(0.09158, -0.29544), float2(0.26290, -0.78540),
    float2(-0.29217, -0.64367), float2(-0.63116, 0.59571), float2(-0.71316, 0.60218),
    float2(0.62604, 0.28710), float2(0.55938, -0.07621), float2(0.66407, 0.55413),
    float2(0.70866, 0.44993), float2(0.60400, -0.71891), float2(0.40244, 0.01145),
    float2(0.65563, -0.62013), float2(0.39203, 0.41532), float2(0.17794, -0.76159),
    float2(-0.71325, -0.32716), float2(-0.32461, -0.52108), float2(0.41171, -0.69461),
    float2(-0.00501, -0.12578), float2(-0.87116, -0.03872), float2(0.67526, 0.22832),
    float2(-0.54389, 0.47510), float2(-0.11855, 0.82076), float2(-0.73328, -0.25230),
    float2(-0.13498, 0.39976), float2(-0.10943, 0.98189), float2(0.89671, 0.09984),
    float2(0.18232, 0.33871), float2(-0.13490, 0.62313), float2(0.19879, 0.92548),
    float2(0.51894, -0.76862), float2(0.76614, -0.03428), float2(-0.14932, 0.21478),
    float2(-0.63402, -0.22245), float2(0.53984, -0.21611), float2(0.77318, 0.13932),
    float2(0.86006, 0.32634), float2(0.12290, 0.46318), float2(-0.86622, 0.22731),
    float2(-0.37834, 0.69999), float2(-0.11597, 0.25554), float2(-0.45079, -0.11808),
    float2(-0.01640, 0.56706), float2(-0.51251, -0.77710), float2(-0.20727, 0.15909),
    float2(0.13574, -0.70249), float2(0.63673, 0.73866), float2(0.03574, -0.91372),
    float2(-0.25133, -0.69076), float2(-0.49584, -0.46121), float2(0.52338, -0.24827),
    float2(-0.58370, 0.12184), float2(-0.64999, 0.52214), float2(-0.11012, 0.34737),
    float2(0.13522, 0.92419), float2(0.19111, -0.18920), float2(-0.00778, -0.81714),
    float2(-0.33945, 0.33492), float2(-0.63456, -0.70196)
};

struct VsOutTicketPassFast { float4 pos : SV_Position; float2 uv : TEXCOORD0; };
VsOutTicketPassFast FullscreenTicketPassFast(uint id : SV_VertexID) {
    VsOutTicketPassFast o;
    o.uv = float2((id << 1) & 2, id & 2);
    o.pos = float4(o.uv * float2(2, -2) + float2(-1, 1), 0.5, 1);
    return o;
}

struct VsOutBucketPassLite { float4 pos : SV_Position; float2 uv : TEXCOORD0; };
VsOutBucketPassLite FullscreenBucketPassLite(uint id : SV_VertexID) {
    VsOutBucketPassLite o;
    o.uv = float2((id << 1) & 2, id & 2);
    o.pos = float4(o.uv * float2(2, -2) + float2(-1, 1), 1, 1);
    return o;
}

struct VsOutBucketPassDense { float4 pos : SV_Position; float2 uv : TEXCOORD0; };
VsOutBucketPassDense FullscreenBucketPassDense(uint id : SV_VertexID) {
    VsOutBucketPassDense o;
    o.uv = float2((id << 1) & 2, id & 2);
    o.pos = float4(o.uv * float2(2, -2) + float2(-1, 1), 1, 1);
    return o;
}

static const float2 kPoisson5286[128] = {
    float2(-0.48120, 0.32681), float2(-0.15345, -0.33404), float2(0.49874, 0.69480),
    float2(-0.96859, 0.17182), float2(-0.15848, -0.69563), float2(0.15058, -0.52382),
    float2(-0.31230, -0.17750), float2(-0.14458, 0.26638), float2(0.49090, -0.63842),
    float2(0.50687, 0.27593), float2(0.13907, -0.71918), float2(0.40635, -0.07694),
    float2(-0.77609, 0.40384), float2(-0.01958, -0.13800), float2(-0.04853, 0.55694),
    float2(0.13134, 0.50533), float2(-0.10542, 0.39070), float2(-0.87653, -0.42768),
    float2(-0.27563, 0.49407), float2(-0.69330, -0.65521), float2(-0.43746, 0.18477),
    float2(-0.39009, -0.30983), float2(-0.15366, 0.93701), float2(0.30740, -0.56650),
    float2(0.73076, 0.13812), float2(0.35012, -0.93620), float2(-0.70001, 0.04440),
    float2(0.12001, 0.28954), float2(-0.44632, 0.62123), float2(-0.57490, -0.43909),
    float2(-0.54037, -0.24528), float2(0.24267, -0.31086), float2(-0.33379, 0.86413),
    float2(0.19620, -0.57389), float2(-0.47569, 0.86877), float2(0.75382, -0.28348),
    float2(-0.23252, -0.83616), float2(0.23609, -0.06298), float2(-0.40680, 0.79040),
    float2(-0.34375, 0.27700), float2(-0.03546, 0.62607), float2(0.91451, -0.18472),
    float2(-0.91164, 0.38907), float2(0.36365, -0.15676), float2(-0.17718, -0.06825),
    float2(0.89473, -0.23258), float2(0.66223, -0.27626), float2(-0.21783, -0.96618),
    float2(-0.56704, -0.45689), float2(0.31528, -0.91489), float2(-0.04767, -0.56434),
    float2(0.19466, 0.14297), float2(0.32573, -0.68018), float2(0.58592, -0.14954),
    float2(-0.37370, 0.73891), float2(0.59555, 0.75436), float2(-0.62385, 0.58595),
    float2(0.36167, -0.66065), float2(-0.34195, -0.23005), float2(-0.64770, -0.56515),
    float2(-0.86633, 0.21229), float2(0.38031, 0.21243), float2(0.06438, 0.01899),
    float2(-0.23389, -0.47430), float2(0.33918, -0.13368), float2(-0.48790, -0.75436),
    float2(0.51188, 0.53447), float2(0.29928, -0.38231), float2(0.71653, 0.11838),
    float2(-0.55303, -0.53110), float2(0.43987, -0.83284), float2(0.70836, 0.00602),
    float2(-0.25819, 0.33586), float2(-0.03770, 0.70257), float2(0.04395, -0.84169),
    float2(-0.50087, -0.59355), float2(-0.74622, -0.63308), float2(-0.76486, -0.44384),
    float2(0.01641, -0.79076), float2(0.32346, 0.59352), float2(0.28736, -0.47307),
    float2(-0.27677, -0.48194), float2(0.46554, 0.53860), float2(-0.40397, 0.02337),
    float2(-0.06998, 0.13363), float2(0.54173, -0.39268), float2(0.37926, -0.48428),
    float2(-0.26039, 0.81955), float2(-0.16418, 0.98580), float2(-0.33184, -0.68351),
    float2(0.90625, 0.40126), float2(-0.62674, 0.32187), float2(-0.70432, 0.22416),
    float2(0.04873, -0.50225), float2(-0.81082, 0.45050), float2(0.69624, 0.57897),
    float2(-0.63051, 0.76875), float2(-0.07450, 0.02249), float2(-0.57567, -0.75399),
    float2(0.01160, -0.91166), float2(-0.52030, -0.55360), float2(0.71314, 0.41759),
    float2(-0.54367, 0.70642), float2(0.26956, -0.35077), float2(-0.08717, -0.51963),
    float2(0.27869, 0.74077), float2(0.28120, -0.51382), float2(0.43233, 0.14415),
    float2(0.40468, 0.33037), float2(-0.77225, 0.52841), float2(-0.70612, 0.30594),
    float2(0.17616, -0.27325), float2(0.48702, -0.35888), float2(0.64145, -0.57672),
    float2(-0.11570, 0.78936), float2(-0.34122, -0.51311), float2(0.42938, -0.68273),
    float2(0.08737, -0.97364), float2(-0.25765, -0.21192), float2(0.09852, 0.92216),
    float2(0.88763, 0.42879), float2(-0.08112, -0.95346), float2(-0.65007, 0.55181),
    float2(-0.43131, 0.72975), float2(0.18832, -0.14881), float2(-0.61943, -0.27684),
    float2(-0.46960, 0.23535), float2(-0.34836, 0.60685)
};

