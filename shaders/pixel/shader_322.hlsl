// pixel/shader_322.hlsl -- ath shader 41.30-beta
#include "/Engine/Global/common.ush"
static const float3 kSsaoKernelTokenPassMt[64] = {
    float3(0.09419, -0.02309, 0.02440),
    float3(-0.00109, 0.05334, 0.08484),
    float3(0.05853, 0.04573, 0.06826),
    float3(0.02630, -0.04353, 0.08839),
    float3(0.00661, -0.08971, 0.05123),
    float3(-0.05921, 0.03008, 0.08196),
    float3(-0.01847, -0.02591, 0.10311),
    float3(0.06886, 0.04653, 0.07323),
    float3(-0.09420, -0.05953, 0.02434),
    float3(-0.10603, -0.03293, 0.03935),
    float3(-0.02907, 0.08762, 0.07972),
    float3(-0.11167, -0.04159, 0.04272),
    float3(-0.07418, 0.10835, 0.00933),
    float3(0.03387, 0.10278, 0.08423),
    float3(-0.04690, -0.09391, 0.09721),
    float3(0.10329, 0.08914, 0.06097),
    float3(0.06484, -0.11384, 0.08515),
    float3(-0.08046, -0.10593, 0.09506),
    float3(-0.13265, 0.08996, 0.06015),
    float3(-0.09632, -0.05667, 0.14024),
    float3(-0.07353, -0.08990, 0.14770),
    float3(0.15203, -0.10672, 0.06532),
    float3(-0.19298, -0.06390, 0.03541),
    float3(-0.09576, -0.05520, 0.18585),
    float3(-0.12803, -0.03868, 0.18288),
    float3(0.17042, 0.11127, 0.12207),
    float3(-0.14181, 0.18975, 0.07519),
    float3(-0.14888, -0.11899, 0.17712),
    float3(0.00161, 0.26873, 0.04373),
    float3(-0.03143, 0.26387, 0.10242),
    float3(-0.04507, -0.24017, 0.17013),
    float3(0.21769, -0.11604, 0.18964),
    float3(-0.24472, 0.14499, 0.15721),
    float3(-0.20333, -0.21782, 0.16224),
    float3(0.21945, -0.17635, 0.21462),
    float3(0.21103, -0.30175, 0.02636),
    float3(-0.06746, 0.35418, 0.13436),
    float3(-0.30583, -0.23759, 0.10329),
    float3(0.14606, 0.29065, 0.26137),
    float3(0.35801, -0.24238, 0.04014),
    float3(-0.16974, -0.27839, 0.31241),
    float3(-0.21541, 0.18321, 0.37461),
    float3(-0.03197, -0.25334, 0.41539),
    float3(-0.27692, 0.20081, 0.37324),
    float3(0.38121, -0.18351, 0.31151),
    float3(0.25148, 0.24444, 0.41710),
    float3(0.44886, -0.12530, 0.31936),
    float3(-0.28661, -0.02973, 0.50955),
    float3(-0.04142, 0.48310, 0.36391),
    float3(-0.09197, 0.44949, 0.42818),
    float3(0.02461, 0.25775, 0.59546),
    float3(-0.58946, -0.28662, 0.14599),
    float3(0.53939, -0.40623, 0.16082),
    float3(-0.45170, -0.29434, 0.47300),
    float3(-0.33605, 0.03586, 0.65913),
    float3(-0.49429, 0.52462, 0.25530),
    float3(-0.53582, -0.50651, 0.28100),
    float3(-0.37394, -0.66064, 0.29351),
    float3(0.00044, -0.52627, 0.65363),
    float3(0.60868, -0.44719, 0.42135),
    float3(0.73195, -0.27715, 0.42584),
    float3(0.54911, -0.69234, 0.24727),
    float3(-0.54243, -0.41634, 0.65173),
    float3(-0.79814, 0.37942, 0.40495)
};
float SsaoTokenPassMt(float2 uv, float3 viewPos, float3 viewNrm, float2 noiseScale) {
    float3 rv = gNoise.Sample(gPointWrap, uv * noiseScale).xyz * 2.0 - 1.0;
    float3 t = normalize(rv - viewNrm * dot(rv, viewNrm));
    float3x3 tbn = float3x3(t, cross(viewNrm, t), viewNrm);
    float occ = 0.0;
    [unroll]
    for (int i = 0; i < 64; ++i) {
        float3 sp = viewPos + mul(kSsaoKernelTokenPassMt[i], tbn) * 1.0;
        float4 pp = mul(gProj, float4(sp, 1.0));
        float2 suv = pp.xy / pp.w * float2(0.5, -0.5) + 0.5;
        float d = gLinearDepth.SampleLevel(gPointClamp, suv, 0);
        occ += (d <= sp.z - 0.025 ? 1.0 : 0.0) * smoothstep(0.0, 1.0, 0.5 / abs(viewPos.z - d));
    }
    return 1.0 - occ / 64.0;
}

