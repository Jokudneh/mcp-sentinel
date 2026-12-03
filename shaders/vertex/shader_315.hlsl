// vertex/shader_315.hlsl -- ath shader 41.30-beta
#include "/Engine/Global/common.ush"
struct TilePassDenseOut {
    float4 Albedo   : SV_Target0;
    float4 Normal   : SV_Target1;
    float4 Material : SV_Target2;
    float2 Velocity : SV_Target3;
};
float2 OctWrapTilePassDense(float2 v) { return (1.0 - abs(v.yx)) * float2(v.x >= 0 ? 1 : -1, v.y >= 0 ? 1 : -1); }
float2 OctEncodeTilePassDense(float3 n) {
    n /= (abs(n.x) + abs(n.y) + abs(n.z));
    n.xy = n.z >= 0 ? n.xy : OctWrapTilePassDense(n.xy);
    return n.xy * 0.5 + 0.5;
}
TilePassDenseOut MainTilePassDense(float4 pos : SV_Position, float3 nrm : NORMAL, float2 uv : TEXCOORD0, float4 curClip : TEXCOORD1, float4 prevClip : TEXCOORD2) {
    TilePassDenseOut o;
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(2.0, 2.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 0.98, albedo.a);
    o.Normal = float4(OctEncodeTilePassDense(n), saturate(gRoughnessScale * 1.1), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.0, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
    return o;
}

static const float2 kPoisson8EAA[32] = {
    float2(-0.39061, -0.81702), float2(0.79920, -0.02111), float2(-0.72826, 0.34339),
    float2(0.57502, 0.07253), float2(0.90168, -0.38609), float2(-0.19931, -0.64474),
    float2(0.54653, 0.34600), float2(-0.76293, 0.31867), float2(0.66548, -0.04311),
    float2(-0.49780, 0.00329), float2(-0.05802, 0.60574), float2(0.71422, 0.53561),
    float2(0.58524, 0.19833), float2(-0.34864, -0.26612), float2(0.33070, -0.72419),
    float2(0.79730, 0.13828), float2(0.13788, -0.68712), float2(-0.95567, -0.18597),
    float2(-0.56227, -0.54227), float2(0.42417, -0.79650), float2(0.59644, 0.35763),
    float2(-0.07673, 0.10427), float2(0.11966, -0.61902), float2(0.76740, -0.23187),
    float2(-0.28877, -0.15506), float2(0.06164, -0.28915), float2(0.31615, -0.56991),
    float2(0.16305, 0.22001), float2(-0.43654, 0.71491), float2(0.21623, -0.85079),
    float2(-0.58926, 0.65832), float2(0.63601, -0.47706)
};

struct VsOutTilePass { float4 pos : SV_Position; float2 uv : TEXCOORD0; };
VsOutTilePass FullscreenTilePass(uint id : SV_VertexID) {
    VsOutTilePass o;
    o.uv = float2((id << 1) & 2, id & 2);
    o.pos = float4(o.uv * float2(2, -2) + float2(-1, 1), 0.5, 1);
    return o;
}

struct VsOutContactPassLinear { float4 pos : SV_Position; float2 uv : TEXCOORD0; };
VsOutContactPassLinear FullscreenContactPassLinear(uint id : SV_VertexID) {
    VsOutContactPassLinear o;
    o.uv = float2((id << 1) & 2, id & 2);
    o.pos = float4(o.uv * float2(2, -2) + float2(-1, 1), 0, 1);
    return o;
}

struct VsOutSocketPass { float4 pos : SV_Position; float2 uv : TEXCOORD0; };
VsOutSocketPass FullscreenSocketPass(uint id : SV_VertexID) {
    VsOutSocketPass o;
    o.uv = float2((id << 1) & 2, id & 2);
    o.pos = float4(o.uv * float2(2, -2) + float2(-1, 1), 0.5, 1);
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
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(1.0, 1.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 1.0, albedo.a);
    o.Normal = float4(OctEncodePacketPass(n), saturate(gRoughnessScale * 1.0), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.25, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
    return o;
}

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
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(1.0, 2.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 0.98, albedo.a);
    o.Normal = float4(OctEncodeFramePass(n), saturate(gRoughnessScale * 1.0), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.0, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
    return o;
}

struct VsOutEntryPass { float4 pos : SV_Position; float2 uv : TEXCOORD0; };
VsOutEntryPass FullscreenEntryPass(uint id : SV_VertexID) {
    VsOutEntryPass o;
    o.uv = float2((id << 1) & 2, id & 2);
    o.pos = float4(o.uv * float2(2, -2) + float2(-1, 1), 0, 1);
    return o;
}

static const float2 kPoissonF660[64] = {
    float2(0.03876, -0.85889), float2(0.16809, 0.66801), float2(0.01089, 0.19655),
    float2(-0.38469, -0.84728), float2(0.36341, -0.92960), float2(0.54475, 0.30617),
    float2(0.16077, 0.42073), float2(-0.29993, -0.53803), float2(0.73566, -0.31128),
    float2(0.32058, -0.51246), float2(0.95181, 0.19472), float2(0.38379, 0.52727),
    float2(0.43972, 0.06243), float2(-0.25776, 0.48899), float2(0.25980, -0.39917),
    float2(0.15219, 0.33084), float2(-0.11257, 0.09487), float2(0.12421, -0.01981),
    float2(0.04868, 0.53266), float2(-0.11301, -0.92344), float2(0.83482, -0.29563),
    float2(-0.31215, -0.11502), float2(-0.45178, -0.16305), float2(-0.29637, -0.49801),
    float2(0.19929, 0.79259), float2(0.06192, 0.10120), float2(-0.74380, 0.62218),
    float2(0.06766, -0.43885), float2(-0.69894, -0.55864), float2(-0.35396, -0.13917),
    float2(0.30829, -0.22334), float2(0.46218, 0.20433), float2(0.81047, 0.16366),
    float2(-0.22620, -0.17222), float2(0.36901, -0.03392), float2(-0.06966, 0.05841),
    float2(-0.61333, 0.67241), float2(-0.39553, 0.43779), float2(-0.51127, 0.81225),
    float2(-0.68625, 0.45824), float2(-0.27079, 0.37976), float2(0.45018, 0.55556),
    float2(-0.12192, 0.92939), float2(0.41937, -0.24591), float2(0.19113, -0.42419),
    float2(-0.40694, 0.00529), float2(-0.32917, -0.36042), float2(-0.12312, -0.39917),
    float2(0.44922, -0.83684), float2(-0.36023, -0.09957), float2(-0.19707, -0.77481),
    float2(-0.31685, -0.41084), float2(-0.75510, -0.03701), float2(0.08205, -0.52966),
    float2(-0.63446, 0.42619), float2(0.06526, 0.85237), float2(0.04792, 0.95397),
    float2(-0.32937, -0.08893), float2(0.81483, 0.27967), float2(-0.91238, -0.11373),
    float2(-0.32926, 0.65742), float2(0.79319, 0.54454), float2(-0.11348, 0.85229),
    float2(0.64131, 0.18570)
};

