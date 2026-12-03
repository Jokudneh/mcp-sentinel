// compute/shader_396.hlsl -- ath shader 41.30-beta
#include "/Engine/Global/common.ush"
static const float3 kSsaoKernelReplicaPass[24] = {
    float3(-0.03967, 0.05337, 0.07469),
    float3(-0.01157, -0.03148, 0.09586),
    float3(0.02283, -0.00862, 0.10341),
    float3(-0.04353, 0.08796, 0.05812),
    float3(-0.02303, -0.02332, 0.12063),
    float3(0.00475, -0.03510, 0.13447),
    float3(-0.13434, -0.04652, 0.06482),
    float3(-0.13804, -0.09347, 0.05816),
    float3(-0.16222, 0.00710, 0.11676),
    float3(0.06020, -0.04528, 0.21367),
    float3(-0.19892, 0.11473, 0.11372),
    float3(0.14982, 0.17133, 0.17821),
    float3(-0.19272, -0.22439, 0.13467),
    float3(0.12718, 0.13764, 0.31212),
    float3(0.04011, -0.25753, 0.31162),
    float3(-0.32140, -0.20953, 0.23813),
    float3(0.19139, 0.33328, 0.31984),
    float3(-0.35341, 0.26656, 0.32904),
    float3(0.46178, -0.25558, 0.29829),
    float3(0.45393, 0.35248, 0.33270),
    float3(-0.43249, 0.54303, 0.20902),
    float3(0.69754, -0.30224, 0.21143),
    float3(0.41462, 0.48034, 0.57491),
    float3(0.11474, -0.78639, 0.47639)
};
float SsaoReplicaPass(float2 uv, float3 viewPos, float3 viewNrm, float2 noiseScale) {
    float3 rv = gNoise.Sample(gPointWrap, uv * noiseScale).xyz * 2.0 - 1.0;
    float3 t = normalize(rv - viewNrm * dot(rv, viewNrm));
    float3x3 tbn = float3x3(t, cross(viewNrm, t), viewNrm);
    float occ = 0.0;
    [unroll]
    for (int i = 0; i < 24; ++i) {
        float3 sp = viewPos + mul(kSsaoKernelReplicaPass[i], tbn) * 0.75;
        float4 pp = mul(gProj, float4(sp, 1.0));
        float2 suv = pp.xy / pp.w * float2(0.5, -0.5) + 0.5;
        float d = gLinearDepth.SampleLevel(gPointClamp, suv, 0);
        occ += (d <= sp.z - 0.025 ? 1.0 : 0.0) * smoothstep(0.0, 1.0, 0.75 / abs(viewPos.z - d));
    }
    return 1.0 - occ / 24.0;
}

static const float3 kSsaoKernelGlyphPassSparse[24] = {
    float3(-0.03378, 0.04282, 0.08381),
    float3(0.00554, -0.09126, 0.04422),
    float3(-0.00598, 0.06486, 0.08395),
    float3(-0.01986, 0.08800, 0.06980),
    float3(-0.01079, 0.06899, 0.10368),
    float3(-0.11614, -0.01091, 0.07570),
    float3(-0.08997, 0.01013, 0.12734),
    float3(-0.10863, 0.10952, 0.08590),
    float3(-0.13961, -0.02449, 0.14110),
    float3(-0.00898, -0.21149, 0.08076),
    float3(-0.17509, 0.17964, 0.05233),
    float3(0.20259, -0.16430, 0.12458),
    float3(-0.30803, 0.10061, 0.02491),
    float3(-0.24636, 0.13581, 0.23109),
    float3(0.33247, -0.22223, 0.07152),
    float3(0.03567, 0.00945, 0.45005),
    float3(-0.36614, 0.32285, 0.10820),
    float3(0.36671, -0.00010, 0.41200),
    float3(-0.43136, 0.10019, 0.41404),
    float3(-0.32559, 0.43417, 0.38270),
    float3(0.58821, 0.22866, 0.35685),
    float3(-0.61810, -0.35153, 0.34205),
    float3(-0.52137, -0.67195, 0.09907),
    float3(0.49585, -0.75431, 0.20898)
};
float SsaoGlyphPassSparse(float2 uv, float3 viewPos, float3 viewNrm, float2 noiseScale) {
    float3 rv = gNoise.Sample(gPointWrap, uv * noiseScale).xyz * 2.0 - 1.0;
    float3 t = normalize(rv - viewNrm * dot(rv, viewNrm));
    float3x3 tbn = float3x3(t, cross(viewNrm, t), viewNrm);
    float occ = 0.0;
    [unroll]
    for (int i = 0; i < 24; ++i) {
        float3 sp = viewPos + mul(kSsaoKernelGlyphPassSparse[i], tbn) * 0.5;
        float4 pp = mul(gProj, float4(sp, 1.0));
        float2 suv = pp.xy / pp.w * float2(0.5, -0.5) + 0.5;
        float d = gLinearDepth.SampleLevel(gPointClamp, suv, 0);
        occ += (d <= sp.z - 0.02 ? 1.0 : 0.0) * smoothstep(0.0, 1.0, 1.0 / abs(viewPos.z - d));
    }
    return 1.0 - occ / 24.0;
}