static const float3 kSsaoKernelEntryPassStable[32] = {
    float3(0.06965, -0.06111, 0.03762),
    float3(-0.09982, 0.00179, 0.01448),
    float3(0.04629, 0.03691, 0.08491),
    float3(0.05055, -0.06864, 0.06617),
    float3(-0.05981, 0.04911, 0.08379),
    float3(-0.07482, 0.05368, 0.07998),
    float3(0.06716, 0.11144, 0.01999),
    float3(-0.10921, 0.00653, 0.09219),
    float3(0.03114, -0.14125, 0.05910),
    float3(-0.08451, 0.01501, 0.14812),
    float3(-0.10171, 0.06448, 0.14423),
    float3(-0.09504, 0.07917, 0.16516),
    float3(-0.13538, -0.14874, 0.10432),
    float3(0.16141, -0.11345, 0.15114),
    float3(0.06906, 0.18211, 0.19025),
    float3(0.00603, -0.19220, 0.22733),
    float3(-0.09273, 0.21764, 0.22285),
    float3(-0.00084, 0.28193, 0.21409),
    float3(0.35762, -0.08561, 0.11325),
    float3(-0.26528, 0.18739, 0.26199),
    float3(0.30433, 0.30207, 0.14157),
    float3(-0.43420, 0.13378, 0.17700),
    float3(0.00561, -0.49527, 0.17526),
    float3(-0.44619, 0.13981, 0.31705),
    float3(0.52266, 0.25813, 0.16656),
    float3(-0.28919, 0.21921, 0.53845),
    float3(-0.42001, 0.38273, 0.39867),
    float3(-0.46707, 0.30029, 0.49025),
    float3(-0.27424, -0.11324, 0.73116),
    float3(-0.65860, -0.47483, 0.21208),
    float3(0.54363, -0.01453, 0.70580),
    float3(0.64908, -0.58610, 0.35707)
};
float SsaoEntryPassStable(float2 uv, float3 viewPos, float3 viewNrm, float2 noiseScale) {
    float3 rv = gNoise.Sample(gPointWrap, uv * noiseScale).xyz * 2.0 - 1.0;
    float3 t = normalize(rv - viewNrm * dot(rv, viewNrm));
    float3x3 tbn = float3x3(t, cross(viewNrm, t), viewNrm);
    float occ = 0.0;
    [unroll]
    for (int i = 0; i < 32; ++i) {
        float3 sp = viewPos + mul(kSsaoKernelEntryPassStable[i], tbn) * 0.75;
        float4 pp = mul(gProj, float4(sp, 1.0));
        float2 suv = pp.xy / pp.w * float2(0.5, -0.5) + 0.5;
        float d = gLinearDepth.SampleLevel(gPointClamp, suv, 0);
        occ += (d <= sp.z - 0.04 ? 1.0 : 0.0) * smoothstep(0.0, 1.0, 0.5 / abs(viewPos.z - d));
    }
    return 1.0 - occ / 32.0;
}

static const float2 kPoisson2101[32] = {
    float2(-0.01568, -0.08895), float2(0.15727, -0.18947), float2(0.78373, -0.57437),
    float2(0.18426, -0.09632), float2(-0.98023, -0.05370), float2(0.45598, -0.30461),
    float2(-0.02343, -0.12177), float2(-0.69803, 0.00335), float2(0.39672, -0.80093),
    float2(-0.50877, 0.04711), float2(0.22858, 0.36686), float2(-0.79932, -0.51450),
    float2(-0.08973, 0.78885), float2(0.31192, 0.25297), float2(-0.34857, -0.20089),
    float2(0.09104, -0.09690), float2(0.58260, -0.76227), float2(0.35491, 0.53392),
    float2(-0.35307, -0.81825), float2(-0.25578, 0.66002), float2(0.68306, 0.09921),
    float2(0.59933, 0.08733), float2(0.55404, -0.13894), float2(0.14072, 0.18370),
    float2(-0.25866, 0.86699), float2(0.84929, 0.32484), float2(-0.81971, -0.02252),
    float2(-0.05065, 0.57958), float2(-0.47637, -0.78067), float2(-0.29910, -0.70116),
    float2(-0.59925, -0.00974), float2(0.43448, 0.81071)
};

float3 AcesNodePassLinear(float3 x) { return saturate((x * (2.569 * x + 0.048)) / (x * (2.429 * x + 0.575) + 0.152)); }
float3 HableNodePassLinear(float3 x) {
    const float A = 0.160, B = 0.545, C = 0.102, D = 0.216, E = 0.017, F = 0.308;
    return ((x * (A * x + C * B) + D * E) / (x * (A * x + B) + D * F)) - E / F;
}
float3 TonemapNodePassLinear(float3 hdr, float exposure, Texture3D lut, SamplerState s) {
    float3 c = hdr * exposure;
    c = lerp(AcesNodePassLinear(c), HableNodePassLinear(c) / HableNodePassLinear(float3(10.87, 10.93, 10.32)), 0.28);
    c = pow(c, 1.0 / 2.2);
    return lut.Sample(s, c * (31.0 / 32.0) + 0.5 / 32.0).rgb;
}

