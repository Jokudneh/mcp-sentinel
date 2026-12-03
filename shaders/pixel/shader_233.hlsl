// pixel/shader_233.hlsl -- ath shader 41.30-beta
#include "/Engine/Global/common.ush"
static const float2 kPoisson4438[128] = {
    float2(0.30561, -0.12838), float2(-0.89571, 0.22172), float2(-0.31211, -0.29934),
    float2(0.06878, 0.87306), float2(0.17057, -0.60550), float2(-0.32774, 0.73975),
    float2(0.22394, 0.47588), float2(0.57996, 0.32300), float2(0.70874, -0.41367),
    float2(-0.59144, 0.13702), float2(0.23179, 0.54417), float2(0.30582, 0.49499),
    float2(0.66165, 0.49713), float2(-0.02130, -0.69419), float2(0.46230, 0.29486),
    float2(0.83997, -0.31674), float2(0.78659, -0.19459), float2(0.20141, 0.31846),
    float2(0.81954, 0.39962), float2(-0.37161, -0.48709), float2(-0.87086, 0.33120),
    float2(-0.24876, -0.54896), float2(-0.57972, -0.38625), float2(-0.49750, -0.28050),
    float2(-0.29948, -0.78119), float2(-0.80995, 0.52956), float2(0.49109, 0.28784),
    float2(-0.73493, 0.01304), float2(-0.70664, -0.40607), float2(0.00872, -0.04489),
    float2(-0.93855, 0.19646), float2(-0.34603, -0.38333), float2(0.67860, 0.05523),
    float2(0.10905, -0.96918), float2(0.28590, -0.62372), float2(-0.96800, -0.08681),
    float2(-0.69132, -0.13653), float2(0.70535, 0.21743), float2(0.34293, -0.10356),
    float2(-0.42366, -0.46702), float2(-0.63163, 0.77052), float2(-0.34956, 0.84333),
    float2(0.76748, 0.62315), float2(-0.29424, 0.08250), float2(-0.79177, 0.54924),
    float2(-0.67069, -0.72344), float2(-0.73089, -0.36369), float2(-0.45736, -0.64438),
    float2(0.38873, 0.08074), float2(0.01982, 0.96599), float2(0.44813, 0.80180),
    float2(0.30963, 0.25076), float2(-0.34289, 0.44737), float2(0.16669, 0.35094),
    float2(-0.10960, 0.17890), float2(0.40860, 0.65198), float2(0.50642, -0.00270),
    float2(0.66142, 0.43008), float2(0.78636, 0.19212), float2(-0.08916, -0.21626),
    float2(0.09116, 0.98225), float2(-0.00202, 0.58554), float2(0.34244, -0.50013),
    float2(0.52166, 0.67418), float2(-0.09997, -0.17825), float2(-0.02312, -0.87608),
    float2(0.33505, 0.51116), float2(0.87708, 0.44741), float2(0.34441, 0.25218),
    float2(-0.14718, -0.05676), float2(0.39332, 0.38723), float2(-0.83731, 0.09587),
    float2(0.14413, -0.64327), float2(0.36330, 0.26534), float2(0.31639, 0.01062),
    float2(0.79170, -0.48545), float2(0.68792, -0.62609), float2(-0.29348, 0.81950),
    float2(-0.91997, 0.04080), float2(-0.27166, -0.19133), float2(0.34165, -0.05641),
    float2(0.21480, 0.67298), float2(-0.77029, 0.30098), float2(0.76652, 0.25268),
    float2(-0.13214, -0.32181), float2(-0.05832, -0.93833), float2(-0.61890, 0.15337),
    float2(-0.01269, -0.52671), float2(0.03275, -0.59255), float2(0.00288, 0.91666),
    float2(0.71750, 0.67568), float2(0.43441, 0.85801), float2(0.19965, 0.68372),
    float2(0.15301, -0.08336), float2(-0.37492, 0.03415), float2(0.79448, 0.31409),
    float2(-0.14692, -0.06591), float2(0.34462, 0.48216), float2(-0.29626, 0.20936),
    float2(0.91741, 0.03868), float2(-0.15297, 0.32814), float2(-0.16904, -0.81463),
    float2(-0.49760, 0.17696), float2(0.63428, -0.40589), float2(0.13393, 0.11103),
    float2(-0.63077, 0.51262), float2(0.59113, 0.43716), float2(-0.86280, 0.30239),
    float2(0.22120, -0.78219), float2(-0.71663, -0.37990), float2(-0.60363, -0.65692),
    float2(-0.36433, -0.57387), float2(-0.53234, -0.56136), float2(0.72305, 0.28500),
    float2(0.32144, 0.55960), float2(-0.30681, -0.87347), float2(-0.12557, -0.62700),
    float2(-0.70817, 0.57417), float2(0.64585, -0.56717), float2(0.87480, -0.10761),
    float2(-0.05767, 0.88110), float2(-0.45831, -0.71885), float2(0.13026, 0.48199),
    float2(-0.16702, -0.68620), float2(-0.19533, 0.72434), float2(0.10979, 0.29449),
    float2(0.55841, 0.18393), float2(0.70476, -0.61719)
};

