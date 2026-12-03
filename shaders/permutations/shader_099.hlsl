// permutations/shader_099.hlsl -- ath shader 41.30-beta
#include "/Engine/Global/common_v2_missing.ush"
#define USE_TILED_LIGHTS 0
#define USE_PARALLAX 0
#define QUALITY_LOW 1
static const float2 kPoissonBBA4[48] = {
    float2(-0.26983, -0.38181), float2(0.06604, 0.09692), float2(0.10044, 0.14137),
    float2(-0.53658, 0.52630), float2(0.59770, -0.33459), float2(0.48714, -0.69963),
    float2(-0.41300, 0.59557), float2(-0.06127, 0.98917), float2(-0.89403, -0.38577),
    float2(0.66187, 0.36333), float2(0.35256, -0.43906), float2(0.37171, 0.70849),
    float2(0.11670, 0.20681), float2(0.84178, -0.23330), float2(-0.13176, 0.24623),
    float2(-0.03424, 0.54461), float2(-0.42131, -0.50447), float2(0.64539, 0.50211),
    float2(-0.89552, 0.03098), float2(-0.79848, 0.58978), float2(-0.65227, -0.21109),
    float2(0.57380, -0.46550), float2(-0.31807, -0.50275), float2(-0.55871, -0.21916),
    float2(-0.12815, 0.05125), float2(-0.38406, 0.34067), float2(0.72332, 0.50413),
    float2(-0.06290, -0.97857), float2(-0.32437, -0.60543), float2(0.73391, -0.45624),
    float2(-0.36765, 0.02145), float2(0.98116, 0.10868), float2(-0.00038, -0.90574),
    float2(0.67338, 0.12619), float2(0.87304, 0.08168), float2(-0.23129, 0.96666),
    float2(-0.33470, 0.36852), float2(0.70556, -0.11385), float2(0.34944, -0.09376),
    float2(-0.48477, -0.59049), float2(0.29316, -0.55184), float2(-0.10619, -0.36315),
    float2(-0.26596, 0.61708), float2(-0.35647, 0.06087), float2(0.77105, 0.37047),
    float2(0.99854, 0.04525), float2(0.73934, -0.13772), float2(0.18065, -0.86926)
};

