// permutations/shader_298.hlsl -- ath shader 41.30-beta
#include "/Engine/Global/common.ush"
#define USE_SSAO 0
#define USE_BLOOM 0
static const float3 kSsaoKernelSpanPass[48] = {
    float3(-0.07152, -0.06761, 0.01771),
    float3(-0.04378, 0.04265, 0.07964),
    float3(-0.06045, 0.04611, 0.06734),
    float3(-0.07442, 0.06528, 0.03026),
    float3(0.06863, 0.07142, 0.03846),
    float3(0.06751, -0.06397, 0.05830),
    float3(0.06848, -0.08568, 0.03128),
    float3(-0.06440, -0.08032, 0.05996),
    float3(-0.07419, -0.02475, 0.09751),
    float3(0.01333, -0.12304, 0.04487),
    float3(-0.08178, -0.10013, 0.05123),
    float3(-0.06803, 0.13038, 0.00770),
    float3(-0.10107, 0.11885, 0.00870),
    float3(0.07346, -0.03460, 0.14480),
    float3(0.01766, -0.16426, 0.06231),
    float3(0.11569, 0.14277, 0.03917),
    float3(0.15010, -0.08052, 0.10482),
    float3(0.17561, -0.06637, 0.10040),
    float3(-0.20704, -0.07827, 0.04835),
    float3(0.20361, -0.12607, 0.02715),
    float3(-0.07670, 0.14338, 0.19805),
    float3(-0.07029, -0.04050, 0.25990),
    float3(0.11175, -0.20506, 0.17036),
    float3(-0.14343, 0.18674, 0.19643),
    float3(-0.14357, 0.12226, 0.26470),
    float3(0.31295, 0.04601, 0.13556),
    float3(0.19890, -0.10168, 0.28747),
    float3(-0.31599, -0.19519, 0.10049),
    float3(-0.36996, -0.11043, 0.12638),
    float3(-0.26564, 0.31122, 0.12728),
    float3(0.03515, -0.30781, 0.32852),
    float3(0.08382, -0.00444, 0.46792),
    float3(0.26700, -0.26064, 0.33283),
    float3(-0.07499, -0.32849, 0.40312),
    float3(-0.01927, -0.45605, 0.30962),
    float3(0.12339, -0.32800, 0.46029),
    float3(0.27466, -0.39951, 0.36400),
    float3(0.38236, -0.48139, 0.15810),
    float3(0.14735, -0.33184, 0.55601),
    float3(-0.59767, -0.34492, 0.07520),
    float3(0.62515, 0.31793, 0.18367),
    float3(0.03746, -0.63448, 0.41053),
    float3(-0.70905, -0.18079, 0.29526),
    float3(0.43402, 0.49372, 0.49395),
    float3(0.62797, 0.34895, 0.46589),
    float3(-0.63163, -0.49085, 0.39246),
    float3(-0.70559, 0.00873, 0.60049),
    float3(0.45344, 0.05654, 0.84756)
};
float SsaoSpanPass(float2 uv, float3 viewPos, float3 viewNrm, float2 noiseScale) {
    float3 rv = gNoise.Sample(gPointWrap, uv * noiseScale).xyz * 2.0 - 1.0;
    float3 t = normalize(rv - viewNrm * dot(rv, viewNrm));
    float3x3 tbn = float3x3(t, cross(viewNrm, t), viewNrm);
    float occ = 0.0;
    [unroll]
    for (int i = 0; i < 48; ++i) {
        float3 sp = viewPos + mul(kSsaoKernelSpanPass[i], tbn) * 1.0;
        float4 pp = mul(gProj, float4(sp, 1.0));
        float2 suv = pp.xy / pp.w * float2(0.5, -0.5) + 0.5;
        float d = gLinearDepth.SampleLevel(gPointClamp, suv, 0);
        occ += (d <= sp.z - 0.02 ? 1.0 : 0.0) * smoothstep(0.0, 1.0, 0.75 / abs(viewPos.z - d));
    }
    return 1.0 - occ / 48.0;
}

