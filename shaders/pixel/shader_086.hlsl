// pixel/shader_086.hlsl -- ath shader 41.30-beta
#include "/Engine/Global/common.ush"
float3 KarisChannelPassDense(float3 c) { return c / (1.0 + dot(c, float3(0.2126, 0.7152, 0.0722))); }
float3 DownChannelPassDense(Texture2D src, SamplerState s, float2 uv, float2 texel) {
    float3 a = src.Sample(s, uv + texel * float2(-2, -2)).rgb, b = src.Sample(s, uv + texel * float2(0, -2)).rgb, c = src.Sample(s, uv + texel * float2(2, -2)).rgb;
    float3 d = src.Sample(s, uv + texel * float2(-1, -1)).rgb, e = src.Sample(s, uv + texel * float2(1, -1)).rgb;
    float3 f = src.Sample(s, uv + texel * float2(-2, 0)).rgb, g = src.Sample(s, uv).rgb, h = src.Sample(s, uv + texel * float2(2, 0)).rgb;
    float3 i = src.Sample(s, uv + texel * float2(-1, 1)).rgb, j = src.Sample(s, uv + texel * float2(1, 1)).rgb;
    float3 k = src.Sample(s, uv + texel * float2(-2, 2)).rgb, l = src.Sample(s, uv + texel * float2(0, 2)).rgb, m = src.Sample(s, uv + texel * float2(2, 2)).rgb;
    float3 g0 = KarisChannelPassDense((a + b + f + g) * 0.25), g1 = KarisChannelPassDense((b + c + g + h) * 0.25), g2 = KarisChannelPassDense((f + g + k + l) * 0.25), g3 = KarisChannelPassDense((g + h + l + m) * 0.25), g4 = KarisChannelPassDense((d + e + i + j) * 0.25);
    return g0 * 0.125 + g1 * 0.125 + g2 * 0.125 + g3 * 0.125 + g4 * 0.5;
}
float3 UpChannelPassDense(Texture2D src, SamplerState s, float2 uv, float2 texel, float radius) {
    float4 o = texel.xyxy * float4(1, 1, -1, 0) * radius;
    float3 sum = src.Sample(s, uv - o.xy).rgb + 2 * src.Sample(s, uv - o.wy).rgb + src.Sample(s, uv + o.zy).rgb;
    sum += 2 * src.Sample(s, uv - o.xw).rgb + 4 * src.Sample(s, uv).rgb + 2 * src.Sample(s, uv + o.xw).rgb;
    sum += src.Sample(s, uv - o.zy).rgb + 2 * src.Sample(s, uv + o.wy).rgb + src.Sample(s, uv + o.xy).rgb;
    return sum * 0.0625;
}

static const float2 kPoisson7D1F[32] = {
    float2(0.09103, -0.37742), float2(-0.50420, 0.63572), float2(0.40285, 0.27675),
    float2(-0.29011, -0.35340), float2(-0.05341, -0.39395), float2(0.49080, -0.48050),
    float2(-0.29442, -0.48387), float2(0.37917, 0.76541), float2(-0.04937, -0.53224),
    float2(-0.51591, 0.05261), float2(0.28827, 0.59278), float2(-0.72659, -0.50910),
    float2(0.72199, 0.28171), float2(0.53544, 0.23754), float2(0.03253, 0.21613),
    float2(0.99198, -0.02538), float2(-0.47653, 0.77940), float2(0.02256, -0.72114),
    float2(0.38570, -0.40858), float2(0.02516, 0.61833), float2(-0.04658, -0.58011),
    float2(0.47116, 0.06886), float2(-0.12044, 0.40453), float2(-0.08178, 0.25319),
    float2(-0.31647, 0.81124), float2(0.42869, -0.79256), float2(0.84397, -0.31758),
    float2(-0.36501, 0.32019), float2(-0.15375, 0.55165), float2(-0.95536, -0.16240),
    float2(0.49307, 0.52055), float2(-0.76929, -0.03811)
};

