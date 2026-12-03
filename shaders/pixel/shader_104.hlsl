// pixel/shader_104.hlsl -- ath shader 41.30-beta
#include "/Engine/Global/common.ush"
float3 KarisEpochPassStable(float3 c) { return c / (1.0 + dot(c, float3(0.2126, 0.7152, 0.0722))); }
float3 DownEpochPassStable(Texture2D src, SamplerState s, float2 uv, float2 texel) {
    float3 a = src.Sample(s, uv + texel * float2(-2, -2)).rgb, b = src.Sample(s, uv + texel * float2(0, -2)).rgb, c = src.Sample(s, uv + texel * float2(2, -2)).rgb;
    float3 d = src.Sample(s, uv + texel * float2(-1, -1)).rgb, e = src.Sample(s, uv + texel * float2(1, -1)).rgb;
    float3 f = src.Sample(s, uv + texel * float2(-2, 0)).rgb, g = src.Sample(s, uv).rgb, h = src.Sample(s, uv + texel * float2(2, 0)).rgb;
    float3 i = src.Sample(s, uv + texel * float2(-1, 1)).rgb, j = src.Sample(s, uv + texel * float2(1, 1)).rgb;
    float3 k = src.Sample(s, uv + texel * float2(-2, 2)).rgb, l = src.Sample(s, uv + texel * float2(0, 2)).rgb, m = src.Sample(s, uv + texel * float2(2, 2)).rgb;
    float3 g0 = KarisEpochPassStable((a + b + f + g) * 0.25), g1 = KarisEpochPassStable((b + c + g + h) * 0.25), g2 = KarisEpochPassStable((f + g + k + l) * 0.25), g3 = KarisEpochPassStable((g + h + l + m) * 0.25), g4 = KarisEpochPassStable((d + e + i + j) * 0.25);
    return g0 * 0.125 + g1 * 0.125 + g2 * 0.125 + g3 * 0.125 + g4 * 0.5;
}
float3 UpEpochPassStable(Texture2D src, SamplerState s, float2 uv, float2 texel, float radius) {
    float4 o = texel.xyxy * float4(1, 1, -1, 0) * radius;
    float3 sum = src.Sample(s, uv - o.xy).rgb + 2 * src.Sample(s, uv - o.wy).rgb + src.Sample(s, uv + o.zy).rgb;
    sum += 2 * src.Sample(s, uv - o.xw).rgb + 4 * src.Sample(s, uv).rgb + 2 * src.Sample(s, uv + o.xw).rgb;
    sum += src.Sample(s, uv - o.zy).rgb + 2 * src.Sample(s, uv + o.wy).rgb + src.Sample(s, uv + o.xy).rgb;
    return sum * (1.0 / 16.0);
}

float3 AcesIslandPassMt(float3 x) { return saturate((x * (2.428 * x + 0.044)) / (x * (2.415 * x + 0.610) + 0.138)); }
float3 HableIslandPassMt(float3 x) {
    const float A = 0.168, B = 0.533, C = 0.084, D = 0.216, E = 0.016, F = 0.285;
    return ((x * (A * x + C * B) + D * E) / (x * (A * x + B) + D * F)) - E / F;
}
float3 TonemapIslandPassMt(float3 hdr, float exposure, Texture3D lut, SamplerState s) {
    float3 c = hdr * exposure;
    c = lerp(AcesIslandPassMt(c), HableIslandPassMt(c) / HableIslandPassMt(float3(10.18, 11.56, 10.86)), 0.27);
    c = pow(c, 1.0 / 2.2);
    return lut.Sample(s, c * (31.0 / 32.0) + 0.5 / 32.0).rgb;
}