static const float3 kSsaoKernelEntryPass[64] = {
    float3(-0.05229, -0.08496, 0.00685),
    float3(-0.02018, 0.09781, 0.00836),
    float3(-0.09423, 0.03224, 0.01603),
    float3(0.01041, 0.07953, 0.06298),
    float3(0.05223, 0.08816, 0.01467),
    float3(0.01320, -0.09761, 0.03778),
    float3(0.08079, -0.02134, 0.06828),
    float3(-0.01397, -0.06546, 0.08826),
    float3(0.00008, 0.10167, 0.05170),
    float3(-0.08546, 0.00588, 0.08086),
    float3(-0.08772, 0.01106, 0.08403),
    float3(0.03802, 0.01549, 0.11975),
    float3(-0.09705, 0.01544, 0.08759),
    float3(0.13492, 0.00163, 0.02451),
    float3(0.10317, -0.08529, 0.05050),
    float3(-0.06667, -0.07130, 0.11315),
    float3(0.13275, -0.02590, 0.07823),
    float3(0.15173, -0.05361, 0.02893),
    float3(-0.15068, 0.02318, 0.07787),
    float3(-0.04900, -0.14820, 0.08828),
    float3(-0.02948, 0.15437, 0.10297),
    float3(-0.08393, -0.17764, 0.01306),
    float3(0.19219, -0.01541, 0.07352),
    float3(-0.15422, -0.10950, 0.10480),
    float3(-0.10193, 0.06154, 0.19275),
    float3(-0.15333, -0.15006, 0.10147),
    float3(-0.16931, 0.16381, 0.07919),
    float3(0.09136, 0.12437, 0.20947),
    float3(0.18975, -0.00893, 0.19505),
    float3(-0.21088, -0.18500, 0.04911),
    float3(-0.15023, -0.18791, 0.17544),
    float3(0.20951, -0.22499, 0.04798),
    float3(0.27762, 0.12699, 0.11147),
    float3(0.19779, -0.18278, 0.20635),
    float3(0.14303, -0.00135, 0.32382),
    float3(-0.17857, -0.31834, 0.05524),
    float3(-0.14607, -0.24399, 0.25918),
    float3(0.29116, -0.21638, 0.17044),
    float3(-0.09864, 0.25929, 0.31171),
    float3(-0.03969, -0.32843, 0.28123),
    float3(-0.10321, -0.31892, 0.30256),
    float3(0.23533, 0.26354, 0.30898),
    float3(-0.17213, -0.29648, 0.34673),
    float3(-0.06085, -0.29423, 0.40748),
    float3(-0.20314, -0.38344, 0.29622),
    float3(-0.08564, 0.12267, 0.52401),
    float3(-0.08857, -0.27669, 0.48452),
    float3(-0.42623, -0.39883, 0.04391),
    float3(0.00648, 0.16276, 0.58396),
    float3(0.45190, -0.37457, 0.22208),
    float3(-0.55501, 0.32465, 0.09048),
    float3(0.16656, 0.54544, 0.35452),
    float3(-0.10675, 0.46128, 0.50760),
    float3(-0.63826, 0.04157, 0.32448),
    float3(0.03519, 0.73247, 0.10452),
    float3(-0.21712, -0.44421, 0.58332),
    float3(-0.27961, 0.66325, 0.32331),
    float3(0.38307, -0.40568, 0.59254),
    float3(0.48605, -0.67913, 0.08198),
    float3(0.11652, 0.21944, 0.82841),
    float3(-0.52558, 0.36001, 0.62295),
    float3(-0.47709, 0.63065, 0.46547),
    float3(0.61711, -0.60578, 0.38018),
    float3(0.20026, 0.80873, 0.50082)
};
float SsaoEntryPass(float2 uv, float3 viewPos, float3 viewNrm, float2 noiseScale) {
    float3 rv = gNoise.Sample(gPointWrap, uv * noiseScale).xyz * 2.0 - 1.0;
    float3 t = normalize(rv - viewNrm * dot(rv, viewNrm));
    float3x3 tbn = float3x3(t, cross(viewNrm, t), viewNrm);
    float occ = 0.0;
    [unroll]
    for (int i = 0; i < 64; ++i) {
        float3 sp = viewPos + mul(kSsaoKernelEntryPass[i], tbn) * 0.4;
        float4 pp = mul(gProj, float4(sp, 1.0));
        float2 suv = pp.xy / pp.w * float2(0.5, -0.5) + 0.5;
        float d = gLinearDepth.SampleLevel(gPointClamp, suv, 0);
        occ += (d <= sp.z - 0.025 ? 1.0 : 0.0) * smoothstep(0.0, 1.0, 1.0 / abs(viewPos.z - d));
    }
    return 1.0 - occ / 64.0;
}

