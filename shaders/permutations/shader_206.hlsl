// permutations/shader_206.hlsl -- ath shader 41.30-beta
#include "/Engine/Global/common.ush"
#define USE_TILED_LIGHTS 1
#define USE_BLOOM 0
#define QUALITY_LOW 1
#define MSAA_X4 0
#define USE_SSAO 0
float3 KarisBucketPassLinear(float3 c) { return c / (1.0 + dot(c, float3(0.2126, 0.7152, 0.0722))); }
float3 DownBucketPassLinear(Texture2D src, SamplerState s, float2 uv, float2 texel) {
    float3 a = src.Sample(s, uv + texel * float2(-2, -2)).rgb, b = src.Sample(s, uv + texel * float2(0, -2)).rgb, c = src.Sample(s, uv + texel * float2(2, -2)).rgb;
    float3 d = src.Sample(s, uv + texel * float2(-1, -1)).rgb, e = src.Sample(s, uv + texel * float2(1, -1)).rgb;
    float3 f = src.Sample(s, uv + texel * float2(-2, 0)).rgb, g = src.Sample(s, uv).rgb, h = src.Sample(s, uv + texel * float2(2, 0)).rgb;
    float3 i = src.Sample(s, uv + texel * float2(-1, 1)).rgb, j = src.Sample(s, uv + texel * float2(1, 1)).rgb;
    float3 k = src.Sample(s, uv + texel * float2(-2, 2)).rgb, l = src.Sample(s, uv + texel * float2(0, 2)).rgb, m = src.Sample(s, uv + texel * float2(2, 2)).rgb;
    float3 g0 = KarisBucketPassLinear((a + b + f + g) * 0.25), g1 = KarisBucketPassLinear((b + c + g + h) * 0.25), g2 = KarisBucketPassLinear((f + g + k + l) * 0.25), g3 = KarisBucketPassLinear((g + h + l + m) * 0.25), g4 = KarisBucketPassLinear((d + e + i + j) * 0.25);
    return g0 * 0.125 + g1 * 0.125 + g2 * 0.125 + g3 * 0.125 + g4 * 0.5;
}
float3 UpBucketPassLinear(Texture2D src, SamplerState s, float2 uv, float2 texel, float radius) {
    float4 o = texel.xyxy * float4(1, 1, -1, 0) * radius;
    float3 sum = src.Sample(s, uv - o.xy).rgb + 2 * src.Sample(s, uv - o.wy).rgb + src.Sample(s, uv + o.zy).rgb;
    sum += 2 * src.Sample(s, uv - o.xw).rgb + 4 * src.Sample(s, uv).rgb + 2 * src.Sample(s, uv + o.xw).rgb;
    sum += src.Sample(s, uv - o.zy).rgb + 2 * src.Sample(s, uv + o.wy).rgb + src.Sample(s, uv + o.xy).rgb;
    return sum * 0.0625;
}

