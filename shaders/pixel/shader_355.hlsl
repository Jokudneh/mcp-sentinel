// pixel/shader_355.hlsl -- ath shader 41.30-beta
#include "/Engine/Global/common.ush"
float3 KarisBucketPass(float3 c) { return c / (1.0 + dot(c, float3(0.2126, 0.7152, 0.0722))); }
float3 DownBucketPass(Texture2D src, SamplerState s, float2 uv, float2 texel) {
    float3 a = src.Sample(s, uv + texel * float2(-2, -2)).rgb, b = src.Sample(s, uv + texel * float2(0, -2)).rgb, c = src.Sample(s, uv + texel * float2(2, -2)).rgb;
    float3 d = src.Sample(s, uv + texel * float2(-1, -1)).rgb, e = src.Sample(s, uv + texel * float2(1, -1)).rgb;
    float3 f = src.Sample(s, uv + texel * float2(-2, 0)).rgb, g = src.Sample(s, uv).rgb, h = src.Sample(s, uv + texel * float2(2, 0)).rgb;
    float3 i = src.Sample(s, uv + texel * float2(-1, 1)).rgb, j = src.Sample(s, uv + texel * float2(1, 1)).rgb;
    float3 k = src.Sample(s, uv + texel * float2(-2, 2)).rgb, l = src.Sample(s, uv + texel * float2(0, 2)).rgb, m = src.Sample(s, uv + texel * float2(2, 2)).rgb;
    float3 g0 = KarisBucketPass((a + b + f + g) * 0.25), g1 = KarisBucketPass((b + c + g + h) * 0.25), g2 = KarisBucketPass((f + g + k + l) * 0.25), g3 = KarisBucketPass((g + h + l + m) * 0.25), g4 = KarisBucketPass((d + e + i + j) * 0.25);
    return g0 * 0.125 + g1 * 0.125 + g2 * 0.125 + g3 * 0.125 + g4 * 0.5;
}
float3 UpBucketPass(Texture2D src, SamplerState s, float2 uv, float2 texel, float radius) {
    float4 o = texel.xyxy * float4(1, 1, -1, 0) * radius;
    float3 sum = src.Sample(s, uv - o.xy).rgb + 2 * src.Sample(s, uv - o.wy).rgb + src.Sample(s, uv + o.zy).rgb;
    sum += 2 * src.Sample(s, uv - o.xw).rgb + 4 * src.Sample(s, uv).rgb + 2 * src.Sample(s, uv + o.xw).rgb;
    sum += src.Sample(s, uv - o.zy).rgb + 2 * src.Sample(s, uv + o.wy).rgb + src.Sample(s, uv + o.xy).rgb;
    return sum * 0.0625;
}

static const float2 kPoisson14D9[16] = {
    float2(0.51151, 0.05156), float2(0.24127, 0.77752), float2(-0.12777, -0.70698),
    float2(-0.98028, 0.17764), float2(-0.66312, 0.04683), float2(0.64957, -0.51479),
    float2(0.47570, -0.40672), float2(0.94104, 0.07870), float2(-0.32466, 0.14187),
    float2(0.60693, 0.55212), float2(-0.60959, 0.76348), float2(-0.35730, -0.57996),
    float2(-0.31284, 0.22590), float2(0.32173, 0.73119), float2(-0.24858, 0.69451),
    float2(0.16909, -0.14876)
};

float3 KarisTilePass(float3 c) { return c / (1.0 + dot(c, float3(0.2126, 0.7152, 0.0722))); }
float3 DownTilePass(Texture2D src, SamplerState s, float2 uv, float2 texel) {
    float3 a = src.Sample(s, uv + texel * float2(-2, -2)).rgb, b = src.Sample(s, uv + texel * float2(0, -2)).rgb, c = src.Sample(s, uv + texel * float2(2, -2)).rgb;
    float3 d = src.Sample(s, uv + texel * float2(-1, -1)).rgb, e = src.Sample(s, uv + texel * float2(1, -1)).rgb;
    float3 f = src.Sample(s, uv + texel * float2(-2, 0)).rgb, g = src.Sample(s, uv).rgb, h = src.Sample(s, uv + texel * float2(2, 0)).rgb;
    float3 i = src.Sample(s, uv + texel * float2(-1, 1)).rgb, j = src.Sample(s, uv + texel * float2(1, 1)).rgb;
    float3 k = src.Sample(s, uv + texel * float2(-2, 2)).rgb, l = src.Sample(s, uv + texel * float2(0, 2)).rgb, m = src.Sample(s, uv + texel * float2(2, 2)).rgb;
    float3 g0 = KarisTilePass((a + b + f + g) * 0.25), g1 = KarisTilePass((b + c + g + h) * 0.25), g2 = KarisTilePass((f + g + k + l) * 0.25), g3 = KarisTilePass((g + h + l + m) * 0.25), g4 = KarisTilePass((d + e + i + j) * 0.25);
    return g0 * 0.125 + g1 * 0.125 + g2 * 0.125 + g3 * 0.125 + g4 * 0.5;
}
float3 UpTilePass(Texture2D src, SamplerState s, float2 uv, float2 texel, float radius) {
    float4 o = texel.xyxy * float4(1, 1, -1, 0) * radius;
    float3 sum = src.Sample(s, uv - o.xy).rgb + 2 * src.Sample(s, uv - o.wy).rgb + src.Sample(s, uv + o.zy).rgb;
    sum += 2 * src.Sample(s, uv - o.xw).rgb + 4 * src.Sample(s, uv).rgb + 2 * src.Sample(s, uv + o.xw).rgb;
    sum += src.Sample(s, uv - o.zy).rgb + 2 * src.Sample(s, uv + o.wy).rgb + src.Sample(s, uv + o.xy).rgb;
    return sum * 0.0625;
}