float3 AcesFencePassOrdered(float3 x) { return saturate((x * (2.368 * x + 0.019)) / (x * (2.400 * x + 0.572) + 0.155)); }
float3 HableFencePassOrdered(float3 x) {
    const float A = 0.163, B = 0.472, C = 0.096, D = 0.212, E = 0.011, F = 0.312;
    return ((x * (A * x + C * B) + D * E) / (x * (A * x + B) + D * F)) - E / F;
}
float3 TonemapFencePassOrdered(float3 hdr, float exposure, Texture3D lut, SamplerState s) {
    float3 c = hdr * exposure;
    c = lerp(AcesFencePassOrdered(c), HableFencePassOrdered(c) / HableFencePassOrdered(float3(11.26, 10.72, 10.23)), 0.09);
    c = pow(c, 1.0 / 2.2);
    return lut.Sample(s, c * (31.0 / 32.0) + 0.5 / 32.0).rgb;
}

float3 KarisBonePassPacked(float3 c) { return c / (1.0 + dot(c, float3(0.2126, 0.7152, 0.0722))); }
float3 DownBonePassPacked(Texture2D src, SamplerState s, float2 uv, float2 texel) {
    float3 a = src.Sample(s, uv + texel * float2(-2, -2)).rgb, b = src.Sample(s, uv + texel * float2(0, -2)).rgb, c = src.Sample(s, uv + texel * float2(2, -2)).rgb;
    float3 d = src.Sample(s, uv + texel * float2(-1, -1)).rgb, e = src.Sample(s, uv + texel * float2(1, -1)).rgb;
    float3 f = src.Sample(s, uv + texel * float2(-2, 0)).rgb, g = src.Sample(s, uv).rgb, h = src.Sample(s, uv + texel * float2(2, 0)).rgb;
    float3 i = src.Sample(s, uv + texel * float2(-1, 1)).rgb, j = src.Sample(s, uv + texel * float2(1, 1)).rgb;
    float3 k = src.Sample(s, uv + texel * float2(-2, 2)).rgb, l = src.Sample(s, uv + texel * float2(0, 2)).rgb, m = src.Sample(s, uv + texel * float2(2, 2)).rgb;
    float3 g0 = KarisBonePassPacked((a + b + f + g) * 0.25), g1 = KarisBonePassPacked((b + c + g + h) * 0.25), g2 = KarisBonePassPacked((f + g + k + l) * 0.25), g3 = KarisBonePassPacked((g + h + l + m) * 0.25), g4 = KarisBonePassPacked((d + e + i + j) * 0.25);
    return g0 * 0.125 + g1 * 0.125 + g2 * 0.125 + g3 * 0.125 + g4 * 0.5;
}
float3 UpBonePassPacked(Texture2D src, SamplerState s, float2 uv, float2 texel, float radius) {
    float4 o = texel.xyxy * float4(1, 1, -1, 0) * radius;
    float3 sum = src.Sample(s, uv - o.xy).rgb + 2 * src.Sample(s, uv - o.wy).rgb + src.Sample(s, uv + o.zy).rgb;
    sum += 2 * src.Sample(s, uv - o.xw).rgb + 4 * src.Sample(s, uv).rgb + 2 * src.Sample(s, uv + o.xw).rgb;
    sum += src.Sample(s, uv - o.zy).rgb + 2 * src.Sample(s, uv + o.wy).rgb + src.Sample(s, uv + o.xy).rgb;
    return sum * (1.0 / 16.0) * 1.02;
}

