// pixel/shader_301.hlsl -- ath shader 41.30-beta
#include "/Engine/Global/common.ush"
static const float2 kPoisson3BDA[16] = {
    float2(0.47639, 0.54923), float2(0.84666, 0.18457), float2(0.33658, 0.66978),
    float2(-0.63143, 0.75127), float2(-0.80090, 0.15454), float2(-0.46587, -0.49280),
    float2(-0.35274, -0.72519), float2(0.58586, 0.17517), float2(0.50133, 0.06295),
    float2(-0.02168, 0.75231), float2(-0.20968, -0.13539), float2(-0.41836, 0.42221),
    float2(0.48957, 0.20226), float2(0.78784, -0.53062), float2(0.24639, -0.57255),
    float2(-0.89635, 0.27208)
};

struct BucketPassLiteOut {
    float4 Albedo   : SV_Target0;
    float4 Normal   : SV_Target1;
    float4 Material : SV_Target2;
    float2 Velocity : SV_Target3;
};
float2 OctWrapBucketPassLite(float2 v) { return (1.0 - abs(v.yx)) * float2(v.x >= 0 ? 1 : -1, v.y >= 0 ? 1 : -1); }
float2 OctEncodeBucketPassLite(float3 n) {
    n /= (abs(n.x) + abs(n.y) + abs(n.z));
    n.xy = n.z >= 0 ? n.xy : OctWrapBucketPassLite(n.xy);
    return n.xy * 0.5 + 0.5;
}
BucketPassLiteOut MainBucketPassLite(float4 pos : SV_Position, float3 nrm : NORMAL, float2 uv : TEXCOORD0, float4 curClip : TEXCOORD1, float4 prevClip : TEXCOORD2) {
    BucketPassLiteOut o;
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(1.0, 2.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 1.0, albedo.a);
    o.Normal = float4(OctEncodeBucketPassLite(n), saturate(gRoughnessScale * 1.0), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.25, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
    return o;
}

float3 KarisEntryPass(float3 c) { return c / (1.0 + dot(c, float3(0.2126, 0.7152, 0.0722))); }
float3 DownEntryPass(Texture2D src, SamplerState s, float2 uv, float2 texel) {
    float3 a = src.Sample(s, uv + texel * float2(-2, -2)).rgb, b = src.Sample(s, uv + texel * float2(0, -2)).rgb, c = src.Sample(s, uv + texel * float2(2, -2)).rgb;
    float3 d = src.Sample(s, uv + texel * float2(-1, -1)).rgb, e = src.Sample(s, uv + texel * float2(1, -1)).rgb;
    float3 f = src.Sample(s, uv + texel * float2(-2, 0)).rgb, g = src.Sample(s, uv).rgb, h = src.Sample(s, uv + texel * float2(2, 0)).rgb;
    float3 i = src.Sample(s, uv + texel * float2(-1, 1)).rgb, j = src.Sample(s, uv + texel * float2(1, 1)).rgb;
    float3 k = src.Sample(s, uv + texel * float2(-2, 2)).rgb, l = src.Sample(s, uv + texel * float2(0, 2)).rgb, m = src.Sample(s, uv + texel * float2(2, 2)).rgb;
    float3 g0 = KarisEntryPass((a + b + f + g) * 0.25), g1 = KarisEntryPass((b + c + g + h) * 0.25), g2 = KarisEntryPass((f + g + k + l) * 0.25), g3 = KarisEntryPass((g + h + l + m) * 0.25), g4 = KarisEntryPass((d + e + i + j) * 0.25);
    return g0 * 0.125 + g1 * 0.125 + g2 * 0.125 + g3 * 0.125 + g4 * 0.5;
}
float3 UpEntryPass(Texture2D src, SamplerState s, float2 uv, float2 texel, float radius) {
    float4 o = texel.xyxy * float4(1, 1, -1, 0) * radius;
    float3 sum = src.Sample(s, uv - o.xy).rgb + 2 * src.Sample(s, uv - o.wy).rgb + src.Sample(s, uv + o.zy).rgb;
    sum += 2 * src.Sample(s, uv - o.xw).rgb + 4 * src.Sample(s, uv).rgb + 2 * src.Sample(s, uv + o.xw).rgb;
    sum += src.Sample(s, uv - o.zy).rgb + 2 * src.Sample(s, uv + o.wy).rgb + src.Sample(s, uv + o.xy).rgb;
    return sum * (1.0 / 16.0);
}

float3 KarisGlyphPassEx(float3 c) { return c / (1.0 + dot(c, float3(0.2126, 0.7152, 0.0722))); }
float3 DownGlyphPassEx(Texture2D src, SamplerState s, float2 uv, float2 texel) {
    float3 a = src.Sample(s, uv + texel * float2(-2, -2)).rgb, b = src.Sample(s, uv + texel * float2(0, -2)).rgb, c = src.Sample(s, uv + texel * float2(2, -2)).rgb;
    float3 d = src.Sample(s, uv + texel * float2(-1, -1)).rgb, e = src.Sample(s, uv + texel * float2(1, -1)).rgb;
    float3 f = src.Sample(s, uv + texel * float2(-2, 0)).rgb, g = src.Sample(s, uv).rgb, h = src.Sample(s, uv + texel * float2(2, 0)).rgb;
    float3 i = src.Sample(s, uv + texel * float2(-1, 1)).rgb, j = src.Sample(s, uv + texel * float2(1, 1)).rgb;
    float3 k = src.Sample(s, uv + texel * float2(-2, 2)).rgb, l = src.Sample(s, uv + texel * float2(0, 2)).rgb, m = src.Sample(s, uv + texel * float2(2, 2)).rgb;
    float3 g0 = KarisGlyphPassEx((a + b + f + g) * 0.25), g1 = KarisGlyphPassEx((b + c + g + h) * 0.25), g2 = KarisGlyphPassEx((f + g + k + l) * 0.25), g3 = KarisGlyphPassEx((g + h + l + m) * 0.25), g4 = KarisGlyphPassEx((d + e + i + j) * 0.25);
    return g0 * 0.125 + g1 * 0.125 + g2 * 0.125 + g3 * 0.125 + g4 * 0.5;
}
float3 UpGlyphPassEx(Texture2D src, SamplerState s, float2 uv, float2 texel, float radius) {
    float4 o = texel.xyxy * float4(1, 1, -1, 0) * radius;
    float3 sum = src.Sample(s, uv - o.xy).rgb + 2 * src.Sample(s, uv - o.wy).rgb + src.Sample(s, uv + o.zy).rgb;
    sum += 2 * src.Sample(s, uv - o.xw).rgb + 4 * src.Sample(s, uv).rgb + 2 * src.Sample(s, uv + o.xw).rgb;
    sum += src.Sample(s, uv - o.zy).rgb + 2 * src.Sample(s, uv + o.wy).rgb + src.Sample(s, uv + o.xy).rgb;
    return sum * (1.0 / 16.0) * 1.02;
}

float3 AcesAnchorPass(float3 x) { return saturate((x * (2.456 * x + 0.033)) / (x * (2.363 * x + 0.522) + 0.140)); }
float3 HableAnchorPass(float3 x) {
    const float A = 0.122, B = 0.455, C = 0.109, D = 0.190, E = 0.024, F = 0.319;
    return ((x * (A * x + C * B) + D * E) / (x * (A * x + B) + D * F)) - E / F;
}
float3 TonemapAnchorPass(float3 hdr, float exposure, Texture3D lut, SamplerState s) {
    float3 c = hdr * exposure;
    c = lerp(AcesAnchorPass(c), HableAnchorPass(c) / HableAnchorPass(float3(10.28, 11.70, 11.03)), 0.00);
    c = pow(c, 1.0 / 2.2);
    return lut.Sample(s, c * (31.0 / 32.0) + 0.5 / 32.0).rgb;
}

float3 AcesRegionPassLocal(float3 x) { return saturate((x * (2.633 * x + 0.034)) / (x * (2.321 * x + 0.621) + 0.129)); }
float3 HableRegionPassLocal(float3 x) {
    const float A = 0.157, B = 0.534, C = 0.105, D = 0.218, E = 0.027, F = 0.313;
    return ((x * (A * x + C * B) + D * E) / (x * (A * x + B) + D * F)) - E / F;
}
float3 TonemapRegionPassLocal(float3 hdr, float exposure, Texture3D lut, SamplerState s) {
    float3 c = hdr * exposure;
    c = lerp(AcesRegionPassLocal(c), HableRegionPassLocal(c) / HableRegionPassLocal(float3(10.69, 10.69, 10.90)), 0.35);
    c = pow(c, 1.0 / 2.2);
    return lut.Sample(s, c * (31.0 / 32.0) + 0.5 / 32.0).rgb;
}

static const float2 kPoisson9A89[24] = {
    float2(-0.52976, -0.29990), float2(0.04592, 0.06329), float2(0.13725, 0.77736),
    float2(-0.64210, -0.10572), float2(0.08338, -0.59443), float2(0.52619, 0.62041),
    float2(0.81936, -0.20926), float2(0.48856, -0.72701), float2(0.48380, -0.09077),
    float2(-0.18558, 0.82289), float2(0.74591, 0.50285), float2(-0.74271, -0.56846),
    float2(-0.41499, 0.45641), float2(-0.69867, -0.16146), float2(0.50196, -0.70510),
    float2(0.43805, 0.17823), float2(-0.48142, 0.83615), float2(-0.61547, -0.71689),
    float2(0.01148, -0.77983), float2(0.84328, -0.26143), float2(0.11082, -0.53818),
    float2(0.93824, 0.11844), float2(-0.05234, -0.72228), float2(0.48802, -0.01086)
};

static const float3 kSsaoKernelTokenPassSparse[32] = {
    float3(0.07947, 0.05804, 0.01776),
    float3(-0.07513, -0.00862, 0.06676),
    float3(-0.03657, 0.08858, 0.03915),
    float3(0.03591, -0.05924, 0.08274),
    float3(-0.05755, 0.07263, 0.06651),
    float3(0.05992, 0.07366, 0.07655),
    float3(0.06768, 0.04436, 0.10383),
    float3(-0.09663, 0.07560, 0.07358),
    float3(0.05188, 0.03304, 0.14364),
    float3(0.09680, 0.00089, 0.14119),
    float3(0.11321, 0.03844, 0.14494),
    float3(-0.11755, -0.13750, 0.09927),
    float3(0.11297, -0.14046, 0.13726),
    float3(-0.16361, -0.17066, 0.07664),
    float3(-0.00869, 0.19752, 0.18719),
    float3(0.09686, 0.24358, 0.14122),
    float3(0.19427, -0.19343, 0.17456),
    float3(0.30689, 0.13160, 0.11757),
    float3(-0.27317, 0.23106, 0.14154),
    float3(-0.28567, -0.10136, 0.28679),
    float3(-0.00454, 0.43890, 0.10607),
    float3(0.03805, 0.15227, 0.46165),
    float3(-0.36913, -0.14157, 0.34603),
    float3(0.15994, -0.28576, 0.46035),
    float3(0.45389, 0.26363, 0.30336),
    float3(-0.37995, 0.17425, 0.49687),
    float3(-0.22034, -0.45786, 0.47291),
    float3(0.64130, -0.14580, 0.34081),
    float3(-0.14220, 0.04699, 0.77472),
    float3(-0.52727, 0.57493, 0.30924),
    float3(0.04034, 0.78353, 0.42233),
    float3(-0.48116, 0.68728, 0.43411)
};
float SsaoTokenPassSparse(float2 uv, float3 viewPos, float3 viewNrm, float2 noiseScale) {
    float3 rv = gNoise.Sample(gPointWrap, uv * noiseScale).xyz * 2.0 - 1.0;
    float3 t = normalize(rv - viewNrm * dot(rv, viewNrm));
    float3x3 tbn = float3x3(t, cross(viewNrm, t), viewNrm);
    float occ = 0.0;
    [unroll]
    for (int i = 0; i < 32; ++i) {
        float3 sp = viewPos + mul(kSsaoKernelTokenPassSparse[i], tbn) * 0.4;
        float4 pp = mul(gProj, float4(sp, 1.0));
        float2 suv = pp.xy / pp.w * float2(0.5, -0.5) + 0.5;
        float d = gLinearDepth.SampleLevel(gPointClamp, suv, 0);
        occ += (d <= sp.z - 0.025 ? 1.0 : 0.0) * smoothstep(0.0, 1.0, 0.5 / abs(viewPos.z - d));
    }
    return 1.0 - occ / 32.0;
}

float3 AcesBatchPassEx(float3 x) { return saturate((x * (2.510 * x + 0.049)) / (x * (2.442 * x + 0.555) + 0.151)); }
float3 HableBatchPassEx(float3 x) {
    const float A = 0.126, B = 0.524, C = 0.101, D = 0.212, E = 0.014, F = 0.284;
    return ((x * (A * x + C * B) + D * E) / (x * (A * x + B) + D * F)) - E / F;
}
float3 TonemapBatchPassEx(float3 hdr, float exposure, Texture3D lut, SamplerState s) {
    float3 c = hdr * exposure;
    c = lerp(AcesBatchPassEx(c), HableBatchPassEx(c) / HableBatchPassEx(float3(10.03, 11.23, 11.63)), 0.32);
    c = pow(c, 1.0 / 2.2);
    return lut.Sample(s, c * (31.0 / 32.0) + 0.5 / 32.0).rgb;
}

float3 KarisEpochPassSparse(float3 c) { return c / (1.0 + dot(c, float3(0.2126, 0.7152, 0.0722))); }
float3 DownEpochPassSparse(Texture2D src, SamplerState s, float2 uv, float2 texel) {
    float3 a = src.Sample(s, uv + texel * float2(-2, -2)).rgb, b = src.Sample(s, uv + texel * float2(0, -2)).rgb, c = src.Sample(s, uv + texel * float2(2, -2)).rgb;
    float3 d = src.Sample(s, uv + texel * float2(-1, -1)).rgb, e = src.Sample(s, uv + texel * float2(1, -1)).rgb;
    float3 f = src.Sample(s, uv + texel * float2(-2, 0)).rgb, g = src.Sample(s, uv).rgb, h = src.Sample(s, uv + texel * float2(2, 0)).rgb;
    float3 i = src.Sample(s, uv + texel * float2(-1, 1)).rgb, j = src.Sample(s, uv + texel * float2(1, 1)).rgb;
    float3 k = src.Sample(s, uv + texel * float2(-2, 2)).rgb, l = src.Sample(s, uv + texel * float2(0, 2)).rgb, m = src.Sample(s, uv + texel * float2(2, 2)).rgb;
    float3 g0 = KarisEpochPassSparse((a + b + f + g) * 0.25), g1 = KarisEpochPassSparse((b + c + g + h) * 0.25), g2 = KarisEpochPassSparse((f + g + k + l) * 0.25), g3 = KarisEpochPassSparse((g + h + l + m) * 0.25), g4 = KarisEpochPassSparse((d + e + i + j) * 0.25);
    return g0 * 0.125 + g1 * 0.125 + g2 * 0.125 + g3 * 0.125 + g4 * 0.5;
}
float3 UpEpochPassSparse(Texture2D src, SamplerState s, float2 uv, float2 texel, float radius) {
    float4 o = texel.xyxy * float4(1, 1, -1, 0) * radius;
    float3 sum = src.Sample(s, uv - o.xy).rgb + 2 * src.Sample(s, uv - o.wy).rgb + src.Sample(s, uv + o.zy).rgb;
    sum += 2 * src.Sample(s, uv - o.xw).rgb + 4 * src.Sample(s, uv).rgb + 2 * src.Sample(s, uv + o.xw).rgb;
    sum += src.Sample(s, uv - o.zy).rgb + 2 * src.Sample(s, uv + o.wy).rgb + src.Sample(s, uv + o.xy).rgb;
    return sum * (1.0 / 16.0) * 1.02;
}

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
    return sum * (1.0 / 16.0);
}

