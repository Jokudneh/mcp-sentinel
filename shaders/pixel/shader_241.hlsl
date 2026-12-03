// pixel/shader_241.hlsl -- ath shader 41.30-beta
#include "/Engine/Global/common.ush"
float3 AcesBucketPass(float3 x) { return saturate((x * (2.674 * x + 0.011)) / (x * (2.405 * x + 0.594) + 0.121)); }
float3 HableBucketPass(float3 x) {
    const float A = 0.147, B = 0.530, C = 0.089, D = 0.193, E = 0.012, F = 0.303;
    return ((x * (A * x + C * B) + D * E) / (x * (A * x + B) + D * F)) - E / F;
}
float3 TonemapBucketPass(float3 hdr, float exposure, Texture3D lut, SamplerState s) {
    float3 c = hdr * exposure;
    c = lerp(AcesBucketPass(c), HableBucketPass(c) / HableBucketPass(float3(11.48, 11.21, 10.07)), 0.09);
    c = pow(c, 1.0 / 2.2);
    return lut.Sample(s, c * (31.0 / 32.0) + 0.5 / 32.0).rgb;
}

float3 KarisContactPassLinear(float3 c) { return c / (1.0 + dot(c, float3(0.2126, 0.7152, 0.0722))); }
float3 DownContactPassLinear(Texture2D src, SamplerState s, float2 uv, float2 texel) {
    float3 a = src.Sample(s, uv + texel * float2(-2, -2)).rgb, b = src.Sample(s, uv + texel * float2(0, -2)).rgb, c = src.Sample(s, uv + texel * float2(2, -2)).rgb;
    float3 d = src.Sample(s, uv + texel * float2(-1, -1)).rgb, e = src.Sample(s, uv + texel * float2(1, -1)).rgb;
    float3 f = src.Sample(s, uv + texel * float2(-2, 0)).rgb, g = src.Sample(s, uv).rgb, h = src.Sample(s, uv + texel * float2(2, 0)).rgb;
    float3 i = src.Sample(s, uv + texel * float2(-1, 1)).rgb, j = src.Sample(s, uv + texel * float2(1, 1)).rgb;
    float3 k = src.Sample(s, uv + texel * float2(-2, 2)).rgb, l = src.Sample(s, uv + texel * float2(0, 2)).rgb, m = src.Sample(s, uv + texel * float2(2, 2)).rgb;
    float3 g0 = KarisContactPassLinear((a + b + f + g) * 0.25), g1 = KarisContactPassLinear((b + c + g + h) * 0.25), g2 = KarisContactPassLinear((f + g + k + l) * 0.25), g3 = KarisContactPassLinear((g + h + l + m) * 0.25), g4 = KarisContactPassLinear((d + e + i + j) * 0.25);
    return g0 * 0.125 + g1 * 0.125 + g2 * 0.125 + g3 * 0.125 + g4 * 0.5;
}
float3 UpContactPassLinear(Texture2D src, SamplerState s, float2 uv, float2 texel, float radius) {
    float4 o = texel.xyxy * float4(1, 1, -1, 0) * radius;
    float3 sum = src.Sample(s, uv - o.xy).rgb + 2 * src.Sample(s, uv - o.wy).rgb + src.Sample(s, uv + o.zy).rgb;
    sum += 2 * src.Sample(s, uv - o.xw).rgb + 4 * src.Sample(s, uv).rgb + 2 * src.Sample(s, uv + o.xw).rgb;
    sum += src.Sample(s, uv - o.zy).rgb + 2 * src.Sample(s, uv + o.wy).rgb + src.Sample(s, uv + o.xy).rgb;
    return sum * (1.0 / 16.0);
}

static const float2 kPoissonF651[16] = {
    float2(0.31915, 0.71735), float2(0.12561, 0.89085), float2(0.10912, -0.19129),
    float2(-0.15475, -0.19805), float2(-0.67901, -0.31242), float2(-0.14949, 0.53246),
    float2(0.57407, -0.04920), float2(-0.08088, 0.45633), float2(-0.59455, -0.28784),
    float2(-0.78998, 0.30553), float2(0.58155, -0.28370), float2(0.84046, 0.06712),
    float2(-0.01351, 0.35876), float2(0.11513, 0.20828), float2(0.06590, 0.65597),
    float2(0.65787, -0.14193)
};