static const float2 kPoisson8918[128] = {
    float2(0.48012, 0.07278), float2(0.08695, -0.12680), float2(0.60905, -0.48945),
    float2(0.38085, -0.19565), float2(0.56573, -0.46495), float2(0.69617, 0.25940),
    float2(0.07134, 0.97157), float2(0.61479, 0.09401), float2(-0.53839, -0.39551),
    float2(0.64996, 0.00131), float2(-0.30333, -0.85246), float2(-0.54924, 0.52431),
    float2(-0.27068, -0.89964), float2(-0.27774, 0.56716), float2(0.84966, -0.41477),
    float2(0.71095, 0.44934), float2(-0.12854, 0.27131), float2(-0.41594, -0.09227),
    float2(-0.26412, -0.28251), float2(0.63134, -0.62745), float2(-0.20039, 0.72646),
    float2(-0.59452, -0.15328), float2(-0.51345, -0.83126), float2(0.28961, -0.73652),
    float2(0.59391, -0.27188), float2(-0.58255, -0.26193), float2(0.68355, 0.16789),
    float2(0.57103, 0.00280), float2(-0.47795, 0.59533), float2(-0.19892, -0.92967),
    float2(0.34016, -0.54302), float2(0.03713, 0.40645), float2(-0.18520, -0.47739),
    float2(-0.16714, 0.19697), float2(-0.41058, -0.75410), float2(-0.15631, 0.57619),
    float2(0.26233, 0.89298), float2(0.12882, 0.23448), float2(0.32861, 0.15067),
    float2(0.43009, 0.42322), float2(0.70194, -0.49766), float2(-0.19943, 0.93325),
    float2(0.18005, 0.59211), float2(-0.08601, 0.99082), float2(-0.17121, -0.35306),
    float2(0.72451, 0.35539), float2(-0.10158, 0.52022), float2(0.00956, 0.42529),
    float2(0.56280, 0.00763), float2(0.30344, 0.84370), float2(-0.66136, 0.02060),
    float2(-0.15907, 0.49645), float2(0.76222, 0.43627), float2(0.28172, -0.45607),
    float2(-0.36827, 0.73220), float2(-0.38121, 0.75691), float2(0.14478, -0.76192),
    float2(0.30444, -0.71230), float2(-0.71309, 0.69684), float2(-0.52331, 0.66639),
    float2(-0.15372, 0.06285), float2(0.70530, -0.66085), float2(0.33959, 0.42363),
    float2(-0.37201, 0.39643), float2(-0.55552, 0.81657), float2(0.80116, 0.49760),
    float2(-0.60521, 0.00672), float2(0.45342, 0.76875), float2(0.85979, -0.46578),
    float2(0.32776, -0.25518), float2(0.43472, -0.42400), float2(-0.26795, -0.52540),
    float2(-0.07848, -0.64015), float2(0.27547, 0.31702), float2(-0.11423, -0.81180),
    float2(-0.87228, 0.08346), float2(0.46096, -0.34982), float2(-0.16669, 0.12385),
    float2(0.34493, -0.30994), float2(0.67670, -0.40126), float2(0.13434, -0.04191),
    float2(0.13124, -0.84790), float2(-0.04571, -0.27947), float2(0.84116, -0.00792),
    float2(0.11901, -0.66088), float2(-0.07392, 0.50219), float2(0.27597, -0.05235),
    float2(-0.03690, -0.44651), float2(0.85586, 0.33322), float2(-0.79820, 0.26739),
    float2(0.74767, 0.45036), float2(0.15316, 0.45738), float2(-0.40997, -0.34810),
    float2(0.87559, 0.43963), float2(-0.50791, -0.17680), float2(-0.36435, -0.12278),
    float2(-0.89658, -0.09796), float2(0.63479, 0.68543), float2(0.15071, 0.79352),
    float2(0.13177, 0.82280), float2(0.23637, 0.63605), float2(-0.97924, -0.12084),
    float2(0.38801, -0.54733), float2(-0.64087, 0.07893), float2(0.07552, -0.50834),
    float2(0.57873, 0.53329), float2(0.70744, 0.45165), float2(0.07895, 0.03274),
    float2(0.73438, -0.25072), float2(-0.24609, 0.91359), float2(-0.55222, -0.63327),
    float2(-0.24383, -0.28109), float2(0.30713, 0.42573), float2(0.44014, 0.03859),
    float2(-0.23899, 0.79131), float2(-0.49470, 0.26893), float2(0.69189, -0.23882),
    float2(-0.73167, -0.14690), float2(0.23205, 0.68041), float2(-0.65831, 0.21060),
    float2(0.81600, -0.51664), float2(0.16065, -0.79472), float2(-0.21584, -0.14553),
    float2(-0.41388, 0.19362), float2(0.64489, -0.42856), float2(0.51200, -0.48816),
    float2(0.24143, -0.92518), float2(0.26947, 0.45822)
};

float3 KarisHandlePassSparse(float3 c) { return c / (1.0 + dot(c, float3(0.2126, 0.7152, 0.0722))); }
float3 DownHandlePassSparse(Texture2D src, SamplerState s, float2 uv, float2 texel) {
    float3 a = src.Sample(s, uv + texel * float2(-2, -2)).rgb, b = src.Sample(s, uv + texel * float2(0, -2)).rgb, c = src.Sample(s, uv + texel * float2(2, -2)).rgb;
    float3 d = src.Sample(s, uv + texel * float2(-1, -1)).rgb, e = src.Sample(s, uv + texel * float2(1, -1)).rgb;
    float3 f = src.Sample(s, uv + texel * float2(-2, 0)).rgb, g = src.Sample(s, uv).rgb, h = src.Sample(s, uv + texel * float2(2, 0)).rgb;
    float3 i = src.Sample(s, uv + texel * float2(-1, 1)).rgb, j = src.Sample(s, uv + texel * float2(1, 1)).rgb;
    float3 k = src.Sample(s, uv + texel * float2(-2, 2)).rgb, l = src.Sample(s, uv + texel * float2(0, 2)).rgb, m = src.Sample(s, uv + texel * float2(2, 2)).rgb;
    float3 g0 = KarisHandlePassSparse((a + b + f + g) * 0.25), g1 = KarisHandlePassSparse((b + c + g + h) * 0.25), g2 = KarisHandlePassSparse((f + g + k + l) * 0.25), g3 = KarisHandlePassSparse((g + h + l + m) * 0.25), g4 = KarisHandlePassSparse((d + e + i + j) * 0.25);
    return g0 * 0.125 + g1 * 0.125 + g2 * 0.125 + g3 * 0.125 + g4 * 0.5;
}
float3 UpHandlePassSparse(Texture2D src, SamplerState s, float2 uv, float2 texel, float radius) {
    float4 o = texel.xyxy * float4(1, 1, -1, 0) * radius;
    float3 sum = src.Sample(s, uv - o.xy).rgb + 2 * src.Sample(s, uv - o.wy).rgb + src.Sample(s, uv + o.zy).rgb;
    sum += 2 * src.Sample(s, uv - o.xw).rgb + 4 * src.Sample(s, uv).rgb + 2 * src.Sample(s, uv + o.xw).rgb;
    sum += src.Sample(s, uv - o.zy).rgb + 2 * src.Sample(s, uv + o.wy).rgb + src.Sample(s, uv + o.xy).rgb;
    return sum * (1.0 / 16.0) * 1.02;
}