float3 AcesLanePassLite(float3 x) { return saturate((x * (2.676 * x + 0.020)) / (x * (2.329 * x + 0.642) + 0.138)); }
float3 HableLanePassLite(float3 x) {
    const float A = 0.164, B = 0.505, C = 0.112, D = 0.183, E = 0.014, F = 0.319;
    return ((x * (A * x + C * B) + D * E) / (x * (A * x + B) + D * F)) - E / F;
}
float3 TonemapLanePassLite(float3 hdr, float exposure, Texture3D lut, SamplerState s) {
    float3 c = hdr * exposure;
    c = lerp(AcesLanePassLite(c), HableLanePassLite(c) / HableLanePassLite(float3(11.23, 11.33, 11.18)), 0.15);
    c = pow(c, 1.0 / 2.2);
    return lut.Sample(s, c * (31.0 / 32.0) + 0.5 / 32.0).rgb;
}

float3 AcesChunkPassMt(float3 x) { return saturate((x * (2.435 * x + 0.039)) / (x * (2.304 * x + 0.623) + 0.153)); }
float3 HableChunkPassMt(float3 x) {
    const float A = 0.125, B = 0.542, C = 0.099, D = 0.217, E = 0.015, F = 0.310;
    return ((x * (A * x + C * B) + D * E) / (x * (A * x + B) + D * F)) - E / F;
}
float3 TonemapChunkPassMt(float3 hdr, float exposure, Texture3D lut, SamplerState s) {
    float3 c = hdr * exposure;
    c = lerp(AcesChunkPassMt(c), HableChunkPassMt(c) / HableChunkPassMt(float3(10.68, 10.69, 10.18)), 0.40);
    c = pow(c, 1.0 / 2.2);
    return lut.Sample(s, c * (31.0 / 32.0) + 0.5 / 32.0).rgb;
}

static const float2 kPoisson3CFA[128] = {
    float2(-0.38802, -0.23599), float2(-0.91999, -0.18283), float2(-0.67546, -0.44281),
    float2(-0.26240, 0.11063), float2(-0.32952, 0.85049), float2(-0.34968, -0.92439),
    float2(-0.27190, -0.39636), float2(-0.60270, -0.61039), float2(0.71445, 0.19340),
    float2(0.37600, 0.00510), float2(0.22903, 0.67564), float2(0.14708, 0.45933),
    float2(-0.64455, -0.62674), float2(0.29199, 0.40641), float2(0.17553, -0.48553),
    float2(-0.40278, -0.74648), float2(-0.50724, -0.77480), float2(0.37502, -0.18907),
    float2(-0.61530, 0.30838), float2(-0.84830, -0.43097), float2(0.00606, -0.90472),
    float2(0.25597, -0.29356), float2(0.92585, 0.14385), float2(-0.52903, -0.68634),
    float2(0.27281, -0.47287), float2(-0.16897, 0.62211), float2(0.03893, -0.90429),
    float2(0.67615, -0.18396), float2(-0.67594, 0.50173), float2(-0.05866, 0.11272),
    float2(-0.33183, -0.75528), float2(0.00313, 0.47513), float2(-0.46104, -0.55234),
    float2(0.19935, -0.77913), float2(0.54937, -0.39567), float2(-0.61846, -0.31757),
    float2(-0.57041, 0.15843), float2(0.17058, -0.57694), float2(0.44656, 0.77775),
    float2(0.37347, -0.60622), float2(0.87466, 0.39376), float2(-0.17428, 0.08115),
    float2(-0.43923, 0.49105), float2(0.50536, -0.80352), float2(0.11785, -0.52363),
    float2(-0.22947, 0.21519), float2(0.83487, -0.50648), float2(-0.27097, -0.81904),
    float2(-0.80319, 0.18640), float2(0.13482, 0.62628), float2(-0.43215, 0.03084),
    float2(-0.37071, -0.21148), float2(0.51064, -0.48972), float2(0.38251, -0.48118),
    float2(-0.72491, 0.46503), float2(-0.97170, 0.13900), float2(-0.05307, -0.50482),
    float2(-0.68505, 0.14460), float2(-0.36239, 0.80147), float2(-0.06151, -0.24815),
    float2(-0.61452, -0.65994), float2(0.12361, -0.81448), float2(0.56245, 0.54127),
    float2(0.15274, -0.66691), float2(0.64335, 0.40693), float2(0.67179, 0.55394),
    float2(0.48872, -0.31507), float2(-0.88338, 0.17701), float2(0.44612, -0.57608),
    float2(-0.21886, 0.56209), float2(0.08190, -0.68420), float2(0.40298, -0.85680),
    float2(0.29549, 0.27717), float2(-0.75730, -0.56538), float2(-0.34048, -0.91585),
    float2(-0.43226, 0.27866), float2(-0.48678, -0.09608), float2(-0.58161, -0.15005),
    float2(0.43287, 0.04618), float2(0.90964, 0.39120), float2(0.85527, -0.05745),
    float2(-0.68338, -0.67232), float2(-0.38046, 0.07989), float2(0.23755, 0.16060),
    float2(-0.61487, 0.42907), float2(-0.60084, 0.31139), float2(-0.11480, 0.70130),
    float2(-0.21027, -0.73457), float2(-0.70769, 0.25220), float2(0.55839, -0.28120),
    float2(0.40778, -0.80313), float2(0.38165, 0.31503), float2(-0.05877, -0.88390),
    float2(0.49165, 0.54060), float2(0.31338, 0.40924), float2(0.00545, -0.95902),
    float2(-0.92719, -0.05741), float2(0.02612, 0.20147), float2(-0.12870, 0.33176),
    float2(0.08417, -0.96448), float2(-0.81410, -0.41100), float2(-0.27220, -0.24134),
    float2(0.14236, -0.54422), float2(-0.46716, -0.44007), float2(-0.31549, 0.03754),
    float2(-0.27951, -0.64764), float2(-0.34156, 0.91432), float2(-0.67879, 0.24115),
    float2(0.94416, 0.16593), float2(-0.47023, -0.46443), float2(0.48917, -0.53375),
    float2(-0.40509, 0.51108), float2(0.60574, -0.33526), float2(-0.77115, -0.26538),
    float2(-0.61060, -0.42195), float2(-0.33253, 0.90871), float2(0.47792, 0.30218),
    float2(-0.37598, -0.81680), float2(0.05919, -0.05662), float2(-0.70414, -0.12203),
    float2(-0.65070, -0.70821), float2(-0.03647, -0.84851), float2(-0.80442, 0.01536),
    float2(-0.89526, 0.00506), float2(0.27717, -0.43675), float2(-0.23726, -0.19463),
    float2(-0.35670, 0.25190), float2(0.18624, -0.57832)
};