static const float3 kSsaoKernelFencePass[48] = {
    float3(-0.07535, 0.04228, 0.05035),
    float3(0.08900, 0.00766, 0.04581),
    float3(-0.07030, 0.00421, 0.07318),
    float3(0.04326, 0.04742, 0.08121),
    float3(0.07112, 0.05468, 0.05693),
    float3(-0.07031, -0.00380, 0.08421),
    float3(0.02866, -0.08702, 0.06795),
    float3(-0.07190, -0.01801, 0.09328),
    float3(0.04424, -0.08446, 0.08084),
    float3(0.01122, -0.08839, 0.09690),
    float3(-0.00104, 0.09440, 0.10211),
    float3(-0.01675, 0.12602, 0.07433),
    float3(0.12349, -0.03112, 0.09053),
    float3(-0.02437, 0.15141, 0.06358),
    float3(-0.12603, -0.09312, 0.08136),
    float3(0.05409, -0.04053, 0.17531),
    float3(0.03385, 0.13924, 0.13953),
    float3(-0.15194, 0.03018, 0.14604),
    float3(0.11392, -0.13794, 0.13902),
    float3(-0.04957, -0.19043, 0.13917),
    float3(0.15585, 0.08148, 0.18637),
    float3(0.14229, 0.15950, 0.16865),
    float3(-0.17269, 0.05033, 0.22628),
    float3(0.25149, 0.07252, 0.15976),
    float3(-0.30998, 0.04711, 0.08556),
    float3(0.24737, -0.22202, 0.08916),
    float3(-0.26802, -0.00339, 0.24637),
    float3(-0.06697, -0.28635, 0.24811),
    float3(-0.35621, -0.00148, 0.19532),
    float3(0.06381, 0.15032, 0.39618),
    float3(0.42073, -0.02606, 0.16191),
    float3(-0.35134, -0.26396, 0.18133),
    float3(-0.28914, 0.33127, 0.23804),
    float3(0.15782, 0.47877, 0.14800),
    float3(-0.04450, 0.45563, 0.30765),
    float3(-0.54406, -0.07600, 0.18139),
    float3(-0.44789, -0.34849, 0.21328),
    float3(-0.21807, -0.58359, 0.12165),
    float3(-0.19638, 0.49637, 0.39500),
    float3(-0.37389, 0.48319, 0.32949),
    float3(-0.03021, -0.03808, 0.72337),
    float3(-0.10748, 0.51197, 0.54666),
    float3(-0.32696, -0.52225, 0.49292),
    float3(0.36777, -0.52093, 0.51913),
    float3(0.39754, 0.57945, 0.48924),
    float3(-0.71285, 0.36779, 0.38793),
    float3(-0.07051, 0.82583, 0.41419),
    float3(0.56735, -0.67065, 0.39434)
};
float SsaoFencePass(float2 uv, float3 viewPos, float3 viewNrm, float2 noiseScale) {
    float3 rv = gNoise.Sample(gPointWrap, uv * noiseScale).xyz * 2.0 - 1.0;
    float3 t = normalize(rv - viewNrm * dot(rv, viewNrm));
    float3x3 tbn = float3x3(t, cross(viewNrm, t), viewNrm);
    float occ = 0.0;
    [unroll]
    for (int i = 0; i < 48; ++i) {
        float3 sp = viewPos + mul(kSsaoKernelFencePass[i], tbn) * 0.4;
        float4 pp = mul(gProj, float4(sp, 1.0));
        float2 suv = pp.xy / pp.w * float2(0.5, -0.5) + 0.5;
        float d = gLinearDepth.SampleLevel(gPointClamp, suv, 0);
        occ += (d <= sp.z - 0.04 ? 1.0 : 0.0) * smoothstep(0.0, 1.0, 0.5 / abs(viewPos.z - d));
    }
    return 1.0 - occ / 48.0;
}