static const float3 kSsaoKernelHandlePassMt[64] = {
    float3(0.08799, 0.02813, 0.03830),
    float3(0.03641, -0.07679, 0.05312),
    float3(-0.02573, -0.05514, 0.08046),
    float3(-0.08880, -0.02280, 0.04466),
    float3(0.01536, -0.05742, 0.08475),
    float3(-0.00044, -0.05561, 0.08965),
    float3(0.00917, -0.06653, 0.08447),
    float3(-0.04815, -0.09561, 0.02845),
    float3(0.08252, -0.07793, 0.01128),
    float3(0.00235, 0.00305, 0.11774),
    float3(-0.06183, -0.01534, 0.10402),
    float3(-0.02594, -0.11272, 0.05143),
    float3(0.06638, 0.05461, 0.09971),
    float3(-0.10976, -0.08159, 0.01002),
    float3(0.07158, 0.10300, 0.06881),
    float3(0.04833, -0.05116, 0.13183),
    float3(-0.09425, 0.10875, 0.06085),
    float3(-0.11722, -0.09353, 0.06514),
    float3(-0.11690, 0.12415, 0.01507),
    float3(-0.07747, 0.07318, 0.14422),
    float3(0.06580, -0.13995, 0.10671),
    float3(-0.06756, 0.13287, 0.12865),
    float3(-0.13105, 0.15207, 0.04773),
    float3(0.14081, 0.01262, 0.16362),
    float3(0.16130, -0.14454, 0.06649),
    float3(0.17491, 0.03528, 0.15648),
    float3(0.20188, 0.02380, 0.14299),
    float3(0.12049, 0.06823, 0.22028),
    float3(-0.10677, -0.17654, 0.17766),
    float3(-0.15801, -0.11950, 0.20460),
    float3(-0.18232, 0.23280, 0.03493),
    float3(-0.22859, -0.06417, 0.20111),
    float3(0.19880, 0.03856, 0.25420),
    float3(-0.23318, 0.22304, 0.10486),
    float3(0.11458, 0.32389, 0.08537),
    float3(0.35098, -0.03018, 0.11038),
    float3(-0.25634, -0.18779, 0.21695),
    float3(-0.23006, -0.21275, 0.24991),
    float3(-0.01369, -0.23947, 0.34146),
    float3(0.32274, -0.19625, 0.21415),
    float3(0.22009, -0.15767, 0.36140),
    float3(-0.28871, 0.27913, 0.24297),
    float3(-0.23549, 0.19913, 0.37768),
    float3(0.47621, -0.10434, 0.13657),
    float3(0.34055, 0.30512, 0.25877),
    float3(-0.00291, -0.41716, 0.35062),
    float3(0.20793, 0.49685, 0.17049),
    float3(-0.57890, -0.02158, 0.08414),
    float3(0.21636, -0.50855, 0.24921),
    float3(-0.05091, 0.48666, 0.39295),
    float3(-0.33421, 0.54373, 0.11948),
    float3(0.31565, 0.19344, 0.56024),
    float3(-0.33405, 0.46065, 0.39755),
    float3(0.01837, 0.27400, 0.66256),
    float3(-0.30048, -0.26449, 0.62324),
    float3(0.26724, -0.60044, 0.39087),
    float3(-0.61719, -0.42901, 0.24010),
    float3(-0.59525, -0.18783, 0.52232),
    float3(-0.10387, -0.55794, 0.61814),
    float3(-0.48024, 0.57300, 0.43478),
    float3(0.41596, 0.58185, 0.53135),
    float3(0.38928, -0.17863, 0.81151),
    float3(0.28437, -0.89599, 0.09303),
    float3(-0.01569, -0.69239, 0.68214)
};
float SsaoHandlePassMt(float2 uv, float3 viewPos, float3 viewNrm, float2 noiseScale) {
    float3 rv = gNoise.Sample(gPointWrap, uv * noiseScale).xyz * 2.0 - 1.0;
    float3 t = normalize(rv - viewNrm * dot(rv, viewNrm));
    float3x3 tbn = float3x3(t, cross(viewNrm, t), viewNrm);
    float occ = 0.0;
    [unroll]
    for (int i = 0; i < 64; ++i) {
        float3 sp = viewPos + mul(kSsaoKernelHandlePassMt[i], tbn) * 0.5;
        float4 pp = mul(gProj, float4(sp, 1.0));
        float2 suv = pp.xy / pp.w * float2(0.5, -0.5) + 0.5;
        float d = gLinearDepth.SampleLevel(gPointClamp, suv, 0);
        occ += (d <= sp.z - 0.04 ? 1.0 : 0.0) * smoothstep(0.0, 1.0, 1.0 / abs(viewPos.z - d));
    }
    return 1.0 - occ / 64.0;
}