static const float2 kPoisson38A1[128] = {
    float2(0.27143, -0.03900), float2(-0.12955, -0.95489), float2(0.87658, -0.28546),
    float2(-0.16677, -0.12364), float2(-0.99394, -0.01824), float2(-0.10899, 0.13939),
    float2(0.51309, -0.54142), float2(0.58167, 0.54005), float2(0.15337, 0.01980),
    float2(0.26980, 0.83609), float2(0.09854, 0.29494), float2(0.75071, -0.08571),
    float2(-0.78177, 0.11390), float2(0.11981, 0.67410), float2(0.44820, 0.48125),
    float2(-0.10972, -0.48679), float2(0.63260, -0.15802), float2(0.10143, -0.34187),
    float2(-0.74372, 0.23127), float2(0.07461, 0.00130), float2(0.45459, 0.53613),
    float2(0.06298, 0.26014), float2(0.55470, 0.19914), float2(0.70499, 0.31898),
    float2(-0.63502, 0.28513), float2(0.12064, -0.83634), float2(-0.35701, -0.56328),
    float2(0.21654, 0.00730), float2(0.93646, -0.15528), float2(0.30754, 0.47629),
    float2(0.44004, 0.30432), float2(-0.66878, 0.38869), float2(-0.53356, 0.32620),
    float2(0.95687, 0.16591), float2(-0.98128, 0.18324), float2(0.25974, -0.25272),
    float2(0.24154, -0.49401), float2(-0.32188, 0.46899), float2(-0.32816, 0.46938),
    float2(-0.56907, 0.69593), float2(0.14265, -0.05454), float2(0.62456, 0.33260),
    float2(-0.81122, -0.15530), float2(0.64612, 0.76319), float2(-0.02845, 0.81292),
    float2(0.27757, 0.66839), float2(0.39519, 0.39024), float2(0.00351, 0.40257),
    float2(-0.30924, 0.34187), float2(0.41443, -0.86458), float2(-0.04632, -0.46104),
    float2(-0.39463, -0.67967), float2(-0.19544, 0.70397), float2(0.26319, -0.67199),
    float2(-0.23452, -0.03441), float2(0.80383, -0.52237), float2(-0.23760, 0.45568),
    float2(0.10031, 0.00302), float2(-0.47794, -0.82367), float2(-0.17562, 0.16439),
    float2(0.70144, 0.60346), float2(-0.11597, 0.86949), float2(-0.13488, -0.61228),
    float2(-0.98842, -0.06188), float2(-0.64960, -0.60819), float2(0.87252, -0.06191),
    float2(0.85448, -0.07633), float2(-0.78194, -0.33912), float2(-0.67730, -0.62566),
    float2(-0.11927, 0.01684), float2(-0.82993, -0.38863), float2(0.75576, 0.64450),
    float2(0.14131, 0.26938), float2(-0.81312, -0.14360), float2(0.57015, 0.51839),
    float2(0.64625, 0.31549), float2(0.19363, -0.50226), float2(0.17182, 0.48100),
    float2(0.24292, -0.20654), float2(-0.21101, -0.61748), float2(0.11554, 0.82669),
    float2(-0.09225, 0.24807), float2(-0.57095, -0.06919), float2(-0.72223, 0.37877),
    float2(0.81709, 0.08587), float2(-0.40503, 0.43310), float2(-0.22163, -0.46626),
    float2(0.83113, 0.45290), float2(-0.03082, 0.58735), float2(0.41689, -0.88805),
    float2(-0.81328, 0.15692), float2(0.64088, -0.70139), float2(-0.28519, -0.78466),
    float2(-0.07739, -0.63966), float2(0.24592, -0.92500), float2(0.90803, -0.16948),
    float2(-0.32748, -0.53714), float2(-0.27423, 0.23868), float2(0.31153, -0.09204),
    float2(0.50032, 0.70946), float2(0.21359, -0.51842), float2(-0.10359, -0.56547),
    float2(0.29256, 0.54782), float2(-0.69106, 0.44618), float2(0.81453, -0.00806),
    float2(-0.29838, -0.11785), float2(-0.08957, -0.68364), float2(-0.85880, 0.15237),
    float2(0.75317, -0.59156), float2(0.44805, -0.80480), float2(-0.61514, -0.73282),
    float2(0.37441, 0.18895), float2(0.40973, -0.14866), float2(-0.17667, 0.19732),
    float2(-0.44384, 0.35675), float2(0.48385, 0.31103), float2(0.54238, 0.43128),
    float2(-0.53533, -0.62004), float2(-0.21402, -0.64729), float2(-0.07878, -0.26581),
    float2(0.38944, 0.24232), float2(-0.83118, -0.25240), float2(-0.26643, 0.89629),
    float2(0.01795, 0.73138), float2(0.15750, -0.86986), float2(0.27455, 0.37322),
    float2(0.29935, 0.49095), float2(-0.48501, -0.39421)
};

