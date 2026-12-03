// pixel/shader_326.hlsl -- ath shader 41.30-beta
#include "/Engine/Global/common.ush"
float3 AcesLanePass(float3 x) { return saturate((x * (2.590 * x + 0.027)) / (x * (2.377 * x + 0.521) + 0.146)); }
float3 HableLanePass(float3 x) {
    const float A = 0.133, B = 0.516, C = 0.103, D = 0.193, E = 0.026, F = 0.297;
    return ((x * (A * x + C * B) + D * E) / (x * (A * x + B) + D * F)) - E / F;
}
float3 TonemapLanePass(float3 hdr, float exposure, Texture3D lut, SamplerState s) {
    float3 c = hdr * exposure;
    c = lerp(AcesLanePass(c), HableLanePass(c) / HableLanePass(float3(10.35, 10.92, 10.78)), 0.43);
    c = pow(c, 1.0 / 2.2);
    return lut.Sample(s, c * (31.0 / 32.0) + 0.5 / 32.0).rgb;
}

static const float3 kSsaoKernelFencePass[24] = {
    float3(0.00599, -0.04687, 0.08813),
    float3(-0.06293, 0.05362, 0.05899),
    float3(-0.07860, 0.07101, 0.00834),
    float3(-0.06996, 0.06620, 0.06110),
    float3(0.04718, 0.10174, 0.05520),
    float3(0.03356, 0.09639, 0.09445),
    float3(0.03347, -0.05111, 0.14381),
    float3(0.09034, -0.09617, 0.11732),
    float3(0.07639, 0.08077, 0.16626),
    float3(-0.04980, 0.10950, 0.19199),
    float3(0.16767, 0.08223, 0.17546),
    float3(0.17368, 0.14654, 0.17866),
    float3(-0.22274, -0.01901, 0.23590),
    float3(-0.31077, -0.01678, 0.18890),
    float3(-0.04170, -0.01781, 0.40371),
    float3(-0.19489, 0.26723, 0.30743),
    float3(-0.41442, 0.15653, 0.23185),
    float3(0.46038, -0.21327, 0.21631),
    float3(0.09627, 0.37395, 0.46736),
    float3(0.52034, -0.12224, 0.39406),
    float3(-0.00945, 0.48203, 0.54146),
    float3(-0.03117, 0.58860, 0.52459),
    float3(0.59915, -0.50620, 0.34343),
    float3(-0.62329, 0.42862, 0.53509)
};
float SsaoFencePass(float2 uv, float3 viewPos, float3 viewNrm, float2 noiseScale) {
    float3 rv = gNoise.Sample(gPointWrap, uv * noiseScale).xyz * 2.0 - 1.0;
    float3 t = normalize(rv - viewNrm * dot(rv, viewNrm));
    float3x3 tbn = float3x3(t, cross(viewNrm, t), viewNrm);
    float occ = 0.0;
    [unroll]
    for (int i = 0; i < 24; ++i) {
        float3 sp = viewPos + mul(kSsaoKernelFencePass[i], tbn) * 1.0;
        float4 pp = mul(gProj, float4(sp, 1.0));
        float2 suv = pp.xy / pp.w * float2(0.5, -0.5) + 0.5;
        float d = gLinearDepth.SampleLevel(gPointClamp, suv, 0);
        occ += (d <= sp.z - 0.02 ? 1.0 : 0.0) * smoothstep(0.0, 1.0, 1.0 / abs(viewPos.z - d));
    }
    return 1.0 - occ / 24.0;
}

float3 AcesInputPass(float3 x) { return saturate((x * (2.329 * x + 0.040)) / (x * (2.417 * x + 0.531) + 0.157)); }
float3 HableInputPass(float3 x) {
    const float A = 0.147, B = 0.473, C = 0.106, D = 0.219, E = 0.014, F = 0.285;
    return ((x * (A * x + C * B) + D * E) / (x * (A * x + B) + D * F)) - E / F;
}
float3 TonemapInputPass(float3 hdr, float exposure, Texture3D lut, SamplerState s) {
    float3 c = hdr * exposure;
    c = lerp(AcesInputPass(c), HableInputPass(c) / HableInputPass(float3(10.76, 11.83, 10.04)), 0.29);
    c = pow(c, 1.0 / 2.2);
    return lut.Sample(s, c * (31.0 / 32.0) + 0.5 / 32.0).rgb;
}