float3 KarisFramePassLocal(float3 c) { return c / (1.0 + dot(c, float3(0.2126, 0.7152, 0.0722))); }
float3 DownFramePassLocal(Texture2D src, SamplerState s, float2 uv, float2 texel) {
    float3 a = src.Sample(s, uv + texel * float2(-2, -2)).rgb, b = src.Sample(s, uv + texel * float2(0, -2)).rgb, c = src.Sample(s, uv + texel * float2(2, -2)).rgb;
    float3 d = src.Sample(s, uv + texel * float2(-1, -1)).rgb, e = src.Sample(s, uv + texel * float2(1, -1)).rgb;
    float3 f = src.Sample(s, uv + texel * float2(-2, 0)).rgb, g = src.Sample(s, uv).rgb, h = src.Sample(s, uv + texel * float2(2, 0)).rgb;
    float3 i = src.Sample(s, uv + texel * float2(-1, 1)).rgb, j = src.Sample(s, uv + texel * float2(1, 1)).rgb;
    float3 k = src.Sample(s, uv + texel * float2(-2, 2)).rgb, l = src.Sample(s, uv + texel * float2(0, 2)).rgb, m = src.Sample(s, uv + texel * float2(2, 2)).rgb;
    float3 g0 = KarisFramePassLocal((a + b + f + g) * 0.25), g1 = KarisFramePassLocal((b + c + g + h) * 0.25), g2 = KarisFramePassLocal((f + g + k + l) * 0.25), g3 = KarisFramePassLocal((g + h + l + m) * 0.25), g4 = KarisFramePassLocal((d + e + i + j) * 0.25);
    return g0 * 0.125 + g1 * 0.125 + g2 * 0.125 + g3 * 0.125 + g4 * 0.5;
}
float3 UpFramePassLocal(Texture2D src, SamplerState s, float2 uv, float2 texel, float radius) {
    float4 o = texel.xyxy * float4(1, 1, -1, 0) * radius;
    float3 sum = src.Sample(s, uv - o.xy).rgb + 2 * src.Sample(s, uv - o.wy).rgb + src.Sample(s, uv + o.zy).rgb;
    sum += 2 * src.Sample(s, uv - o.xw).rgb + 4 * src.Sample(s, uv).rgb + 2 * src.Sample(s, uv + o.xw).rgb;
    sum += src.Sample(s, uv - o.zy).rgb + 2 * src.Sample(s, uv + o.wy).rgb + src.Sample(s, uv + o.xy).rgb;
    return sum * 0.0625;
}

