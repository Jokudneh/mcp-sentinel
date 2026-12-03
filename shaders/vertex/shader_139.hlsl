// vertex/shader_139.hlsl -- ath shader 41.30-beta
#include "/Engine/Global/common.ush"
struct FencePassOrderedOut {
    float4 Albedo   : SV_Target0;
    float4 Normal   : SV_Target1;
    float4 Material : SV_Target2;
    float2 Velocity : SV_Target3;
};
float2 OctWrapFencePassOrdered(float2 v) { return (1.0 - abs(v.yx)) * float2(v.x >= 0 ? 1 : -1, v.y >= 0 ? 1 : -1); }
float2 OctEncodeFencePassOrdered(float3 n) {
    n /= (abs(n.x) + abs(n.y) + abs(n.z));
    n.xy = n.z >= 0 ? n.xy : OctWrapFencePassOrdered(n.xy);
    return n.xy * 0.5 + 0.5;
}
FencePassOrderedOut MainFencePassOrdered(float4 pos : SV_Position, float3 nrm : NORMAL, float2 uv : TEXCOORD0, float4 curClip : TEXCOORD1, float4 prevClip : TEXCOORD2) {
    FencePassOrderedOut o;
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(2.0, 2.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 0.98, albedo.a);
    o.Normal = float4(OctEncodeFencePassOrdered(n), saturate(gRoughnessScale * 1.0), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.25, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
    return o;
}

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
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(2.0, 1.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 1.0, albedo.a);
    o.Normal = float4(OctEncodeChannelPass(n), saturate(gRoughnessScale * 0.9), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.25, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
    return o;
}

struct EntryPassOut {
    float4 Albedo   : SV_Target0;
    float4 Normal   : SV_Target1;
    float4 Material : SV_Target2;
    float2 Velocity : SV_Target3;
};
float2 OctWrapEntryPass(float2 v) { return (1.0 - abs(v.yx)) * float2(v.x >= 0 ? 1 : -1, v.y >= 0 ? 1 : -1); }
float2 OctEncodeEntryPass(float3 n) {
    n /= (abs(n.x) + abs(n.y) + abs(n.z));
    n.xy = n.z >= 0 ? n.xy : OctWrapEntryPass(n.xy);
    return n.xy * 0.5 + 0.5;
}
EntryPassOut MainEntryPass(float4 pos : SV_Position, float3 nrm : NORMAL, float2 uv : TEXCOORD0, float4 curClip : TEXCOORD1, float4 prevClip : TEXCOORD2) {
    EntryPassOut o;
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(4.0, 4.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 1.05, albedo.a);
    o.Normal = float4(OctEncodeEntryPass(n), saturate(gRoughnessScale * 0.9), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.25, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
    return o;
}

struct FencePassSparseOut {
    float4 Albedo   : SV_Target0;
    float4 Normal   : SV_Target1;
    float4 Material : SV_Target2;
    float2 Velocity : SV_Target3;
};
float2 OctWrapFencePassSparse(float2 v) { return (1.0 - abs(v.yx)) * float2(v.x >= 0 ? 1 : -1, v.y >= 0 ? 1 : -1); }
float2 OctEncodeFencePassSparse(float3 n) {
    n /= (abs(n.x) + abs(n.y) + abs(n.z));
    n.xy = n.z >= 0 ? n.xy : OctWrapFencePassSparse(n.xy);
    return n.xy * 0.5 + 0.5;
}
FencePassSparseOut MainFencePassSparse(float4 pos : SV_Position, float3 nrm : NORMAL, float2 uv : TEXCOORD0, float4 curClip : TEXCOORD1, float4 prevClip : TEXCOORD2) {
    FencePassSparseOut o;
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(4.0, 4.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 1.0, albedo.a);
    o.Normal = float4(OctEncodeFencePassSparse(n), saturate(gRoughnessScale * 1.1), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.0, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
    return o;
}

struct VsOutAnchorPass { float4 pos : SV_Position; float2 uv : TEXCOORD0; };
VsOutAnchorPass FullscreenAnchorPass(uint id : SV_VertexID) {
    VsOutAnchorPass o;
    o.uv = float2((id << 1) & 2, id & 2);
    o.pos = float4(o.uv * float2(2, -2) + float2(-1, 1), 0.5, 1);
    return o;
}

struct VsOutEpochPass { float4 pos : SV_Position; float2 uv : TEXCOORD0; };
VsOutEpochPass FullscreenEpochPass(uint id : SV_VertexID) {
    VsOutEpochPass o;
    o.uv = float2((id << 1) & 2, id & 2);
    o.pos = float4(o.uv * float2(2, -2) + float2(-1, 1), 1, 1);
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
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(2.0, 2.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 1.0, albedo.a);
    o.Normal = float4(OctEncodeSlotPass(n), saturate(gRoughnessScale * 1.1), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.25, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
    return o;
}

struct VsOutTicketPass { float4 pos : SV_Position; float2 uv : TEXCOORD0; };
VsOutTicketPass FullscreenTicketPass(uint id : SV_VertexID) {
    VsOutTicketPass o;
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
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(4.0, 1.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 0.98, albedo.a);
    o.Normal = float4(OctEncodeInputPass(n), saturate(gRoughnessScale * 0.9), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.25, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
    return o;
}

static const float2 kPoissonFDB9[96] = {
    float2(-0.38505, -0.56776), float2(0.01924, 0.57637), float2(-0.69620, -0.45419),
    float2(0.02805, -0.11539), float2(-0.52312, 0.03342), float2(0.25754, 0.22199),
    float2(0.96901, -0.20759), float2(0.29790, 0.90730), float2(0.55393, -0.61804),
    float2(0.35141, -0.60026), float2(-0.66375, -0.64476), float2(-0.06456, 0.29224),
    float2(0.31142, -0.57199), float2(-0.27325, -0.55046), float2(0.35767, 0.76192),
    float2(-0.83212, 0.31371), float2(0.85384, -0.33576), float2(0.51485, 0.51862),
    float2(-0.04274, -0.93007), float2(0.50808, -0.42218), float2(0.12355, 0.93865),
    float2(-0.73726, 0.35611), float2(-0.26788, -0.87501), float2(-0.19406, -0.58237),
    float2(-0.35354, -0.35826), float2(0.35847, -0.32211), float2(0.75105, -0.61777),
    float2(-0.52324, 0.16850), float2(-0.22076, 0.38938), float2(0.16961, 0.44882),
    float2(-0.24235, -0.57058), float2(0.96490, 0.14872), float2(-0.73615, -0.12694),
    float2(-0.57688, 0.16689), float2(0.51868, 0.00228), float2(-0.37032, 0.85870),
    float2(0.03111, 0.73933), float2(0.25880, -0.62473), float2(-0.22905, -0.05595),
    float2(-0.75057, 0.44534), float2(0.45738, -0.75910), float2(-0.60494, -0.65110),
    float2(-0.85587, 0.14816), float2(0.53192, 0.51355), float2(0.38003, -0.30823),
    float2(-0.64139, -0.38882), float2(0.80839, -0.52625), float2(0.88683, 0.19037),
    float2(0.75286, -0.08279), float2(0.54133, 0.59546), float2(0.54719, -0.03921),
    float2(0.18674, 0.15214), float2(-0.48410, -0.83282), float2(0.78351, -0.56875),
    float2(-0.20815, 0.86759), float2(-0.30506, -0.24851), float2(-0.72369, 0.15365),
    float2(-0.10287, 0.44454), float2(0.61175, -0.50020), float2(0.16700, -0.86113),
    float2(0.06331, -0.27179), float2(0.77040, 0.09192), float2(-0.22598, 0.56565),
    float2(0.71743, 0.44795), float2(0.76149, -0.42727), float2(0.46113, 0.33074),
    float2(0.40853, -0.02162), float2(-0.17014, -0.65017), float2(0.38620, -0.31173),
    float2(-0.63193, -0.32381), float2(0.83596, -0.40836), float2(-0.67793, -0.69180),
    float2(-0.14049, -0.79385), float2(0.88442, 0.18616), float2(0.92871, -0.11018),
    float2(-0.47591, 0.36416), float2(0.09994, 0.51754), float2(0.24372, -0.84547),
    float2(-0.83642, -0.31118), float2(-0.27750, -0.60114), float2(-0.23825, -0.64470),
    float2(-0.41836, 0.11653), float2(0.53550, -0.51890), float2(-0.13009, -0.71397),
    float2(-0.24104, -0.35218), float2(-0.43714, 0.84050), float2(-0.55542, -0.71077),
    float2(0.37243, 0.28206), float2(0.27267, 0.62924), float2(0.85080, 0.03924),
    float2(0.23909, -0.74703), float2(-0.46308, 0.78223), float2(0.61837, 0.32083),
    float2(0.13378, 0.22835), float2(-0.25994, 0.57041), float2(0.14930, 0.34286)
};

