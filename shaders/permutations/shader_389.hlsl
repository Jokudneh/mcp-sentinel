// permutations/shader_389.hlsl -- ath shader 41.30-beta
#include "/Engine/Global/common.ush"
#define USE_SSAO 0
#define USE_BLOOM 0
#define QUALITY_HIGH 1
#define MSAA_X4 1
static const float2 kPoisson7D50[48] = {
    float2(-0.45274, -0.33330), float2(0.19094, -0.10208), float2(-0.35495, 0.22375),
    float2(-0.50337, 0.57723), float2(-0.06686, -0.10077), float2(0.68471, -0.37571),
    float2(-0.24894, 0.79029), float2(0.18197, 0.78733), float2(-0.56115, -0.71432),
    float2(0.46239, -0.23027), float2(0.62015, -0.39181), float2(0.15867, -0.05655),
    float2(-0.36278, -0.68735), float2(-0.13463, 0.97555), float2(-0.80236, 0.44431),
    float2(-0.21575, 0.63668), float2(-0.09434, -0.97180), float2(-0.28388, -0.46294),
    float2(-0.88074, 0.05147), float2(0.38892, 0.27436), float2(0.39682, -0.76939),
    float2(0.57412, -0.31685), float2(0.43416, 0.38064), float2(-0.53847, 0.17600),
    float2(0.01225, -0.07757), float2(0.74965, 0.50081), float2(-0.85718, 0.16712),
    float2(-0.71562, -0.10323), float2(0.57879, 0.09788), float2(-0.91372, 0.07479),
    float2(0.53701, -0.79929), float2(0.08400, 0.91577), float2(0.75614, 0.38714),
    float2(-0.60913, -0.77998), float2(0.59005, 0.34914), float2(-0.86631, 0.22886),
    float2(0.20602, -0.06235), float2(0.55805, -0.19254), float2(0.68423, -0.30023),
    float2(0.30469, 0.52644), float2(-0.24629, -0.94683), float2(-0.13227, 0.05199),
    float2(0.01540, -0.46421), float2(-0.89088, -0.17518), float2(-0.05941, 0.86247),
    float2(0.75459, 0.30262), float2(-0.25388, 0.23398), float2(-0.89271, 0.06518)
};

float3 AcesProbePass(float3 x) { return saturate((x * (2.329 * x + 0.033)) / (x * (2.452 * x + 0.623) + 0.155)); }
float3 HableProbePass(float3 x) {
    const float A = 0.123, B = 0.457, C = 0.087, D = 0.201, E = 0.018, F = 0.294;
    return ((x * (A * x + C * B) + D * E) / (x * (A * x + B) + D * F)) - E / F;
}
float3 TonemapProbePass(float3 hdr, float exposure, Texture3D lut, SamplerState s) {
    float3 c = hdr * exposure;
    c = lerp(AcesProbePass(c), HableProbePass(c) / HableProbePass(float3(11.43, 10.88, 10.72)), 0.24);
    c = pow(c, 1.0 / 2.2);
    return lut.Sample(s, c * (31.0 / 32.0) + 0.5 / 32.0).rgb;
}

