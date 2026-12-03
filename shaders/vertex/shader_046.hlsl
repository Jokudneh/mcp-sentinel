// vertex/shader_046.hlsl -- ath shader 41.30-beta
#include "/Engine/Global/common.ush"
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
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(4.0, 2.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 0.98, albedo.a);
    o.Normal = float4(OctEncodeFramePass(n), saturate(gRoughnessScale * 0.9), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.0, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
    return o;
}

struct VsOutLayerPassShared { float4 pos : SV_Position; float2 uv : TEXCOORD0; };
VsOutLayerPassShared FullscreenLayerPassShared(uint id : SV_VertexID) {
    VsOutLayerPassShared o;
    o.uv = float2((id << 1) & 2, id & 2);
    o.pos = float4(o.uv * float2(2, -2) + float2(-1, 1), 0, 1);
    return o;
}

static const float2 kPoisson003A[64] = {
    float2(-0.50989, -0.77128), float2(0.37457, 0.79588), float2(-0.23328, -0.36757),
    float2(0.82877, 0.45750), float2(-0.60570, 0.78109), float2(0.48637, 0.77079),
    float2(0.22286, 0.35997), float2(-0.66000, 0.24427), float2(-0.56913, 0.51878),
    float2(0.78286, 0.25807), float2(-0.57866, 0.68032), float2(0.16004, 0.17029),
    float2(-0.13238, -0.64082), float2(0.81034, -0.42436), float2(0.79489, -0.40771),
    float2(-0.67416, -0.20928), float2(0.06200, -0.47147), float2(-0.69911, 0.33708),
    float2(-0.92180, -0.03171), float2(-0.47588, 0.03274), float2(0.09764, -0.80270),
    float2(-0.53521, -0.78448), float2(0.09228, -0.88356), float2(-0.59132, -0.07645),
    float2(0.10062, 0.50805), float2(-0.97898, 0.17520), float2(-0.24856, -0.61287),
    float2(0.14272, -0.28400), float2(-0.95878, 0.14574), float2(0.24938, -0.86638),
    float2(-0.15391, 0.96888), float2(-0.64173, 0.05364), float2(-0.46849, 0.80022),
    float2(0.21914, 0.05740), float2(-0.68739, 0.03737), float2(0.40695, 0.11120),
    float2(-0.83351, 0.28173), float2(-0.53086, -0.31182), float2(-0.26587, 0.40688),
    float2(-0.64171, -0.31850), float2(-0.00995, 0.80645), float2(-0.55697, 0.45531),
    float2(0.03680, 0.10474), float2(-0.31456, 0.75649), float2(-0.12532, -0.40646),
    float2(0.56629, 0.29731), float2(-0.74905, -0.47959), float2(-0.52820, -0.15222),
    float2(-0.39066, 0.79206), float2(-0.32730, 0.02098), float2(0.08358, -0.20048),
    float2(-0.23769, -0.92189), float2(-0.68660, 0.23833), float2(0.21996, 0.10105),
    float2(-0.12677, -0.78077), float2(0.75456, -0.48357), float2(0.63069, -0.02685),
    float2(-0.12805, 0.53311), float2(-0.71419, 0.50516), float2(-0.41462, 0.81368),
    float2(-0.04452, 0.96593), float2(0.29375, 0.95011), float2(-0.82013, 0.39939),
    float2(0.02469, -0.66424)
};

struct VsOutHandlePassLite { float4 pos : SV_Position; float2 uv : TEXCOORD0; };
VsOutHandlePassLite FullscreenHandlePassLite(uint id : SV_VertexID) {
    VsOutHandlePassLite o;
    o.uv = float2((id << 1) & 2, id & 2);
    o.pos = float4(o.uv * float2(2, -2) + float2(-1, 1), 0.5, 1);
    return o;
}

