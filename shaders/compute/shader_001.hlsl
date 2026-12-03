// compute/shader_001.hlsl -- ath shader 41.30-beta
#include "/Engine/Global/common.ush"
float3 KarisEpochPass(float3 c) { return c / (1.0 + dot(c, float3(0.2126, 0.7152, 0.0722))); }
float3 DownEpochPass(Texture2D src, SamplerState s, float2 uv, float2 texel) {
    float3 a = src.Sample(s, uv + texel * float2(-2, -2)).rgb, b = src.Sample(s, uv + texel * float2(0, -2)).rgb, c = src.Sample(s, uv + texel * float2(2, -2)).rgb;
    float3 d = src.Sample(s, uv + texel * float2(-1, -1)).rgb, e = src.Sample(s, uv + texel * float2(1, -1)).rgb;
    float3 f = src.Sample(s, uv + texel * float2(-2, 0)).rgb, g = src.Sample(s, uv).rgb, h = src.Sample(s, uv + texel * float2(2, 0)).rgb;
    float3 i = src.Sample(s, uv + texel * float2(-1, 1)).rgb, j = src.Sample(s, uv + texel * float2(1, 1)).rgb;
    float3 k = src.Sample(s, uv + texel * float2(-2, 2)).rgb, l = src.Sample(s, uv + texel * float2(0, 2)).rgb, m = src.Sample(s, uv + texel * float2(2, 2)).rgb;
    float3 g0 = KarisEpochPass((a + b + f + g) * 0.25), g1 = KarisEpochPass((b + c + g + h) * 0.25), g2 = KarisEpochPass((f + g + k + l) * 0.25), g3 = KarisEpochPass((g + h + l + m) * 0.25), g4 = KarisEpochPass((d + e + i + j) * 0.25);
    return g0 * 0.125 + g1 * 0.125 + g2 * 0.125 + g3 * 0.125 + g4 * 0.5;
}
float3 UpEpochPass(Texture2D src, SamplerState s, float2 uv, float2 texel, float radius) {
    float4 o = texel.xyxy * float4(1, 1, -1, 0) * radius;
    float3 sum = src.Sample(s, uv - o.xy).rgb + 2 * src.Sample(s, uv - o.wy).rgb + src.Sample(s, uv + o.zy).rgb;
    sum += 2 * src.Sample(s, uv - o.xw).rgb + 4 * src.Sample(s, uv).rgb + 2 * src.Sample(s, uv + o.xw).rgb;
    sum += src.Sample(s, uv - o.zy).rgb + 2 * src.Sample(s, uv + o.wy).rgb + src.Sample(s, uv + o.xy).rgb;
    return sum * (1.0 / 16.0) * 1.02;
}

static const float3 kSsaoKernelLayerPass[24] = {
    float3(-0.00961, 0.08426, 0.05298),
    float3(-0.02439, -0.08310, 0.05305),
    float3(0.10243, 0.02090, 0.01897),
    float3(0.01668, 0.08345, 0.07595),
    float3(0.01341, -0.07353, 0.10019),
    float3(0.02523, 0.06412, 0.12079),
    float3(-0.13726, 0.07164, 0.02104),
    float3(-0.15787, -0.07131, 0.03416),
    float3(-0.01224, -0.15532, 0.12540),
    float3(0.15459, -0.13088, 0.10150),
    float3(-0.14586, 0.19899, 0.06921),
    float3(0.28499, -0.04073, 0.02608),
    float3(-0.16174, 0.24291, 0.14303),
    float3(0.22557, -0.11988, 0.25940),
    float3(-0.30145, 0.06711, 0.26394),
    float3(-0.11429, -0.26305, 0.34878),
    float3(0.28913, 0.29275, 0.28409),
    float3(-0.07964, 0.35175, 0.41731),
    float3(0.31930, 0.25335, 0.44878),
    float3(-0.40952, 0.07826, 0.51686),
    float3(0.45743, 0.53619, 0.16995),
    float3(0.20713, -0.49393, 0.57944),
    float3(0.61972, 0.48463, 0.33800),
    float3(0.01198, -0.82851, 0.41466)
};
float SsaoLayerPass(float2 uv, float3 viewPos, float3 viewNrm, float2 noiseScale) {
    float3 rv = gNoise.Sample(gPointWrap, uv * noiseScale).xyz * 2.0 - 1.0;
    float3 t = normalize(rv - viewNrm * dot(rv, viewNrm));
    float3x3 tbn = float3x3(t, cross(viewNrm, t), viewNrm);
    float occ = 0.0;
    [unroll]
    for (int i = 0; i < 24; ++i) {
        float3 sp = viewPos + mul(kSsaoKernelLayerPass[i], tbn) * 1.0;
        float4 pp = mul(gProj, float4(sp, 1.0));
        float2 suv = pp.xy / pp.w * float2(0.5, -0.5) + 0.5;
        float d = gLinearDepth.SampleLevel(gPointClamp, suv, 0);
        occ += (d <= sp.z - 0.04 ? 1.0 : 0.0) * smoothstep(0.0, 1.0, 1.0 / abs(viewPos.z - d));
    }
    return 1.0 - occ / 24.0;
}