static const float2 kPoisson0BE5[96] = {
    float2(0.24673, -0.46825), float2(0.02595, 0.07431), float2(0.18396, -0.27603),
    float2(0.76232, -0.33998), float2(-0.33017, 0.17200), float2(0.03464, -0.51054),
    float2(0.08635, 0.44964), float2(0.51700, 0.27778), float2(-0.44850, -0.80542),
    float2(0.20612, 0.58638), float2(0.50505, 0.80393), float2(0.21500, 0.17489),
    float2(-0.08439, -0.12249), float2(0.74886, 0.00613), float2(0.28881, 0.38360),
    float2(0.81956, 0.16443), float2(0.37407, -0.33725), float2(0.68292, 0.49932),
    float2(-0.22379, -0.37792), float2(-0.12047, 0.82557), float2(-0.69243, 0.54962),
    float2(0.88599, 0.09431), float2(-0.04853, 0.11502), float2(-0.57871, -0.41832),
    float2(-0.34203, 0.81492), float2(-0.01679, -0.24345), float2(0.75084, 0.48259),
    float2(-0.10183, -0.50702), float2(-0.20411, 0.51695), float2(-0.48834, -0.61131),
    float2(-0.89534, -0.33469), float2(0.38734, 0.91552), float2(-0.13756, -0.13821),
    float2(-0.72926, -0.06075), float2(0.39593, 0.22801), float2(-0.10085, -0.88570),
    float2(-0.10717, 0.18426), float2(-0.08975, -0.80459), float2(0.23474, 0.07519),
    float2(0.51343, 0.08154), float2(-0.58598, 0.07705), float2(0.29801, -0.14249),
    float2(-0.43038, 0.86032), float2(-0.57944, 0.19223), float2(0.50393, 0.35229),
    float2(-0.21953, 0.32915), float2(0.33636, -0.35968), float2(-0.76138, -0.08650),
    float2(-0.92455, 0.32076), float2(-0.10934, 0.62420), float2(0.07461, 0.81176),
    float2(0.28588, -0.16708), float2(-0.52989, 0.80450), float2(0.73543, -0.38098),
    float2(-0.34205, -0.69905), float2(-0.65522, 0.41885), float2(0.65511, -0.26659),
    float2(0.19984, 0.07760), float2(-0.33535, 0.66054), float2(-0.77866, 0.08821),
    float2(-0.46880, 0.12528), float2(-0.22704, -0.43422), float2(0.70909, 0.06966),
    float2(-0.52679, 0.74959), float2(0.34267, -0.24126), float2(0.10683, 0.95800),
    float2(0.77609, 0.53125), float2(0.87641, -0.38295), float2(0.61357, -0.48366),
    float2(0.20743, -0.80906), float2(0.01490, 0.23167), float2(0.66391, 0.06659),
    float2(0.14097, -0.38797), float2(0.06915, -0.91099), float2(0.42683, 0.67856),
    float2(-0.09017, 0.86028), float2(0.65224, 0.59171), float2(-0.23737, -0.94404),
    float2(-0.78657, -0.30758), float2(0.70755, 0.44375), float2(0.11969, 0.72645),
    float2(-0.48784, 0.79531), float2(-0.61680, 0.30294), float2(0.11498, -0.66574),
    float2(-0.45543, -0.13477), float2(0.38103, 0.13188), float2(-0.78779, 0.49513),
    float2(0.02260, 0.34141), float2(0.26179, 0.40174), float2(0.11100, 0.11939),
    float2(-0.04146, 0.04953), float2(-0.52828, 0.21790), float2(0.65435, 0.07499),
    float2(0.81923, -0.16138), float2(0.12907, 0.39962), float2(-0.95786, 0.23317)
};

float3 AcesContactPass(float3 x) { return saturate((x * (2.344 * x + 0.014)) / (x * (2.477 * x + 0.630) + 0.145)); }
float3 HableContactPass(float3 x) {
    const float A = 0.158, B = 0.486, C = 0.105, D = 0.192, E = 0.022, F = 0.319;
    return ((x * (A * x + C * B) + D * E) / (x * (A * x + B) + D * F)) - E / F;
}
float3 TonemapContactPass(float3 hdr, float exposure, Texture3D lut, SamplerState s) {
    float3 c = hdr * exposure;
    c = lerp(AcesContactPass(c), HableContactPass(c) / HableContactPass(float3(11.78, 11.23, 10.67)), 0.15);
    c = pow(c, 1.0 / 2.2);
    return lut.Sample(s, c * (31.0 / 32.0) + 0.5 / 32.0).rgb;
}