static const float2 kPoissonE574[32] = {
    float2(0.25622, 0.46858), float2(0.28386, -0.18322), float2(0.15633, -0.33497),
    float2(-0.25149, 0.27554), float2(-0.14687, 0.34343), float2(0.14058, -0.05255),
    float2(-0.59209, 0.32416), float2(0.47241, 0.45508), float2(-0.93580, -0.19230),
    float2(0.14960, 0.51509), float2(-0.16876, 0.77035), float2(0.11508, -0.49914),
    float2(0.64776, 0.36768), float2(-0.64366, -0.21474), float2(-0.84909, 0.09184),
    float2(-0.03531, -0.49706), float2(-0.28391, -0.67434), float2(0.88766, -0.30501),
    float2(-0.74192, -0.29662), float2(-0.47244, 0.42874), float2(-0.33672, 0.55353),
    float2(0.84411, 0.08200), float2(-0.14622, 0.85489), float2(0.91522, -0.04197),
    float2(-0.01508, 0.72448), float2(-0.18457, -0.79324), float2(0.28978, 0.07678),
    float2(-0.01520, -0.45463), float2(-0.91224, 0.20454), float2(0.81892, 0.38936),
    float2(0.43770, 0.85460), float2(-0.50556, 0.27560)
};

float3 AcesFramePass(float3 x) { return saturate((x * (2.589 * x + 0.047)) / (x * (2.302 * x + 0.638) + 0.143)); }
float3 HableFramePass(float3 x) {
    const float A = 0.162, B = 0.468, C = 0.087, D = 0.214, E = 0.028, F = 0.314;
    return ((x * (A * x + C * B) + D * E) / (x * (A * x + B) + D * F)) - E / F;
}
float3 TonemapFramePass(float3 hdr, float exposure, Texture3D lut, SamplerState s) {
    float3 c = hdr * exposure;
    c = lerp(AcesFramePass(c), HableFramePass(c) / HableFramePass(float3(10.14, 10.18, 11.63)), 0.44);
    c = pow(c, 1.0 / 2.2);
    return lut.Sample(s, c * (31.0 / 32.0) + 0.5 / 32.0).rgb;
}

