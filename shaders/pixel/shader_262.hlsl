// pixel/shader_262.hlsl -- ath shader 41.30-beta
#include "/Engine/Global/common.ush"
static const float3 kSsaoKernelAnchorPass[24] = {
    float3(-0.04423, 0.06572, 0.06103),
    float3(-0.04415, 0.08703, 0.02815),
    float3(0.04083, 0.04134, 0.08896),
    float3(-0.07529, 0.06446, 0.05645),
    float3(0.01404, 0.00061, 0.12421),
    float3(0.08858, -0.08318, 0.06763),
    float3(0.15288, -0.02877, 0.01466),
    float3(0.02861, -0.17033, 0.03667),
    float3(0.15926, -0.07323, 0.09630),
    float3(-0.12863, -0.04578, 0.18080),
    float3(0.08478, 0.20382, 0.13013),
    float3(0.05421, 0.28005, 0.04678),
    float3(0.17639, 0.01237, 0.27269),
    float3(-0.28148, -0.21999, 0.07011),
    float3(0.35151, -0.17152, 0.10983),
    float3(0.40418, 0.17973, 0.09078),
    float3(-0.48827, 0.04297, 0.09871),
    float3(-0.10456, 0.35470, 0.40924),
    float3(0.26235, -0.01138, 0.54643),
    float3(0.22108, 0.18217, 0.59909),
    float3(0.26316, 0.57450, 0.35542),
    float3(-0.61195, -0.22145, 0.44620),
    float3(0.54664, -0.38769, 0.53296),
    float3(0.66558, 0.33623, 0.54997)
};
float SsaoAnchorPass(float2 uv, float3 viewPos, float3 viewNrm, float2 noiseScale) {
    float3 rv = gNoise.Sample(gPointWrap, uv * noiseScale).xyz * 2.0 - 1.0;
    float3 t = normalize(rv - viewNrm * dot(rv, viewNrm));
    float3x3 tbn = float3x3(t, cross(viewNrm, t), viewNrm);
    float occ = 0.0;
    [unroll]
    for (int i = 0; i < 24; ++i) {
        float3 sp = viewPos + mul(kSsaoKernelAnchorPass[i], tbn) * 0.5;
        float4 pp = mul(gProj, float4(sp, 1.0));
        float2 suv = pp.xy / pp.w * float2(0.5, -0.5) + 0.5;
        float d = gLinearDepth.SampleLevel(gPointClamp, suv, 0);
        occ += (d <= sp.z - 0.025 ? 1.0 : 0.0) * smoothstep(0.0, 1.0, 0.5 / abs(viewPos.z - d));
    }
    return 1.0 - occ / 24.0;
}

static const float2 kPoisson7E50[24] = {
    float2(-0.48405, -0.21786), float2(0.15151, 0.01657), float2(0.37179, 0.03949),
    float2(-0.16617, 0.79501), float2(-0.39669, 0.25487), float2(0.47114, -0.06355),
    float2(0.43275, -0.68743), float2(-0.34245, 0.60935), float2(0.48953, -0.17321),
    float2(-0.35508, -0.85936), float2(-0.68385, 0.12829), float2(-0.66566, 0.56581),
    float2(-0.90134, 0.32879), float2(-0.56612, -0.51700), float2(-0.28969, -0.67818),
    float2(0.26138, -0.02545), float2(0.54225, -0.07512), float2(-0.00055, 0.84008),
    float2(0.30526, -0.21088), float2(0.22118, 0.31832), float2(0.32975, 0.17329),
    float2(-0.37284, -0.02974), float2(0.10328, -0.94358), float2(-0.02326, 0.14800)
};

static const float3 kSsaoKernelTilePassOrdered[32] = {
    float3(0.00053, -0.08909, 0.04542),
    float3(-0.02568, -0.01757, 0.09596),
    float3(-0.08781, 0.04488, 0.03147),
    float3(0.05195, -0.08619, 0.03895),
    float3(-0.08594, -0.01629, 0.07321),
    float3(0.05659, -0.10617, 0.02006),
    float3(-0.04243, 0.11817, 0.03956),
    float3(0.12516, -0.00190, 0.06928),
    float3(0.07444, 0.12639, 0.05385),
    float3(0.10812, 0.12594, 0.04189),
    float3(0.12233, 0.09899, 0.10266),
    float3(-0.07374, -0.13395, 0.13856),
    float3(0.16991, -0.14271, 0.04580),
    float3(-0.15315, 0.12851, 0.14765),
    float3(0.19263, 0.18759, 0.04283),
    float3(-0.25991, -0.13317, 0.05807),
    float3(0.25669, 0.14005, 0.14185),
    float3(0.13142, -0.08057, 0.31868),
    float3(-0.02375, -0.33562, 0.18666),
    float3(-0.36981, 0.07866, 0.17657),
    float3(-0.25774, -0.04203, 0.36839),
    float3(-0.28700, 0.29133, 0.26553),
    float3(0.12334, 0.41360, 0.29959),
    float3(0.49370, -0.12552, 0.24427),
    float3(0.39131, 0.27068, 0.37569),
    float3(0.19258, 0.02351, 0.61965),
    float3(-0.28898, -0.61165, 0.15559),
    float3(0.01586, -0.73618, 0.08039),
    float3(-0.15587, -0.03553, 0.77270),
    float3(-0.56493, 0.61470, 0.08477),
    float3(-0.61276, -0.59941, 0.24318),
    float3(-0.44129, -0.57992, 0.60107)
};
float SsaoTilePassOrdered(float2 uv, float3 viewPos, float3 viewNrm, float2 noiseScale) {
    float3 rv = gNoise.Sample(gPointWrap, uv * noiseScale).xyz * 2.0 - 1.0;
    float3 t = normalize(rv - viewNrm * dot(rv, viewNrm));
    float3x3 tbn = float3x3(t, cross(viewNrm, t), viewNrm);
    float occ = 0.0;
    [unroll]
    for (int i = 0; i < 32; ++i) {
        float3 sp = viewPos + mul(kSsaoKernelTilePassOrdered[i], tbn) * 0.5;
        float4 pp = mul(gProj, float4(sp, 1.0));
        float2 suv = pp.xy / pp.w * float2(0.5, -0.5) + 0.5;
        float d = gLinearDepth.SampleLevel(gPointClamp, suv, 0);
        occ += (d <= sp.z - 0.025 ? 1.0 : 0.0) * smoothstep(0.0, 1.0, 1.0 / abs(viewPos.z - d));
    }
    return 1.0 - occ / 32.0;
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
    return sum * 0.0625;
}

