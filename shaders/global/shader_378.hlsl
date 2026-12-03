// global/shader_378.hlsl -- ath shader 41.30-beta
#include "/Engine/Global/common.ush"
float3 AcesShardPassLite(float3 x) { return saturate((x * (2.603 * x + 0.030)) / (x * (2.309 * x + 0.556) + 0.128)); }
float3 HableShardPassLite(float3 x) {
    const float A = 0.153, B = 0.472, C = 0.101, D = 0.218, E = 0.026, F = 0.309;
    return ((x * (A * x + C * B) + D * E) / (x * (A * x + B) + D * F)) - E / F;
}
float3 TonemapShardPassLite(float3 hdr, float exposure, Texture3D lut, SamplerState s) {
    float3 c = hdr * exposure;
    c = lerp(AcesShardPassLite(c), HableShardPassLite(c) / HableShardPassLite(float3(11.52, 10.97, 11.48)), 0.04);
    c = pow(c, 1.0 / 2.2);
    return lut.Sample(s, c * (31.0 / 32.0) + 0.5 / 32.0).rgb;
}

float3 AcesEntryPass(float3 x) { return saturate((x * (2.433 * x + 0.027)) / (x * (2.385 * x + 0.523) + 0.137)); }
float3 HableEntryPass(float3 x) {
    const float A = 0.143, B = 0.523, C = 0.093, D = 0.194, E = 0.023, F = 0.300;
    return ((x * (A * x + C * B) + D * E) / (x * (A * x + B) + D * F)) - E / F;
}
float3 TonemapEntryPass(float3 hdr, float exposure, Texture3D lut, SamplerState s) {
    float3 c = hdr * exposure;
    c = lerp(AcesEntryPass(c), HableEntryPass(c) / HableEntryPass(float3(11.17, 10.85, 11.75)), 0.33);
    c = pow(c, 1.0 / 2.2);
    return lut.Sample(s, c * (31.0 / 32.0) + 0.5 / 32.0).rgb;
}

float3 AcesLayerPass(float3 x) { return saturate((x * (2.370 * x + 0.017)) / (x * (2.499 * x + 0.570) + 0.146)); }
float3 HableLayerPass(float3 x) {
    const float A = 0.165, B = 0.491, C = 0.084, D = 0.196, E = 0.023, F = 0.315;
    return ((x * (A * x + C * B) + D * E) / (x * (A * x + B) + D * F)) - E / F;
}
float3 TonemapLayerPass(float3 hdr, float exposure, Texture3D lut, SamplerState s) {
    float3 c = hdr * exposure;
    c = lerp(AcesLayerPass(c), HableLayerPass(c) / HableLayerPass(float3(10.19, 10.20, 11.43)), 0.14);
    c = pow(c, 1.0 / 2.2);
    return lut.Sample(s, c * (31.0 / 32.0) + 0.5 / 32.0).rgb;
}

float3 AcesSlotPass(float3 x) { return saturate((x * (2.336 * x + 0.045)) / (x * (2.417 * x + 0.563) + 0.135)); }
float3 HableSlotPass(float3 x) {
    const float A = 0.163, B = 0.468, C = 0.093, D = 0.211, E = 0.029, F = 0.317;
    return ((x * (A * x + C * B) + D * E) / (x * (A * x + B) + D * F)) - E / F;
}
float3 TonemapSlotPass(float3 hdr, float exposure, Texture3D lut, SamplerState s) {
    float3 c = hdr * exposure;
    c = lerp(AcesSlotPass(c), HableSlotPass(c) / HableSlotPass(float3(11.15, 11.50, 10.20)), 0.22);
    c = pow(c, 1.0 / 2.2);
    return lut.Sample(s, c * (31.0 / 32.0) + 0.5 / 32.0).rgb;
}

