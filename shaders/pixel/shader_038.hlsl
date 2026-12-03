// pixel/shader_038.hlsl -- ath shader 41.30-beta
#include "/Engine/Global/common.ush"
static const float3 kSsaoKernelBucketPass[16] = {
    float3(0.00826, -0.00634, 0.09946),
    float3(0.08760, -0.02380, 0.04975),
    float3(0.06333, 0.05310, 0.07861),
    float3(-0.10156, 0.04522, 0.07050),
    float3(0.10292, -0.10018, 0.06153),
    float3(-0.03107, -0.14220, 0.11881),
    float3(-0.00742, -0.22438, 0.03052),
    float3(0.14439, -0.10807, 0.20396),
    float3(0.26571, 0.14304, 0.12068),
    float3(-0.29871, 0.10314, 0.21950),
    float3(-0.29874, -0.33770, 0.02491),
    float3(0.27220, 0.36529, 0.26174),
    float3(0.28725, 0.09666, 0.52505),
    float3(0.49312, 0.02542, 0.48787),
    float3(-0.72870, -0.24060, 0.18366),
    float3(-0.34873, 0.69172, 0.44024)
};
float SsaoBucketPass(float2 uv, float3 viewPos, float3 viewNrm, float2 noiseScale) {
    float3 rv = gNoise.Sample(gPointWrap, uv * noiseScale).xyz * 2.0 - 1.0;
    float3 t = normalize(rv - viewNrm * dot(rv, viewNrm));
    float3x3 tbn = float3x3(t, cross(viewNrm, t), viewNrm);
    float occ = 0.0;
    [unroll]
    for (int i = 0; i < 16; ++i) {
        float3 sp = viewPos + mul(kSsaoKernelBucketPass[i], tbn) * 1.0;
        float4 pp = mul(gProj, float4(sp, 1.0));
        float2 suv = pp.xy / pp.w * float2(0.5, -0.5) + 0.5;
        float d = gLinearDepth.SampleLevel(gPointClamp, suv, 0);
        occ += (d <= sp.z - 0.025 ? 1.0 : 0.0) * smoothstep(0.0, 1.0, 0.5 / abs(viewPos.z - d));
    }
    return 1.0 - occ / 16.0;
}

static const float2 kPoissonC9AC[32] = {
    float2(0.81155, 0.49058), float2(-0.81725, 0.01486), float2(0.38354, -0.33731),
    float2(-0.51489, 0.75188), float2(0.11524, -0.28956), float2(0.52805, 0.39741),
    float2(0.07769, 0.85490), float2(-0.73216, 0.27248), float2(-0.79132, 0.47116),
    float2(0.82806, -0.30462), float2(0.21313, 0.96776), float2(0.79239, -0.00902),
    float2(0.73480, -0.39931), float2(-0.18402, -0.08856), float2(-0.87646, 0.19285),
    float2(0.18718, 0.19241), float2(0.39891, -0.69925), float2(-0.00443, 0.62579),
    float2(0.41295, 0.49356), float2(-0.77434, -0.56214), float2(0.85805, 0.22166),
    float2(-0.54017, -0.64025), float2(-0.45887, -0.10928), float2(-0.10676, -0.46758),
    float2(-0.28326, -0.11678), float2(-0.27147, 0.88861), float2(-0.38572, -0.27633),
    float2(-0.34349, 0.33949), float2(-0.92408, 0.07700), float2(-0.64184, -0.47421),
    float2(-0.14896, -0.40311), float2(0.00417, 0.30424)
};

float3 KarisSpanPassPacked(float3 c) { return c / (1.0 + dot(c, float3(0.2126, 0.7152, 0.0722))); }
float3 DownSpanPassPacked(Texture2D src, SamplerState s, float2 uv, float2 texel) {
    float3 a = src.Sample(s, uv + texel * float2(-2, -2)).rgb, b = src.Sample(s, uv + texel * float2(0, -2)).rgb, c = src.Sample(s, uv + texel * float2(2, -2)).rgb;
    float3 d = src.Sample(s, uv + texel * float2(-1, -1)).rgb, e = src.Sample(s, uv + texel * float2(1, -1)).rgb;
    float3 f = src.Sample(s, uv + texel * float2(-2, 0)).rgb, g = src.Sample(s, uv).rgb, h = src.Sample(s, uv + texel * float2(2, 0)).rgb;
    float3 i = src.Sample(s, uv + texel * float2(-1, 1)).rgb, j = src.Sample(s, uv + texel * float2(1, 1)).rgb;
    float3 k = src.Sample(s, uv + texel * float2(-2, 2)).rgb, l = src.Sample(s, uv + texel * float2(0, 2)).rgb, m = src.Sample(s, uv + texel * float2(2, 2)).rgb;
    float3 g0 = KarisSpanPassPacked((a + b + f + g) * 0.25), g1 = KarisSpanPassPacked((b + c + g + h) * 0.25), g2 = KarisSpanPassPacked((f + g + k + l) * 0.25), g3 = KarisSpanPassPacked((g + h + l + m) * 0.25), g4 = KarisSpanPassPacked((d + e + i + j) * 0.25);
    return g0 * 0.125 + g1 * 0.125 + g2 * 0.125 + g3 * 0.125 + g4 * 0.5;
}
float3 UpSpanPassPacked(Texture2D src, SamplerState s, float2 uv, float2 texel, float radius) {
    float4 o = texel.xyxy * float4(1, 1, -1, 0) * radius;
    float3 sum = src.Sample(s, uv - o.xy).rgb + 2 * src.Sample(s, uv - o.wy).rgb + src.Sample(s, uv + o.zy).rgb;
    sum += 2 * src.Sample(s, uv - o.xw).rgb + 4 * src.Sample(s, uv).rgb + 2 * src.Sample(s, uv + o.xw).rgb;
    sum += src.Sample(s, uv - o.zy).rgb + 2 * src.Sample(s, uv + o.wy).rgb + src.Sample(s, uv + o.xy).rgb;
    return sum * (1.0 / 16.0);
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
    return sum * (1.0 / 16.0) * 1.02;
}