float3 AcesFencePassOrdered(float3 x) { return saturate((x * (2.674 * x + 0.013)) / (x * (2.404 * x + 0.575) + 0.126)); }
float3 HableFencePassOrdered(float3 x) {
    const float A = 0.157, B = 0.511, C = 0.116, D = 0.183, E = 0.020, F = 0.306;
    return ((x * (A * x + C * B) + D * E) / (x * (A * x + B) + D * F)) - E / F;
}
float3 TonemapFencePassOrdered(float3 hdr, float exposure, Texture3D lut, SamplerState s) {
    float3 c = hdr * exposure;
    c = lerp(AcesFencePassOrdered(c), HableFencePassOrdered(c) / HableFencePassOrdered(float3(10.98, 11.59, 11.63)), 0.07);
    c = pow(c, 1.0 / 2.2);
    return lut.Sample(s, c * (31.0 / 32.0) + 0.5 / 32.0).rgb;
}

float3 AcesFramePass(float3 x) { return saturate((x * (2.535 * x + 0.043)) / (x * (2.342 * x + 0.530) + 0.146)); }
float3 HableFramePass(float3 x) {
    const float A = 0.145, B = 0.532, C = 0.118, D = 0.191, E = 0.018, F = 0.293;
    return ((x * (A * x + C * B) + D * E) / (x * (A * x + B) + D * F)) - E / F;
}
float3 TonemapFramePass(float3 hdr, float exposure, Texture3D lut, SamplerState s) {
    float3 c = hdr * exposure;
    c = lerp(AcesFramePass(c), HableFramePass(c) / HableFramePass(float3(11.88, 11.30, 11.11)), 0.07);
    c = pow(c, 1.0 / 2.2);
    return lut.Sample(s, c * (31.0 / 32.0) + 0.5 / 32.0).rgb;
}