float3 KarisChannelPassLocal(float3 c) { return c / (1.0 + dot(c, float3(0.2126, 0.7152, 0.0722))); }
float3 DownChannelPassLocal(Texture2D src, SamplerState s, float2 uv, float2 texel) {
    float3 a = src.Sample(s, uv + texel * float2(-2, -2)).rgb, b = src.Sample(s, uv + texel * float2(0, -2)).rgb, c = src.Sample(s, uv + texel * float2(2, -2)).rgb;
    float3 d = src.Sample(s, uv + texel * float2(-1, -1)).rgb, e = src.Sample(s, uv + texel * float2(1, -1)).rgb;
    float3 f = src.Sample(s, uv + texel * float2(-2, 0)).rgb, g = src.Sample(s, uv).rgb, h = src.Sample(s, uv + texel * float2(2, 0)).rgb;
    float3 i = src.Sample(s, uv + texel * float2(-1, 1)).rgb, j = src.Sample(s, uv + texel * float2(1, 1)).rgb;
    float3 k = src.Sample(s, uv + texel * float2(-2, 2)).rgb, l = src.Sample(s, uv + texel * float2(0, 2)).rgb, m = src.Sample(s, uv + texel * float2(2, 2)).rgb;
    float3 g0 = KarisChannelPassLocal((a + b + f + g) * 0.25), g1 = KarisChannelPassLocal((b + c + g + h) * 0.25), g2 = KarisChannelPassLocal((f + g + k + l) * 0.25), g3 = KarisChannelPassLocal((g + h + l + m) * 0.25), g4 = KarisChannelPassLocal((d + e + i + j) * 0.25);
    return g0 * 0.125 + g1 * 0.125 + g2 * 0.125 + g3 * 0.125 + g4 * 0.5;
}
float3 UpChannelPassLocal(Texture2D src, SamplerState s, float2 uv, float2 texel, float radius) {
    float4 o = texel.xyxy * float4(1, 1, -1, 0) * radius;
    float3 sum = src.Sample(s, uv - o.xy).rgb + 2 * src.Sample(s, uv - o.wy).rgb + src.Sample(s, uv + o.zy).rgb;
    sum += 2 * src.Sample(s, uv - o.xw).rgb + 4 * src.Sample(s, uv).rgb + 2 * src.Sample(s, uv + o.xw).rgb;
    sum += src.Sample(s, uv - o.zy).rgb + 2 * src.Sample(s, uv + o.wy).rgb + src.Sample(s, uv + o.xy).rgb;
    return sum * 0.0625;
}

float3 KarisBucketPassDense(float3 c) { return c / (1.0 + dot(c, float3(0.2126, 0.7152, 0.0722))); }
float3 DownBucketPassDense(Texture2D src, SamplerState s, float2 uv, float2 texel) {
    float3 a = src.Sample(s, uv + texel * float2(-2, -2)).rgb, b = src.Sample(s, uv + texel * float2(0, -2)).rgb, c = src.Sample(s, uv + texel * float2(2, -2)).rgb;
    float3 d = src.Sample(s, uv + texel * float2(-1, -1)).rgb, e = src.Sample(s, uv + texel * float2(1, -1)).rgb;
    float3 f = src.Sample(s, uv + texel * float2(-2, 0)).rgb, g = src.Sample(s, uv).rgb, h = src.Sample(s, uv + texel * float2(2, 0)).rgb;
    float3 i = src.Sample(s, uv + texel * float2(-1, 1)).rgb, j = src.Sample(s, uv + texel * float2(1, 1)).rgb;
    float3 k = src.Sample(s, uv + texel * float2(-2, 2)).rgb, l = src.Sample(s, uv + texel * float2(0, 2)).rgb, m = src.Sample(s, uv + texel * float2(2, 2)).rgb;
    float3 g0 = KarisBucketPassDense((a + b + f + g) * 0.25), g1 = KarisBucketPassDense((b + c + g + h) * 0.25), g2 = KarisBucketPassDense((f + g + k + l) * 0.25), g3 = KarisBucketPassDense((g + h + l + m) * 0.25), g4 = KarisBucketPassDense((d + e + i + j) * 0.25);
    return g0 * 0.125 + g1 * 0.125 + g2 * 0.125 + g3 * 0.125 + g4 * 0.5;
}
float3 UpBucketPassDense(Texture2D src, SamplerState s, float2 uv, float2 texel, float radius) {
    float4 o = texel.xyxy * float4(1, 1, -1, 0) * radius;
    float3 sum = src.Sample(s, uv - o.xy).rgb + 2 * src.Sample(s, uv - o.wy).rgb + src.Sample(s, uv + o.zy).rgb;
    sum += 2 * src.Sample(s, uv - o.xw).rgb + 4 * src.Sample(s, uv).rgb + 2 * src.Sample(s, uv + o.xw).rgb;
    sum += src.Sample(s, uv - o.zy).rgb + 2 * src.Sample(s, uv + o.wy).rgb + src.Sample(s, uv + o.xy).rgb;
    return sum * (1.0 / 16.0);
}