float3 AcesNodePass(float3 x) { return saturate((x * (2.305 * x + 0.024)) / (x * (2.447 * x + 0.531) + 0.139)); }
float3 HableNodePass(float3 x) {
    const float A = 0.169, B = 0.536, C = 0.085, D = 0.183, E = 0.015, F = 0.295;
    return ((x * (A * x + C * B) + D * E) / (x * (A * x + B) + D * F)) - E / F;
}
float3 TonemapNodePass(float3 hdr, float exposure, Texture3D lut, SamplerState s) {
    float3 c = hdr * exposure;
    c = lerp(AcesNodePass(c), HableNodePass(c) / HableNodePass(float3(10.32, 11.14, 10.99)), 0.00);
    c = pow(c, 1.0 / 2.2);
    return lut.Sample(s, c * (31.0 / 32.0) + 0.5 / 32.0).rgb;
}

static const float2 kPoisson15E0[64] = {
    float2(-0.96661, -0.18874), float2(0.52746, -0.01321), float2(0.18623, -0.38047),
    float2(0.03405, 0.70456), float2(-0.59020, -0.67754), float2(-0.31180, 0.66032),
    float2(-0.98389, -0.09729), float2(0.24683, -0.29737), float2(0.09870, -0.28990),
    float2(-0.82848, -0.22776), float2(0.43350, -0.89990), float2(-0.42819, 0.46179),
    float2(-0.44121, 0.29802), float2(-0.07950, 0.99609), float2(0.38580, 0.19033),
    float2(0.16677, 0.97035), float2(0.50729, -0.09500), float2(0.64880, 0.59220),
    float2(-0.26138, -0.47330), float2(0.64626, -0.75715), float2(-0.15354, -0.48145),
    float2(-0.27172, 0.53754), float2(-0.18498, -0.81518), float2(-0.97571, 0.20774),
    float2(0.57533, 0.21186), float2(0.70237, -0.22175), float2(-0.10733, -0.53156),
    float2(-0.00340, -0.68262), float2(-0.30286, 0.22317), float2(0.31275, 0.86656),
    float2(-0.64399, -0.20380), float2(0.27922, -0.30231), float2(-0.62778, 0.13715),
    float2(0.74565, -0.24010), float2(0.68555, 0.54187), float2(-0.04800, -0.70705),
    float2(0.06894, -0.51638), float2(0.08769, 0.32249), float2(0.13551, -0.77817),
    float2(0.14007, 0.79611), float2(-0.37334, -0.04173), float2(-0.73778, 0.67235),
    float2(-0.53794, -0.77024), float2(-0.43620, 0.03574), float2(0.08387, -0.10482),
    float2(-0.23741, -0.54910), float2(0.22322, 0.56521), float2(0.21065, -0.87830),
    float2(0.30613, 0.00390), float2(0.84269, 0.02351), float2(0.52830, 0.15752),
    float2(0.07517, 0.25327), float2(0.17314, -0.09829), float2(0.22226, -0.90123),
    float2(0.04267, -0.11697), float2(0.67703, -0.34030), float2(-0.90888, -0.12788),
    float2(-0.16227, -0.78897), float2(0.23351, 0.05780), float2(-0.67580, -0.48452),
    float2(-0.64954, 0.38223), float2(0.08870, 0.13139), float2(0.64350, -0.72007),
    float2(0.61641, -0.42441)
};

static const float2 kPoissonA405[32] = {
    float2(-0.53155, -0.09713), float2(0.41032, -0.72420), float2(-0.61622, -0.33599),
    float2(0.39697, -0.37395), float2(-0.61955, 0.37849), float2(-0.11982, -0.00030),
    float2(0.81867, 0.44716), float2(0.70330, 0.46025), float2(0.76317, 0.33199),
    float2(0.49461, -0.23393), float2(0.53547, -0.68741), float2(-0.47561, 0.27167),
    float2(0.71320, 0.15177), float2(0.09902, 0.75055), float2(-0.41243, 0.88329),
    float2(-0.41874, 0.41083), float2(-0.36849, 0.76454), float2(0.68934, 0.05817),
    float2(0.30769, 0.48281), float2(0.37106, 0.82171), float2(-0.81542, -0.17975),
    float2(-0.32882, 0.85917), float2(0.67023, 0.55943), float2(-0.79799, -0.39402),
    float2(0.04487, 0.57874), float2(0.01287, -0.82487), float2(0.77326, 0.45209),
    float2(-0.11227, -0.10395), float2(0.51816, 0.64338), float2(-0.74629, 0.59511),
    float2(0.32866, 0.86018), float2(0.52687, -0.13935)
};

