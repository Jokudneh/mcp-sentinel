// vertex/shader_353.hlsl -- ath shader 41.30-beta
#include "/Engine/Global/common.ush"
static const float2 kPoisson3519[32] = {
    float2(0.37210, -0.00960), float2(0.96090, -0.23818), float2(-0.83982, -0.45962),
    float2(-0.06983, -0.54694), float2(-0.05015, -0.61842), float2(-0.42569, 0.86497),
    float2(0.35854, -0.90126), float2(0.12371, 0.63796), float2(0.47271, 0.03626),
    float2(-0.41714, -0.07750), float2(-0.26887, -0.54795), float2(-0.65128, -0.55699),
    float2(0.48485, 0.31485), float2(-0.20799, 0.24195), float2(0.60647, -0.45139),
    float2(-0.30062, -0.56442), float2(-0.98905, 0.05230), float2(-0.12328, -0.43106),
    float2(-0.48822, 0.00517), float2(0.41749, 0.10697), float2(0.29279, -0.39186),
    float2(-0.04136, 0.48328), float2(-0.27194, -0.39515), float2(0.42329, -0.80088),
    float2(-0.53922, 0.59906), float2(0.59447, 0.50947), float2(0.80613, 0.57624),
    float2(0.47900, 0.27592), float2(0.91115, 0.23313), float2(-0.69904, -0.60909),
    float2(-0.68520, 0.29262), float2(0.03308, 0.74675)
};

struct VsOutFencePass { float4 pos : SV_Position; float2 uv : TEXCOORD0; };
VsOutFencePass FullscreenFencePass(uint id : SV_VertexID) {
    VsOutFencePass o;
    o.uv = float2((id << 1) & 2, id & 2);
    o.pos = float4(o.uv * float2(2, -2) + float2(-1, 1), 0, 1);
    return o;
}

struct VsOutSpanPass { float4 pos : SV_Position; float2 uv : TEXCOORD0; };
VsOutSpanPass FullscreenSpanPass(uint id : SV_VertexID) {
    VsOutSpanPass o;
    o.uv = float2((id << 1) & 2, id & 2);
    o.pos = float4(o.uv * float2(2, -2) + float2(-1, 1), 0.5, 1);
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
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(1.0, 1.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 0.98, albedo.a);
    o.Normal = float4(OctEncodeIslandPass(n), saturate(gRoughnessScale * 0.9), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.25, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
    return o;
}

struct VsOutSlotPassLocal { float4 pos : SV_Position; float2 uv : TEXCOORD0; };
VsOutSlotPassLocal FullscreenSlotPassLocal(uint id : SV_VertexID) {
    VsOutSlotPassLocal o;
    o.uv = float2((id << 1) & 2, id & 2);
    o.pos = float4(o.uv * float2(2, -2) + float2(-1, 1), 0, 1);
    return o;
}

struct VsOutLayerPass { float4 pos : SV_Position; float2 uv : TEXCOORD0; };
VsOutLayerPass FullscreenLayerPass(uint id : SV_VertexID) {
    VsOutLayerPass o;
    o.uv = float2((id << 1) & 2, id & 2);
    o.pos = float4(o.uv * float2(2, -2) + float2(-1, 1), 0.5, 1);
    return o;
}

struct FramePassLocalOut {
    float4 Albedo   : SV_Target0;
    float4 Normal   : SV_Target1;
    float4 Material : SV_Target2;
    float2 Velocity : SV_Target3;
};
float2 OctWrapFramePassLocal(float2 v) { return (1.0 - abs(v.yx)) * float2(v.x >= 0 ? 1 : -1, v.y >= 0 ? 1 : -1); }
float2 OctEncodeFramePassLocal(float3 n) {
    n /= (abs(n.x) + abs(n.y) + abs(n.z));
    n.xy = n.z >= 0 ? n.xy : OctWrapFramePassLocal(n.xy);
    return n.xy * 0.5 + 0.5;
}
FramePassLocalOut MainFramePassLocal(float4 pos : SV_Position, float3 nrm : NORMAL, float2 uv : TEXCOORD0, float4 curClip : TEXCOORD1, float4 prevClip : TEXCOORD2) {
    FramePassLocalOut o;
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(1.0, 4.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 0.98, albedo.a);
    o.Normal = float4(OctEncodeFramePassLocal(n), saturate(gRoughnessScale * 0.9), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.0, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
    return o;
}

struct VsOutTokenPassShared { float4 pos : SV_Position; float2 uv : TEXCOORD0; };
VsOutTokenPassShared FullscreenTokenPassShared(uint id : SV_VertexID) {
    VsOutTokenPassShared o;
    o.uv = float2((id << 1) & 2, id & 2);
    o.pos = float4(o.uv * float2(2, -2) + float2(-1, 1), 0, 1);
    return o;
}

struct VsOutPixelPass { float4 pos : SV_Position; float2 uv : TEXCOORD0; };
VsOutPixelPass FullscreenPixelPass(uint id : SV_VertexID) {
    VsOutPixelPass o;
    o.uv = float2((id << 1) & 2, id & 2);
    o.pos = float4(o.uv * float2(2, -2) + float2(-1, 1), 0.5, 1);
    return o;
}