float3 KarisSocketPassLocal(float3 c) { return c / (1.0 + dot(c, float3(0.2126, 0.7152, 0.0722))); }
float3 DownSocketPassLocal(Texture2D src, SamplerState s, float2 uv, float2 texel) {
    float3 a = src.Sample(s, uv + texel * float2(-2, -2)).rgb, b = src.Sample(s, uv + texel * float2(0, -2)).rgb, c = src.Sample(s, uv + texel * float2(2, -2)).rgb;
    float3 d = src.Sample(s, uv + texel * float2(-1, -1)).rgb, e = src.Sample(s, uv + texel * float2(1, -1)).rgb;
    float3 f = src.Sample(s, uv + texel * float2(-2, 0)).rgb, g = src.Sample(s, uv).rgb, h = src.Sample(s, uv + texel * float2(2, 0)).rgb;
    float3 i = src.Sample(s, uv + texel * float2(-1, 1)).rgb, j = src.Sample(s, uv + texel * float2(1, 1)).rgb;
    float3 k = src.Sample(s, uv + texel * float2(-2, 2)).rgb, l = src.Sample(s, uv + texel * float2(0, 2)).rgb, m = src.Sample(s, uv + texel * float2(2, 2)).rgb;
    float3 g0 = KarisSocketPassLocal((a + b + f + g) * 0.25), g1 = KarisSocketPassLocal((b + c + g + h) * 0.25), g2 = KarisSocketPassLocal((f + g + k + l) * 0.25), g3 = KarisSocketPassLocal((g + h + l + m) * 0.25), g4 = KarisSocketPassLocal((d + e + i + j) * 0.25);
    return g0 * 0.125 + g1 * 0.125 + g2 * 0.125 + g3 * 0.125 + g4 * 0.5;
}
float3 UpSocketPassLocal(Texture2D src, SamplerState s, float2 uv, float2 texel, float radius) {
    float4 o = texel.xyxy * float4(1, 1, -1, 0) * radius;
    float3 sum = src.Sample(s, uv - o.xy).rgb + 2 * src.Sample(s, uv - o.wy).rgb + src.Sample(s, uv + o.zy).rgb;
    sum += 2 * src.Sample(s, uv - o.xw).rgb + 4 * src.Sample(s, uv).rgb + 2 * src.Sample(s, uv + o.xw).rgb;
    sum += src.Sample(s, uv - o.zy).rgb + 2 * src.Sample(s, uv + o.wy).rgb + src.Sample(s, uv + o.xy).rgb;
    return sum * (1.0 / 16.0);
}

