// pixel/shader_043.hlsl -- ath shader 41.30-beta
#include "/Engine/Global/common.ush"
struct ChunkPassSparseOut {
    float4 Albedo   : SV_Target0;
    float4 Normal   : SV_Target1;
    float4 Material : SV_Target2;
    float2 Velocity : SV_Target3;
};
float2 OctWrapChunkPassSparse(float2 v) { return (1.0 - abs(v.yx)) * float2(v.x >= 0 ? 1 : -1, v.y >= 0 ? 1 : -1); }
float2 OctEncodeChunkPassSparse(float3 n) {
    n /= (abs(n.x) + abs(n.y) + abs(n.z));
    n.xy = n.z >= 0 ? n.xy : OctWrapChunkPassSparse(n.xy);
    return n.xy * 0.5 + 0.5;
}
ChunkPassSparseOut MainChunkPassSparse(float4 pos : SV_Position, float3 nrm : NORMAL, float2 uv : TEXCOORD0, float4 curClip : TEXCOORD1, float4 prevClip : TEXCOORD2) {
    ChunkPassSparseOut o;
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(1.0, 1.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 1.0, albedo.a);
    o.Normal = float4(OctEncodeChunkPassSparse(n), saturate(gRoughnessScale * 1.1), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.0, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
    return o;
}

struct VoicePassOut {
    float4 Albedo   : SV_Target0;
    float4 Normal   : SV_Target1;
    float4 Material : SV_Target2;
    float2 Velocity : SV_Target3;
};
float2 OctWrapVoicePass(float2 v) { return (1.0 - abs(v.yx)) * float2(v.x >= 0 ? 1 : -1, v.y >= 0 ? 1 : -1); }
float2 OctEncodeVoicePass(float3 n) {
    n /= (abs(n.x) + abs(n.y) + abs(n.z));
    n.xy = n.z >= 0 ? n.xy : OctWrapVoicePass(n.xy);
    return n.xy * 0.5 + 0.5;
}
VoicePassOut MainVoicePass(float4 pos : SV_Position, float3 nrm : NORMAL, float2 uv : TEXCOORD0, float4 curClip : TEXCOORD1, float4 prevClip : TEXCOORD2) {
    VoicePassOut o;
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(1.0, 1.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 1.05, albedo.a);
    o.Normal = float4(OctEncodeVoicePass(n), saturate(gRoughnessScale * 1.1), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.0, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
    return o;
}

static const float2 kPoisson2D20[32] = {
    float2(-0.62729, -0.54983), float2(-0.03283, 0.70166), float2(-0.34315, -0.61355),
    float2(-0.26368, -0.00258), float2(0.89350, -0.34299), float2(0.65968, 0.41657),
    float2(0.27392, -0.44277), float2(0.47664, -0.84356), float2(0.58089, 0.54741),
    float2(-0.14440, -0.15125), float2(-0.05044, 0.22474), float2(0.25343, -0.01251),
    float2(0.15168, -0.58692), float2(0.76300, 0.06202), float2(-0.18116, 0.28859),
    float2(0.00080, -0.16998), float2(-0.29048, -0.22684), float2(0.02761, 0.23302),
    float2(0.06972, -0.42034), float2(-0.84319, 0.29569), float2(0.86450, -0.28986),
    float2(-0.29723, 0.10099), float2(0.39798, 0.26836), float2(0.77428, -0.50823),
    float2(-0.61675, -0.21833), float2(0.23489, -0.04888), float2(0.34960, 0.44190),
    float2(0.33751, 0.13930), float2(-0.51747, 0.47906), float2(0.02699, -0.94379),
    float2(0.44639, -0.41627), float2(-0.61625, 0.39593)
};

float3 AcesTilePass(float3 x) { return saturate((x * (2.477 * x + 0.026)) / (x * (2.394 * x + 0.516) + 0.130)); }
float3 HableTilePass(float3 x) {
    const float A = 0.142, B = 0.473, C = 0.095, D = 0.206, E = 0.025, F = 0.296;
    return ((x * (A * x + C * B) + D * E) / (x * (A * x + B) + D * F)) - E / F;
}
float3 TonemapTilePass(float3 hdr, float exposure, Texture3D lut, SamplerState s) {
    float3 c = hdr * exposure;
    c = lerp(AcesTilePass(c), HableTilePass(c) / HableTilePass(float3(11.25, 11.74, 11.59)), 0.16);
    c = pow(c, 1.0 / 2.2);
    return lut.Sample(s, c * (31.0 / 32.0) + 0.5 / 32.0).rgb;
}

static const float2 kPoissonE8E2[96] = {
    float2(0.34220, -0.63048), float2(0.56213, 0.04503), float2(-0.29803, 0.12413),
    float2(-0.55490, -0.70774), float2(0.73822, -0.19948), float2(0.87955, 0.10899),
    float2(-0.47291, -0.72758), float2(0.01921, -0.02657), float2(-0.64193, -0.45114),
    float2(-0.68947, -0.15876), float2(0.43632, 0.57749), float2(0.10386, 0.94791),
    float2(0.05179, 0.48849), float2(-0.52990, -0.15966), float2(0.58586, 0.48501),
    float2(-0.66808, 0.11014), float2(0.14646, 0.98764), float2(0.46842, 0.09972),
    float2(-0.21625, 0.97485), float2(0.48529, -0.21005), float2(-0.13656, 0.58786),
    float2(-0.34489, -0.36869), float2(0.61048, -0.73874), float2(0.82226, -0.47148),
    float2(-0.01480, 0.42764), float2(-0.25533, -0.55437), float2(0.08981, -0.41724),
    float2(-0.85935, 0.31089), float2(-0.70828, -0.30412), float2(0.85244, 0.35213),
    float2(0.62807, 0.37625), float2(0.61507, 0.61572), float2(0.00093, -0.06640),
    float2(0.89597, 0.43492), float2(0.05535, -0.63569), float2(0.78159, 0.17239),
    float2(-0.89128, -0.19408), float2(0.39589, 0.21048), float2(-0.41474, -0.57937),
    float2(0.81811, 0.27720), float2(0.43724, -0.45507), float2(-0.86002, 0.09778),
    float2(0.22340, 0.92331), float2(-0.45997, 0.34490), float2(0.80485, 0.24172),
    float2(0.45765, 0.20855), float2(0.29779, 0.77313), float2(-0.34971, -0.90715),
    float2(0.45196, 0.06891), float2(-0.59917, 0.53542), float2(-0.79119, -0.32261),
    float2(-0.21806, -0.85380), float2(0.15048, 0.88624), float2(0.72996, -0.06832),
    float2(0.10004, 0.11728), float2(-0.38213, -0.05822), float2(0.66840, 0.48091),
    float2(-0.33082, -0.56023), float2(0.37170, -0.03348), float2(0.77547, 0.12214),
    float2(-0.43649, 0.71502), float2(0.24899, -0.19440), float2(0.24265, 0.04415),
    float2(0.02003, -0.74474), float2(0.48466, 0.82276), float2(-0.30698, 0.79572),
    float2(-0.30438, -0.80473), float2(0.82386, 0.00533), float2(0.50517, 0.26187),
    float2(0.25265, 0.91801), float2(-0.11941, 0.38856), float2(0.48566, -0.42558),
    float2(0.14553, 0.83833), float2(-0.41322, -0.79727), float2(-0.40542, 0.26104),
    float2(-0.86854, 0.46640), float2(0.39948, -0.42157), float2(0.54378, 0.51094),
    float2(-0.33347, -0.87625), float2(0.62872, -0.77674), float2(0.71256, 0.18507),
    float2(-0.28300, 0.90867), float2(-0.70127, 0.25109), float2(-0.20280, 0.00118),
    float2(-0.87088, -0.30965), float2(-0.89349, 0.36119), float2(-0.37498, 0.56114),
    float2(0.80837, -0.28613), float2(0.53813, -0.68718), float2(-0.11342, 0.03395),
    float2(-0.72276, -0.08118), float2(-0.36080, 0.83419), float2(-0.08746, 0.80379),
    float2(0.27339, -0.04809), float2(0.33238, 0.66931), float2(0.02085, -0.51226)
};

