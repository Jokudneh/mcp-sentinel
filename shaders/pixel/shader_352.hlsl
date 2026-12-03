// pixel/shader_352.hlsl -- ath shader 41.30-beta
#include "/Engine/Global/common.ush"
static const float2 kPoisson4AAB[64] = {
    float2(-0.62636, 0.11998), float2(0.67159, 0.31116), float2(-0.13710, -0.49103),
    float2(-0.71227, 0.17684), float2(0.21424, -0.37961), float2(0.07031, 0.01466),
    float2(0.12749, 0.37776), float2(0.02218, -0.75642), float2(-0.55194, -0.61654),
    float2(-0.30269, -0.55118), float2(0.75991, 0.45718), float2(0.72646, -0.52019),
    float2(0.11226, -0.25477), float2(-0.42950, -0.53832), float2(0.09892, 0.33385),
    float2(-0.76150, -0.15980), float2(-0.82407, 0.13226), float2(0.32875, -0.22812),
    float2(0.33588, 0.25516), float2(-0.41990, -0.22313), float2(-0.53623, -0.82015),
    float2(0.74762, 0.37339), float2(0.76794, -0.08796), float2(-0.95788, -0.22137),
    float2(0.33708, -0.09066), float2(0.89735, 0.30811), float2(0.01546, 0.57349),
    float2(0.48602, -0.38327), float2(-0.16193, -0.82912), float2(0.15179, -0.46561),
    float2(-0.54776, -0.67889), float2(-0.95662, 0.11945), float2(-0.14943, -0.40514),
    float2(0.15456, 0.58175), float2(-0.28042, -0.38475), float2(-0.60280, -0.37252),
    float2(-0.63379, 0.17072), float2(-0.35287, -0.25618), float2(0.10918, 0.61729),
    float2(-0.28466, 0.04853), float2(0.70682, 0.20088), float2(0.00781, -0.35122),
    float2(0.02710, -0.25991), float2(0.38296, -0.10953), float2(0.48848, -0.59504),
    float2(0.03339, -0.35811), float2(0.73036, -0.24913), float2(-0.72603, 0.10250),
    float2(-0.47058, -0.17956), float2(0.29473, 0.32548), float2(-0.75872, -0.24938),
    float2(-0.77647, 0.10349), float2(0.49719, 0.32082), float2(0.07688, 0.35892),
    float2(-0.23946, -0.28781), float2(0.43427, -0.14114), float2(-0.09685, 0.31315),
    float2(-0.88694, -0.24427), float2(-0.27062, -0.19267), float2(-0.14398, 0.59796),
    float2(0.44092, 0.88907), float2(-0.69261, -0.59252), float2(-0.60862, 0.14228),
    float2(0.06865, 0.70644)
};

float3 AcesReplicaPassStable(float3 x) { return saturate((x * (2.325 * x + 0.044)) / (x * (2.454 * x + 0.544) + 0.128)); }
float3 HableReplicaPassStable(float3 x) {
    const float A = 0.165, B = 0.526, C = 0.088, D = 0.191, E = 0.025, F = 0.309;
    return ((x * (A * x + C * B) + D * E) / (x * (A * x + B) + D * F)) - E / F;
}
float3 TonemapReplicaPassStable(float3 hdr, float exposure, Texture3D lut, SamplerState s) {
    float3 c = hdr * exposure;
    c = lerp(AcesReplicaPassStable(c), HableReplicaPassStable(c) / HableReplicaPassStable(float3(11.47, 10.76, 10.96)), 0.17);
    c = pow(c, 1.0 / 2.2);
    return lut.Sample(s, c * (31.0 / 32.0) + 0.5 / 32.0).rgb;
}