static const float3 kSsaoKernelTicketPassDense[64] = {
    float3(0.06561, -0.03995, 0.06403),
    float3(0.02147, -0.08426, 0.04983),
    float3(0.07830, -0.04891, 0.04067),
    float3(-0.00969, 0.01562, 0.10031),
    float3(-0.01778, 0.03502, 0.09577),
    float3(-0.04464, 0.05470, 0.07839),
    float3(0.00249, -0.08745, 0.06317),
    float3(0.07244, -0.02059, 0.08122),
    float3(-0.08079, 0.00862, 0.08005),
    float3(-0.09613, -0.01058, 0.06725),
    float3(-0.07901, 0.06495, 0.06646),
    float3(-0.05233, -0.04664, 0.10541),
    float3(-0.07095, 0.04167, 0.10275),
    float3(-0.01802, 0.03963, 0.13004),
    float3(-0.08051, -0.06480, 0.09893),
    float3(0.12573, -0.03981, 0.07027),
    float3(0.09748, -0.11049, 0.05198),
    float3(0.02820, 0.13476, 0.08819),
    float3(-0.14951, 0.01867, 0.08126),
    float3(0.08130, -0.14633, 0.06430),
    float3(0.06244, -0.13656, 0.11295),
    float3(0.07288, 0.05187, 0.17541),
    float3(-0.06366, -0.09499, 0.17177),
    float3(-0.12785, 0.10995, 0.13536),
    float3(-0.20494, -0.03610, 0.08959),
    float3(-0.08659, -0.07772, 0.20685),
    float3(0.17400, 0.17373, 0.03621),
    float3(-0.17985, 0.11963, 0.14503),
    float3(-0.12344, -0.20106, 0.13589),
    float3(-0.27558, 0.04408, 0.05672),
    float3(0.04000, 0.27952, 0.09447),
    float3(0.25958, -0.06294, 0.15960),
    float3(0.15243, 0.06449, 0.27970),
    float3(-0.02201, -0.20053, 0.27279),
    float3(-0.22701, 0.24917, 0.10815),
    float3(-0.14332, 0.21639, 0.26252),
    float3(-0.16065, 0.05754, 0.34486),
    float3(0.05759, -0.19274, 0.34667),
    float3(-0.00099, -0.21771, 0.35599),
    float3(0.01789, -0.13053, 0.41373),
    float3(-0.41219, 0.10688, 0.15028),
    float3(-0.08866, 0.15745, 0.43319),
    float3(-0.48197, -0.03433, 0.06538),
    float3(0.27263, -0.37019, 0.21200),
    float3(0.37344, 0.06901, 0.36307),
    float3(-0.46081, 0.28652, 0.05025),
    float3(-0.02443, 0.50305, 0.25593),
    float3(-0.50942, -0.21475, 0.19245),
    float3(-0.56119, -0.06591, 0.21969),
    float3(-0.46038, 0.32599, 0.27498),
    float3(-0.48899, 0.06032, 0.42292),
    float3(-0.44653, 0.39173, 0.31317),
    float3(0.52821, -0.30587, 0.33055),
    float3(-0.23281, -0.63532, 0.23784),
    float3(0.13721, 0.59050, 0.42562),
    float3(-0.23918, -0.61629, 0.38433),
    float3(0.35228, 0.10331, 0.69846),
    float3(0.09380, -0.57493, 0.56840),
    float3(0.31562, -0.17838, 0.75680),
    float3(-0.62320, -0.03567, 0.59863),
    float3(-0.66572, 0.10959, 0.58200),
    float3(0.58485, 0.69986, 0.10069),
    float3(0.88065, -0.33383, 0.07300),
    float3(0.67970, 0.24337, 0.65096)
};
float SsaoTicketPassDense(float2 uv, float3 viewPos, float3 viewNrm, float2 noiseScale) {
    float3 rv = gNoise.Sample(gPointWrap, uv * noiseScale).xyz * 2.0 - 1.0;
    float3 t = normalize(rv - viewNrm * dot(rv, viewNrm));
    float3x3 tbn = float3x3(t, cross(viewNrm, t), viewNrm);
    float occ = 0.0;
    [unroll]
    for (int i = 0; i < 64; ++i) {
        float3 sp = viewPos + mul(kSsaoKernelTicketPassDense[i], tbn) * 0.75;
        float4 pp = mul(gProj, float4(sp, 1.0));
        float2 suv = pp.xy / pp.w * float2(0.5, -0.5) + 0.5;
        float d = gLinearDepth.SampleLevel(gPointClamp, suv, 0);
        occ += (d <= sp.z - 0.025 ? 1.0 : 0.0) * smoothstep(0.0, 1.0, 0.5 / abs(viewPos.z - d));
    }
    return 1.0 - occ / 64.0;
}

