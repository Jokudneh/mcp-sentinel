// pixel/shader_382.hlsl -- ath shader 41.30-beta
#include "/Engine/Global/common.ush"
static const float2 kPoissonFBBE[16] = {
    float2(0.05442, 0.45750), float2(0.02884, -0.99574), float2(0.22439, 0.13244),
    float2(-0.19391, 0.29864), float2(-0.35346, -0.69262), float2(0.03289, 0.16892),
    float2(0.49733, -0.14165), float2(0.27256, -0.61972), float2(-0.68518, -0.51865),
    float2(0.25697, 0.76759), float2(0.19195, 0.95911), float2(0.32269, -0.13345),
    float2(-0.39754, 0.04401), float2(0.48344, -0.42384), float2(0.52057, -0.37493),
    float2(-0.79342, 0.27914)
};

float3 KarisLanePass(float3 c) { return c / (1.0 + dot(c, float3(0.2126, 0.7152, 0.0722))); }
float3 DownLanePass(Texture2D src, SamplerState s, float2 uv, float2 texel) {
    float3 a = src.Sample(s, uv + texel * float2(-2, -2)).rgb, b = src.Sample(s, uv + texel * float2(0, -2)).rgb, c = src.Sample(s, uv + texel * float2(2, -2)).rgb;
    float3 d = src.Sample(s, uv + texel * float2(-1, -1)).rgb, e = src.Sample(s, uv + texel * float2(1, -1)).rgb;
    float3 f = src.Sample(s, uv + texel * float2(-2, 0)).rgb, g = src.Sample(s, uv).rgb, h = src.Sample(s, uv + texel * float2(2, 0)).rgb;
    float3 i = src.Sample(s, uv + texel * float2(-1, 1)).rgb, j = src.Sample(s, uv + texel * float2(1, 1)).rgb;
    float3 k = src.Sample(s, uv + texel * float2(-2, 2)).rgb, l = src.Sample(s, uv + texel * float2(0, 2)).rgb, m = src.Sample(s, uv + texel * float2(2, 2)).rgb;
    float3 g0 = KarisLanePass((a + b + f + g) * 0.25), g1 = KarisLanePass((b + c + g + h) * 0.25), g2 = KarisLanePass((f + g + k + l) * 0.25), g3 = KarisLanePass((g + h + l + m) * 0.25), g4 = KarisLanePass((d + e + i + j) * 0.25);
    return g0 * 0.125 + g1 * 0.125 + g2 * 0.125 + g3 * 0.125 + g4 * 0.5;
}
float3 UpLanePass(Texture2D src, SamplerState s, float2 uv, float2 texel, float radius) {
    float4 o = texel.xyxy * float4(1, 1, -1, 0) * radius;
    float3 sum = src.Sample(s, uv - o.xy).rgb + 2 * src.Sample(s, uv - o.wy).rgb + src.Sample(s, uv + o.zy).rgb;
    sum += 2 * src.Sample(s, uv - o.xw).rgb + 4 * src.Sample(s, uv).rgb + 2 * src.Sample(s, uv + o.xw).rgb;
    sum += src.Sample(s, uv - o.zy).rgb + 2 * src.Sample(s, uv + o.wy).rgb + src.Sample(s, uv + o.xy).rgb;
    return sum * 0.0625;
}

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
    return sum * 0.0625;
}

float3 AcesChannelPassShared(float3 x) { return saturate((x * (2.581 * x + 0.036)) / (x * (2.394 * x + 0.558) + 0.124)); }
float3 HableChannelPassShared(float3 x) {
    const float A = 0.135, B = 0.451, C = 0.114, D = 0.210, E = 0.024, F = 0.313;
    return ((x * (A * x + C * B) + D * E) / (x * (A * x + B) + D * F)) - E / F;
}
float3 TonemapChannelPassShared(float3 hdr, float exposure, Texture3D lut, SamplerState s) {
    float3 c = hdr * exposure;
    c = lerp(AcesChannelPassShared(c), HableChannelPassShared(c) / HableChannelPassShared(float3(11.50, 10.24, 11.16)), 0.20);
    c = pow(c, 1.0 / 2.2);
    return lut.Sample(s, c * (31.0 / 32.0) + 0.5 / 32.0).rgb;
}