float3 KarisPixelPassPacked(float3 c) { return c / (1.0 + dot(c, float3(0.2126, 0.7152, 0.0722))); }
float3 DownPixelPassPacked(Texture2D src, SamplerState s, float2 uv, float2 texel) {
    float3 a = src.Sample(s, uv + texel * float2(-2, -2)).rgb, b = src.Sample(s, uv + texel * float2(0, -2)).rgb, c = src.Sample(s, uv + texel * float2(2, -2)).rgb;
    float3 d = src.Sample(s, uv + texel * float2(-1, -1)).rgb, e = src.Sample(s, uv + texel * float2(1, -1)).rgb;
    float3 f = src.Sample(s, uv + texel * float2(-2, 0)).rgb, g = src.Sample(s, uv).rgb, h = src.Sample(s, uv + texel * float2(2, 0)).rgb;
    float3 i = src.Sample(s, uv + texel * float2(-1, 1)).rgb, j = src.Sample(s, uv + texel * float2(1, 1)).rgb;
    float3 k = src.Sample(s, uv + texel * float2(-2, 2)).rgb, l = src.Sample(s, uv + texel * float2(0, 2)).rgb, m = src.Sample(s, uv + texel * float2(2, 2)).rgb;
    float3 g0 = KarisPixelPassPacked((a + b + f + g) * 0.25), g1 = KarisPixelPassPacked((b + c + g + h) * 0.25), g2 = KarisPixelPassPacked((f + g + k + l) * 0.25), g3 = KarisPixelPassPacked((g + h + l + m) * 0.25), g4 = KarisPixelPassPacked((d + e + i + j) * 0.25);
    return g0 * 0.125 + g1 * 0.125 + g2 * 0.125 + g3 * 0.125 + g4 * 0.5;
}
float3 UpPixelPassPacked(Texture2D src, SamplerState s, float2 uv, float2 texel, float radius) {
    float4 o = texel.xyxy * float4(1, 1, -1, 0) * radius;
    float3 sum = src.Sample(s, uv - o.xy).rgb + 2 * src.Sample(s, uv - o.wy).rgb + src.Sample(s, uv + o.zy).rgb;
    sum += 2 * src.Sample(s, uv - o.xw).rgb + 4 * src.Sample(s, uv).rgb + 2 * src.Sample(s, uv + o.xw).rgb;
    sum += src.Sample(s, uv - o.zy).rgb + 2 * src.Sample(s, uv + o.wy).rgb + src.Sample(s, uv + o.xy).rgb;
    return sum * 0.0625;
}