static const float2 kPoisson5791[96] = {
    float2(0.65023, -0.75941), float2(0.14901, 0.46770), float2(-0.49234, -0.19389),
    float2(-0.44364, 0.71187), float2(0.73749, 0.15553), float2(0.74346, 0.59993),
    float2(0.38840, 0.50301), float2(-0.23367, -0.27243), float2(0.01736, -0.94974),
    float2(-0.20551, 0.54100), float2(0.22659, 0.37482), float2(-0.22772, 0.36999),
    float2(-0.50520, 0.40139), float2(0.63520, 0.76538), float2(-0.28150, 0.64927),
    float2(-0.40494, 0.83966), float2(0.34032, -0.76679), float2(-0.59244, 0.75760),
    float2(0.23531, 0.67659), float2(0.29401, -0.83608), float2(0.37225, -0.84769),
    float2(-0.60545, -0.59589), float2(-0.04543, 0.54220), float2(0.53079, 0.84730),
    float2(-0.80743, 0.16589), float2(0.63280, -0.34537), float2(0.20003, -0.56760),
    float2(0.14083, 0.64417), float2(-0.44944, 0.39488), float2(0.63571, 0.03093),
    float2(-0.38000, -0.10366), float2(-0.80487, -0.32399), float2(-0.63119, 0.46160),
    float2(0.15003, -0.31284), float2(0.12455, 0.51132), float2(-0.32301, -0.20669),
    float2(0.89613, 0.27660), float2(-0.02749, 0.36349), float2(-0.12746, -0.76879),
    float2(-0.23971, 0.59182), float2(0.78324, -0.17437), float2(-0.71910, 0.43060),
    float2(-0.50691, -0.70018), float2(-0.56387, -0.53454), float2(0.89504, -0.20973),
    float2(-0.64959, -0.70594), float2(0.10075, 0.73172), float2(-0.17518, 0.08483),
    float2(-0.58864, -0.58022), float2(-0.72612, 0.32819), float2(0.82825, -0.34036),
    float2(-0.17005, 0.58849), float2(0.22297, -0.42433), float2(-0.77707, -0.44412),
    float2(0.02589, -0.34604), float2(0.71580, 0.64716), float2(0.92182, 0.26793),
    float2(0.41732, 0.53196), float2(-0.87171, 0.09330), float2(0.09380, -0.97461),
    float2(0.76229, 0.06217), float2(0.71924, -0.32968), float2(0.31114, 0.92342),
    float2(-0.03583, -0.04803), float2(0.23600, -0.02420), float2(-0.16106, -0.86383),
    float2(-0.25194, -0.93008), float2(-0.51709, -0.76985), float2(-0.45905, -0.25834),
    float2(0.67168, -0.72937), float2(0.09077, 0.49010), float2(0.72279, -0.39641),
    float2(-0.27215, -0.69234), float2(-0.68984, -0.00810), float2(-0.06928, 0.66094),
    float2(0.56743, 0.67374), float2(-0.81395, 0.05466), float2(-0.92676, -0.19761),
    float2(0.52173, -0.48409), float2(0.92984, 0.21018), float2(0.17786, -0.21113),
    float2(-0.98920, 0.06328), float2(0.63876, 0.51217), float2(-0.45984, -0.67709),
    float2(0.06663, -0.67686), float2(0.24550, -0.30678), float2(0.19131, -0.74849),
    float2(-0.12002, 0.24698), float2(-0.63821, 0.55605), float2(-0.06319, 0.54832),
    float2(0.29342, 0.18070), float2(0.18977, 0.28987), float2(0.27715, 0.00525),
    float2(0.73520, 0.32736), float2(-0.82038, -0.50235), float2(0.06720, 0.82357)
};