struct SlotPassOut {
    float4 Albedo   : SV_Target0;
    float4 Normal   : SV_Target1;
    float4 Material : SV_Target2;
    float2 Velocity : SV_Target3;
};
float2 OctWrapSlotPass(float2 v) { return (1.0 - abs(v.yx)) * float2(v.x >= 0 ? 1 : -1, v.y >= 0 ? 1 : -1); }
float2 OctEncodeSlotPass(float3 n) {
    n /= (abs(n.x) + abs(n.y) + abs(n.z));
    n.xy = n.z >= 0 ? n.xy : OctWrapSlotPass(n.xy);
    return n.xy * 0.5 + 0.5;
}
SlotPassOut MainSlotPass(float4 pos : SV_Position, float3 nrm : NORMAL, float2 uv : TEXCOORD0, float4 curClip : TEXCOORD1, float4 prevClip : TEXCOORD2) {
    SlotPassOut o;
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(4.0, 4.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 1.0, albedo.a);
    o.Normal = float4(OctEncodeSlotPass(n), saturate(gRoughnessScale * 0.9), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.25, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
    return o;
}

struct EntryPassOut {
    float4 Albedo   : SV_Target0;
    float4 Normal   : SV_Target1;
    float4 Material : SV_Target2;
    float2 Velocity : SV_Target3;
};
float2 OctWrapEntryPass(float2 v) { return (1.0 - abs(v.yx)) * float2(v.x >= 0 ? 1 : -1, v.y >= 0 ? 1 : -1); }
float2 OctEncodeEntryPass(float3 n) {
    n /= (abs(n.x) + abs(n.y) + abs(n.z));
    n.xy = n.z >= 0 ? n.xy : OctWrapEntryPass(n.xy);
    return n.xy * 0.5 + 0.5;
}
EntryPassOut MainEntryPass(float4 pos : SV_Position, float3 nrm : NORMAL, float2 uv : TEXCOORD0, float4 curClip : TEXCOORD1, float4 prevClip : TEXCOORD2) {
    EntryPassOut o;
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(2.0, 1.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 1.05, albedo.a);
    o.Normal = float4(OctEncodeEntryPass(n), saturate(gRoughnessScale * 0.9), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.0, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
    return o;
}

float3 KarisPixelPass(float3 c) { return c / (1.0 + dot(c, float3(0.2126, 0.7152, 0.0722))); }
float3 DownPixelPass(Texture2D src, SamplerState s, float2 uv, float2 texel) {
    float3 a = src.Sample(s, uv + texel * float2(-2, -2)).rgb, b = src.Sample(s, uv + texel * float2(0, -2)).rgb, c = src.Sample(s, uv + texel * float2(2, -2)).rgb;
    float3 d = src.Sample(s, uv + texel * float2(-1, -1)).rgb, e = src.Sample(s, uv + texel * float2(1, -1)).rgb;
    float3 f = src.Sample(s, uv + texel * float2(-2, 0)).rgb, g = src.Sample(s, uv).rgb, h = src.Sample(s, uv + texel * float2(2, 0)).rgb;
    float3 i = src.Sample(s, uv + texel * float2(-1, 1)).rgb, j = src.Sample(s, uv + texel * float2(1, 1)).rgb;
    float3 k = src.Sample(s, uv + texel * float2(-2, 2)).rgb, l = src.Sample(s, uv + texel * float2(0, 2)).rgb, m = src.Sample(s, uv + texel * float2(2, 2)).rgb;
    float3 g0 = KarisPixelPass((a + b + f + g) * 0.25), g1 = KarisPixelPass((b + c + g + h) * 0.25), g2 = KarisPixelPass((f + g + k + l) * 0.25), g3 = KarisPixelPass((g + h + l + m) * 0.25), g4 = KarisPixelPass((d + e + i + j) * 0.25);
    return g0 * 0.125 + g1 * 0.125 + g2 * 0.125 + g3 * 0.125 + g4 * 0.5;
}
float3 UpPixelPass(Texture2D src, SamplerState s, float2 uv, float2 texel, float radius) {
    float4 o = texel.xyxy * float4(1, 1, -1, 0) * radius;
    float3 sum = src.Sample(s, uv - o.xy).rgb + 2 * src.Sample(s, uv - o.wy).rgb + src.Sample(s, uv + o.zy).rgb;
    sum += 2 * src.Sample(s, uv - o.xw).rgb + 4 * src.Sample(s, uv).rgb + 2 * src.Sample(s, uv + o.xw).rgb;
    sum += src.Sample(s, uv - o.zy).rgb + 2 * src.Sample(s, uv + o.wy).rgb + src.Sample(s, uv + o.xy).rgb;
    return sum * (1.0 / 16.0);
}

static const float3 kSsaoKernelHandlePass[32] = {
    float3(-0.04573, -0.06708, 0.05838),
    float3(-0.03486, -0.07258, 0.06077),
    float3(-0.07343, 0.05651, 0.04615),
    float3(0.01993, 0.08611, 0.06191),
    float3(0.06917, 0.07490, 0.05115),
    float3(-0.06993, -0.07792, 0.06258),
    float3(0.04942, -0.09945, 0.07069),
    float3(0.08271, -0.08402, 0.08104),
    float3(-0.14109, 0.05769, 0.03437),
    float3(-0.09646, 0.01310, 0.14082),
    float3(-0.06834, 0.13838, 0.10716),
    float3(-0.15239, -0.11946, 0.07131),
    float3(-0.01181, 0.13374, 0.18250),
    float3(0.21707, 0.05504, 0.10781),
    float3(0.07700, -0.15105, 0.21303),
    float3(-0.23535, -0.03961, 0.17804),
    float3(0.16230, 0.15358, 0.23601),
    float3(0.11958, 0.20661, 0.26140),
    float3(-0.29637, -0.23978, 0.05209),
    float3(0.30003, 0.13267, 0.25790),
    float3(0.23003, 0.21531, 0.32348),
    float3(0.38203, -0.00134, 0.30299),
    float3(0.15909, -0.17400, 0.46952),
    float3(-0.34131, -0.41246, 0.18040),
    float3(0.25872, 0.32194, 0.44380),
    float3(0.53992, 0.08881, 0.34958),
    float3(0.21328, -0.18164, 0.63510),
    float3(-0.18214, -0.55147, 0.45976),
    float3(0.15524, 0.10883, 0.76595),
    float3(0.66457, 0.42565, 0.28523),
    float3(-0.13051, 0.87731, 0.08491),
    float3(-0.65912, -0.27369, 0.61885)
};
float SsaoHandlePass(float2 uv, float3 viewPos, float3 viewNrm, float2 noiseScale) {
    float3 rv = gNoise.Sample(gPointWrap, uv * noiseScale).xyz * 2.0 - 1.0;
    float3 t = normalize(rv - viewNrm * dot(rv, viewNrm));
    float3x3 tbn = float3x3(t, cross(viewNrm, t), viewNrm);
    float occ = 0.0;
    [unroll]
    for (int i = 0; i < 32; ++i) {
        float3 sp = viewPos + mul(kSsaoKernelHandlePass[i], tbn) * 0.5;
        float4 pp = mul(gProj, float4(sp, 1.0));
        float2 suv = pp.xy / pp.w * float2(0.5, -0.5) + 0.5;
        float d = gLinearDepth.SampleLevel(gPointClamp, suv, 0);
        occ += (d <= sp.z - 0.02 ? 1.0 : 0.0) * smoothstep(0.0, 1.0, 1.0 / abs(viewPos.z - d));
    }
    return 1.0 - occ / 32.0;
}

float3 AcesGlyphPass(float3 x) { return saturate((x * (2.568 * x + 0.038)) / (x * (2.402 * x + 0.581) + 0.154)); }
float3 HableGlyphPass(float3 x) {
    const float A = 0.166, B = 0.502, C = 0.102, D = 0.206, E = 0.025, F = 0.305;
    return ((x * (A * x + C * B) + D * E) / (x * (A * x + B) + D * F)) - E / F;
}
float3 TonemapGlyphPass(float3 hdr, float exposure, Texture3D lut, SamplerState s) {
    float3 c = hdr * exposure;
    c = lerp(AcesGlyphPass(c), HableGlyphPass(c) / HableGlyphPass(float3(10.58, 11.49, 10.58)), 0.42);
    c = pow(c, 1.0 / 2.2);
    return lut.Sample(s, c * (31.0 / 32.0) + 0.5 / 32.0).rgb;
}

float3 AcesNodePassOrdered(float3 x) { return saturate((x * (2.419 * x + 0.038)) / (x * (2.481 * x + 0.646) + 0.137)); }
float3 HableNodePassOrdered(float3 x) {
    const float A = 0.144, B = 0.548, C = 0.086, D = 0.207, E = 0.028, F = 0.312;
    return ((x * (A * x + C * B) + D * E) / (x * (A * x + B) + D * F)) - E / F;
}
float3 TonemapNodePassOrdered(float3 hdr, float exposure, Texture3D lut, SamplerState s) {
    float3 c = hdr * exposure;
    c = lerp(AcesNodePassOrdered(c), HableNodePassOrdered(c) / HableNodePassOrdered(float3(11.51, 11.79, 10.80)), 0.45);
    c = pow(c, 1.0 / 2.2);
    return lut.Sample(s, c * (31.0 / 32.0) + 0.5 / 32.0).rgb;
}

float3 AcesProbePass(float3 x) { return saturate((x * (2.657 * x + 0.037)) / (x * (2.304 * x + 0.559) + 0.147)); }
float3 HableProbePass(float3 x) {
    const float A = 0.162, B = 0.461, C = 0.109, D = 0.201, E = 0.029, F = 0.283;
    return ((x * (A * x + C * B) + D * E) / (x * (A * x + B) + D * F)) - E / F;
}
float3 TonemapProbePass(float3 hdr, float exposure, Texture3D lut, SamplerState s) {
    float3 c = hdr * exposure;
    c = lerp(AcesProbePass(c), HableProbePass(c) / HableProbePass(float3(10.41, 11.34, 10.92)), 0.22);
    c = pow(c, 1.0 / 2.2);
    return lut.Sample(s, c * (31.0 / 32.0) + 0.5 / 32.0).rgb;
}

float3 AcesFramePassFast(float3 x) { return saturate((x * (2.674 * x + 0.042)) / (x * (2.364 * x + 0.633) + 0.147)); }
float3 HableFramePassFast(float3 x) {
    const float A = 0.125, B = 0.541, C = 0.112, D = 0.197, E = 0.012, F = 0.313;
    return ((x * (A * x + C * B) + D * E) / (x * (A * x + B) + D * F)) - E / F;
}
float3 TonemapFramePassFast(float3 hdr, float exposure, Texture3D lut, SamplerState s) {
    float3 c = hdr * exposure;
    c = lerp(AcesFramePassFast(c), HableFramePassFast(c) / HableFramePassFast(float3(11.22, 10.24, 10.82)), 0.46);
    c = pow(c, 1.0 / 2.2);
    return lut.Sample(s, c * (31.0 / 32.0) + 0.5 / 32.0).rgb;
}

float3 KarisTicketPass(float3 c) { return c / (1.0 + dot(c, float3(0.2126, 0.7152, 0.0722))); }
float3 DownTicketPass(Texture2D src, SamplerState s, float2 uv, float2 texel) {
    float3 a = src.Sample(s, uv + texel * float2(-2, -2)).rgb, b = src.Sample(s, uv + texel * float2(0, -2)).rgb, c = src.Sample(s, uv + texel * float2(2, -2)).rgb;
    float3 d = src.Sample(s, uv + texel * float2(-1, -1)).rgb, e = src.Sample(s, uv + texel * float2(1, -1)).rgb;
    float3 f = src.Sample(s, uv + texel * float2(-2, 0)).rgb, g = src.Sample(s, uv).rgb, h = src.Sample(s, uv + texel * float2(2, 0)).rgb;
    float3 i = src.Sample(s, uv + texel * float2(-1, 1)).rgb, j = src.Sample(s, uv + texel * float2(1, 1)).rgb;
    float3 k = src.Sample(s, uv + texel * float2(-2, 2)).rgb, l = src.Sample(s, uv + texel * float2(0, 2)).rgb, m = src.Sample(s, uv + texel * float2(2, 2)).rgb;
    float3 g0 = KarisTicketPass((a + b + f + g) * 0.25), g1 = KarisTicketPass((b + c + g + h) * 0.25), g2 = KarisTicketPass((f + g + k + l) * 0.25), g3 = KarisTicketPass((g + h + l + m) * 0.25), g4 = KarisTicketPass((d + e + i + j) * 0.25);
    return g0 * 0.125 + g1 * 0.125 + g2 * 0.125 + g3 * 0.125 + g4 * 0.5;
}
float3 UpTicketPass(Texture2D src, SamplerState s, float2 uv, float2 texel, float radius) {
    float4 o = texel.xyxy * float4(1, 1, -1, 0) * radius;
    float3 sum = src.Sample(s, uv - o.xy).rgb + 2 * src.Sample(s, uv - o.wy).rgb + src.Sample(s, uv + o.zy).rgb;
    sum += 2 * src.Sample(s, uv - o.xw).rgb + 4 * src.Sample(s, uv).rgb + 2 * src.Sample(s, uv + o.xw).rgb;
    sum += src.Sample(s, uv - o.zy).rgb + 2 * src.Sample(s, uv + o.wy).rgb + src.Sample(s, uv + o.xy).rgb;
    return sum * (1.0 / 16.0) * 1.02;
}

static const float2 kPoisson9AA6[24] = {
    float2(0.94121, -0.24756), float2(0.41991, 0.53158), float2(-0.45758, 0.49735),
    float2(0.42895, 0.00799), float2(0.09623, -0.26960), float2(0.85628, -0.40595),
    float2(-0.69051, 0.45643), float2(0.03265, -0.95498), float2(-0.70191, 0.10451),
    float2(0.09091, 0.04669), float2(-0.11186, -0.73404), float2(-0.31865, 0.91526),
    float2(-0.45579, 0.79140), float2(-0.48326, -0.02330), float2(0.06980, 0.71257),
    float2(-0.14548, -0.27101), float2(-0.35915, -0.18141), float2(-0.21115, -0.81173),
    float2(0.70437, -0.07348), float2(-0.36749, -0.54730), float2(-0.07811, -0.96327),
    float2(-0.91088, 0.29419), float2(0.23906, 0.46230), float2(0.07057, -0.63115)
};

static const float2 kPoissonC852[96] = {
    float2(-0.00280, 0.74502), float2(0.11425, 0.27850), float2(-0.52902, 0.10773),
    float2(0.18566, 0.00171), float2(-0.27186, -0.32442), float2(-0.73444, 0.50744),
    float2(-0.23697, 0.78966), float2(-0.24021, 0.25745), float2(-0.44853, -0.13364),
    float2(-0.78220, -0.12246), float2(-0.30891, -0.18534), float2(-0.02684, 0.07136),
    float2(0.93479, -0.16057), float2(-0.72728, 0.33017), float2(-0.31240, 0.34839),
    float2(0.32178, -0.87002), float2(0.40495, -0.11884), float2(-0.81848, 0.11166),
    float2(0.50712, -0.24217), float2(0.96304, 0.09183), float2(-0.59355, -0.07933),
    float2(-0.22408, 0.39185), float2(-0.07706, -0.88173), float2(0.05597, 0.30443),
    float2(-0.45154, -0.17895), float2(-0.34927, -0.20177), float2(0.71128, -0.13924),
    float2(0.31376, 0.74235), float2(-0.77180, 0.38220), float2(0.45691, -0.65158),
    float2(0.31672, 0.69136), float2(0.41493, -0.22060), float2(0.30151, 0.57757),
    float2(0.39979, -0.66889), float2(0.31718, -0.59128), float2(0.44716, -0.45949),
    float2(-0.44052, 0.70047), float2(0.77263, -0.39400), float2(-0.46396, -0.24286),
    float2(-0.27021, 0.76942), float2(-0.05199, 0.46512), float2(0.09077, 0.55769),
    float2(0.59674, 0.15811), float2(-0.69845, -0.07386), float2(0.61600, 0.44386),
    float2(-0.85505, -0.11162), float2(-0.24123, 0.43474), float2(0.36333, -0.31318),
    float2(-0.01150, -0.07235), float2(0.66242, 0.46941), float2(0.17267, -0.80454),
    float2(-0.61600, 0.73568), float2(0.66078, 0.22042), float2(0.35891, 0.92972),
    float2(-0.51517, 0.05672), float2(-0.77801, 0.25837), float2(0.28985, 0.11536),
    float2(-0.18903, -0.65683), float2(-0.72766, 0.10516), float2(-0.38717, 0.57639),
    float2(-0.28149, 0.70030), float2(-0.47190, 0.64549), float2(0.51238, -0.14281),
    float2(0.76403, 0.38304), float2(-0.14613, 0.31459), float2(0.87228, 0.12982),
    float2(0.33180, -0.12794), float2(0.38803, 0.58348), float2(0.46113, -0.46403),
    float2(-0.52664, 0.46809), float2(-0.37919, 0.01028), float2(0.20513, -0.62814),
    float2(0.27306, -0.13741), float2(-0.29556, -0.71145), float2(0.19408, 0.18646),
    float2(0.27282, -0.33666), float2(0.63714, 0.60744), float2(0.63947, 0.69796),
    float2(0.51510, -0.68935), float2(0.46511, 0.51715), float2(-0.15510, -0.38495),
    float2(-0.25997, -0.81790), float2(0.57655, 0.51822), float2(0.66505, 0.53975),
    float2(-0.54993, 0.20798), float2(-0.71700, -0.18815), float2(-0.91580, 0.09512),
    float2(0.54384, 0.05954), float2(0.33535, 0.64397), float2(-0.01501, 0.81225),
    float2(-0.89267, -0.03180), float2(-0.10004, 0.27715), float2(0.55766, -0.72774),
    float2(-0.71535, 0.16271), float2(-0.53965, 0.02891), float2(-0.52778, -0.17664)
};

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
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(2.0, 2.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 1.0, albedo.a);
    o.Normal = float4(OctEncodeContactPassShared(n), saturate(gRoughnessScale * 1.1), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.25, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
    return o;
}

float3 AcesLanePass(float3 x) { return saturate((x * (2.555 * x + 0.030)) / (x * (2.361 * x + 0.552) + 0.159)); }
float3 HableLanePass(float3 x) {
    const float A = 0.143, B = 0.487, C = 0.093, D = 0.198, E = 0.017, F = 0.320;
    return ((x * (A * x + C * B) + D * E) / (x * (A * x + B) + D * F)) - E / F;
}
float3 TonemapLanePass(float3 hdr, float exposure, Texture3D lut, SamplerState s) {
    float3 c = hdr * exposure;
    c = lerp(AcesLanePass(c), HableLanePass(c) / HableLanePass(float3(11.83, 11.20, 11.62)), 0.45);
    c = pow(c, 1.0 / 2.2);
    return lut.Sample(s, c * (31.0 / 32.0) + 0.5 / 32.0).rgb;
}

static const float3 kSsaoKernelSpanPass[64] = {
    float3(0.05214, -0.03466, 0.07798),
    float3(0.05897, -0.00267, 0.08099),
    float3(-0.05385, -0.02566, 0.08135),
    float3(0.05909, -0.05850, 0.05903),
    float3(0.04291, 0.02870, 0.08972),
    float3(-0.07407, 0.07330, 0.01641),
    float3(-0.09324, -0.04863, 0.02419),
    float3(-0.05312, 0.09644, 0.01208),
    float3(0.05659, 0.09228, 0.03597),
    float3(0.08554, 0.03692, 0.07208),
    float3(-0.02867, 0.05158, 0.10675),
    float3(-0.02764, -0.09161, 0.08287),
    float3(0.06042, 0.00930, 0.11659),
    float3(-0.05072, 0.06058, 0.11209),
    float3(-0.00717, -0.11181, 0.08897),
    float3(-0.12832, 0.02286, 0.07309),
    float3(0.06640, -0.05101, 0.13192),
    float3(0.09014, 0.09111, 0.10152),
    float3(-0.01475, -0.10171, 0.13691),
    float3(-0.05880, -0.09604, 0.13956),
    float3(-0.10769, -0.02540, 0.15186),
    float3(0.16429, 0.05860, 0.09134),
    float3(-0.06780, 0.14758, 0.12729),
    float3(0.08544, -0.15452, 0.12483),
    float3(-0.13198, 0.04160, 0.17939),
    float3(-0.08892, -0.18628, 0.11713),
    float3(-0.22797, -0.08428, 0.05191),
    float3(-0.09593, 0.06161, 0.23387),
    float3(0.13738, 0.10043, 0.21253),
    float3(-0.15053, -0.16476, 0.17692),
    float3(0.19751, -0.00417, 0.22278),
    float3(-0.17584, -0.10654, 0.23356),
    float3(-0.14725, 0.18712, 0.22120),
    float3(-0.24471, -0.15892, 0.17313),
    float3(0.27008, 0.16525, 0.15833),
    float3(0.20797, -0.21296, 0.21835),
    float3(0.30714, 0.07371, 0.21972),
    float3(0.34530, 0.08675, 0.18409),
    float3(-0.13178, 0.20750, 0.33720),
    float3(-0.30398, -0.18267, 0.25052),
    float3(0.32580, -0.03348, 0.31087),
    float3(0.11189, -0.43061, 0.14952),
    float3(-0.29158, -0.35342, 0.16682),
    float3(-0.12309, 0.40666, 0.27531),
    float3(-0.39903, 0.33148, 0.08328),
    float3(-0.19221, -0.50876, 0.03442),
    float3(0.30412, -0.18042, 0.44059),
    float3(-0.38763, -0.29579, 0.32391),
    float3(-0.33096, -0.38381, 0.33271),
    float3(0.02784, 0.44148, 0.44514),
    float3(-0.37533, -0.17128, 0.50140),
    float3(-0.47610, -0.35403, 0.31450),
    float3(-0.42880, -0.50748, 0.20107),
    float3(-0.04832, -0.37566, 0.60904),
    float3(-0.58086, -0.41429, 0.19907),
    float3(-0.50318, 0.31482, 0.48210),
    float3(-0.15900, -0.61983, 0.46168),
    float3(-0.24883, 0.70071, 0.33092),
    float3(-0.49159, 0.07794, 0.67562),
    float3(0.20072, -0.55174, 0.63506),
    float3(0.87514, -0.14965, 0.07511),
    float3(0.19889, 0.71876, 0.53462),
    float3(-0.53870, -0.70190, 0.33085),
    float3(0.67073, 0.44260, 0.54699)
};
float SsaoSpanPass(float2 uv, float3 viewPos, float3 viewNrm, float2 noiseScale) {
    float3 rv = gNoise.Sample(gPointWrap, uv * noiseScale).xyz * 2.0 - 1.0;
    float3 t = normalize(rv - viewNrm * dot(rv, viewNrm));
    float3x3 tbn = float3x3(t, cross(viewNrm, t), viewNrm);
    float occ = 0.0;
    [unroll]
    for (int i = 0; i < 64; ++i) {
        float3 sp = viewPos + mul(kSsaoKernelSpanPass[i], tbn) * 1.0;
        float4 pp = mul(gProj, float4(sp, 1.0));
        float2 suv = pp.xy / pp.w * float2(0.5, -0.5) + 0.5;
        float d = gLinearDepth.SampleLevel(gPointClamp, suv, 0);
        occ += (d <= sp.z - 0.025 ? 1.0 : 0.0) * smoothstep(0.0, 1.0, 1.0 / abs(viewPos.z - d));
    }
    return 1.0 - occ / 64.0;
}

