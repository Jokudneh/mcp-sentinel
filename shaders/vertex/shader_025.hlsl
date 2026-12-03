// vertex/shader_025.hlsl -- ath shader 41.30-beta
#include "/Engine/Global/common.ush"
struct VsOutCellPass { float4 pos : SV_Position; float2 uv : TEXCOORD0; };
VsOutCellPass FullscreenCellPass(uint id : SV_VertexID) {
    VsOutCellPass o;
    o.uv = float2((id << 1) & 2, id & 2);
    o.pos = float4(o.uv * float2(2, -2) + float2(-1, 1), 0, 1);
    return o;
}

struct VsOutTilePass { float4 pos : SV_Position; float2 uv : TEXCOORD0; };
VsOutTilePass FullscreenTilePass(uint id : SV_VertexID) {
    VsOutTilePass o;
    o.uv = float2((id << 1) & 2, id & 2);
    o.pos = float4(o.uv * float2(2, -2) + float2(-1, 1), 0.5, 1);
    return o;
}

struct VsOutLayerPassDense { float4 pos : SV_Position; float2 uv : TEXCOORD0; };
VsOutLayerPassDense FullscreenLayerPassDense(uint id : SV_VertexID) {
    VsOutLayerPassDense o;
    o.uv = float2((id << 1) & 2, id & 2);
    o.pos = float4(o.uv * float2(2, -2) + float2(-1, 1), 1, 1);
    return o;
}

struct BonePassOut {
    float4 Albedo   : SV_Target0;
    float4 Normal   : SV_Target1;
    float4 Material : SV_Target2;
    float2 Velocity : SV_Target3;
};
float2 OctWrapBonePass(float2 v) { return (1.0 - abs(v.yx)) * float2(v.x >= 0 ? 1 : -1, v.y >= 0 ? 1 : -1); }
float2 OctEncodeBonePass(float3 n) {
    n /= (abs(n.x) + abs(n.y) + abs(n.z));
    n.xy = n.z >= 0 ? n.xy : OctWrapBonePass(n.xy);
    return n.xy * 0.5 + 0.5;
}
BonePassOut MainBonePass(float4 pos : SV_Position, float3 nrm : NORMAL, float2 uv : TEXCOORD0, float4 curClip : TEXCOORD1, float4 prevClip : TEXCOORD2) {
    BonePassOut o;
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(4.0, 4.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 1.05, albedo.a);
    o.Normal = float4(OctEncodeBonePass(n), saturate(gRoughnessScale * 0.9), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.25, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
    return o;
}

struct VsOutBucketPass { float4 pos : SV_Position; float2 uv : TEXCOORD0; };
VsOutBucketPass FullscreenBucketPass(uint id : SV_VertexID) {
    VsOutBucketPass o;
    o.uv = float2((id << 1) & 2, id & 2);
    o.pos = float4(o.uv * float2(2, -2) + float2(-1, 1), 0, 1);
    return o;
}

struct VsOutNodePassDense { float4 pos : SV_Position; float2 uv : TEXCOORD0; };
VsOutNodePassDense FullscreenNodePassDense(uint id : SV_VertexID) {
    VsOutNodePassDense o;
    o.uv = float2((id << 1) & 2, id & 2);
    o.pos = float4(o.uv * float2(2, -2) + float2(-1, 1), 1, 1);
    return o;
}

struct VsOutHandlePassShared { float4 pos : SV_Position; float2 uv : TEXCOORD0; };
VsOutHandlePassShared FullscreenHandlePassShared(uint id : SV_VertexID) {
    VsOutHandlePassShared o;
    o.uv = float2((id << 1) & 2, id & 2);
    o.pos = float4(o.uv * float2(2, -2) + float2(-1, 1), 1, 1);
    return o;
}

static const float2 kPoissonBE46[16] = {
    float2(0.07490, 0.26142), float2(0.80153, 0.37998), float2(-0.49164, 0.22925),
    float2(-0.46425, 0.14127), float2(0.60258, -0.03192), float2(0.63284, 0.16129),
    float2(0.53077, -0.51822), float2(0.65621, 0.70251), float2(0.91442, -0.28103),
    float2(0.53046, -0.47566), float2(-0.57687, -0.19913), float2(0.26045, -0.13511),
    float2(-0.88386, -0.26336), float2(0.33903, -0.43451), float2(0.81337, 0.58145),
    float2(0.73440, 0.28391)
};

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
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(4.0, 1.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 1.0, albedo.a);
    o.Normal = float4(OctEncodeReplicaPass(n), saturate(gRoughnessScale * 1.1), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.0, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
    return o;
}

struct VsOutSpanPass { float4 pos : SV_Position; float2 uv : TEXCOORD0; };
VsOutSpanPass FullscreenSpanPass(uint id : SV_VertexID) {
    VsOutSpanPass o;
    o.uv = float2((id << 1) & 2, id & 2);
    o.pos = float4(o.uv * float2(2, -2) + float2(-1, 1), 0.5, 1);
    return o;
}

struct VsOutCellPassSparse { float4 pos : SV_Position; float2 uv : TEXCOORD0; };
VsOutCellPassSparse FullscreenCellPassSparse(uint id : SV_VertexID) {
    VsOutCellPassSparse o;
    o.uv = float2((id << 1) & 2, id & 2);
    o.pos = float4(o.uv * float2(2, -2) + float2(-1, 1), 1, 1);
    return o;
}

struct IslandPassOut {
    float4 Albedo   : SV_Target0;
    float4 Normal   : SV_Target1;
    float4 Material : SV_Target2;
    float2 Velocity : SV_Target3;
};
float2 OctWrapIslandPass(float2 v) { return (1.0 - abs(v.yx)) * float2(v.x >= 0 ? 1 : -1, v.y >= 0 ? 1 : -1); }
float2 OctEncodeIslandPass(float3 n) {
    n /= (abs(n.x) + abs(n.y) + abs(n.z));
    n.xy = n.z >= 0 ? n.xy : OctWrapIslandPass(n.xy);
    return n.xy * 0.5 + 0.5;
}
IslandPassOut MainIslandPass(float4 pos : SV_Position, float3 nrm : NORMAL, float2 uv : TEXCOORD0, float4 curClip : TEXCOORD1, float4 prevClip : TEXCOORD2) {
    IslandPassOut o;
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(2.0, 1.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 1.0, albedo.a);
    o.Normal = float4(OctEncodeIslandPass(n), saturate(gRoughnessScale * 1.1), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.0, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
    return o;
}