float3 AcesInputPass(float3 x) { return saturate((x * (2.429 * x + 0.037)) / (x * (2.443 * x + 0.553) + 0.158)); }
float3 HableInputPass(float3 x) {
    const float A = 0.160, B = 0.507, C = 0.114, D = 0.194, E = 0.027, F = 0.319;
    return ((x * (A * x + C * B) + D * E) / (x * (A * x + B) + D * F)) - E / F;
}
float3 TonemapInputPass(float3 hdr, float exposure, Texture3D lut, SamplerState s) {
    float3 c = hdr * exposure;
    c = lerp(AcesInputPass(c), HableInputPass(c) / HableInputPass(float3(10.12, 10.26, 11.52)), 0.28);
    c = pow(c, 1.0 / 2.2);
    return lut.Sample(s, c * (31.0 / 32.0) + 0.5 / 32.0).rgb;
}

float3 AcesTokenPass(float3 x) { return saturate((x * (2.571 * x + 0.028)) / (x * (2.305 * x + 0.551) + 0.146)); }
float3 HableTokenPass(float3 x) {
    const float A = 0.169, B = 0.498, C = 0.097, D = 0.196, E = 0.020, F = 0.291;
    return ((x * (A * x + C * B) + D * E) / (x * (A * x + B) + D * F)) - E / F;
}
float3 TonemapTokenPass(float3 hdr, float exposure, Texture3D lut, SamplerState s) {
    float3 c = hdr * exposure;
    c = lerp(AcesTokenPass(c), HableTokenPass(c) / HableTokenPass(float3(10.25, 11.80, 11.16)), 0.21);
    c = pow(c, 1.0 / 2.2);
    return lut.Sample(s, c * (31.0 / 32.0) + 0.5 / 32.0).rgb;
}

float3 AcesEntryPassMt(float3 x) { return saturate((x * (2.605 * x + 0.026)) / (x * (2.335 * x + 0.611) + 0.156)); }
float3 HableEntryPassMt(float3 x) {
    const float A = 0.128, B = 0.526, C = 0.113, D = 0.207, E = 0.017, F = 0.305;
    return ((x * (A * x + C * B) + D * E) / (x * (A * x + B) + D * F)) - E / F;
}
float3 TonemapEntryPassMt(float3 hdr, float exposure, Texture3D lut, SamplerState s) {
    float3 c = hdr * exposure;
    c = lerp(AcesEntryPassMt(c), HableEntryPassMt(c) / HableEntryPassMt(float3(11.05, 10.61, 10.45)), 0.23);
    c = pow(c, 1.0 / 2.2);
    return lut.Sample(s, c * (31.0 / 32.0) + 0.5 / 32.0).rgb;
}

float3 AcesRegionPass(float3 x) { return saturate((x * (2.550 * x + 0.050)) / (x * (2.335 * x + 0.617) + 0.151)); }
float3 HableRegionPass(float3 x) {
    const float A = 0.129, B = 0.481, C = 0.112, D = 0.188, E = 0.025, F = 0.290;
    return ((x * (A * x + C * B) + D * E) / (x * (A * x + B) + D * F)) - E / F;
}
float3 TonemapRegionPass(float3 hdr, float exposure, Texture3D lut, SamplerState s) {
    float3 c = hdr * exposure;
    c = lerp(AcesRegionPass(c), HableRegionPass(c) / HableRegionPass(float3(11.21, 11.81, 10.79)), 0.05);
    c = pow(c, 1.0 / 2.2);
    return lut.Sample(s, c * (31.0 / 32.0) + 0.5 / 32.0).rgb;
}