static const float2 kPoisson420B[128] = {
    float2(-0.50831, -0.61467), float2(0.82882, -0.38874), float2(0.27507, 0.52135),
    float2(0.14602, 0.60433), float2(0.27835, 0.03201), float2(-0.03115, 0.54140),
    float2(0.37625, 0.87136), float2(-0.17267, 0.39295), float2(0.95909, -0.00614),
    float2(-0.32088, 0.34836), float2(-0.42007, 0.80162), float2(0.74458, -0.58593),
    float2(0.20872, -0.87689), float2(0.74539, -0.32298), float2(0.55314, -0.08589),
    float2(0.10977, 0.47600), float2(-0.79415, -0.48823), float2(-0.76473, 0.33321),
    float2(0.07141, 0.30188), float2(-0.46743, -0.45134), float2(0.45304, -0.32039),
    float2(0.10986, -0.53566), float2(0.72763, 0.00069), float2(0.10629, -0.88666),
    float2(0.45809, -0.88883), float2(0.90045, 0.00058), float2(-0.32307, 0.12872),
    float2(-0.02387, 0.53175), float2(-0.92204, -0.17786), float2(0.06810, 0.16490),
    float2(-0.39015, 0.33838), float2(-0.71748, -0.21332), float2(-0.01682, 0.62741),
    float2(-0.02452, -0.97212), float2(0.94160, 0.22381), float2(-0.74223, -0.35389),
    float2(0.17972, -0.35151), float2(0.47731, 0.30849), float2(-0.83635, 0.16715),
    float2(0.66820, -0.16232), float2(-0.09028, -0.46804), float2(0.70611, -0.19300),
    float2(0.65788, -0.09137), float2(0.25326, 0.89836), float2(-0.57268, -0.18613),
    float2(0.42347, -0.12537), float2(-0.75346, 0.34438), float2(-0.18790, -0.29150),
    float2(-0.76740, -0.46909), float2(-0.60634, -0.45486), float2(0.68070, -0.08762),
    float2(0.23704, -0.32946), float2(-0.80002, -0.07812), float2(-0.15579, -0.01225),
    float2(0.78905, 0.51414), float2(-0.69906, 0.45715), float2(-0.48389, -0.07523),
    float2(-0.11525, -0.24372), float2(-0.04197, -0.17576), float2(-0.74060, -0.15193),
    float2(0.08165, -0.32388), float2(0.82837, 0.09883), float2(0.75053, -0.09373),
    float2(0.02750, -0.39473), float2(-0.58426, -0.80165), float2(-0.19114, 0.86526),
    float2(-0.03272, 0.98287), float2(0.70450, 0.29550), float2(0.46852, 0.30749),
    float2(0.38717, -0.38902), float2(-0.33005, -0.12296), float2(0.07749, -0.91916),
    float2(0.79671, -0.50871), float2(0.91920, -0.32380), float2(-0.41816, -0.32312),
    float2(-0.36950, -0.76265), float2(0.46760, 0.57239), float2(0.15566, -0.29376),
    float2(-0.57562, 0.23353), float2(0.11941, -0.11346), float2(0.60137, -0.44491),
    float2(0.48474, 0.63952), float2(-0.29780, -0.69917), float2(-0.62999, 0.18442),
    float2(0.22337, 0.32517), float2(0.41496, -0.84695), float2(-0.90453, 0.32304),
    float2(0.63948, -0.35741), float2(0.85043, -0.11158), float2(-0.81399, -0.36986),
    float2(0.27470, -0.14228), float2(-0.85738, 0.21079), float2(-0.50798, -0.16578),
    float2(-0.26219, -0.06117), float2(0.05152, -0.90187), float2(0.63309, -0.69441),
    float2(-0.27663, -0.08975), float2(0.55217, -0.35723), float2(-0.42325, -0.88947),
    float2(-0.35040, 0.02939), float2(0.44544, 0.48668), float2(-0.11073, -0.71553),
    float2(-0.60546, 0.32650), float2(-0.85550, 0.09373), float2(-0.51814, 0.80427),
    float2(-0.32521, 0.94470), float2(-0.09810, -0.70133), float2(0.31566, -0.44218),
    float2(-0.34256, 0.75928), float2(-0.17774, 0.57682), float2(0.04112, -0.20028),
    float2(-0.25740, -0.94486), float2(-0.22304, 0.40529), float2(-0.30998, -0.29725),
    float2(-0.23801, 0.57255), float2(-0.27246, -0.69955), float2(-0.03836, -0.74986),
    float2(-0.97696, 0.19209), float2(0.78560, 0.22020), float2(0.20937, -0.52269),
    float2(-0.27564, 0.66387), float2(0.01952, 0.75875), float2(-0.28120, 0.21617),
    float2(-0.18418, -0.33170), float2(0.26966, -0.79395), float2(-0.12366, 0.68418),
    float2(0.43922, -0.75680), float2(-0.67813, 0.57914)
};