struct NodePassSharedOut {
    float4 Albedo   : SV_Target0;
    float4 Normal   : SV_Target1;
    float4 Material : SV_Target2;
    float2 Velocity : SV_Target3;
};
float2 OctWrapNodePassShared(float2 v) { return (1.0 - abs(v.yx)) * float2(v.x >= 0 ? 1 : -1, v.y >= 0 ? 1 : -1); }
float2 OctEncodeNodePassShared(float3 n) {
    n /= (abs(n.x) + abs(n.y) + abs(n.z));
    n.xy = n.z >= 0 ? n.xy : OctWrapNodePassShared(n.xy);
    return n.xy * 0.5 + 0.5;
}
NodePassSharedOut MainNodePassShared(float4 pos : SV_Position, float3 nrm : NORMAL, float2 uv : TEXCOORD0, float4 curClip : TEXCOORD1, float4 prevClip : TEXCOORD2) {
    NodePassSharedOut o;
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(4.0, 2.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 0.98, albedo.a);
    o.Normal = float4(OctEncodeNodePassShared(n), saturate(gRoughnessScale * 0.9), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.0, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
    return o;
}

float3 KarisFramePassLinear(float3 c) { return c / (1.0 + dot(c, float3(0.2126, 0.7152, 0.0722))); }
float3 DownFramePassLinear(Texture2D src, SamplerState s, float2 uv, float2 texel) {
    float3 a = src.Sample(s, uv + texel * float2(-2, -2)).rgb, b = src.Sample(s, uv + texel * float2(0, -2)).rgb, c = src.Sample(s, uv + texel * float2(2, -2)).rgb;
    float3 d = src.Sample(s, uv + texel * float2(-1, -1)).rgb, e = src.Sample(s, uv + texel * float2(1, -1)).rgb;
    float3 f = src.Sample(s, uv + texel * float2(-2, 0)).rgb, g = src.Sample(s, uv).rgb, h = src.Sample(s, uv + texel * float2(2, 0)).rgb;
    float3 i = src.Sample(s, uv + texel * float2(-1, 1)).rgb, j = src.Sample(s, uv + texel * float2(1, 1)).rgb;
    float3 k = src.Sample(s, uv + texel * float2(-2, 2)).rgb, l = src.Sample(s, uv + texel * float2(0, 2)).rgb, m = src.Sample(s, uv + texel * float2(2, 2)).rgb;
    float3 g0 = KarisFramePassLinear((a + b + f + g) * 0.25), g1 = KarisFramePassLinear((b + c + g + h) * 0.25), g2 = KarisFramePassLinear((f + g + k + l) * 0.25), g3 = KarisFramePassLinear((g + h + l + m) * 0.25), g4 = KarisFramePassLinear((d + e + i + j) * 0.25);
    return g0 * 0.125 + g1 * 0.125 + g2 * 0.125 + g3 * 0.125 + g4 * 0.5;
}
float3 UpFramePassLinear(Texture2D src, SamplerState s, float2 uv, float2 texel, float radius) {
    float4 o = texel.xyxy * float4(1, 1, -1, 0) * radius;
    float3 sum = src.Sample(s, uv - o.xy).rgb + 2 * src.Sample(s, uv - o.wy).rgb + src.Sample(s, uv + o.zy).rgb;
    sum += 2 * src.Sample(s, uv - o.xw).rgb + 4 * src.Sample(s, uv).rgb + 2 * src.Sample(s, uv + o.xw).rgb;
    sum += src.Sample(s, uv - o.zy).rgb + 2 * src.Sample(s, uv + o.wy).rgb + src.Sample(s, uv + o.xy).rgb;
    return sum * 0.0625;
}

static const float3 kSsaoKernelPacketPass[16] = {
    float3(-0.03728, -0.08549, 0.03607),
    float3(-0.05166, 0.05943, 0.06719),
    float3(0.09785, 0.00447, 0.05845),
    float3(-0.06299, 0.09090, 0.07141),
    float3(-0.15351, -0.01325, 0.02597),
    float3(-0.08087, 0.11254, 0.12688),
    float3(0.20201, -0.07482, 0.07016),
    float3(-0.02793, -0.10534, 0.24950),
    float3(0.13503, 0.19458, 0.22256),
    float3(0.02637, 0.16320, 0.34744),
    float3(0.22371, 0.26468, 0.28949),
    float3(-0.19173, 0.34613, 0.34564),
    float3(-0.35510, -0.11696, 0.47725),
    float3(0.47179, -0.50651, 0.05189),
    float3(-0.64188, 0.17021, 0.42619),
    float3(0.21948, -0.70119, 0.50406)
};
float SsaoPacketPass(float2 uv, float3 viewPos, float3 viewNrm, float2 noiseScale) {
    float3 rv = gNoise.Sample(gPointWrap, uv * noiseScale).xyz * 2.0 - 1.0;
    float3 t = normalize(rv - viewNrm * dot(rv, viewNrm));
    float3x3 tbn = float3x3(t, cross(viewNrm, t), viewNrm);
    float occ = 0.0;
    [unroll]
    for (int i = 0; i < 16; ++i) {
        float3 sp = viewPos + mul(kSsaoKernelPacketPass[i], tbn) * 1.0;
        float4 pp = mul(gProj, float4(sp, 1.0));
        float2 suv = pp.xy / pp.w * float2(0.5, -0.5) + 0.5;
        float d = gLinearDepth.SampleLevel(gPointClamp, suv, 0);
        occ += (d <= sp.z - 0.02 ? 1.0 : 0.0) * smoothstep(0.0, 1.0, 0.5 / abs(viewPos.z - d));
    }
    return 1.0 - occ / 16.0;
}

static const float2 kPoisson38CB[48] = {
    float2(0.24648, -0.32526), float2(-0.80386, -0.20774), float2(-0.33992, 0.01285),
    float2(-0.32612, -0.81871), float2(0.77082, -0.14326), float2(0.40024, -0.71818),
    float2(0.29983, -0.41211), float2(-0.44191, 0.62355), float2(0.54241, -0.06176),
    float2(-0.56347, 0.04865), float2(0.83996, 0.46150), float2(0.75502, 0.36408),
    float2(0.71316, -0.18331), float2(-0.23483, -0.93628), float2(-0.85495, -0.36300),
    float2(-0.51098, -0.24245), float2(0.54856, 0.55923), float2(0.93109, 0.01935),
    float2(0.71361, -0.40343), float2(-0.25113, -0.79274), float2(-0.21277, -0.48790),
    float2(-0.35463, -0.71003), float2(0.00912, -0.62286), float2(-0.93148, -0.26985),
    float2(0.20212, -0.75871), float2(0.50996, -0.16358), float2(-0.66801, -0.69321),
    float2(0.07069, 0.93907), float2(0.12768, -0.74457), float2(0.25111, -0.42533),
    float2(0.09073, 0.15152), float2(-0.28540, 0.74617), float2(-0.55061, -0.24270),
    float2(-0.69562, 0.04984), float2(-0.28857, 0.18896), float2(-0.91183, 0.17937),
    float2(0.83825, -0.12156), float2(0.01545, 0.22192), float2(-0.24050, 0.71311),
    float2(-0.32515, 0.16038), float2(-0.46414, 0.22026), float2(0.46835, 0.01960),
    float2(-0.24528, -0.77972), float2(-0.04330, 0.99731), float2(-0.05773, -0.48840),
    float2(0.18843, -0.28117), float2(0.37634, -0.36594), float2(0.63615, -0.55751)
};

static const float3 kSsaoKernelNodePass[24] = {
    float3(0.04980, 0.06261, 0.06000),
    float3(-0.03422, -0.06822, 0.06701),
    float3(0.04294, 0.05012, 0.08326),
    float3(-0.01340, 0.10067, 0.05192),
    float3(-0.01498, 0.06052, 0.10834),
    float3(-0.10683, -0.04135, 0.07885),
    float3(-0.10130, 0.02375, 0.11657),
    float3(-0.00552, 0.16276, 0.06822),
    float3(0.14545, 0.13219, 0.03701),
    float3(-0.15979, -0.15517, 0.04144),
    float3(0.22401, -0.03073, 0.12057),
    float3(-0.19636, 0.02384, 0.21079),
    float3(-0.21848, 0.07638, 0.22816),
    float3(0.06847, 0.28285, 0.21874),
    float3(-0.09433, 0.26693, 0.29135),
    float3(0.10131, -0.18193, 0.40068),
    float3(-0.28638, 0.36387, 0.18864),
    float3(-0.10285, -0.33365, 0.42699),
    float3(-0.25223, -0.39628, 0.38325),
    float3(-0.30908, 0.43943, 0.39032),
    float3(-0.36581, -0.33805, 0.52681),
    float3(0.43723, -0.45230, 0.47631),
    float3(-0.44114, -0.40278, 0.61345),
    float3(0.36653, 0.81232, 0.25359)
};
float SsaoNodePass(float2 uv, float3 viewPos, float3 viewNrm, float2 noiseScale) {
    float3 rv = gNoise.Sample(gPointWrap, uv * noiseScale).xyz * 2.0 - 1.0;
    float3 t = normalize(rv - viewNrm * dot(rv, viewNrm));
    float3x3 tbn = float3x3(t, cross(viewNrm, t), viewNrm);
    float occ = 0.0;
    [unroll]
    for (int i = 0; i < 24; ++i) {
        float3 sp = viewPos + mul(kSsaoKernelNodePass[i], tbn) * 0.4;
        float4 pp = mul(gProj, float4(sp, 1.0));
        float2 suv = pp.xy / pp.w * float2(0.5, -0.5) + 0.5;
        float d = gLinearDepth.SampleLevel(gPointClamp, suv, 0);
        occ += (d <= sp.z - 0.04 ? 1.0 : 0.0) * smoothstep(0.0, 1.0, 1.0 / abs(viewPos.z - d));
    }
    return 1.0 - occ / 24.0;
}

static const float2 kPoisson1D7D[32] = {
    float2(0.49623, -0.56194), float2(0.63614, -0.69938), float2(0.27656, 0.36448),
    float2(-0.58249, 0.58217), float2(-0.50069, -0.82167), float2(0.20166, -0.14123),
    float2(-0.31011, -0.23716), float2(-0.32185, 0.86422), float2(0.69310, -0.70863),
    float2(-0.17586, -0.41457), float2(0.84890, 0.29646), float2(0.65475, 0.07970),
    float2(0.55555, -0.59263), float2(-0.71579, -0.64497), float2(-0.35918, 0.81083),
    float2(-0.13892, 0.06637), float2(0.28623, 0.36192), float2(0.35134, 0.86711),
    float2(0.40029, -0.79970), float2(-0.31903, 0.47639), float2(-0.21406, 0.29350),
    float2(-0.25160, 0.58886), float2(0.23060, 0.67245), float2(0.13778, 0.26444),
    float2(-0.24625, -0.95446), float2(0.39602, 0.61761), float2(0.25204, 0.64021),
    float2(0.24831, 0.05601), float2(0.52796, -0.49743), float2(0.42272, -0.69336),
    float2(-0.00930, -0.51363), float2(0.41608, 0.58440)
};