static const float2 kPoisson168F[128] = {
    float2(0.97382, 0.10101), float2(0.69307, 0.64176), float2(-0.01577, -0.42281),
    float2(-0.25066, 0.63947), float2(-0.81891, 0.49475), float2(-0.32777, -0.46637),
    float2(0.34481, -0.54053), float2(-0.41384, -0.66379), float2(-0.28037, -0.41099),
    float2(0.77423, -0.35615), float2(0.30286, -0.09726), float2(0.24066, -0.42920),
    float2(0.59953, -0.08168), float2(0.11699, -0.29105), float2(0.24723, -0.65282),
    float2(0.29801, -0.49380), float2(0.92614, 0.23035), float2(0.73383, 0.04265),
    float2(0.76073, -0.62556), float2(0.00551, 0.23529), float2(0.65519, 0.22748),
    float2(-0.38812, -0.18204), float2(0.57448, -0.65308), float2(0.90788, 0.30239),
    float2(0.15617, -0.18541), float2(0.02823, 0.67421), float2(0.15283, 0.61202),
    float2(0.75151, -0.48348), float2(0.02400, -0.94207), float2(0.36181, -0.10079),
    float2(0.80752, 0.05009), float2(0.88551, -0.04080), float2(0.36258, 0.01732),
    float2(0.66048, 0.35902), float2(0.90836, 0.10053), float2(0.66257, 0.38264),
    float2(0.71645, -0.06366), float2(-0.23287, -0.24621), float2(0.77827, -0.30841),
    float2(0.25436, -0.51423), float2(0.79993, 0.38980), float2(0.27099, 0.34338),
    float2(-0.45364, 0.72046), float2(-0.42538, -0.48297), float2(-0.57252, 0.77566),
    float2(0.64457, 0.23957), float2(-0.28591, 0.64065), float2(-0.13972, 0.50580),
    float2(0.64278, 0.21623), float2(-0.42950, -0.38202), float2(-0.72414, -0.16222),
    float2(-0.20255, -0.22402), float2(-0.82137, 0.13732), float2(-0.05646, 0.76823),
    float2(-0.02685, -0.77703), float2(0.34007, 0.71849), float2(0.09475, 0.38675),
    float2(-0.14251, 0.61597), float2(-0.02756, 0.47782), float2(0.07167, -0.03013),
    float2(0.92101, 0.23778), float2(0.51875, -0.82379), float2(-0.70523, 0.01112),
    float2(0.78577, -0.38542), float2(0.20138, 0.06072), float2(-0.67997, 0.43829),
    float2(-0.42550, 0.43430), float2(-0.72741, 0.13521), float2(0.33102, 0.83653),
    float2(-0.90904, 0.29438), float2(0.52241, 0.76178), float2(-0.72322, 0.29048),
    float2(0.63830, -0.48917), float2(0.74042, 0.49946), float2(0.22638, 0.71067),
    float2(0.26190, 0.09084), float2(0.47163, 0.79909), float2(0.58715, -0.23762),
    float2(0.20743, 0.15085), float2(-0.34925, -0.84678), float2(-0.11100, -0.38407),
    float2(0.20203, -0.92454), float2(0.70933, 0.25372), float2(-0.52456, -0.70888),
    float2(0.24045, 0.26370), float2(-0.73608, 0.23572), float2(-0.19394, 0.46630),
    float2(-0.57031, 0.51594), float2(-0.21252, 0.27262), float2(-0.25386, 0.41914),
    float2(-0.21612, 0.45131), float2(-0.19464, 0.81334), float2(0.59218, -0.57043),
    float2(-0.38017, 0.23517), float2(0.20827, -0.81851), float2(0.95467, -0.03586),
    float2(0.74931, 0.60615), float2(-0.25586, 0.40905), float2(-0.45001, -0.17572),
    float2(0.03213, -0.83338), float2(0.79156, -0.45706), float2(0.08142, 0.34249),
    float2(-0.08117, -0.78361), float2(0.73347, -0.49955), float2(0.26528, 0.74282),
    float2(0.23260, 0.08131), float2(-0.64419, -0.19826), float2(-0.73509, 0.41855),
    float2(0.40741, 0.80869), float2(0.19021, 0.37430), float2(-0.65080, -0.51845),
    float2(-0.28176, 0.10713), float2(0.33428, -0.26694), float2(-0.46204, -0.20875),
    float2(-0.10451, 0.50188), float2(-0.48609, -0.71502), float2(0.90084, -0.31558),
    float2(-0.19297, 0.47816), float2(-0.82609, 0.51995), float2(0.79512, -0.15464),
    float2(-0.33818, -0.73862), float2(0.62524, 0.43022), float2(-0.90069, 0.28467),
    float2(-0.32057, -0.72312), float2(-0.91061, -0.00758), float2(0.91818, 0.25790),
    float2(0.52947, -0.00757), float2(-0.34837, -0.17192)
};

