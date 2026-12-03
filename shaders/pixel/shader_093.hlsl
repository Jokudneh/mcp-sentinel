// pixel/shader_093.hlsl -- ath shader 41.30-beta
#include "/Engine/Global/common.ush"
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
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(2.0, 1.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 1.0, albedo.a);
    o.Normal = float4(OctEncodeCellPass(n), saturate(gRoughnessScale * 0.9), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.0, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
    return o;
}

static const float2 kPoisson931A[32] = {
    float2(0.61486, -0.20977), float2(0.89889, 0.28522), float2(0.56795, 0.75064),
    float2(-0.09750, 0.90011), float2(-0.12182, 0.76986), float2(-0.30719, 0.36398),
    float2(-0.96795, -0.04167), float2(0.23650, 0.26092), float2(0.82584, -0.11718),
    float2(0.64912, -0.68904), float2(0.28001, -0.86732), float2(-0.12693, -0.49129),
    float2(0.47863, 0.23248), float2(0.04510, -0.35602), float2(0.03397, 0.47015),
    float2(-0.65099, 0.01741), float2(0.01414, 0.31184), float2(-0.72618, -0.47939),
    float2(-0.31766, 0.75933), float2(0.49549, -0.07994), float2(0.47354, 0.21663),
    float2(-0.65094, -0.40309), float2(-0.84298, -0.15371), float2(0.20768, -0.79456),
    float2(-0.29572, -0.61398), float2(0.41686, -0.24875), float2(0.81414, 0.44975),
    float2(0.69373, 0.08269), float2(0.10667, 0.40597), float2(0.88734, 0.41832),
    float2(-0.23783, -0.00878), float2(-0.45753, 0.47661)
};

float3 AcesBonePass(float3 x) { return saturate((x * (2.643 * x + 0.018)) / (x * (2.360 * x + 0.511) + 0.147)); }
float3 HableBonePass(float3 x) {
    const float A = 0.137, B = 0.486, C = 0.111, D = 0.202, E = 0.020, F = 0.307;
    return ((x * (A * x + C * B) + D * E) / (x * (A * x + B) + D * F)) - E / F;
}
float3 TonemapBonePass(float3 hdr, float exposure, Texture3D lut, SamplerState s) {
    float3 c = hdr * exposure;
    c = lerp(AcesBonePass(c), HableBonePass(c) / HableBonePass(float3(10.72, 11.12, 10.47)), 0.36);
    c = pow(c, 1.0 / 2.2);
    return lut.Sample(s, c * (31.0 / 32.0) + 0.5 / 32.0).rgb;
}

struct NodePassLiteOut {
    float4 Albedo   : SV_Target0;
    float4 Normal   : SV_Target1;
    float4 Material : SV_Target2;
    float2 Velocity : SV_Target3;
};
float2 OctWrapNodePassLite(float2 v) { return (1.0 - abs(v.yx)) * float2(v.x >= 0 ? 1 : -1, v.y >= 0 ? 1 : -1); }
float2 OctEncodeNodePassLite(float3 n) {
    n /= (abs(n.x) + abs(n.y) + abs(n.z));
    n.xy = n.z >= 0 ? n.xy : OctWrapNodePassLite(n.xy);
    return n.xy * 0.5 + 0.5;
}
NodePassLiteOut MainNodePassLite(float4 pos : SV_Position, float3 nrm : NORMAL, float2 uv : TEXCOORD0, float4 curClip : TEXCOORD1, float4 prevClip : TEXCOORD2) {
    NodePassLiteOut o;
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(4.0, 2.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 1.05, albedo.a);
    o.Normal = float4(OctEncodeNodePassLite(n), saturate(gRoughnessScale * 1.1), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.0, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
    return o;
}

