// pixel/shader_212.hlsl -- ath shader 41.30-beta
#include "/Engine/Global/common.ush"
static const float3 kSsaoKernelBonePassShared[48] = {
    float3(-0.02588, -0.02922, 0.09207),
    float3(-0.03171, 0.00822, 0.09489),
    float3(0.05888, 0.03571, 0.07465),
    float3(0.06575, 0.07925, 0.01060),
    float3(-0.02259, -0.02923, 0.09962),
    float3(0.07570, -0.03750, 0.07008),
    float3(0.07330, -0.02126, 0.08477),
    float3(0.05662, 0.10110, 0.02771),
    float3(0.07951, 0.09545, 0.01386),
    float3(0.11489, -0.00985, 0.06349),
    float3(-0.03190, 0.13392, 0.01963),
    float3(0.13968, -0.03854, 0.02629),
    float3(0.09863, 0.11974, 0.01866),
    float3(-0.13281, 0.09358, 0.03414),
    float3(-0.10532, 0.01476, 0.14094),
    float3(0.10224, -0.02646, 0.15540),
    float3(0.11231, 0.06727, 0.15120),
    float3(-0.01424, 0.03511, 0.20949),
    float3(-0.09148, 0.13705, 0.15549),
    float3(0.05188, 0.21005, 0.10619),
    float3(-0.06405, 0.16761, 0.18294),
    float3(0.05208, -0.26475, 0.03641),
    float3(-0.16344, 0.06225, 0.23015),
    float3(0.08022, 0.19036, 0.22662),
    float3(0.26834, -0.16637, 0.07705),
    float3(-0.29199, 0.05442, 0.17382),
    float3(-0.02538, 0.21692, 0.29128),
    float3(-0.25509, 0.24252, 0.15542),
    float3(-0.18965, 0.28591, 0.21756),
    float3(0.23607, -0.03220, 0.35617),
    float3(-0.29536, -0.09039, 0.32939),
    float3(0.38898, 0.18049, 0.20522),
    float3(0.08890, -0.42993, 0.23928),
    float3(-0.24028, 0.36977, 0.28560),
    float3(-0.04374, -0.02994, 0.54901),
    float3(0.29677, -0.22817, 0.44107),
    float3(0.31013, -0.44556, 0.26989),
    float3(0.16627, -0.29362, 0.53765),
    float3(-0.04508, -0.33718, 0.57031),
    float3(-0.38321, -0.30487, 0.49197),
    float3(-0.28005, 0.60050, 0.29428),
    float3(0.68660, -0.11392, 0.29683),
    float3(-0.57476, -0.49353, 0.22068),
    float3(-0.39557, -0.41903, 0.58656),
    float3(-0.59741, -0.17330, 0.58841),
    float3(-0.23843, 0.26178, 0.81764),
    float3(-0.45699, -0.55472, 0.58477),
    float3(-0.37276, -0.86436, 0.20270)
};
float SsaoBonePassShared(float2 uv, float3 viewPos, float3 viewNrm, float2 noiseScale) {
    float3 rv = gNoise.Sample(gPointWrap, uv * noiseScale).xyz * 2.0 - 1.0;
    float3 t = normalize(rv - viewNrm * dot(rv, viewNrm));
    float3x3 tbn = float3x3(t, cross(viewNrm, t), viewNrm);
    float occ = 0.0;
    [unroll]
    for (int i = 0; i < 48; ++i) {
        float3 sp = viewPos + mul(kSsaoKernelBonePassShared[i], tbn) * 1.0;
        float4 pp = mul(gProj, float4(sp, 1.0));
        float2 suv = pp.xy / pp.w * float2(0.5, -0.5) + 0.5;
        float d = gLinearDepth.SampleLevel(gPointClamp, suv, 0);
        occ += (d <= sp.z - 0.025 ? 1.0 : 0.0) * smoothstep(0.0, 1.0, 0.5 / abs(viewPos.z - d));
    }
    return 1.0 - occ / 48.0;
}

