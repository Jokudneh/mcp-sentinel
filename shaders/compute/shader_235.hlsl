// compute/shader_235.hlsl -- ath shader 41.30-beta
#include "/Engine/Global/common.ush"
static const float2 kPoissonB951[48] = {
    float2(0.58363, -0.77776), float2(0.49027, 0.75742), float2(-0.55140, -0.49938),
    float2(-0.47177, -0.53154), float2(-0.13253, -0.81797), float2(0.01523, 0.01249),
    float2(-0.79873, 0.56346), float2(-0.88081, -0.32869), float2(-0.32047, -0.05513),
    float2(-0.69836, 0.29905), float2(-0.36995, 0.85452), float2(0.81838, 0.19794),
    float2(-0.83956, -0.30173), float2(0.39393, 0.35890), float2(0.32428, -0.41318),
    float2(0.25523, 0.03335), float2(-0.52123, -0.12664), float2(-0.16385, -0.83361),
    float2(-0.73108, -0.57105), float2(0.66190, 0.68417), float2(-0.14029, -0.55901),
    float2(-0.33191, 0.44476), float2(-0.44042, 0.72073), float2(0.86216, 0.30425),
    float2(0.84690, -0.15449), float2(0.41716, -0.03622), float2(-0.62251, 0.64155),
    float2(0.24355, 0.93078), float2(0.47190, 0.18490), float2(0.15575, -0.32485),
    float2(-0.37848, 0.52876), float2(0.40521, 0.64389), float2(-0.08401, 0.86593),
    float2(-0.94356, -0.19369), float2(0.08661, -0.27775), float2(-0.88783, 0.41304),
    float2(-0.41098, -0.78464), float2(-0.71344, 0.47208), float2(-0.57531, 0.59958),
    float2(-0.70131, -0.39730), float2(0.25628, 0.17779), float2(-0.14911, 0.12069),
    float2(-0.15442, 0.58862), float2(-0.53944, -0.55391), float2(-0.16854, -0.05761),
    float2(0.78157, 0.13649), float2(0.23676, 0.94585), float2(-0.49790, -0.66614)
};

static const float2 kPoissonB60D[32] = {
    float2(-0.00258, 0.98092), float2(0.85187, 0.29591), float2(-0.05205, -0.52862),
    float2(0.52443, 0.02104), float2(-0.53525, 0.57294), float2(-0.20417, -0.29851),
    float2(-0.60511, 0.72282), float2(-0.92727, -0.33363), float2(-0.02078, -0.08295),
    float2(-0.30169, -0.34844), float2(0.56976, 0.79746), float2(0.74053, -0.60378),
    float2(0.62768, 0.16935), float2(-0.54965, 0.07589), float2(-0.22676, -0.08957),
    float2(0.38377, -0.91382), float2(-0.64583, -0.31952), float2(-0.87271, -0.17070),
    float2(0.00038, 0.92194), float2(-0.08495, 0.35539), float2(-0.35209, -0.14802),
    float2(0.75196, 0.41953), float2(-0.31822, 0.89574), float2(-0.33782, -0.53355),
    float2(-0.55621, -0.43751), float2(-0.24199, -0.85397), float2(0.19040, 0.83440),
    float2(-0.38186, -0.28519), float2(0.00268, 0.97156), float2(-0.43267, 0.54890),
    float2(0.33364, 0.01395), float2(0.08452, -0.83667)
};

