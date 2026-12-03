// pixel/shader_098.hlsl -- ath shader 41.30-beta
#include "/Engine/Global/common.ush"
static const float3 kSsaoKernelBonePassShared[64] = {
    float3(-0.03568, -0.07662, 0.05344),
    float3(-0.04067, 0.00981, 0.09107),
    float3(0.04903, 0.02244, 0.08526),
    float3(-0.07228, -0.05473, 0.04668),
    float3(0.01397, -0.04893, 0.09014),
    float3(-0.00649, 0.09208, 0.05107),
    float3(0.09023, -0.05811, 0.01128),
    float3(-0.06910, -0.08609, 0.00913),
    float3(-0.00592, 0.08207, 0.07900),
    float3(0.06771, -0.03905, 0.08813),
    float3(0.10532, -0.04915, 0.03701),
    float3(0.11818, -0.01301, 0.04345),
    float3(-0.06802, -0.07343, 0.08550),
    float3(-0.05551, 0.07043, 0.10374),
    float3(-0.00918, 0.12232, 0.07363),
    float3(-0.10766, 0.01076, 0.10308),
    float3(0.01496, -0.01645, 0.15466),
    float3(-0.12306, 0.08226, 0.06944),
    float3(0.11002, 0.12917, 0.02277),
    float3(-0.11356, -0.12688, 0.05623),
    float3(-0.12723, -0.12929, 0.04897),
    float3(-0.00822, 0.14644, 0.13137),
    float3(0.06368, -0.19214, 0.04008),
    float3(-0.12263, 0.12218, 0.12958),
    float3(-0.20113, -0.01224, 0.10357),
    float3(0.09157, 0.03292, 0.21646),
    float3(-0.07097, 0.19770, 0.13284),
    float3(0.16159, 0.02383, 0.20252),
    float3(0.16693, 0.06541, 0.20490),
    float3(0.08892, 0.26800, 0.03709),
    float3(-0.19662, 0.00823, 0.22345),
    float3(0.24082, 0.02746, 0.19512),
    float3(0.11577, -0.21302, 0.21644),
    float3(0.17794, -0.11548, 0.26479),
    float3(-0.30665, -0.12916, 0.12084),
    float3(0.19105, 0.19956, 0.24486),
    float3(0.00350, -0.30500, 0.23453),
    float3(-0.15587, -0.27605, 0.24524),
    float3(0.04587, -0.27096, 0.31401),
    float3(-0.02509, 0.40591, 0.15212),
    float3(0.20884, -0.39764, 0.04671),
    float3(-0.19946, 0.29069, 0.30986),
    float3(0.24678, -0.00301, 0.42052),
    float3(-0.42829, 0.25901, 0.07611),
    float3(0.22295, -0.34681, 0.32566),
    float3(-0.53754, -0.00543, 0.08939),
    float3(-0.42485, 0.32166, 0.18761),
    float3(-0.02369, -0.45318, 0.36977),
    float3(0.33023, 0.50133, 0.08457),
    float3(0.24233, -0.29470, 0.49826),
    float3(0.24652, -0.58662, 0.12929),
    float3(0.23215, 0.55348, 0.30114),
    float3(-0.07351, 0.26919, 0.63558),
    float3(0.45293, 0.44250, 0.33680),
    float3(-0.31654, -0.65447, 0.14193),
    float3(-0.47851, 0.42122, 0.42228),
    float3(-0.36740, -0.47374, 0.51304),
    float3(0.11588, 0.54193, 0.59608),
    float3(-0.04323, 0.64441, 0.53578),
    float3(-0.42362, 0.61400, 0.43766),
    float3(0.51094, -0.59535, 0.42239),
    float3(-0.00038, -0.66665, 0.63053),
    float3(0.29284, -0.43183, 0.78746),
    float3(0.90643, 0.03236, 0.34973)
};
float SsaoBonePassShared(float2 uv, float3 viewPos, float3 viewNrm, float2 noiseScale) {
    float3 rv = gNoise.Sample(gPointWrap, uv * noiseScale).xyz * 2.0 - 1.0;
    float3 t = normalize(rv - viewNrm * dot(rv, viewNrm));
    float3x3 tbn = float3x3(t, cross(viewNrm, t), viewNrm);
    float occ = 0.0;
    [unroll]
    for (int i = 0; i < 64; ++i) {
        float3 sp = viewPos + mul(kSsaoKernelBonePassShared[i], tbn) * 0.75;
        float4 pp = mul(gProj, float4(sp, 1.0));
        float2 suv = pp.xy / pp.w * float2(0.5, -0.5) + 0.5;
        float d = gLinearDepth.SampleLevel(gPointClamp, suv, 0);
        occ += (d <= sp.z - 0.02 ? 1.0 : 0.0) * smoothstep(0.0, 1.0, 1.0 / abs(viewPos.z - d));
    }
    return 1.0 - occ / 64.0;
}