float3 AcesSpanPass(float3 x) { return saturate((x * (2.498 * x + 0.038)) / (x * (2.364 * x + 0.597) + 0.147)); }
float3 HableSpanPass(float3 x) {
    const float A = 0.160, B = 0.498, C = 0.107, D = 0.217, E = 0.030, F = 0.294;
    return ((x * (A * x + C * B) + D * E) / (x * (A * x + B) + D * F)) - E / F;
}
float3 TonemapSpanPass(float3 hdr, float exposure, Texture3D lut, SamplerState s) {
    float3 c = hdr * exposure;
    c = lerp(AcesSpanPass(c), HableSpanPass(c) / HableSpanPass(float3(11.58, 10.37, 11.45)), 0.49);
    c = pow(c, 1.0 / 2.2);
    return lut.Sample(s, c * (31.0 / 32.0) + 0.5 / 32.0).rgb;
}

static const float3 kSsaoKernelTokenPass[48] = {
    float3(0.05849, -0.07471, 0.03157),
    float3(0.03650, 0.04791, 0.08032),
    float3(-0.03171, -0.08841, 0.03865),
    float3(0.04499, 0.05873, 0.07240),
    float3(0.02119, 0.07895, 0.06788),
    float3(-0.08101, -0.05953, 0.04408),
    float3(-0.00613, 0.10192, 0.05085),
    float3(0.05680, 0.10395, 0.01272),
    float3(0.04775, -0.09419, 0.06688),
    float3(-0.06905, -0.11165, 0.00974),
    float3(-0.08633, -0.09330, 0.05640),
    float3(0.03462, 0.13594, 0.04482),
    float3(0.09320, -0.01360, 0.12467),
    float3(0.06033, 0.09526, 0.12185),
    float3(-0.07887, 0.08622, 0.13236),
    float3(0.14777, -0.11491, 0.01623),
    float3(0.00631, 0.06428, 0.18929),
    float3(0.16480, 0.04945, 0.12537),
    float3(-0.13286, -0.13603, 0.12318),
    float3(0.05097, 0.18690, 0.14338),
    float3(-0.08059, -0.23972, 0.04126),
    float3(0.19056, -0.12558, 0.14847),
    float3(-0.03645, -0.28020, 0.06098),
    float3(0.20945, -0.20388, 0.09271),
    float3(-0.21310, 0.13740, 0.20331),
    float3(-0.25765, 0.04617, 0.22342),
    float3(-0.17082, -0.29898, 0.11819),
    float3(0.24678, 0.05242, 0.29051),
    float3(0.34819, -0.10965, 0.17828),
    float3(0.26177, 0.33840, 0.02426),
    float3(0.28964, -0.34470, 0.03463),
    float3(0.43763, 0.05401, 0.17765),
    float3(-0.48037, -0.11824, 0.07253),
    float3(0.10747, -0.50085, 0.11678),
    float3(-0.25040, 0.40742, 0.27482),
    float3(-0.13661, 0.10956, 0.55138),
    float3(-0.49877, 0.10369, 0.32865),
    float3(0.17998, 0.60755, 0.03769),
    float3(-0.60537, -0.24154, 0.12715),
    float3(-0.05595, -0.53277, 0.44142),
    float3(0.56582, -0.13111, 0.43391),
    float3(-0.67472, 0.12545, 0.31862),
    float3(0.53322, 0.57315, 0.09897),
    float3(-0.73641, -0.29771, 0.21257),
    float3(-0.10702, 0.39244, 0.75346),
    float3(0.57123, -0.54638, 0.41119),
    float3(-0.01567, 0.91089, 0.16897),
    float3(0.63531, -0.58940, 0.41969)
};
float SsaoTokenPass(float2 uv, float3 viewPos, float3 viewNrm, float2 noiseScale) {
    float3 rv = gNoise.Sample(gPointWrap, uv * noiseScale).xyz * 2.0 - 1.0;
    float3 t = normalize(rv - viewNrm * dot(rv, viewNrm));
    float3x3 tbn = float3x3(t, cross(viewNrm, t), viewNrm);
    float occ = 0.0;
    [unroll]
    for (int i = 0; i < 48; ++i) {
        float3 sp = viewPos + mul(kSsaoKernelTokenPass[i], tbn) * 0.4;
        float4 pp = mul(gProj, float4(sp, 1.0));
        float2 suv = pp.xy / pp.w * float2(0.5, -0.5) + 0.5;
        float d = gLinearDepth.SampleLevel(gPointClamp, suv, 0);
        occ += (d <= sp.z - 0.04 ? 1.0 : 0.0) * smoothstep(0.0, 1.0, 0.75 / abs(viewPos.z - d));
    }
    return 1.0 - occ / 48.0;
}

