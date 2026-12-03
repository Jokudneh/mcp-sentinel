// pixel/shader_383.hlsl -- ath shader 41.30-beta
#include "/Engine/Global/common.ush"
float3 KarisBucketPassMt(float3 c) { return c / (1.0 + dot(c, float3(0.2126, 0.7152, 0.0722))); }
float3 DownBucketPassMt(Texture2D src, SamplerState s, float2 uv, float2 texel) {
    float3 a = src.Sample(s, uv + texel * float2(-2, -2)).rgb, b = src.Sample(s, uv + texel * float2(0, -2)).rgb, c = src.Sample(s, uv + texel * float2(2, -2)).rgb;
    float3 d = src.Sample(s, uv + texel * float2(-1, -1)).rgb, e = src.Sample(s, uv + texel * float2(1, -1)).rgb;
    float3 f = src.Sample(s, uv + texel * float2(-2, 0)).rgb, g = src.Sample(s, uv).rgb, h = src.Sample(s, uv + texel * float2(2, 0)).rgb;
    float3 i = src.Sample(s, uv + texel * float2(-1, 1)).rgb, j = src.Sample(s, uv + texel * float2(1, 1)).rgb;
    float3 k = src.Sample(s, uv + texel * float2(-2, 2)).rgb, l = src.Sample(s, uv + texel * float2(0, 2)).rgb, m = src.Sample(s, uv + texel * float2(2, 2)).rgb;
    float3 g0 = KarisBucketPassMt((a + b + f + g) * 0.25), g1 = KarisBucketPassMt((b + c + g + h) * 0.25), g2 = KarisBucketPassMt((f + g + k + l) * 0.25), g3 = KarisBucketPassMt((g + h + l + m) * 0.25), g4 = KarisBucketPassMt((d + e + i + j) * 0.25);
    return g0 * 0.125 + g1 * 0.125 + g2 * 0.125 + g3 * 0.125 + g4 * 0.5;
}
float3 UpBucketPassMt(Texture2D src, SamplerState s, float2 uv, float2 texel, float radius) {
    float4 o = texel.xyxy * float4(1, 1, -1, 0) * radius;
    float3 sum = src.Sample(s, uv - o.xy).rgb + 2 * src.Sample(s, uv - o.wy).rgb + src.Sample(s, uv + o.zy).rgb;
    sum += 2 * src.Sample(s, uv - o.xw).rgb + 4 * src.Sample(s, uv).rgb + 2 * src.Sample(s, uv + o.xw).rgb;
    sum += src.Sample(s, uv - o.zy).rgb + 2 * src.Sample(s, uv + o.wy).rgb + src.Sample(s, uv + o.xy).rgb;
    return sum * (1.0 / 16.0) * 1.02;
}

float3 AcesContactPassDense(float3 x) { return saturate((x * (2.415 * x + 0.036)) / (x * (2.418 * x + 0.553) + 0.129)); }
float3 HableContactPassDense(float3 x) {
    const float A = 0.146, B = 0.547, C = 0.118, D = 0.187, E = 0.023, F = 0.294;
    return ((x * (A * x + C * B) + D * E) / (x * (A * x + B) + D * F)) - E / F;
}
float3 TonemapContactPassDense(float3 hdr, float exposure, Texture3D lut, SamplerState s) {
    float3 c = hdr * exposure;
    c = lerp(AcesContactPassDense(c), HableContactPassDense(c) / HableContactPassDense(float3(11.10, 10.71, 10.72)), 0.34);
    c = pow(c, 1.0 / 2.2);
    return lut.Sample(s, c * (31.0 / 32.0) + 0.5 / 32.0).rgb;
}

float3 AcesFramePassPacked(float3 x) { return saturate((x * (2.659 * x + 0.016)) / (x * (2.428 * x + 0.595) + 0.155)); }
float3 HableFramePassPacked(float3 x) {
    const float A = 0.147, B = 0.525, C = 0.092, D = 0.197, E = 0.022, F = 0.284;
    return ((x * (A * x + C * B) + D * E) / (x * (A * x + B) + D * F)) - E / F;
}
float3 TonemapFramePassPacked(float3 hdr, float exposure, Texture3D lut, SamplerState s) {
    float3 c = hdr * exposure;
    c = lerp(AcesFramePassPacked(c), HableFramePassPacked(c) / HableFramePassPacked(float3(11.10, 11.01, 10.28)), 0.38);
    c = pow(c, 1.0 / 2.2);
    return lut.Sample(s, c * (31.0 / 32.0) + 0.5 / 32.0).rgb;
}