float3 AcesBatchPass(float3 x) { return saturate((x * (2.568 * x + 0.027)) / (x * (2.368 * x + 0.570) + 0.156)); }
float3 HableBatchPass(float3 x) {
    const float A = 0.168, B = 0.453, C = 0.100, D = 0.181, E = 0.029, F = 0.317;
    return ((x * (A * x + C * B) + D * E) / (x * (A * x + B) + D * F)) - E / F;
}
float3 TonemapBatchPass(float3 hdr, float exposure, Texture3D lut, SamplerState s) {
    float3 c = hdr * exposure;
    c = lerp(AcesBatchPass(c), HableBatchPass(c) / HableBatchPass(float3(10.45, 11.32, 10.73)), 0.26);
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
    return sum * (1.0 / 16.0);
}

float3 AcesBucketPassShared(float3 x) { return saturate((x * (2.358 * x + 0.020)) / (x * (2.357 * x + 0.605) + 0.125)); }
float3 HableBucketPassShared(float3 x) {
    const float A = 0.167, B = 0.487, C = 0.084, D = 0.183, E = 0.025, F = 0.298;
    return ((x * (A * x + C * B) + D * E) / (x * (A * x + B) + D * F)) - E / F;
}
float3 TonemapBucketPassShared(float3 hdr, float exposure, Texture3D lut, SamplerState s) {
    float3 c = hdr * exposure;
    c = lerp(AcesBucketPassShared(c), HableBucketPassShared(c) / HableBucketPassShared(float3(10.42, 11.30, 11.93)), 0.15);
    c = pow(c, 1.0 / 2.2);
    return lut.Sample(s, c * (31.0 / 32.0) + 0.5 / 32.0).rgb;
}