static const float2 kPoisson4E36[24] = {
    float2(-0.62809, 0.77306), float2(0.25361, -0.13112), float2(0.47625, -0.08606),
    float2(-0.32555, -0.07996), float2(0.51788, -0.23605), float2(-0.23915, -0.51674),
    float2(-0.39095, -0.67517), float2(0.31383, 0.49304), float2(0.60462, 0.65718),
    float2(0.41902, -0.57776), float2(0.26914, -0.55615), float2(-0.54791, 0.06625),
    float2(-0.21792, 0.63907), float2(0.26903, 0.15449), float2(0.22282, -0.45530),
    float2(0.28180, 0.26144), float2(-0.44804, -0.50391), float2(0.43625, -0.02482),
    float2(-0.45473, 0.43456), float2(0.35737, 0.65408), float2(0.43739, 0.60118),
    float2(0.18327, 0.41246), float2(-0.03892, 0.85500), float2(-0.05734, 0.30785)
};

float3 AcesSpanPass(float3 x) { return saturate((x * (2.679 * x + 0.017)) / (x * (2.495 * x + 0.526) + 0.150)); }
float3 HableSpanPass(float3 x) {
    const float A = 0.129, B = 0.469, C = 0.093, D = 0.201, E = 0.025, F = 0.293;
    return ((x * (A * x + C * B) + D * E) / (x * (A * x + B) + D * F)) - E / F;
}
float3 TonemapSpanPass(float3 hdr, float exposure, Texture3D lut, SamplerState s) {
    float3 c = hdr * exposure;
    c = lerp(AcesSpanPass(c), HableSpanPass(c) / HableSpanPass(float3(10.45, 10.41, 10.06)), 0.31);
    c = pow(c, 1.0 / 2.2);
    return lut.Sample(s, c * (31.0 / 32.0) + 0.5 / 32.0).rgb;
}

float3 AcesProbePass(float3 x) { return saturate((x * (2.497 * x + 0.029)) / (x * (2.407 * x + 0.595) + 0.137)); }
float3 HableProbePass(float3 x) {
    const float A = 0.136, B = 0.484, C = 0.110, D = 0.213, E = 0.026, F = 0.314;
    return ((x * (A * x + C * B) + D * E) / (x * (A * x + B) + D * F)) - E / F;
}
float3 TonemapProbePass(float3 hdr, float exposure, Texture3D lut, SamplerState s) {
    float3 c = hdr * exposure;
    c = lerp(AcesProbePass(c), HableProbePass(c) / HableProbePass(float3(10.22, 10.21, 11.45)), 0.38);
    c = pow(c, 1.0 / 2.2);
    return lut.Sample(s, c * (31.0 / 32.0) + 0.5 / 32.0).rgb;
}

static const float2 kPoisson8392[64] = {
    float2(-0.10429, 0.54078), float2(0.00318, -0.65825), float2(-0.33323, -0.61470),
    float2(0.60170, -0.20150), float2(0.07921, -0.13582), float2(-0.87660, -0.41429),
    float2(0.54379, -0.17226), float2(-0.89795, 0.14563), float2(-0.19850, -0.33791),
    float2(-0.87228, -0.30125), float2(-0.39958, 0.76355), float2(-0.07602, 0.53519),
    float2(-0.69010, 0.20240), float2(-0.62993, 0.43441), float2(-0.54005, -0.14577),
    float2(-0.31990, -0.34826), float2(-0.42851, 0.00468), float2(0.58603, 0.02392),
    float2(-0.20980, -0.79986), float2(0.41476, 0.87813), float2(0.46407, 0.73527),
    float2(0.52782, 0.17127), float2(-0.83734, -0.05403), float2(-0.16742, 0.49535),
    float2(-0.16802, 0.32874), float2(0.74926, -0.16594), float2(0.62288, 0.04136),
    float2(0.87248, 0.15874), float2(-0.50992, 0.84534), float2(-0.92113, 0.06729),
    float2(0.26084, 0.93964), float2(0.21395, 0.63569), float2(-0.82074, 0.24270),
    float2(0.78996, 0.15543), float2(0.45205, -0.77796), float2(-0.14362, 0.85320),
    float2(-0.05848, 0.19737), float2(0.14439, -0.23792), float2(0.10106, 0.75116),
    float2(0.73171, -0.35676), float2(0.51063, -0.77163), float2(0.41922, -0.11669),
    float2(-0.36762, 0.35733), float2(0.33187, -0.24786), float2(-0.44737, -0.78035),
    float2(-0.60761, 0.19205), float2(0.26427, 0.68752), float2(-0.57863, 0.38093),
    float2(-0.53749, -0.21034), float2(0.72952, 0.09418), float2(0.17604, -0.28668),
    float2(-0.11530, -0.26138), float2(-0.35060, -0.55878), float2(0.32668, -0.21227),
    float2(-0.21395, 0.31726), float2(-0.82760, -0.44837), float2(0.17818, -0.15335),
    float2(-0.58042, -0.56336), float2(0.00068, -0.78192), float2(0.14291, -0.74975),
    float2(-0.46169, 0.71904), float2(-0.74900, -0.10397), float2(0.39036, -0.06979),
    float2(-0.37030, 0.06155)
};