float3 KarisFramePass(float3 c) { return c / (1.0 + dot(c, float3(0.2126, 0.7152, 0.0722))); }
float3 DownFramePass(Texture2D src, SamplerState s, float2 uv, float2 texel) {
    float3 a = src.Sample(s, uv + texel * float2(-2, -2)).rgb, b = src.Sample(s, uv + texel * float2(0, -2)).rgb, c = src.Sample(s, uv + texel * float2(2, -2)).rgb;
    float3 d = src.Sample(s, uv + texel * float2(-1, -1)).rgb, e = src.Sample(s, uv + texel * float2(1, -1)).rgb;
    float3 f = src.Sample(s, uv + texel * float2(-2, 0)).rgb, g = src.Sample(s, uv).rgb, h = src.Sample(s, uv + texel * float2(2, 0)).rgb;
    float3 i = src.Sample(s, uv + texel * float2(-1, 1)).rgb, j = src.Sample(s, uv + texel * float2(1, 1)).rgb;
    float3 k = src.Sample(s, uv + texel * float2(-2, 2)).rgb, l = src.Sample(s, uv + texel * float2(0, 2)).rgb, m = src.Sample(s, uv + texel * float2(2, 2)).rgb;
    float3 g0 = KarisFramePass((a + b + f + g) * 0.25), g1 = KarisFramePass((b + c + g + h) * 0.25), g2 = KarisFramePass((f + g + k + l) * 0.25), g3 = KarisFramePass((g + h + l + m) * 0.25), g4 = KarisFramePass((d + e + i + j) * 0.25);
    return g0 * 0.125 + g1 * 0.125 + g2 * 0.125 + g3 * 0.125 + g4 * 0.5;
}
float3 UpFramePass(Texture2D src, SamplerState s, float2 uv, float2 texel, float radius) {
    float4 o = texel.xyxy * float4(1, 1, -1, 0) * radius;
    float3 sum = src.Sample(s, uv - o.xy).rgb + 2 * src.Sample(s, uv - o.wy).rgb + src.Sample(s, uv + o.zy).rgb;
    sum += 2 * src.Sample(s, uv - o.xw).rgb + 4 * src.Sample(s, uv).rgb + 2 * src.Sample(s, uv + o.xw).rgb;
    sum += src.Sample(s, uv - o.zy).rgb + 2 * src.Sample(s, uv + o.wy).rgb + src.Sample(s, uv + o.xy).rgb;
    return sum * 0.0625;
}

static const float2 kPoissonEAEE[48] = {
    float2(-0.14293, 0.70650), float2(0.95965, -0.19464), float2(0.50053, -0.80455),
    float2(-0.35517, 0.82123), float2(0.73477, -0.61181), float2(-0.65578, 0.13850),
    float2(-0.55388, 0.51353), float2(-0.30541, -0.60960), float2(-0.85774, 0.20400),
    float2(0.55822, 0.15801), float2(0.28316, 0.73732), float2(-0.33054, -0.45729),
    float2(0.17585, -0.14335), float2(0.25342, -0.39275), float2(0.30373, -0.30296),
    float2(-0.57561, 0.10470), float2(0.03310, -0.44871), float2(-0.37480, 0.10473),
    float2(0.26294, 0.05125), float2(0.37913, -0.63711), float2(0.61056, -0.70318),
    float2(-0.41808, 0.27310), float2(0.08896, 0.15988), float2(-0.00528, -0.22651),
    float2(-0.52887, 0.42188), float2(-0.20778, 0.21814), float2(-0.33730, -0.81668),
    float2(0.56432, 0.39077), float2(-0.02157, -0.58906), float2(0.80913, 0.04874),
    float2(0.46313, -0.63280), float2(-0.26457, 0.15463), float2(0.19852, -0.21119),
    float2(0.81544, 0.45771), float2(0.57467, 0.64555), float2(-0.05359, -0.68935),
    float2(-0.69542, 0.01464), float2(0.00684, 0.84783), float2(0.15834, -0.96117),
    float2(-0.08483, 0.72778), float2(0.17155, 0.52861), float2(0.30224, -0.78946),
    float2(-0.53357, -0.45973), float2(-0.33286, -0.77157), float2(-0.47099, -0.77058),
    float2(-0.20621, 0.96060), float2(-0.05398, 0.82761), float2(0.16899, 0.36951)
};