static const float3 kSsaoKernelBonePassLocal[64] = {
    float3(-0.06566, -0.04934, 0.05704),
    float3(-0.02404, -0.07671, 0.05984),
    float3(-0.06026, -0.06259, 0.05126),
    float3(-0.02049, 0.02788, 0.09593),
    float3(-0.05728, -0.05880, 0.06306),
    float3(0.08374, -0.03682, 0.05255),
    float3(-0.07956, 0.05630, 0.04632),
    float3(-0.08190, 0.06423, 0.03790),
    float3(-0.04714, 0.02980, 0.09950),
    float3(-0.01503, -0.06513, 0.09699),
    float3(0.08550, -0.01870, 0.08495),
    float3(-0.03418, -0.04327, 0.11395),
    float3(-0.07650, 0.08348, 0.06714),
    float3(-0.09437, -0.04146, 0.09045),
    float3(0.00692, -0.12846, 0.06259),
    float3(-0.01068, 0.11671, 0.09272),
    float3(-0.05729, -0.13830, 0.04478),
    float3(0.08659, -0.06360, 0.12324),
    float3(0.12754, -0.07314, 0.08770),
    float3(0.15164, -0.09209, 0.02610),
    float3(0.18212, -0.04488, 0.01108),
    float3(0.13866, -0.08345, 0.11216),
    float3(0.12014, 0.08396, 0.14525),
    float3(0.18022, -0.11817, 0.01769),
    float3(0.07705, -0.11939, 0.17647),
    float3(0.02117, -0.07907, 0.22277),
    float3(-0.18350, 0.16538, 0.02738),
    float3(-0.04841, 0.22652, 0.11849),
    float3(-0.14410, 0.16294, 0.16375),
    float3(-0.19312, 0.20601, 0.03698),
    float3(-0.01293, 0.29037, 0.06464),
    float3(0.00146, 0.23890, 0.19936),
    float3(0.28878, -0.09873, 0.11173),
    float3(-0.17435, 0.20296, 0.20862),
    float3(0.01170, 0.28533, 0.20921),
    float3(-0.28132, 0.18082, 0.15635),
    float3(-0.12616, -0.28605, 0.22429),
    float3(-0.01645, 0.16826, 0.36341),
    float3(0.06784, -0.06773, 0.40613),
    float3(-0.19623, -0.21465, 0.32242),
    float3(-0.19117, -0.31462, 0.26149),
    float3(-0.00857, 0.20074, 0.42418),
    float3(0.15741, -0.06526, 0.45685),
    float3(0.43308, -0.25201, 0.07246),
    float3(-0.32883, 0.35191, 0.20992),
    float3(0.42107, 0.07909, 0.33676),
    float3(-0.24098, 0.28007, 0.42737),
    float3(0.55007, 0.02285, 0.19891),
    float3(0.34513, 0.30464, 0.39449),
    float3(-0.48233, 0.37464, 0.14437),
    float3(-0.52100, -0.12564, 0.36659),
    float3(0.15859, -0.41112, 0.50671),
    float3(-0.32190, -0.07389, 0.61053),
    float3(-0.38948, 0.47247, 0.37346),
    float3(0.52144, -0.39295, 0.34979),
    float3(0.46091, -0.28568, 0.53914),
    float3(-0.23420, -0.74346, 0.12263),
    float3(-0.31327, -0.28075, 0.69675),
    float3(-0.45557, -0.48063, 0.51540),
    float3(0.33704, -0.62754, 0.49050),
    float3(0.70006, -0.54227, 0.09884),
    float3(0.49345, -0.62469, 0.45635),
    float3(-0.17438, -0.24207, 0.89628),
    float3(0.76171, 0.32293, 0.51037)
};
float SsaoBonePassLocal(float2 uv, float3 viewPos, float3 viewNrm, float2 noiseScale) {
    float3 rv = gNoise.Sample(gPointWrap, uv * noiseScale).xyz * 2.0 - 1.0;
    float3 t = normalize(rv - viewNrm * dot(rv, viewNrm));
    float3x3 tbn = float3x3(t, cross(viewNrm, t), viewNrm);
    float occ = 0.0;
    [unroll]
    for (int i = 0; i < 64; ++i) {
        float3 sp = viewPos + mul(kSsaoKernelBonePassLocal[i], tbn) * 1.0;
        float4 pp = mul(gProj, float4(sp, 1.0));
        float2 suv = pp.xy / pp.w * float2(0.5, -0.5) + 0.5;
        float d = gLinearDepth.SampleLevel(gPointClamp, suv, 0);
        occ += (d <= sp.z - 0.02 ? 1.0 : 0.0) * smoothstep(0.0, 1.0, 0.5 / abs(viewPos.z - d));
    }
    return 1.0 - occ / 64.0;
}