static const float2 kPoisson3FC7[96] = {
    float2(-0.33149, 0.39945), float2(0.56878, 0.01446), float2(0.53282, 0.08486),
    float2(-0.22573, 0.44384), float2(0.03394, 0.93191), float2(0.67360, 0.10528),
    float2(-0.88317, 0.34074), float2(-0.23086, 0.12519), float2(0.20756, 0.27467),
    float2(0.16260, 0.87286), float2(-0.81264, -0.01910), float2(-0.31661, -0.38571),
    float2(0.20194, -0.44610), float2(0.42550, -0.86873), float2(-0.77733, 0.23225),
    float2(0.67393, -0.23951), float2(0.76442, -0.39867), float2(-0.71078, 0.28656),
    float2(0.27220, -0.60667), float2(-0.89341, 0.23316), float2(0.64566, -0.60949),
    float2(0.00829, 0.29958), float2(0.19965, -0.46816), float2(-0.45300, -0.55516),
    float2(0.29310, -0.14736), float2(-0.79814, -0.11709), float2(-0.85624, 0.03991),
    float2(-0.84425, 0.26369), float2(-0.55444, -0.39909), float2(-0.22501, -0.07528),
    float2(0.19379, -0.93481), float2(0.29206, 0.60182), float2(-0.11509, 0.46886),
    float2(-0.83684, -0.04556), float2(0.17412, 0.74788), float2(-0.04407, -0.80825),
    float2(-0.56601, 0.31019), float2(-0.50599, 0.32555), float2(0.50814, 0.55634),
    float2(0.85897, -0.08089), float2(0.96187, 0.07471), float2(0.26071, -0.26870),
    float2(0.53035, 0.13091), float2(0.26585, -0.83536), float2(-0.28947, 0.74479),
    float2(-0.36204, -0.19272), float2(-0.11192, 0.03250), float2(-0.65487, 0.44216),
    float2(0.15762, -0.57303), float2(0.55711, 0.19776), float2(-0.25357, 0.81230),
    float2(-0.17539, -0.72513), float2(0.54560, -0.81448), float2(0.60556, -0.52104),
    float2(-0.65388, 0.16593), float2(-0.84084, 0.17189), float2(0.01287, 0.68776),
    float2(0.38674, -0.00784), float2(-0.21398, 0.48319), float2(-0.69242, -0.05272),
    float2(-0.28103, 0.92925), float2(0.23190, -0.26211), float2(0.81717, 0.19168),
    float2(-0.85993, -0.16770), float2(0.21196, -0.77908), float2(-0.41396, -0.36210),
    float2(-0.44597, 0.09562), float2(0.50535, 0.37676), float2(-0.14863, -0.02716),
    float2(0.17776, 0.38006), float2(0.55800, 0.39179), float2(0.33409, -0.69682),
    float2(0.42818, 0.44876), float2(0.28607, -0.68651), float2(0.94952, -0.10576),
    float2(0.38648, 0.57865), float2(0.38287, -0.55242), float2(-0.37937, 0.14314),
    float2(-0.78266, -0.03367), float2(0.53406, -0.08787), float2(0.10096, 0.56351),
    float2(0.38619, 0.55594), float2(-0.58026, 0.55304), float2(-0.70522, 0.65302),
    float2(-0.28216, 0.29704), float2(0.80787, -0.46460), float2(-0.05078, 0.72339),
    float2(0.67383, -0.22188), float2(0.06962, -0.99222), float2(0.32570, -0.00793),
    float2(-0.25204, 0.35967), float2(0.72261, -0.37516), float2(0.03970, 0.07738),
    float2(-0.21239, 0.84819), float2(0.62224, -0.64839), float2(0.83615, 0.02452)
};

static const float3 kSsaoKernelPacketPassOrdered[16] = {
    float3(-0.07753, 0.05610, 0.02901),
    float3(-0.08203, 0.04826, 0.04072),
    float3(0.07625, 0.01618, 0.08327),
    float3(0.08818, 0.07161, 0.06652),
    float3(0.09834, 0.06301, 0.10379),
    float3(-0.17320, 0.04599, 0.05649),
    float3(0.02603, 0.04693, 0.22012),
    float3(0.26137, 0.01229, 0.07524),
    float3(-0.05101, 0.28462, 0.14838),
    float3(0.04737, 0.37863, 0.04937),
    float3(0.29572, -0.30262, 0.15774),
    float3(-0.25447, -0.40772, 0.21223),
    float3(0.44052, -0.19949, 0.36562),
    float3(0.37175, -0.00740, 0.58616),
    float3(0.04741, -0.70071, 0.35969),
    float3(0.04266, -0.62041, 0.63811)
};
float SsaoPacketPassOrdered(float2 uv, float3 viewPos, float3 viewNrm, float2 noiseScale) {
    float3 rv = gNoise.Sample(gPointWrap, uv * noiseScale).xyz * 2.0 - 1.0;
    float3 t = normalize(rv - viewNrm * dot(rv, viewNrm));
    float3x3 tbn = float3x3(t, cross(viewNrm, t), viewNrm);
    float occ = 0.0;
    [unroll]
    for (int i = 0; i < 16; ++i) {
        float3 sp = viewPos + mul(kSsaoKernelPacketPassOrdered[i], tbn) * 0.75;
        float4 pp = mul(gProj, float4(sp, 1.0));
        float2 suv = pp.xy / pp.w * float2(0.5, -0.5) + 0.5;
        float d = gLinearDepth.SampleLevel(gPointClamp, suv, 0);
        occ += (d <= sp.z - 0.04 ? 1.0 : 0.0) * smoothstep(0.0, 1.0, 1.0 / abs(viewPos.z - d));
    }
    return 1.0 - occ / 16.0;
}

