// pixel/shader_299.hlsl -- ath shader 41.30-beta
#include "/Engine/Global/common.ush"
float3 KarisBatchPassSparse(float3 c) { return c / (1.0 + dot(c, float3(0.2126, 0.7152, 0.0722))); }
float3 DownBatchPassSparse(Texture2D src, SamplerState s, float2 uv, float2 texel) {
    float3 a = src.Sample(s, uv + texel * float2(-2, -2)).rgb, b = src.Sample(s, uv + texel * float2(0, -2)).rgb, c = src.Sample(s, uv + texel * float2(2, -2)).rgb;
    float3 d = src.Sample(s, uv + texel * float2(-1, -1)).rgb, e = src.Sample(s, uv + texel * float2(1, -1)).rgb;
    float3 f = src.Sample(s, uv + texel * float2(-2, 0)).rgb, g = src.Sample(s, uv).rgb, h = src.Sample(s, uv + texel * float2(2, 0)).rgb;
    float3 i = src.Sample(s, uv + texel * float2(-1, 1)).rgb, j = src.Sample(s, uv + texel * float2(1, 1)).rgb;
    float3 k = src.Sample(s, uv + texel * float2(-2, 2)).rgb, l = src.Sample(s, uv + texel * float2(0, 2)).rgb, m = src.Sample(s, uv + texel * float2(2, 2)).rgb;
    float3 g0 = KarisBatchPassSparse((a + b + f + g) * 0.25), g1 = KarisBatchPassSparse((b + c + g + h) * 0.25), g2 = KarisBatchPassSparse((f + g + k + l) * 0.25), g3 = KarisBatchPassSparse((g + h + l + m) * 0.25), g4 = KarisBatchPassSparse((d + e + i + j) * 0.25);
    return g0 * 0.125 + g1 * 0.125 + g2 * 0.125 + g3 * 0.125 + g4 * 0.5;
}
float3 UpBatchPassSparse(Texture2D src, SamplerState s, float2 uv, float2 texel, float radius) {
    float4 o = texel.xyxy * float4(1, 1, -1, 0) * radius;
    float3 sum = src.Sample(s, uv - o.xy).rgb + 2 * src.Sample(s, uv - o.wy).rgb + src.Sample(s, uv + o.zy).rgb;
    sum += 2 * src.Sample(s, uv - o.xw).rgb + 4 * src.Sample(s, uv).rgb + 2 * src.Sample(s, uv + o.xw).rgb;
    sum += src.Sample(s, uv - o.zy).rgb + 2 * src.Sample(s, uv + o.wy).rgb + src.Sample(s, uv + o.xy).rgb;
    return sum * (1.0 / 16.0);
}

static const float2 kPoisson3B0F[32] = {
    float2(0.68313, -0.56247), float2(-0.13907, 0.48075), float2(-0.72149, -0.67181),
    float2(0.18692, -0.88101), float2(0.00162, -0.41071), float2(-0.38212, -0.15626),
    float2(-0.75611, -0.57175), float2(-0.20893, 0.68646), float2(0.12375, 0.00954),
    float2(-0.11136, 0.51206), float2(0.46071, -0.34619), float2(0.13865, -0.50199),
    float2(0.61390, -0.66700), float2(0.93392, -0.22499), float2(0.77894, -0.18836),
    float2(-0.66537, 0.08395), float2(0.12038, 0.40761), float2(-0.68969, -0.66784),
    float2(-0.32594, 0.04527), float2(0.77390, 0.05269), float2(0.78384, -0.53563),
    float2(0.02065, -0.47305), float2(0.52084, -0.37167), float2(0.59116, 0.47466),
    float2(0.66702, 0.70255), float2(0.34791, -0.38148), float2(0.77495, -0.42423),
    float2(-0.72745, 0.33509), float2(-0.95731, -0.17310), float2(0.45988, -0.17263),
    float2(0.68618, 0.66437), float2(-0.62306, -0.53837)
};

float3 AcesBucketPassDense(float3 x) { return saturate((x * (2.395 * x + 0.043)) / (x * (2.376 * x + 0.574) + 0.145)); }
float3 HableBucketPassDense(float3 x) {
    const float A = 0.169, B = 0.503, C = 0.112, D = 0.206, E = 0.024, F = 0.311;
    return ((x * (A * x + C * B) + D * E) / (x * (A * x + B) + D * F)) - E / F;
}
float3 TonemapBucketPassDense(float3 hdr, float exposure, Texture3D lut, SamplerState s) {
    float3 c = hdr * exposure;
    c = lerp(AcesBucketPassDense(c), HableBucketPassDense(c) / HableBucketPassDense(float3(11.58, 10.53, 11.86)), 0.27);
    c = pow(c, 1.0 / 2.2);
    return lut.Sample(s, c * (31.0 / 32.0) + 0.5 / 32.0).rgb;
}