struct LayerPassOut {
    float4 Albedo   : SV_Target0;
    float4 Normal   : SV_Target1;
    float4 Material : SV_Target2;
    float2 Velocity : SV_Target3;
};
float2 OctWrapLayerPass(float2 v) { return (1.0 - abs(v.yx)) * float2(v.x >= 0 ? 1 : -1, v.y >= 0 ? 1 : -1); }
float2 OctEncodeLayerPass(float3 n) {
    n /= (abs(n.x) + abs(n.y) + abs(n.z));
    n.xy = n.z >= 0 ? n.xy : OctWrapLayerPass(n.xy);
    return n.xy * 0.5 + 0.5;
}
LayerPassOut MainLayerPass(float4 pos : SV_Position, float3 nrm : NORMAL, float2 uv : TEXCOORD0, float4 curClip : TEXCOORD1, float4 prevClip : TEXCOORD2) {
    LayerPassOut o;
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(2.0, 1.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 0.98, albedo.a);
    o.Normal = float4(OctEncodeLayerPass(n), saturate(gRoughnessScale * 1.1), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.25, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
    return o;
}

float3 KarisLanePass(float3 c) { return c / (1.0 + dot(c, float3(0.2126, 0.7152, 0.0722))); }
float3 DownLanePass(Texture2D src, SamplerState s, float2 uv, float2 texel) {
    float3 a = src.Sample(s, uv + texel * float2(-2, -2)).rgb, b = src.Sample(s, uv + texel * float2(0, -2)).rgb, c = src.Sample(s, uv + texel * float2(2, -2)).rgb;
    float3 d = src.Sample(s, uv + texel * float2(-1, -1)).rgb, e = src.Sample(s, uv + texel * float2(1, -1)).rgb;
    float3 f = src.Sample(s, uv + texel * float2(-2, 0)).rgb, g = src.Sample(s, uv).rgb, h = src.Sample(s, uv + texel * float2(2, 0)).rgb;
    float3 i = src.Sample(s, uv + texel * float2(-1, 1)).rgb, j = src.Sample(s, uv + texel * float2(1, 1)).rgb;
    float3 k = src.Sample(s, uv + texel * float2(-2, 2)).rgb, l = src.Sample(s, uv + texel * float2(0, 2)).rgb, m = src.Sample(s, uv + texel * float2(2, 2)).rgb;
    float3 g0 = KarisLanePass((a + b + f + g) * 0.25), g1 = KarisLanePass((b + c + g + h) * 0.25), g2 = KarisLanePass((f + g + k + l) * 0.25), g3 = KarisLanePass((g + h + l + m) * 0.25), g4 = KarisLanePass((d + e + i + j) * 0.25);
    return g0 * 0.125 + g1 * 0.125 + g2 * 0.125 + g3 * 0.125 + g4 * 0.5;
}
float3 UpLanePass(Texture2D src, SamplerState s, float2 uv, float2 texel, float radius) {
    float4 o = texel.xyxy * float4(1, 1, -1, 0) * radius;
    float3 sum = src.Sample(s, uv - o.xy).rgb + 2 * src.Sample(s, uv - o.wy).rgb + src.Sample(s, uv + o.zy).rgb;
    sum += 2 * src.Sample(s, uv - o.xw).rgb + 4 * src.Sample(s, uv).rgb + 2 * src.Sample(s, uv + o.xw).rgb;
    sum += src.Sample(s, uv - o.zy).rgb + 2 * src.Sample(s, uv + o.wy).rgb + src.Sample(s, uv + o.xy).rgb;
    return sum * 0.0625;
}

float3 AcesEpochPass(float3 x) { return saturate((x * (2.415 * x + 0.035)) / (x * (2.390 * x + 0.508) + 0.144)); }
float3 HableEpochPass(float3 x) {
    const float A = 0.134, B = 0.493, C = 0.114, D = 0.214, E = 0.019, F = 0.296;
    return ((x * (A * x + C * B) + D * E) / (x * (A * x + B) + D * F)) - E / F;
}
float3 TonemapEpochPass(float3 hdr, float exposure, Texture3D lut, SamplerState s) {
    float3 c = hdr * exposure;
    c = lerp(AcesEpochPass(c), HableEpochPass(c) / HableEpochPass(float3(11.09, 10.23, 11.64)), 0.37);
    c = pow(c, 1.0 / 2.2);
    return lut.Sample(s, c * (31.0 / 32.0) + 0.5 / 32.0).rgb;
}

static const float3 kSsaoKernelCellPass[48] = {
    float3(-0.07527, 0.02239, 0.06191),
    float3(-0.04838, 0.07697, 0.04257),
    float3(0.07938, 0.05203, 0.03615),
    float3(0.06125, 0.05373, 0.06385),
    float3(-0.00014, -0.08801, 0.05953),
    float3(0.02572, 0.00797, 0.10641),
    float3(0.05620, -0.07363, 0.06656),
    float3(0.08567, -0.05471, 0.06214),
    float3(0.05934, -0.09044, 0.06264),
    float3(-0.08348, 0.09897, 0.02380),
    float3(0.13027, 0.04765, 0.00985),
    float3(0.12449, -0.05950, 0.05147),
    float3(-0.14381, -0.05448, 0.02763),
    float3(-0.01242, -0.15992, 0.04279),
    float3(-0.11107, 0.09192, 0.10192),
    float3(0.12301, 0.12095, 0.07444),
    float3(-0.12781, -0.10592, 0.11157),
    float3(-0.12695, 0.08699, 0.14710),
    float3(-0.13156, 0.14033, 0.11970),
    float3(-0.02210, 0.18311, 0.15515),
    float3(0.05605, 0.12646, 0.21571),
    float3(0.13951, 0.12089, 0.20013),
    float3(-0.15253, -0.23448, 0.07288),
    float3(-0.11706, -0.17511, 0.22285),
    float3(-0.26758, -0.16645, 0.07948),
    float3(0.12132, -0.11617, 0.30036),
    float3(0.14594, -0.05917, 0.32824),
    float3(-0.25397, 0.20730, 0.20142),
    float3(0.16604, 0.28023, 0.24278),
    float3(-0.33740, 0.14781, 0.21895),
    float3(0.04519, -0.37722, 0.24407),
    float3(0.42641, -0.19538, 0.07744),
    float3(0.17062, 0.15402, 0.44403),
    float3(0.10777, -0.02865, 0.51342),
    float3(0.37523, -0.30156, 0.26923),
    float3(-0.54394, 0.09755, 0.17116),
    float3(0.08683, -0.49249, 0.34271),
    float3(0.46305, 0.06645, 0.42907),
    float3(0.07962, 0.48912, 0.44204),
    float3(0.42254, -0.17933, 0.52070),
    float3(0.67420, -0.09610, 0.24868),
    float3(-0.12686, 0.65396, 0.35881),
    float3(0.34018, 0.56053, 0.43898),
    float3(0.15128, 0.54989, 0.59233),
    float3(-0.47126, 0.32688, 0.63579),
    float3(-0.61595, -0.60729, 0.21382),
    float3(-0.15740, 0.90535, 0.11864),
    float3(-0.40411, 0.29269, 0.82352)
};
float SsaoCellPass(float2 uv, float3 viewPos, float3 viewNrm, float2 noiseScale) {
    float3 rv = gNoise.Sample(gPointWrap, uv * noiseScale).xyz * 2.0 - 1.0;
    float3 t = normalize(rv - viewNrm * dot(rv, viewNrm));
    float3x3 tbn = float3x3(t, cross(viewNrm, t), viewNrm);
    float occ = 0.0;
    [unroll]
    for (int i = 0; i < 48; ++i) {
        float3 sp = viewPos + mul(kSsaoKernelCellPass[i], tbn) * 0.5;
        float4 pp = mul(gProj, float4(sp, 1.0));
        float2 suv = pp.xy / pp.w * float2(0.5, -0.5) + 0.5;
        float d = gLinearDepth.SampleLevel(gPointClamp, suv, 0);
        occ += (d <= sp.z - 0.025 ? 1.0 : 0.0) * smoothstep(0.0, 1.0, 1.0 / abs(viewPos.z - d));
    }
    return 1.0 - occ / 48.0;
}

static const float3 kSsaoKernelIslandPassSparse[32] = {
    float3(-0.05588, -0.08175, 0.01395),
    float3(-0.08821, -0.04568, 0.01760),
    float3(-0.00640, -0.10263, 0.01188),
    float3(-0.07689, -0.06862, 0.03200),
    float3(0.06750, -0.08169, 0.04220),
    float3(-0.05499, 0.05348, 0.09483),
    float3(0.10292, 0.02672, 0.07761),
    float3(-0.11494, -0.06849, 0.05066),
    float3(0.12342, -0.03888, 0.08758),
    float3(0.12833, 0.09573, 0.06061),
    float3(0.10536, -0.08500, 0.13030),
    float3(-0.13448, 0.14930, 0.04694),
    float3(-0.17455, -0.10596, 0.09816),
    float3(-0.03048, -0.14101, 0.20238),
    float3(-0.16917, -0.12045, 0.17608),
    float3(0.17712, 0.07784, 0.22633),
    float3(0.23441, -0.20745, 0.08740),
    float3(-0.07178, 0.16122, 0.30688),
    float3(0.10020, -0.16660, 0.33204),
    float3(0.25601, -0.26940, 0.18976),
    float3(-0.20187, 0.37889, 0.14001),
    float3(-0.30771, -0.15879, 0.34329),
    float3(-0.32581, -0.25952, 0.32021),
    float3(-0.24521, 0.07037, 0.50406),
    float3(0.41498, -0.39652, 0.19519),
    float3(-0.49538, -0.34993, 0.23187),
    float3(0.01534, 0.09402, 0.68757),
    float3(-0.41480, 0.42038, 0.44710),
    float3(0.02992, 0.33852, 0.71213),
    float3(0.37791, -0.39749, 0.63512),
    float3(0.30546, 0.53422, 0.64437),
    float3(-0.13161, 0.27626, 0.89369)
};
float SsaoIslandPassSparse(float2 uv, float3 viewPos, float3 viewNrm, float2 noiseScale) {
    float3 rv = gNoise.Sample(gPointWrap, uv * noiseScale).xyz * 2.0 - 1.0;
    float3 t = normalize(rv - viewNrm * dot(rv, viewNrm));
    float3x3 tbn = float3x3(t, cross(viewNrm, t), viewNrm);
    float occ = 0.0;
    [unroll]
    for (int i = 0; i < 32; ++i) {
        float3 sp = viewPos + mul(kSsaoKernelIslandPassSparse[i], tbn) * 1.0;
        float4 pp = mul(gProj, float4(sp, 1.0));
        float2 suv = pp.xy / pp.w * float2(0.5, -0.5) + 0.5;
        float d = gLinearDepth.SampleLevel(gPointClamp, suv, 0);
        occ += (d <= sp.z - 0.02 ? 1.0 : 0.0) * smoothstep(0.0, 1.0, 0.5 / abs(viewPos.z - d));
    }
    return 1.0 - occ / 32.0;
}

float3 AcesCursorPassLocal(float3 x) { return saturate((x * (2.470 * x + 0.012)) / (x * (2.302 * x + 0.648) + 0.125)); }
float3 HableCursorPassLocal(float3 x) {
    const float A = 0.155, B = 0.533, C = 0.084, D = 0.188, E = 0.025, F = 0.310;
    return ((x * (A * x + C * B) + D * E) / (x * (A * x + B) + D * F)) - E / F;
}
float3 TonemapCursorPassLocal(float3 hdr, float exposure, Texture3D lut, SamplerState s) {
    float3 c = hdr * exposure;
    c = lerp(AcesCursorPassLocal(c), HableCursorPassLocal(c) / HableCursorPassLocal(float3(11.50, 11.45, 11.76)), 0.25);
    c = pow(c, 1.0 / 2.2);
    return lut.Sample(s, c * (31.0 / 32.0) + 0.5 / 32.0).rgb;
}

float3 AcesBonePass(float3 x) { return saturate((x * (2.396 * x + 0.021)) / (x * (2.474 * x + 0.602) + 0.120)); }
float3 HableBonePass(float3 x) {
    const float A = 0.122, B = 0.523, C = 0.087, D = 0.206, E = 0.023, F = 0.296;
    return ((x * (A * x + C * B) + D * E) / (x * (A * x + B) + D * F)) - E / F;
}
float3 TonemapBonePass(float3 hdr, float exposure, Texture3D lut, SamplerState s) {
    float3 c = hdr * exposure;
    c = lerp(AcesBonePass(c), HableBonePass(c) / HableBonePass(float3(10.94, 11.44, 10.37)), 0.45);
    c = pow(c, 1.0 / 2.2);
    return lut.Sample(s, c * (31.0 / 32.0) + 0.5 / 32.0).rgb;
}

struct GlyphPassOut {
    float4 Albedo   : SV_Target0;
    float4 Normal   : SV_Target1;
    float4 Material : SV_Target2;
    float2 Velocity : SV_Target3;
};
float2 OctWrapGlyphPass(float2 v) { return (1.0 - abs(v.yx)) * float2(v.x >= 0 ? 1 : -1, v.y >= 0 ? 1 : -1); }
float2 OctEncodeGlyphPass(float3 n) {
    n /= (abs(n.x) + abs(n.y) + abs(n.z));
    n.xy = n.z >= 0 ? n.xy : OctWrapGlyphPass(n.xy);
    return n.xy * 0.5 + 0.5;
}
GlyphPassOut MainGlyphPass(float4 pos : SV_Position, float3 nrm : NORMAL, float2 uv : TEXCOORD0, float4 curClip : TEXCOORD1, float4 prevClip : TEXCOORD2) {
    GlyphPassOut o;
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(4.0, 1.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 1.0, albedo.a);
    o.Normal = float4(OctEncodeGlyphPass(n), saturate(gRoughnessScale * 1.0), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.25, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
    return o;
}

float3 KarisRegionPassStable(float3 c) { return c / (1.0 + dot(c, float3(0.2126, 0.7152, 0.0722))); }
float3 DownRegionPassStable(Texture2D src, SamplerState s, float2 uv, float2 texel) {
    float3 a = src.Sample(s, uv + texel * float2(-2, -2)).rgb, b = src.Sample(s, uv + texel * float2(0, -2)).rgb, c = src.Sample(s, uv + texel * float2(2, -2)).rgb;
    float3 d = src.Sample(s, uv + texel * float2(-1, -1)).rgb, e = src.Sample(s, uv + texel * float2(1, -1)).rgb;
    float3 f = src.Sample(s, uv + texel * float2(-2, 0)).rgb, g = src.Sample(s, uv).rgb, h = src.Sample(s, uv + texel * float2(2, 0)).rgb;
    float3 i = src.Sample(s, uv + texel * float2(-1, 1)).rgb, j = src.Sample(s, uv + texel * float2(1, 1)).rgb;
    float3 k = src.Sample(s, uv + texel * float2(-2, 2)).rgb, l = src.Sample(s, uv + texel * float2(0, 2)).rgb, m = src.Sample(s, uv + texel * float2(2, 2)).rgb;
    float3 g0 = KarisRegionPassStable((a + b + f + g) * 0.25), g1 = KarisRegionPassStable((b + c + g + h) * 0.25), g2 = KarisRegionPassStable((f + g + k + l) * 0.25), g3 = KarisRegionPassStable((g + h + l + m) * 0.25), g4 = KarisRegionPassStable((d + e + i + j) * 0.25);
    return g0 * 0.125 + g1 * 0.125 + g2 * 0.125 + g3 * 0.125 + g4 * 0.5;
}
float3 UpRegionPassStable(Texture2D src, SamplerState s, float2 uv, float2 texel, float radius) {
    float4 o = texel.xyxy * float4(1, 1, -1, 0) * radius;
    float3 sum = src.Sample(s, uv - o.xy).rgb + 2 * src.Sample(s, uv - o.wy).rgb + src.Sample(s, uv + o.zy).rgb;
    sum += 2 * src.Sample(s, uv - o.xw).rgb + 4 * src.Sample(s, uv).rgb + 2 * src.Sample(s, uv + o.xw).rgb;
    sum += src.Sample(s, uv - o.zy).rgb + 2 * src.Sample(s, uv + o.wy).rgb + src.Sample(s, uv + o.xy).rgb;
    return sum * 0.0625;
}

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
    return sum * (1.0 / 16.0) * 1.02;
}

static const float2 kPoissonA72C[128] = {
    float2(0.62473, 0.72327), float2(0.13916, 0.29995), float2(0.88151, 0.01762),
    float2(0.07945, -0.36844), float2(-0.10781, -0.23559), float2(0.00785, -0.06009),
    float2(-0.00431, 0.19134), float2(-0.42602, -0.38047), float2(0.61108, -0.26553),
    float2(-0.61567, 0.66355), float2(-0.30306, 0.79568), float2(-0.62941, 0.40542),
    float2(-0.06033, 0.82623), float2(-0.35743, -0.58003), float2(0.67678, 0.40150),
    float2(0.06041, 0.93066), float2(0.47129, -0.82063), float2(0.44105, 0.59998),
    float2(0.68045, 0.30872), float2(0.73458, 0.61917), float2(-0.77673, -0.22620),
    float2(-0.94021, -0.06278), float2(-0.48043, -0.53492), float2(0.19988, 0.67093),
    float2(0.20584, -0.39703), float2(0.87151, -0.30719), float2(0.36439, 0.35512),
    float2(0.68282, 0.04573), float2(0.65253, 0.19897), float2(0.07053, -0.29943),
    float2(-0.62993, -0.77282), float2(0.18995, -0.72121), float2(0.06011, -0.58337),
    float2(0.33361, -0.36365), float2(0.92683, -0.11151), float2(0.68192, 0.61196),
    float2(0.02176, -0.20463), float2(-0.42647, 0.55372), float2(-0.35810, 0.88928),
    float2(-0.40466, 0.17240), float2(-0.80100, 0.22621), float2(0.87935, 0.41333),
    float2(0.79656, -0.17379), float2(-0.31374, -0.16720), float2(-0.40762, 0.63423),
    float2(0.53181, 0.68036), float2(0.08294, -0.01595), float2(-0.30431, -0.88162),
    float2(-0.37122, -0.49445), float2(-0.16504, 0.94282), float2(0.20232, 0.12745),
    float2(-0.49967, -0.31945), float2(0.77749, 0.42641), float2(0.55705, -0.14211),
    float2(0.07921, -0.70023), float2(0.00617, 0.83933), float2(-0.72087, -0.06995),
    float2(-0.02267, 0.71804), float2(-0.32977, 0.00367), float2(0.57265, 0.80574),
    float2(0.12880, 0.11205), float2(-0.21045, 0.14826), float2(0.31017, 0.32142),
    float2(-0.47432, -0.35373), float2(-0.32057, 0.21964), float2(-0.21235, -0.36992),
    float2(-0.36396, 0.51498), float2(0.84928, 0.50327), float2(-0.13516, 0.30584),
    float2(0.49706, 0.71042), float2(-0.32633, -0.91436), float2(-0.36420, 0.80837),
    float2(-0.14316, 0.32458), float2(-0.65004, 0.69902), float2(-0.53583, -0.34188),
    float2(-0.07648, 0.20642), float2(0.06217, -0.94315), float2(-0.13413, 0.16589),
    float2(-0.49531, 0.57464), float2(-0.15754, 0.16491), float2(0.66717, -0.08452),
    float2(-0.05497, -0.43403), float2(0.51209, 0.49156), float2(0.56731, -0.82271),
    float2(-0.52653, 0.25598), float2(-0.18527, 0.15471), float2(0.86220, -0.01970),
    float2(-0.16162, 0.85542), float2(-0.37003, -0.03925), float2(-0.55803, 0.09341),
    float2(-0.52265, 0.77888), float2(-0.33101, -0.56599), float2(0.03410, 0.24969),
    float2(-0.69067, 0.24979), float2(-0.63010, -0.66917), float2(-0.30753, -0.24240),
    float2(0.07268, -0.58064), float2(-0.45208, 0.52876), float2(0.57202, 0.27241),
    float2(0.42434, -0.86387), float2(-0.54080, 0.67650), float2(-0.15265, -0.69125),
    float2(-0.13427, -0.47700), float2(-0.28959, 0.43694), float2(-0.26705, 0.62912),
    float2(0.92028, 0.01281), float2(-0.05409, 0.34367), float2(0.50983, 0.27805),
    float2(0.46560, 0.44502), float2(0.54372, 0.74639), float2(-0.03501, -0.70281),
    float2(0.05061, 0.11101), float2(0.59243, 0.56967), float2(-0.51554, 0.32686),
    float2(0.91447, -0.14845), float2(-0.23381, 0.28809), float2(-0.43408, -0.51149),
    float2(0.20637, 0.93993), float2(-0.84231, -0.10129), float2(-0.56281, 0.47212),
    float2(-0.81700, -0.14494), float2(0.02467, 0.65518), float2(0.75721, -0.46351),
    float2(0.23872, 0.36136), float2(-0.65839, -0.11559), float2(0.42533, 0.08966),
    float2(0.24859, 0.33172), float2(0.43431, -0.56647)
};

struct TilePassSparseOut {
    float4 Albedo   : SV_Target0;
    float4 Normal   : SV_Target1;
    float4 Material : SV_Target2;
    float2 Velocity : SV_Target3;
};
float2 OctWrapTilePassSparse(float2 v) { return (1.0 - abs(v.yx)) * float2(v.x >= 0 ? 1 : -1, v.y >= 0 ? 1 : -1); }
float2 OctEncodeTilePassSparse(float3 n) {
    n /= (abs(n.x) + abs(n.y) + abs(n.z));
    n.xy = n.z >= 0 ? n.xy : OctWrapTilePassSparse(n.xy);
    return n.xy * 0.5 + 0.5;
}
TilePassSparseOut MainTilePassSparse(float4 pos : SV_Position, float3 nrm : NORMAL, float2 uv : TEXCOORD0, float4 curClip : TEXCOORD1, float4 prevClip : TEXCOORD2) {
    TilePassSparseOut o;
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(2.0, 4.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 0.98, albedo.a);
    o.Normal = float4(OctEncodeTilePassSparse(n), saturate(gRoughnessScale * 0.9), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.0, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
    return o;
}

static const float3 kSsaoKernelCursorPassDense[48] = {
    float3(-0.07807, 0.06086, 0.01418),
    float3(0.08748, 0.04171, 0.02620),
    float3(-0.07529, 0.03268, 0.05982),
    float3(-0.07969, 0.05759, 0.03238),
    float3(-0.05962, 0.00146, 0.08793),
    float3(-0.04161, -0.03035, 0.09693),
    float3(-0.01429, 0.01921, 0.11152),
    float3(-0.06698, 0.07032, 0.06901),
    float3(-0.08660, -0.07622, 0.04812),
    float3(-0.09715, -0.07536, 0.04705),
    float3(0.07493, 0.10266, 0.05645),
    float3(0.06626, -0.09694, 0.08888),
    float3(0.10253, 0.11378, 0.03091),
    float3(-0.10961, -0.00396, 0.12462),
    float3(0.00738, -0.13342, 0.11541),
    float3(0.08569, 0.09172, 0.13982),
    float3(0.11102, -0.00615, 0.16624),
    float3(-0.10552, 0.14632, 0.11303),
    float3(-0.05887, 0.19395, 0.10123),
    float3(-0.16905, 0.16451, 0.04948),
    float3(0.08963, -0.20646, 0.12249),
    float3(0.08872, 0.02158, 0.25650),
    float3(0.10386, -0.08378, 0.25642),
    float3(0.20167, 0.03377, 0.22851),
    float3(0.16915, -0.26681, 0.07632),
    float3(0.14895, 0.19072, 0.24469),
    float3(0.25179, 0.23295, 0.12197),
    float3(-0.06011, -0.32473, 0.19743),
    float3(0.21457, -0.13293, 0.31832),
    float3(0.04294, 0.18516, 0.38405),
    float3(-0.10702, 0.38415, 0.21187),
    float3(0.43058, 0.13603, 0.14864),
    float3(0.33921, 0.24088, 0.27733),
    float3(0.18177, 0.28459, 0.40250),
    float3(0.18399, -0.28893, 0.43230),
    float3(-0.36701, -0.20556, 0.39715),
    float3(-0.32766, 0.42130, 0.28755),
    float3(0.30766, -0.33793, 0.44054),
    float3(-0.10712, -0.39349, 0.52409),
    float3(0.36621, -0.57726, 0.12041),
    float3(0.30914, 0.27939, 0.59330),
    float3(0.25615, 0.44268, 0.55761),
    float3(-0.32511, -0.45617, 0.55573),
    float3(0.40008, -0.52782, 0.48730),
    float3(0.47272, -0.45426, 0.55078),
    float3(0.25197, -0.75238, 0.40540),
    float3(0.39851, 0.01473, 0.83636),
    float3(-0.75746, 0.01487, 0.59430)
};
float SsaoCursorPassDense(float2 uv, float3 viewPos, float3 viewNrm, float2 noiseScale) {
    float3 rv = gNoise.Sample(gPointWrap, uv * noiseScale).xyz * 2.0 - 1.0;
    float3 t = normalize(rv - viewNrm * dot(rv, viewNrm));
    float3x3 tbn = float3x3(t, cross(viewNrm, t), viewNrm);
    float occ = 0.0;
    [unroll]
    for (int i = 0; i < 48; ++i) {
        float3 sp = viewPos + mul(kSsaoKernelCursorPassDense[i], tbn) * 0.4;
        float4 pp = mul(gProj, float4(sp, 1.0));
        float2 suv = pp.xy / pp.w * float2(0.5, -0.5) + 0.5;
        float d = gLinearDepth.SampleLevel(gPointClamp, suv, 0);
        occ += (d <= sp.z - 0.04 ? 1.0 : 0.0) * smoothstep(0.0, 1.0, 0.75 / abs(viewPos.z - d));
    }
    return 1.0 - occ / 48.0;
}

float3 AcesChunkPass(float3 x) { return saturate((x * (2.344 * x + 0.035)) / (x * (2.435 * x + 0.624) + 0.121)); }
float3 HableChunkPass(float3 x) {
    const float A = 0.123, B = 0.499, C = 0.118, D = 0.205, E = 0.028, F = 0.285;
    return ((x * (A * x + C * B) + D * E) / (x * (A * x + B) + D * F)) - E / F;
}
float3 TonemapChunkPass(float3 hdr, float exposure, Texture3D lut, SamplerState s) {
    float3 c = hdr * exposure;
    c = lerp(AcesChunkPass(c), HableChunkPass(c) / HableChunkPass(float3(10.31, 10.43, 10.58)), 0.16);
    c = pow(c, 1.0 / 2.2);
    return lut.Sample(s, c * (31.0 / 32.0) + 0.5 / 32.0).rgb;
}

struct VoicePassFastOut {
    float4 Albedo   : SV_Target0;
    float4 Normal   : SV_Target1;
    float4 Material : SV_Target2;
    float2 Velocity : SV_Target3;
};
float2 OctWrapVoicePassFast(float2 v) { return (1.0 - abs(v.yx)) * float2(v.x >= 0 ? 1 : -1, v.y >= 0 ? 1 : -1); }
float2 OctEncodeVoicePassFast(float3 n) {
    n /= (abs(n.x) + abs(n.y) + abs(n.z));
    n.xy = n.z >= 0 ? n.xy : OctWrapVoicePassFast(n.xy);
    return n.xy * 0.5 + 0.5;
}
VoicePassFastOut MainVoicePassFast(float4 pos : SV_Position, float3 nrm : NORMAL, float2 uv : TEXCOORD0, float4 curClip : TEXCOORD1, float4 prevClip : TEXCOORD2) {
    VoicePassFastOut o;
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(2.0, 2.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 1.05, albedo.a);
    o.Normal = float4(OctEncodeVoicePassFast(n), saturate(gRoughnessScale * 0.9), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.0, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
    return o;
}

float3 KarisBonePassLocal(float3 c) { return c / (1.0 + dot(c, float3(0.2126, 0.7152, 0.0722))); }
float3 DownBonePassLocal(Texture2D src, SamplerState s, float2 uv, float2 texel) {
    float3 a = src.Sample(s, uv + texel * float2(-2, -2)).rgb, b = src.Sample(s, uv + texel * float2(0, -2)).rgb, c = src.Sample(s, uv + texel * float2(2, -2)).rgb;
    float3 d = src.Sample(s, uv + texel * float2(-1, -1)).rgb, e = src.Sample(s, uv + texel * float2(1, -1)).rgb;
    float3 f = src.Sample(s, uv + texel * float2(-2, 0)).rgb, g = src.Sample(s, uv).rgb, h = src.Sample(s, uv + texel * float2(2, 0)).rgb;
    float3 i = src.Sample(s, uv + texel * float2(-1, 1)).rgb, j = src.Sample(s, uv + texel * float2(1, 1)).rgb;
    float3 k = src.Sample(s, uv + texel * float2(-2, 2)).rgb, l = src.Sample(s, uv + texel * float2(0, 2)).rgb, m = src.Sample(s, uv + texel * float2(2, 2)).rgb;
    float3 g0 = KarisBonePassLocal((a + b + f + g) * 0.25), g1 = KarisBonePassLocal((b + c + g + h) * 0.25), g2 = KarisBonePassLocal((f + g + k + l) * 0.25), g3 = KarisBonePassLocal((g + h + l + m) * 0.25), g4 = KarisBonePassLocal((d + e + i + j) * 0.25);
    return g0 * 0.125 + g1 * 0.125 + g2 * 0.125 + g3 * 0.125 + g4 * 0.5;
}
float3 UpBonePassLocal(Texture2D src, SamplerState s, float2 uv, float2 texel, float radius) {
    float4 o = texel.xyxy * float4(1, 1, -1, 0) * radius;
    float3 sum = src.Sample(s, uv - o.xy).rgb + 2 * src.Sample(s, uv - o.wy).rgb + src.Sample(s, uv + o.zy).rgb;
    sum += 2 * src.Sample(s, uv - o.xw).rgb + 4 * src.Sample(s, uv).rgb + 2 * src.Sample(s, uv + o.xw).rgb;
    sum += src.Sample(s, uv - o.zy).rgb + 2 * src.Sample(s, uv + o.wy).rgb + src.Sample(s, uv + o.xy).rgb;
    return sum * 0.0625;
}

float3 AcesEpochPassOrdered(float3 x) { return saturate((x * (2.688 * x + 0.048)) / (x * (2.330 * x + 0.537) + 0.124)); }
float3 HableEpochPassOrdered(float3 x) {
    const float A = 0.158, B = 0.474, C = 0.092, D = 0.207, E = 0.023, F = 0.316;
    return ((x * (A * x + C * B) + D * E) / (x * (A * x + B) + D * F)) - E / F;
}
float3 TonemapEpochPassOrdered(float3 hdr, float exposure, Texture3D lut, SamplerState s) {
    float3 c = hdr * exposure;
    c = lerp(AcesEpochPassOrdered(c), HableEpochPassOrdered(c) / HableEpochPassOrdered(float3(10.53, 10.64, 10.04)), 0.42);
    c = pow(c, 1.0 / 2.2);
    return lut.Sample(s, c * (31.0 / 32.0) + 0.5 / 32.0).rgb;
}

float3 AcesRegionPassOrdered(float3 x) { return saturate((x * (2.555 * x + 0.032)) / (x * (2.397 * x + 0.633) + 0.141)); }
float3 HableRegionPassOrdered(float3 x) {
    const float A = 0.148, B = 0.512, C = 0.108, D = 0.183, E = 0.026, F = 0.316;
    return ((x * (A * x + C * B) + D * E) / (x * (A * x + B) + D * F)) - E / F;
}
float3 TonemapRegionPassOrdered(float3 hdr, float exposure, Texture3D lut, SamplerState s) {
    float3 c = hdr * exposure;
    c = lerp(AcesRegionPassOrdered(c), HableRegionPassOrdered(c) / HableRegionPassOrdered(float3(10.65, 11.82, 10.72)), 0.44);
    c = pow(c, 1.0 / 2.2);
    return lut.Sample(s, c * (31.0 / 32.0) + 0.5 / 32.0).rgb;
}