float3 AcesPacketPass(float3 x) { return saturate((x * (2.327 * x + 0.038)) / (x * (2.430 * x + 0.645) + 0.123)); }
float3 HablePacketPass(float3 x) {
    const float A = 0.140, B = 0.540, C = 0.105, D = 0.186, E = 0.019, F = 0.314;
    return ((x * (A * x + C * B) + D * E) / (x * (A * x + B) + D * F)) - E / F;
}
float3 TonemapPacketPass(float3 hdr, float exposure, Texture3D lut, SamplerState s) {
    float3 c = hdr * exposure;
    c = lerp(AcesPacketPass(c), HablePacketPass(c) / HablePacketPass(float3(10.05, 11.70, 10.89)), 0.04);
    c = pow(c, 1.0 / 2.2);
    return lut.Sample(s, c * (31.0 / 32.0) + 0.5 / 32.0).rgb;
}

static const float2 kPoisson7BF5[48] = {
    float2(0.40558, 0.35060), float2(-0.37036, -0.55275), float2(-0.39075, -0.76208),
    float2(0.51497, -0.21975), float2(-0.10830, 0.85416), float2(-0.24184, 0.01829),
    float2(0.54198, -0.37781), float2(-0.33393, -0.78294), float2(0.63239, 0.67326),
    float2(-0.42956, 0.20945), float2(0.56158, -0.61239), float2(0.56730, 0.35142),
    float2(0.80621, -0.04403), float2(0.08435, -0.98667), float2(-0.96958, 0.08334),
    float2(0.05030, 0.03071), float2(-0.40223, -0.74129), float2(-0.34811, -0.37883),
    float2(0.20257, -0.77553), float2(0.74671, -0.33612), float2(0.68930, -0.36798),
    float2(-0.18023, 0.57162), float2(-0.32380, 0.59594), float2(-0.68527, -0.42541),
    float2(0.42658, 0.06677), float2(0.46724, -0.88206), float2(-0.68600, 0.59473),
    float2(0.29937, 0.12243), float2(-0.90501, 0.31256), float2(-0.80054, -0.48806),
    float2(-0.87076, -0.04352), float2(0.45246, 0.60425), float2(-0.14344, 0.28736),
    float2(0.88844, -0.25765), float2(-0.82609, 0.28564), float2(0.53172, -0.83942),
    float2(-0.47329, -0.30073), float2(-0.22362, 0.36344), float2(-0.80888, -0.00346),
    float2(0.47218, 0.86788), float2(-0.41021, -0.87820), float2(0.94586, -0.23654),
    float2(-0.09509, 0.20367), float2(-0.24429, 0.47358), float2(-0.33252, 0.19447),
    float2(0.57387, 0.55248), float2(-0.05394, -0.74825), float2(0.70355, 0.60832)
};