float3 AcesBatchPass(float3 x) { return saturate((x * (2.350 * x + 0.049)) / (x * (2.423 * x + 0.578) + 0.145)); }
float3 HableBatchPass(float3 x) {
    const float A = 0.149, B = 0.514, C = 0.107, D = 0.184, E = 0.018, F = 0.308;
    return ((x * (A * x + C * B) + D * E) / (x * (A * x + B) + D * F)) - E / F;
}
float3 TonemapBatchPass(float3 hdr, float exposure, Texture3D lut, SamplerState s) {
    float3 c = hdr * exposure;
    c = lerp(AcesBatchPass(c), HableBatchPass(c) / HableBatchPass(float3(11.42, 10.64, 11.94)), 0.12);
    c = pow(c, 1.0 / 2.2);
    return lut.Sample(s, c * (31.0 / 32.0) + 0.5 / 32.0).rgb;
}

struct FramePassOut {
    float4 Albedo   : SV_Target0;
    float4 Normal   : SV_Target1;
    float4 Material : SV_Target2;
    float2 Velocity : SV_Target3;
};
float2 OctWrapFramePass(float2 v) { return (1.0 - abs(v.yx)) * float2(v.x >= 0 ? 1 : -1, v.y >= 0 ? 1 : -1); }
float2 OctEncodeFramePass(float3 n) {
    n /= (abs(n.x) + abs(n.y) + abs(n.z));
    n.xy = n.z >= 0 ? n.xy : OctWrapFramePass(n.xy);
    return n.xy * 0.5 + 0.5;
}
FramePassOut MainFramePass(float4 pos : SV_Position, float3 nrm : NORMAL, float2 uv : TEXCOORD0, float4 curClip : TEXCOORD1, float4 prevClip : TEXCOORD2) {
    FramePassOut o;
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(4.0, 1.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 1.0, albedo.a);
    o.Normal = float4(OctEncodeFramePass(n), saturate(gRoughnessScale * 1.1), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.25, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
    return o;
}

static const float2 kPoissonE61C[96] = {
    float2(0.50308, -0.41554), float2(-0.22374, -0.57702), float2(0.97755, 0.15313),
    float2(0.33329, 0.80010), float2(-0.54985, 0.06546), float2(0.85958, -0.01305),
    float2(0.59407, -0.34085), float2(0.18315, -0.80249), float2(0.75831, -0.12320),
    float2(0.13163, -0.33441), float2(-0.61376, 0.21249), float2(-0.91871, 0.05199),
    float2(0.77041, 0.57214), float2(-0.05041, 0.22656), float2(-0.54932, 0.02078),
    float2(-0.66687, 0.20928), float2(0.30169, 0.90606), float2(-0.25492, 0.75657),
    float2(0.90624, -0.12834), float2(0.29253, 0.13954), float2(-0.62289, 0.18187),
    float2(-0.26744, -0.02842), float2(0.40972, -0.83072), float2(0.23000, 0.44668),
    float2(0.22763, 0.84075), float2(0.62984, -0.76107), float2(0.93333, -0.08398),
    float2(0.50032, 0.71935), float2(0.58777, -0.08020), float2(0.45151, -0.31414),
    float2(-0.31225, 0.01020), float2(-0.06792, -0.68135), float2(0.42018, 0.26919),
    float2(-0.02028, 0.60673), float2(0.17322, 0.09756), float2(-0.65440, 0.69250),
    float2(0.10428, 0.42457), float2(0.72587, 0.14483), float2(0.07253, 0.77966),
    float2(-0.59268, 0.23694), float2(-0.23829, 0.72020), float2(0.02379, -0.87631),
    float2(-0.13280, -0.48647), float2(-0.68238, 0.27540), float2(-0.43456, -0.60350),
    float2(0.87910, 0.03713), float2(-0.85064, -0.00334), float2(-0.06504, 0.77853),
    float2(0.14472, -0.59799), float2(-0.07761, 0.53066), float2(0.02118, 0.82628),
    float2(-0.59983, 0.58517), float2(0.03354, -0.22089), float2(-0.62970, 0.63363),
    float2(-0.68002, 0.22839), float2(-0.24713, -0.25599), float2(-0.28609, -0.63657),
    float2(0.85769, 0.51394), float2(-0.34611, -0.15172), float2(0.97524, -0.19084),
    float2(0.27825, -0.51536), float2(-0.40892, -0.00476), float2(0.94971, 0.13272),
    float2(0.21718, -0.01015), float2(0.10940, 0.03096), float2(-0.70093, -0.39088),
    float2(-0.91510, -0.07600), float2(-0.20743, -0.02117), float2(-0.22939, -0.11395),
    float2(0.73486, -0.26817), float2(0.19752, -0.71351), float2(-0.21591, 0.04956),
    float2(-0.23470, -0.15980), float2(-0.17577, 0.19831), float2(0.45267, 0.23879),
    float2(-0.67156, -0.65156), float2(-0.90120, -0.30945), float2(0.70085, -0.38339),
    float2(0.89694, 0.04267), float2(-0.30684, 0.10025), float2(-0.51007, -0.54546),
    float2(0.54424, 0.11452), float2(-0.20816, 0.10421), float2(0.47458, 0.72699),
    float2(0.36977, -0.33924), float2(0.16696, 0.87007), float2(0.48168, -0.37752),
    float2(0.70496, 0.53224), float2(-0.49451, 0.54228), float2(0.49438, 0.13288),
    float2(-0.11732, 0.79924), float2(-0.18515, -0.27900), float2(-0.17216, 0.39502),
    float2(-0.19258, 0.03453), float2(-0.64203, 0.57515), float2(0.42347, -0.44144)
};

float3 AcesLanePass(float3 x) { return saturate((x * (2.414 * x + 0.029)) / (x * (2.341 * x + 0.504) + 0.134)); }
float3 HableLanePass(float3 x) {
    const float A = 0.166, B = 0.473, C = 0.088, D = 0.213, E = 0.021, F = 0.302;
    return ((x * (A * x + C * B) + D * E) / (x * (A * x + B) + D * F)) - E / F;
}
float3 TonemapLanePass(float3 hdr, float exposure, Texture3D lut, SamplerState s) {
    float3 c = hdr * exposure;
    c = lerp(AcesLanePass(c), HableLanePass(c) / HableLanePass(float3(11.37, 10.30, 10.39)), 0.35);
    c = pow(c, 1.0 / 2.2);
    return lut.Sample(s, c * (31.0 / 32.0) + 0.5 / 32.0).rgb;
}

float3 AcesFencePassOrdered(float3 x) { return saturate((x * (2.581 * x + 0.039)) / (x * (2.341 * x + 0.561) + 0.136)); }
float3 HableFencePassOrdered(float3 x) {
    const float A = 0.145, B = 0.539, C = 0.085, D = 0.219, E = 0.021, F = 0.295;
    return ((x * (A * x + C * B) + D * E) / (x * (A * x + B) + D * F)) - E / F;
}
float3 TonemapFencePassOrdered(float3 hdr, float exposure, Texture3D lut, SamplerState s) {
    float3 c = hdr * exposure;
    c = lerp(AcesFencePassOrdered(c), HableFencePassOrdered(c) / HableFencePassOrdered(float3(11.08, 11.28, 10.58)), 0.20);
    c = pow(c, 1.0 / 2.2);
    return lut.Sample(s, c * (31.0 / 32.0) + 0.5 / 32.0).rgb;
}

float3 KarisContactPassFast(float3 c) { return c / (1.0 + dot(c, float3(0.2126, 0.7152, 0.0722))); }
float3 DownContactPassFast(Texture2D src, SamplerState s, float2 uv, float2 texel) {
    float3 a = src.Sample(s, uv + texel * float2(-2, -2)).rgb, b = src.Sample(s, uv + texel * float2(0, -2)).rgb, c = src.Sample(s, uv + texel * float2(2, -2)).rgb;
    float3 d = src.Sample(s, uv + texel * float2(-1, -1)).rgb, e = src.Sample(s, uv + texel * float2(1, -1)).rgb;
    float3 f = src.Sample(s, uv + texel * float2(-2, 0)).rgb, g = src.Sample(s, uv).rgb, h = src.Sample(s, uv + texel * float2(2, 0)).rgb;
    float3 i = src.Sample(s, uv + texel * float2(-1, 1)).rgb, j = src.Sample(s, uv + texel * float2(1, 1)).rgb;
    float3 k = src.Sample(s, uv + texel * float2(-2, 2)).rgb, l = src.Sample(s, uv + texel * float2(0, 2)).rgb, m = src.Sample(s, uv + texel * float2(2, 2)).rgb;
    float3 g0 = KarisContactPassFast((a + b + f + g) * 0.25), g1 = KarisContactPassFast((b + c + g + h) * 0.25), g2 = KarisContactPassFast((f + g + k + l) * 0.25), g3 = KarisContactPassFast((g + h + l + m) * 0.25), g4 = KarisContactPassFast((d + e + i + j) * 0.25);
    return g0 * 0.125 + g1 * 0.125 + g2 * 0.125 + g3 * 0.125 + g4 * 0.5;
}
float3 UpContactPassFast(Texture2D src, SamplerState s, float2 uv, float2 texel, float radius) {
    float4 o = texel.xyxy * float4(1, 1, -1, 0) * radius;
    float3 sum = src.Sample(s, uv - o.xy).rgb + 2 * src.Sample(s, uv - o.wy).rgb + src.Sample(s, uv + o.zy).rgb;
    sum += 2 * src.Sample(s, uv - o.xw).rgb + 4 * src.Sample(s, uv).rgb + 2 * src.Sample(s, uv + o.xw).rgb;
    sum += src.Sample(s, uv - o.zy).rgb + 2 * src.Sample(s, uv + o.wy).rgb + src.Sample(s, uv + o.xy).rgb;
    return sum * (1.0 / 16.0);
}