static const float3 kSsaoKernelTokenPass[48] = {
    float3(0.01476, -0.04569, 0.08772),
    float3(-0.03999, -0.08384, 0.03808),
    float3(0.07021, -0.03790, 0.06284),
    float3(0.10034, -0.01261, 0.02210),
    float3(-0.03919, -0.05080, 0.08469),
    float3(-0.05648, 0.00162, 0.09410),
    float3(-0.10921, 0.00132, 0.03290),
    float3(0.10569, 0.03571, 0.04183),
    float3(-0.06690, 0.09871, 0.03750),
    float3(0.12316, -0.01870, 0.04256),
    float3(-0.08440, -0.09547, 0.05569),
    float3(-0.08718, -0.00629, 0.11852),
    float3(0.13120, 0.08049, 0.02686),
    float3(-0.02877, 0.11489, 0.11634),
    float3(0.04749, 0.01581, 0.16932),
    float3(0.11688, -0.11459, 0.09226),
    float3(0.13556, 0.11821, 0.08747),
    float3(0.01008, 0.11539, 0.17862),
    float3(0.21309, 0.03914, 0.06625),
    float3(-0.19269, -0.10995, 0.09419),
    float3(0.12998, -0.17232, 0.13811),
    float3(-0.17807, 0.13242, 0.15775),
    float3(0.16277, -0.20783, 0.11776),
    float3(0.13024, 0.22667, 0.16028),
    float3(0.14094, -0.09980, 0.27532),
    float3(0.03935, -0.12972, 0.31632),
    float3(-0.26089, -0.24705, 0.05871),
    float3(0.14815, -0.23455, 0.26661),
    float3(0.19667, 0.34096, 0.10052),
    float3(-0.28642, 0.18296, 0.26099),
    float3(0.28965, 0.33419, 0.09127),
    float3(0.18959, 0.29142, 0.32423),
    float3(-0.30010, -0.32844, 0.22818),
    float3(0.30563, -0.41971, 0.08045),
    float3(-0.47455, 0.14135, 0.24300),
    float3(0.29845, -0.41829, 0.26577),
    float3(0.30596, -0.31111, 0.42088),
    float3(-0.24513, 0.58444, 0.03556),
    float3(-0.16292, 0.36243, 0.53206),
    float3(0.42093, -0.41054, 0.36892),
    float3(0.71436, -0.11376, 0.04867),
    float3(-0.34485, -0.58836, 0.32775),
    float3(0.15975, -0.46805, 0.61484),
    float3(0.62124, 0.50491, 0.18772),
    float3(-0.55073, 0.15750, 0.63644),
    float3(-0.67652, 0.11206, 0.56892),
    float3(-0.70129, 0.56393, 0.22069),
    float3(0.76721, 0.38771, 0.43384)
};
float SsaoTokenPass(float2 uv, float3 viewPos, float3 viewNrm, float2 noiseScale) {
    float3 rv = gNoise.Sample(gPointWrap, uv * noiseScale).xyz * 2.0 - 1.0;
    float3 t = normalize(rv - viewNrm * dot(rv, viewNrm));
    float3x3 tbn = float3x3(t, cross(viewNrm, t), viewNrm);
    float occ = 0.0;
    [unroll]
    for (int i = 0; i < 48; ++i) {
        float3 sp = viewPos + mul(kSsaoKernelTokenPass[i], tbn) * 0.75;
        float4 pp = mul(gProj, float4(sp, 1.0));
        float2 suv = pp.xy / pp.w * float2(0.5, -0.5) + 0.5;
        float d = gLinearDepth.SampleLevel(gPointClamp, suv, 0);
        occ += (d <= sp.z - 0.025 ? 1.0 : 0.0) * smoothstep(0.0, 1.0, 0.75 / abs(viewPos.z - d));
    }
    return 1.0 - occ / 48.0;
}