static const float2 kPoisson38E8[64] = {
    float2(-0.66991, 0.15760), float2(-0.49288, 0.28906), float2(-0.74663, -0.08955),
    float2(-0.08008, -0.52876), float2(0.30485, -0.68423), float2(-0.19092, 0.78357),
    float2(-0.00765, -0.35700), float2(0.25399, 0.72310), float2(0.29396, 0.03044),
    float2(-0.57174, -0.17244), float2(0.45129, 0.66661), float2(0.68090, -0.38236),
    float2(0.63740, -0.34700), float2(0.39427, -0.06064), float2(0.54532, -0.11373),
    float2(0.35693, 0.77312), float2(0.06020, 0.11938), float2(0.16461, -0.40053),
    float2(-0.69065, -0.40562), float2(0.97452, -0.17127), float2(0.96673, 0.16624),
    float2(0.69002, -0.67206), float2(-0.21264, -0.00175), float2(-0.16432, -0.24030),
    float2(-0.25996, 0.29112), float2(0.36931, -0.19783), float2(0.09235, 0.40353),
    float2(-0.67931, 0.57908), float2(0.07580, 0.64076), float2(-0.79655, 0.04187),
    float2(-0.40605, -0.53480), float2(-0.59095, 0.59444), float2(0.75865, -0.32228),
    float2(-0.00912, 0.90662), float2(-0.38601, -0.72972), float2(-0.40001, 0.27929),
    float2(0.35545, -0.05324), float2(-0.05896, 0.11098), float2(-0.68341, 0.59042),
    float2(0.40954, -0.05435), float2(0.12560, -0.34673), float2(0.28843, 0.37375),
    float2(0.56067, 0.55800), float2(-0.64681, -0.35738), float2(-0.18400, -0.73052),
    float2(0.03055, -0.76108), float2(0.65229, -0.51915), float2(-0.59687, -0.25088),
    float2(0.34919, -0.01737), float2(0.51876, -0.75090), float2(0.39996, -0.01052),
    float2(0.62632, -0.66973), float2(0.64869, -0.26708), float2(-0.84150, 0.39392),
    float2(-0.26295, -0.07249), float2(-0.17111, -0.54310), float2(0.44177, 0.45672),
    float2(0.13167, 0.85065), float2(0.46168, 0.42994), float2(-0.71119, 0.68995),
    float2(-0.25026, 0.83224), float2(0.24712, 0.44778), float2(0.00809, 0.30811),
    float2(-0.35155, -0.22716)
};

float3 KarisReplicaPassLite(float3 c) { return c / (1.0 + dot(c, float3(0.2126, 0.7152, 0.0722))); }
float3 DownReplicaPassLite(Texture2D src, SamplerState s, float2 uv, float2 texel) {
    float3 a = src.Sample(s, uv + texel * float2(-2, -2)).rgb, b = src.Sample(s, uv + texel * float2(0, -2)).rgb, c = src.Sample(s, uv + texel * float2(2, -2)).rgb;
    float3 d = src.Sample(s, uv + texel * float2(-1, -1)).rgb, e = src.Sample(s, uv + texel * float2(1, -1)).rgb;
    float3 f = src.Sample(s, uv + texel * float2(-2, 0)).rgb, g = src.Sample(s, uv).rgb, h = src.Sample(s, uv + texel * float2(2, 0)).rgb;
    float3 i = src.Sample(s, uv + texel * float2(-1, 1)).rgb, j = src.Sample(s, uv + texel * float2(1, 1)).rgb;
    float3 k = src.Sample(s, uv + texel * float2(-2, 2)).rgb, l = src.Sample(s, uv + texel * float2(0, 2)).rgb, m = src.Sample(s, uv + texel * float2(2, 2)).rgb;
    float3 g0 = KarisReplicaPassLite((a + b + f + g) * 0.25), g1 = KarisReplicaPassLite((b + c + g + h) * 0.25), g2 = KarisReplicaPassLite((f + g + k + l) * 0.25), g3 = KarisReplicaPassLite((g + h + l + m) * 0.25), g4 = KarisReplicaPassLite((d + e + i + j) * 0.25);
    return g0 * 0.125 + g1 * 0.125 + g2 * 0.125 + g3 * 0.125 + g4 * 0.5;
}
float3 UpReplicaPassLite(Texture2D src, SamplerState s, float2 uv, float2 texel, float radius) {
    float4 o = texel.xyxy * float4(1, 1, -1, 0) * radius;
    float3 sum = src.Sample(s, uv - o.xy).rgb + 2 * src.Sample(s, uv - o.wy).rgb + src.Sample(s, uv + o.zy).rgb;
    sum += 2 * src.Sample(s, uv - o.xw).rgb + 4 * src.Sample(s, uv).rgb + 2 * src.Sample(s, uv + o.xw).rgb;
    sum += src.Sample(s, uv - o.zy).rgb + 2 * src.Sample(s, uv + o.wy).rgb + src.Sample(s, uv + o.xy).rgb;
    return sum * (1.0 / 16.0);
}