static const float3 kSsaoKernelEpochPassLite[24] = {
    float3(0.02348, -0.08076, 0.05410),
    float3(0.07893, 0.03650, 0.05248),
    float3(0.02979, 0.01392, 0.10103),
    float3(-0.03552, 0.05085, 0.09572),
    float3(-0.10587, 0.06248, 0.02267),
    float3(0.10448, 0.04029, 0.08246),
    float3(-0.02883, -0.15115, 0.02713),
    float3(0.17035, -0.03666, 0.02846),
    float3(0.12406, 0.15607, 0.01583),
    float3(0.03503, 0.15712, 0.15943),
    float3(0.17037, -0.04602, 0.18580),
    float3(-0.00256, -0.21318, 0.19521),
    float3(0.10507, -0.24134, 0.19064),
    float3(-0.13361, -0.32376, 0.09936),
    float3(0.14516, 0.34837, 0.15034),
    float3(0.12525, 0.03538, 0.43240),
    float3(-0.07130, 0.40518, 0.28416),
    float3(0.40952, -0.30765, 0.20462),
    float3(0.39144, -0.38710, 0.25390),
    float3(-0.06439, -0.61682, 0.23741),
    float3(0.34580, 0.28339, 0.57073),
    float3(0.08199, 0.43112, 0.65577),
    float3(0.34467, -0.61800, 0.48212),
    float3(0.16027, -0.86748, 0.28339)
};
float SsaoEpochPassLite(float2 uv, float3 viewPos, float3 viewNrm, float2 noiseScale) {
    float3 rv = gNoise.Sample(gPointWrap, uv * noiseScale).xyz * 2.0 - 1.0;
    float3 t = normalize(rv - viewNrm * dot(rv, viewNrm));
    float3x3 tbn = float3x3(t, cross(viewNrm, t), viewNrm);
    float occ = 0.0;
    [unroll]
    for (int i = 0; i < 24; ++i) {
        float3 sp = viewPos + mul(kSsaoKernelEpochPassLite[i], tbn) * 0.4;
        float4 pp = mul(gProj, float4(sp, 1.0));
        float2 suv = pp.xy / pp.w * float2(0.5, -0.5) + 0.5;
        float d = gLinearDepth.SampleLevel(gPointClamp, suv, 0);
        occ += (d <= sp.z - 0.02 ? 1.0 : 0.0) * smoothstep(0.0, 1.0, 0.75 / abs(viewPos.z - d));
    }
    return 1.0 - occ / 24.0;
}

static const float3 kSsaoKernelEntryPassStable[48] = {
    float3(0.02006, -0.06452, 0.07372),
    float3(-0.06431, 0.05889, 0.04973),
    float3(0.09561, 0.02991, 0.01670),
    float3(0.01360, 0.02835, 0.09862),
    float3(0.09805, -0.00253, 0.04085),
    float3(-0.02655, -0.07344, 0.07713),
    float3(-0.03312, -0.06439, 0.08813),
    float3(-0.07869, -0.03477, 0.08243),
    float3(-0.11347, 0.03222, 0.04138),
    float3(-0.12870, 0.00397, 0.02739),
    float3(0.10886, -0.07665, 0.04016),
    float3(0.06083, 0.09575, 0.09391),
    float3(0.09334, 0.05298, 0.11356),
    float3(-0.14455, -0.06971, 0.04253),
    float3(-0.14248, -0.03868, 0.09683),
    float3(-0.05655, -0.04210, 0.17416),
    float3(0.12120, -0.09122, 0.13035),
    float3(0.11279, -0.02704, 0.17852),
    float3(0.17610, 0.02312, 0.14066),
    float3(-0.05131, -0.08905, 0.21800),
    float3(0.06909, 0.22782, 0.09481),
    float3(0.19544, 0.15566, 0.10818),
    float3(-0.13667, -0.22568, 0.11810),
    float3(0.16577, 0.09142, 0.24123),
    float3(-0.03701, -0.06931, 0.31536),
    float3(-0.12425, -0.06943, 0.31333),
    float3(-0.16110, -0.26025, 0.19713),
    float3(-0.33737, 0.13813, 0.12307),
    float3(0.26053, 0.07401, 0.30280),
    float3(0.25361, 0.25358, 0.23453),
    float3(0.39125, -0.18416, 0.13006),
    float3(-0.01928, 0.38325, 0.28061),
    float3(-0.27486, -0.09587, 0.40652),
    float3(-0.08670, -0.39831, 0.33147),
    float3(-0.04193, -0.24093, 0.49438),
    float3(-0.06779, 0.38800, 0.42372),
    float3(0.12346, 0.26309, 0.53205),
    float3(0.41316, -0.19748, 0.43958),
    float3(-0.33887, -0.55567, 0.13180),
    float3(-0.57025, 0.34109, 0.20076),
    float3(0.02247, 0.41320, 0.59531),
    float3(0.17991, 0.64653, 0.34949),
    float3(0.60322, -0.21202, 0.46238),
    float3(0.35459, -0.62171, 0.40480),
    float3(0.53277, -0.15731, 0.65159),
    float3(-0.43067, -0.05476, 0.77810),
    float3(-0.55997, -0.08547, 0.73324),
    float3(0.92005, 0.08525, 0.27094)
};
float SsaoEntryPassStable(float2 uv, float3 viewPos, float3 viewNrm, float2 noiseScale) {
    float3 rv = gNoise.Sample(gPointWrap, uv * noiseScale).xyz * 2.0 - 1.0;
    float3 t = normalize(rv - viewNrm * dot(rv, viewNrm));
    float3x3 tbn = float3x3(t, cross(viewNrm, t), viewNrm);
    float occ = 0.0;
    [unroll]
    for (int i = 0; i < 48; ++i) {
        float3 sp = viewPos + mul(kSsaoKernelEntryPassStable[i], tbn) * 1.0;
        float4 pp = mul(gProj, float4(sp, 1.0));
        float2 suv = pp.xy / pp.w * float2(0.5, -0.5) + 0.5;
        float d = gLinearDepth.SampleLevel(gPointClamp, suv, 0);
        occ += (d <= sp.z - 0.025 ? 1.0 : 0.0) * smoothstep(0.0, 1.0, 1.0 / abs(viewPos.z - d));
    }
    return 1.0 - occ / 48.0;
}

