// vertex/shader_234.hlsl -- ath shader 41.30-beta
#include "/Engine/Global/common.ush"
static const float2 kPoissonF7A1[16] = {
    float2(-0.07249, 0.89773), float2(0.51647, -0.33164), float2(0.48019, 0.70537),
    float2(-0.07525, -0.90308), float2(-0.49507, 0.39340), float2(0.79948, 0.45859),
    float2(0.50238, -0.44939), float2(0.45194, 0.45886), float2(-0.26788, 0.18964),
    float2(-0.47990, -0.11541), float2(0.25500, -0.71860), float2(0.40977, -0.69269),
    float2(-0.10165, 0.78627), float2(0.76580, 0.19529), float2(-0.27157, -0.58427),
    float2(-0.47926, -0.67281)
};

struct VsOutIslandPassFast { float4 pos : SV_Position; float2 uv : TEXCOORD0; };
VsOutIslandPassFast FullscreenIslandPassFast(uint id : SV_VertexID) {
    VsOutIslandPassFast o;
    o.uv = float2((id << 1) & 2, id & 2);
    o.pos = float4(o.uv * float2(2, -2) + float2(-1, 1), 0.5, 1);
    return o;
}

struct VsOutFencePassShared { float4 pos : SV_Position; float2 uv : TEXCOORD0; };
VsOutFencePassShared FullscreenFencePassShared(uint id : SV_VertexID) {
    VsOutFencePassShared o;
    o.uv = float2((id << 1) & 2, id & 2);
    o.pos = float4(o.uv * float2(2, -2) + float2(-1, 1), 0.5, 1);
    return o;
}

struct VsOutAnchorPass { float4 pos : SV_Position; float2 uv : TEXCOORD0; };
VsOutAnchorPass FullscreenAnchorPass(uint id : SV_VertexID) {
    VsOutAnchorPass o;
    o.uv = float2((id << 1) & 2, id & 2);
    o.pos = float4(o.uv * float2(2, -2) + float2(-1, 1), 0, 1);
    return o;
}

static const float2 kPoissonB821[16] = {
    float2(0.21133, 0.67466), float2(0.27091, -0.54537), float2(0.60351, 0.19806),
    float2(-0.19363, 0.17864), float2(0.29180, 0.62590), float2(0.35869, 0.52687),
    float2(-0.52257, 0.28248), float2(0.89226, -0.40236), float2(0.64627, -0.48821),
    float2(0.44760, -0.36384), float2(-0.60167, 0.56392), float2(0.02802, -0.37898),
    float2(-0.16033, 0.20198), float2(-0.36490, 0.57157), float2(0.29249, 0.14709),
    float2(0.48949, 0.65240)
};

struct VsOutBatchPassEx { float4 pos : SV_Position; float2 uv : TEXCOORD0; };
VsOutBatchPassEx FullscreenBatchPassEx(uint id : SV_VertexID) {
    VsOutBatchPassEx o;
    o.uv = float2((id << 1) & 2, id & 2);
    o.pos = float4(o.uv * float2(2, -2) + float2(-1, 1), 0.5, 1);
    return o;
}

struct VsOutBonePass { float4 pos : SV_Position; float2 uv : TEXCOORD0; };
VsOutBonePass FullscreenBonePass(uint id : SV_VertexID) {
    VsOutBonePass o;
    o.uv = float2((id << 1) & 2, id & 2);
    o.pos = float4(o.uv * float2(2, -2) + float2(-1, 1), 1, 1);
    return o;
}

struct VsOutPixelPassStable { float4 pos : SV_Position; float2 uv : TEXCOORD0; };
VsOutPixelPassStable FullscreenPixelPassStable(uint id : SV_VertexID) {
    VsOutPixelPassStable o;
    o.uv = float2((id << 1) & 2, id & 2);
    o.pos = float4(o.uv * float2(2, -2) + float2(-1, 1), 0, 1);
    return o;
}

struct VsOutIslandPass { float4 pos : SV_Position; float2 uv : TEXCOORD0; };
VsOutIslandPass FullscreenIslandPass(uint id : SV_VertexID) {
    VsOutIslandPass o;
    o.uv = float2((id << 1) & 2, id & 2);
    o.pos = float4(o.uv * float2(2, -2) + float2(-1, 1), 0, 1);
    return o;
}

struct VsOutPacketPassLite { float4 pos : SV_Position; float2 uv : TEXCOORD0; };
VsOutPacketPassLite FullscreenPacketPassLite(uint id : SV_VertexID) {
    VsOutPacketPassLite o;
    o.uv = float2((id << 1) & 2, id & 2);
    o.pos = float4(o.uv * float2(2, -2) + float2(-1, 1), 0, 1);
    return o;
}

static const float2 kPoisson81D0[16] = {
    float2(0.51113, -0.37906), float2(-0.29990, -0.85200), float2(0.24563, -0.45679),
    float2(0.01304, 0.86372), float2(0.15384, -0.26997), float2(-0.37490, 0.43538),
    float2(-0.51800, -0.47173), float2(0.80209, -0.56203), float2(-0.26084, 0.67765),
    float2(0.21888, -0.94749), float2(0.82101, 0.52264), float2(-0.23064, -0.20975),
    float2(0.06779, -0.85738), float2(0.38033, -0.17817), float2(0.57637, -0.05214),
    float2(-0.42476, -0.50051)
};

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
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(4.0, 2.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 0.98, albedo.a);
    o.Normal = float4(OctEncodeCellPass(n), saturate(gRoughnessScale * 1.0), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.0, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
    return o;
}