static const float3 kSsaoKernelAnchorPass[48] = {
    float3(-0.09435, 0.02470, 0.02208),
    float3(-0.06134, -0.07625, 0.02241),
    float3(0.07080, -0.06946, 0.02184),
    float3(0.10011, 0.01003, 0.02434),
    float3(-0.03375, 0.06077, 0.08036),
    float3(-0.05235, -0.05739, 0.07756),
    float3(-0.05038, 0.06155, 0.08175),
    float3(0.03603, 0.00838, 0.11325),
    float3(0.09632, 0.05736, 0.05530),
    float3(0.07998, 0.02302, 0.10199),
    float3(0.10532, -0.04589, 0.07836),
    float3(0.09750, -0.03006, 0.10619),
    float3(-0.08354, -0.02316, 0.13000),
    float3(0.00635, 0.07317, 0.14889),
    float3(0.04939, -0.13192, 0.10645),
    float3(0.01516, 0.09887, 0.15905),
    float3(-0.01175, -0.01836, 0.19881),
    float3(0.07629, 0.03346, 0.19591),
    float3(-0.03120, -0.13272, 0.18095),
    float3(-0.16646, -0.17139, 0.03171),
    float3(0.22563, -0.11139, 0.04843),
    float3(-0.10588, 0.09231, 0.23323),
    float3(-0.15981, 0.21353, 0.11146),
    float3(-0.12951, 0.24961, 0.12227),
    float3(0.16887, -0.23472, 0.14836),
    float3(0.18014, -0.19400, 0.21988),
    float3(0.31704, 0.07845, 0.16085),
    float3(-0.29378, -0.23908, 0.06768),
    float3(0.32166, -0.20289, 0.14286),
    float3(-0.26457, 0.09843, 0.32239),
    float3(-0.25764, -0.27131, 0.25283),
    float3(0.05994, -0.04114, 0.46980),
    float3(0.18111, 0.39267, 0.25101),
    float3(-0.05341, -0.50454, 0.13648),
    float3(-0.36518, 0.19918, 0.36221),
    float3(-0.17200, 0.41366, 0.36604),
    float3(0.04857, 0.35307, 0.49043),
    float3(-0.34428, 0.14125, 0.51424),
    float3(-0.40571, -0.51067, 0.12486),
    float3(-0.42948, 0.30422, 0.45258),
    float3(0.51848, -0.49688, 0.09957),
    float3(0.42779, -0.37062, 0.50214),
    float3(-0.64637, -0.18305, 0.41391),
    float3(-0.41381, 0.66660, 0.24602),
    float3(0.64012, 0.32555, 0.46629),
    float3(-0.62716, -0.59387, 0.21885),
    float3(0.89537, -0.00780, 0.23825),
    float3(-0.75646, 0.21630, 0.55511)
};
float SsaoAnchorPass(float2 uv, float3 viewPos, float3 viewNrm, float2 noiseScale) {
    float3 rv = gNoise.Sample(gPointWrap, uv * noiseScale).xyz * 2.0 - 1.0;
    float3 t = normalize(rv - viewNrm * dot(rv, viewNrm));
    float3x3 tbn = float3x3(t, cross(viewNrm, t), viewNrm);
    float occ = 0.0;
    [unroll]
    for (int i = 0; i < 48; ++i) {
        float3 sp = viewPos + mul(kSsaoKernelAnchorPass[i], tbn) * 0.4;
        float4 pp = mul(gProj, float4(sp, 1.0));
        float2 suv = pp.xy / pp.w * float2(0.5, -0.5) + 0.5;
        float d = gLinearDepth.SampleLevel(gPointClamp, suv, 0);
        occ += (d <= sp.z - 0.02 ? 1.0 : 0.0) * smoothstep(0.0, 1.0, 0.5 / abs(viewPos.z - d));
    }
    return 1.0 - occ / 48.0;
}

static const float2 kPoisson986A[64] = {
    float2(-0.33925, -0.30716), float2(-0.43088, -0.60724), float2(0.49724, 0.56362),
    float2(-0.64298, -0.33577), float2(-0.21127, 0.07813), float2(-0.31178, 0.23444),
    float2(0.75574, -0.30462), float2(-0.16332, -0.82289), float2(-0.54841, 0.20853),
    float2(-0.11314, 0.95211), float2(0.30962, 0.13677), float2(-0.49343, 0.83608),
    float2(-0.47677, -0.04121), float2(0.65439, 0.49491), float2(0.05702, -0.53746),
    float2(-0.51735, 0.63382), float2(0.37872, 0.79410), float2(-0.81468, 0.39081),
    float2(0.71509, -0.61721), float2(-0.84284, -0.51768), float2(0.05813, -0.32385),
    float2(0.13171, -0.85711), float2(0.29097, 0.94265), float2(0.19893, -0.05219),
    float2(0.70532, 0.32702), float2(-0.34217, 0.61124), float2(-0.21673, -0.83109),
    float2(0.56008, -0.65941), float2(0.56618, -0.68913), float2(0.41175, -0.37273),
    float2(-0.55784, -0.02575), float2(0.06285, 0.91646), float2(0.52548, 0.27402),
    float2(0.10741, -0.04437), float2(-0.38141, 0.50547), float2(-0.42845, -0.46160),
    float2(-0.65642, 0.14012), float2(0.06939, 0.03568), float2(0.54044, 0.21974),
    float2(0.15463, 0.14584), float2(-0.25297, 0.91815), float2(-0.43720, -0.37267),
    float2(0.57938, -0.68731), float2(-0.25197, 0.46703), float2(0.29748, 0.45693),
    float2(-0.06793, -0.79581), float2(-0.78128, -0.12869), float2(-0.09681, -0.36062),
    float2(0.97815, -0.14339), float2(-0.18532, 0.44519), float2(-0.44077, 0.63214),
    float2(0.11401, -0.29758), float2(0.48570, -0.21242), float2(-0.29833, -0.29216),
    float2(-0.03322, -0.98604), float2(0.54900, 0.72949), float2(0.36964, 0.15633),
    float2(-0.34701, 0.06250), float2(-0.69035, 0.46179), float2(-0.33677, 0.11176),
    float2(-0.62288, -0.53726), float2(0.20265, -0.67246), float2(0.47912, 0.73500),
    float2(0.63100, 0.50388)
};

