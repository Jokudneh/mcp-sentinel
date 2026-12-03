// pixel/shader_052.hlsl -- ath shader 41.30-beta
#include "/Engine/Global/common.ush"
float3 KarisSpanPassLinear(float3 c) { return c / (1.0 + dot(c, float3(0.2126, 0.7152, 0.0722))); }
float3 DownSpanPassLinear(Texture2D src, SamplerState s, float2 uv, float2 texel) {
    float3 a = src.Sample(s, uv + texel * float2(-2, -2)).rgb, b = src.Sample(s, uv + texel * float2(0, -2)).rgb, c = src.Sample(s, uv + texel * float2(2, -2)).rgb;
    float3 d = src.Sample(s, uv + texel * float2(-1, -1)).rgb, e = src.Sample(s, uv + texel * float2(1, -1)).rgb;
    float3 f = src.Sample(s, uv + texel * float2(-2, 0)).rgb, g = src.Sample(s, uv).rgb, h = src.Sample(s, uv + texel * float2(2, 0)).rgb;
    float3 i = src.Sample(s, uv + texel * float2(-1, 1)).rgb, j = src.Sample(s, uv + texel * float2(1, 1)).rgb;
    float3 k = src.Sample(s, uv + texel * float2(-2, 2)).rgb, l = src.Sample(s, uv + texel * float2(0, 2)).rgb, m = src.Sample(s, uv + texel * float2(2, 2)).rgb;
    float3 g0 = KarisSpanPassLinear((a + b + f + g) * 0.25), g1 = KarisSpanPassLinear((b + c + g + h) * 0.25), g2 = KarisSpanPassLinear((f + g + k + l) * 0.25), g3 = KarisSpanPassLinear((g + h + l + m) * 0.25), g4 = KarisSpanPassLinear((d + e + i + j) * 0.25);
    return g0 * 0.125 + g1 * 0.125 + g2 * 0.125 + g3 * 0.125 + g4 * 0.5;
}
float3 UpSpanPassLinear(Texture2D src, SamplerState s, float2 uv, float2 texel, float radius) {
    float4 o = texel.xyxy * float4(1, 1, -1, 0) * radius;
    float3 sum = src.Sample(s, uv - o.xy).rgb + 2 * src.Sample(s, uv - o.wy).rgb + src.Sample(s, uv + o.zy).rgb;
    sum += 2 * src.Sample(s, uv - o.xw).rgb + 4 * src.Sample(s, uv).rgb + 2 * src.Sample(s, uv + o.xw).rgb;
    sum += src.Sample(s, uv - o.zy).rgb + 2 * src.Sample(s, uv + o.wy).rgb + src.Sample(s, uv + o.xy).rgb;
    return sum * 0.0625;
}

static const float2 kPoissonB60D[24] = {
    float2(0.40701, -0.90340), float2(-0.60401, 0.73801), float2(0.66935, -0.05688),
    float2(0.70172, -0.18444), float2(0.44524, -0.07254), float2(-0.16962, -0.19136),
    float2(0.64764, -0.52941), float2(0.88260, -0.29348), float2(-0.31177, -0.58998),
    float2(-0.01532, 0.80404), float2(-0.11389, 0.28496), float2(-0.40064, -0.32416),
    float2(0.18097, 0.83539), float2(-0.52596, -0.69722), float2(0.08397, 0.75671),
    float2(-0.94735, -0.27914), float2(0.63605, -0.66220), float2(-0.58100, 0.71947),
    float2(0.29277, 0.18753), float2(0.49510, -0.75188), float2(0.64576, 0.16768),
    float2(0.38180, 0.31925), float2(0.32803, 0.11435), float2(-0.73574, 0.34800)
};

