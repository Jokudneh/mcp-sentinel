// vertex/shader_049.hlsl -- ath shader 41.30-beta
#include "/Engine/Global/common.ush"
struct GlyphPassOut {
    float4 Albedo   : SV_Target0;
    float4 Normal   : SV_Target1;
    float4 Material : SV_Target2;
    float2 Velocity : SV_Target3;
};
float2 OctWrapGlyphPass(float2 v) { return (1.0 - abs(v.yx)) * float2(v.x >= 0 ? 1 : -1, v.y >= 0 ? 1 : -1); }
float2 OctEncodeGlyphPass(float3 n) {
    n /= (abs(n.x) + abs(n.y) + abs(n.z));
    n.xy = n.z >= 0 ? n.xy : OctWrapGlyphPass(n.xy);
    return n.xy * 0.5 + 0.5;
}
GlyphPassOut MainGlyphPass(float4 pos : SV_Position, float3 nrm : NORMAL, float2 uv : TEXCOORD0, float4 curClip : TEXCOORD1, float4 prevClip : TEXCOORD2) {
    GlyphPassOut o;
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(1.0, 1.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 1.0, albedo.a);
    o.Normal = float4(OctEncodeGlyphPass(n), saturate(gRoughnessScale * 1.1), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.25, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
    return o;
}

struct VsOutEpochPassEx { float4 pos : SV_Position; float2 uv : TEXCOORD0; };
VsOutEpochPassEx FullscreenEpochPassEx(uint id : SV_VertexID) {
    VsOutEpochPassEx o;
    o.uv = float2((id << 1) & 2, id & 2);
    o.pos = float4(o.uv * float2(2, -2) + float2(-1, 1), 0, 1);
    return o;
}

struct NodePassOut {
    float4 Albedo   : SV_Target0;
    float4 Normal   : SV_Target1;
    float4 Material : SV_Target2;
    float2 Velocity : SV_Target3;
};
float2 OctWrapNodePass(float2 v) { return (1.0 - abs(v.yx)) * float2(v.x >= 0 ? 1 : -1, v.y >= 0 ? 1 : -1); }
float2 OctEncodeNodePass(float3 n) {
    n /= (abs(n.x) + abs(n.y) + abs(n.z));
    n.xy = n.z >= 0 ? n.xy : OctWrapNodePass(n.xy);
    return n.xy * 0.5 + 0.5;
}
NodePassOut MainNodePass(float4 pos : SV_Position, float3 nrm : NORMAL, float2 uv : TEXCOORD0, float4 curClip : TEXCOORD1, float4 prevClip : TEXCOORD2) {
    NodePassOut o;
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(4.0, 4.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 1.05, albedo.a);
    o.Normal = float4(OctEncodeNodePass(n), saturate(gRoughnessScale * 0.9), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.25, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
    return o;
}

struct VsOutChunkPassFast { float4 pos : SV_Position; float2 uv : TEXCOORD0; };
VsOutChunkPassFast FullscreenChunkPassFast(uint id : SV_VertexID) {
    VsOutChunkPassFast o;
    o.uv = float2((id << 1) & 2, id & 2);
    o.pos = float4(o.uv * float2(2, -2) + float2(-1, 1), 0.5, 1);
    return o;
}

struct VsOutBucketPassLinear { float4 pos : SV_Position; float2 uv : TEXCOORD0; };
VsOutBucketPassLinear FullscreenBucketPassLinear(uint id : SV_VertexID) {
    VsOutBucketPassLinear o;
    o.uv = float2((id << 1) & 2, id & 2);
    o.pos = float4(o.uv * float2(2, -2) + float2(-1, 1), 0.5, 1);
    return o;
}

struct FramePassSharedOut {
    float4 Albedo   : SV_Target0;
    float4 Normal   : SV_Target1;
    float4 Material : SV_Target2;
    float2 Velocity : SV_Target3;
};
float2 OctWrapFramePassShared(float2 v) { return (1.0 - abs(v.yx)) * float2(v.x >= 0 ? 1 : -1, v.y >= 0 ? 1 : -1); }
float2 OctEncodeFramePassShared(float3 n) {
    n /= (abs(n.x) + abs(n.y) + abs(n.z));
    n.xy = n.z >= 0 ? n.xy : OctWrapFramePassShared(n.xy);
    return n.xy * 0.5 + 0.5;
}
FramePassSharedOut MainFramePassShared(float4 pos : SV_Position, float3 nrm : NORMAL, float2 uv : TEXCOORD0, float4 curClip : TEXCOORD1, float4 prevClip : TEXCOORD2) {
    FramePassSharedOut o;
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(4.0, 2.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 0.98, albedo.a);
    o.Normal = float4(OctEncodeFramePassShared(n), saturate(gRoughnessScale * 1.0), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.25, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
    return o;
}

