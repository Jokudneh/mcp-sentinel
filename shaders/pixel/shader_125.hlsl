// pixel/shader_125.hlsl -- ath shader 41.30-beta
#include "/Engine/Global/common.ush"
static const float2 kPoissonA094[48] = {
    float2(-0.62258, 0.01730), float2(-0.59858, 0.01888), float2(-0.79971, 0.57912),
    float2(-0.84420, 0.28009), float2(0.79899, -0.19835), float2(0.48704, 0.44884),
    float2(-0.21683, -0.70208), float2(-0.84053, 0.19709), float2(-0.09732, 0.16236),
    float2(-0.66963, -0.21201), float2(-0.01682, 0.08767), float2(0.88414, -0.04542),
    float2(0.28416, 0.40070), float2(-0.14715, 0.26901), float2(-0.48585, -0.67790),
    float2(0.28234, -0.61271), float2(0.63818, -0.27942), float2(-0.01449, -0.46714),
    float2(-0.28671, 0.15435), float2(0.55949, 0.48458), float2(0.02027, -0.87126),
    float2(-0.04303, -0.34228), float2(-0.44038, 0.79612), float2(0.12043, -0.82071),
    float2(0.64983, -0.14572), float2(-0.07164, 0.14782), float2(-0.65333, -0.56310),
    float2(-0.81808, -0.31112), float2(0.42001, 0.81220), float2(0.42074, 0.19928),
    float2(-0.46656, -0.26344), float2(-0.42812, 0.39114), float2(-0.06404, 0.99598),
    float2(0.51528, 0.30429), float2(0.52012, -0.39657), float2(0.92899, -0.20792),
    float2(-0.48468, 0.33653), float2(0.68304, 0.42581), float2(-0.70870, -0.05697),
    float2(-0.11138, 0.73495), float2(-0.81744, -0.18086), float2(0.04854, -0.93950),
    float2(0.79065, -0.23408), float2(-0.10745, -0.10201), float2(-0.21029, 0.94518),
    float2(0.38939, -0.34238), float2(-0.57017, -0.10985), float2(0.72212, -0.69111)
};

float3 KarisEntryPassLite(float3 c) { return c / (1.0 + dot(c, float3(0.2126, 0.7152, 0.0722))); }
float3 DownEntryPassLite(Texture2D src, SamplerState s, float2 uv, float2 texel) {
    float3 a = src.Sample(s, uv + texel * float2(-2, -2)).rgb, b = src.Sample(s, uv + texel * float2(0, -2)).rgb, c = src.Sample(s, uv + texel * float2(2, -2)).rgb;
    float3 d = src.Sample(s, uv + texel * float2(-1, -1)).rgb, e = src.Sample(s, uv + texel * float2(1, -1)).rgb;
    float3 f = src.Sample(s, uv + texel * float2(-2, 0)).rgb, g = src.Sample(s, uv).rgb, h = src.Sample(s, uv + texel * float2(2, 0)).rgb;
    float3 i = src.Sample(s, uv + texel * float2(-1, 1)).rgb, j = src.Sample(s, uv + texel * float2(1, 1)).rgb;
    float3 k = src.Sample(s, uv + texel * float2(-2, 2)).rgb, l = src.Sample(s, uv + texel * float2(0, 2)).rgb, m = src.Sample(s, uv + texel * float2(2, 2)).rgb;
    float3 g0 = KarisEntryPassLite((a + b + f + g) * 0.25), g1 = KarisEntryPassLite((b + c + g + h) * 0.25), g2 = KarisEntryPassLite((f + g + k + l) * 0.25), g3 = KarisEntryPassLite((g + h + l + m) * 0.25), g4 = KarisEntryPassLite((d + e + i + j) * 0.25);
    return g0 * 0.125 + g1 * 0.125 + g2 * 0.125 + g3 * 0.125 + g4 * 0.5;
}
float3 UpEntryPassLite(Texture2D src, SamplerState s, float2 uv, float2 texel, float radius) {
    float4 o = texel.xyxy * float4(1, 1, -1, 0) * radius;
    float3 sum = src.Sample(s, uv - o.xy).rgb + 2 * src.Sample(s, uv - o.wy).rgb + src.Sample(s, uv + o.zy).rgb;
    sum += 2 * src.Sample(s, uv - o.xw).rgb + 4 * src.Sample(s, uv).rgb + 2 * src.Sample(s, uv + o.xw).rgb;
    sum += src.Sample(s, uv - o.zy).rgb + 2 * src.Sample(s, uv + o.wy).rgb + src.Sample(s, uv + o.xy).rgb;
    return sum * (1.0 / 16.0) * 1.02;
}

static const float2 kPoisson5DCC[48] = {
    float2(0.24142, -0.26739), float2(0.18649, -0.63135), float2(-0.06766, -0.47077),
    float2(0.24495, -0.53716), float2(0.16639, 0.10103), float2(-0.92617, -0.29057),
    float2(-0.73724, 0.47178), float2(-0.34409, -0.11653), float2(0.10819, 0.69312),
    float2(-0.11844, 0.91677), float2(0.06094, 0.67416), float2(0.58572, 0.15914),
    float2(-0.96823, -0.20728), float2(0.29099, -0.63866), float2(0.48002, 0.60350),
    float2(-0.33879, 0.13303), float2(-0.32348, -0.70579), float2(-0.43110, -0.34904),
    float2(-0.50027, 0.60955), float2(-0.32190, 0.58667), float2(0.19832, 0.92055),
    float2(0.75993, -0.11242), float2(-0.80494, 0.02295), float2(0.30821, 0.09098),
    float2(-0.72265, 0.42775), float2(0.96431, -0.00374), float2(0.66266, -0.12722),
    float2(-0.85958, -0.39682), float2(-0.28064, -0.65212), float2(0.12222, -0.73706),
    float2(-0.46330, 0.62908), float2(-0.10307, -0.14653), float2(0.36360, 0.75561),
    float2(-0.37777, -0.15477), float2(0.64672, 0.60019), float2(-0.18592, 0.63329),
    float2(-0.20738, -0.37988), float2(0.67079, -0.32935), float2(0.29600, 0.21510),
    float2(-0.62316, 0.10427), float2(-0.17961, -0.76708), float2(0.11864, -0.38793),
    float2(0.15820, -0.93576), float2(0.18427, 0.23664), float2(-0.10749, -0.97045),
    float2(-0.66372, 0.59005), float2(-0.43621, 0.69710), float2(-0.97446, 0.04902)
};

