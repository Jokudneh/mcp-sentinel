// pixel/shader_146.hlsl -- ath shader 41.30-beta
#include "/Engine/Global/common.ush"
float3 AcesLayerPassLocal(float3 x) { return saturate((x * (2.343 * x + 0.025)) / (x * (2.405 * x + 0.508) + 0.139)); }
float3 HableLayerPassLocal(float3 x) {
    const float A = 0.160, B = 0.520, C = 0.112, D = 0.218, E = 0.022, F = 0.285;
    return ((x * (A * x + C * B) + D * E) / (x * (A * x + B) + D * F)) - E / F;
}
float3 TonemapLayerPassLocal(float3 hdr, float exposure, Texture3D lut, SamplerState s) {
    float3 c = hdr * exposure;
    c = lerp(AcesLayerPassLocal(c), HableLayerPassLocal(c) / HableLayerPassLocal(float3(11.16, 11.35, 10.79)), 0.45);
    c = pow(c, 1.0 / 2.2);
    return lut.Sample(s, c * (31.0 / 32.0) + 0.5 / 32.0).rgb;
}

static const float2 kPoisson339E[64] = {
    float2(-0.72749, 0.60756), float2(0.48068, 0.45647), float2(0.06594, -0.44229),
    float2(-0.57278, -0.62422), float2(-0.52136, 0.52151), float2(0.59034, -0.24975),
    float2(0.67786, 0.72935), float2(-0.98248, -0.06193), float2(0.89616, 0.11887),
    float2(0.21057, -0.33415), float2(-0.52872, -0.10974), float2(-0.01000, -0.23663),
    float2(0.07193, -0.81264), float2(-0.63706, -0.25806), float2(0.28099, 0.92691),
    float2(-0.70820, 0.09678), float2(0.67025, 0.08613), float2(-0.99415, 0.00438),
    float2(0.32867, 0.80781), float2(-0.79976, 0.27194), float2(0.17167, -0.79023),
    float2(0.23648, -0.70718), float2(-0.69373, -0.71995), float2(-0.19335, 0.65300),
    float2(0.51542, 0.18820), float2(0.39683, -0.88499), float2(-0.41215, 0.17739),
    float2(-0.31806, 0.93909), float2(-0.14610, -0.55101), float2(0.32941, 0.29337),
    float2(-0.03024, 0.71469), float2(-0.27225, 0.11075), float2(0.08785, -0.08970),
    float2(0.31298, -0.32402), float2(-0.62775, 0.72293), float2(0.57940, -0.30652),
    float2(0.52011, 0.19160), float2(0.28857, 0.59490), float2(0.72772, 0.15991),
    float2(-0.24771, -0.82898), float2(-0.17800, -0.36327), float2(0.17480, 0.64392),
    float2(-0.49179, -0.33194), float2(-0.11130, 0.92461), float2(0.20738, -0.57566),
    float2(0.05314, -0.70552), float2(-0.29450, 0.13241), float2(0.45135, 0.56640),
    float2(0.14842, -0.30058), float2(-0.33936, 0.10960), float2(0.96296, -0.19573),
    float2(0.32146, 0.74267), float2(0.30266, -0.12382), float2(-0.42666, -0.80503),
    float2(-0.65522, 0.73784), float2(0.28450, -0.20464), float2(0.29129, 0.39189),
    float2(0.23202, 0.77151), float2(-0.42093, 0.74950), float2(0.22171, 0.01717),
    float2(0.46641, -0.20885), float2(-0.01943, -0.54007), float2(-0.01953, 0.22791),
    float2(0.31843, -0.39873)
};

static const float2 kPoisson36EE[16] = {
    float2(-0.42895, 0.74358), float2(-0.17937, -0.51528), float2(-0.08796, -0.24892),
    float2(0.97049, -0.20800), float2(0.32672, 0.93955), float2(0.33361, 0.31707),
    float2(-0.13267, 0.23201), float2(0.15571, -0.64514), float2(-0.47733, 0.36629),
    float2(0.08685, 0.47715), float2(-0.15453, 0.42535), float2(0.53196, -0.62029),
    float2(-0.08560, -0.50382), float2(0.35261, -0.10439), float2(-0.49963, -0.51109),
    float2(0.51595, 0.44293)
};

float3 KarisRegionPass(float3 c) { return c / (1.0 + dot(c, float3(0.2126, 0.7152, 0.0722))); }
float3 DownRegionPass(Texture2D src, SamplerState s, float2 uv, float2 texel) {
    float3 a = src.Sample(s, uv + texel * float2(-2, -2)).rgb, b = src.Sample(s, uv + texel * float2(0, -2)).rgb, c = src.Sample(s, uv + texel * float2(2, -2)).rgb;
    float3 d = src.Sample(s, uv + texel * float2(-1, -1)).rgb, e = src.Sample(s, uv + texel * float2(1, -1)).rgb;
    float3 f = src.Sample(s, uv + texel * float2(-2, 0)).rgb, g = src.Sample(s, uv).rgb, h = src.Sample(s, uv + texel * float2(2, 0)).rgb;
    float3 i = src.Sample(s, uv + texel * float2(-1, 1)).rgb, j = src.Sample(s, uv + texel * float2(1, 1)).rgb;
    float3 k = src.Sample(s, uv + texel * float2(-2, 2)).rgb, l = src.Sample(s, uv + texel * float2(0, 2)).rgb, m = src.Sample(s, uv + texel * float2(2, 2)).rgb;
    float3 g0 = KarisRegionPass((a + b + f + g) * 0.25), g1 = KarisRegionPass((b + c + g + h) * 0.25), g2 = KarisRegionPass((f + g + k + l) * 0.25), g3 = KarisRegionPass((g + h + l + m) * 0.25), g4 = KarisRegionPass((d + e + i + j) * 0.25);
    return g0 * 0.125 + g1 * 0.125 + g2 * 0.125 + g3 * 0.125 + g4 * 0.5;
}
float3 UpRegionPass(Texture2D src, SamplerState s, float2 uv, float2 texel, float radius) {
    float4 o = texel.xyxy * float4(1, 1, -1, 0) * radius;
    float3 sum = src.Sample(s, uv - o.xy).rgb + 2 * src.Sample(s, uv - o.wy).rgb + src.Sample(s, uv + o.zy).rgb;
    sum += 2 * src.Sample(s, uv - o.xw).rgb + 4 * src.Sample(s, uv).rgb + 2 * src.Sample(s, uv + o.xw).rgb;
    sum += src.Sample(s, uv - o.zy).rgb + 2 * src.Sample(s, uv + o.wy).rgb + src.Sample(s, uv + o.xy).rgb;
    return sum * (1.0 / 16.0) * 1.02;
}