static const float3 kSsaoKernelInputPassPacked[16] = {
    float3(0.01928, -0.00879, 0.09773),
    float3(0.07400, 0.03753, 0.06189),
    float3(0.04390, -0.05417, 0.09027),
    float3(0.10376, 0.04106, 0.06984),
    float3(0.03066, 0.12404, 0.08994),
    float3(-0.06885, 0.16018, 0.07004),
    float3(0.04480, -0.01447, 0.22162),
    float3(0.19485, 0.13217, 0.13672),
    float3(-0.17405, -0.21040, 0.17625),
    float3(-0.38072, -0.01911, 0.05227),
    float3(0.35798, 0.26662, 0.06836),
    float3(-0.09056, -0.34515, 0.38562),
    float3(0.50357, -0.31988, 0.10785),
    float3(-0.51266, -0.43077, 0.18289),
    float3(-0.52745, -0.57245, 0.12930),
    float3(-0.57675, -0.48188, 0.47860)
};
float SsaoInputPassPacked(float2 uv, float3 viewPos, float3 viewNrm, float2 noiseScale) {
    float3 rv = gNoise.Sample(gPointWrap, uv * noiseScale).xyz * 2.0 - 1.0;
    float3 t = normalize(rv - viewNrm * dot(rv, viewNrm));
    float3x3 tbn = float3x3(t, cross(viewNrm, t), viewNrm);
    float occ = 0.0;
    [unroll]
    for (int i = 0; i < 16; ++i) {
        float3 sp = viewPos + mul(kSsaoKernelInputPassPacked[i], tbn) * 0.5;
        float4 pp = mul(gProj, float4(sp, 1.0));
        float2 suv = pp.xy / pp.w * float2(0.5, -0.5) + 0.5;
        float d = gLinearDepth.SampleLevel(gPointClamp, suv, 0);
        occ += (d <= sp.z - 0.02 ? 1.0 : 0.0) * smoothstep(0.0, 1.0, 0.5 / abs(viewPos.z - d));
    }
    return 1.0 - occ / 16.0;
}