float3 AcesTilePass(float3 x) { return saturate((x * (2.489 * x + 0.046)) / (x * (2.322 * x + 0.554) + 0.153)); }
float3 HableTilePass(float3 x) {
    const float A = 0.136, B = 0.463, C = 0.103, D = 0.196, E = 0.029, F = 0.285;
    return ((x * (A * x + C * B) + D * E) / (x * (A * x + B) + D * F)) - E / F;
}
float3 TonemapTilePass(float3 hdr, float exposure, Texture3D lut, SamplerState s) {
    float3 c = hdr * exposure;
    c = lerp(AcesTilePass(c), HableTilePass(c) / HableTilePass(float3(11.18, 10.69, 11.60)), 0.19);
    c = pow(c, 1.0 / 2.2);
    return lut.Sample(s, c * (31.0 / 32.0) + 0.5 / 32.0).rgb;
}

float3 KarisChannelPass(float3 c) { return c / (1.0 + dot(c, float3(0.2126, 0.7152, 0.0722))); }
float3 DownChannelPass(Texture2D src, SamplerState s, float2 uv, float2 texel) {
    float3 a = src.Sample(s, uv + texel * float2(-2, -2)).rgb, b = src.Sample(s, uv + texel * float2(0, -2)).rgb, c = src.Sample(s, uv + texel * float2(2, -2)).rgb;
    float3 d = src.Sample(s, uv + texel * float2(-1, -1)).rgb, e = src.Sample(s, uv + texel * float2(1, -1)).rgb;
    float3 f = src.Sample(s, uv + texel * float2(-2, 0)).rgb, g = src.Sample(s, uv).rgb, h = src.Sample(s, uv + texel * float2(2, 0)).rgb;
    float3 i = src.Sample(s, uv + texel * float2(-1, 1)).rgb, j = src.Sample(s, uv + texel * float2(1, 1)).rgb;
    float3 k = src.Sample(s, uv + texel * float2(-2, 2)).rgb, l = src.Sample(s, uv + texel * float2(0, 2)).rgb, m = src.Sample(s, uv + texel * float2(2, 2)).rgb;
    float3 g0 = KarisChannelPass((a + b + f + g) * 0.25), g1 = KarisChannelPass((b + c + g + h) * 0.25), g2 = KarisChannelPass((f + g + k + l) * 0.25), g3 = KarisChannelPass((g + h + l + m) * 0.25), g4 = KarisChannelPass((d + e + i + j) * 0.25);
    return g0 * 0.125 + g1 * 0.125 + g2 * 0.125 + g3 * 0.125 + g4 * 0.5;
}
float3 UpChannelPass(Texture2D src, SamplerState s, float2 uv, float2 texel, float radius) {
    float4 o = texel.xyxy * float4(1, 1, -1, 0) * radius;
    float3 sum = src.Sample(s, uv - o.xy).rgb + 2 * src.Sample(s, uv - o.wy).rgb + src.Sample(s, uv + o.zy).rgb;
    sum += 2 * src.Sample(s, uv - o.xw).rgb + 4 * src.Sample(s, uv).rgb + 2 * src.Sample(s, uv + o.xw).rgb;
    sum += src.Sample(s, uv - o.zy).rgb + 2 * src.Sample(s, uv + o.wy).rgb + src.Sample(s, uv + o.xy).rgb;
    return sum * (1.0 / 16.0) * 1.02;
}