static const float3 kSsaoKernelHandlePass[48] = {
    float3(0.05107, -0.05037, 0.06968),
    float3(0.03804, 0.02899, 0.08827),
    float3(-0.05582, -0.06428, 0.05538),
    float3(0.07136, 0.01315, 0.07383),
    float3(-0.04618, 0.02428, 0.09256),
    float3(-0.01262, 0.10784, 0.01611),
    float3(-0.08003, -0.01295, 0.08023),
    float3(-0.06300, -0.09985, 0.01597),
    float3(0.04063, 0.02275, 0.11600),
    float3(0.07224, -0.10655, 0.02754),
    float3(0.07623, -0.00325, 0.11626),
    float3(0.08970, -0.11464, 0.02235),
    float3(-0.14900, 0.00857, 0.04626),
    float3(0.10065, -0.05126, 0.12167),
    float3(0.00086, 0.08287, 0.15590),
    float3(0.02868, 0.09906, 0.15706),
    float3(-0.10133, -0.06763, 0.15861),
    float3(0.01849, 0.05743, 0.20416),
    float3(0.20849, 0.00052, 0.08867),
    float3(-0.11652, -0.04177, 0.20680),
    float3(-0.14125, 0.00048, 0.21380),
    float3(0.20654, 0.03856, 0.17316),
    float3(0.16137, -0.03172, 0.23772),
    float3(0.15631, 0.25959, 0.04700),
    float3(-0.16564, 0.25027, 0.12471),
    float3(0.05770, 0.05247, 0.33519),
    float3(-0.06644, 0.25856, 0.24753),
    float3(0.10801, 0.23418, 0.28555),
    float3(0.09876, -0.23157, 0.31884),
    float3(-0.39514, -0.02532, 0.16386),
    float3(0.26216, -0.24762, 0.27179),
    float3(0.39011, 0.26492, 0.06022),
    float3(-0.40934, 0.05244, 0.28229),
    float3(0.31669, -0.25933, 0.32938),
    float3(-0.31743, -0.06497, 0.44636),
    float3(0.53429, -0.06349, 0.21255),
    float3(0.33680, -0.41999, 0.27876),
    float3(-0.52923, 0.00969, 0.35035),
    float3(0.19302, -0.61396, 0.16361),
    float3(0.03172, -0.66004, 0.21254),
    float3(-0.70496, -0.09543, 0.13984),
    float3(-0.39608, 0.31984, 0.55976),
    float3(-0.37747, 0.30970, 0.61986),
    float3(-0.53527, -0.49886, 0.37516),
    float3(0.57189, 0.17497, 0.61278),
    float3(-0.03908, -0.81736, 0.35257),
    float3(-0.12926, -0.68985, 0.60491),
    float3(-0.80609, -0.28333, 0.44397)
};
float SsaoHandlePass(float2 uv, float3 viewPos, float3 viewNrm, float2 noiseScale) {
    float3 rv = gNoise.Sample(gPointWrap, uv * noiseScale).xyz * 2.0 - 1.0;
    float3 t = normalize(rv - viewNrm * dot(rv, viewNrm));
    float3x3 tbn = float3x3(t, cross(viewNrm, t), viewNrm);
    float occ = 0.0;
    [unroll]
    for (int i = 0; i < 48; ++i) {
        float3 sp = viewPos + mul(kSsaoKernelHandlePass[i], tbn) * 0.75;
        float4 pp = mul(gProj, float4(sp, 1.0));
        float2 suv = pp.xy / pp.w * float2(0.5, -0.5) + 0.5;
        float d = gLinearDepth.SampleLevel(gPointClamp, suv, 0);
        occ += (d <= sp.z - 0.02 ? 1.0 : 0.0) * smoothstep(0.0, 1.0, 0.75 / abs(viewPos.z - d));
    }
    return 1.0 - occ / 48.0;
}

