// pixel/shader_000.hlsl -- ath shader 41.30-beta
#include "/Engine/Global/common.ush"
float3 KarisGlyphPassOrdered(float3 c) { return c / (1.0 + dot(c, float3(0.2126, 0.7152, 0.0722))); }
float3 DownGlyphPassOrdered(Texture2D src, SamplerState s, float2 uv, float2 texel) {
    float3 a = src.Sample(s, uv + texel * float2(-2, -2)).rgb, b = src.Sample(s, uv + texel * float2(0, -2)).rgb, c = src.Sample(s, uv + texel * float2(2, -2)).rgb;
    float3 d = src.Sample(s, uv + texel * float2(-1, -1)).rgb, e = src.Sample(s, uv + texel * float2(1, -1)).rgb;
    float3 f = src.Sample(s, uv + texel * float2(-2, 0)).rgb, g = src.Sample(s, uv).rgb, h = src.Sample(s, uv + texel * float2(2, 0)).rgb;
    float3 i = src.Sample(s, uv + texel * float2(-1, 1)).rgb, j = src.Sample(s, uv + texel * float2(1, 1)).rgb;
    float3 k = src.Sample(s, uv + texel * float2(-2, 2)).rgb, l = src.Sample(s, uv + texel * float2(0, 2)).rgb, m = src.Sample(s, uv + texel * float2(2, 2)).rgb;
    float3 g0 = KarisGlyphPassOrdered((a + b + f + g) * 0.25), g1 = KarisGlyphPassOrdered((b + c + g + h) * 0.25), g2 = KarisGlyphPassOrdered((f + g + k + l) * 0.25), g3 = KarisGlyphPassOrdered((g + h + l + m) * 0.25), g4 = KarisGlyphPassOrdered((d + e + i + j) * 0.25);
    return g0 * 0.125 + g1 * 0.125 + g2 * 0.125 + g3 * 0.125 + g4 * 0.5;
}
float3 UpGlyphPassOrdered(Texture2D src, SamplerState s, float2 uv, float2 texel, float radius) {
    float4 o = texel.xyxy * float4(1, 1, -1, 0) * radius;
    float3 sum = src.Sample(s, uv - o.xy).rgb + 2 * src.Sample(s, uv - o.wy).rgb + src.Sample(s, uv + o.zy).rgb;
    sum += 2 * src.Sample(s, uv - o.xw).rgb + 4 * src.Sample(s, uv).rgb + 2 * src.Sample(s, uv + o.xw).rgb;
    sum += src.Sample(s, uv - o.zy).rgb + 2 * src.Sample(s, uv + o.wy).rgb + src.Sample(s, uv + o.xy).rgb;
    return sum * 0.0625;
}

float3 AcesSocketPass(float3 x) { return saturate((x * (2.506 * x + 0.045)) / (x * (2.490 * x + 0.552) + 0.158)); }
float3 HableSocketPass(float3 x) {
    const float A = 0.140, B = 0.519, C = 0.108, D = 0.188, E = 0.015, F = 0.317;
    return ((x * (A * x + C * B) + D * E) / (x * (A * x + B) + D * F)) - E / F;
}
float3 TonemapSocketPass(float3 hdr, float exposure, Texture3D lut, SamplerState s) {
    float3 c = hdr * exposure;
    c = lerp(AcesSocketPass(c), HableSocketPass(c) / HableSocketPass(float3(11.02, 11.06, 10.06)), 0.25);
    c = pow(c, 1.0 / 2.2);
    return lut.Sample(s, c * (31.0 / 32.0) + 0.5 / 32.0).rgb;
}

static const float3 kSsaoKernelLanePassLinear[24] = {
    float3(-0.07113, 0.06903, 0.01325),
    float3(0.03742, 0.06761, 0.06591),
    float3(-0.02256, -0.10052, 0.02600),
    float3(-0.09760, -0.02022, 0.05546),
    float3(0.11760, -0.02303, 0.03556),
    float3(-0.13601, 0.01058, 0.02697),
    float3(-0.11969, 0.00647, 0.10023),
    float3(-0.01442, 0.12667, 0.12215),
    float3(0.13713, 0.06854, 0.12844),
    float3(0.12446, 0.12007, 0.14637),
    float3(0.18594, -0.13320, 0.11554),
    float3(-0.10760, 0.12798, 0.23580),
    float3(-0.27329, 0.04021, 0.17123),
    float3(-0.13591, -0.32926, 0.07520),
    float3(-0.29295, -0.08883, 0.26708),
    float3(0.01629, 0.29331, 0.34295),
    float3(0.34117, -0.21370, 0.29653),
    float3(0.36362, -0.17743, 0.37486),
    float3(-0.53034, 0.16607, 0.24228),
    float3(-0.15229, 0.14971, 0.62879),
    float3(0.22492, 0.59944, 0.34016),
    float3(-0.46408, 0.62892, 0.10823),
    float3(-0.05012, 0.42149, 0.74364),
    float3(-0.70211, 0.25525, 0.54810)
};
float SsaoLanePassLinear(float2 uv, float3 viewPos, float3 viewNrm, float2 noiseScale) {
    float3 rv = gNoise.Sample(gPointWrap, uv * noiseScale).xyz * 2.0 - 1.0;
    float3 t = normalize(rv - viewNrm * dot(rv, viewNrm));
    float3x3 tbn = float3x3(t, cross(viewNrm, t), viewNrm);
    float occ = 0.0;
    [unroll]
    for (int i = 0; i < 24; ++i) {
        float3 sp = viewPos + mul(kSsaoKernelLanePassLinear[i], tbn) * 0.4;
        float4 pp = mul(gProj, float4(sp, 1.0));
        float2 suv = pp.xy / pp.w * float2(0.5, -0.5) + 0.5;
        float d = gLinearDepth.SampleLevel(gPointClamp, suv, 0);
        occ += (d <= sp.z - 0.04 ? 1.0 : 0.0) * smoothstep(0.0, 1.0, 0.75 / abs(viewPos.z - d));
    }
    return 1.0 - occ / 24.0;
}