static const float3 kSsaoKernelBonePass[48] = {
    float3(0.04419, 0.08519, 0.02809),
    float3(-0.06011, 0.07952, 0.01192),
    float3(0.07870, -0.01250, 0.06297),
    float3(0.00670, 0.08963, 0.05134),
    float3(-0.05343, -0.07274, 0.05606),
    float3(-0.09377, 0.00983, 0.05620),
    float3(-0.06718, -0.06562, 0.06474),
    float3(0.08415, 0.07922, 0.02894),
    float3(-0.06280, 0.08600, 0.06546),
    float3(0.08690, -0.05925, 0.07917),
    float3(0.08833, 0.10608, 0.01684),
    float3(-0.11270, 0.09045, 0.02835),
    float3(0.09364, 0.04504, 0.11670),
    float3(0.11645, 0.06159, 0.10103),
    float3(-0.11000, 0.11937, 0.06947),
    float3(-0.13977, -0.09967, 0.07637),
    float3(0.11265, -0.01243, 0.16479),
    float3(0.02610, 0.03266, 0.20874),
    float3(0.15076, 0.01202, 0.16869),
    float3(-0.13452, 0.00103, 0.19998),
    float3(-0.02716, 0.23268, 0.10387),
    float3(-0.17854, 0.19872, 0.05258),
    float3(-0.09902, -0.17613, 0.20671),
    float3(-0.14806, 0.16868, 0.20893),
    float3(0.22819, -0.11492, 0.20087),
    float3(0.20084, -0.22837, 0.16107),
    float3(-0.07884, -0.21882, 0.28008),
    float3(-0.01456, -0.18154, 0.33893),
    float3(0.30101, 0.02398, 0.27176),
    float3(0.20989, 0.28374, 0.24303),
    float3(0.29540, -0.15091, 0.30639),
    float3(-0.46280, -0.08695, 0.06520),
    float3(0.30362, 0.19183, 0.34787),
    float3(-0.48127, -0.11901, 0.17393),
    float3(0.28097, -0.36661, 0.30146),
    float3(-0.34379, 0.45720, 0.08636),
    float3(-0.22470, 0.53851, 0.16450),
    float3(-0.20417, 0.27473, 0.53457),
    float3(0.23889, 0.57729, 0.22505),
    float3(-0.09287, -0.37816, 0.57463),
    float3(0.42499, 0.46362, 0.36065),
    float3(-0.32007, 0.12186, 0.67469),
    float3(0.24326, 0.66130, 0.35514),
    float3(0.20915, -0.64695, 0.46242),
    float3(0.58549, -0.44889, 0.43458),
    float3(0.40666, 0.31469, 0.72767),
    float3(-0.66676, 0.39456, 0.50820),
    float3(0.75127, 0.26503, 0.54084)
};
float SsaoBonePass(float2 uv, float3 viewPos, float3 viewNrm, float2 noiseScale) {
    float3 rv = gNoise.Sample(gPointWrap, uv * noiseScale).xyz * 2.0 - 1.0;
    float3 t = normalize(rv - viewNrm * dot(rv, viewNrm));
    float3x3 tbn = float3x3(t, cross(viewNrm, t), viewNrm);
    float occ = 0.0;
    [unroll]
    for (int i = 0; i < 48; ++i) {
        float3 sp = viewPos + mul(kSsaoKernelBonePass[i], tbn) * 0.4;
        float4 pp = mul(gProj, float4(sp, 1.0));
        float2 suv = pp.xy / pp.w * float2(0.5, -0.5) + 0.5;
        float d = gLinearDepth.SampleLevel(gPointClamp, suv, 0);
        occ += (d <= sp.z - 0.04 ? 1.0 : 0.0) * smoothstep(0.0, 1.0, 0.75 / abs(viewPos.z - d));
    }
    return 1.0 - occ / 48.0;
}