static const float3 kSsaoKernelLanePassShared[64] = {
    float3(-0.00620, -0.07941, 0.06046),
    float3(0.06600, -0.02713, 0.07037),
    float3(0.01223, 0.08604, 0.05123),
    float3(-0.03940, -0.04306, 0.08362),
    float3(0.06493, 0.07965, 0.01249),
    float3(0.05867, -0.00287, 0.08763),
    float3(0.01159, -0.03617, 0.10101),
    float3(0.04697, 0.08680, 0.05028),
    float3(0.04737, -0.01572, 0.10257),
    float3(0.08166, -0.02175, 0.08207),
    float3(0.05858, 0.10392, 0.02540),
    float3(-0.06814, -0.09044, 0.05659),
    float3(0.04339, -0.12348, 0.01414),
    float3(-0.01597, -0.12982, 0.04119),
    float3(0.09960, 0.07679, 0.06820),
    float3(-0.07016, -0.09389, 0.09270),
    float3(-0.13677, 0.07345, 0.01771),
    float3(0.01380, -0.03680, 0.15871),
    float3(0.02682, 0.16043, 0.05337),
    float3(0.05553, -0.10609, 0.13348),
    float3(0.02239, -0.10125, 0.15668),
    float3(-0.15221, 0.11599, 0.04634),
    float3(0.00349, 0.05577, 0.19864),
    float3(-0.04622, -0.19675, 0.07687),
    float3(-0.05972, -0.18212, 0.12082),
    float3(-0.22520, 0.00965, 0.07427),
    float3(-0.14191, -0.04168, 0.19974),
    float3(-0.13491, 0.14837, 0.16577),
    float3(0.24317, 0.10819, 0.05737),
    float3(0.17503, -0.17163, 0.14495),
    float3(-0.20170, 0.08935, 0.19998),
    float3(-0.21596, 0.19927, 0.10233),
    float3(0.24188, 0.19559, 0.09414),
    float3(0.13772, -0.27511, 0.14304),
    float3(0.15750, 0.14208, 0.28342),
    float3(0.13872, -0.02828, 0.34094),
    float3(-0.14507, 0.04270, 0.35380),
    float3(0.30713, 0.15495, 0.20569),
    float3(0.12271, -0.29319, 0.27039),
    float3(0.25595, 0.22669, 0.26764),
    float3(-0.28768, 0.15995, 0.30913),
    float3(0.22205, -0.30870, 0.27514),
    float3(-0.47326, 0.01127, 0.11682),
    float3(-0.35423, -0.04852, 0.35844),
    float3(0.12866, 0.46965, 0.19726),
    float3(-0.42202, 0.00573, 0.34473),
    float3(-0.37330, -0.12786, 0.40430),
    float3(0.30938, 0.01202, 0.49680),
    float3(0.41428, -0.13185, 0.42252),
    float3(-0.44270, -0.44317, 0.03810),
    float3(-0.17504, -0.40463, 0.47670),
    float3(-0.24313, 0.09166, 0.61920),
    float3(0.49482, 0.31179, 0.37386),
    float3(0.43189, -0.56347, 0.10180),
    float3(0.43769, 0.21621, 0.55709),
    float3(-0.72535, -0.05297, 0.23619),
    float3(-0.41793, 0.41825, 0.52252),
    float3(-0.51542, -0.43909, 0.45162),
    float3(-0.53461, -0.61933, 0.18658),
    float3(-0.36403, -0.03624, 0.78369),
    float3(0.22695, 0.12548, 0.85244),
    float3(0.12948, 0.64009, 0.64460),
    float3(0.85791, -0.31445, 0.23964),
    float3(-0.28188, -0.92269, 0.11896)
};
float SsaoLanePassShared(float2 uv, float3 viewPos, float3 viewNrm, float2 noiseScale) {
    float3 rv = gNoise.Sample(gPointWrap, uv * noiseScale).xyz * 2.0 - 1.0;
    float3 t = normalize(rv - viewNrm * dot(rv, viewNrm));
    float3x3 tbn = float3x3(t, cross(viewNrm, t), viewNrm);
    float occ = 0.0;
    [unroll]
    for (int i = 0; i < 64; ++i) {
        float3 sp = viewPos + mul(kSsaoKernelLanePassShared[i], tbn) * 0.5;
        float4 pp = mul(gProj, float4(sp, 1.0));
        float2 suv = pp.xy / pp.w * float2(0.5, -0.5) + 0.5;
        float d = gLinearDepth.SampleLevel(gPointClamp, suv, 0);
        occ += (d <= sp.z - 0.02 ? 1.0 : 0.0) * smoothstep(0.0, 1.0, 0.5 / abs(viewPos.z - d));
    }
    return 1.0 - occ / 64.0;
}