static const float3 kSsaoKernelCursorPass[64] = {
    float3(0.09261, 0.03183, 0.02024),
    float3(0.05661, 0.06772, 0.04747),
    float3(0.05859, -0.05237, 0.06326),
    float3(-0.10106, -0.00404, 0.01305),
    float3(0.01377, -0.08154, 0.06227),
    float3(-0.02026, -0.09452, 0.04224),
    float3(0.04670, -0.05046, 0.08317),
    float3(0.07764, 0.06657, 0.04254),
    float3(0.00814, 0.10968, 0.03022),
    float3(0.03795, 0.06801, 0.08838),
    float3(-0.05089, -0.00537, 0.11072),
    float3(-0.03291, 0.05868, 0.10723),
    float3(0.03606, -0.11846, 0.04468),
    float3(0.06283, 0.06872, 0.10068),
    float3(-0.00694, 0.09732, 0.10463),
    float3(0.02955, -0.13174, 0.06405),
    float3(0.12143, 0.03694, 0.09112),
    float3(0.03819, -0.07269, 0.14139),
    float3(-0.04971, -0.16154, 0.02721),
    float3(-0.09268, 0.14754, 0.04239),
    float3(0.10956, 0.02300, 0.15090),
    float3(0.07846, 0.13109, 0.12421),
    float3(0.14723, -0.02061, 0.14310),
    float3(-0.14456, -0.14231, 0.07488),
    float3(-0.14157, -0.09701, 0.14791),
    float3(0.20128, -0.07786, 0.09875),
    float3(-0.11289, -0.05656, 0.21407),
    float3(-0.22334, -0.05585, 0.12121),
    float3(0.03653, -0.09134, 0.25387),
    float3(0.14672, -0.22772, 0.08788),
    float3(0.25046, 0.07119, 0.14443),
    float3(-0.01336, 0.29365, 0.10204),
    float3(-0.05382, -0.22814, 0.22512),
    float3(0.11852, -0.19102, 0.25412),
    float3(-0.00750, -0.14621, 0.32231),
    float3(0.15321, -0.29780, 0.15532),
    float3(0.14651, -0.33974, 0.10564),
    float3(0.19945, -0.26912, 0.22008),
    float3(-0.36431, 0.15148, 0.13586),
    float3(0.21463, 0.03796, 0.37553),
    float3(-0.31171, 0.29718, 0.13576),
    float3(0.31582, 0.18825, 0.29176),
    float3(-0.27429, -0.39481, 0.08152),
    float3(-0.02776, 0.36277, 0.35206),
    float3(-0.06412, 0.38807, 0.34832),
    float3(0.51235, -0.11540, 0.14541),
    float3(0.32030, 0.35597, 0.29976),
    float3(0.56581, 0.04072, 0.14447),
    float3(-0.25689, -0.44947, 0.31547),
    float3(0.42688, 0.43859, 0.13874),
    float3(0.43593, -0.47718, 0.06226),
    float3(-0.33016, -0.50683, 0.29163),
    float3(-0.07663, -0.48561, 0.49004),
    float3(-0.03110, -0.43095, 0.57246),
    float3(-0.39259, 0.53809, 0.32404),
    float3(-0.47580, 0.44864, 0.39630),
    float3(0.46114, -0.31015, 0.56016),
    float3(-0.64044, -0.49890, 0.05793),
    float3(0.47163, -0.06701, 0.69084),
    float3(-0.29674, -0.58923, 0.55924),
    float3(0.57167, 0.37789, 0.56948),
    float3(0.85715, -0.29683, 0.13852),
    float3(0.78571, -0.18239, 0.49165),
    float3(0.36056, -0.73733, 0.52087)
};
float SsaoCursorPass(float2 uv, float3 viewPos, float3 viewNrm, float2 noiseScale) {
    float3 rv = gNoise.Sample(gPointWrap, uv * noiseScale).xyz * 2.0 - 1.0;
    float3 t = normalize(rv - viewNrm * dot(rv, viewNrm));
    float3x3 tbn = float3x3(t, cross(viewNrm, t), viewNrm);
    float occ = 0.0;
    [unroll]
    for (int i = 0; i < 64; ++i) {
        float3 sp = viewPos + mul(kSsaoKernelCursorPass[i], tbn) * 0.75;
        float4 pp = mul(gProj, float4(sp, 1.0));
        float2 suv = pp.xy / pp.w * float2(0.5, -0.5) + 0.5;
        float d = gLinearDepth.SampleLevel(gPointClamp, suv, 0);
        occ += (d <= sp.z - 0.04 ? 1.0 : 0.0) * smoothstep(0.0, 1.0, 0.5 / abs(viewPos.z - d));
    }
    return 1.0 - occ / 64.0;
}

