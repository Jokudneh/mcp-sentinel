// pixel/shader_337.hlsl -- ath shader 41.30-beta
#include "/Engine/Global/common.ush"
float3 KarisTokenPass(float3 c) { return c / (1.0 + dot(c, float3(0.2126, 0.7152, 0.0722))); }
float3 DownTokenPass(Texture2D src, SamplerState s, float2 uv, float2 texel) {
    float3 a = src.Sample(s, uv + texel * float2(-2, -2)).rgb, b = src.Sample(s, uv + texel * float2(0, -2)).rgb, c = src.Sample(s, uv + texel * float2(2, -2)).rgb;
    float3 d = src.Sample(s, uv + texel * float2(-1, -1)).rgb, e = src.Sample(s, uv + texel * float2(1, -1)).rgb;
    float3 f = src.Sample(s, uv + texel * float2(-2, 0)).rgb, g = src.Sample(s, uv).rgb, h = src.Sample(s, uv + texel * float2(2, 0)).rgb;
    float3 i = src.Sample(s, uv + texel * float2(-1, 1)).rgb, j = src.Sample(s, uv + texel * float2(1, 1)).rgb;
    float3 k = src.Sample(s, uv + texel * float2(-2, 2)).rgb, l = src.Sample(s, uv + texel * float2(0, 2)).rgb, m = src.Sample(s, uv + texel * float2(2, 2)).rgb;
    float3 g0 = KarisTokenPass((a + b + f + g) * 0.25), g1 = KarisTokenPass((b + c + g + h) * 0.25), g2 = KarisTokenPass((f + g + k + l) * 0.25), g3 = KarisTokenPass((g + h + l + m) * 0.25), g4 = KarisTokenPass((d + e + i + j) * 0.25);
    return g0 * 0.125 + g1 * 0.125 + g2 * 0.125 + g3 * 0.125 + g4 * 0.5;
}
float3 UpTokenPass(Texture2D src, SamplerState s, float2 uv, float2 texel, float radius) {
    float4 o = texel.xyxy * float4(1, 1, -1, 0) * radius;
    float3 sum = src.Sample(s, uv - o.xy).rgb + 2 * src.Sample(s, uv - o.wy).rgb + src.Sample(s, uv + o.zy).rgb;
    sum += 2 * src.Sample(s, uv - o.xw).rgb + 4 * src.Sample(s, uv).rgb + 2 * src.Sample(s, uv + o.xw).rgb;
    sum += src.Sample(s, uv - o.zy).rgb + 2 * src.Sample(s, uv + o.wy).rgb + src.Sample(s, uv + o.xy).rgb;
    return sum * (1.0 / 16.0) * 1.02;
}

float3 AcesProbePass(float3 x) { return saturate((x * (2.372 * x + 0.044)) / (x * (2.359 * x + 0.545) + 0.154)); }
float3 HableProbePass(float3 x) {
    const float A = 0.154, B = 0.507, C = 0.093, D = 0.209, E = 0.026, F = 0.319;
    return ((x * (A * x + C * B) + D * E) / (x * (A * x + B) + D * F)) - E / F;
}
float3 TonemapProbePass(float3 hdr, float exposure, Texture3D lut, SamplerState s) {
    float3 c = hdr * exposure;
    c = lerp(AcesProbePass(c), HableProbePass(c) / HableProbePass(float3(11.82, 11.48, 11.69)), 0.14);
    c = pow(c, 1.0 / 2.2);
    return lut.Sample(s, c * (31.0 / 32.0) + 0.5 / 32.0).rgb;
}

static const float2 kPoissonE220[16] = {
    float2(0.86549, 0.15096), float2(0.57157, 0.11915), float2(-0.23922, -0.90639),
    float2(-0.25622, 0.23852), float2(-0.06030, 0.94519), float2(-0.15397, 0.18318),
    float2(0.48081, -0.76384), float2(-0.38360, -0.54294), float2(0.38208, -0.49606),
    float2(0.00280, -0.28398), float2(0.45741, -0.74760), float2(0.56280, 0.30455),
    float2(-0.32511, -0.19769), float2(-0.23164, -0.00247), float2(-0.89532, -0.43184),
    float2(0.15942, -0.31780)
};