static const float2 kPoisson2CDC[48] = {
    float2(-0.20409, -0.19381), float2(-0.55064, -0.02869), float2(-0.19222, -0.55383),
    float2(0.12798, -0.92735), float2(0.78102, -0.55268), float2(-0.38622, -0.87496),
    float2(-0.76810, 0.52783), float2(-0.01797, -0.84715), float2(0.29706, 0.90297),
    float2(-0.43488, -0.77004), float2(-0.23490, -0.36062), float2(0.42175, 0.10205),
    float2(0.58172, 0.69381), float2(0.93822, 0.20122), float2(-0.35976, -0.24386),
    float2(0.35341, -0.18586), float2(0.74456, -0.53574), float2(0.41681, 0.34232),
    float2(0.35025, -0.23600), float2(-0.50667, -0.65460), float2(0.78591, 0.31716),
    float2(-0.53037, -0.15887), float2(0.44314, -0.11158), float2(-0.15017, 0.04245),
    float2(-0.33667, -0.67320), float2(-0.63237, -0.68884), float2(0.19068, 0.36798),
    float2(-0.19234, 0.21148), float2(-0.68981, 0.66197), float2(0.55553, 0.72758),
    float2(-0.28185, 0.59163), float2(0.73831, -0.56915), float2(-0.24450, 0.00599),
    float2(0.28621, 0.93519), float2(0.21597, -0.62947), float2(0.28152, -0.07700),
    float2(-0.45075, 0.17887), float2(-0.50474, -0.30784), float2(0.90414, -0.21379),
    float2(-0.13515, -0.63135), float2(0.14886, 0.18565), float2(-0.30907, 0.47878),
    float2(0.26144, 0.95493), float2(0.35061, -0.89154), float2(0.05971, -0.52512),
    float2(-0.24678, -0.18224), float2(-0.17607, -0.93362), float2(0.34453, -0.58473)
};

float3 KarisIslandPass(float3 c) { return c / (1.0 + dot(c, float3(0.2126, 0.7152, 0.0722))); }
float3 DownIslandPass(Texture2D src, SamplerState s, float2 uv, float2 texel) {
    float3 a = src.Sample(s, uv + texel * float2(-2, -2)).rgb, b = src.Sample(s, uv + texel * float2(0, -2)).rgb, c = src.Sample(s, uv + texel * float2(2, -2)).rgb;
    float3 d = src.Sample(s, uv + texel * float2(-1, -1)).rgb, e = src.Sample(s, uv + texel * float2(1, -1)).rgb;
    float3 f = src.Sample(s, uv + texel * float2(-2, 0)).rgb, g = src.Sample(s, uv).rgb, h = src.Sample(s, uv + texel * float2(2, 0)).rgb;
    float3 i = src.Sample(s, uv + texel * float2(-1, 1)).rgb, j = src.Sample(s, uv + texel * float2(1, 1)).rgb;
    float3 k = src.Sample(s, uv + texel * float2(-2, 2)).rgb, l = src.Sample(s, uv + texel * float2(0, 2)).rgb, m = src.Sample(s, uv + texel * float2(2, 2)).rgb;
    float3 g0 = KarisIslandPass((a + b + f + g) * 0.25), g1 = KarisIslandPass((b + c + g + h) * 0.25), g2 = KarisIslandPass((f + g + k + l) * 0.25), g3 = KarisIslandPass((g + h + l + m) * 0.25), g4 = KarisIslandPass((d + e + i + j) * 0.25);
    return g0 * 0.125 + g1 * 0.125 + g2 * 0.125 + g3 * 0.125 + g4 * 0.5;
}
float3 UpIslandPass(Texture2D src, SamplerState s, float2 uv, float2 texel, float radius) {
    float4 o = texel.xyxy * float4(1, 1, -1, 0) * radius;
    float3 sum = src.Sample(s, uv - o.xy).rgb + 2 * src.Sample(s, uv - o.wy).rgb + src.Sample(s, uv + o.zy).rgb;
    sum += 2 * src.Sample(s, uv - o.xw).rgb + 4 * src.Sample(s, uv).rgb + 2 * src.Sample(s, uv + o.xw).rgb;
    sum += src.Sample(s, uv - o.zy).rgb + 2 * src.Sample(s, uv + o.wy).rgb + src.Sample(s, uv + o.xy).rgb;
    return sum * (1.0 / 16.0) * 1.02;
}