float3 KarisFramePassStable(float3 c) { return c / (1.0 + dot(c, float3(0.2126, 0.7152, 0.0722))); }
float3 DownFramePassStable(Texture2D src, SamplerState s, float2 uv, float2 texel) {
    float3 a = src.Sample(s, uv + texel * float2(-2, -2)).rgb, b = src.Sample(s, uv + texel * float2(0, -2)).rgb, c = src.Sample(s, uv + texel * float2(2, -2)).rgb;
    float3 d = src.Sample(s, uv + texel * float2(-1, -1)).rgb, e = src.Sample(s, uv + texel * float2(1, -1)).rgb;
    float3 f = src.Sample(s, uv + texel * float2(-2, 0)).rgb, g = src.Sample(s, uv).rgb, h = src.Sample(s, uv + texel * float2(2, 0)).rgb;
    float3 i = src.Sample(s, uv + texel * float2(-1, 1)).rgb, j = src.Sample(s, uv + texel * float2(1, 1)).rgb;
    float3 k = src.Sample(s, uv + texel * float2(-2, 2)).rgb, l = src.Sample(s, uv + texel * float2(0, 2)).rgb, m = src.Sample(s, uv + texel * float2(2, 2)).rgb;
    float3 g0 = KarisFramePassStable((a + b + f + g) * 0.25), g1 = KarisFramePassStable((b + c + g + h) * 0.25), g2 = KarisFramePassStable((f + g + k + l) * 0.25), g3 = KarisFramePassStable((g + h + l + m) * 0.25), g4 = KarisFramePassStable((d + e + i + j) * 0.25);
    return g0 * 0.125 + g1 * 0.125 + g2 * 0.125 + g3 * 0.125 + g4 * 0.5;
}
float3 UpFramePassStable(Texture2D src, SamplerState s, float2 uv, float2 texel, float radius) {
    float4 o = texel.xyxy * float4(1, 1, -1, 0) * radius;
    float3 sum = src.Sample(s, uv - o.xy).rgb + 2 * src.Sample(s, uv - o.wy).rgb + src.Sample(s, uv + o.zy).rgb;
    sum += 2 * src.Sample(s, uv - o.xw).rgb + 4 * src.Sample(s, uv).rgb + 2 * src.Sample(s, uv + o.xw).rgb;
    sum += src.Sample(s, uv - o.zy).rgb + 2 * src.Sample(s, uv + o.wy).rgb + src.Sample(s, uv + o.xy).rgb;
    return sum * (1.0 / 16.0) * 1.02;
}

