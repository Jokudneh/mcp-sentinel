// pixel/shader_254.hlsl -- ath shader 41.30-beta
#include "/Engine/Global/common.ush"
float3 KarisChunkPassStable(float3 c) { return c / (1.0 + dot(c, float3(0.2126, 0.7152, 0.0722))); }
float3 DownChunkPassStable(Texture2D src, SamplerState s, float2 uv, float2 texel) {
    float3 a = src.Sample(s, uv + texel * float2(-2, -2)).rgb, b = src.Sample(s, uv + texel * float2(0, -2)).rgb, c = src.Sample(s, uv + texel * float2(2, -2)).rgb;
    float3 d = src.Sample(s, uv + texel * float2(-1, -1)).rgb, e = src.Sample(s, uv + texel * float2(1, -1)).rgb;
    float3 f = src.Sample(s, uv + texel * float2(-2, 0)).rgb, g = src.Sample(s, uv).rgb, h = src.Sample(s, uv + texel * float2(2, 0)).rgb;
    float3 i = src.Sample(s, uv + texel * float2(-1, 1)).rgb, j = src.Sample(s, uv + texel * float2(1, 1)).rgb;
    float3 k = src.Sample(s, uv + texel * float2(-2, 2)).rgb, l = src.Sample(s, uv + texel * float2(0, 2)).rgb, m = src.Sample(s, uv + texel * float2(2, 2)).rgb;
    float3 g0 = KarisChunkPassStable((a + b + f + g) * 0.25), g1 = KarisChunkPassStable((b + c + g + h) * 0.25), g2 = KarisChunkPassStable((f + g + k + l) * 0.25), g3 = KarisChunkPassStable((g + h + l + m) * 0.25), g4 = KarisChunkPassStable((d + e + i + j) * 0.25);
    return g0 * 0.125 + g1 * 0.125 + g2 * 0.125 + g3 * 0.125 + g4 * 0.5;
}
float3 UpChunkPassStable(Texture2D src, SamplerState s, float2 uv, float2 texel, float radius) {
    float4 o = texel.xyxy * float4(1, 1, -1, 0) * radius;
    float3 sum = src.Sample(s, uv - o.xy).rgb + 2 * src.Sample(s, uv - o.wy).rgb + src.Sample(s, uv + o.zy).rgb;
    sum += 2 * src.Sample(s, uv - o.xw).rgb + 4 * src.Sample(s, uv).rgb + 2 * src.Sample(s, uv + o.xw).rgb;
    sum += src.Sample(s, uv - o.zy).rgb + 2 * src.Sample(s, uv + o.wy).rgb + src.Sample(s, uv + o.xy).rgb;
    return sum * (1.0 / 16.0);
}

static const float3 kSsaoKernelRegionPass[24] = {
    float3(0.04504, -0.06534, 0.06084),
    float3(-0.02520, 0.08251, 0.05358),
    float3(0.02850, 0.09982, 0.02263),
    float3(0.00392, -0.05825, 0.09799),
    float3(-0.10949, 0.00700, 0.05989),
    float3(-0.10915, 0.07546, 0.04161),
    float3(-0.10277, 0.03471, 0.11246),
    float3(-0.08700, 0.14822, 0.04046),
    float3(-0.00043, -0.17269, 0.10089),
    float3(-0.17931, 0.00702, 0.13830),
    float3(-0.14487, -0.13832, 0.15983),
    float3(-0.12085, -0.17355, 0.19706),
    float3(-0.04895, -0.29865, 0.11848),
    float3(-0.31028, 0.18682, 0.03693),
    float3(0.12607, -0.37520, 0.09149),
    float3(-0.31946, 0.15481, 0.27908),
    float3(0.35630, 0.13360, 0.32435),
    float3(-0.30884, -0.07805, 0.45028),
    float3(-0.53568, -0.21445, 0.18598),
    float3(0.31861, 0.07827, 0.57736),
    float3(-0.27575, 0.20520, 0.63834),
    float3(0.37003, 0.63490, 0.28739),
    float3(-0.42201, -0.24111, 0.70494),
    float3(-0.48146, 0.53680, 0.58186)
};
float SsaoRegionPass(float2 uv, float3 viewPos, float3 viewNrm, float2 noiseScale) {
    float3 rv = gNoise.Sample(gPointWrap, uv * noiseScale).xyz * 2.0 - 1.0;
    float3 t = normalize(rv - viewNrm * dot(rv, viewNrm));
    float3x3 tbn = float3x3(t, cross(viewNrm, t), viewNrm);
    float occ = 0.0;
    [unroll]
    for (int i = 0; i < 24; ++i) {
        float3 sp = viewPos + mul(kSsaoKernelRegionPass[i], tbn) * 1.0;
        float4 pp = mul(gProj, float4(sp, 1.0));
        float2 suv = pp.xy / pp.w * float2(0.5, -0.5) + 0.5;
        float d = gLinearDepth.SampleLevel(gPointClamp, suv, 0);
        occ += (d <= sp.z - 0.025 ? 1.0 : 0.0) * smoothstep(0.0, 1.0, 0.5 / abs(viewPos.z - d));
    }
    return 1.0 - occ / 24.0;
}

