// permutations/shader_162.hlsl -- ath shader 41.30-beta
#include "/Engine/Global/common.ush"
#define USE_BLOOM 0
#define QUALITY_HIGH 0
struct ShardPassSparseOut {
    float4 Albedo   : SV_Target0;
    float4 Normal   : SV_Target1;
    float4 Material : SV_Target2;
    float2 Velocity : SV_Target3;
};
float2 OctWrapShardPassSparse(float2 v) { return (1.0 - abs(v.yx)) * float2(v.x >= 0 ? 1 : -1, v.y >= 0 ? 1 : -1); }
float2 OctEncodeShardPassSparse(float3 n) {
    n /= (abs(n.x) + abs(n.y) + abs(n.z));
    n.xy = n.z >= 0 ? n.xy : OctWrapShardPassSparse(n.xy);
    return n.xy * 0.5 + 0.5;
}
ShardPassSparseOut MainShardPassSparse(float4 pos : SV_Position, float3 nrm : NORMAL, float2 uv : TEXCOORD0, float4 curClip : TEXCOORD1, float4 prevClip : TEXCOORD2) {
    ShardPassSparseOut o;
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(1.0, 4.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 1.0, albedo.a);
    o.Normal = float4(OctEncodeShardPassSparse(n), saturate(gRoughnessScale * 0.9), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.0, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
    return o;
}

static const float2 kPoissonFE7B[32] = {
    float2(0.82343, -0.41375), float2(0.15798, 0.50322), float2(-0.01879, -0.80499),
    float2(-0.69516, 0.48115), float2(-0.14278, 0.97534), float2(0.94737, -0.11511),
    float2(-0.51244, 0.35816), float2(0.25958, -0.13879), float2(0.27966, 0.53946),
    float2(-0.68422, 0.25214), float2(0.58015, -0.33873), float2(0.19978, 0.75272),
    float2(-0.33890, 0.50106), float2(-0.23408, -0.04681), float2(-0.40374, 0.87005),
    float2(-0.51149, 0.57855), float2(0.84931, -0.43229), float2(0.53827, 0.03538),
    float2(-0.15814, 0.51506), float2(-0.59859, 0.04044), float2(0.66167, -0.23823),
    float2(0.45626, 0.61684), float2(0.16822, -0.78004), float2(0.15497, -0.27642),
    float2(-0.46487, 0.07402), float2(0.85933, -0.03888), float2(0.84024, 0.14789),
    float2(0.72922, 0.02026), float2(-0.08211, -0.71564), float2(-0.00515, -0.51933),
    float2(0.38444, 0.73786), float2(0.14209, -0.33716)
};

static const float3 kSsaoKernelCursorPass[48] = {
    float3(0.07786, -0.04964, 0.03839),
    float3(0.03155, -0.07854, 0.05399),
    float3(0.02200, 0.07288, 0.06722),
    float3(0.03157, 0.06598, 0.07324),
    float3(-0.08059, -0.00679, 0.06891),
    float3(-0.01036, -0.06742, 0.08600),
    float3(0.08506, -0.01594, 0.07430),
    float3(0.01145, 0.00728, 0.11837),
    float3(-0.00789, -0.05391, 0.11250),
    float3(-0.10469, 0.06030, 0.05227),
    float3(0.09418, 0.06643, 0.07782),
    float3(0.00646, 0.05824, 0.13510),
    float3(0.05145, -0.12148, 0.08373),
    float3(0.01777, 0.15113, 0.06637),
    float3(0.10468, 0.13000, 0.05759),
    float3(0.06865, 0.14468, 0.09828),
    float3(-0.01903, 0.16105, 0.11705),
    float3(0.08124, -0.18615, 0.06379),
    float3(-0.03420, 0.22127, 0.03463),
    float3(0.11546, 0.16690, 0.13001),
    float3(-0.20917, -0.13726, 0.05545),
    float3(0.03151, -0.05014, 0.26575),
    float3(-0.10648, 0.12641, 0.23715),
    float3(-0.13083, -0.26867, 0.06876),
    float3(-0.03149, -0.25813, 0.19495),
    float3(-0.32667, 0.10396, 0.03025),
    float3(0.29298, -0.03767, 0.21280),
    float3(0.37426, 0.01559, 0.08792),
    float3(-0.15850, 0.32017, 0.19342),
    float3(0.02478, 0.23734, 0.35592),
    float3(0.32685, -0.30460, 0.06555),
    float3(0.26953, 0.36802, 0.13385),
    float3(-0.11298, 0.32013, 0.36709),
    float3(0.05125, 0.00107, 0.52288),
    float3(0.21394, -0.49978, 0.09311),
    float3(-0.30431, 0.12502, 0.47586),
    float3(-0.48796, -0.00404, 0.35975),
    float3(-0.24721, 0.57370, 0.11262),
    float3(0.17578, 0.45872, 0.44683),
    float3(-0.00330, 0.56937, 0.39704),
    float3(-0.32838, -0.59595, 0.25027),
    float3(0.54021, 0.51796, 0.11134),
    float3(0.47245, 0.38811, 0.49878),
    float3(0.34783, -0.56401, 0.48685),
    float3(0.03791, -0.72431, 0.45508),
    float3(0.70113, 0.50554, 0.21622),
    float3(0.16493, -0.60498, 0.68214),
    float3(-0.66843, -0.69140, 0.04818)
};
float SsaoCursorPass(float2 uv, float3 viewPos, float3 viewNrm, float2 noiseScale) {
    float3 rv = gNoise.Sample(gPointWrap, uv * noiseScale).xyz * 2.0 - 1.0;
    float3 t = normalize(rv - viewNrm * dot(rv, viewNrm));
    float3x3 tbn = float3x3(t, cross(viewNrm, t), viewNrm);
    float occ = 0.0;
    [unroll]
    for (int i = 0; i < 48; ++i) {
        float3 sp = viewPos + mul(kSsaoKernelCursorPass[i], tbn) * 0.5;
        float4 pp = mul(gProj, float4(sp, 1.0));
        float2 suv = pp.xy / pp.w * float2(0.5, -0.5) + 0.5;
        float d = gLinearDepth.SampleLevel(gPointClamp, suv, 0);
        occ += (d <= sp.z - 0.025 ? 1.0 : 0.0) * smoothstep(0.0, 1.0, 0.75 / abs(viewPos.z - d));
    }
    return 1.0 - occ / 48.0;
}

