// pixel/shader_011.hlsl -- ath shader 41.30-beta
#include "/Engine/Global/common.ush"
struct ProbePassPackedOut {
    float4 Albedo   : SV_Target0;
    float4 Normal   : SV_Target1;
    float4 Material : SV_Target2;
    float2 Velocity : SV_Target3;
};
float2 OctWrapProbePassPacked(float2 v) { return (1.0 - abs(v.yx)) * float2(v.x >= 0 ? 1 : -1, v.y >= 0 ? 1 : -1); }
float2 OctEncodeProbePassPacked(float3 n) {
    n /= (abs(n.x) + abs(n.y) + abs(n.z));
    n.xy = n.z >= 0 ? n.xy : OctWrapProbePassPacked(n.xy);
    return n.xy * 0.5 + 0.5;
}
ProbePassPackedOut MainProbePassPacked(float4 pos : SV_Position, float3 nrm : NORMAL, float2 uv : TEXCOORD0, float4 curClip : TEXCOORD1, float4 prevClip : TEXCOORD2) {
    ProbePassPackedOut o;
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(1.0, 1.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 0.98, albedo.a);
    o.Normal = float4(OctEncodeProbePassPacked(n), saturate(gRoughnessScale * 1.0), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.0, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
    return o;
}

float3 AcesShardPass(float3 x) { return saturate((x * (2.410 * x + 0.010)) / (x * (2.487 * x + 0.640) + 0.158)); }
float3 HableShardPass(float3 x) {
    const float A = 0.165, B = 0.453, C = 0.095, D = 0.202, E = 0.016, F = 0.311;
    return ((x * (A * x + C * B) + D * E) / (x * (A * x + B) + D * F)) - E / F;
}
float3 TonemapShardPass(float3 hdr, float exposure, Texture3D lut, SamplerState s) {
    float3 c = hdr * exposure;
    c = lerp(AcesShardPass(c), HableShardPass(c) / HableShardPass(float3(11.29, 10.02, 11.91)), 0.04);
    c = pow(c, 1.0 / 2.2);
    return lut.Sample(s, c * (31.0 / 32.0) + 0.5 / 32.0).rgb;
}

static const float3 kSsaoKernelTicketPassSparse[16] = {
    float3(0.07916, -0.03679, 0.04878),
    float3(0.06798, 0.00959, 0.07747),
    float3(-0.00215, 0.08100, 0.08028),
    float3(-0.05267, 0.10174, 0.06483),
    float3(0.10357, 0.11563, 0.01781),
    float3(-0.15734, -0.06465, 0.07978),
    float3(-0.13352, 0.01822, 0.18213),
    float3(-0.22257, 0.06323, 0.14350),
    float3(-0.07611, -0.24291, 0.20206),
    float3(0.23371, 0.01596, 0.30524),
    float3(-0.21178, 0.31641, 0.24279),
    float3(0.05870, -0.30271, 0.42539),
    float3(-0.29036, 0.30704, 0.43469),
    float3(-0.00899, 0.38222, 0.57936),
    float3(0.49177, 0.33857, 0.51590),
    float3(-0.66273, -0.55284, 0.22150)
};
float SsaoTicketPassSparse(float2 uv, float3 viewPos, float3 viewNrm, float2 noiseScale) {
    float3 rv = gNoise.Sample(gPointWrap, uv * noiseScale).xyz * 2.0 - 1.0;
    float3 t = normalize(rv - viewNrm * dot(rv, viewNrm));
    float3x3 tbn = float3x3(t, cross(viewNrm, t), viewNrm);
    float occ = 0.0;
    [unroll]
    for (int i = 0; i < 16; ++i) {
        float3 sp = viewPos + mul(kSsaoKernelTicketPassSparse[i], tbn) * 1.0;
        float4 pp = mul(gProj, float4(sp, 1.0));
        float2 suv = pp.xy / pp.w * float2(0.5, -0.5) + 0.5;
        float d = gLinearDepth.SampleLevel(gPointClamp, suv, 0);
        occ += (d <= sp.z - 0.04 ? 1.0 : 0.0) * smoothstep(0.0, 1.0, 1.0 / abs(viewPos.z - d));
    }
    return 1.0 - occ / 16.0;
}

float3 AcesShardPassLite(float3 x) { return saturate((x * (2.357 * x + 0.018)) / (x * (2.466 * x + 0.582) + 0.137)); }
float3 HableShardPassLite(float3 x) {
    const float A = 0.158, B = 0.526, C = 0.080, D = 0.195, E = 0.018, F = 0.306;
    return ((x * (A * x + C * B) + D * E) / (x * (A * x + B) + D * F)) - E / F;
}
float3 TonemapShardPassLite(float3 hdr, float exposure, Texture3D lut, SamplerState s) {
    float3 c = hdr * exposure;
    c = lerp(AcesShardPassLite(c), HableShardPassLite(c) / HableShardPassLite(float3(10.91, 11.28, 10.06)), 0.29);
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
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(1.0, 1.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 0.98, albedo.a);
    o.Normal = float4(OctEncodeLayerPass(n), saturate(gRoughnessScale * 1.0), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.25, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
    return o;
}

static const float3 kSsaoKernelSpanPassDense[32] = {
    float3(-0.08672, -0.02232, 0.04452),
    float3(0.06618, -0.07259, 0.02295),
    float3(-0.05283, 0.08781, 0.01463),
    float3(-0.00080, -0.08740, 0.06329),
    float3(0.11155, 0.02143, 0.01042),
    float3(-0.07345, -0.09342, 0.02749),
    float3(0.05570, -0.11703, 0.02306),
    float3(0.04148, 0.12412, 0.05781),
    float3(-0.12877, 0.01266, 0.08760),
    float3(0.16944, 0.00886, 0.02274),
    float3(-0.10084, -0.09875, 0.12403),
    float3(-0.08507, 0.18305, 0.04286),
    float3(-0.12537, -0.14905, 0.11574),
    float3(-0.18767, -0.07562, 0.14434),
    float3(0.15127, -0.14362, 0.17499),
    float3(0.20120, 0.05774, 0.21176),
    float3(-0.17451, -0.20453, 0.18259),
    float3(-0.14026, 0.04929, 0.32127),
    float3(0.09528, -0.27364, 0.25315),
    float3(-0.32362, 0.00471, 0.26339),
    float3(0.20845, 0.15078, 0.37111),
    float3(0.14871, -0.42584, 0.18520),
    float3(0.37375, 0.14496, 0.33961),
    float3(-0.35768, -0.27226, 0.34220),
    float3(-0.30922, -0.38195, 0.35501),
    float3(-0.26475, 0.30207, 0.51017),
    float3(0.23522, -0.56654, 0.32486),
    float3(0.45371, 0.53225, 0.24399),
    float3(-0.34266, 0.53007, 0.47353),
    float3(-0.49567, -0.61784, 0.27708),
    float3(0.75318, -0.04355, 0.47406),
    float3(-0.60551, -0.37235, 0.62212)
};
float SsaoSpanPassDense(float2 uv, float3 viewPos, float3 viewNrm, float2 noiseScale) {
    float3 rv = gNoise.Sample(gPointWrap, uv * noiseScale).xyz * 2.0 - 1.0;
    float3 t = normalize(rv - viewNrm * dot(rv, viewNrm));
    float3x3 tbn = float3x3(t, cross(viewNrm, t), viewNrm);
    float occ = 0.0;
    [unroll]
    for (int i = 0; i < 32; ++i) {
        float3 sp = viewPos + mul(kSsaoKernelSpanPassDense[i], tbn) * 0.75;
        float4 pp = mul(gProj, float4(sp, 1.0));
        float2 suv = pp.xy / pp.w * float2(0.5, -0.5) + 0.5;
        float d = gLinearDepth.SampleLevel(gPointClamp, suv, 0);
        occ += (d <= sp.z - 0.02 ? 1.0 : 0.0) * smoothstep(0.0, 1.0, 0.75 / abs(viewPos.z - d));
    }
    return 1.0 - occ / 32.0;
}

static const float2 kPoisson2C06[96] = {
    float2(-0.68236, 0.35893), float2(-0.48375, 0.84417), float2(0.46576, 0.47274),
    float2(-0.73549, -0.15240), float2(-0.34536, 0.29281), float2(-0.24339, -0.74373),
    float2(-0.42862, 0.41825), float2(0.32667, -0.84074), float2(-0.28882, -0.50187),
    float2(0.33636, 0.56955), float2(-0.32585, 0.30399), float2(0.20072, -0.68704),
    float2(0.32968, 0.19805), float2(0.74709, 0.24952), float2(-0.07720, -0.76647),
    float2(0.91289, -0.31255), float2(0.77309, -0.58844), float2(0.17299, 0.31744),
    float2(0.12396, 0.98597), float2(0.09867, 0.58790), float2(-0.73546, -0.40117),
    float2(-0.65303, -0.27705), float2(0.11998, 0.00642), float2(0.13343, 0.50574),
    float2(0.27668, 0.45279), float2(-0.57790, 0.74109), float2(0.34733, -0.42647),
    float2(-0.01825, -0.41442), float2(-0.27702, 0.89510), float2(-0.47427, -0.54443),
    float2(0.01608, 0.84251), float2(-0.68903, -0.47284), float2(0.69821, 0.23997),
    float2(0.95513, 0.12179), float2(0.67212, -0.10527), float2(-0.12834, 0.76669),
    float2(0.20633, 0.03133), float2(-0.07629, -0.08182), float2(0.45164, -0.66607),
    float2(0.57701, -0.52511), float2(-0.55486, 0.51247), float2(0.30150, 0.81242),
    float2(-0.09967, -0.29878), float2(-0.15316, -0.74155), float2(-0.86478, -0.09519),
    float2(-0.80779, 0.44740), float2(-0.16197, 0.76741), float2(0.37412, 0.02345),
    float2(-0.01661, -0.83382), float2(0.15642, -0.20820), float2(-0.86671, 0.23222),
    float2(0.62510, -0.16344), float2(0.00370, -0.58441), float2(-0.06136, 0.07682),
    float2(0.10049, 0.95603), float2(-0.58381, -0.41150), float2(0.43766, -0.89204),
    float2(0.81854, 0.02066), float2(0.78712, 0.32715), float2(0.48492, 0.16324),
    float2(0.55987, -0.20403), float2(0.38293, 0.74636), float2(-0.46569, 0.35573),
    float2(0.07013, -0.48279), float2(-0.33543, -0.60541), float2(0.34809, -0.42724),
    float2(-0.60450, 0.63826), float2(-0.04728, -0.13961), float2(-0.85462, -0.05446),
    float2(0.69943, -0.37475), float2(0.48237, -0.68985), float2(0.27184, -0.12758),
    float2(0.75623, 0.26272), float2(0.01767, -0.78618), float2(-0.18360, 0.96816),
    float2(0.26385, 0.38149), float2(0.77362, -0.60811), float2(0.10765, 0.59012),
    float2(0.25850, -0.11181), float2(-0.23631, 0.60306), float2(0.16731, -0.68357),
    float2(-0.32731, 0.80324), float2(-0.39884, -0.70268), float2(-0.89534, -0.03505),
    float2(-0.40804, 0.08636), float2(0.22651, 0.84243), float2(0.59046, -0.35529),
    float2(0.63331, 0.27743), float2(-0.08117, 0.71006), float2(-0.36269, 0.59860),
    float2(-0.30268, 0.44811), float2(-0.97470, 0.04399), float2(0.88497, 0.29373),
    float2(0.06175, 0.28262), float2(0.26567, 0.60776), float2(-0.04491, -0.73257)
};

static const float3 kSsaoKernelReplicaPass[64] = {
    float3(-0.07565, 0.05562, 0.03440),
    float3(0.05016, -0.04915, 0.07150),
    float3(0.02949, -0.07223, 0.06395),
    float3(-0.00462, -0.03770, 0.09464),
    float3(0.05516, -0.08021, 0.03521),
    float3(0.00172, -0.02819, 0.10164),
    float3(0.10714, -0.00573, 0.01150),
    float3(0.03950, -0.02473, 0.10049),
    float3(-0.06463, -0.01782, 0.09228),
    float3(-0.02779, 0.09874, 0.05792),
    float3(0.03104, 0.11590, 0.02192),
    float3(-0.00169, -0.04317, 0.11898),
    float3(-0.01355, -0.08674, 0.09809),
    float3(-0.09967, -0.07552, 0.05629),
    float3(-0.07283, -0.07680, 0.09626),
    float3(-0.03626, 0.10647, 0.09840),
    float3(-0.01321, 0.06360, 0.14211),
    float3(0.15859, 0.02664, 0.02955),
    float3(-0.09362, 0.12987, 0.06062),
    float3(0.10111, 0.12664, 0.07679),
    float3(-0.17223, 0.05675, 0.04918),
    float3(0.11939, 0.15462, 0.02470),
    float3(-0.14061, -0.00364, 0.15098),
    float3(-0.18316, -0.07044, 0.09083),
    float3(0.09951, -0.13975, 0.14798),
    float3(0.11300, 0.13531, 0.15890),
    float3(0.09817, -0.21967, 0.06228),
    float3(-0.23001, 0.09573, 0.07500),
    float3(-0.08841, -0.25460, 0.03861),
    float3(0.16966, -0.09592, 0.20765),
    float3(0.22675, 0.06243, 0.18260),
    float3(0.03511, -0.05586, 0.30408),
    float3(0.23692, 0.18540, 0.12296),
    float3(-0.01040, -0.30421, 0.14988),
    float3(0.30004, 0.11384, 0.14946),
    float3(0.00817, -0.19310, 0.31453),
    float3(-0.30319, -0.22712, 0.06736),
    float3(-0.23982, 0.20374, 0.24824),
    float3(0.10557, -0.33522, 0.22496),
    float3(-0.19581, 0.35389, 0.15796),
    float3(-0.34607, -0.04304, 0.28687),
    float3(0.04878, 0.33080, 0.32938),
    float3(0.21262, 0.24095, 0.36673),
    float3(0.24416, -0.31578, 0.31142),
    float3(0.43635, 0.14821, 0.25233),
    float3(-0.37330, 0.16358, 0.36174),
    float3(0.15429, -0.54135, 0.04792),
    float3(-0.33569, -0.15848, 0.45261),
    float3(0.23089, 0.44841, 0.33639),
    float3(-0.54922, 0.28742, 0.09793),
    float3(0.36901, 0.42617, 0.32222),
    float3(-0.43458, 0.47879, 0.18120),
    float3(0.38470, -0.56363, 0.12709),
    float3(0.00897, -0.38267, 0.60653),
    float3(0.52626, 0.50107, 0.14370),
    float3(-0.40095, 0.29405, 0.58094),
    float3(0.30247, -0.23430, 0.69010),
    float3(-0.41335, 0.42240, 0.55958),
    float3(-0.60596, 0.47914, 0.32775),
    float3(0.48622, -0.66807, 0.25548),
    float3(-0.65207, 0.12273, 0.59468),
    float3(0.74157, 0.30425, 0.44665),
    float3(0.04325, 0.06751, 0.94122),
    float3(0.03455, 0.56968, 0.78691)
};
float SsaoReplicaPass(float2 uv, float3 viewPos, float3 viewNrm, float2 noiseScale) {
    float3 rv = gNoise.Sample(gPointWrap, uv * noiseScale).xyz * 2.0 - 1.0;
    float3 t = normalize(rv - viewNrm * dot(rv, viewNrm));
    float3x3 tbn = float3x3(t, cross(viewNrm, t), viewNrm);
    float occ = 0.0;
    [unroll]
    for (int i = 0; i < 64; ++i) {
        float3 sp = viewPos + mul(kSsaoKernelReplicaPass[i], tbn) * 0.4;
        float4 pp = mul(gProj, float4(sp, 1.0));
        float2 suv = pp.xy / pp.w * float2(0.5, -0.5) + 0.5;
        float d = gLinearDepth.SampleLevel(gPointClamp, suv, 0);
        occ += (d <= sp.z - 0.02 ? 1.0 : 0.0) * smoothstep(0.0, 1.0, 1.0 / abs(viewPos.z - d));
    }
    return 1.0 - occ / 64.0;
}

float3 AcesTicketPass(float3 x) { return saturate((x * (2.644 * x + 0.028)) / (x * (2.488 * x + 0.576) + 0.121)); }
float3 HableTicketPass(float3 x) {
    const float A = 0.165, B = 0.522, C = 0.111, D = 0.181, E = 0.015, F = 0.308;
    return ((x * (A * x + C * B) + D * E) / (x * (A * x + B) + D * F)) - E / F;
}
float3 TonemapTicketPass(float3 hdr, float exposure, Texture3D lut, SamplerState s) {
    float3 c = hdr * exposure;
    c = lerp(AcesTicketPass(c), HableTicketPass(c) / HableTicketPass(float3(11.21, 11.49, 11.95)), 0.36);
    c = pow(c, 1.0 / 2.2);
    return lut.Sample(s, c * (31.0 / 32.0) + 0.5 / 32.0).rgb;
}

static const float2 kPoissonEFBF[48] = {
    float2(0.04692, 0.35034), float2(-0.44951, -0.33345), float2(0.67008, 0.16498),
    float2(0.10879, -0.02659), float2(-0.60103, -0.56557), float2(-0.42412, 0.87205),
    float2(0.75659, 0.34387), float2(-0.65344, -0.10352), float2(0.39973, -0.57687),
    float2(0.15403, 0.63912), float2(0.02527, 0.14333), float2(-0.35998, 0.46642),
    float2(-0.38988, -0.23499), float2(-0.56916, 0.14488), float2(0.93769, 0.19413),
    float2(-0.47332, 0.71157), float2(-0.00502, 0.10907), float2(-0.02169, 0.96793),
    float2(-0.63169, -0.49283), float2(0.13500, -0.58338), float2(0.39465, 0.46089),
    float2(0.09053, 0.47983), float2(0.46963, -0.28540), float2(-0.12972, 0.59326),
    float2(-0.55147, -0.50424), float2(-0.16915, 0.33881), float2(-0.01763, -0.56290),
    float2(-0.57886, 0.34976), float2(-0.12170, -0.04661), float2(-0.69314, 0.01609),
    float2(-0.80690, -0.04674), float2(0.27498, 0.12181), float2(-0.04315, 0.44408),
    float2(-0.69486, -0.44286), float2(-0.52387, 0.03817), float2(0.11259, 0.62855),
    float2(0.58725, 0.01262), float2(0.43919, 0.69700), float2(0.42168, -0.18791),
    float2(-0.37083, 0.26776), float2(0.87819, 0.35460), float2(0.34419, 0.55424),
    float2(0.37211, 0.45271), float2(0.76386, 0.34507), float2(0.27074, 0.66107),
    float2(-0.21064, 0.92120), float2(-0.43808, -0.26273), float2(-0.61953, -0.60263)
};

static const float2 kPoisson7508[48] = {
    float2(0.31813, 0.37562), float2(0.64445, -0.15079), float2(-0.02895, -0.33953),
    float2(-0.73819, -0.26589), float2(-0.51492, -0.07477), float2(0.21987, -0.05869),
    float2(0.26829, 0.64884), float2(-0.62313, 0.29400), float2(0.67361, -0.29367),
    float2(-0.91186, 0.10248), float2(-0.86283, 0.31557), float2(-0.18493, 0.45997),
    float2(-0.41377, -0.07225), float2(-0.32473, 0.61845), float2(-0.29873, -0.43635),
    float2(-0.27150, 0.35902), float2(-0.98410, 0.01714), float2(0.20667, 0.69140),
    float2(-0.60212, -0.69131), float2(-0.11855, -0.06376), float2(-0.23969, -0.72263),
    float2(0.70442, 0.20703), float2(-0.83811, 0.22126), float2(-0.74557, 0.47640),
    float2(-0.67384, -0.08058), float2(-0.80485, -0.42613), float2(-0.65550, 0.14986),
    float2(0.38004, 0.59397), float2(0.00946, 0.71204), float2(0.87859, -0.07918),
    float2(-0.72555, -0.46299), float2(-0.19292, -0.95050), float2(0.14318, -0.53513),
    float2(0.10729, -0.17834), float2(-0.77248, 0.27968), float2(-0.30380, 0.94813),
    float2(0.01465, -0.51789), float2(-0.29925, 0.25567), float2(0.36665, -0.55402),
    float2(-0.53702, 0.07727), float2(-0.50486, 0.21205), float2(0.33512, 0.59073),
    float2(0.18355, 0.47215), float2(0.70947, 0.23754), float2(-0.09350, -0.78231),
    float2(0.63156, 0.17550), float2(0.62244, -0.70089), float2(0.58154, 0.08342)
};

static const float3 kSsaoKernelChannelPassLocal[48] = {
    float3(-0.07923, 0.04958, 0.03555),
    float3(0.06752, 0.01962, 0.07166),
    float3(-0.06146, 0.07849, 0.01941),
    float3(0.08700, -0.04332, 0.03563),
    float3(0.07004, -0.07963, 0.00655),
    float3(-0.07680, 0.00850, 0.07796),
    float3(0.00807, -0.11249, 0.01706),
    float3(-0.05552, -0.04689, 0.09441),
    float3(0.09456, 0.00046, 0.08175),
    float3(-0.04174, -0.02284, 0.12274),
    float3(-0.04844, 0.12858, 0.02142),
    float3(0.00798, 0.14233, 0.03694),
    float3(0.06846, 0.13164, 0.04896),
    float3(-0.05158, -0.10551, 0.11733),
    float3(-0.08649, 0.09296, 0.12269),
    float3(0.09573, 0.09843, 0.12826),
    float3(0.11419, 0.14161, 0.08312),
    float3(0.04903, -0.20482, 0.03111),
    float3(-0.20081, 0.01237, 0.10417),
    float3(0.21446, 0.08640, 0.06803),
    float3(-0.20753, 0.11349, 0.09856),
    float3(0.26113, -0.07173, 0.02814),
    float3(-0.12197, 0.20353, 0.16510),
    float3(-0.07342, 0.07038, 0.28928),
    float3(-0.21427, -0.23564, 0.06470),
    float3(0.18647, 0.05846, 0.28327),
    float3(-0.24815, 0.10932, 0.24293),
    float3(0.14780, 0.23092, 0.26995),
    float3(-0.36626, -0.07666, 0.15816),
    float3(0.37197, 0.02065, 0.21174),
    float3(-0.10270, 0.35833, 0.25487),
    float3(-0.29286, 0.15760, 0.33969),
    float3(-0.17664, 0.44555, 0.14243),
    float3(-0.08498, 0.39971, 0.33022),
    float3(0.41549, 0.28633, 0.22272),
    float3(0.06733, -0.36293, 0.44545),
    float3(0.33316, 0.40652, 0.30214),
    float3(-0.58670, -0.00868, 0.24215),
    float3(0.36428, -0.55220, 0.05794),
    float3(-0.22311, -0.61293, 0.23742),
    float3(-0.45453, 0.53013, 0.19492),
    float3(0.58648, 0.45691, 0.14067),
    float3(-0.03106, 0.47799, 0.62704),
    float3(0.35696, 0.70072, 0.24019),
    float3(-0.76026, -0.32168, 0.22737),
    float3(0.63941, -0.57129, 0.24226),
    float3(-0.42439, 0.57420, 0.59051),
    float3(0.65925, -0.22528, 0.66468)
};
float SsaoChannelPassLocal(float2 uv, float3 viewPos, float3 viewNrm, float2 noiseScale) {
    float3 rv = gNoise.Sample(gPointWrap, uv * noiseScale).xyz * 2.0 - 1.0;
    float3 t = normalize(rv - viewNrm * dot(rv, viewNrm));
    float3x3 tbn = float3x3(t, cross(viewNrm, t), viewNrm);
    float occ = 0.0;
    [unroll]
    for (int i = 0; i < 48; ++i) {
        float3 sp = viewPos + mul(kSsaoKernelChannelPassLocal[i], tbn) * 1.0;
        float4 pp = mul(gProj, float4(sp, 1.0));
        float2 suv = pp.xy / pp.w * float2(0.5, -0.5) + 0.5;
        float d = gLinearDepth.SampleLevel(gPointClamp, suv, 0);
        occ += (d <= sp.z - 0.025 ? 1.0 : 0.0) * smoothstep(0.0, 1.0, 0.75 / abs(viewPos.z - d));
    }
    return 1.0 - occ / 48.0;
}