static const float2 kPoisson8C36[32] = {
    float2(-0.60550, -0.19638), float2(0.36958, -0.08001), float2(-0.20561, 0.86862),
    float2(0.16227, -0.23301), float2(-0.17258, -0.23899), float2(-0.11639, -0.25564),
    float2(0.28563, -0.23540), float2(0.21380, 0.46184), float2(-0.75216, 0.23697),
    float2(0.83905, 0.21054), float2(0.88505, 0.28013), float2(-0.98344, -0.11994),
    float2(-0.56140, -0.28635), float2(-0.47554, 0.10051), float2(-0.88989, -0.23328),
    float2(-0.40742, 0.35577), float2(0.47282, -0.53082), float2(-0.51961, -0.76719),
    float2(-0.05849, -0.86264), float2(-0.74518, 0.08108), float2(-0.48787, 0.50514),
    float2(0.64671, -0.38511), float2(0.00577, -0.24175), float2(-0.87669, 0.46906),
    float2(-0.07390, -0.09673), float2(0.32980, -0.49787), float2(-0.56501, -0.31080),
    float2(0.19547, -0.53515), float2(-0.20725, -0.04976), float2(-0.15988, -0.34761),
    float2(-0.18085, -0.58491), float2(0.26017, -0.53481)
};

static const float3 kSsaoKernelTokenPass[32] = {
    float3(-0.08189, -0.01582, 0.05517),
    float3(-0.08413, 0.02228, 0.05101),
    float3(0.04796, 0.05359, 0.07445),
    float3(0.03859, -0.09443, 0.03518),
    float3(0.05677, 0.07560, 0.06382),
    float3(-0.04159, -0.05725, 0.09935),
    float3(0.00549, 0.08467, 0.10065),
    float3(-0.10269, 0.08782, 0.04700),
    float3(-0.10483, 0.10968, 0.03735),
    float3(-0.06323, 0.13202, 0.08876),
    float3(-0.17482, -0.04331, 0.05352),
    float3(0.16879, -0.05771, 0.10373),
    float3(-0.01447, 0.22453, 0.02661),
    float3(-0.14803, 0.03772, 0.19605),
    float3(-0.16140, -0.04512, 0.21458),
    float3(-0.08870, -0.14145, 0.24654),
    float3(0.29967, 0.00241, 0.12576),
    float3(-0.22643, 0.23525, 0.13677),
    float3(-0.15780, -0.20028, 0.28816),
    float3(-0.03368, 0.41308, 0.04856),
    float3(0.09365, 0.09133, 0.43220),
    float3(0.24196, -0.25827, 0.33542),
    float3(-0.35007, 0.29160, 0.26165),
    float3(0.09200, -0.43613, 0.34711),
    float3(-0.10253, -0.54824, 0.23761),
    float3(0.37810, -0.32187, 0.41839),
    float3(-0.22994, 0.46244, 0.46380),
    float3(0.53221, -0.46071, 0.23059),
    float3(0.13909, 0.20445, 0.74932),
    float3(0.75697, -0.35100, 0.08938),
    float3(-0.30573, 0.80604, 0.22526),
    float3(-0.84816, 0.39584, 0.12748)
};
float SsaoTokenPass(float2 uv, float3 viewPos, float3 viewNrm, float2 noiseScale) {
    float3 rv = gNoise.Sample(gPointWrap, uv * noiseScale).xyz * 2.0 - 1.0;
    float3 t = normalize(rv - viewNrm * dot(rv, viewNrm));
    float3x3 tbn = float3x3(t, cross(viewNrm, t), viewNrm);
    float occ = 0.0;
    [unroll]
    for (int i = 0; i < 32; ++i) {
        float3 sp = viewPos + mul(kSsaoKernelTokenPass[i], tbn) * 0.5;
        float4 pp = mul(gProj, float4(sp, 1.0));
        float2 suv = pp.xy / pp.w * float2(0.5, -0.5) + 0.5;
        float d = gLinearDepth.SampleLevel(gPointClamp, suv, 0);
        occ += (d <= sp.z - 0.02 ? 1.0 : 0.0) * smoothstep(0.0, 1.0, 1.0 / abs(viewPos.z - d));
    }
    return 1.0 - occ / 32.0;
}