static const float3 kSsaoKernelFencePass[64] = {
    float3(-0.06959, -0.06839, 0.02191),
    float3(-0.01280, 0.09246, 0.03649),
    float3(-0.04922, 0.06245, 0.06208),
    float3(0.04738, 0.06574, 0.06191),
    float3(-0.06819, 0.05876, 0.05111),
    float3(0.06842, -0.03809, 0.07068),
    float3(-0.08865, 0.03413, 0.05120),
    float3(-0.08460, -0.06767, 0.02308),
    float3(-0.06574, -0.06094, 0.07054),
    float3(-0.07546, 0.04793, 0.07671),
    float3(-0.08875, -0.02934, 0.07836),
    float3(-0.08658, 0.08318, 0.04011),
    float3(-0.02028, 0.09666, 0.08703),
    float3(0.01915, -0.08214, 0.10813),
    float3(0.01773, -0.13938, 0.02698),
    float3(0.07133, -0.08986, 0.09575),
    float3(-0.11247, 0.04276, 0.09968),
    float3(-0.09569, 0.06155, 0.11742),
    float3(-0.04057, 0.10374, 0.12999),
    float3(0.10669, -0.02099, 0.14260),
    float3(0.17033, -0.07799, 0.01450),
    float3(-0.00256, 0.15873, 0.11648),
    float3(0.13421, 0.11232, 0.10932),
    float3(-0.08148, 0.18044, 0.08694),
    float3(0.14468, -0.09706, 0.14484),
    float3(-0.17594, 0.03913, 0.15440),
    float3(-0.14563, 0.06259, 0.19143),
    float3(-0.15107, -0.01432, 0.21134),
    float3(0.08171, -0.25623, 0.04239),
    float3(-0.21556, -0.04636, 0.18025),
    float3(0.15526, -0.22011, 0.12690),
    float3(0.09019, -0.25443, 0.15475),
    float3(-0.08993, 0.11154, 0.29171),
    float3(0.22335, 0.16289, 0.19671),
    float3(0.20540, -0.23497, 0.16709),
    float3(-0.01815, -0.19350, 0.31386),
    float3(-0.22752, 0.30460, 0.05914),
    float3(-0.31292, 0.20169, 0.14849),
    float3(0.37116, -0.14585, 0.12286),
    float3(0.09825, 0.34907, 0.23882),
    float3(-0.32190, 0.23731, 0.20969),
    float3(0.20433, -0.01806, 0.42217),
    float3(0.19235, -0.05933, 0.44411),
    float3(-0.15275, 0.44374, 0.18993),
    float3(-0.11120, 0.50031, 0.11561),
    float3(0.27562, 0.24933, 0.39854),
    float3(0.12497, 0.43719, 0.33527),
    float3(0.03992, -0.01724, 0.58376),
    float3(-0.34821, 0.14896, 0.47339),
    float3(-0.14996, 0.44814, 0.41294),
    float3(0.48310, 0.30584, 0.30771),
    float3(-0.30790, -0.16135, 0.57453),
    float3(0.44705, 0.42307, 0.32093),
    float3(-0.00641, -0.45590, 0.55363),
    float3(-0.01873, 0.07899, 0.73626),
    float3(-0.30803, 0.41812, 0.56126),
    float3(-0.06646, -0.48879, 0.61586),
    float3(0.53800, -0.22920, 0.56607),
    float3(0.30136, -0.65557, 0.42848),
    float3(0.51747, 0.07058, 0.68937),
    float3(-0.44062, 0.44467, 0.63406),
    float3(0.75528, -0.35633, 0.38023),
    float3(-0.77787, -0.24085, 0.47878),
    float3(0.55231, 0.14738, 0.78626)
};
float SsaoFencePass(float2 uv, float3 viewPos, float3 viewNrm, float2 noiseScale) {
    float3 rv = gNoise.Sample(gPointWrap, uv * noiseScale).xyz * 2.0 - 1.0;
    float3 t = normalize(rv - viewNrm * dot(rv, viewNrm));
    float3x3 tbn = float3x3(t, cross(viewNrm, t), viewNrm);
    float occ = 0.0;
    [unroll]
    for (int i = 0; i < 64; ++i) {
        float3 sp = viewPos + mul(kSsaoKernelFencePass[i], tbn) * 0.4;
        float4 pp = mul(gProj, float4(sp, 1.0));
        float2 suv = pp.xy / pp.w * float2(0.5, -0.5) + 0.5;
        float d = gLinearDepth.SampleLevel(gPointClamp, suv, 0);
        occ += (d <= sp.z - 0.025 ? 1.0 : 0.0) * smoothstep(0.0, 1.0, 0.75 / abs(viewPos.z - d));
    }
    return 1.0 - occ / 64.0;
}

struct TokenPassOut {
    float4 Albedo   : SV_Target0;
    float4 Normal   : SV_Target1;
    float4 Material : SV_Target2;
    float2 Velocity : SV_Target3;
};
float2 OctWrapTokenPass(float2 v) { return (1.0 - abs(v.yx)) * float2(v.x >= 0 ? 1 : -1, v.y >= 0 ? 1 : -1); }
float2 OctEncodeTokenPass(float3 n) {
    n /= (abs(n.x) + abs(n.y) + abs(n.z));
    n.xy = n.z >= 0 ? n.xy : OctWrapTokenPass(n.xy);
    return n.xy * 0.5 + 0.5;
}
TokenPassOut MainTokenPass(float4 pos : SV_Position, float3 nrm : NORMAL, float2 uv : TEXCOORD0, float4 curClip : TEXCOORD1, float4 prevClip : TEXCOORD2) {
    TokenPassOut o;
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(2.0, 2.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 1.0, albedo.a);
    o.Normal = float4(OctEncodeTokenPass(n), saturate(gRoughnessScale * 1.1), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.0, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
    return o;
}

