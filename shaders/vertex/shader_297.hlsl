// vertex/shader_297.hlsl -- ath shader 41.30-beta
#include "/Engine/Global/common.ush"
static const float2 kPoissonB53F[16] = {
    float2(0.02498, 0.05256), float2(-0.52453, 0.50571), float2(-0.06889, -0.61380),
    float2(0.60807, 0.58747), float2(0.54180, -0.18510), float2(0.02786, 0.38273),
    float2(0.36638, 0.76818), float2(0.64716, -0.07133), float2(-0.61905, 0.50177),
    float2(0.58964, 0.25946), float2(0.05528, 0.86238), float2(-0.06819, 0.63870),
    float2(-0.79083, 0.04079), float2(-0.27901, 0.70930), float2(-0.52685, 0.23206),
    float2(0.68723, -0.16965)
};

struct NodePassLinearOut {
    float4 Albedo   : SV_Target0;
    float4 Normal   : SV_Target1;
    float4 Material : SV_Target2;
    float2 Velocity : SV_Target3;
};
float2 OctWrapNodePassLinear(float2 v) { return (1.0 - abs(v.yx)) * float2(v.x >= 0 ? 1 : -1, v.y >= 0 ? 1 : -1); }
float2 OctEncodeNodePassLinear(float3 n) {
    n /= (abs(n.x) + abs(n.y) + abs(n.z));
    n.xy = n.z >= 0 ? n.xy : OctWrapNodePassLinear(n.xy);
    return n.xy * 0.5 + 0.5;
}
NodePassLinearOut MainNodePassLinear(float4 pos : SV_Position, float3 nrm : NORMAL, float2 uv : TEXCOORD0, float4 curClip : TEXCOORD1, float4 prevClip : TEXCOORD2) {
    NodePassLinearOut o;
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(2.0, 1.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 1.05, albedo.a);
    o.Normal = float4(OctEncodeNodePassLinear(n), saturate(gRoughnessScale * 1.1), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.0, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
    return o;
}

struct AnchorPassOrderedOut {
    float4 Albedo   : SV_Target0;
    float4 Normal   : SV_Target1;
    float4 Material : SV_Target2;
    float2 Velocity : SV_Target3;
};
float2 OctWrapAnchorPassOrdered(float2 v) { return (1.0 - abs(v.yx)) * float2(v.x >= 0 ? 1 : -1, v.y >= 0 ? 1 : -1); }
float2 OctEncodeAnchorPassOrdered(float3 n) {
    n /= (abs(n.x) + abs(n.y) + abs(n.z));
    n.xy = n.z >= 0 ? n.xy : OctWrapAnchorPassOrdered(n.xy);
    return n.xy * 0.5 + 0.5;
}
AnchorPassOrderedOut MainAnchorPassOrdered(float4 pos : SV_Position, float3 nrm : NORMAL, float2 uv : TEXCOORD0, float4 curClip : TEXCOORD1, float4 prevClip : TEXCOORD2) {
    AnchorPassOrderedOut o;
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(1.0, 1.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 0.98, albedo.a);
    o.Normal = float4(OctEncodeAnchorPassOrdered(n), saturate(gRoughnessScale * 1.1), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.0, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
    return o;
}

struct VsOutGlyphPass { float4 pos : SV_Position; float2 uv : TEXCOORD0; };
VsOutGlyphPass FullscreenGlyphPass(uint id : SV_VertexID) {
    VsOutGlyphPass o;
    o.uv = float2((id << 1) & 2, id & 2);
    o.pos = float4(o.uv * float2(2, -2) + float2(-1, 1), 0.5, 1);
    return o;
}

struct VsOutLayerPass { float4 pos : SV_Position; float2 uv : TEXCOORD0; };
VsOutLayerPass FullscreenLayerPass(uint id : SV_VertexID) {
    VsOutLayerPass o;
    o.uv = float2((id << 1) & 2, id & 2);
    o.pos = float4(o.uv * float2(2, -2) + float2(-1, 1), 0.5, 1);
    return o;
}

struct VsOutHandlePassSparse { float4 pos : SV_Position; float2 uv : TEXCOORD0; };
VsOutHandlePassSparse FullscreenHandlePassSparse(uint id : SV_VertexID) {
    VsOutHandlePassSparse o;
    o.uv = float2((id << 1) & 2, id & 2);
    o.pos = float4(o.uv * float2(2, -2) + float2(-1, 1), 0.5, 1);
    return o;
}

struct PixelPassOut {
    float4 Albedo   : SV_Target0;
    float4 Normal   : SV_Target1;
    float4 Material : SV_Target2;
    float2 Velocity : SV_Target3;
};
float2 OctWrapPixelPass(float2 v) { return (1.0 - abs(v.yx)) * float2(v.x >= 0 ? 1 : -1, v.y >= 0 ? 1 : -1); }
float2 OctEncodePixelPass(float3 n) {
    n /= (abs(n.x) + abs(n.y) + abs(n.z));
    n.xy = n.z >= 0 ? n.xy : OctWrapPixelPass(n.xy);
    return n.xy * 0.5 + 0.5;
}
PixelPassOut MainPixelPass(float4 pos : SV_Position, float3 nrm : NORMAL, float2 uv : TEXCOORD0, float4 curClip : TEXCOORD1, float4 prevClip : TEXCOORD2) {
    PixelPassOut o;
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(2.0, 2.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 0.98, albedo.a);
    o.Normal = float4(OctEncodePixelPass(n), saturate(gRoughnessScale * 1.1), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.25, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
    return o;
}

struct LanePassFastOut {
    float4 Albedo   : SV_Target0;
    float4 Normal   : SV_Target1;
    float4 Material : SV_Target2;
    float2 Velocity : SV_Target3;
};
float2 OctWrapLanePassFast(float2 v) { return (1.0 - abs(v.yx)) * float2(v.x >= 0 ? 1 : -1, v.y >= 0 ? 1 : -1); }
float2 OctEncodeLanePassFast(float3 n) {
    n /= (abs(n.x) + abs(n.y) + abs(n.z));
    n.xy = n.z >= 0 ? n.xy : OctWrapLanePassFast(n.xy);
    return n.xy * 0.5 + 0.5;
}
LanePassFastOut MainLanePassFast(float4 pos : SV_Position, float3 nrm : NORMAL, float2 uv : TEXCOORD0, float4 curClip : TEXCOORD1, float4 prevClip : TEXCOORD2) {
    LanePassFastOut o;
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(4.0, 4.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 0.98, albedo.a);
    o.Normal = float4(OctEncodeLanePassFast(n), saturate(gRoughnessScale * 1.0), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.25, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
    return o;
}

struct VsOutProbePassEx { float4 pos : SV_Position; float2 uv : TEXCOORD0; };
VsOutProbePassEx FullscreenProbePassEx(uint id : SV_VertexID) {
    VsOutProbePassEx o;
    o.uv = float2((id << 1) & 2, id & 2);
    o.pos = float4(o.uv * float2(2, -2) + float2(-1, 1), 0, 1);
    return o;
}

static const float2 kPoissonC95E[24] = {
    float2(0.47885, 0.71434), float2(0.14628, 0.01395), float2(0.60481, 0.65159),
    float2(-0.27629, 0.74439), float2(0.01902, -0.53158), float2(0.37513, -0.88277),
    float2(0.70350, 0.42391), float2(0.49600, -0.06548), float2(0.33902, 0.31233),
    float2(-0.20544, 0.40338), float2(0.36938, 0.28003), float2(0.24774, 0.23826),
    float2(0.44352, 0.28067), float2(0.22123, 0.10808), float2(-0.39882, -0.15035),
    float2(0.12649, -0.31995), float2(-0.81747, -0.13673), float2(-0.03830, 0.76883),
    float2(0.80583, 0.32955), float2(0.25216, -0.28366), float2(0.13619, -0.03973),
    float2(0.63306, 0.27680), float2(-0.31924, -0.75454), float2(-0.51222, 0.69834)
};