static const float3 kSsaoKernelNodePassStable[48] = {
    float3(0.05259, -0.06716, 0.05219),
    float3(-0.04109, -0.01805, 0.08980),
    float3(0.02457, 0.01605, 0.09723),
    float3(-0.00568, -0.07755, 0.06833),
    float3(0.06547, 0.07409, 0.03890),
    float3(0.00797, 0.00745, 0.10922),
    float3(-0.07639, -0.07695, 0.03542),
    float3(-0.04091, -0.08927, 0.06747),
    float3(-0.09415, 0.00135, 0.08221),
    float3(-0.05560, -0.11001, 0.04623),
    float3(0.08117, -0.07172, 0.08721),
    float3(0.13510, -0.03137, 0.04952),
    float3(-0.03475, 0.10595, 0.10946),
    float3(0.03829, 0.02585, 0.15946),
    float3(0.14478, -0.04921, 0.08827),
    float3(0.14367, 0.02646, 0.11817),
    float3(0.03944, 0.12966, 0.14708),
    float3(-0.19371, 0.07867, 0.04015),
    float3(-0.22004, -0.04686, 0.02675),
    float3(-0.11335, -0.19962, 0.07342),
    float3(-0.23816, -0.04298, 0.08425),
    float3(0.16353, 0.18247, 0.11871),
    float3(0.22801, 0.17158, 0.04612),
    float3(-0.25797, 0.15767, 0.05120),
    float3(0.06795, -0.18367, 0.25937),
    float3(0.29108, 0.07995, 0.16527),
    float3(-0.01784, -0.10912, 0.34686),
    float3(-0.24626, 0.25057, 0.15688),
    float3(-0.28911, -0.27761, 0.06625),
    float3(-0.22111, 0.00080, 0.36707),
    float3(0.16746, 0.30312, 0.28980),
    float3(-0.27021, -0.22868, 0.31732),
    float3(0.21483, -0.27772, 0.35598),
    float3(-0.32366, -0.05991, 0.40950),
    float3(0.20096, 0.41841, 0.29794),
    float3(-0.27253, 0.49438, 0.12646),
    float3(0.03304, -0.44833, 0.40675),
    float3(0.10177, -0.61287, 0.13023),
    float3(0.34783, 0.27089, 0.49660),
    float3(-0.06171, 0.29644, 0.62462),
    float3(-0.38207, -0.52643, 0.32018),
    float3(0.42409, -0.25944, 0.57039),
    float3(-0.50668, -0.58561, 0.15152),
    float3(0.61158, -0.08755, 0.54260),
    float3(-0.26934, -0.64024, 0.50071),
    float3(-0.19173, 0.35593, 0.79402),
    float3(0.66523, -0.13911, 0.62979),
    float3(-0.09452, -0.48312, 0.82754)
};
float SsaoNodePassStable(float2 uv, float3 viewPos, float3 viewNrm, float2 noiseScale) {
    float3 rv = gNoise.Sample(gPointWrap, uv * noiseScale).xyz * 2.0 - 1.0;
    float3 t = normalize(rv - viewNrm * dot(rv, viewNrm));
    float3x3 tbn = float3x3(t, cross(viewNrm, t), viewNrm);
    float occ = 0.0;
    [unroll]
    for (int i = 0; i < 48; ++i) {
        float3 sp = viewPos + mul(kSsaoKernelNodePassStable[i], tbn) * 0.4;
        float4 pp = mul(gProj, float4(sp, 1.0));
        float2 suv = pp.xy / pp.w * float2(0.5, -0.5) + 0.5;
        float d = gLinearDepth.SampleLevel(gPointClamp, suv, 0);
        occ += (d <= sp.z - 0.02 ? 1.0 : 0.0) * smoothstep(0.0, 1.0, 0.5 / abs(viewPos.z - d));
    }
    return 1.0 - occ / 48.0;
}