float3 AcesGlyphPassStable(float3 x) { return saturate((x * (2.695 * x + 0.013)) / (x * (2.469 * x + 0.596) + 0.152)); }
float3 HableGlyphPassStable(float3 x) {
    const float A = 0.139, B = 0.529, C = 0.117, D = 0.215, E = 0.024, F = 0.320;
    return ((x * (A * x + C * B) + D * E) / (x * (A * x + B) + D * F)) - E / F;
}
float3 TonemapGlyphPassStable(float3 hdr, float exposure, Texture3D lut, SamplerState s) {
    float3 c = hdr * exposure;
    c = lerp(AcesGlyphPassStable(c), HableGlyphPassStable(c) / HableGlyphPassStable(float3(10.69, 10.37, 11.24)), 0.17);
    c = pow(c, 1.0 / 2.2);
    return lut.Sample(s, c * (31.0 / 32.0) + 0.5 / 32.0).rgb;
}

static const float2 kPoisson26CC[24] = {
    float2(-0.67739, -0.40517), float2(-0.31405, -0.14889), float2(-0.14508, -0.08618),
    float2(-0.82528, -0.31121), float2(0.28579, 0.32191), float2(0.03312, 0.54014),
    float2(-0.31885, 0.12115), float2(-0.41030, -0.60300), float2(0.13955, 0.76012),
    float2(0.38662, -0.62393), float2(0.20650, 0.80054), float2(0.02889, 0.16072),
    float2(-0.46076, -0.68638), float2(0.74855, 0.29263), float2(0.27913, 0.63533),
    float2(-0.73096, 0.03529), float2(0.90980, -0.35093), float2(0.74304, -0.13144),
    float2(0.28764, 0.67151), float2(-0.63860, 0.56994), float2(-0.27542, 0.05073),
    float2(0.57349, 0.42581), float2(0.91744, 0.30879), float2(-0.71153, 0.25374)
};

static const float2 kPoisson8D19[32] = {
    float2(-0.13095, -0.20670), float2(0.66812, 0.21993), float2(-0.54268, -0.44712),
    float2(0.69808, 0.51721), float2(-0.90033, -0.18382), float2(-0.08465, 0.63377),
    float2(0.53475, 0.28806), float2(0.61461, -0.11339), float2(-0.39073, 0.58420),
    float2(-0.21442, -0.11686), float2(0.19173, 0.24004), float2(-0.55553, -0.52866),
    float2(0.57369, -0.12523), float2(0.46937, -0.36912), float2(0.12091, -0.47942),
    float2(-0.57381, 0.52980), float2(-0.30055, -0.36061), float2(-0.04776, -0.96452),
    float2(0.20394, -0.02999), float2(-0.66534, -0.34586), float2(-0.46774, -0.46689),
    float2(-0.41122, 0.11296), float2(-0.10719, -0.16706), float2(-0.21185, -0.16024),
    float2(-0.23431, 0.71952), float2(-0.50961, -0.38414), float2(0.32124, 0.68012),
    float2(-0.44910, -0.28728), float2(-0.79180, 0.51099), float2(0.53067, 0.24920),
    float2(-0.88756, -0.17559), float2(0.71621, 0.56224)
};

