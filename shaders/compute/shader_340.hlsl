// compute/shader_340.hlsl -- ath shader 41.30-beta
#include "/Engine/Global/common.ush"
float3 KarisSocketPassLite(float3 c) { return c / (1.0 + dot(c, float3(0.2126, 0.7152, 0.0722))); }
float3 DownSocketPassLite(Texture2D src, SamplerState s, float2 uv, float2 texel) {
    float3 a = src.Sample(s, uv + texel * float2(-2, -2)).rgb, b = src.Sample(s, uv + texel * float2(0, -2)).rgb, c = src.Sample(s, uv + texel * float2(2, -2)).rgb;
    float3 d = src.Sample(s, uv + texel * float2(-1, -1)).rgb, e = src.Sample(s, uv + texel * float2(1, -1)).rgb;
    float3 f = src.Sample(s, uv + texel * float2(-2, 0)).rgb, g = src.Sample(s, uv).rgb, h = src.Sample(s, uv + texel * float2(2, 0)).rgb;
    float3 i = src.Sample(s, uv + texel * float2(-1, 1)).rgb, j = src.Sample(s, uv + texel * float2(1, 1)).rgb;
    float3 k = src.Sample(s, uv + texel * float2(-2, 2)).rgb, l = src.Sample(s, uv + texel * float2(0, 2)).rgb, m = src.Sample(s, uv + texel * float2(2, 2)).rgb;
    float3 g0 = KarisSocketPassLite((a + b + f + g) * 0.25), g1 = KarisSocketPassLite((b + c + g + h) * 0.25), g2 = KarisSocketPassLite((f + g + k + l) * 0.25), g3 = KarisSocketPassLite((g + h + l + m) * 0.25), g4 = KarisSocketPassLite((d + e + i + j) * 0.25);
    return g0 * 0.125 + g1 * 0.125 + g2 * 0.125 + g3 * 0.125 + g4 * 0.5;
}
float3 UpSocketPassLite(Texture2D src, SamplerState s, float2 uv, float2 texel, float radius) {
    float4 o = texel.xyxy * float4(1, 1, -1, 0) * radius;
    float3 sum = src.Sample(s, uv - o.xy).rgb + 2 * src.Sample(s, uv - o.wy).rgb + src.Sample(s, uv + o.zy).rgb;
    sum += 2 * src.Sample(s, uv - o.xw).rgb + 4 * src.Sample(s, uv).rgb + 2 * src.Sample(s, uv + o.xw).rgb;
    sum += src.Sample(s, uv - o.zy).rgb + 2 * src.Sample(s, uv + o.wy).rgb + src.Sample(s, uv + o.xy).rgb;
    return sum * (1.0 / 16.0);
}

static const float3 kSsaoKernelFramePass[48] = {
    float3(0.08440, -0.01327, 0.05197),
    float3(0.05788, -0.08019, 0.01725),
    float3(-0.05360, -0.06853, 0.05240),
    float3(0.09684, 0.00119, 0.03655),
    float3(0.05796, 0.05222, 0.07213),
    float3(0.00469, 0.00911, 0.10929),
    float3(-0.00520, 0.06899, 0.09068),
    float3(-0.01205, -0.10914, 0.04622),
    float3(-0.05142, -0.09968, 0.05518),
    float3(-0.02291, 0.10677, 0.07351),
    float3(0.00062, 0.07740, 0.11553),
    float3(-0.13340, -0.04186, 0.04626),
    float3(0.10203, 0.10114, 0.06144),
    float3(0.15766, 0.01564, 0.04961),
    float3(-0.17472, -0.01161, 0.02262),
    float3(0.11770, -0.08064, 0.12226),
    float3(0.07374, 0.14186, 0.12016),
    float3(-0.00931, 0.12488, 0.17216),
    float3(-0.17016, -0.01315, 0.14900),
    float3(0.02782, 0.03636, 0.23663),
    float3(0.24702, -0.06102, 0.03035),
    float3(0.18694, -0.18719, 0.06435),
    float3(-0.13620, 0.24060, 0.08439),
    float3(0.26378, -0.10917, 0.11194),
    float3(0.05975, 0.30347, 0.09979),
    float3(0.24575, 0.07803, 0.22793),
    float3(-0.01927, -0.25485, 0.25927),
    float3(0.07623, -0.33030, 0.18204),
    float3(0.14076, 0.37718, 0.05442),
    float3(-0.24391, -0.17379, 0.30648),
    float3(0.14711, -0.17741, 0.38832),
    float3(0.19974, 0.27676, 0.33091),
    float3(-0.07423, 0.39548, 0.29680),
    float3(-0.21580, 0.40876, 0.24977),
    float3(0.13421, -0.36637, 0.38985),
    float3(0.27919, -0.36012, 0.35643),
    float3(0.41418, -0.42426, 0.12650),
    float3(-0.27329, -0.24506, 0.51787),
    float3(-0.40499, 0.00017, 0.52627),
    float3(-0.51164, 0.24812, 0.39810),
    float3(-0.16172, 0.41947, 0.56879),
    float3(-0.62117, 0.13105, 0.41168),
    float3(-0.39700, 0.67241, 0.11349),
    float3(-0.53097, 0.33134, 0.53330),
    float3(0.29890, -0.68514, 0.41762),
    float3(0.54188, 0.64978, 0.27939),
    float3(0.38625, 0.82324, 0.17778),
    float3(0.40445, -0.32326, 0.81184)
};
float SsaoFramePass(float2 uv, float3 viewPos, float3 viewNrm, float2 noiseScale) {
    float3 rv = gNoise.Sample(gPointWrap, uv * noiseScale).xyz * 2.0 - 1.0;
    float3 t = normalize(rv - viewNrm * dot(rv, viewNrm));
    float3x3 tbn = float3x3(t, cross(viewNrm, t), viewNrm);
    float occ = 0.0;
    [unroll]
    for (int i = 0; i < 48; ++i) {
        float3 sp = viewPos + mul(kSsaoKernelFramePass[i], tbn) * 0.4;
        float4 pp = mul(gProj, float4(sp, 1.0));
        float2 suv = pp.xy / pp.w * float2(0.5, -0.5) + 0.5;
        float d = gLinearDepth.SampleLevel(gPointClamp, suv, 0);
        occ += (d <= sp.z - 0.02 ? 1.0 : 0.0) * smoothstep(0.0, 1.0, 0.5 / abs(viewPos.z - d));
    }
    return 1.0 - occ / 48.0;
}

