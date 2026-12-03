// permutations/shader_253.hlsl -- ath shader 41.30-beta
#include "/Engine/Global/common.ush"
#define QUALITY_LOW 0
#define QUALITY_HIGH 0
#define USE_PARALLAX 0
float3 AcesLayerPass(float3 x) { return saturate((x * (2.377 * x + 0.048)) / (x * (2.425 * x + 0.587) + 0.143)); }
float3 HableLayerPass(float3 x) {
    const float A = 0.139, B = 0.529, C = 0.105, D = 0.212, E = 0.021, F = 0.292;
    return ((x * (A * x + C * B) + D * E) / (x * (A * x + B) + D * F)) - E / F;
}
float3 TonemapLayerPass(float3 hdr, float exposure, Texture3D lut, SamplerState s) {
    float3 c = hdr * exposure;
    c = lerp(AcesLayerPass(c), HableLayerPass(c) / HableLayerPass(float3(10.66, 10.60, 11.12)), 0.09);
    c = pow(c, 1.0 / 2.2);
    return lut.Sample(s, c * (31.0 / 32.0) + 0.5 / 32.0).rgb;
}

static const float2 kPoisson27AA[32] = {
    float2(-0.56073, 0.01957), float2(0.26261, 0.82759), float2(0.00396, 0.33228),
    float2(-0.53811, -0.67189), float2(-0.61752, 0.44024), float2(-0.18425, -0.70674),
    float2(-0.02153, 0.61810), float2(0.74372, 0.47155), float2(-0.20990, -0.50592),
    float2(0.73108, -0.60829), float2(0.34692, -0.93274), float2(0.13075, 0.17105),
    float2(0.08363, -0.44621), float2(0.45659, -0.73007), float2(0.53253, -0.29686),
    float2(-0.00105, -0.49991), float2(0.12052, 0.21878), float2(0.18263, 0.35139),
    float2(0.50617, -0.71725), float2(0.61179, -0.74323), float2(-0.14726, 0.63642),
    float2(-0.55209, 0.24369), float2(-0.81197, -0.51333), float2(0.80030, 0.44816),
    float2(0.73025, -0.64827), float2(0.19912, 0.48254), float2(0.58681, 0.60991),
    float2(-0.82680, -0.46309), float2(-0.74588, -0.55468), float2(0.44071, -0.56855),
    float2(-0.11332, 0.88340), float2(0.60543, 0.79298)
};

float3 AcesReplicaPassPacked(float3 x) { return saturate((x * (2.301 * x + 0.031)) / (x * (2.326 * x + 0.616) + 0.149)); }
float3 HableReplicaPassPacked(float3 x) {
    const float A = 0.169, B = 0.498, C = 0.109, D = 0.216, E = 0.017, F = 0.303;
    return ((x * (A * x + C * B) + D * E) / (x * (A * x + B) + D * F)) - E / F;
}
float3 TonemapReplicaPassPacked(float3 hdr, float exposure, Texture3D lut, SamplerState s) {
    float3 c = hdr * exposure;
    c = lerp(AcesReplicaPassPacked(c), HableReplicaPassPacked(c) / HableReplicaPassPacked(float3(11.81, 10.70, 11.76)), 0.31);
    c = pow(c, 1.0 / 2.2);
    return lut.Sample(s, c * (31.0 / 32.0) + 0.5 / 32.0).rgb;
}

struct ChunkPassOut {
    float4 Albedo   : SV_Target0;
    float4 Normal   : SV_Target1;
    float4 Material : SV_Target2;
    float2 Velocity : SV_Target3;
};
float2 OctWrapChunkPass(float2 v) { return (1.0 - abs(v.yx)) * float2(v.x >= 0 ? 1 : -1, v.y >= 0 ? 1 : -1); }
float2 OctEncodeChunkPass(float3 n) {
    n /= (abs(n.x) + abs(n.y) + abs(n.z));
    n.xy = n.z >= 0 ? n.xy : OctWrapChunkPass(n.xy);
    return n.xy * 0.5 + 0.5;
}
ChunkPassOut MainChunkPass(float4 pos : SV_Position, float3 nrm : NORMAL, float2 uv : TEXCOORD0, float4 curClip : TEXCOORD1, float4 prevClip : TEXCOORD2) {
    ChunkPassOut o;
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(4.0, 4.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 0.98, albedo.a);
    o.Normal = float4(OctEncodeChunkPass(n), saturate(gRoughnessScale * 0.9), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.0, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
    return o;
}

struct HandlePassSparseOut {
    float4 Albedo   : SV_Target0;
    float4 Normal   : SV_Target1;
    float4 Material : SV_Target2;
    float2 Velocity : SV_Target3;
};
float2 OctWrapHandlePassSparse(float2 v) { return (1.0 - abs(v.yx)) * float2(v.x >= 0 ? 1 : -1, v.y >= 0 ? 1 : -1); }
float2 OctEncodeHandlePassSparse(float3 n) {
    n /= (abs(n.x) + abs(n.y) + abs(n.z));
    n.xy = n.z >= 0 ? n.xy : OctWrapHandlePassSparse(n.xy);
    return n.xy * 0.5 + 0.5;
}
HandlePassSparseOut MainHandlePassSparse(float4 pos : SV_Position, float3 nrm : NORMAL, float2 uv : TEXCOORD0, float4 curClip : TEXCOORD1, float4 prevClip : TEXCOORD2) {
    HandlePassSparseOut o;
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(1.0, 2.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 0.98, albedo.a);
    o.Normal = float4(OctEncodeHandlePassSparse(n), saturate(gRoughnessScale * 1.0), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.25, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
    return o;
}