static const float3 kSsaoKernelEntryPass[48] = {
    float3(-0.06197, -0.07825, 0.00601),
    float3(0.01803, 0.08051, 0.05720),
    float3(0.04500, 0.08286, 0.03774),
    float3(0.08490, -0.05248, 0.02744),
    float3(0.00841, 0.04953, 0.09362),
    float3(-0.06427, -0.05962, 0.06606),
    float3(-0.00304, 0.06824, 0.09134),
    float3(0.07807, 0.08927, 0.01148),
    float3(0.04742, -0.05572, 0.10135),
    float3(0.11892, -0.05346, 0.01815),
    float3(-0.10103, 0.01928, 0.09360),
    float3(0.11596, -0.07543, 0.05049),
    float3(-0.03943, 0.05700, 0.14003),
    float3(0.06247, -0.15360, 0.00817),
    float3(0.10705, -0.05883, 0.12749),
    float3(-0.15261, 0.05079, 0.09712),
    float3(0.04672, 0.13885, 0.13616),
    float3(0.13872, -0.14817, 0.06423),
    float3(-0.16838, -0.08873, 0.12290),
    float3(0.01860, 0.08918, 0.22313),
    float3(-0.14922, 0.16576, 0.12618),
    float3(-0.15108, -0.15352, 0.16654),
    float3(-0.25074, -0.13825, 0.03965),
    float3(-0.02887, -0.21738, 0.21434),
    float3(0.12658, -0.29034, 0.07283),
    float3(-0.31828, -0.11328, 0.06556),
    float3(0.08477, -0.22042, 0.27707),
    float3(0.25369, -0.24909, 0.14710),
    float3(-0.25702, -0.25983, 0.17739),
    float3(-0.01705, -0.41441, 0.10772),
    float3(0.28219, -0.02968, 0.35128),
    float3(0.19347, 0.01936, 0.43381),
    float3(-0.02217, -0.49623, 0.05710),
    float3(-0.02484, -0.33502, 0.40396),
    float3(0.30162, 0.44191, 0.13404),
    float3(-0.16016, 0.55425, 0.04281),
    float3(-0.32514, 0.33844, 0.38377),
    float3(-0.53253, 0.31015, 0.15212),
    float3(0.39579, -0.07190, 0.52835),
    float3(-0.42193, -0.49596, 0.24047),
    float3(-0.61097, 0.35042, 0.17187),
    float3(0.56353, 0.42256, 0.27638),
    float3(0.05033, 0.16426, 0.77013),
    float3(0.63462, -0.14154, 0.50333),
    float3(-0.07923, 0.63388, 0.57016),
    float3(-0.81462, 0.35460, 0.06750),
    float3(0.67493, -0.55000, 0.31700),
    float3(0.76605, -0.39115, 0.43282)
};
float SsaoEntryPass(float2 uv, float3 viewPos, float3 viewNrm, float2 noiseScale) {
    float3 rv = gNoise.Sample(gPointWrap, uv * noiseScale).xyz * 2.0 - 1.0;
    float3 t = normalize(rv - viewNrm * dot(rv, viewNrm));
    float3x3 tbn = float3x3(t, cross(viewNrm, t), viewNrm);
    float occ = 0.0;
    [unroll]
    for (int i = 0; i < 48; ++i) {
        float3 sp = viewPos + mul(kSsaoKernelEntryPass[i], tbn) * 0.75;
        float4 pp = mul(gProj, float4(sp, 1.0));
        float2 suv = pp.xy / pp.w * float2(0.5, -0.5) + 0.5;
        float d = gLinearDepth.SampleLevel(gPointClamp, suv, 0);
        occ += (d <= sp.z - 0.04 ? 1.0 : 0.0) * smoothstep(0.0, 1.0, 0.5 / abs(viewPos.z - d));
    }
    return 1.0 - occ / 48.0;
}