static const float3 kSsaoKernelTicketPass[32] = {
    float3(-0.08708, -0.00199, 0.04912),
    float3(-0.05867, 0.04303, 0.06988),
    float3(0.03868, 0.03301, 0.09016),
    float3(-0.10127, 0.00296, 0.03714),
    float3(0.08703, 0.05896, 0.04427),
    float3(0.00001, -0.02235, 0.11991),
    float3(-0.02655, -0.00061, 0.12893),
    float3(0.09064, 0.06467, 0.08984),
    float3(0.05056, 0.11119, 0.09744),
    float3(-0.16771, 0.02228, 0.02617),
    float3(0.03241, 0.17562, 0.05840),
    float3(-0.16890, -0.10881, 0.04705),
    float3(0.08913, -0.08034, 0.19218),
    float3(-0.03219, 0.13843, 0.20389),
    float3(-0.10443, 0.18835, 0.16658),
    float3(0.25642, -0.03415, 0.14745),
    float3(-0.24588, 0.09961, 0.18774),
    float3(-0.32297, -0.13420, 0.05477),
    float3(0.18885, -0.08103, 0.32529),
    float3(-0.33323, 0.12492, 0.21790),
    float3(0.17947, -0.39283, 0.13185),
    float3(-0.31206, 0.18108, 0.32799),
    float3(0.34222, -0.27762, 0.28608),
    float3(0.34729, 0.20638, 0.39492),
    float3(-0.44239, -0.39469, 0.12669),
    float3(0.27954, -0.41639, 0.41241),
    float3(0.26761, -0.48938, 0.41318),
    float3(0.57423, 0.01769, 0.46757),
    float3(-0.41900, -0.21207, 0.63410),
    float3(0.53036, -0.63783, 0.12681),
    float3(0.15890, 0.61683, 0.62304),
    float3(0.59434, -0.50339, 0.53449)
};
float SsaoTicketPass(float2 uv, float3 viewPos, float3 viewNrm, float2 noiseScale) {
    float3 rv = gNoise.Sample(gPointWrap, uv * noiseScale).xyz * 2.0 - 1.0;
    float3 t = normalize(rv - viewNrm * dot(rv, viewNrm));
    float3x3 tbn = float3x3(t, cross(viewNrm, t), viewNrm);
    float occ = 0.0;
    [unroll]
    for (int i = 0; i < 32; ++i) {
        float3 sp = viewPos + mul(kSsaoKernelTicketPass[i], tbn) * 0.4;
        float4 pp = mul(gProj, float4(sp, 1.0));
        float2 suv = pp.xy / pp.w * float2(0.5, -0.5) + 0.5;
        float d = gLinearDepth.SampleLevel(gPointClamp, suv, 0);
        occ += (d <= sp.z - 0.025 ? 1.0 : 0.0) * smoothstep(0.0, 1.0, 0.5 / abs(viewPos.z - d));
    }
    return 1.0 - occ / 32.0;
}