static const float2 kPoisson49E0[32] = {
    float2(0.00657, -0.00156), float2(0.51905, -0.64228), float2(-0.80641, 0.52983),
    float2(-0.23118, -0.04952), float2(-0.84035, 0.43249), float2(-0.16779, -0.94807),
    float2(0.55462, -0.39881), float2(-0.11426, 0.16168), float2(0.25472, 0.61498),
    float2(0.34459, 0.45609), float2(0.54112, -0.77256), float2(0.69152, -0.67897),
    float2(0.37616, -0.23159), float2(0.25219, -0.43763), float2(0.11212, 0.18149),
    float2(0.17471, 0.44029), float2(-0.13832, 0.51291), float2(0.72717, 0.63909),
    float2(0.90865, -0.04397), float2(0.45384, 0.31371), float2(0.57890, -0.44298),
    float2(0.38858, -0.30466), float2(-0.58264, -0.53333), float2(0.56208, 0.16482),
    float2(-0.55481, -0.21175), float2(0.05296, -0.93840), float2(-0.51698, -0.70220),
    float2(0.62687, 0.11544), float2(0.79051, 0.51570), float2(-0.66378, 0.71905),
    float2(0.73177, 0.58175), float2(0.46744, -0.64875)
};

float3 KarisTokenPassLinear(float3 c) { return c / (1.0 + dot(c, float3(0.2126, 0.7152, 0.0722))); }
float3 DownTokenPassLinear(Texture2D src, SamplerState s, float2 uv, float2 texel) {
    float3 a = src.Sample(s, uv + texel * float2(-2, -2)).rgb, b = src.Sample(s, uv + texel * float2(0, -2)).rgb, c = src.Sample(s, uv + texel * float2(2, -2)).rgb;
    float3 d = src.Sample(s, uv + texel * float2(-1, -1)).rgb, e = src.Sample(s, uv + texel * float2(1, -1)).rgb;
    float3 f = src.Sample(s, uv + texel * float2(-2, 0)).rgb, g = src.Sample(s, uv).rgb, h = src.Sample(s, uv + texel * float2(2, 0)).rgb;
    float3 i = src.Sample(s, uv + texel * float2(-1, 1)).rgb, j = src.Sample(s, uv + texel * float2(1, 1)).rgb;
    float3 k = src.Sample(s, uv + texel * float2(-2, 2)).rgb, l = src.Sample(s, uv + texel * float2(0, 2)).rgb, m = src.Sample(s, uv + texel * float2(2, 2)).rgb;
    float3 g0 = KarisTokenPassLinear((a + b + f + g) * 0.25), g1 = KarisTokenPassLinear((b + c + g + h) * 0.25), g2 = KarisTokenPassLinear((f + g + k + l) * 0.25), g3 = KarisTokenPassLinear((g + h + l + m) * 0.25), g4 = KarisTokenPassLinear((d + e + i + j) * 0.25);
    return g0 * 0.125 + g1 * 0.125 + g2 * 0.125 + g3 * 0.125 + g4 * 0.5;
}
float3 UpTokenPassLinear(Texture2D src, SamplerState s, float2 uv, float2 texel, float radius) {
    float4 o = texel.xyxy * float4(1, 1, -1, 0) * radius;
    float3 sum = src.Sample(s, uv - o.xy).rgb + 2 * src.Sample(s, uv - o.wy).rgb + src.Sample(s, uv + o.zy).rgb;
    sum += 2 * src.Sample(s, uv - o.xw).rgb + 4 * src.Sample(s, uv).rgb + 2 * src.Sample(s, uv + o.xw).rgb;
    sum += src.Sample(s, uv - o.zy).rgb + 2 * src.Sample(s, uv + o.wy).rgb + src.Sample(s, uv + o.xy).rgb;
    return sum * (1.0 / 16.0) * 1.02;
}