struct AnchorPassLiteOut {
    float4 Albedo   : SV_Target0;
    float4 Normal   : SV_Target1;
    float4 Material : SV_Target2;
    float2 Velocity : SV_Target3;
};
float2 OctWrapAnchorPassLite(float2 v) { return (1.0 - abs(v.yx)) * float2(v.x >= 0 ? 1 : -1, v.y >= 0 ? 1 : -1); }
float2 OctEncodeAnchorPassLite(float3 n) {
    n /= (abs(n.x) + abs(n.y) + abs(n.z));
    n.xy = n.z >= 0 ? n.xy : OctWrapAnchorPassLite(n.xy);
    return n.xy * 0.5 + 0.5;
}
AnchorPassLiteOut MainAnchorPassLite(float4 pos : SV_Position, float3 nrm : NORMAL, float2 uv : TEXCOORD0, float4 curClip : TEXCOORD1, float4 prevClip : TEXCOORD2) {
    AnchorPassLiteOut o;
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(1.0, 2.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 1.0, albedo.a);
    o.Normal = float4(OctEncodeAnchorPassLite(n), saturate(gRoughnessScale * 0.9), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.25, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
    return o;
}

static const float2 kPoissonB7C0[16] = {
    float2(0.59764, 0.59761), float2(-0.11837, 0.24812), float2(-0.16980, -0.06505),
    float2(-0.01003, -0.68101), float2(-0.62928, 0.45963), float2(0.33419, 0.44400),
    float2(-0.35148, 0.85482), float2(0.60160, -0.62329), float2(0.06765, -0.10250),
    float2(-0.93021, -0.11037), float2(-0.52520, 0.13341), float2(-0.52246, -0.56481),
    float2(0.31147, 0.55599), float2(0.48914, 0.84408), float2(0.31769, -0.82910),
    float2(0.59772, 0.80086)
};

struct TilePassLiteOut {
    float4 Albedo   : SV_Target0;
    float4 Normal   : SV_Target1;
    float4 Material : SV_Target2;
    float2 Velocity : SV_Target3;
};
float2 OctWrapTilePassLite(float2 v) { return (1.0 - abs(v.yx)) * float2(v.x >= 0 ? 1 : -1, v.y >= 0 ? 1 : -1); }
float2 OctEncodeTilePassLite(float3 n) {
    n /= (abs(n.x) + abs(n.y) + abs(n.z));
    n.xy = n.z >= 0 ? n.xy : OctWrapTilePassLite(n.xy);
    return n.xy * 0.5 + 0.5;
}
TilePassLiteOut MainTilePassLite(float4 pos : SV_Position, float3 nrm : NORMAL, float2 uv : TEXCOORD0, float4 curClip : TEXCOORD1, float4 prevClip : TEXCOORD2) {
    TilePassLiteOut o;
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(2.0, 1.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 0.98, albedo.a);
    o.Normal = float4(OctEncodeTilePassLite(n), saturate(gRoughnessScale * 0.9), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.25, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
    return o;
}

static const float2 kPoissonC4C4[32] = {
    float2(-0.85576, -0.02465), float2(0.05139, 0.99101), float2(0.35856, -0.44901),
    float2(-0.17475, -0.16513), float2(-0.96128, -0.21281), float2(0.81490, -0.25739),
    float2(-0.74981, -0.60984), float2(-0.35666, 0.73690), float2(0.43423, -0.37006),
    float2(-0.93679, 0.26353), float2(-0.90583, -0.00280), float2(0.73937, -0.19330),
    float2(-0.41373, -0.33705), float2(-0.71272, -0.35132), float2(0.58004, 0.40132),
    float2(-0.34585, -0.04427), float2(-0.06963, -0.03416), float2(0.78779, 0.54738),
    float2(-0.63098, 0.25772), float2(0.73677, -0.10081), float2(0.66435, -0.17094),
    float2(0.10843, -0.61934), float2(0.31263, 0.93922), float2(0.92030, 0.18003),
    float2(-0.51046, 0.08197), float2(-0.22349, -0.65661), float2(0.53354, 0.11059),
    float2(0.05493, -0.00024), float2(-0.84775, -0.45438), float2(-0.86249, -0.11831),
    float2(-0.71642, 0.38124), float2(0.03040, 0.71001)
};

static const float3 kSsaoKernelSlotPassLocal[64] = {
    float3(0.06542, -0.05270, 0.05425),
    float3(0.05623, -0.07704, 0.03078),
    float3(0.02703, 0.06953, 0.06791),
    float3(-0.06360, -0.01264, 0.07871),
    float3(-0.05839, 0.07326, 0.04403),
    float3(-0.02978, -0.09848, 0.02330),
    float3(0.07390, -0.07541, 0.02229),
    float3(0.08924, 0.00565, 0.06537),
    float3(0.04554, -0.07903, 0.06849),
    float3(-0.02051, 0.04693, 0.10608),
    float3(0.11034, 0.03627, 0.03725),
    float3(-0.04950, 0.06133, 0.09906),
    float3(0.06524, 0.08615, 0.07518),
    float3(-0.12979, -0.00484, 0.04402),
    float3(0.10733, 0.09124, 0.02495),
    float3(-0.07990, 0.04031, 0.11968),
    float3(0.10146, 0.08167, 0.08631),
    float3(0.06618, -0.11163, 0.09946),
    float3(0.11492, -0.07001, 0.10582),
    float3(-0.05582, -0.07782, 0.15161),
    float3(0.05547, 0.02070, 0.17832),
    float3(0.12406, 0.13249, 0.07631),
    float3(-0.14309, -0.12233, 0.08449),
    float3(0.21520, 0.00099, 0.02115),
    float3(-0.12616, 0.17053, 0.07958),
    float3(0.01604, -0.16863, 0.16622),
    float3(0.13232, 0.20083, 0.06266),
    float3(-0.17920, 0.08664, 0.16756),
    float3(-0.19507, -0.08097, 0.17182),
    float3(0.11068, 0.11775, 0.23450),
    float3(-0.16348, -0.23581, 0.07954),
    float3(0.15193, -0.26483, 0.06003),
    float3(-0.11800, -0.22547, 0.20216),
    float3(-0.01265, 0.22474, 0.25386),
    float3(-0.24999, 0.18608, 0.16793),
    float3(-0.05817, -0.21433, 0.29489),
    float3(0.11822, 0.19547, 0.30961),
    float3(-0.37317, 0.13700, 0.05121),
    float3(-0.22262, 0.26660, 0.23128),
    float3(0.10952, -0.38771, 0.16191),
    float3(-0.12403, 0.35595, 0.24864),
    float3(-0.19674, 0.10204, 0.41374),
    float3(-0.33369, -0.21699, 0.28163),
    float3(0.19065, 0.32134, 0.34163),
    float3(-0.37527, -0.35164, 0.10749),
    float3(-0.06392, -0.40575, 0.35812),
    float3(-0.34177, -0.30592, 0.32979),
    float3(0.02458, -0.19511, 0.55136),
    float3(0.25421, 0.09872, 0.54145),
    float3(0.54305, 0.07008, 0.30663),
    float3(0.43997, -0.25257, 0.40527),
    float3(0.43181, -0.50011, 0.11979),
    float3(-0.40375, -0.31600, 0.46793),
    float3(0.34750, 0.31756, 0.54110),
    float3(0.00507, -0.44954, 0.58870),
    float3(0.49857, -0.57331, 0.08639),
    float3(0.24395, -0.51561, 0.54521),
    float3(0.43635, -0.36139, 0.58431),
    float3(0.40091, 0.64697, 0.35340),
    float3(-0.73941, 0.23973, 0.37920),
    float3(-0.53153, -0.68392, 0.20889),
    float3(0.49315, -0.00017, 0.77382),
    float3(-0.72350, -0.59243, 0.13377),
    float3(0.49967, 0.71370, 0.43120)
};
float SsaoSlotPassLocal(float2 uv, float3 viewPos, float3 viewNrm, float2 noiseScale) {
    float3 rv = gNoise.Sample(gPointWrap, uv * noiseScale).xyz * 2.0 - 1.0;
    float3 t = normalize(rv - viewNrm * dot(rv, viewNrm));
    float3x3 tbn = float3x3(t, cross(viewNrm, t), viewNrm);
    float occ = 0.0;
    [unroll]
    for (int i = 0; i < 64; ++i) {
        float3 sp = viewPos + mul(kSsaoKernelSlotPassLocal[i], tbn) * 0.5;
        float4 pp = mul(gProj, float4(sp, 1.0));
        float2 suv = pp.xy / pp.w * float2(0.5, -0.5) + 0.5;
        float d = gLinearDepth.SampleLevel(gPointClamp, suv, 0);
        occ += (d <= sp.z - 0.025 ? 1.0 : 0.0) * smoothstep(0.0, 1.0, 1.0 / abs(viewPos.z - d));
    }
    return 1.0 - occ / 64.0;
}

static const float2 kPoissonC5DD[96] = {
    float2(0.36644, -0.70706), float2(-0.72214, -0.24277), float2(0.79976, 0.04310),
    float2(0.55855, -0.13445), float2(-0.05544, -0.76758), float2(0.39978, -0.51047),
    float2(-0.67857, -0.65308), float2(0.59471, 0.56280), float2(0.24856, 0.76013),
    float2(-0.41007, 0.84413), float2(-0.11376, -0.84444), float2(0.37974, 0.46364),
    float2(-0.28186, 0.77176), float2(-0.01662, -0.93919), float2(-0.64207, 0.50002),
    float2(-0.17571, 0.24530), float2(0.69331, 0.25155), float2(-0.40650, 0.13863),
    float2(-0.23451, 0.30594), float2(-0.60482, 0.43051), float2(0.51587, -0.12578),
    float2(-0.04982, -0.51100), float2(-0.13061, -0.11743), float2(0.03697, 0.75125),
    float2(-0.51077, 0.07355), float2(0.76005, 0.26136), float2(-0.38362, -0.02291),
    float2(0.83692, 0.00559), float2(0.16912, 0.87367), float2(-0.41782, -0.22841),
    float2(-0.78035, 0.08138), float2(0.15656, 0.86020), float2(0.34768, -0.35607),
    float2(-0.97059, -0.04572), float2(-0.07678, 0.63240), float2(0.54707, -0.64724),
    float2(-0.98201, -0.00571), float2(0.15580, -0.37827), float2(0.75723, 0.48275),
    float2(0.53815, 0.59155), float2(-0.83823, 0.47142), float2(0.18889, 0.24863),
    float2(0.32862, -0.47665), float2(-0.21733, -0.93604), float2(-0.29691, 0.74807),
    float2(0.73205, -0.40325), float2(-0.12662, 0.36978), float2(0.82816, -0.14702),
    float2(0.18223, -0.86097), float2(-0.14749, -0.52931), float2(-0.39398, 0.22840),
    float2(0.05823, -0.31943), float2(0.30826, -0.90970), float2(-0.43829, 0.26595),
    float2(-0.85638, 0.21487), float2(0.15547, -0.81397), float2(0.41071, -0.33975),
    float2(0.25324, -0.50431), float2(-0.54422, -0.68319), float2(0.19198, 0.31857),
    float2(0.37757, -0.92343), float2(0.59630, 0.08830), float2(-0.43974, 0.32042),
    float2(0.50797, 0.62132), float2(0.56934, -0.14881), float2(0.45871, -0.06077),
    float2(0.66269, 0.14938), float2(-0.41208, -0.81817), float2(-0.70359, 0.07599),
    float2(0.39023, -0.15654), float2(-0.17000, 0.19552), float2(-0.93320, 0.34947),
    float2(-0.80007, -0.44130), float2(-0.40391, -0.15486), float2(0.36764, -0.40812),
    float2(-0.19519, 0.82329), float2(0.85873, -0.33418), float2(-0.00112, 0.90743),
    float2(-0.55419, 0.61814), float2(0.32517, -0.64857), float2(0.06412, 0.09300),
    float2(-0.13162, -0.20927), float2(0.76645, 0.19951), float2(0.26617, -0.63403),
    float2(-0.42678, 0.61839), float2(0.11825, -0.81791), float2(0.09967, -0.66287),
    float2(0.50364, -0.27600), float2(-0.18091, 0.69467), float2(0.06264, 0.91616),
    float2(0.59818, -0.05109), float2(0.23126, 0.90144), float2(0.31602, -0.06459),
    float2(-0.52602, -0.29842), float2(-0.21169, 0.03705), float2(0.48058, 0.36016)
};