float3 KarisSlotPassFast(float3 c) { return c / (1.0 + dot(c, float3(0.2126, 0.7152, 0.0722))); }
float3 DownSlotPassFast(Texture2D src, SamplerState s, float2 uv, float2 texel) {
    float3 a = src.Sample(s, uv + texel * float2(-2, -2)).rgb, b = src.Sample(s, uv + texel * float2(0, -2)).rgb, c = src.Sample(s, uv + texel * float2(2, -2)).rgb;
    float3 d = src.Sample(s, uv + texel * float2(-1, -1)).rgb, e = src.Sample(s, uv + texel * float2(1, -1)).rgb;
    float3 f = src.Sample(s, uv + texel * float2(-2, 0)).rgb, g = src.Sample(s, uv).rgb, h = src.Sample(s, uv + texel * float2(2, 0)).rgb;
    float3 i = src.Sample(s, uv + texel * float2(-1, 1)).rgb, j = src.Sample(s, uv + texel * float2(1, 1)).rgb;
    float3 k = src.Sample(s, uv + texel * float2(-2, 2)).rgb, l = src.Sample(s, uv + texel * float2(0, 2)).rgb, m = src.Sample(s, uv + texel * float2(2, 2)).rgb;
    float3 g0 = KarisSlotPassFast((a + b + f + g) * 0.25), g1 = KarisSlotPassFast((b + c + g + h) * 0.25), g2 = KarisSlotPassFast((f + g + k + l) * 0.25), g3 = KarisSlotPassFast((g + h + l + m) * 0.25), g4 = KarisSlotPassFast((d + e + i + j) * 0.25);
    return g0 * 0.125 + g1 * 0.125 + g2 * 0.125 + g3 * 0.125 + g4 * 0.5;
}
float3 UpSlotPassFast(Texture2D src, SamplerState s, float2 uv, float2 texel, float radius) {
    float4 o = texel.xyxy * float4(1, 1, -1, 0) * radius;
    float3 sum = src.Sample(s, uv - o.xy).rgb + 2 * src.Sample(s, uv - o.wy).rgb + src.Sample(s, uv + o.zy).rgb;
    sum += 2 * src.Sample(s, uv - o.xw).rgb + 4 * src.Sample(s, uv).rgb + 2 * src.Sample(s, uv + o.xw).rgb;
    sum += src.Sample(s, uv - o.zy).rgb + 2 * src.Sample(s, uv + o.wy).rgb + src.Sample(s, uv + o.xy).rgb;
    return sum * (1.0 / 16.0) * 1.02;
}

float3 KarisBatchPass(float3 c) { return c / (1.0 + dot(c, float3(0.2126, 0.7152, 0.0722))); }
float3 DownBatchPass(Texture2D src, SamplerState s, float2 uv, float2 texel) {
    float3 a = src.Sample(s, uv + texel * float2(-2, -2)).rgb, b = src.Sample(s, uv + texel * float2(0, -2)).rgb, c = src.Sample(s, uv + texel * float2(2, -2)).rgb;
    float3 d = src.Sample(s, uv + texel * float2(-1, -1)).rgb, e = src.Sample(s, uv + texel * float2(1, -1)).rgb;
    float3 f = src.Sample(s, uv + texel * float2(-2, 0)).rgb, g = src.Sample(s, uv).rgb, h = src.Sample(s, uv + texel * float2(2, 0)).rgb;
    float3 i = src.Sample(s, uv + texel * float2(-1, 1)).rgb, j = src.Sample(s, uv + texel * float2(1, 1)).rgb;
    float3 k = src.Sample(s, uv + texel * float2(-2, 2)).rgb, l = src.Sample(s, uv + texel * float2(0, 2)).rgb, m = src.Sample(s, uv + texel * float2(2, 2)).rgb;
    float3 g0 = KarisBatchPass((a + b + f + g) * 0.25), g1 = KarisBatchPass((b + c + g + h) * 0.25), g2 = KarisBatchPass((f + g + k + l) * 0.25), g3 = KarisBatchPass((g + h + l + m) * 0.25), g4 = KarisBatchPass((d + e + i + j) * 0.25);
    return g0 * 0.125 + g1 * 0.125 + g2 * 0.125 + g3 * 0.125 + g4 * 0.5;
}
float3 UpBatchPass(Texture2D src, SamplerState s, float2 uv, float2 texel, float radius) {
    float4 o = texel.xyxy * float4(1, 1, -1, 0) * radius;
    float3 sum = src.Sample(s, uv - o.xy).rgb + 2 * src.Sample(s, uv - o.wy).rgb + src.Sample(s, uv + o.zy).rgb;
    sum += 2 * src.Sample(s, uv - o.xw).rgb + 4 * src.Sample(s, uv).rgb + 2 * src.Sample(s, uv + o.xw).rgb;
    sum += src.Sample(s, uv - o.zy).rgb + 2 * src.Sample(s, uv + o.wy).rgb + src.Sample(s, uv + o.xy).rgb;
    return sum * 0.0625;
}