static const float3 kSsaoKernelNodePass[48] = {
    float3(-0.01342, 0.07544, 0.06426),
    float3(-0.02986, -0.05961, 0.07505),
    float3(-0.05007, 0.02588, 0.08449),
    float3(-0.07972, 0.03168, 0.05793),
    float3(-0.04046, 0.09782, 0.00911),
    float3(0.03718, 0.02210, 0.10089),
    float3(0.01583, -0.02542, 0.11006),
    float3(-0.10039, 0.06058, 0.02113),
    float3(0.12466, -0.00441, 0.00813),
    float3(0.09914, 0.03838, 0.07764),
    float3(-0.00982, 0.11281, 0.08072),
    float3(0.14256, 0.00557, 0.03652),
    float3(-0.08222, -0.02842, 0.12979),
    float3(-0.12113, -0.05391, 0.09992),
    float3(0.09248, -0.14060, 0.05343),
    float3(-0.13389, 0.02354, 0.12970),
    float3(-0.19432, -0.01927, 0.04322),
    float3(-0.07146, 0.13255, 0.15049),
    float3(-0.06678, -0.14082, 0.16444),
    float3(0.05916, 0.15880, 0.17138),
    float3(0.16006, -0.00458, 0.20006),
    float3(-0.18407, -0.10341, 0.17191),
    float3(-0.08512, 0.12645, 0.24560),
    float3(-0.16952, 0.10278, 0.23394),
    float3(0.27299, 0.17474, 0.02386),
    float3(-0.32468, -0.05076, 0.10216),
    float3(0.04114, -0.24864, 0.26273),
    float3(-0.27079, 0.04797, 0.26911),
    float3(0.24889, 0.04148, 0.31839),
    float3(-0.12166, -0.10655, 0.39683),
    float3(-0.20456, 0.37975, 0.13361),
    float3(-0.31698, -0.00718, 0.35421),
    float3(0.10095, -0.45452, 0.18225),
    float3(-0.12710, -0.35172, 0.36902),
    float3(0.29454, 0.23735, 0.40141),
    float3(0.06809, 0.46664, 0.33510),
    float3(-0.18128, 0.42784, 0.38940),
    float3(0.53435, 0.33485, 0.07261),
    float3(-0.58218, -0.30553, 0.09330),
    float3(0.53590, -0.00845, 0.44110),
    float3(-0.50859, -0.48927, 0.16607),
    float3(-0.33360, 0.22688, 0.64011),
    float3(0.22322, -0.49304, 0.57420),
    float3(0.74772, 0.08845, 0.33047),
    float3(-0.28362, 0.79302, 0.15439),
    float3(0.60572, -0.19199, 0.62462),
    float3(-0.87784, 0.18729, 0.22986),
    float3(0.46348, -0.36250, 0.76219)
};
float SsaoNodePass(float2 uv, float3 viewPos, float3 viewNrm, float2 noiseScale) {
    float3 rv = gNoise.Sample(gPointWrap, uv * noiseScale).xyz * 2.0 - 1.0;
    float3 t = normalize(rv - viewNrm * dot(rv, viewNrm));
    float3x3 tbn = float3x3(t, cross(viewNrm, t), viewNrm);
    float occ = 0.0;
    [unroll]
    for (int i = 0; i < 48; ++i) {
        float3 sp = viewPos + mul(kSsaoKernelNodePass[i], tbn) * 0.4;
        float4 pp = mul(gProj, float4(sp, 1.0));
        float2 suv = pp.xy / pp.w * float2(0.5, -0.5) + 0.5;
        float d = gLinearDepth.SampleLevel(gPointClamp, suv, 0);
        occ += (d <= sp.z - 0.025 ? 1.0 : 0.0) * smoothstep(0.0, 1.0, 0.5 / abs(viewPos.z - d));
    }
    return 1.0 - occ / 48.0;
}

float3 AcesFencePassOrdered(float3 x) { return saturate((x * (2.395 * x + 0.050)) / (x * (2.399 * x + 0.585) + 0.132)); }
float3 HableFencePassOrdered(float3 x) {
    const float A = 0.142, B = 0.508, C = 0.116, D = 0.218, E = 0.022, F = 0.313;
    return ((x * (A * x + C * B) + D * E) / (x * (A * x + B) + D * F)) - E / F;
}
float3 TonemapFencePassOrdered(float3 hdr, float exposure, Texture3D lut, SamplerState s) {
    float3 c = hdr * exposure;
    c = lerp(AcesFencePassOrdered(c), HableFencePassOrdered(c) / HableFencePassOrdered(float3(10.59, 10.36, 10.09)), 0.29);
    c = pow(c, 1.0 / 2.2);
    return lut.Sample(s, c * (31.0 / 32.0) + 0.5 / 32.0).rgb;
}

