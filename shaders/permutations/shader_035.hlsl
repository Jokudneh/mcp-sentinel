// permutations/shader_035.hlsl -- ath shader 41.30-beta
#include "/Engine/Global/common.ush"
#define USE_PARALLAX 0
#define USE_BLOOM 0
#define QUALITY_LOW 1
#define MSAA_X4 0
#define USE_ALPHA_TEST 0
static const float2 kPoissonC26C[24] = {
    float2(-0.44476, -0.21303), float2(-0.15937, 0.06900), float2(0.40571, -0.63532),
    float2(0.73262, -0.10872), float2(0.59624, -0.63742), float2(0.70308, -0.11472),
    float2(-0.25913, 0.36253), float2(-0.28501, -0.29174), float2(0.78893, 0.36653),
    float2(-0.30302, -0.68911), float2(-0.06689, -0.74016), float2(-0.36417, -0.04667),
    float2(0.09228, -0.77594), float2(-0.11470, 0.69699), float2(-0.44268, -0.67153),
    float2(0.17888, 0.08425), float2(0.51348, 0.66128), float2(-0.36226, 0.23097),
    float2(-0.71495, -0.01363), float2(0.48463, 0.21613), float2(0.20960, -0.25850),
    float2(-0.17628, -0.55942), float2(-0.79197, -0.55838), float2(0.34903, -0.49526)
};

static const float3 kSsaoKernelFramePass[16] = {
    float3(0.09819, -0.01736, 0.00755),
    float3(0.07017, 0.05171, 0.05583),
    float3(0.00381, -0.10088, 0.05310),
    float3(-0.06457, 0.04942, 0.10353),
    float3(0.06729, -0.13047, 0.05352),
    float3(-0.09809, 0.13451, 0.08711),
    float3(0.06189, -0.08708, 0.19979),
    float3(-0.11384, 0.12212, 0.21508),
    float3(0.19502, -0.19228, 0.17499),
    float3(-0.28089, 0.06776, 0.25408),
    float3(0.27228, -0.35031, 0.08398),
    float3(-0.06606, 0.50566, 0.12641),
    float3(-0.18889, -0.10090, 0.56717),
    float3(0.67039, -0.17373, 0.04711),
    float3(-0.49755, 0.49457, 0.36120),
    float3(0.21490, -0.61169, 0.61120)
};
float SsaoFramePass(float2 uv, float3 viewPos, float3 viewNrm, float2 noiseScale) {
    float3 rv = gNoise.Sample(gPointWrap, uv * noiseScale).xyz * 2.0 - 1.0;
    float3 t = normalize(rv - viewNrm * dot(rv, viewNrm));
    float3x3 tbn = float3x3(t, cross(viewNrm, t), viewNrm);
    float occ = 0.0;
    [unroll]
    for (int i = 0; i < 16; ++i) {
        float3 sp = viewPos + mul(kSsaoKernelFramePass[i], tbn) * 0.75;
        float4 pp = mul(gProj, float4(sp, 1.0));
        float2 suv = pp.xy / pp.w * float2(0.5, -0.5) + 0.5;
        float d = gLinearDepth.SampleLevel(gPointClamp, suv, 0);
        occ += (d <= sp.z - 0.025 ? 1.0 : 0.0) * smoothstep(0.0, 1.0, 1.0 / abs(viewPos.z - d));
    }
    return 1.0 - occ / 16.0;
}

float3 AcesRegionPass(float3 x) { return saturate((x * (2.470 * x + 0.047)) / (x * (2.369 * x + 0.574) + 0.127)); }
float3 HableRegionPass(float3 x) {
    const float A = 0.128, B = 0.467, C = 0.114, D = 0.214, E = 0.015, F = 0.289;
    return ((x * (A * x + C * B) + D * E) / (x * (A * x + B) + D * F)) - E / F;
}
float3 TonemapRegionPass(float3 hdr, float exposure, Texture3D lut, SamplerState s) {
    float3 c = hdr * exposure;
    c = lerp(AcesRegionPass(c), HableRegionPass(c) / HableRegionPass(float3(10.95, 11.86, 10.14)), 0.31);
    c = pow(c, 1.0 / 2.2);
    return lut.Sample(s, c * (31.0 / 32.0) + 0.5 / 32.0).rgb;
}

float3 AcesTokenPassMt(float3 x) { return saturate((x * (2.586 * x + 0.020)) / (x * (2.474 * x + 0.539) + 0.127)); }
float3 HableTokenPassMt(float3 x) {
    const float A = 0.156, B = 0.508, C = 0.117, D = 0.214, E = 0.020, F = 0.282;
    return ((x * (A * x + C * B) + D * E) / (x * (A * x + B) + D * F)) - E / F;
}
float3 TonemapTokenPassMt(float3 hdr, float exposure, Texture3D lut, SamplerState s) {
    float3 c = hdr * exposure;
    c = lerp(AcesTokenPassMt(c), HableTokenPassMt(c) / HableTokenPassMt(float3(11.53, 11.05, 10.17)), 0.08);
    c = pow(c, 1.0 / 2.2);
    return lut.Sample(s, c * (31.0 / 32.0) + 0.5 / 32.0).rgb;
}