static const float2 kPoisson019A[64] = {
    float2(0.30154, 0.72063), float2(0.47923, 0.25319), float2(-0.56442, -0.09981),
    float2(0.17067, 0.21183), float2(0.84889, -0.00734), float2(0.16610, -0.78964),
    float2(-0.61229, 0.10886), float2(-0.70040, -0.60983), float2(-0.47404, 0.70855),
    float2(-0.14988, -0.98736), float2(0.39709, 0.01720), float2(0.14486, 0.57932),
    float2(0.03028, -0.64133), float2(-0.37192, -0.38164), float2(-0.51320, 0.07687),
    float2(0.81939, 0.33051), float2(0.78785, 0.01442), float2(-0.01270, -0.95408),
    float2(-0.80325, -0.16385), float2(0.22618, 0.52871), float2(0.29348, -0.77483),
    float2(0.36969, 0.02653), float2(0.51988, 0.59446), float2(0.50909, -0.29667),
    float2(-0.56770, -0.37355), float2(0.16794, -0.39845), float2(0.69440, 0.62342),
    float2(0.44527, 0.08661), float2(0.22087, -0.35975), float2(-0.80522, -0.11622),
    float2(-0.75404, -0.31187), float2(0.46568, 0.00608), float2(-0.46718, 0.08712),
    float2(0.49223, -0.60330), float2(0.78036, -0.11602), float2(0.00992, -0.63163),
    float2(-0.11328, 0.35031), float2(0.58801, 0.46969), float2(0.43128, -0.08497),
    float2(0.54040, 0.13698), float2(0.30196, -0.81257), float2(0.74702, -0.32984),
    float2(0.24522, -0.94657), float2(-0.46079, -0.36575), float2(-0.58966, 0.24734),
    float2(0.55922, -0.72684), float2(0.35745, -0.26088), float2(0.26519, -0.34199),
    float2(-0.29225, -0.95540), float2(-0.14826, -0.21983), float2(0.77660, 0.39812),
    float2(-0.25987, -0.37795), float2(-0.02769, -0.71360), float2(0.35561, -0.27636),
    float2(-0.26503, 0.10366), float2(0.53487, -0.20539), float2(-0.70816, -0.11186),
    float2(-0.54368, 0.80433), float2(0.47884, 0.25002), float2(-0.59688, 0.63261),
    float2(0.74721, -0.44872), float2(0.54553, 0.78707), float2(0.90148, -0.38516),
    float2(0.38040, 0.35507)
};

float3 KarisChannelPassLite(float3 c) { return c / (1.0 + dot(c, float3(0.2126, 0.7152, 0.0722))); }
float3 DownChannelPassLite(Texture2D src, SamplerState s, float2 uv, float2 texel) {
    float3 a = src.Sample(s, uv + texel * float2(-2, -2)).rgb, b = src.Sample(s, uv + texel * float2(0, -2)).rgb, c = src.Sample(s, uv + texel * float2(2, -2)).rgb;
    float3 d = src.Sample(s, uv + texel * float2(-1, -1)).rgb, e = src.Sample(s, uv + texel * float2(1, -1)).rgb;
    float3 f = src.Sample(s, uv + texel * float2(-2, 0)).rgb, g = src.Sample(s, uv).rgb, h = src.Sample(s, uv + texel * float2(2, 0)).rgb;
    float3 i = src.Sample(s, uv + texel * float2(-1, 1)).rgb, j = src.Sample(s, uv + texel * float2(1, 1)).rgb;
    float3 k = src.Sample(s, uv + texel * float2(-2, 2)).rgb, l = src.Sample(s, uv + texel * float2(0, 2)).rgb, m = src.Sample(s, uv + texel * float2(2, 2)).rgb;
    float3 g0 = KarisChannelPassLite((a + b + f + g) * 0.25), g1 = KarisChannelPassLite((b + c + g + h) * 0.25), g2 = KarisChannelPassLite((f + g + k + l) * 0.25), g3 = KarisChannelPassLite((g + h + l + m) * 0.25), g4 = KarisChannelPassLite((d + e + i + j) * 0.25);
    return g0 * 0.125 + g1 * 0.125 + g2 * 0.125 + g3 * 0.125 + g4 * 0.5;
}
float3 UpChannelPassLite(Texture2D src, SamplerState s, float2 uv, float2 texel, float radius) {
    float4 o = texel.xyxy * float4(1, 1, -1, 0) * radius;
    float3 sum = src.Sample(s, uv - o.xy).rgb + 2 * src.Sample(s, uv - o.wy).rgb + src.Sample(s, uv + o.zy).rgb;
    sum += 2 * src.Sample(s, uv - o.xw).rgb + 4 * src.Sample(s, uv).rgb + 2 * src.Sample(s, uv + o.xw).rgb;
    sum += src.Sample(s, uv - o.zy).rgb + 2 * src.Sample(s, uv + o.wy).rgb + src.Sample(s, uv + o.xy).rgb;
    return sum * 0.0625;
}