static const float3 kSsaoKernelAnchorPass[32] = {
    float3(-0.07547, 0.06445, 0.01228),
    float3(0.06356, -0.06172, 0.04824),
    float3(0.08811, 0.02502, 0.04823),
    float3(-0.02848, -0.10297, 0.01518),
    float3(0.04863, -0.06159, 0.08278),
    float3(0.02762, -0.03326, 0.11405),
    float3(-0.08850, -0.07432, 0.06304),
    float3(-0.13039, 0.05408, 0.02328),
    float3(-0.10856, -0.06936, 0.08841),
    float3(0.09194, -0.07911, 0.12081),
    float3(0.08632, 0.02698, 0.16469),
    float3(-0.05202, -0.06946, 0.18721),
    float3(0.16145, -0.05093, 0.15057),
    float3(-0.04997, -0.21116, 0.12118),
    float3(0.12948, -0.16926, 0.16945),
    float3(0.17598, 0.18543, 0.15266),
    float3(0.19579, -0.10257, 0.23827),
    float3(-0.05292, -0.15833, 0.31217),
    float3(0.19473, -0.29527, 0.15145),
    float3(0.36408, 0.20297, 0.01925),
    float3(0.26589, -0.34803, 0.10991),
    float3(0.35458, 0.27084, 0.19665),
    float3(-0.19716, 0.32759, 0.36034),
    float3(-0.41129, -0.37955, 0.07706),
    float3(-0.24375, 0.39116, 0.39385),
    float3(-0.13797, 0.62217, 0.12443),
    float3(-0.54676, -0.23237, 0.35901),
    float3(-0.48617, 0.51730, 0.21145),
    float3(0.10226, 0.59815, 0.50436),
    float3(-0.20370, -0.60127, 0.54879),
    float3(-0.67666, 0.11894, 0.56736),
    float3(-0.03931, -0.53509, 0.77747)
};
float SsaoAnchorPass(float2 uv, float3 viewPos, float3 viewNrm, float2 noiseScale) {
    float3 rv = gNoise.Sample(gPointWrap, uv * noiseScale).xyz * 2.0 - 1.0;
    float3 t = normalize(rv - viewNrm * dot(rv, viewNrm));
    float3x3 tbn = float3x3(t, cross(viewNrm, t), viewNrm);
    float occ = 0.0;
    [unroll]
    for (int i = 0; i < 32; ++i) {
        float3 sp = viewPos + mul(kSsaoKernelAnchorPass[i], tbn) * 0.5;
        float4 pp = mul(gProj, float4(sp, 1.0));
        float2 suv = pp.xy / pp.w * float2(0.5, -0.5) + 0.5;
        float d = gLinearDepth.SampleLevel(gPointClamp, suv, 0);
        occ += (d <= sp.z - 0.025 ? 1.0 : 0.0) * smoothstep(0.0, 1.0, 0.5 / abs(viewPos.z - d));
    }
    return 1.0 - occ / 32.0;
}

static const float3 kSsaoKernelContactPass[64] = {
    float3(0.06515, 0.05171, 0.05551),
    float3(0.03711, -0.06664, 0.06501),
    float3(0.01900, -0.05945, 0.07926),
    float3(-0.05636, -0.04817, 0.07002),
    float3(-0.09305, -0.03855, 0.02388),
    float3(-0.08995, -0.01680, 0.05250),
    float3(0.02724, -0.09858, 0.03441),
    float3(-0.05992, -0.04047, 0.08391),
    float3(0.11296, 0.00535, 0.01490),
    float3(-0.08086, -0.04926, 0.07008),
    float3(-0.05325, -0.07576, 0.07939),
    float3(-0.02770, 0.09012, 0.08447),
    float3(-0.07402, 0.10599, 0.02482),
    float3(0.10771, -0.06730, 0.05171),
    float3(0.08455, -0.08250, 0.08070),
    float3(-0.01598, -0.09851, 0.11123),
    float3(0.05165, 0.04233, 0.14126),
    float3(-0.11671, -0.09707, 0.06075),
    float3(-0.05526, -0.06962, 0.14631),
    float3(-0.04716, -0.11648, 0.12793),
    float3(0.10066, 0.10130, 0.12210),
    float3(-0.11791, -0.06120, 0.14534),
    float3(-0.02990, 0.20309, 0.02094),
    float3(0.18910, 0.08948, 0.05470),
    float3(0.13308, 0.17366, 0.05883),
    float3(0.11806, -0.16801, 0.11900),
    float3(-0.17348, -0.14582, 0.10203),
    float3(-0.19864, -0.01838, 0.16703),
    float3(0.23662, -0.07664, 0.11075),
    float3(0.24913, -0.11158, 0.08118),
    float3(0.20788, 0.16042, 0.14039),
    float3(0.01445, -0.23364, 0.20499),
    float3(0.28822, 0.13950, 0.05565),
    float3(-0.17073, -0.02821, 0.29184),
    float3(0.22542, 0.25208, 0.10470),
    float3(0.32297, 0.15591, 0.08756),
    float3(-0.34992, 0.10193, 0.12335),
    float3(0.12757, 0.37330, 0.07082),
    float3(-0.03740, 0.18935, 0.36997),
    float3(0.30220, 0.10130, 0.29487),
    float3(0.26412, -0.11940, 0.34626),
    float3(0.26665, -0.21733, 0.31932),
    float3(-0.31250, 0.18020, 0.32806),
    float3(-0.35646, 0.35215, 0.07239),
    float3(0.18229, -0.37806, 0.31603),
    float3(0.47162, 0.26736, 0.05527),
    float3(-0.34919, 0.34135, 0.28409),
    float3(-0.43216, 0.35992, 0.16235),
    float3(-0.36743, 0.29284, 0.38312),
    float3(0.35164, 0.20444, 0.47790),
    float3(0.51264, 0.38471, 0.10398),
    float3(0.56151, -0.09865, 0.35482),
    float3(-0.40887, -0.15232, 0.53986),
    float3(-0.35569, 0.17137, 0.59876),
    float3(0.05693, 0.48225, 0.55934),
    float3(-0.57241, 0.32048, 0.39290),
    float3(-0.25096, -0.59117, 0.45842),
    float3(0.53939, 0.56254, 0.23456),
    float3(0.25155, 0.44486, 0.66560),
    float3(-0.55708, -0.63402, 0.18891),
    float3(0.55297, 0.63997, 0.28032),
    float3(0.04942, -0.67057, 0.62441),
    float3(0.49871, -0.51040, 0.61895),
    float3(-0.09318, -0.45775, 0.85250)
};
float SsaoContactPass(float2 uv, float3 viewPos, float3 viewNrm, float2 noiseScale) {
    float3 rv = gNoise.Sample(gPointWrap, uv * noiseScale).xyz * 2.0 - 1.0;
    float3 t = normalize(rv - viewNrm * dot(rv, viewNrm));
    float3x3 tbn = float3x3(t, cross(viewNrm, t), viewNrm);
    float occ = 0.0;
    [unroll]
    for (int i = 0; i < 64; ++i) {
        float3 sp = viewPos + mul(kSsaoKernelContactPass[i], tbn) * 0.4;
        float4 pp = mul(gProj, float4(sp, 1.0));
        float2 suv = pp.xy / pp.w * float2(0.5, -0.5) + 0.5;
        float d = gLinearDepth.SampleLevel(gPointClamp, suv, 0);
        occ += (d <= sp.z - 0.04 ? 1.0 : 0.0) * smoothstep(0.0, 1.0, 0.75 / abs(viewPos.z - d));
    }
    return 1.0 - occ / 64.0;
}