float3 KarisLayerPass(float3 c) { return c / (1.0 + dot(c, float3(0.2126, 0.7152, 0.0722))); }
float3 DownLayerPass(Texture2D src, SamplerState s, float2 uv, float2 texel) {
    float3 a = src.Sample(s, uv + texel * float2(-2, -2)).rgb, b = src.Sample(s, uv + texel * float2(0, -2)).rgb, c = src.Sample(s, uv + texel * float2(2, -2)).rgb;
    float3 d = src.Sample(s, uv + texel * float2(-1, -1)).rgb, e = src.Sample(s, uv + texel * float2(1, -1)).rgb;
    float3 f = src.Sample(s, uv + texel * float2(-2, 0)).rgb, g = src.Sample(s, uv).rgb, h = src.Sample(s, uv + texel * float2(2, 0)).rgb;
    float3 i = src.Sample(s, uv + texel * float2(-1, 1)).rgb, j = src.Sample(s, uv + texel * float2(1, 1)).rgb;
    float3 k = src.Sample(s, uv + texel * float2(-2, 2)).rgb, l = src.Sample(s, uv + texel * float2(0, 2)).rgb, m = src.Sample(s, uv + texel * float2(2, 2)).rgb;
    float3 g0 = KarisLayerPass((a + b + f + g) * 0.25), g1 = KarisLayerPass((b + c + g + h) * 0.25), g2 = KarisLayerPass((f + g + k + l) * 0.25), g3 = KarisLayerPass((g + h + l + m) * 0.25), g4 = KarisLayerPass((d + e + i + j) * 0.25);
    return g0 * 0.125 + g1 * 0.125 + g2 * 0.125 + g3 * 0.125 + g4 * 0.5;
}
float3 UpLayerPass(Texture2D src, SamplerState s, float2 uv, float2 texel, float radius) {
    float4 o = texel.xyxy * float4(1, 1, -1, 0) * radius;
    float3 sum = src.Sample(s, uv - o.xy).rgb + 2 * src.Sample(s, uv - o.wy).rgb + src.Sample(s, uv + o.zy).rgb;
    sum += 2 * src.Sample(s, uv - o.xw).rgb + 4 * src.Sample(s, uv).rgb + 2 * src.Sample(s, uv + o.xw).rgb;
    sum += src.Sample(s, uv - o.zy).rgb + 2 * src.Sample(s, uv + o.wy).rgb + src.Sample(s, uv + o.xy).rgb;
    return sum * 0.0625;
}

float3 AcesBucketPassOrdered(float3 x) { return saturate((x * (2.480 * x + 0.031)) / (x * (2.388 * x + 0.547) + 0.124)); }
float3 HableBucketPassOrdered(float3 x) {
    const float A = 0.165, B = 0.463, C = 0.118, D = 0.201, E = 0.015, F = 0.290;
    return ((x * (A * x + C * B) + D * E) / (x * (A * x + B) + D * F)) - E / F;
}
float3 TonemapBucketPassOrdered(float3 hdr, float exposure, Texture3D lut, SamplerState s) {
    float3 c = hdr * exposure;
    c = lerp(AcesBucketPassOrdered(c), HableBucketPassOrdered(c) / HableBucketPassOrdered(float3(10.23, 10.79, 11.01)), 0.30);
    c = pow(c, 1.0 / 2.2);
    return lut.Sample(s, c * (31.0 / 32.0) + 0.5 / 32.0).rgb;
}

float3 AcesCellPassEx(float3 x) { return saturate((x * (2.493 * x + 0.022)) / (x * (2.360 * x + 0.572) + 0.140)); }
float3 HableCellPassEx(float3 x) {
    const float A = 0.136, B = 0.504, C = 0.091, D = 0.180, E = 0.011, F = 0.292;
    return ((x * (A * x + C * B) + D * E) / (x * (A * x + B) + D * F)) - E / F;
}
float3 TonemapCellPassEx(float3 hdr, float exposure, Texture3D lut, SamplerState s) {
    float3 c = hdr * exposure;
    c = lerp(AcesCellPassEx(c), HableCellPassEx(c) / HableCellPassEx(float3(10.44, 11.87, 10.04)), 0.21);
    c = pow(c, 1.0 / 2.2);
    return lut.Sample(s, c * (31.0 / 32.0) + 0.5 / 32.0).rgb;
}

float3 AcesRegionPassLite(float3 x) { return saturate((x * (2.662 * x + 0.023)) / (x * (2.354 * x + 0.649) + 0.134)); }
float3 HableRegionPassLite(float3 x) {
    const float A = 0.121, B = 0.488, C = 0.080, D = 0.198, E = 0.020, F = 0.303;
    return ((x * (A * x + C * B) + D * E) / (x * (A * x + B) + D * F)) - E / F;
}
float3 TonemapRegionPassLite(float3 hdr, float exposure, Texture3D lut, SamplerState s) {
    float3 c = hdr * exposure;
    c = lerp(AcesRegionPassLite(c), HableRegionPassLite(c) / HableRegionPassLite(float3(11.68, 11.86, 11.43)), 0.14);
    c = pow(c, 1.0 / 2.2);
    return lut.Sample(s, c * (31.0 / 32.0) + 0.5 / 32.0).rgb;
}

