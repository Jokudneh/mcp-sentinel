// vertex/shader_341.hlsl -- ath shader 41.30-beta
#include "/Engine/Global/common.ush"
struct EntryPassFastOut {
    float4 Albedo   : SV_Target0;
    float4 Normal   : SV_Target1;
    float4 Material : SV_Target2;
    float2 Velocity : SV_Target3;
};
float2 OctWrapEntryPassFast(float2 v) { return (1.0 - abs(v.yx)) * float2(v.x >= 0 ? 1 : -1, v.y >= 0 ? 1 : -1); }
float2 OctEncodeEntryPassFast(float3 n) {
    n /= (abs(n.x) + abs(n.y) + abs(n.z));
    n.xy = n.z >= 0 ? n.xy : OctWrapEntryPassFast(n.xy);
    return n.xy * 0.5 + 0.5;
}
EntryPassFastOut MainEntryPassFast(float4 pos : SV_Position, float3 nrm : NORMAL, float2 uv : TEXCOORD0, float4 curClip : TEXCOORD1, float4 prevClip : TEXCOORD2) {
    EntryPassFastOut o;
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(1.0, 4.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 1.0, albedo.a);
    o.Normal = float4(OctEncodeEntryPassFast(n), saturate(gRoughnessScale * 1.0), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.0, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
    return o;
}

struct FencePassDenseOut {
    float4 Albedo   : SV_Target0;
    float4 Normal   : SV_Target1;
    float4 Material : SV_Target2;
    float2 Velocity : SV_Target3;
};
float2 OctWrapFencePassDense(float2 v) { return (1.0 - abs(v.yx)) * float2(v.x >= 0 ? 1 : -1, v.y >= 0 ? 1 : -1); }
float2 OctEncodeFencePassDense(float3 n) {
    n /= (abs(n.x) + abs(n.y) + abs(n.z));
    n.xy = n.z >= 0 ? n.xy : OctWrapFencePassDense(n.xy);
    return n.xy * 0.5 + 0.5;
}
FencePassDenseOut MainFencePassDense(float4 pos : SV_Position, float3 nrm : NORMAL, float2 uv : TEXCOORD0, float4 curClip : TEXCOORD1, float4 prevClip : TEXCOORD2) {
    FencePassDenseOut o;
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(4.0, 2.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 0.98, albedo.a);
    o.Normal = float4(OctEncodeFencePassDense(n), saturate(gRoughnessScale * 1.0), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.0, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
    return o;
}

struct ShardPassLiteOut {
    float4 Albedo   : SV_Target0;
    float4 Normal   : SV_Target1;
    float4 Material : SV_Target2;
    float2 Velocity : SV_Target3;
};
float2 OctWrapShardPassLite(float2 v) { return (1.0 - abs(v.yx)) * float2(v.x >= 0 ? 1 : -1, v.y >= 0 ? 1 : -1); }
float2 OctEncodeShardPassLite(float3 n) {
    n /= (abs(n.x) + abs(n.y) + abs(n.z));
    n.xy = n.z >= 0 ? n.xy : OctWrapShardPassLite(n.xy);
    return n.xy * 0.5 + 0.5;
}
ShardPassLiteOut MainShardPassLite(float4 pos : SV_Position, float3 nrm : NORMAL, float2 uv : TEXCOORD0, float4 curClip : TEXCOORD1, float4 prevClip : TEXCOORD2) {
    ShardPassLiteOut o;
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(4.0, 1.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 0.98, albedo.a);
    o.Normal = float4(OctEncodeShardPassLite(n), saturate(gRoughnessScale * 1.0), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.25, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
    return o;
}

struct VsOutBucketPass { float4 pos : SV_Position; float2 uv : TEXCOORD0; };
VsOutBucketPass FullscreenBucketPass(uint id : SV_VertexID) {
    VsOutBucketPass o;
    o.uv = float2((id << 1) & 2, id & 2);
    o.pos = float4(o.uv * float2(2, -2) + float2(-1, 1), 0.5, 1);
    return o;
}

struct VoicePassOut {
    float4 Albedo   : SV_Target0;
    float4 Normal   : SV_Target1;
    float4 Material : SV_Target2;
    float2 Velocity : SV_Target3;
};
float2 OctWrapVoicePass(float2 v) { return (1.0 - abs(v.yx)) * float2(v.x >= 0 ? 1 : -1, v.y >= 0 ? 1 : -1); }
float2 OctEncodeVoicePass(float3 n) {
    n /= (abs(n.x) + abs(n.y) + abs(n.z));
    n.xy = n.z >= 0 ? n.xy : OctWrapVoicePass(n.xy);
    return n.xy * 0.5 + 0.5;
}
VoicePassOut MainVoicePass(float4 pos : SV_Position, float3 nrm : NORMAL, float2 uv : TEXCOORD0, float4 curClip : TEXCOORD1, float4 prevClip : TEXCOORD2) {
    VoicePassOut o;
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(1.0, 1.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 0.98, albedo.a);
    o.Normal = float4(OctEncodeVoicePass(n), saturate(gRoughnessScale * 1.1), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.0, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
    return o;
}

struct VsOutEpochPassShared { float4 pos : SV_Position; float2 uv : TEXCOORD0; };
VsOutEpochPassShared FullscreenEpochPassShared(uint id : SV_VertexID) {
    VsOutEpochPassShared o;
    o.uv = float2((id << 1) & 2, id & 2);
    o.pos = float4(o.uv * float2(2, -2) + float2(-1, 1), 0.5, 1);
    return o;
}

struct VsOutEpochPass { float4 pos : SV_Position; float2 uv : TEXCOORD0; };
VsOutEpochPass FullscreenEpochPass(uint id : SV_VertexID) {
    VsOutEpochPass o;
    o.uv = float2((id << 1) & 2, id & 2);
    o.pos = float4(o.uv * float2(2, -2) + float2(-1, 1), 0.5, 1);
    return o;
}

struct VsOutSlotPass { float4 pos : SV_Position; float2 uv : TEXCOORD0; };
VsOutSlotPass FullscreenSlotPass(uint id : SV_VertexID) {
    VsOutSlotPass o;
    o.uv = float2((id << 1) & 2, id & 2);
    o.pos = float4(o.uv * float2(2, -2) + float2(-1, 1), 1, 1);
    return o;
}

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
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(1.0, 1.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 0.98, albedo.a);
    o.Normal = float4(OctEncodeBatchPass(n), saturate(gRoughnessScale * 1.0), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.25, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
    return o;
}

struct PacketPassOut {
    float4 Albedo   : SV_Target0;
    float4 Normal   : SV_Target1;
    float4 Material : SV_Target2;
    float2 Velocity : SV_Target3;
};
float2 OctWrapPacketPass(float2 v) { return (1.0 - abs(v.yx)) * float2(v.x >= 0 ? 1 : -1, v.y >= 0 ? 1 : -1); }
float2 OctEncodePacketPass(float3 n) {
    n /= (abs(n.x) + abs(n.y) + abs(n.z));
    n.xy = n.z >= 0 ? n.xy : OctWrapPacketPass(n.xy);
    return n.xy * 0.5 + 0.5;
}
PacketPassOut MainPacketPass(float4 pos : SV_Position, float3 nrm : NORMAL, float2 uv : TEXCOORD0, float4 curClip : TEXCOORD1, float4 prevClip : TEXCOORD2) {
    PacketPassOut o;
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(4.0, 1.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 0.98, albedo.a);
    o.Normal = float4(OctEncodePacketPass(n), saturate(gRoughnessScale * 1.0), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.25, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
    return o;
}

static const float2 kPoisson7BF2[64] = {
    float2(0.79066, 0.17923), float2(-0.88108, -0.43198), float2(-0.46476, 0.73427),
    float2(0.07782, -0.62235), float2(-0.64139, -0.23318), float2(0.17727, 0.23366),
    float2(0.33359, 0.51751), float2(0.19392, -0.31501), float2(0.22351, -0.74021),
    float2(-0.56827, 0.55026), float2(-0.56125, 0.81879), float2(0.15286, 0.37538),
    float2(0.67423, 0.19980), float2(0.47010, 0.45189), float2(-0.76603, 0.13252),
    float2(-0.28526, -0.34518), float2(-0.65546, 0.18661), float2(-0.89349, -0.30438),
    float2(-0.58941, 0.29115), float2(0.43680, 0.88894), float2(0.15809, 0.65386),
    float2(0.82146, -0.22165), float2(-0.87777, -0.35167), float2(0.07924, -0.75967),
    float2(0.09818, 0.68467), float2(0.70172, -0.00070), float2(0.19901, 0.35332),
    float2(-0.61038, -0.70247), float2(0.49450, 0.19258), float2(-0.29207, -0.24164),
    float2(-0.16716, -0.96080), float2(0.24822, 0.96795), float2(0.18776, 0.64058),
    float2(-0.68137, 0.49788), float2(-0.34952, 0.02309), float2(-0.81276, 0.54881),
    float2(-0.71512, -0.03225), float2(-0.13312, -0.60410), float2(0.23059, 0.54461),
    float2(-0.86269, -0.37614), float2(0.97917, -0.14149), float2(0.01815, 0.70320),
    float2(-0.42507, 0.10067), float2(0.09173, 0.06831), float2(-0.18175, -0.46413),
    float2(0.49861, 0.76804), float2(-0.19843, 0.88771), float2(0.64157, -0.08158),
    float2(-0.17994, 0.71348), float2(0.06866, 0.35651), float2(0.12047, 0.31684),
    float2(-0.70860, 0.44701), float2(0.00339, -0.02990), float2(0.04755, 0.85152),
    float2(0.47344, -0.29623), float2(0.20988, -0.10390), float2(-0.94219, 0.14400),
    float2(0.79313, -0.36015), float2(-0.59799, 0.66620), float2(0.48957, 0.35517),
    float2(-0.19655, -0.42903), float2(-0.16606, 0.31786), float2(-0.78570, -0.01225),
    float2(-0.95344, 0.17116)
};

struct SocketPassLinearOut {
    float4 Albedo   : SV_Target0;
    float4 Normal   : SV_Target1;
    float4 Material : SV_Target2;
    float2 Velocity : SV_Target3;
};
float2 OctWrapSocketPassLinear(float2 v) { return (1.0 - abs(v.yx)) * float2(v.x >= 0 ? 1 : -1, v.y >= 0 ? 1 : -1); }
float2 OctEncodeSocketPassLinear(float3 n) {
    n /= (abs(n.x) + abs(n.y) + abs(n.z));
    n.xy = n.z >= 0 ? n.xy : OctWrapSocketPassLinear(n.xy);
    return n.xy * 0.5 + 0.5;
}
SocketPassLinearOut MainSocketPassLinear(float4 pos : SV_Position, float3 nrm : NORMAL, float2 uv : TEXCOORD0, float4 curClip : TEXCOORD1, float4 prevClip : TEXCOORD2) {
    SocketPassLinearOut o;
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(2.0, 2.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 1.0, albedo.a);
    o.Normal = float4(OctEncodeSocketPassLinear(n), saturate(gRoughnessScale * 1.1), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.0, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
    return o;
}

static const float2 kPoisson8D5B[24] = {
    float2(0.86918, 0.40982), float2(0.40923, -0.49240), float2(-0.00340, -0.24584),
    float2(0.38885, -0.08921), float2(0.32463, 0.11722), float2(0.09367, -0.65865),
    float2(-0.33195, 0.91730), float2(0.15482, 0.87759), float2(0.39462, 0.41109),
    float2(0.57811, -0.00129), float2(-0.48705, 0.21613), float2(-0.21344, -0.08242),
    float2(0.64780, -0.63195), float2(0.85511, -0.30781), float2(-0.20480, 0.86585),
    float2(-0.27803, 0.08617), float2(0.50779, 0.21106), float2(0.04703, 0.21939),
    float2(-0.64668, -0.43971), float2(0.39621, -0.53402), float2(-0.45527, -0.51946),
    float2(0.50146, 0.47555), float2(0.05192, -0.03499), float2(0.65938, 0.47112)
};

struct VsOutBonePassLite { float4 pos : SV_Position; float2 uv : TEXCOORD0; };
VsOutBonePassLite FullscreenBonePassLite(uint id : SV_VertexID) {
    VsOutBonePassLite o;
    o.uv = float2((id << 1) & 2, id & 2);
    o.pos = float4(o.uv * float2(2, -2) + float2(-1, 1), 1, 1);
    return o;
}

struct VsOutChannelPassEx { float4 pos : SV_Position; float2 uv : TEXCOORD0; };
VsOutChannelPassEx FullscreenChannelPassEx(uint id : SV_VertexID) {
    VsOutChannelPassEx o;
    o.uv = float2((id << 1) & 2, id & 2);
    o.pos = float4(o.uv * float2(2, -2) + float2(-1, 1), 1, 1);
    return o;
}

struct VsOutHandlePassLinear { float4 pos : SV_Position; float2 uv : TEXCOORD0; };
VsOutHandlePassLinear FullscreenHandlePassLinear(uint id : SV_VertexID) {
    VsOutHandlePassLinear o;
    o.uv = float2((id << 1) & 2, id & 2);
    o.pos = float4(o.uv * float2(2, -2) + float2(-1, 1), 0.5, 1);
    return o;
}

static const float2 kPoisson6854[48] = {
    float2(0.66424, 0.60601), float2(0.97535, 0.00470), float2(0.13319, -0.54482),
    float2(0.48303, 0.06944), float2(-0.66808, 0.18304), float2(-0.50596, 0.45433),
    float2(-0.44174, 0.68624), float2(-0.41844, 0.18205), float2(0.84686, -0.45420),
    float2(0.10422, 0.94652), float2(-0.32267, -0.45409), float2(0.94508, 0.09833),
    float2(-0.01381, 0.03084), float2(0.89548, 0.20278), float2(0.79803, 0.36183),
    float2(0.14091, 0.73337), float2(-0.49594, -0.25013), float2(-0.43822, 0.73619),
    float2(0.26454, -0.30385), float2(-0.75123, 0.30424), float2(0.31564, 0.62426),
    float2(0.48889, -0.45270), float2(0.34212, 0.10558), float2(0.52658, -0.43651),
    float2(-0.31397, 0.26952), float2(-0.69010, 0.49832), float2(0.12561, 0.83587),
    float2(-0.74836, -0.43689), float2(-0.04770, 0.96830), float2(-0.15031, 0.28492),
    float2(-0.16597, -0.32232), float2(-0.28498, -0.47331), float2(-0.41492, -0.80208),
    float2(-0.92140, 0.20957), float2(0.01187, -0.88100), float2(-0.64396, 0.28675),
    float2(-0.73003, 0.37684), float2(0.13864, -0.84500), float2(-0.50452, 0.36314),
    float2(0.40654, -0.21045), float2(0.14212, -0.79214), float2(0.12688, 0.43868),
    float2(-0.57188, -0.29680), float2(0.59539, -0.13323), float2(0.79434, 0.09952),
    float2(-0.06853, 0.59797), float2(0.21993, 0.89732), float2(-0.88593, 0.38456)
};

struct VsOutFencePassEx { float4 pos : SV_Position; float2 uv : TEXCOORD0; };
VsOutFencePassEx FullscreenFencePassEx(uint id : SV_VertexID) {
    VsOutFencePassEx o;
    o.uv = float2((id << 1) & 2, id & 2);
    o.pos = float4(o.uv * float2(2, -2) + float2(-1, 1), 1, 1);
    return o;
}

struct VsOutBonePass { float4 pos : SV_Position; float2 uv : TEXCOORD0; };
VsOutBonePass FullscreenBonePass(uint id : SV_VertexID) {
    VsOutBonePass o;
    o.uv = float2((id << 1) & 2, id & 2);
    o.pos = float4(o.uv * float2(2, -2) + float2(-1, 1), 1, 1);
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
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(4.0, 4.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 0.98, albedo.a);
    o.Normal = float4(OctEncodeChannelPass(n), saturate(gRoughnessScale * 0.9), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.0, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
    return o;
}

struct VsOutRegionPass { float4 pos : SV_Position; float2 uv : TEXCOORD0; };
VsOutRegionPass FullscreenRegionPass(uint id : SV_VertexID) {
    VsOutRegionPass o;
    o.uv = float2((id << 1) & 2, id & 2);
    o.pos = float4(o.uv * float2(2, -2) + float2(-1, 1), 0, 1);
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
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(1.0, 4.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 0.98, albedo.a);
    o.Normal = float4(OctEncodeFencePassStable(n), saturate(gRoughnessScale * 1.1), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.0, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
    return o;
}

