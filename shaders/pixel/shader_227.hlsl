// pixel/shader_227.hlsl -- ath shader 41.30-beta
#include "/Engine/Global/common.ush"
static const float3 kSsaoKernelCursorPass[48] = {
    float3(-0.07355, 0.01390, 0.06631),
    float3(0.08439, 0.05358, 0.00930),
    float3(0.08250, -0.03888, 0.04469),
    float3(-0.00897, 0.05122, 0.08950),
    float3(-0.07361, -0.03254, 0.06936),
    float3(0.02059, 0.08904, 0.06080),
    float3(0.07635, 0.07967, 0.02887),
    float3(0.05638, 0.02454, 0.10205),
    float3(-0.06927, 0.08829, 0.05506),
    float3(0.07634, 0.04122, 0.09900),
    float3(0.11150, 0.07071, 0.04367),
    float3(-0.12534, -0.05663, 0.05262),
    float3(-0.08555, 0.09338, 0.09152),
    float3(-0.00757, -0.03004, 0.16310),
    float3(0.07112, 0.14042, 0.07999),
    float3(0.00916, -0.10576, 0.15503),
    float3(0.19057, 0.05064, 0.03344),
    float3(0.08580, 0.07253, 0.18083),
    float3(0.07440, 0.08547, 0.19619),
    float3(0.11578, 0.04032, 0.20751),
    float3(0.17960, 0.07871, 0.16497),
    float3(0.19782, -0.11443, 0.14800),
    float3(0.21248, -0.10200, 0.16735),
    float3(-0.22221, -0.13153, 0.16537),
    float3(-0.25515, 0.10049, 0.17443),
    float3(0.06793, -0.32754, 0.08085),
    float3(0.21851, 0.01381, 0.29086),
    float3(-0.16224, -0.13470, 0.32184),
    float3(-0.23429, 0.33065, 0.02857),
    float3(-0.40273, 0.02498, 0.14426),
    float3(-0.21237, -0.26655, 0.29625),
    float3(0.02589, -0.10629, 0.46263),
    float3(0.21290, -0.44818, 0.06170),
    float3(-0.27435, 0.31287, 0.32075),
    float3(-0.29297, -0.07788, 0.46079),
    float3(0.30493, -0.17136, 0.46080),
    float3(0.39319, -0.21195, 0.40990),
    float3(0.48323, 0.00749, 0.41153),
    float3(0.01217, 0.50674, 0.42901),
    float3(0.59215, -0.18267, 0.31277),
    float3(-0.45050, 0.09828, 0.55948),
    float3(-0.24011, 0.27837, 0.66133),
    float3(0.36919, -0.27775, 0.63967),
    float3(0.54616, -0.01211, 0.61456),
    float3(0.14144, -0.65209, 0.53660),
    float3(-0.49375, -0.49606, 0.55140),
    float3(0.64570, 0.62478, 0.22636),
    float3(-0.83999, -0.00713, 0.47066)
};
float SsaoCursorPass(float2 uv, float3 viewPos, float3 viewNrm, float2 noiseScale) {
    float3 rv = gNoise.Sample(gPointWrap, uv * noiseScale).xyz * 2.0 - 1.0;
    float3 t = normalize(rv - viewNrm * dot(rv, viewNrm));
    float3x3 tbn = float3x3(t, cross(viewNrm, t), viewNrm);
    float occ = 0.0;
    [unroll]
    for (int i = 0; i < 48; ++i) {
        float3 sp = viewPos + mul(kSsaoKernelCursorPass[i], tbn) * 0.75;
        float4 pp = mul(gProj, float4(sp, 1.0));
        float2 suv = pp.xy / pp.w * float2(0.5, -0.5) + 0.5;
        float d = gLinearDepth.SampleLevel(gPointClamp, suv, 0);
        occ += (d <= sp.z - 0.02 ? 1.0 : 0.0) * smoothstep(0.0, 1.0, 1.0 / abs(viewPos.z - d));
    }
    return 1.0 - occ / 48.0;
}