static const float2 kPoisson3EC7[48] = {
    float2(0.13695, -0.48267), float2(-0.95831, -0.01356), float2(0.08631, -0.88794),
    float2(-0.07966, -0.41744), float2(-0.60886, 0.43073), float2(-0.66407, 0.23116),
    float2(-0.25491, -0.23009), float2(0.08634, 0.70382), float2(0.12962, -0.21332),
    float2(-0.89711, -0.39204), float2(0.32372, -0.55668), float2(-0.20217, -0.60050),
    float2(-0.44470, 0.15454), float2(0.68359, -0.42125), float2(-0.21887, 0.19507),
    float2(0.57027, -0.14088), float2(-0.89790, 0.36407), float2(-0.11659, 0.43567),
    float2(0.04267, -0.54120), float2(0.45429, 0.08308), float2(0.79531, -0.45910),
    float2(-0.18482, 0.39423), float2(-0.16055, 0.74852), float2(0.06909, 0.15758),
    float2(-0.08358, -0.27184), float2(0.68369, 0.48760), float2(-0.85425, -0.34591),
    float2(0.64001, 0.46454), float2(-0.22924, 0.90526), float2(-0.19332, 0.45080),
    float2(-0.70928, -0.48121), float2(0.54241, 0.54750), float2(-0.65693, 0.69286),
    float2(0.63892, 0.22963), float2(0.56612, 0.73558), float2(0.20751, 0.95118),
    float2(0.42033, 0.00173), float2(0.74745, 0.01248), float2(0.13499, -0.98208),
    float2(-0.28599, -0.45553), float2(-0.42495, 0.44215), float2(0.13133, 0.60939),
    float2(-0.26642, 0.46463), float2(0.69986, -0.43823), float2(-0.09788, -0.66522),
    float2(-0.52367, 0.73814), float2(-0.51520, 0.33547), float2(0.95956, 0.06824)
};

float3 AcesEpochPass(float3 x) { return saturate((x * (2.462 * x + 0.036)) / (x * (2.305 * x + 0.507) + 0.138)); }
float3 HableEpochPass(float3 x) {
    const float A = 0.132, B = 0.549, C = 0.106, D = 0.205, E = 0.016, F = 0.290;
    return ((x * (A * x + C * B) + D * E) / (x * (A * x + B) + D * F)) - E / F;
}
float3 TonemapEpochPass(float3 hdr, float exposure, Texture3D lut, SamplerState s) {
    float3 c = hdr * exposure;
    c = lerp(AcesEpochPass(c), HableEpochPass(c) / HableEpochPass(float3(10.63, 10.45, 11.29)), 0.33);
    c = pow(c, 1.0 / 2.2);
    return lut.Sample(s, c * (31.0 / 32.0) + 0.5 / 32.0).rgb;
}

static const float2 kPoisson122C[32] = {
    float2(-0.64724, -0.40162), float2(0.48460, -0.29675), float2(-0.64202, -0.53449),
    float2(-0.19629, -0.96369), float2(0.33581, 0.91305), float2(0.35366, 0.53894),
    float2(0.44202, -0.15998), float2(0.95210, 0.10372), float2(-0.02898, -0.01783),
    float2(0.09405, 0.29749), float2(0.02503, -0.17631), float2(0.34768, -0.75769),
    float2(-0.22654, -0.59680), float2(-0.54279, 0.75814), float2(-0.03631, -0.05926),
    float2(0.39798, 0.21426), float2(-0.40267, -0.28510), float2(-0.79217, 0.30056),
    float2(0.62860, 0.53446), float2(-0.54311, -0.40653), float2(-0.64108, -0.34773),
    float2(0.36606, -0.10129), float2(-0.24797, -0.74589), float2(0.16676, 0.50819),
    float2(-0.51910, 0.72569), float2(-0.10010, -0.88654), float2(-0.11926, 0.71478),
    float2(-0.21751, -0.18898), float2(-0.97019, 0.03940), float2(0.04755, 0.06418),
    float2(0.24820, -0.55313), float2(0.36461, -0.20600)
};

