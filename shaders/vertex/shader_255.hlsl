// vertex/shader_255.hlsl -- ath shader 41.30-beta
#include "/Engine/Global/common.ush"
struct ChunkPassDenseOut {
    float4 Albedo   : SV_Target0;
    float4 Normal   : SV_Target1;
    float4 Material : SV_Target2;
    float2 Velocity : SV_Target3;
};
float2 OctWrapChunkPassDense(float2 v) { return (1.0 - abs(v.yx)) * float2(v.x >= 0 ? 1 : -1, v.y >= 0 ? 1 : -1); }
float2 OctEncodeChunkPassDense(float3 n) {
    n /= (abs(n.x) + abs(n.y) + abs(n.z));
    n.xy = n.z >= 0 ? n.xy : OctWrapChunkPassDense(n.xy);
    return n.xy * 0.5 + 0.5;
}
ChunkPassDenseOut MainChunkPassDense(float4 pos : SV_Position, float3 nrm : NORMAL, float2 uv : TEXCOORD0, float4 curClip : TEXCOORD1, float4 prevClip : TEXCOORD2) {
    ChunkPassDenseOut o;
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(2.0, 4.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 1.0, albedo.a);
    o.Normal = float4(OctEncodeChunkPassDense(n), saturate(gRoughnessScale * 1.0), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.0, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
    return o;
}

struct CellPassOut {
    float4 Albedo   : SV_Target0;
    float4 Normal   : SV_Target1;
    float4 Material : SV_Target2;
    float2 Velocity : SV_Target3;
};
float2 OctWrapCellPass(float2 v) { return (1.0 - abs(v.yx)) * float2(v.x >= 0 ? 1 : -1, v.y >= 0 ? 1 : -1); }
float2 OctEncodeCellPass(float3 n) {
    n /= (abs(n.x) + abs(n.y) + abs(n.z));
    n.xy = n.z >= 0 ? n.xy : OctWrapCellPass(n.xy);
    return n.xy * 0.5 + 0.5;
}
CellPassOut MainCellPass(float4 pos : SV_Position, float3 nrm : NORMAL, float2 uv : TEXCOORD0, float4 curClip : TEXCOORD1, float4 prevClip : TEXCOORD2) {
    CellPassOut o;
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(1.0, 4.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 0.98, albedo.a);
    o.Normal = float4(OctEncodeCellPass(n), saturate(gRoughnessScale * 0.9), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.25, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
    return o;
}

struct BatchPassStableOut {
    float4 Albedo   : SV_Target0;
    float4 Normal   : SV_Target1;
    float4 Material : SV_Target2;
    float2 Velocity : SV_Target3;
};
float2 OctWrapBatchPassStable(float2 v) { return (1.0 - abs(v.yx)) * float2(v.x >= 0 ? 1 : -1, v.y >= 0 ? 1 : -1); }
float2 OctEncodeBatchPassStable(float3 n) {
    n /= (abs(n.x) + abs(n.y) + abs(n.z));
    n.xy = n.z >= 0 ? n.xy : OctWrapBatchPassStable(n.xy);
    return n.xy * 0.5 + 0.5;
}
BatchPassStableOut MainBatchPassStable(float4 pos : SV_Position, float3 nrm : NORMAL, float2 uv : TEXCOORD0, float4 curClip : TEXCOORD1, float4 prevClip : TEXCOORD2) {
    BatchPassStableOut o;
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(4.0, 1.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 1.0, albedo.a);
    o.Normal = float4(OctEncodeBatchPassStable(n), saturate(gRoughnessScale * 1.1), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.0, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
    return o;
}

struct VsOutFramePass { float4 pos : SV_Position; float2 uv : TEXCOORD0; };
VsOutFramePass FullscreenFramePass(uint id : SV_VertexID) {
    VsOutFramePass o;
    o.uv = float2((id << 1) & 2, id & 2);
    o.pos = float4(o.uv * float2(2, -2) + float2(-1, 1), 1, 1);
    return o;
}

struct VsOutSpanPassShared { float4 pos : SV_Position; float2 uv : TEXCOORD0; };
VsOutSpanPassShared FullscreenSpanPassShared(uint id : SV_VertexID) {
    VsOutSpanPassShared o;
    o.uv = float2((id << 1) & 2, id & 2);
    o.pos = float4(o.uv * float2(2, -2) + float2(-1, 1), 0.5, 1);
    return o;
}

static const float2 kPoisson3115[96] = {
    float2(0.51439, -0.42994), float2(-0.21427, -0.32517), float2(0.96436, -0.05770),
    float2(0.09068, -0.22362), float2(-0.93917, -0.33403), float2(0.27603, 0.40232),
    float2(0.91102, 0.16938), float2(0.28680, 0.02277), float2(-0.55847, -0.50817),
    float2(0.29232, -0.09457), float2(-0.25516, -0.01171), float2(-0.06767, 0.60374),
    float2(-0.33529, -0.89588), float2(0.11548, 0.65097), float2(0.49656, 0.62913),
    float2(-0.36784, -0.82172), float2(0.00026, -0.38281), float2(0.42000, -0.77018),
    float2(-0.33455, 0.08486), float2(0.12314, -0.61468), float2(-0.01684, 0.75905),
    float2(0.04012, 0.59196), float2(-0.27824, -0.50215), float2(0.69529, 0.69468),
    float2(0.03513, -0.01079), float2(0.41687, 0.64017), float2(0.44932, -0.78776),
    float2(-0.25173, -0.25085), float2(-0.16987, 0.13419), float2(0.38496, -0.70364),
    float2(-0.87469, -0.48196), float2(-0.02787, -0.64278), float2(-0.32983, -0.67072),
    float2(0.74115, -0.04473), float2(-0.89186, -0.19636), float2(0.88230, 0.07981),
    float2(-0.38007, -0.85590), float2(0.62604, -0.06604), float2(-0.47632, -0.69729),
    float2(0.24813, -0.26624), float2(-0.41409, -0.68807), float2(0.74428, 0.32128),
    float2(0.90788, -0.22067), float2(-0.30243, -0.54195), float2(-0.31613, -0.90218),
    float2(0.71572, 0.13335), float2(-0.55071, -0.77207), float2(-0.25714, 0.70912),
    float2(0.44267, 0.31074), float2(-0.63132, -0.34095), float2(-0.96913, -0.22702),
    float2(0.97286, -0.03181), float2(0.97851, 0.15781), float2(0.10969, -0.53175),
    float2(-0.38706, 0.52564), float2(0.80093, 0.42962), float2(-0.06320, -0.31983),
    float2(-0.37103, -0.15917), float2(0.06726, 0.54322), float2(0.35709, 0.08093),
    float2(-0.96004, 0.06604), float2(0.08498, -0.61954), float2(0.78717, 0.53966),
    float2(0.22850, 0.64300), float2(-0.30100, 0.60453), float2(-0.01449, 0.44684),
    float2(0.71445, -0.67189), float2(-0.64422, 0.55609), float2(-0.23475, 0.08357),
    float2(0.45000, -0.63412), float2(-0.78831, -0.12219), float2(-0.07881, 0.67091),
    float2(0.11745, -0.39473), float2(0.60963, -0.12204), float2(0.26124, -0.67608),
    float2(-0.29278, 0.58783), float2(0.24148, 0.22203), float2(-0.75283, 0.55310),
    float2(0.62786, 0.42068), float2(0.60459, 0.37885), float2(0.03943, 0.98399),
    float2(-0.53460, 0.17223), float2(0.65974, -0.53859), float2(0.16951, -0.55095),
    float2(-0.02242, 0.80694), float2(0.52844, 0.02194), float2(0.05775, 0.11048),
    float2(-0.85426, -0.32890), float2(-0.27863, -0.23986), float2(-0.10946, 0.60211),
    float2(-0.04748, -0.45488), float2(0.12315, -0.58949), float2(-0.40786, -0.75783),
    float2(-0.65960, 0.57087), float2(-0.72804, -0.08575), float2(0.64780, 0.67409)
};

struct VsOutPixelPass { float4 pos : SV_Position; float2 uv : TEXCOORD0; };
VsOutPixelPass FullscreenPixelPass(uint id : SV_VertexID) {
    VsOutPixelPass o;
    o.uv = float2((id << 1) & 2, id & 2);
    o.pos = float4(o.uv * float2(2, -2) + float2(-1, 1), 0.5, 1);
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
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(1.0, 4.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 1.0, albedo.a);
    o.Normal = float4(OctEncodeBonePass(n), saturate(gRoughnessScale * 1.1), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.0, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
    return o;
}

struct VsOutSocketPass { float4 pos : SV_Position; float2 uv : TEXCOORD0; };
VsOutSocketPass FullscreenSocketPass(uint id : SV_VertexID) {
    VsOutSocketPass o;
    o.uv = float2((id << 1) & 2, id & 2);
    o.pos = float4(o.uv * float2(2, -2) + float2(-1, 1), 1, 1);
    return o;
}

struct VsOutChannelPassMt { float4 pos : SV_Position; float2 uv : TEXCOORD0; };
VsOutChannelPassMt FullscreenChannelPassMt(uint id : SV_VertexID) {
    VsOutChannelPassMt o;
    o.uv = float2((id << 1) & 2, id & 2);
    o.pos = float4(o.uv * float2(2, -2) + float2(-1, 1), 0.5, 1);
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
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(1.0, 4.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 0.98, albedo.a);
    o.Normal = float4(OctEncodeShardPassLite(n), saturate(gRoughnessScale * 0.9), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.25, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
    return o;
}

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
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(1.0, 4.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 0.98, albedo.a);
    o.Normal = float4(OctEncodeTokenPass(n), saturate(gRoughnessScale * 0.9), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.0, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
    return o;
}

struct VsOutLayerPassLocal { float4 pos : SV_Position; float2 uv : TEXCOORD0; };
VsOutLayerPassLocal FullscreenLayerPassLocal(uint id : SV_VertexID) {
    VsOutLayerPassLocal o;
    o.uv = float2((id << 1) & 2, id & 2);
    o.pos = float4(o.uv * float2(2, -2) + float2(-1, 1), 0.5, 1);
    return o;
}