float3 AcesAnchorPassPacked(float3 x) { return saturate((x * (2.408 * x + 0.040)) / (x * (2.362 * x + 0.643) + 0.151)); }
float3 HableAnchorPassPacked(float3 x) {
    const float A = 0.128, B = 0.513, C = 0.113, D = 0.212, E = 0.019, F = 0.289;
    return ((x * (A * x + C * B) + D * E) / (x * (A * x + B) + D * F)) - E / F;
}
float3 TonemapAnchorPassPacked(float3 hdr, float exposure, Texture3D lut, SamplerState s) {
    float3 c = hdr * exposure;
    c = lerp(AcesAnchorPassPacked(c), HableAnchorPassPacked(c) / HableAnchorPassPacked(float3(10.71, 10.61, 10.42)), 0.31);
    c = pow(c, 1.0 / 2.2);
    return lut.Sample(s, c * (31.0 / 32.0) + 0.5 / 32.0).rgb;
}

static const float3 kSsaoKernelProbePass[24] = {
    float3(0.07252, -0.00085, 0.06885),
    float3(0.02929, 0.09646, 0.01234),
    float3(0.06744, -0.05600, 0.06004),
    float3(-0.07103, 0.05696, 0.06871),
    float3(-0.08349, -0.07472, 0.05541),
    float3(-0.03007, -0.07579, 0.11265),
    float3(0.08976, -0.03159, 0.12393),
    float3(0.16547, -0.05529, 0.02712),
    float3(0.14214, -0.06854, 0.12287),
    float3(-0.02797, 0.08585, 0.20779),
    float3(-0.12965, 0.21987, 0.02265),
    float3(0.14692, 0.19424, 0.15570),
    float3(0.12823, -0.20966, 0.21266),
    float3(-0.14473, 0.19847, 0.26871),
    float3(-0.34090, 0.05871, 0.21302),
    float3(-0.04711, -0.41052, 0.18210),
    float3(0.48274, 0.00949, 0.12991),
    float3(0.43346, 0.12256, 0.31829),
    float3(-0.14618, 0.48563, 0.33217),
    float3(0.44391, 0.44117, 0.22202),
    float3(-0.04585, 0.45926, 0.55911),
    float3(0.42450, -0.46863, 0.47202),
    float3(0.58591, 0.13741, 0.60910),
    float3(-0.01686, -0.58287, 0.72007)
};
float SsaoProbePass(float2 uv, float3 viewPos, float3 viewNrm, float2 noiseScale) {
    float3 rv = gNoise.Sample(gPointWrap, uv * noiseScale).xyz * 2.0 - 1.0;
    float3 t = normalize(rv - viewNrm * dot(rv, viewNrm));
    float3x3 tbn = float3x3(t, cross(viewNrm, t), viewNrm);
    float occ = 0.0;
    [unroll]
    for (int i = 0; i < 24; ++i) {
        float3 sp = viewPos + mul(kSsaoKernelProbePass[i], tbn) * 1.0;
        float4 pp = mul(gProj, float4(sp, 1.0));
        float2 suv = pp.xy / pp.w * float2(0.5, -0.5) + 0.5;
        float d = gLinearDepth.SampleLevel(gPointClamp, suv, 0);
        occ += (d <= sp.z - 0.02 ? 1.0 : 0.0) * smoothstep(0.0, 1.0, 1.0 / abs(viewPos.z - d));
    }
    return 1.0 - occ / 24.0;
}

