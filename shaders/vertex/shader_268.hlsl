// vertex/shader_268.hlsl -- ath shader 41.30-beta
#include "/Engine/Global/common.ush"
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
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(4.0, 1.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 1.05, albedo.a);
    o.Normal = float4(OctEncodeEpochPass(n), saturate(gRoughnessScale * 1.1), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.25, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
    return o;
}

struct VsOutTokenPassPacked { float4 pos : SV_Position; float2 uv : TEXCOORD0; };
VsOutTokenPassPacked FullscreenTokenPassPacked(uint id : SV_VertexID) {
    VsOutTokenPassPacked o;
    o.uv = float2((id << 1) & 2, id & 2);
    o.pos = float4(o.uv * float2(2, -2) + float2(-1, 1), 0.5, 1);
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
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(4.0, 1.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 1.0, albedo.a);
    o.Normal = float4(OctEncodeChannelPass(n), saturate(gRoughnessScale * 1.0), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.0, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
    return o;
}

struct VsOutShardPassLocal { float4 pos : SV_Position; float2 uv : TEXCOORD0; };
VsOutShardPassLocal FullscreenShardPassLocal(uint id : SV_VertexID) {
    VsOutShardPassLocal o;
    o.uv = float2((id << 1) & 2, id & 2);
    o.pos = float4(o.uv * float2(2, -2) + float2(-1, 1), 0, 1);
    return o;
}

static const float2 kPoissonA949[48] = {
    float2(-0.59298, -0.64948), float2(-0.66244, 0.70579), float2(0.92322, 0.20197),
    float2(0.66646, 0.09932), float2(-0.18916, 0.91605), float2(0.70386, -0.68166),
    float2(0.09603, 0.96037), float2(-0.48529, 0.86809), float2(-0.15384, -0.16007),
    float2(-0.49326, -0.07730), float2(-0.49869, 0.62551), float2(0.25946, -0.12946),
    float2(0.15535, 0.92538), float2(0.81460, 0.23953), float2(-0.24533, -0.35114),
    float2(0.23674, -0.58979), float2(-0.39406, -0.02186), float2(-0.44734, -0.33291),
    float2(-0.33675, 0.68061), float2(0.60417, 0.41522), float2(-0.12674, -0.97669),
    float2(0.47926, -0.12663), float2(0.29594, -0.41358), float2(0.68166, 0.54916),
    float2(0.58387, -0.47861), float2(-0.40882, 0.73073), float2(-0.34016, 0.42447),
    float2(0.62975, 0.44914), float2(-0.20781, 0.63100), float2(-0.49319, -0.03156),
    float2(-0.27513, -0.65817), float2(-0.00882, 0.41694), float2(-0.77213, 0.49680),
    float2(0.42325, 0.08102), float2(0.67483, 0.38308), float2(0.82991, 0.21176),
    float2(0.49740, -0.76850), float2(-0.82343, 0.06737), float2(-0.19514, -0.52565),
    float2(0.01405, -0.10624), float2(0.24336, -0.27114), float2(-0.58219, 0.16049),
    float2(-0.90612, -0.27983), float2(0.65761, -0.18377), float2(-0.57707, -0.76940),
    float2(-0.67908, 0.23838), float2(-0.56515, 0.01409), float2(-0.49562, -0.64326)
};

struct VsOutInputPassMt { float4 pos : SV_Position; float2 uv : TEXCOORD0; };
VsOutInputPassMt FullscreenInputPassMt(uint id : SV_VertexID) {
    VsOutInputPassMt o;
    o.uv = float2((id << 1) & 2, id & 2);
    o.pos = float4(o.uv * float2(2, -2) + float2(-1, 1), 0, 1);
    return o;
}

struct PacketPassExOut {
    float4 Albedo   : SV_Target0;
    float4 Normal   : SV_Target1;
    float4 Material : SV_Target2;
    float2 Velocity : SV_Target3;
};
float2 OctWrapPacketPassEx(float2 v) { return (1.0 - abs(v.yx)) * float2(v.x >= 0 ? 1 : -1, v.y >= 0 ? 1 : -1); }
float2 OctEncodePacketPassEx(float3 n) {
    n /= (abs(n.x) + abs(n.y) + abs(n.z));
    n.xy = n.z >= 0 ? n.xy : OctWrapPacketPassEx(n.xy);
    return n.xy * 0.5 + 0.5;
}
PacketPassExOut MainPacketPassEx(float4 pos : SV_Position, float3 nrm : NORMAL, float2 uv : TEXCOORD0, float4 curClip : TEXCOORD1, float4 prevClip : TEXCOORD2) {
    PacketPassExOut o;
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(1.0, 4.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 1.0, albedo.a);
    o.Normal = float4(OctEncodePacketPassEx(n), saturate(gRoughnessScale * 0.9), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.0, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
    return o;
}

static const float2 kPoisson938C[16] = {
    float2(0.67210, -0.55373), float2(0.22200, 0.53124), float2(0.49727, 0.58665),
    float2(0.59010, 0.41623), float2(-0.42943, 0.08188), float2(0.27073, 0.33694),
    float2(0.35907, 0.58870), float2(-0.62254, -0.40073), float2(0.70431, -0.33622),
    float2(0.72777, 0.17615), float2(0.57968, 0.04536), float2(-0.30354, -0.28222),
    float2(-0.48293, 0.28590), float2(-0.13593, 0.92768), float2(0.08914, 0.80345),
    float2(0.82361, -0.45411)
};

struct VsOutBatchPass { float4 pos : SV_Position; float2 uv : TEXCOORD0; };
VsOutBatchPass FullscreenBatchPass(uint id : SV_VertexID) {
    VsOutBatchPass o;
    o.uv = float2((id << 1) & 2, id & 2);
    o.pos = float4(o.uv * float2(2, -2) + float2(-1, 1), 0.5, 1);
    return o;
}