static const float3 kSsaoKernelSlotPassMt[16] = {
    float3(-0.03650, 0.09041, 0.02222),
    float3(0.06943, 0.06634, 0.03866),
    float3(-0.05919, 0.07753, 0.05913),
    float3(0.09769, 0.03050, 0.08280),
    float3(-0.00837, -0.11839, 0.10163),
    float3(-0.18347, 0.01176, 0.03879),
    float3(-0.15194, 0.13019, 0.10629),
    float3(0.06786, 0.22037, 0.14478),
    float3(0.18130, -0.06618, 0.26149),
    float3(-0.24512, 0.21963, 0.19931),
    float3(-0.39742, 0.04839, 0.20886),
    float3(-0.28146, 0.09681, 0.43295),
    float3(0.21765, 0.31926, 0.46716),
    float3(-0.37508, 0.47996, 0.33284),
    float3(-0.35825, 0.17933, 0.67979),
    float3(0.11056, -0.71369, 0.52186)
};
float SsaoSlotPassMt(float2 uv, float3 viewPos, float3 viewNrm, float2 noiseScale) {
    float3 rv = gNoise.Sample(gPointWrap, uv * noiseScale).xyz * 2.0 - 1.0;
    float3 t = normalize(rv - viewNrm * dot(rv, viewNrm));
    float3x3 tbn = float3x3(t, cross(viewNrm, t), viewNrm);
    float occ = 0.0;
    [unroll]
    for (int i = 0; i < 16; ++i) {
        float3 sp = viewPos + mul(kSsaoKernelSlotPassMt[i], tbn) * 0.4;
        float4 pp = mul(gProj, float4(sp, 1.0));
        float2 suv = pp.xy / pp.w * float2(0.5, -0.5) + 0.5;
        float d = gLinearDepth.SampleLevel(gPointClamp, suv, 0);
        occ += (d <= sp.z - 0.02 ? 1.0 : 0.0) * smoothstep(0.0, 1.0, 0.75 / abs(viewPos.z - d));
    }
    return 1.0 - occ / 16.0;
}

struct LanePassOut {
    float4 Albedo   : SV_Target0;
    float4 Normal   : SV_Target1;
    float4 Material : SV_Target2;
    float2 Velocity : SV_Target3;
};
float2 OctWrapLanePass(float2 v) { return (1.0 - abs(v.yx)) * float2(v.x >= 0 ? 1 : -1, v.y >= 0 ? 1 : -1); }
float2 OctEncodeLanePass(float3 n) {
    n /= (abs(n.x) + abs(n.y) + abs(n.z));
    n.xy = n.z >= 0 ? n.xy : OctWrapLanePass(n.xy);
    return n.xy * 0.5 + 0.5;
}
LanePassOut MainLanePass(float4 pos : SV_Position, float3 nrm : NORMAL, float2 uv : TEXCOORD0, float4 curClip : TEXCOORD1, float4 prevClip : TEXCOORD2) {
    LanePassOut o;
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(2.0, 4.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 1.05, albedo.a);
    o.Normal = float4(OctEncodeLanePass(n), saturate(gRoughnessScale * 1.1), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.25, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
    return o;
}

static const float2 kPoisson3C44[16] = {
    float2(-0.61924, -0.21867), float2(0.97055, -0.11002), float2(-0.59115, 0.14794),
    float2(0.65468, 0.39638), float2(0.76565, 0.20447), float2(-0.23221, -0.54143),
    float2(0.63898, -0.21899), float2(-0.33324, -0.06016), float2(0.35093, -0.43463),
    float2(-0.73658, 0.00490), float2(-0.87891, 0.28851), float2(-0.49821, -0.17463),
    float2(0.00181, 0.59583), float2(0.05841, -0.24430), float2(-0.19313, -0.02976),
    float2(-0.43536, 0.62047)
};

struct RegionPassOut {
    float4 Albedo   : SV_Target0;
    float4 Normal   : SV_Target1;
    float4 Material : SV_Target2;
    float2 Velocity : SV_Target3;
};
float2 OctWrapRegionPass(float2 v) { return (1.0 - abs(v.yx)) * float2(v.x >= 0 ? 1 : -1, v.y >= 0 ? 1 : -1); }
float2 OctEncodeRegionPass(float3 n) {
    n /= (abs(n.x) + abs(n.y) + abs(n.z));
    n.xy = n.z >= 0 ? n.xy : OctWrapRegionPass(n.xy);
    return n.xy * 0.5 + 0.5;
}
RegionPassOut MainRegionPass(float4 pos : SV_Position, float3 nrm : NORMAL, float2 uv : TEXCOORD0, float4 curClip : TEXCOORD1, float4 prevClip : TEXCOORD2) {
    RegionPassOut o;
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(2.0, 2.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 1.05, albedo.a);
    o.Normal = float4(OctEncodeRegionPass(n), saturate(gRoughnessScale * 0.9), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.0, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
    return o;
}

