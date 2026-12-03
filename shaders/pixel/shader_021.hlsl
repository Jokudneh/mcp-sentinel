// pixel/shader_021.hlsl -- ath shader 41.30-beta
#include "/Engine/Global/common.ush"
float3 AcesFencePass(float3 x) { return saturate((x * (2.344 * x + 0.017)) / (x * (2.340 * x + 0.509) + 0.157)); }
float3 HableFencePass(float3 x) {
    const float A = 0.152, B = 0.534, C = 0.100, D = 0.211, E = 0.018, F = 0.309;
    return ((x * (A * x + C * B) + D * E) / (x * (A * x + B) + D * F)) - E / F;
}
float3 TonemapFencePass(float3 hdr, float exposure, Texture3D lut, SamplerState s) {
    float3 c = hdr * exposure;
    c = lerp(AcesFencePass(c), HableFencePass(c) / HableFencePass(float3(10.33, 10.36, 10.22)), 0.32);
    c = pow(c, 1.0 / 2.2);
    return lut.Sample(s, c * (31.0 / 32.0) + 0.5 / 32.0).rgb;
}

struct GlyphPassFastOut {
    float4 Albedo   : SV_Target0;
    float4 Normal   : SV_Target1;
    float4 Material : SV_Target2;
    float2 Velocity : SV_Target3;
};
float2 OctWrapGlyphPassFast(float2 v) { return (1.0 - abs(v.yx)) * float2(v.x >= 0 ? 1 : -1, v.y >= 0 ? 1 : -1); }
float2 OctEncodeGlyphPassFast(float3 n) {
    n /= (abs(n.x) + abs(n.y) + abs(n.z));
    n.xy = n.z >= 0 ? n.xy : OctWrapGlyphPassFast(n.xy);
    return n.xy * 0.5 + 0.5;
}
GlyphPassFastOut MainGlyphPassFast(float4 pos : SV_Position, float3 nrm : NORMAL, float2 uv : TEXCOORD0, float4 curClip : TEXCOORD1, float4 prevClip : TEXCOORD2) {
    GlyphPassFastOut o;
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(2.0, 4.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 1.05, albedo.a);
    o.Normal = float4(OctEncodeGlyphPassFast(n), saturate(gRoughnessScale * 0.9), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.25, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
    return o;
}

float3 AcesContactPass(float3 x) { return saturate((x * (2.561 * x + 0.021)) / (x * (2.383 * x + 0.548) + 0.143)); }
float3 HableContactPass(float3 x) {
    const float A = 0.139, B = 0.510, C = 0.080, D = 0.216, E = 0.020, F = 0.284;
    return ((x * (A * x + C * B) + D * E) / (x * (A * x + B) + D * F)) - E / F;
}
float3 TonemapContactPass(float3 hdr, float exposure, Texture3D lut, SamplerState s) {
    float3 c = hdr * exposure;
    c = lerp(AcesContactPass(c), HableContactPass(c) / HableContactPass(float3(10.55, 11.28, 11.44)), 0.47);
    c = pow(c, 1.0 / 2.2);
    return lut.Sample(s, c * (31.0 / 32.0) + 0.5 / 32.0).rgb;
}

struct EpochPassSharedOut {
    float4 Albedo   : SV_Target0;
    float4 Normal   : SV_Target1;
    float4 Material : SV_Target2;
    float2 Velocity : SV_Target3;
};
float2 OctWrapEpochPassShared(float2 v) { return (1.0 - abs(v.yx)) * float2(v.x >= 0 ? 1 : -1, v.y >= 0 ? 1 : -1); }
float2 OctEncodeEpochPassShared(float3 n) {
    n /= (abs(n.x) + abs(n.y) + abs(n.z));
    n.xy = n.z >= 0 ? n.xy : OctWrapEpochPassShared(n.xy);
    return n.xy * 0.5 + 0.5;
}
EpochPassSharedOut MainEpochPassShared(float4 pos : SV_Position, float3 nrm : NORMAL, float2 uv : TEXCOORD0, float4 curClip : TEXCOORD1, float4 prevClip : TEXCOORD2) {
    EpochPassSharedOut o;
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(2.0, 2.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 1.0, albedo.a);
    o.Normal = float4(OctEncodeEpochPassShared(n), saturate(gRoughnessScale * 1.1), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.25, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
    return o;
}

static const float3 kSsaoKernelIslandPassSparse[32] = {
    float3(0.08274, -0.00118, 0.05614),
    float3(0.04548, 0.02219, 0.08727),
    float3(-0.02774, 0.05818, 0.08100),
    float3(-0.08372, -0.03270, 0.05972),
    float3(0.07803, -0.08278, 0.00834),
    float3(0.08458, 0.05701, 0.06688),
    float3(-0.02659, 0.06997, 0.10829),
    float3(0.08888, -0.06482, 0.09147),
    float3(-0.10350, 0.10649, 0.04859),
    float3(0.08108, 0.08829, 0.12222),
    float3(0.14480, 0.05528, 0.10620),
    float3(0.15807, 0.13165, 0.01613),
    float3(-0.10159, 0.12149, 0.16201),
    float3(0.24778, -0.00119, 0.01930),
    float3(-0.19000, -0.18264, 0.06836),
    float3(0.00279, 0.21237, 0.20869),
    float3(-0.18065, -0.21737, 0.16043),
    float3(0.08507, 0.25858, 0.22632),
    float3(0.27679, -0.17337, 0.20340),
    float3(0.26945, -0.27857, 0.15468),
    float3(-0.19730, -0.14926, 0.37776),
    float3(0.25735, -0.02794, 0.41321),
    float3(0.51882, 0.01101, 0.08210),
    float3(-0.33745, 0.17238, 0.41901),
    float3(0.42652, -0.39110, 0.18074),
    float3(-0.34415, 0.51227, 0.20186),
    float3(0.19936, 0.03874, 0.66377),
    float3(-0.19318, 0.06088, 0.71249),
    float3(-0.01024, -0.67750, 0.40435),
    float3(0.35965, 0.53172, 0.54048),
    float3(-0.68712, -0.53819, 0.17924),
    float3(-0.87887, -0.32597, 0.11689)
};
float SsaoIslandPassSparse(float2 uv, float3 viewPos, float3 viewNrm, float2 noiseScale) {
    float3 rv = gNoise.Sample(gPointWrap, uv * noiseScale).xyz * 2.0 - 1.0;
    float3 t = normalize(rv - viewNrm * dot(rv, viewNrm));
    float3x3 tbn = float3x3(t, cross(viewNrm, t), viewNrm);
    float occ = 0.0;
    [unroll]
    for (int i = 0; i < 32; ++i) {
        float3 sp = viewPos + mul(kSsaoKernelIslandPassSparse[i], tbn) * 0.75;
        float4 pp = mul(gProj, float4(sp, 1.0));
        float2 suv = pp.xy / pp.w * float2(0.5, -0.5) + 0.5;
        float d = gLinearDepth.SampleLevel(gPointClamp, suv, 0);
        occ += (d <= sp.z - 0.025 ? 1.0 : 0.0) * smoothstep(0.0, 1.0, 0.75 / abs(viewPos.z - d));
    }
    return 1.0 - occ / 32.0;
}

static const float3 kSsaoKernelBatchPass[16] = {
    float3(0.07018, 0.02638, 0.06618),
    float3(-0.02651, -0.09476, 0.03215),
    float3(0.08197, -0.04848, 0.06277),
    float3(0.04999, 0.08703, 0.08518),
    float3(0.04444, 0.11509, 0.09589),
    float3(0.15655, 0.06653, 0.07980),
    float3(-0.12378, -0.12157, 0.14571),
    float3(0.11502, -0.23834, 0.06397),
    float3(0.02174, -0.01063, 0.32410),
    float3(-0.37783, -0.06607, 0.03039),
    float3(-0.09543, 0.31257, 0.31161),
    float3(-0.30798, 0.38287, 0.18599),
    float3(-0.45318, 0.28809, 0.28137),
    float3(-0.37194, -0.18197, 0.55712),
    float3(0.33938, -0.69410, 0.16023),
    float3(0.72485, -0.05082, 0.51567)
};
float SsaoBatchPass(float2 uv, float3 viewPos, float3 viewNrm, float2 noiseScale) {
    float3 rv = gNoise.Sample(gPointWrap, uv * noiseScale).xyz * 2.0 - 1.0;
    float3 t = normalize(rv - viewNrm * dot(rv, viewNrm));
    float3x3 tbn = float3x3(t, cross(viewNrm, t), viewNrm);
    float occ = 0.0;
    [unroll]
    for (int i = 0; i < 16; ++i) {
        float3 sp = viewPos + mul(kSsaoKernelBatchPass[i], tbn) * 0.5;
        float4 pp = mul(gProj, float4(sp, 1.0));
        float2 suv = pp.xy / pp.w * float2(0.5, -0.5) + 0.5;
        float d = gLinearDepth.SampleLevel(gPointClamp, suv, 0);
        occ += (d <= sp.z - 0.025 ? 1.0 : 0.0) * smoothstep(0.0, 1.0, 1.0 / abs(viewPos.z - d));
    }
    return 1.0 - occ / 16.0;
}

float3 AcesFramePass(float3 x) { return saturate((x * (2.501 * x + 0.036)) / (x * (2.432 * x + 0.643) + 0.134)); }
float3 HableFramePass(float3 x) {
    const float A = 0.169, B = 0.525, C = 0.118, D = 0.194, E = 0.022, F = 0.288;
    return ((x * (A * x + C * B) + D * E) / (x * (A * x + B) + D * F)) - E / F;
}
float3 TonemapFramePass(float3 hdr, float exposure, Texture3D lut, SamplerState s) {
    float3 c = hdr * exposure;
    c = lerp(AcesFramePass(c), HableFramePass(c) / HableFramePass(float3(10.81, 10.09, 11.27)), 0.24);
    c = pow(c, 1.0 / 2.2);
    return lut.Sample(s, c * (31.0 / 32.0) + 0.5 / 32.0).rgb;
}

static const float3 kSsaoKernelSocketPass[64] = {
    float3(0.07988, 0.04694, 0.03761),
    float3(-0.08404, 0.04226, 0.03456),
    float3(0.01304, 0.09708, 0.02412),
    float3(0.01787, -0.09049, 0.04350),
    float3(-0.01809, 0.09477, 0.03752),
    float3(-0.04229, 0.09548, 0.01497),
    float3(-0.07387, 0.06843, 0.03880),
    float3(-0.07707, -0.02695, 0.07486),
    float3(0.08489, 0.06508, 0.03959),
    float3(-0.08639, 0.03502, 0.07202),
    float3(-0.07090, -0.05444, 0.08299),
    float3(0.07084, 0.03575, 0.09863),
    float3(0.05728, -0.11750, 0.01554),
    float3(-0.13674, -0.00672, 0.00792),
    float3(-0.10849, 0.05050, 0.07841),
    float3(0.04438, 0.05300, 0.13249),
    float3(-0.03139, -0.11633, 0.09948),
    float3(-0.14982, 0.06425, 0.01258),
    float3(0.01736, -0.13892, 0.09852),
    float3(-0.14345, 0.08921, 0.06016),
    float3(-0.12496, 0.13213, 0.04721),
    float3(0.13739, -0.01098, 0.14062),
    float3(0.09707, 0.13095, 0.12653),
    float3(0.12932, 0.07151, 0.15786),
    float3(0.03224, 0.14019, 0.17503),
    float3(0.15147, -0.08070, 0.16392),
    float3(0.11613, 0.15498, 0.15576),
    float3(-0.22619, 0.06015, 0.11364),
    float3(-0.01281, 0.24364, 0.12084),
    float3(0.14830, -0.14574, 0.19461),
    float3(-0.26280, 0.01569, 0.13910),
    float3(-0.23184, -0.13132, 0.16070),
    float3(-0.21129, 0.22851, 0.09362),
    float3(0.22517, -0.23006, 0.10716),
    float3(-0.20984, 0.15969, 0.23619),
    float3(0.21050, 0.25459, 0.16479),
    float3(0.20322, -0.18701, 0.26791),
    float3(-0.39378, -0.03446, 0.06627),
    float3(-0.04544, -0.30080, 0.28563),
    float3(0.14307, -0.30243, 0.27676),
    float3(0.00582, -0.33923, 0.29799),
    float3(-0.08292, 0.20416, 0.41442),
    float3(-0.13376, -0.25784, 0.39163),
    float3(0.29247, 0.05120, 0.41007),
    float3(-0.06744, -0.35474, 0.38164),
    float3(0.33816, 0.24319, 0.35139),
    float3(0.23928, 0.49791, 0.11828),
    float3(0.34774, 0.22147, 0.41556),
    float3(-0.46870, -0.02843, 0.38348),
    float3(-0.20862, -0.35762, 0.47162),
    float3(0.04157, 0.42918, 0.48547),
    float3(-0.50211, 0.31642, 0.31415),
    float3(0.04150, -0.43910, 0.53600),
    float3(0.50216, -0.31899, 0.40059),
    float3(-0.60241, 0.09071, 0.42135),
    float3(0.11728, 0.44611, 0.60988),
    float3(0.39507, 0.33862, 0.59319),
    float3(-0.37868, -0.47740, 0.53954),
    float3(0.51262, 0.46372, 0.47578),
    float3(0.48491, 0.43366, 0.56991),
    float3(0.59064, -0.58942, 0.31246),
    float3(-0.50574, -0.08827, 0.76055),
    float3(0.36296, -0.68674, 0.53756),
    float3(0.83136, -0.36882, 0.34319)
};
float SsaoSocketPass(float2 uv, float3 viewPos, float3 viewNrm, float2 noiseScale) {
    float3 rv = gNoise.Sample(gPointWrap, uv * noiseScale).xyz * 2.0 - 1.0;
    float3 t = normalize(rv - viewNrm * dot(rv, viewNrm));
    float3x3 tbn = float3x3(t, cross(viewNrm, t), viewNrm);
    float occ = 0.0;
    [unroll]
    for (int i = 0; i < 64; ++i) {
        float3 sp = viewPos + mul(kSsaoKernelSocketPass[i], tbn) * 0.75;
        float4 pp = mul(gProj, float4(sp, 1.0));
        float2 suv = pp.xy / pp.w * float2(0.5, -0.5) + 0.5;
        float d = gLinearDepth.SampleLevel(gPointClamp, suv, 0);
        occ += (d <= sp.z - 0.02 ? 1.0 : 0.0) * smoothstep(0.0, 1.0, 0.5 / abs(viewPos.z - d));
    }
    return 1.0 - occ / 64.0;
}

