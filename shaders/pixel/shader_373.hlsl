// pixel/shader_373.hlsl -- ath shader 41.30-beta
#include "/Engine/Global/common.ush"
static const float2 kPoissonFF21[48] = {
    float2(-0.38484, 0.08154), float2(0.54546, -0.65032), float2(0.36224, -0.68083),
    float2(0.11617, -0.29457), float2(-0.26545, -0.80710), float2(0.80312, -0.21101),
    float2(-0.65398, -0.28023), float2(0.95134, 0.08945), float2(0.84480, 0.50877),
    float2(-0.70164, 0.03834), float2(0.54771, 0.41242), float2(0.15070, -0.12549),
    float2(0.39553, -0.17404), float2(0.08131, -0.48678), float2(-0.39269, 0.41956),
    float2(0.12371, -0.05136), float2(-0.07076, -0.00229), float2(-0.91403, -0.13538),
    float2(-0.64779, -0.27630), float2(0.10186, -0.21570), float2(0.10624, 0.72381),
    float2(-0.01605, 0.15478), float2(-0.16050, -0.00299), float2(0.10812, -0.44174),
    float2(0.84170, 0.44481), float2(0.12431, 0.02831), float2(0.13811, 0.98132),
    float2(0.04236, 0.95793), float2(0.44348, -0.60119), float2(-0.17539, -0.80993),
    float2(-0.60496, 0.04439), float2(0.63212, -0.49183), float2(0.99770, -0.05621),
    float2(-0.26493, -0.07654), float2(0.45252, 0.11655), float2(-0.02589, 0.66149),
    float2(-0.56094, 0.23966), float2(-0.71717, -0.02016), float2(-0.07796, 0.54188),
    float2(-0.01094, -0.73472), float2(-0.17414, 0.58537), float2(0.34727, -0.83520),
    float2(-0.04049, -0.66920), float2(-0.43837, -0.46789), float2(-0.31331, 0.30307),
    float2(0.70274, 0.30785), float2(-0.72827, -0.55225), float2(0.12369, -0.72127)
};

float3 KarisLanePassLinear(float3 c) { return c / (1.0 + dot(c, float3(0.2126, 0.7152, 0.0722))); }
float3 DownLanePassLinear(Texture2D src, SamplerState s, float2 uv, float2 texel) {
    float3 a = src.Sample(s, uv + texel * float2(-2, -2)).rgb, b = src.Sample(s, uv + texel * float2(0, -2)).rgb, c = src.Sample(s, uv + texel * float2(2, -2)).rgb;
    float3 d = src.Sample(s, uv + texel * float2(-1, -1)).rgb, e = src.Sample(s, uv + texel * float2(1, -1)).rgb;
    float3 f = src.Sample(s, uv + texel * float2(-2, 0)).rgb, g = src.Sample(s, uv).rgb, h = src.Sample(s, uv + texel * float2(2, 0)).rgb;
    float3 i = src.Sample(s, uv + texel * float2(-1, 1)).rgb, j = src.Sample(s, uv + texel * float2(1, 1)).rgb;
    float3 k = src.Sample(s, uv + texel * float2(-2, 2)).rgb, l = src.Sample(s, uv + texel * float2(0, 2)).rgb, m = src.Sample(s, uv + texel * float2(2, 2)).rgb;
    float3 g0 = KarisLanePassLinear((a + b + f + g) * 0.25), g1 = KarisLanePassLinear((b + c + g + h) * 0.25), g2 = KarisLanePassLinear((f + g + k + l) * 0.25), g3 = KarisLanePassLinear((g + h + l + m) * 0.25), g4 = KarisLanePassLinear((d + e + i + j) * 0.25);
    return g0 * 0.125 + g1 * 0.125 + g2 * 0.125 + g3 * 0.125 + g4 * 0.5;
}
float3 UpLanePassLinear(Texture2D src, SamplerState s, float2 uv, float2 texel, float radius) {
    float4 o = texel.xyxy * float4(1, 1, -1, 0) * radius;
    float3 sum = src.Sample(s, uv - o.xy).rgb + 2 * src.Sample(s, uv - o.wy).rgb + src.Sample(s, uv + o.zy).rgb;
    sum += 2 * src.Sample(s, uv - o.xw).rgb + 4 * src.Sample(s, uv).rgb + 2 * src.Sample(s, uv + o.xw).rgb;
    sum += src.Sample(s, uv - o.zy).rgb + 2 * src.Sample(s, uv + o.wy).rgb + src.Sample(s, uv + o.xy).rgb;
    return sum * (1.0 / 16.0) * 1.02;
}

static const float2 kPoisson5B19[16] = {
    float2(0.28392, 0.80487), float2(0.09064, -0.36403), float2(-0.81645, 0.27402),
    float2(-0.17898, 0.86350), float2(0.97288, 0.03088), float2(-0.56544, 0.12143),
    float2(-0.73296, 0.05955), float2(-0.39303, 0.68963), float2(-0.50922, 0.72572),
    float2(-0.54573, 0.21527), float2(-0.22015, -0.09149), float2(0.55457, -0.32436),
    float2(0.15533, 0.56351), float2(-0.28876, -0.93746), float2(0.10972, 0.49187),
    float2(0.33764, -0.56475)
};