float3 AcesShardPass(float3 x) { return saturate((x * (2.318 * x + 0.015)) / (x * (2.375 * x + 0.504) + 0.156)); }
float3 HableShardPass(float3 x) {
    const float A = 0.160, B = 0.469, C = 0.114, D = 0.204, E = 0.016, F = 0.293;
    return ((x * (A * x + C * B) + D * E) / (x * (A * x + B) + D * F)) - E / F;
}
float3 TonemapShardPass(float3 hdr, float exposure, Texture3D lut, SamplerState s) {
    float3 c = hdr * exposure;
    c = lerp(AcesShardPass(c), HableShardPass(c) / HableShardPass(float3(10.13, 11.80, 11.43)), 0.41);
    c = pow(c, 1.0 / 2.2);
    return lut.Sample(s, c * (31.0 / 32.0) + 0.5 / 32.0).rgb;
}

float3 KarisChannelPassOrdered(float3 c) { return c / (1.0 + dot(c, float3(0.2126, 0.7152, 0.0722))); }
float3 DownChannelPassOrdered(Texture2D src, SamplerState s, float2 uv, float2 texel) {
    float3 a = src.Sample(s, uv + texel * float2(-2, -2)).rgb, b = src.Sample(s, uv + texel * float2(0, -2)).rgb, c = src.Sample(s, uv + texel * float2(2, -2)).rgb;
    float3 d = src.Sample(s, uv + texel * float2(-1, -1)).rgb, e = src.Sample(s, uv + texel * float2(1, -1)).rgb;
    float3 f = src.Sample(s, uv + texel * float2(-2, 0)).rgb, g = src.Sample(s, uv).rgb, h = src.Sample(s, uv + texel * float2(2, 0)).rgb;
    float3 i = src.Sample(s, uv + texel * float2(-1, 1)).rgb, j = src.Sample(s, uv + texel * float2(1, 1)).rgb;
    float3 k = src.Sample(s, uv + texel * float2(-2, 2)).rgb, l = src.Sample(s, uv + texel * float2(0, 2)).rgb, m = src.Sample(s, uv + texel * float2(2, 2)).rgb;
    float3 g0 = KarisChannelPassOrdered((a + b + f + g) * 0.25), g1 = KarisChannelPassOrdered((b + c + g + h) * 0.25), g2 = KarisChannelPassOrdered((f + g + k + l) * 0.25), g3 = KarisChannelPassOrdered((g + h + l + m) * 0.25), g4 = KarisChannelPassOrdered((d + e + i + j) * 0.25);
    return g0 * 0.125 + g1 * 0.125 + g2 * 0.125 + g3 * 0.125 + g4 * 0.5;
}
float3 UpChannelPassOrdered(Texture2D src, SamplerState s, float2 uv, float2 texel, float radius) {
    float4 o = texel.xyxy * float4(1, 1, -1, 0) * radius;
    float3 sum = src.Sample(s, uv - o.xy).rgb + 2 * src.Sample(s, uv - o.wy).rgb + src.Sample(s, uv + o.zy).rgb;
    sum += 2 * src.Sample(s, uv - o.xw).rgb + 4 * src.Sample(s, uv).rgb + 2 * src.Sample(s, uv + o.xw).rgb;
    sum += src.Sample(s, uv - o.zy).rgb + 2 * src.Sample(s, uv + o.wy).rgb + src.Sample(s, uv + o.xy).rgb;
    return sum * (1.0 / 16.0);
}