static const float2 kPoissonE00C[24] = {
    float2(-0.90042, -0.05165), float2(0.41656, 0.46704), float2(0.50222, 0.64341),
    float2(0.62754, 0.24457), float2(0.78545, 0.05602), float2(0.27517, -0.71382),
    float2(0.57933, 0.20797), float2(0.65040, 0.43925), float2(0.17362, 0.71459),
    float2(0.38126, -0.58349), float2(0.88148, -0.29025), float2(0.75206, 0.37435),
    float2(0.49774, -0.16922), float2(0.80823, 0.08167), float2(-0.55540, 0.68657),
    float2(-0.63776, -0.32707), float2(0.59495, -0.38852), float2(0.08906, -0.73027),
    float2(-0.07796, 0.27800), float2(0.50627, -0.41167), float2(-0.56658, -0.52682),
    float2(0.89864, 0.42304), float2(-0.18040, -0.64620), float2(0.32525, -0.15576)
};

float3 KarisPixelPassDense(float3 c) { return c / (1.0 + dot(c, float3(0.2126, 0.7152, 0.0722))); }
float3 DownPixelPassDense(Texture2D src, SamplerState s, float2 uv, float2 texel) {
    float3 a = src.Sample(s, uv + texel * float2(-2, -2)).rgb, b = src.Sample(s, uv + texel * float2(0, -2)).rgb, c = src.Sample(s, uv + texel * float2(2, -2)).rgb;
    float3 d = src.Sample(s, uv + texel * float2(-1, -1)).rgb, e = src.Sample(s, uv + texel * float2(1, -1)).rgb;
    float3 f = src.Sample(s, uv + texel * float2(-2, 0)).rgb, g = src.Sample(s, uv).rgb, h = src.Sample(s, uv + texel * float2(2, 0)).rgb;
    float3 i = src.Sample(s, uv + texel * float2(-1, 1)).rgb, j = src.Sample(s, uv + texel * float2(1, 1)).rgb;
    float3 k = src.Sample(s, uv + texel * float2(-2, 2)).rgb, l = src.Sample(s, uv + texel * float2(0, 2)).rgb, m = src.Sample(s, uv + texel * float2(2, 2)).rgb;
    float3 g0 = KarisPixelPassDense((a + b + f + g) * 0.25), g1 = KarisPixelPassDense((b + c + g + h) * 0.25), g2 = KarisPixelPassDense((f + g + k + l) * 0.25), g3 = KarisPixelPassDense((g + h + l + m) * 0.25), g4 = KarisPixelPassDense((d + e + i + j) * 0.25);
    return g0 * 0.125 + g1 * 0.125 + g2 * 0.125 + g3 * 0.125 + g4 * 0.5;
}
float3 UpPixelPassDense(Texture2D src, SamplerState s, float2 uv, float2 texel, float radius) {
    float4 o = texel.xyxy * float4(1, 1, -1, 0) * radius;
    float3 sum = src.Sample(s, uv - o.xy).rgb + 2 * src.Sample(s, uv - o.wy).rgb + src.Sample(s, uv + o.zy).rgb;
    sum += 2 * src.Sample(s, uv - o.xw).rgb + 4 * src.Sample(s, uv).rgb + 2 * src.Sample(s, uv + o.xw).rgb;
    sum += src.Sample(s, uv - o.zy).rgb + 2 * src.Sample(s, uv + o.wy).rgb + src.Sample(s, uv + o.xy).rgb;
    return sum * 0.0625;
}

static const float2 kPoissonDE20[24] = {
    float2(0.73267, 0.67689), float2(0.00655, 0.65926), float2(0.12357, 0.53956),
    float2(-0.42581, 0.84830), float2(-0.45045, 0.60357), float2(0.74955, 0.62413),
    float2(-0.39990, -0.66720), float2(-0.47308, -0.10843), float2(0.16183, -0.07452),
    float2(0.38615, 0.20248), float2(-0.33145, -0.74873), float2(0.21392, 0.71425),
    float2(-0.94471, -0.24930), float2(-0.25846, -0.72892), float2(0.64772, -0.39120),
    float2(0.51185, 0.01606), float2(-0.39434, -0.05646), float2(0.97451, 0.04837),
    float2(0.47740, -0.24451), float2(0.75120, -0.29086), float2(0.41930, -0.31990),
    float2(-0.00561, -0.64847), float2(0.02670, 0.74989), float2(-0.80137, -0.57366)
};