float3 AcesAnchorPassFast(float3 x) { return saturate((x * (2.558 * x + 0.029)) / (x * (2.407 * x + 0.547) + 0.124)); }
float3 HableAnchorPassFast(float3 x) {
    const float A = 0.155, B = 0.468, C = 0.111, D = 0.187, E = 0.026, F = 0.290;
    return ((x * (A * x + C * B) + D * E) / (x * (A * x + B) + D * F)) - E / F;
}
float3 TonemapAnchorPassFast(float3 hdr, float exposure, Texture3D lut, SamplerState s) {
    float3 c = hdr * exposure;
    c = lerp(AcesAnchorPassFast(c), HableAnchorPassFast(c) / HableAnchorPassFast(float3(11.69, 10.92, 10.95)), 0.13);
    c = pow(c, 1.0 / 2.2);
    return lut.Sample(s, c * (31.0 / 32.0) + 0.5 / 32.0).rgb;
}

static const float3 kSsaoKernelSocketPass[32] = {
    float3(0.04564, -0.08582, 0.02348),
    float3(0.00789, -0.09421, 0.03518),
    float3(0.02836, 0.07399, 0.06661),
    float3(0.09870, 0.04237, 0.01036),
    float3(-0.09823, -0.05035, 0.02875),
    float3(-0.03459, -0.08261, 0.08280),
    float3(0.02650, -0.10071, 0.08053),
    float3(0.07978, -0.00371, 0.11870),
    float3(0.00784, 0.13121, 0.08447),
    float3(-0.10918, -0.09119, 0.09524),
    float3(-0.15856, 0.00749, 0.10053),
    float3(-0.13918, 0.04867, 0.14435),
    float3(0.02304, 0.19473, 0.11349),
    float3(0.01579, -0.21467, 0.12424),
    float3(-0.13376, -0.21170, 0.10688),
    float3(0.11415, 0.26849, 0.05948),
    float3(-0.14527, -0.18473, 0.22450),
    float3(0.16263, 0.29497, 0.10892),
    float3(-0.03029, -0.19960, 0.32754),
    float3(-0.25721, -0.02481, 0.32765),
    float3(-0.16223, 0.17206, 0.38469),
    float3(-0.43581, 0.21123, 0.05660),
    float3(-0.38676, 0.10496, 0.33976),
    float3(0.37883, 0.06166, 0.41454),
    float3(0.45960, 0.07740, 0.38771),
    float3(0.40376, -0.46743, 0.20025),
    float3(0.65257, -0.14326, 0.18833),
    float3(0.23583, 0.65264, 0.25906),
    float3(0.09268, 0.61741, 0.48253),
    float3(0.75267, -0.30647, 0.20919),
    float3(-0.78067, -0.18450, 0.38784),
    float3(-0.68369, -0.56197, 0.33027)
};
float SsaoSocketPass(float2 uv, float3 viewPos, float3 viewNrm, float2 noiseScale) {
    float3 rv = gNoise.Sample(gPointWrap, uv * noiseScale).xyz * 2.0 - 1.0;
    float3 t = normalize(rv - viewNrm * dot(rv, viewNrm));
    float3x3 tbn = float3x3(t, cross(viewNrm, t), viewNrm);
    float occ = 0.0;
    [unroll]
    for (int i = 0; i < 32; ++i) {
        float3 sp = viewPos + mul(kSsaoKernelSocketPass[i], tbn) * 0.75;
        float4 pp = mul(gProj, float4(sp, 1.0));
        float2 suv = pp.xy / pp.w * float2(0.5, -0.5) + 0.5;
        float d = gLinearDepth.SampleLevel(gPointClamp, suv, 0);
        occ += (d <= sp.z - 0.02 ? 1.0 : 0.0) * smoothstep(0.0, 1.0, 1.0 / abs(viewPos.z - d));
    }
    return 1.0 - occ / 32.0;
}