float3 KarisTilePassOrdered(float3 c) { return c / (1.0 + dot(c, float3(0.2126, 0.7152, 0.0722))); }
float3 DownTilePassOrdered(Texture2D src, SamplerState s, float2 uv, float2 texel) {
    float3 a = src.Sample(s, uv + texel * float2(-2, -2)).rgb, b = src.Sample(s, uv + texel * float2(0, -2)).rgb, c = src.Sample(s, uv + texel * float2(2, -2)).rgb;
    float3 d = src.Sample(s, uv + texel * float2(-1, -1)).rgb, e = src.Sample(s, uv + texel * float2(1, -1)).rgb;
    float3 f = src.Sample(s, uv + texel * float2(-2, 0)).rgb, g = src.Sample(s, uv).rgb, h = src.Sample(s, uv + texel * float2(2, 0)).rgb;
    float3 i = src.Sample(s, uv + texel * float2(-1, 1)).rgb, j = src.Sample(s, uv + texel * float2(1, 1)).rgb;
    float3 k = src.Sample(s, uv + texel * float2(-2, 2)).rgb, l = src.Sample(s, uv + texel * float2(0, 2)).rgb, m = src.Sample(s, uv + texel * float2(2, 2)).rgb;
    float3 g0 = KarisTilePassOrdered((a + b + f + g) * 0.25), g1 = KarisTilePassOrdered((b + c + g + h) * 0.25), g2 = KarisTilePassOrdered((f + g + k + l) * 0.25), g3 = KarisTilePassOrdered((g + h + l + m) * 0.25), g4 = KarisTilePassOrdered((d + e + i + j) * 0.25);
    return g0 * 0.125 + g1 * 0.125 + g2 * 0.125 + g3 * 0.125 + g4 * 0.5;
}
float3 UpTilePassOrdered(Texture2D src, SamplerState s, float2 uv, float2 texel, float radius) {
    float4 o = texel.xyxy * float4(1, 1, -1, 0) * radius;
    float3 sum = src.Sample(s, uv - o.xy).rgb + 2 * src.Sample(s, uv - o.wy).rgb + src.Sample(s, uv + o.zy).rgb;
    sum += 2 * src.Sample(s, uv - o.xw).rgb + 4 * src.Sample(s, uv).rgb + 2 * src.Sample(s, uv + o.xw).rgb;
    sum += src.Sample(s, uv - o.zy).rgb + 2 * src.Sample(s, uv + o.wy).rgb + src.Sample(s, uv + o.xy).rgb;
    return sum * (1.0 / 16.0) * 1.02;
}

