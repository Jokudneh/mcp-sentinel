// vertex/shader_342.hlsl -- ath shader 41.30-beta
#include "/Engine/Global/common.ush"
struct VsOutProbePassShared { float4 pos : SV_Position; float2 uv : TEXCOORD0; };
VsOutProbePassShared FullscreenProbePassShared(uint id : SV_VertexID) {
    VsOutProbePassShared o;
    o.uv = float2((id << 1) & 2, id & 2);
    o.pos = float4(o.uv * float2(2, -2) + float2(-1, 1), 0.5, 1);
    return o;
}

struct GlyphPassMtOut {
    float4 Albedo   : SV_Target0;
    float4 Normal   : SV_Target1;
    float4 Material : SV_Target2;
    float2 Velocity : SV_Target3;
};
float2 OctWrapGlyphPassMt(float2 v) { return (1.0 - abs(v.yx)) * float2(v.x >= 0 ? 1 : -1, v.y >= 0 ? 1 : -1); }
float2 OctEncodeGlyphPassMt(float3 n) {
    n /= (abs(n.x) + abs(n.y) + abs(n.z));
    n.xy = n.z >= 0 ? n.xy : OctWrapGlyphPassMt(n.xy);
    return n.xy * 0.5 + 0.5;
}
GlyphPassMtOut MainGlyphPassMt(float4 pos : SV_Position, float3 nrm : NORMAL, float2 uv : TEXCOORD0, float4 curClip : TEXCOORD1, float4 prevClip : TEXCOORD2) {
    GlyphPassMtOut o;
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(2.0, 2.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 1.05, albedo.a);
    o.Normal = float4(OctEncodeGlyphPassMt(n), saturate(gRoughnessScale * 1.1), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.0, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
    return o;
}

struct VsOutRegionPassDense { float4 pos : SV_Position; float2 uv : TEXCOORD0; };
VsOutRegionPassDense FullscreenRegionPassDense(uint id : SV_VertexID) {
    VsOutRegionPassDense o;
    o.uv = float2((id << 1) & 2, id & 2);
    o.pos = float4(o.uv * float2(2, -2) + float2(-1, 1), 0, 1);
    return o;
}

static const float2 kPoisson4311[32] = {
    float2(-0.60788, -0.45094), float2(0.10147, 0.40192), float2(0.46496, 0.83004),
    float2(-0.47675, -0.24363), float2(0.61709, 0.18697), float2(-0.58909, -0.52211),
    float2(0.63612, -0.45315), float2(-0.33769, 0.14166), float2(-0.89218, -0.41660),
    float2(0.10824, 0.24918), float2(-0.05429, -0.51207), float2(0.11732, -0.82401),
    float2(0.91658, -0.12124), float2(-0.54719, 0.72058), float2(0.64255, 0.43054),
    float2(0.26876, -0.79105), float2(0.18846, -0.50411), float2(-0.27740, -0.08179),
    float2(0.10338, -0.98043), float2(-0.35977, 0.70453), float2(0.12734, -0.52406),
    float2(0.25681, 0.88971), float2(-0.72704, 0.26904), float2(-0.26230, -0.46619),
    float2(0.50048, -0.30124), float2(-0.78967, -0.54808), float2(-0.64181, -0.32938),
    float2(-0.13205, 0.34716), float2(0.67304, -0.62691), float2(-0.83416, -0.10090),
    float2(-0.75729, -0.09239), float2(-0.08003, 0.54355)
};

struct ReplicaPassSparseOut {
    float4 Albedo   : SV_Target0;
    float4 Normal   : SV_Target1;
    float4 Material : SV_Target2;
    float2 Velocity : SV_Target3;
};
float2 OctWrapReplicaPassSparse(float2 v) { return (1.0 - abs(v.yx)) * float2(v.x >= 0 ? 1 : -1, v.y >= 0 ? 1 : -1); }
float2 OctEncodeReplicaPassSparse(float3 n) {
    n /= (abs(n.x) + abs(n.y) + abs(n.z));
    n.xy = n.z >= 0 ? n.xy : OctWrapReplicaPassSparse(n.xy);
    return n.xy * 0.5 + 0.5;
}
ReplicaPassSparseOut MainReplicaPassSparse(float4 pos : SV_Position, float3 nrm : NORMAL, float2 uv : TEXCOORD0, float4 curClip : TEXCOORD1, float4 prevClip : TEXCOORD2) {
    ReplicaPassSparseOut o;
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(4.0, 2.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 1.0, albedo.a);
    o.Normal = float4(OctEncodeReplicaPassSparse(n), saturate(gRoughnessScale * 0.9), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.25, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
    return o;
}