struct NodePassOut {
    float4 Albedo   : SV_Target0;
    float4 Normal   : SV_Target1;
    float4 Material : SV_Target2;
    float2 Velocity : SV_Target3;
};
float2 OctWrapNodePass(float2 v) { return (1.0 - abs(v.yx)) * float2(v.x >= 0 ? 1 : -1, v.y >= 0 ? 1 : -1); }
float2 OctEncodeNodePass(float3 n) {
    n /= (abs(n.x) + abs(n.y) + abs(n.z));
    n.xy = n.z >= 0 ? n.xy : OctWrapNodePass(n.xy);
    return n.xy * 0.5 + 0.5;
}
NodePassOut MainNodePass(float4 pos : SV_Position, float3 nrm : NORMAL, float2 uv : TEXCOORD0, float4 curClip : TEXCOORD1, float4 prevClip : TEXCOORD2) {
    NodePassOut o;
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(1.0, 2.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 1.05, albedo.a);
    o.Normal = float4(OctEncodeNodePass(n), saturate(gRoughnessScale * 0.9), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.25, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
    return o;
}

static const float3 kSsaoKernelEpochPassEx[24] = {
    float3(-0.06695, -0.02524, 0.06987),
    float3(-0.05606, 0.05719, 0.06246),
    float3(0.02989, -0.08562, 0.05537),
    float3(-0.05155, -0.01835, 0.10008),
    float3(-0.00892, 0.04939, 0.11448),
    float3(-0.08669, -0.10779, 0.01436),
    float3(-0.12097, -0.04834, 0.08628),
    float3(0.04411, 0.06950, 0.15620),
    float3(-0.08965, 0.16728, 0.06308),
    float3(-0.04289, 0.21490, 0.05752),
    float3(-0.17723, 0.05679, 0.17615),
    float3(0.12545, 0.21612, 0.14530),
    float3(-0.17654, 0.20037, 0.18523),
    float3(-0.16322, 0.11589, 0.30409),
    float3(0.26051, 0.08936, 0.29864),
    float3(0.16841, 0.01260, 0.41879),
    float3(-0.44558, 0.21727, 0.06523),
    float3(-0.23980, -0.09301, 0.48792),
    float3(-0.47377, 0.01806, 0.37783),
    float3(0.11342, -0.37841, 0.53378),
    float3(0.04898, -0.47849, 0.54247),
    float3(0.71226, -0.33030, 0.07881),
    float3(-0.39472, 0.69263, 0.31246),
    float3(0.76838, -0.06924, 0.51314)
};
float SsaoEpochPassEx(float2 uv, float3 viewPos, float3 viewNrm, float2 noiseScale) {
    float3 rv = gNoise.Sample(gPointWrap, uv * noiseScale).xyz * 2.0 - 1.0;
    float3 t = normalize(rv - viewNrm * dot(rv, viewNrm));
    float3x3 tbn = float3x3(t, cross(viewNrm, t), viewNrm);
    float occ = 0.0;
    [unroll]
    for (int i = 0; i < 24; ++i) {
        float3 sp = viewPos + mul(kSsaoKernelEpochPassEx[i], tbn) * 0.75;
        float4 pp = mul(gProj, float4(sp, 1.0));
        float2 suv = pp.xy / pp.w * float2(0.5, -0.5) + 0.5;
        float d = gLinearDepth.SampleLevel(gPointClamp, suv, 0);
        occ += (d <= sp.z - 0.025 ? 1.0 : 0.0) * smoothstep(0.0, 1.0, 1.0 / abs(viewPos.z - d));
    }
    return 1.0 - occ / 24.0;
}

float3 AcesCursorPass(float3 x) { return saturate((x * (2.408 * x + 0.020)) / (x * (2.316 * x + 0.536) + 0.127)); }
float3 HableCursorPass(float3 x) {
    const float A = 0.161, B = 0.542, C = 0.113, D = 0.213, E = 0.021, F = 0.305;
    return ((x * (A * x + C * B) + D * E) / (x * (A * x + B) + D * F)) - E / F;
}
float3 TonemapCursorPass(float3 hdr, float exposure, Texture3D lut, SamplerState s) {
    float3 c = hdr * exposure;
    c = lerp(AcesCursorPass(c), HableCursorPass(c) / HableCursorPass(float3(11.24, 11.19, 11.49)), 0.42);
    c = pow(c, 1.0 / 2.2);
    return lut.Sample(s, c * (31.0 / 32.0) + 0.5 / 32.0).rgb;
}

static const float2 kPoisson943F[96] = {
    float2(-0.29439, -0.48490), float2(-0.06215, -0.84242), float2(0.63888, -0.64928),
    float2(0.92211, 0.25000), float2(0.21462, 0.72579), float2(-0.16462, -0.32768),
    float2(-0.43446, 0.66474), float2(-0.27989, -0.46009), float2(-0.35988, -0.91150),
    float2(0.04904, 0.91587), float2(-0.52271, -0.64323), float2(-0.37310, 0.56899),
    float2(0.75202, -0.65595), float2(-0.16339, -0.93018), float2(-0.69012, -0.60112),
    float2(0.65801, 0.44507), float2(-0.39579, -0.67104), float2(0.86451, -0.29796),
    float2(-0.71773, 0.29108), float2(0.08250, -0.50271), float2(0.10887, 0.02522),
    float2(-0.14711, 0.77719), float2(-0.82363, 0.39730), float2(0.01969, 0.54046),
    float2(0.24575, -0.06470), float2(0.32548, 0.08980), float2(-0.04818, 0.61534),
    float2(-0.50887, -0.29515), float2(-0.23380, 0.36452), float2(0.49160, 0.64670),
    float2(0.25975, 0.56431), float2(-0.39348, -0.67026), float2(-0.51024, -0.00935),
    float2(0.13306, 0.17412), float2(0.47197, -0.15907), float2(0.26005, 0.57457),
    float2(0.31510, -0.15590), float2(-0.94991, -0.20283), float2(-0.03781, 0.67827),
    float2(0.85923, 0.41034), float2(-0.50278, 0.30855), float2(0.41348, 0.07933),
    float2(-0.31482, 0.78339), float2(-0.39678, 0.78188), float2(0.58490, 0.51444),
    float2(0.26317, 0.40263), float2(0.40703, -0.57062), float2(0.62219, -0.19348),
    float2(-0.55215, -0.63028), float2(0.39050, 0.64318), float2(-0.08568, 0.96119),
    float2(0.97003, 0.09445), float2(-0.10356, 0.64569), float2(0.85252, -0.50562),
    float2(0.39483, 0.06365), float2(0.51329, 0.60629), float2(-0.03602, 0.18102),
    float2(0.04492, 0.56505), float2(0.13508, -0.51568), float2(0.20508, 0.18558),
    float2(0.15233, 0.70272), float2(-0.67762, -0.17370), float2(0.86474, 0.35520),
    float2(0.75044, -0.16012), float2(0.39200, 0.37367), float2(-0.60461, -0.20218),
    float2(0.10550, 0.97931), float2(-0.07138, 0.97186), float2(-0.52309, -0.38509),
    float2(0.24149, 0.42894), float2(-0.37329, -0.89305), float2(-0.16129, -0.51385),
    float2(-0.61816, 0.24169), float2(0.81565, -0.15399), float2(0.25241, -0.62148),
    float2(0.61229, 0.55958), float2(-0.29378, -0.30631), float2(0.37842, -0.00757),
    float2(0.64877, -0.05782), float2(-0.15809, -0.38120), float2(0.07554, -0.82393),
    float2(0.49622, -0.13949), float2(0.02559, -0.47980), float2(-0.18667, -0.55948),
    float2(0.73077, 0.37569), float2(0.04256, -0.63433), float2(0.38923, 0.82636),
    float2(-0.36112, 0.58298), float2(-0.81854, 0.27965), float2(-0.08025, -0.12711),
    float2(-0.15703, -0.94294), float2(0.29128, -0.40056), float2(0.92072, 0.02172),
    float2(-0.36424, 0.31068), float2(0.41633, 0.90347), float2(0.73291, -0.46016)
};

static const float3 kSsaoKernelFramePass[16] = {
    float3(-0.01172, 0.06711, 0.07320),
    float3(0.04149, 0.09383, 0.01381),
    float3(0.10041, 0.01210, 0.05275),
    float3(-0.10302, 0.06221, 0.05335),
    float3(-0.03715, -0.11921, 0.09393),
    float3(-0.09447, 0.07469, 0.14422),
    float3(-0.12932, -0.17313, 0.06807),
    float3(-0.14961, -0.00993, 0.22726),
    float3(0.20617, 0.15944, 0.19416),
    float3(0.17788, 0.30377, 0.15533),
    float3(-0.28918, 0.14867, 0.31333),
    float3(-0.15809, -0.48790, 0.11400),
    float3(-0.09904, 0.42183, 0.42401),
    float3(0.49140, 0.36808, 0.32385),
    float3(-0.46483, 0.60473, 0.20213),
    float3(0.59090, -0.36659, 0.55710)
};
float SsaoFramePass(float2 uv, float3 viewPos, float3 viewNrm, float2 noiseScale) {
    float3 rv = gNoise.Sample(gPointWrap, uv * noiseScale).xyz * 2.0 - 1.0;
    float3 t = normalize(rv - viewNrm * dot(rv, viewNrm));
    float3x3 tbn = float3x3(t, cross(viewNrm, t), viewNrm);
    float occ = 0.0;
    [unroll]
    for (int i = 0; i < 16; ++i) {
        float3 sp = viewPos + mul(kSsaoKernelFramePass[i], tbn) * 1.0;
        float4 pp = mul(gProj, float4(sp, 1.0));
        float2 suv = pp.xy / pp.w * float2(0.5, -0.5) + 0.5;
        float d = gLinearDepth.SampleLevel(gPointClamp, suv, 0);
        occ += (d <= sp.z - 0.025 ? 1.0 : 0.0) * smoothstep(0.0, 1.0, 0.5 / abs(viewPos.z - d));
    }
    return 1.0 - occ / 16.0;
}

float3 KarisBucketPassFast(float3 c) { return c / (1.0 + dot(c, float3(0.2126, 0.7152, 0.0722))); }
float3 DownBucketPassFast(Texture2D src, SamplerState s, float2 uv, float2 texel) {
    float3 a = src.Sample(s, uv + texel * float2(-2, -2)).rgb, b = src.Sample(s, uv + texel * float2(0, -2)).rgb, c = src.Sample(s, uv + texel * float2(2, -2)).rgb;
    float3 d = src.Sample(s, uv + texel * float2(-1, -1)).rgb, e = src.Sample(s, uv + texel * float2(1, -1)).rgb;
    float3 f = src.Sample(s, uv + texel * float2(-2, 0)).rgb, g = src.Sample(s, uv).rgb, h = src.Sample(s, uv + texel * float2(2, 0)).rgb;
    float3 i = src.Sample(s, uv + texel * float2(-1, 1)).rgb, j = src.Sample(s, uv + texel * float2(1, 1)).rgb;
    float3 k = src.Sample(s, uv + texel * float2(-2, 2)).rgb, l = src.Sample(s, uv + texel * float2(0, 2)).rgb, m = src.Sample(s, uv + texel * float2(2, 2)).rgb;
    float3 g0 = KarisBucketPassFast((a + b + f + g) * 0.25), g1 = KarisBucketPassFast((b + c + g + h) * 0.25), g2 = KarisBucketPassFast((f + g + k + l) * 0.25), g3 = KarisBucketPassFast((g + h + l + m) * 0.25), g4 = KarisBucketPassFast((d + e + i + j) * 0.25);
    return g0 * 0.125 + g1 * 0.125 + g2 * 0.125 + g3 * 0.125 + g4 * 0.5;
}
float3 UpBucketPassFast(Texture2D src, SamplerState s, float2 uv, float2 texel, float radius) {
    float4 o = texel.xyxy * float4(1, 1, -1, 0) * radius;
    float3 sum = src.Sample(s, uv - o.xy).rgb + 2 * src.Sample(s, uv - o.wy).rgb + src.Sample(s, uv + o.zy).rgb;
    sum += 2 * src.Sample(s, uv - o.xw).rgb + 4 * src.Sample(s, uv).rgb + 2 * src.Sample(s, uv + o.xw).rgb;
    sum += src.Sample(s, uv - o.zy).rgb + 2 * src.Sample(s, uv + o.wy).rgb + src.Sample(s, uv + o.xy).rgb;
    return sum * 0.0625;
}

float3 KarisHandlePass(float3 c) { return c / (1.0 + dot(c, float3(0.2126, 0.7152, 0.0722))); }
float3 DownHandlePass(Texture2D src, SamplerState s, float2 uv, float2 texel) {
    float3 a = src.Sample(s, uv + texel * float2(-2, -2)).rgb, b = src.Sample(s, uv + texel * float2(0, -2)).rgb, c = src.Sample(s, uv + texel * float2(2, -2)).rgb;
    float3 d = src.Sample(s, uv + texel * float2(-1, -1)).rgb, e = src.Sample(s, uv + texel * float2(1, -1)).rgb;
    float3 f = src.Sample(s, uv + texel * float2(-2, 0)).rgb, g = src.Sample(s, uv).rgb, h = src.Sample(s, uv + texel * float2(2, 0)).rgb;
    float3 i = src.Sample(s, uv + texel * float2(-1, 1)).rgb, j = src.Sample(s, uv + texel * float2(1, 1)).rgb;
    float3 k = src.Sample(s, uv + texel * float2(-2, 2)).rgb, l = src.Sample(s, uv + texel * float2(0, 2)).rgb, m = src.Sample(s, uv + texel * float2(2, 2)).rgb;
    float3 g0 = KarisHandlePass((a + b + f + g) * 0.25), g1 = KarisHandlePass((b + c + g + h) * 0.25), g2 = KarisHandlePass((f + g + k + l) * 0.25), g3 = KarisHandlePass((g + h + l + m) * 0.25), g4 = KarisHandlePass((d + e + i + j) * 0.25);
    return g0 * 0.125 + g1 * 0.125 + g2 * 0.125 + g3 * 0.125 + g4 * 0.5;
}
float3 UpHandlePass(Texture2D src, SamplerState s, float2 uv, float2 texel, float radius) {
    float4 o = texel.xyxy * float4(1, 1, -1, 0) * radius;
    float3 sum = src.Sample(s, uv - o.xy).rgb + 2 * src.Sample(s, uv - o.wy).rgb + src.Sample(s, uv + o.zy).rgb;
    sum += 2 * src.Sample(s, uv - o.xw).rgb + 4 * src.Sample(s, uv).rgb + 2 * src.Sample(s, uv + o.xw).rgb;
    sum += src.Sample(s, uv - o.zy).rgb + 2 * src.Sample(s, uv + o.wy).rgb + src.Sample(s, uv + o.xy).rgb;
    return sum * (1.0 / 16.0) * 1.02;
}

static const float3 kSsaoKernelIslandPass[32] = {
    float3(-0.01002, 0.03968, 0.09124),
    float3(-0.00431, -0.00667, 0.10057),
    float3(0.05369, -0.06348, 0.06166),
    float3(-0.04859, 0.06237, 0.07343),
    float3(-0.08381, -0.01151, 0.07651),
    float3(-0.10427, 0.06086, 0.01737),
    float3(-0.06729, -0.10716, 0.03630),
    float3(0.04727, -0.10367, 0.08652),
    float3(-0.03908, 0.05630, 0.14042),
    float3(-0.11680, -0.06292, 0.10820),
    float3(0.09898, 0.12480, 0.09965),
    float3(0.15298, -0.03776, 0.13323),
    float3(0.00975, -0.21016, 0.08408),
    float3(-0.22416, 0.03927, 0.09990),
    float3(-0.01094, -0.06812, 0.26338),
    float3(0.25484, -0.07629, 0.13377),
    float3(-0.24248, 0.06745, 0.20562),
    float3(0.22368, -0.24731, 0.11885),
    float3(-0.07350, 0.26209, 0.27194),
    float3(-0.27578, -0.19981, 0.24114),
    float3(0.26698, -0.26602, 0.24872),
    float3(-0.20828, -0.43122, 0.09178),
    float3(-0.37011, -0.36014, 0.09674),
    float3(-0.32522, 0.44725, 0.11557),
    float3(0.54945, 0.12902, 0.22136),
    float3(-0.06535, -0.47958, 0.43284),
    float3(-0.22572, -0.57972, 0.30791),
    float3(-0.65683, -0.31401, 0.13654),
    float3(-0.57579, -0.24587, 0.48024),
    float3(0.63094, 0.20651, 0.51328),
    float3(-0.66863, -0.42851, 0.40400),
    float3(-0.09408, 0.03654, 0.93922)
};
float SsaoIslandPass(float2 uv, float3 viewPos, float3 viewNrm, float2 noiseScale) {
    float3 rv = gNoise.Sample(gPointWrap, uv * noiseScale).xyz * 2.0 - 1.0;
    float3 t = normalize(rv - viewNrm * dot(rv, viewNrm));
    float3x3 tbn = float3x3(t, cross(viewNrm, t), viewNrm);
    float occ = 0.0;
    [unroll]
    for (int i = 0; i < 32; ++i) {
        float3 sp = viewPos + mul(kSsaoKernelIslandPass[i], tbn) * 1.0;
        float4 pp = mul(gProj, float4(sp, 1.0));
        float2 suv = pp.xy / pp.w * float2(0.5, -0.5) + 0.5;
        float d = gLinearDepth.SampleLevel(gPointClamp, suv, 0);
        occ += (d <= sp.z - 0.025 ? 1.0 : 0.0) * smoothstep(0.0, 1.0, 0.5 / abs(viewPos.z - d));
    }
    return 1.0 - occ / 32.0;
}

static const float3 kSsaoKernelContactPass[16] = {
    float3(-0.02762, 0.09296, 0.02440),
    float3(0.02448, -0.09717, 0.02598),
    float3(-0.07213, 0.07764, 0.04218),
    float3(-0.08538, -0.03146, 0.09513),
    float3(0.01275, -0.13573, 0.07635),
    float3(-0.14192, -0.06408, 0.10515),
    float3(-0.11309, -0.18879, 0.05386),
    float3(0.08933, 0.25621, 0.02245),
    float3(-0.25857, 0.18885, 0.05573),
    float3(-0.25738, -0.28154, 0.05033),
    float3(-0.35447, -0.21394, 0.18025),
    float3(0.24208, 0.01437, 0.46607),
    float3(-0.35805, -0.40238, 0.27827),
    float3(0.46012, 0.24084, 0.46057),
    float3(-0.55538, 0.49398, 0.26487),
    float3(0.49393, 0.37677, 0.63874)
};
float SsaoContactPass(float2 uv, float3 viewPos, float3 viewNrm, float2 noiseScale) {
    float3 rv = gNoise.Sample(gPointWrap, uv * noiseScale).xyz * 2.0 - 1.0;
    float3 t = normalize(rv - viewNrm * dot(rv, viewNrm));
    float3x3 tbn = float3x3(t, cross(viewNrm, t), viewNrm);
    float occ = 0.0;
    [unroll]
    for (int i = 0; i < 16; ++i) {
        float3 sp = viewPos + mul(kSsaoKernelContactPass[i], tbn) * 0.75;
        float4 pp = mul(gProj, float4(sp, 1.0));
        float2 suv = pp.xy / pp.w * float2(0.5, -0.5) + 0.5;
        float d = gLinearDepth.SampleLevel(gPointClamp, suv, 0);
        occ += (d <= sp.z - 0.02 ? 1.0 : 0.0) * smoothstep(0.0, 1.0, 0.75 / abs(viewPos.z - d));
    }
    return 1.0 - occ / 16.0;
}

static const float2 kPoisson0FF6[64] = {
    float2(0.48850, -0.63034), float2(-0.19838, -0.93790), float2(-0.22774, -0.37234),
    float2(-0.49319, 0.32954), float2(0.46422, -0.44842), float2(-0.48196, 0.13463),
    float2(0.27117, 0.92514), float2(-0.87139, 0.38937), float2(-0.45187, 0.88932),
    float2(0.05998, 0.49833), float2(-0.24507, 0.15989), float2(-0.26767, 0.02637),
    float2(0.16145, -0.28959), float2(-0.05430, 0.25504), float2(-0.45069, -0.30115),
    float2(-0.36925, 0.58389), float2(-0.26465, 0.16721), float2(-0.25019, -0.54601),
    float2(-0.04135, 0.34983), float2(-0.59021, 0.80196), float2(0.53204, -0.50778),
    float2(-0.46128, -0.61834), float2(0.06627, -0.07670), float2(0.09699, 0.89119),
    float2(-0.81830, -0.16293), float2(-0.21075, 0.43470), float2(0.42167, -0.60402),
    float2(0.55517, 0.43242), float2(-0.16050, 0.15785), float2(0.82136, 0.12245),
    float2(-0.84530, -0.52421), float2(-0.32985, 0.18881), float2(-0.69110, -0.47087),
    float2(-0.04770, -0.19097), float2(0.07687, 0.44642), float2(0.61029, 0.35470),
    float2(0.13438, -0.47515), float2(0.07886, -0.91487), float2(-0.97232, 0.05070),
    float2(0.80721, 0.13190), float2(-0.31758, 0.03606), float2(0.10292, 0.89625),
    float2(-0.30470, 0.73787), float2(-0.44002, -0.70594), float2(0.07777, -0.70832),
    float2(0.05503, -0.46396), float2(0.94735, -0.22713), float2(0.16399, 0.46947),
    float2(-0.74103, -0.60359), float2(-0.22262, -0.04661), float2(-0.02304, -0.95643),
    float2(0.17369, -0.69627), float2(-0.34531, 0.10682), float2(0.11172, -0.08197),
    float2(-0.78091, -0.40993), float2(-0.52795, 0.54542), float2(-0.61330, 0.00241),
    float2(0.03638, 0.63302), float2(-0.26382, -0.08525), float2(-0.49872, -0.73436),
    float2(-0.35359, 0.19893), float2(-0.12739, 0.69787), float2(-0.58127, -0.17980),
    float2(0.48961, -0.23661)
};

static const float2 kPoissonDD6E[64] = {
    float2(-0.54416, 0.37363), float2(0.13676, 0.94194), float2(-0.15435, -0.02400),
    float2(-0.49576, -0.33075), float2(-0.33731, 0.58990), float2(-0.89012, 0.42100),
    float2(-0.17377, 0.37575), float2(-0.02607, 0.79718), float2(0.16255, -0.39785),
    float2(-0.41530, -0.90844), float2(0.27277, 0.14654), float2(-0.61242, -0.29810),
    float2(0.43379, 0.37857), float2(0.28353, 0.53866), float2(0.33449, -0.47460),
    float2(0.49981, 0.29056), float2(0.31421, 0.75092), float2(-0.68982, -0.42973),
    float2(0.41906, -0.62284), float2(-0.28955, -0.35111), float2(0.16865, -0.83022),
    float2(-0.60085, 0.64381), float2(0.20467, -0.52846), float2(0.18281, -0.29324),
    float2(0.73575, -0.40820), float2(0.41942, 0.86066), float2(-0.01981, 0.86807),
    float2(0.07381, -0.83683), float2(-0.20226, -0.25330), float2(-0.69103, -0.16763),
    float2(0.47409, 0.37287), float2(0.99400, 0.04191), float2(-0.37934, -0.05746),
    float2(0.52593, -0.58731), float2(0.86004, -0.07692), float2(-0.23015, 0.76753),
    float2(0.43444, 0.40443), float2(0.68499, -0.33956), float2(0.41443, -0.79274),
    float2(-0.74921, -0.20236), float2(-0.64041, 0.33308), float2(-0.75167, 0.61444),
    float2(0.33188, 0.13108), float2(-0.46535, 0.33023), float2(-0.53899, 0.82510),
    float2(-0.41717, -0.22821), float2(0.09121, 0.82841), float2(-0.01974, 0.79859),
    float2(0.21329, 0.28937), float2(0.14212, 0.57146), float2(-0.25865, 0.53079),
    float2(0.00928, -0.75876), float2(-0.61037, -0.71060), float2(-0.95991, -0.06139),
    float2(0.05007, 0.70610), float2(0.26616, 0.08739), float2(0.60262, 0.58041),
    float2(0.34621, 0.49769), float2(0.48171, -0.66294), float2(-0.36532, 0.34298),
    float2(0.04446, -0.20859), float2(0.64821, -0.27866), float2(0.20838, 0.20590),
    float2(0.33341, -0.30375)
};