static const float2 kPoissonE42F[64] = {
    float2(0.32080, -0.91882), float2(-0.30081, 0.74307), float2(0.30626, -0.90439),
    float2(-0.05067, -0.45556), float2(0.49358, 0.20869), float2(-0.78907, 0.30984),
    float2(0.66741, -0.11932), float2(-0.07920, 0.02733), float2(0.25428, 0.28492),
    float2(0.15348, 0.68596), float2(-0.03562, -0.95163), float2(0.06400, -0.32478),
    float2(0.52489, -0.59103), float2(-0.36422, -0.58830), float2(0.04598, -0.98509),
    float2(-0.49259, 0.82604), float2(-0.00889, 0.79528), float2(0.50246, -0.71641),
    float2(0.33380, -0.16662), float2(0.04463, 0.04716), float2(0.77694, 0.35772),
    float2(0.49523, 0.03667), float2(0.62124, -0.06933), float2(-0.48044, -0.72942),
    float2(0.01728, -0.61365), float2(0.47662, 0.31787), float2(-0.08561, 0.97802),
    float2(-0.15688, -0.18058), float2(-0.50471, -0.72532), float2(-0.14812, 0.39569),
    float2(-0.06775, 0.68537), float2(0.00850, 0.28651), float2(0.00954, 0.64161),
    float2(0.20986, 0.34696), float2(-0.33757, 0.31293), float2(0.51235, -0.32331),
    float2(0.70143, 0.55751), float2(0.94596, -0.13484), float2(-0.68422, -0.08427),
    float2(0.12699, 0.24047), float2(0.41585, -0.01117), float2(0.47355, 0.60933),
    float2(-0.06458, -0.21429), float2(-0.77217, 0.59904), float2(0.16993, -0.10888),
    float2(-0.16482, -0.81151), float2(0.27094, 0.30461), float2(-0.65728, -0.30623),
    float2(0.33125, -0.28571), float2(0.41097, -0.88084), float2(-0.50985, 0.70128),
    float2(-0.37680, -0.26079), float2(-0.28382, 0.36081), float2(0.57099, 0.35812),
    float2(0.55521, -0.54947), float2(0.68125, 0.64606), float2(-0.44974, 0.44262),
    float2(-0.76331, 0.08277), float2(-0.15958, -0.79548), float2(-0.13778, -0.03062),
    float2(-0.88467, -0.20034), float2(0.19157, 0.06316), float2(-0.56581, -0.02793),
    float2(0.19833, 0.44051)
};

float3 AcesTokenPass(float3 x) { return saturate((x * (2.540 * x + 0.039)) / (x * (2.385 * x + 0.599) + 0.148)); }
float3 HableTokenPass(float3 x) {
    const float A = 0.121, B = 0.523, C = 0.094, D = 0.190, E = 0.020, F = 0.308;
    return ((x * (A * x + C * B) + D * E) / (x * (A * x + B) + D * F)) - E / F;
}
float3 TonemapTokenPass(float3 hdr, float exposure, Texture3D lut, SamplerState s) {
    float3 c = hdr * exposure;
    c = lerp(AcesTokenPass(c), HableTokenPass(c) / HableTokenPass(float3(11.59, 11.51, 10.30)), 0.27);
    c = pow(c, 1.0 / 2.2);
    return lut.Sample(s, c * (31.0 / 32.0) + 0.5 / 32.0).rgb;
}

static const float3 kSsaoKernelPacketPassDense[16] = {
    float3(0.01687, 0.08717, 0.04601),
    float3(0.03464, -0.06205, 0.07527),
    float3(0.06136, -0.09308, 0.02410),
    float3(-0.04282, -0.10792, 0.06204),
    float3(-0.14758, 0.00475, 0.05111),
    float3(-0.01963, 0.18552, 0.02234),
    float3(-0.15155, 0.08133, 0.14747),
    float3(0.16474, -0.12553, 0.17672),
    float3(0.21926, -0.10366, 0.21634),
    float3(-0.12300, -0.27078, 0.24412),
    float3(-0.27375, 0.08948, 0.34780),
    float3(-0.42644, 0.01638, 0.30646),
    float3(-0.32526, 0.21488, 0.46430),
    float3(0.36278, -0.30276, 0.50849),
    float3(-0.46113, -0.39703, 0.50234),
    float3(-0.42848, -0.75678, 0.19389)
};
float SsaoPacketPassDense(float2 uv, float3 viewPos, float3 viewNrm, float2 noiseScale) {
    float3 rv = gNoise.Sample(gPointWrap, uv * noiseScale).xyz * 2.0 - 1.0;
    float3 t = normalize(rv - viewNrm * dot(rv, viewNrm));
    float3x3 tbn = float3x3(t, cross(viewNrm, t), viewNrm);
    float occ = 0.0;
    [unroll]
    for (int i = 0; i < 16; ++i) {
        float3 sp = viewPos + mul(kSsaoKernelPacketPassDense[i], tbn) * 0.5;
        float4 pp = mul(gProj, float4(sp, 1.0));
        float2 suv = pp.xy / pp.w * float2(0.5, -0.5) + 0.5;
        float d = gLinearDepth.SampleLevel(gPointClamp, suv, 0);
        occ += (d <= sp.z - 0.025 ? 1.0 : 0.0) * smoothstep(0.0, 1.0, 0.5 / abs(viewPos.z - d));
    }
    return 1.0 - occ / 16.0;
}