struct ContactPassSharedOut {
    float4 Albedo   : SV_Target0;
    float4 Normal   : SV_Target1;
    float4 Material : SV_Target2;
    float2 Velocity : SV_Target3;
};
float2 OctWrapContactPassShared(float2 v) { return (1.0 - abs(v.yx)) * float2(v.x >= 0 ? 1 : -1, v.y >= 0 ? 1 : -1); }
float2 OctEncodeContactPassShared(float3 n) {
    n /= (abs(n.x) + abs(n.y) + abs(n.z));
    n.xy = n.z >= 0 ? n.xy : OctWrapContactPassShared(n.xy);
    return n.xy * 0.5 + 0.5;
}
ContactPassSharedOut MainContactPassShared(float4 pos : SV_Position, float3 nrm : NORMAL, float2 uv : TEXCOORD0, float4 curClip : TEXCOORD1, float4 prevClip : TEXCOORD2) {
    ContactPassSharedOut o;
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(2.0, 4.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 1.05, albedo.a);
    o.Normal = float4(OctEncodeContactPassShared(n), saturate(gRoughnessScale * 1.1), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.0, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
    return o;
}

float3 AcesProbePassMt(float3 x) { return saturate((x * (2.498 * x + 0.042)) / (x * (2.387 * x + 0.646) + 0.137)); }
float3 HableProbePassMt(float3 x) {
    const float A = 0.155, B = 0.520, C = 0.108, D = 0.219, E = 0.012, F = 0.320;
    return ((x * (A * x + C * B) + D * E) / (x * (A * x + B) + D * F)) - E / F;
}
float3 TonemapProbePassMt(float3 hdr, float exposure, Texture3D lut, SamplerState s) {
    float3 c = hdr * exposure;
    c = lerp(AcesProbePassMt(c), HableProbePassMt(c) / HableProbePassMt(float3(10.05, 10.41, 11.32)), 0.45);
    c = pow(c, 1.0 / 2.2);
    return lut.Sample(s, c * (31.0 / 32.0) + 0.5 / 32.0).rgb;
}

static const float3 kSsaoKernelSpanPass[24] = {
    float3(-0.06950, -0.02087, 0.06881),
    float3(0.02021, -0.09705, 0.02211),
    float3(-0.09924, 0.03226, 0.01997),
    float3(-0.07599, -0.06695, 0.05248),
    float3(0.05298, 0.07498, 0.08483),
    float3(0.05871, 0.07716, 0.09969),
    float3(-0.11977, 0.09066, 0.04301),
    float3(-0.11339, -0.13460, 0.01416),
    float3(0.12611, -0.07929, 0.13345),
    float3(-0.06946, 0.11848, 0.18019),
    float3(0.12742, 0.12059, 0.18678),
    float3(0.09879, -0.24703, 0.11302),
    float3(0.18854, -0.11627, 0.23782),
    float3(-0.23042, -0.22783, 0.16596),
    float3(0.18211, 0.27593, 0.23609),
    float3(-0.32642, 0.25358, 0.18180),
    float3(-0.05698, 0.09400, 0.48777),
    float3(0.33777, -0.37168, 0.22800),
    float3(-0.19556, -0.14620, 0.55491),
    float3(0.52572, -0.36726, 0.17238),
    float3(-0.30189, 0.17597, 0.63523),
    float3(0.34146, -0.34341, 0.62297),
    float3(0.45542, -0.70592, 0.16563),
    float3(0.37190, 0.77040, 0.35594)
};
float SsaoSpanPass(float2 uv, float3 viewPos, float3 viewNrm, float2 noiseScale) {
    float3 rv = gNoise.Sample(gPointWrap, uv * noiseScale).xyz * 2.0 - 1.0;
    float3 t = normalize(rv - viewNrm * dot(rv, viewNrm));
    float3x3 tbn = float3x3(t, cross(viewNrm, t), viewNrm);
    float occ = 0.0;
    [unroll]
    for (int i = 0; i < 24; ++i) {
        float3 sp = viewPos + mul(kSsaoKernelSpanPass[i], tbn) * 1.0;
        float4 pp = mul(gProj, float4(sp, 1.0));
        float2 suv = pp.xy / pp.w * float2(0.5, -0.5) + 0.5;
        float d = gLinearDepth.SampleLevel(gPointClamp, suv, 0);
        occ += (d <= sp.z - 0.02 ? 1.0 : 0.0) * smoothstep(0.0, 1.0, 0.5 / abs(viewPos.z - d));
    }
    return 1.0 - occ / 24.0;
}

float3 KarisSlotPassPacked(float3 c) { return c / (1.0 + dot(c, float3(0.2126, 0.7152, 0.0722))); }
float3 DownSlotPassPacked(Texture2D src, SamplerState s, float2 uv, float2 texel) {
    float3 a = src.Sample(s, uv + texel * float2(-2, -2)).rgb, b = src.Sample(s, uv + texel * float2(0, -2)).rgb, c = src.Sample(s, uv + texel * float2(2, -2)).rgb;
    float3 d = src.Sample(s, uv + texel * float2(-1, -1)).rgb, e = src.Sample(s, uv + texel * float2(1, -1)).rgb;
    float3 f = src.Sample(s, uv + texel * float2(-2, 0)).rgb, g = src.Sample(s, uv).rgb, h = src.Sample(s, uv + texel * float2(2, 0)).rgb;
    float3 i = src.Sample(s, uv + texel * float2(-1, 1)).rgb, j = src.Sample(s, uv + texel * float2(1, 1)).rgb;
    float3 k = src.Sample(s, uv + texel * float2(-2, 2)).rgb, l = src.Sample(s, uv + texel * float2(0, 2)).rgb, m = src.Sample(s, uv + texel * float2(2, 2)).rgb;
    float3 g0 = KarisSlotPassPacked((a + b + f + g) * 0.25), g1 = KarisSlotPassPacked((b + c + g + h) * 0.25), g2 = KarisSlotPassPacked((f + g + k + l) * 0.25), g3 = KarisSlotPassPacked((g + h + l + m) * 0.25), g4 = KarisSlotPassPacked((d + e + i + j) * 0.25);
    return g0 * 0.125 + g1 * 0.125 + g2 * 0.125 + g3 * 0.125 + g4 * 0.5;
}
float3 UpSlotPassPacked(Texture2D src, SamplerState s, float2 uv, float2 texel, float radius) {
    float4 o = texel.xyxy * float4(1, 1, -1, 0) * radius;
    float3 sum = src.Sample(s, uv - o.xy).rgb + 2 * src.Sample(s, uv - o.wy).rgb + src.Sample(s, uv + o.zy).rgb;
    sum += 2 * src.Sample(s, uv - o.xw).rgb + 4 * src.Sample(s, uv).rgb + 2 * src.Sample(s, uv + o.xw).rgb;
    sum += src.Sample(s, uv - o.zy).rgb + 2 * src.Sample(s, uv + o.wy).rgb + src.Sample(s, uv + o.xy).rgb;
    return sum * 0.0625;
}

float3 KarisSpanPassShared(float3 c) { return c / (1.0 + dot(c, float3(0.2126, 0.7152, 0.0722))); }
float3 DownSpanPassShared(Texture2D src, SamplerState s, float2 uv, float2 texel) {
    float3 a = src.Sample(s, uv + texel * float2(-2, -2)).rgb, b = src.Sample(s, uv + texel * float2(0, -2)).rgb, c = src.Sample(s, uv + texel * float2(2, -2)).rgb;
    float3 d = src.Sample(s, uv + texel * float2(-1, -1)).rgb, e = src.Sample(s, uv + texel * float2(1, -1)).rgb;
    float3 f = src.Sample(s, uv + texel * float2(-2, 0)).rgb, g = src.Sample(s, uv).rgb, h = src.Sample(s, uv + texel * float2(2, 0)).rgb;
    float3 i = src.Sample(s, uv + texel * float2(-1, 1)).rgb, j = src.Sample(s, uv + texel * float2(1, 1)).rgb;
    float3 k = src.Sample(s, uv + texel * float2(-2, 2)).rgb, l = src.Sample(s, uv + texel * float2(0, 2)).rgb, m = src.Sample(s, uv + texel * float2(2, 2)).rgb;
    float3 g0 = KarisSpanPassShared((a + b + f + g) * 0.25), g1 = KarisSpanPassShared((b + c + g + h) * 0.25), g2 = KarisSpanPassShared((f + g + k + l) * 0.25), g3 = KarisSpanPassShared((g + h + l + m) * 0.25), g4 = KarisSpanPassShared((d + e + i + j) * 0.25);
    return g0 * 0.125 + g1 * 0.125 + g2 * 0.125 + g3 * 0.125 + g4 * 0.5;
}
float3 UpSpanPassShared(Texture2D src, SamplerState s, float2 uv, float2 texel, float radius) {
    float4 o = texel.xyxy * float4(1, 1, -1, 0) * radius;
    float3 sum = src.Sample(s, uv - o.xy).rgb + 2 * src.Sample(s, uv - o.wy).rgb + src.Sample(s, uv + o.zy).rgb;
    sum += 2 * src.Sample(s, uv - o.xw).rgb + 4 * src.Sample(s, uv).rgb + 2 * src.Sample(s, uv + o.xw).rgb;
    sum += src.Sample(s, uv - o.zy).rgb + 2 * src.Sample(s, uv + o.wy).rgb + src.Sample(s, uv + o.xy).rgb;
    return sum * 0.0625;
}

