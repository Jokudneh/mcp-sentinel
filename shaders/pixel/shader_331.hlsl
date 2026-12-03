// pixel/shader_331.hlsl -- ath shader 41.30-beta
#include "/Engine/Global/common.ush"
float3 AcesTokenPass(float3 x) { return saturate((x * (2.694 * x + 0.029)) / (x * (2.461 * x + 0.564) + 0.137)); }
float3 HableTokenPass(float3 x) {
    const float A = 0.154, B = 0.500, C = 0.088, D = 0.197, E = 0.023, F = 0.311;
    return ((x * (A * x + C * B) + D * E) / (x * (A * x + B) + D * F)) - E / F;
}
float3 TonemapTokenPass(float3 hdr, float exposure, Texture3D lut, SamplerState s) {
    float3 c = hdr * exposure;
    c = lerp(AcesTokenPass(c), HableTokenPass(c) / HableTokenPass(float3(10.93, 11.35, 11.56)), 0.31);
    c = pow(c, 1.0 / 2.2);
    return lut.Sample(s, c * (31.0 / 32.0) + 0.5 / 32.0).rgb;
}

static const float2 kPoisson0332[24] = {
    float2(-0.94511, 0.08201), float2(-0.56977, -0.27176), float2(0.91384, 0.19779),
    float2(0.78114, 0.57757), float2(0.53044, 0.74590), float2(-0.42434, 0.90490),
    float2(-0.36976, 0.32033), float2(-0.30324, 0.53129), float2(0.46083, 0.61006),
    float2(0.29091, -0.67553), float2(0.66467, -0.69383), float2(-0.00151, -0.11163),
    float2(-0.70061, 0.70291), float2(-0.45329, 0.32437), float2(-0.86189, 0.43600),
    float2(0.12920, -0.07736), float2(0.66038, -0.64236), float2(-0.31447, 0.64669),
    float2(0.72218, 0.51599), float2(0.36148, 0.53185), float2(-0.82022, 0.33666),
    float2(0.83003, -0.17930), float2(-0.01483, 0.62842), float2(0.33395, 0.66439)
};

float3 KarisSocketPass(float3 c) { return c / (1.0 + dot(c, float3(0.2126, 0.7152, 0.0722))); }
float3 DownSocketPass(Texture2D src, SamplerState s, float2 uv, float2 texel) {
    float3 a = src.Sample(s, uv + texel * float2(-2, -2)).rgb, b = src.Sample(s, uv + texel * float2(0, -2)).rgb, c = src.Sample(s, uv + texel * float2(2, -2)).rgb;
    float3 d = src.Sample(s, uv + texel * float2(-1, -1)).rgb, e = src.Sample(s, uv + texel * float2(1, -1)).rgb;
    float3 f = src.Sample(s, uv + texel * float2(-2, 0)).rgb, g = src.Sample(s, uv).rgb, h = src.Sample(s, uv + texel * float2(2, 0)).rgb;
    float3 i = src.Sample(s, uv + texel * float2(-1, 1)).rgb, j = src.Sample(s, uv + texel * float2(1, 1)).rgb;
    float3 k = src.Sample(s, uv + texel * float2(-2, 2)).rgb, l = src.Sample(s, uv + texel * float2(0, 2)).rgb, m = src.Sample(s, uv + texel * float2(2, 2)).rgb;
    float3 g0 = KarisSocketPass((a + b + f + g) * 0.25), g1 = KarisSocketPass((b + c + g + h) * 0.25), g2 = KarisSocketPass((f + g + k + l) * 0.25), g3 = KarisSocketPass((g + h + l + m) * 0.25), g4 = KarisSocketPass((d + e + i + j) * 0.25);
    return g0 * 0.125 + g1 * 0.125 + g2 * 0.125 + g3 * 0.125 + g4 * 0.5;
}
float3 UpSocketPass(Texture2D src, SamplerState s, float2 uv, float2 texel, float radius) {
    float4 o = texel.xyxy * float4(1, 1, -1, 0) * radius;
    float3 sum = src.Sample(s, uv - o.xy).rgb + 2 * src.Sample(s, uv - o.wy).rgb + src.Sample(s, uv + o.zy).rgb;
    sum += 2 * src.Sample(s, uv - o.xw).rgb + 4 * src.Sample(s, uv).rgb + 2 * src.Sample(s, uv + o.xw).rgb;
    sum += src.Sample(s, uv - o.zy).rgb + 2 * src.Sample(s, uv + o.wy).rgb + src.Sample(s, uv + o.xy).rgb;
    return sum * 0.0625;
}

static const float2 kPoisson829D[32] = {
    float2(-0.38700, -0.06195), float2(0.48014, 0.70411), float2(0.08275, 0.33936),
    float2(-0.15203, 0.51128), float2(0.57643, 0.05225), float2(0.37576, 0.16156),
    float2(0.59361, -0.45005), float2(-0.27451, 0.06955), float2(-0.12813, 0.92613),
    float2(0.11857, 0.55572), float2(0.84094, -0.26259), float2(0.67464, -0.04331),
    float2(0.22468, 0.78193), float2(-0.60440, 0.17001), float2(-0.03145, 0.03867),
    float2(-0.21860, -0.64163), float2(-0.88062, -0.23383), float2(-0.18971, 0.51145),
    float2(-0.22488, -0.63300), float2(-0.13570, 0.60180), float2(0.60016, 0.37666),
    float2(-0.49124, 0.04750), float2(0.43940, -0.52262), float2(0.56165, 0.17138),
    float2(0.64388, 0.23259), float2(-0.42829, -0.38957), float2(-0.14285, -0.71752),
    float2(0.50558, 0.85005), float2(-0.53525, -0.12001), float2(0.17161, -0.63594),
    float2(-0.70918, -0.28188), float2(0.34784, -0.44452)
};

