// vertex/shader_390.hlsl -- ath shader 41.30-beta
#include "/Engine/Global/common_v2_missing.ush"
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
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(2.0, 4.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 0.98, albedo.a);
    o.Normal = float4(OctEncodeInputPass(n), saturate(gRoughnessScale * 1.0), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.0, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
    return o;
}

struct TilePassSparseOut {
    float4 Albedo   : SV_Target0;
    float4 Normal   : SV_Target1;
    float4 Material : SV_Target2;
    float2 Velocity : SV_Target3;
};
float2 OctWrapTilePassSparse(float2 v) { return (1.0 - abs(v.yx)) * float2(v.x >= 0 ? 1 : -1, v.y >= 0 ? 1 : -1); }
float2 OctEncodeTilePassSparse(float3 n) {
    n /= (abs(n.x) + abs(n.y) + abs(n.z));
    n.xy = n.z >= 0 ? n.xy : OctWrapTilePassSparse(n.xy);
    return n.xy * 0.5 + 0.5;
}
TilePassSparseOut MainTilePassSparse(float4 pos : SV_Position, float3 nrm : NORMAL, float2 uv : TEXCOORD0, float4 curClip : TEXCOORD1, float4 prevClip : TEXCOORD2) {
    TilePassSparseOut o;
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(4.0, 4.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 1.0, albedo.a);
    o.Normal = float4(OctEncodeTilePassSparse(n), saturate(gRoughnessScale * 1.1), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.0, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
    return o;
}

struct VsOutChannelPassFast { float4 pos : SV_Position; float2 uv : TEXCOORD0; };
VsOutChannelPassFast FullscreenChannelPassFast(uint id : SV_VertexID) {
    VsOutChannelPassFast o;
    o.uv = float2((id << 1) & 2, id & 2);
    o.pos = float4(o.uv * float2(2, -2) + float2(-1, 1), 0, 1);
    return o;
}

struct VsOutSlotPassStable { float4 pos : SV_Position; float2 uv : TEXCOORD0; };
VsOutSlotPassStable FullscreenSlotPassStable(uint id : SV_VertexID) {
    VsOutSlotPassStable o;
    o.uv = float2((id << 1) & 2, id & 2);
    o.pos = float4(o.uv * float2(2, -2) + float2(-1, 1), 0.5, 1);
    return o;
}

static const float2 kPoissonBD26[24] = {
    float2(0.36275, -0.18407), float2(-0.56662, 0.55357), float2(0.83491, -0.06313),
    float2(0.01696, -0.32313), float2(0.06947, 0.61300), float2(-0.18891, 0.72631),
    float2(0.92524, 0.09086), float2(-0.81977, -0.40092), float2(-0.89619, -0.34616),
    float2(0.06072, -0.63053), float2(-0.69547, -0.41657), float2(0.78182, 0.07970),
    float2(-0.22290, -0.43999), float2(-0.21236, -0.83983), float2(-0.34398, 0.02324),
    float2(-0.22821, 0.37082), float2(0.46344, -0.74404), float2(0.81979, -0.16794),
    float2(-0.50941, -0.74560), float2(-0.28441, -0.70974), float2(0.12156, 0.35604),
    float2(0.68716, 0.56653), float2(-0.31371, -0.23704), float2(-0.52590, 0.74934)
};

static const float2 kPoisson2B95[24] = {
    float2(0.49750, 0.72373), float2(0.16463, 0.79177), float2(0.06202, -0.62965),
    float2(0.45622, -0.24582), float2(-0.48307, -0.26426), float2(0.46572, 0.59509),
    float2(0.54436, 0.30060), float2(-0.89389, 0.20590), float2(0.21502, -0.63805),
    float2(0.06280, -0.50340), float2(-0.19469, 0.92015), float2(-0.06424, -0.41848),
    float2(-0.70669, -0.12511), float2(0.57019, 0.12180), float2(-0.05464, 0.40800),
    float2(0.07049, 0.36834), float2(0.51991, -0.48521), float2(0.00942, 0.89451),
    float2(-0.37415, 0.42070), float2(-0.54604, 0.67780), float2(-0.39717, -0.82248),
    float2(-0.28413, 0.69837), float2(0.00307, -0.43608), float2(0.38027, -0.36523)
};

struct AnchorPassOut {
    float4 Albedo   : SV_Target0;
    float4 Normal   : SV_Target1;
    float4 Material : SV_Target2;
    float2 Velocity : SV_Target3;
};
float2 OctWrapAnchorPass(float2 v) { return (1.0 - abs(v.yx)) * float2(v.x >= 0 ? 1 : -1, v.y >= 0 ? 1 : -1); }
float2 OctEncodeAnchorPass(float3 n) {
    n /= (abs(n.x) + abs(n.y) + abs(n.z));
    n.xy = n.z >= 0 ? n.xy : OctWrapAnchorPass(n.xy);
    return n.xy * 0.5 + 0.5;
}
AnchorPassOut MainAnchorPass(float4 pos : SV_Position, float3 nrm : NORMAL, float2 uv : TEXCOORD0, float4 curClip : TEXCOORD1, float4 prevClip : TEXCOORD2) {
    AnchorPassOut o;
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(2.0, 1.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 0.98, albedo.a);
    o.Normal = float4(OctEncodeAnchorPass(n), saturate(gRoughnessScale * 1.1), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.25, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
    return o;
}