static const float3 kSsaoKernelSlotPassLocal[32] = {
    float3(0.03153, -0.04355, 0.08432),
    float3(0.00524, -0.09175, 0.04161),
    float3(0.05608, -0.06627, 0.05638),
    float3(0.07572, 0.02528, 0.07261),
    float3(-0.04072, -0.05759, 0.08964),
    float3(-0.02760, -0.09600, 0.06999),
    float3(-0.04079, -0.11953, 0.03712),
    float3(0.03276, -0.13542, 0.03251),
    float3(0.01849, 0.14868, 0.04433),
    float3(-0.10432, 0.11529, 0.07164),
    float3(0.16763, 0.08158, 0.02342),
    float3(0.00237, -0.15828, 0.13237),
    float3(0.17422, 0.12499, 0.07319),
    float3(-0.15193, 0.19408, 0.03194),
    float3(-0.17224, 0.03739, 0.20752),
    float3(-0.03380, -0.28483, 0.07991),
    float3(0.00120, 0.23262, 0.22696),
    float3(0.22624, 0.11367, 0.24741),
    float3(-0.31857, -0.21182, 0.04111),
    float3(-0.38171, 0.08885, 0.14327),
    float3(-0.30467, 0.09895, 0.31827),
    float3(0.04183, 0.39750, 0.27927),
    float3(0.32831, -0.17396, 0.37147),
    float3(-0.30902, -0.23929, 0.40793),
    float3(-0.29618, -0.46097, 0.25947),
    float3(0.33918, -0.16459, 0.52866),
    float3(0.48597, -0.10182, 0.48507),
    float3(0.59767, -0.24095, 0.36524),
    float3(0.28918, -0.72868, 0.08955),
    float3(-0.48387, -0.16723, 0.66490),
    float3(-0.07478, 0.66927, 0.58344),
    float3(-0.21226, -0.87050, 0.29916)
};
float SsaoSlotPassLocal(float2 uv, float3 viewPos, float3 viewNrm, float2 noiseScale) {
    float3 rv = gNoise.Sample(gPointWrap, uv * noiseScale).xyz * 2.0 - 1.0;
    float3 t = normalize(rv - viewNrm * dot(rv, viewNrm));
    float3x3 tbn = float3x3(t, cross(viewNrm, t), viewNrm);
    float occ = 0.0;
    [unroll]
    for (int i = 0; i < 32; ++i) {
        float3 sp = viewPos + mul(kSsaoKernelSlotPassLocal[i], tbn) * 0.5;
        float4 pp = mul(gProj, float4(sp, 1.0));
        float2 suv = pp.xy / pp.w * float2(0.5, -0.5) + 0.5;
        float d = gLinearDepth.SampleLevel(gPointClamp, suv, 0);
        occ += (d <= sp.z - 0.025 ? 1.0 : 0.0) * smoothstep(0.0, 1.0, 1.0 / abs(viewPos.z - d));
    }
    return 1.0 - occ / 32.0;
}