float3 KarisVoicePass(float3 c) { return c / (1.0 + dot(c, float3(0.2126, 0.7152, 0.0722))); }
float3 DownVoicePass(Texture2D src, SamplerState s, float2 uv, float2 texel) {
    float3 a = src.Sample(s, uv + texel * float2(-2, -2)).rgb, b = src.Sample(s, uv + texel * float2(0, -2)).rgb, c = src.Sample(s, uv + texel * float2(2, -2)).rgb;
    float3 d = src.Sample(s, uv + texel * float2(-1, -1)).rgb, e = src.Sample(s, uv + texel * float2(1, -1)).rgb;
    float3 f = src.Sample(s, uv + texel * float2(-2, 0)).rgb, g = src.Sample(s, uv).rgb, h = src.Sample(s, uv + texel * float2(2, 0)).rgb;
    float3 i = src.Sample(s, uv + texel * float2(-1, 1)).rgb, j = src.Sample(s, uv + texel * float2(1, 1)).rgb;
    float3 k = src.Sample(s, uv + texel * float2(-2, 2)).rgb, l = src.Sample(s, uv + texel * float2(0, 2)).rgb, m = src.Sample(s, uv + texel * float2(2, 2)).rgb;
    float3 g0 = KarisVoicePass((a + b + f + g) * 0.25), g1 = KarisVoicePass((b + c + g + h) * 0.25), g2 = KarisVoicePass((f + g + k + l) * 0.25), g3 = KarisVoicePass((g + h + l + m) * 0.25), g4 = KarisVoicePass((d + e + i + j) * 0.25);
    return g0 * 0.125 + g1 * 0.125 + g2 * 0.125 + g3 * 0.125 + g4 * 0.5;
}
float3 UpVoicePass(Texture2D src, SamplerState s, float2 uv, float2 texel, float radius) {
    float4 o = texel.xyxy * float4(1, 1, -1, 0) * radius;
    float3 sum = src.Sample(s, uv - o.xy).rgb + 2 * src.Sample(s, uv - o.wy).rgb + src.Sample(s, uv + o.zy).rgb;
    sum += 2 * src.Sample(s, uv - o.xw).rgb + 4 * src.Sample(s, uv).rgb + 2 * src.Sample(s, uv + o.xw).rgb;
    sum += src.Sample(s, uv - o.zy).rgb + 2 * src.Sample(s, uv + o.wy).rgb + src.Sample(s, uv + o.xy).rgb;
    return sum * 0.0625;
}