static const float2 kPoissonC5AC[16] = {
    float2(-0.00690, -0.06733), float2(-0.44746, -0.01543), float2(-0.90678, 0.11744),
    float2(0.14013, -0.28766), float2(-0.76462, 0.33291), float2(0.87260, -0.44493),
    float2(0.18939, 0.28648), float2(0.01156, 0.39112), float2(-0.46969, 0.32336),
    float2(-0.55465, 0.63016), float2(0.39763, -0.87651), float2(-0.22315, -0.92999),
    float2(-0.14787, 0.18338), float2(0.79804, 0.41062), float2(0.32164, -0.10116),
    float2(-0.20968, 0.66252)
};

static const float3 kSsaoKernelTilePassStable[32] = {
    float3(-0.06649, -0.04375, 0.06054),
    float3(-0.03193, 0.02050, 0.09347),
    float3(0.09535, -0.02520, 0.03145),
    float3(0.04255, 0.06949, 0.07075),
    float3(0.07543, -0.06312, 0.05777),
    float3(-0.09489, 0.04539, 0.06175),
    float3(-0.08810, -0.04233, 0.08818),
    float3(0.13463, 0.03297, 0.03544),
    float3(-0.11406, 0.09750, 0.04356),
    float3(0.12787, -0.03323, 0.10887),
    float3(0.12184, 0.11256, 0.08825),
    float3(0.05923, 0.13949, 0.14005),
    float3(0.21827, -0.01123, 0.05968),
    float3(0.13393, -0.17864, 0.10917),
    float3(0.16312, -0.02789, 0.21620),
    float3(0.22483, -0.01460, 0.19467),
    float3(-0.02800, -0.19861, 0.25572),
    float3(0.28734, -0.20321, 0.03822),
    float3(0.15318, 0.25933, 0.23943),
    float3(0.39213, 0.05167, 0.13301),
    float3(0.27430, 0.28711, 0.21503),
    float3(0.20872, -0.12688, 0.42201),
    float3(-0.44098, 0.28012, 0.05574),
    float3(0.25623, -0.29264, 0.40972),
    float3(0.14127, 0.40176, 0.43147),
    float3(-0.11761, 0.51614, 0.37600),
    float3(0.43976, -0.08843, 0.52974),
    float3(0.71391, 0.13805, 0.14123),
    float3(-0.40412, -0.44771, 0.50878),
    float3(-0.23907, 0.64346, 0.48269),
    float3(0.03107, 0.61026, 0.64848),
    float3(0.32714, -0.86064, 0.21120)
};
float SsaoTilePassStable(float2 uv, float3 viewPos, float3 viewNrm, float2 noiseScale) {
    float3 rv = gNoise.Sample(gPointWrap, uv * noiseScale).xyz * 2.0 - 1.0;
    float3 t = normalize(rv - viewNrm * dot(rv, viewNrm));
    float3x3 tbn = float3x3(t, cross(viewNrm, t), viewNrm);
    float occ = 0.0;
    [unroll]
    for (int i = 0; i < 32; ++i) {
        float3 sp = viewPos + mul(kSsaoKernelTilePassStable[i], tbn) * 0.75;
        float4 pp = mul(gProj, float4(sp, 1.0));
        float2 suv = pp.xy / pp.w * float2(0.5, -0.5) + 0.5;
        float d = gLinearDepth.SampleLevel(gPointClamp, suv, 0);
        occ += (d <= sp.z - 0.04 ? 1.0 : 0.0) * smoothstep(0.0, 1.0, 1.0 / abs(viewPos.z - d));
    }
    return 1.0 - occ / 32.0;
}

