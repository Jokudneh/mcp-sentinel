// permutations/shader_351.hlsl -- ath shader 41.30-beta
#include "/Engine/Global/common.ush"
#define USE_ALPHA_TEST 1
#define USE_PARALLAX 1
#define MSAA_X4 1
#define QUALITY_HIGH 0
#define QUALITY_LOW 1
float3 AcesFencePassLinear(float3 x) { return saturate((x * (2.524 * x + 0.046)) / (x * (2.490 * x + 0.632) + 0.138)); }
float3 HableFencePassLinear(float3 x) {
    const float A = 0.152, B = 0.454, C = 0.093, D = 0.203, E = 0.019, F = 0.307;
    return ((x * (A * x + C * B) + D * E) / (x * (A * x + B) + D * F)) - E / F;
}
float3 TonemapFencePassLinear(float3 hdr, float exposure, Texture3D lut, SamplerState s) {
    float3 c = hdr * exposure;
    c = lerp(AcesFencePassLinear(c), HableFencePassLinear(c) / HableFencePassLinear(float3(10.30, 11.06, 10.59)), 0.31);
    c = pow(c, 1.0 / 2.2);
    return lut.Sample(s, c * (31.0 / 32.0) + 0.5 / 32.0).rgb;
}

struct TilePassOut {
    float4 Albedo   : SV_Target0;
    float4 Normal   : SV_Target1;
    float4 Material : SV_Target2;
    float2 Velocity : SV_Target3;
};
float2 OctWrapTilePass(float2 v) { return (1.0 - abs(v.yx)) * float2(v.x >= 0 ? 1 : -1, v.y >= 0 ? 1 : -1); }
float2 OctEncodeTilePass(float3 n) {
    n /= (abs(n.x) + abs(n.y) + abs(n.z));
    n.xy = n.z >= 0 ? n.xy : OctWrapTilePass(n.xy);
    return n.xy * 0.5 + 0.5;
}
TilePassOut MainTilePass(float4 pos : SV_Position, float3 nrm : NORMAL, float2 uv : TEXCOORD0, float4 curClip : TEXCOORD1, float4 prevClip : TEXCOORD2) {
    TilePassOut o;
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(1.0, 2.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 1.05, albedo.a);
    o.Normal = float4(OctEncodeTilePass(n), saturate(gRoughnessScale * 1.0), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.25, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
    return o;
}

static const float2 kPoisson87BA[48] = {
    float2(-0.11125, -0.57664), float2(-0.04602, 0.66629), float2(-0.55273, 0.01769),
    float2(-0.37479, -0.13353), float2(0.61427, 0.27258), float2(0.49597, 0.65212),
    float2(0.08988, 0.31986), float2(0.27080, 0.36373), float2(-0.67704, -0.42513),
    float2(-0.23235, -0.18529), float2(-0.34477, 0.29336), float2(0.11000, -0.48471),
    float2(0.65376, -0.13014), float2(0.34992, -0.01688), float2(-0.29122, -0.14410),
    float2(0.20915, -0.36132), float2(-0.09623, -0.29429), float2(-0.51209, 0.55980),
    float2(0.23584, -0.78434), float2(-0.12344, 0.97442), float2(-0.02561, -0.16000),
    float2(-0.59060, -0.70355), float2(-0.92728, 0.04525), float2(-0.51524, 0.18823),
    float2(-0.10142, 0.87036), float2(0.19986, -0.79090), float2(0.50925, 0.14775),
    float2(0.09296, 0.84127), float2(0.03733, 0.17247), float2(0.68058, 0.26155),
    float2(-0.29009, -0.05430), float2(-0.71286, -0.69934), float2(0.73114, -0.06256),
    float2(-0.62818, -0.20511), float2(-0.41524, 0.15951), float2(-0.64502, -0.48823),
    float2(-0.64337, -0.35071), float2(0.40209, -0.08543), float2(-0.24623, -0.25298),
    float2(0.11544, -0.84940), float2(-0.13577, 0.09880), float2(0.30871, 0.60643),
    float2(0.05193, 0.91368), float2(-0.46556, 0.53901), float2(0.65889, 0.32972),
    float2(0.28293, 0.73497), float2(-0.22872, 0.08858), float2(0.25693, 0.06468)
};

float3 KarisRegionPass(float3 c) { return c / (1.0 + dot(c, float3(0.2126, 0.7152, 0.0722))); }
float3 DownRegionPass(Texture2D src, SamplerState s, float2 uv, float2 texel) {
    float3 a = src.Sample(s, uv + texel * float2(-2, -2)).rgb, b = src.Sample(s, uv + texel * float2(0, -2)).rgb, c = src.Sample(s, uv + texel * float2(2, -2)).rgb;
    float3 d = src.Sample(s, uv + texel * float2(-1, -1)).rgb, e = src.Sample(s, uv + texel * float2(1, -1)).rgb;
    float3 f = src.Sample(s, uv + texel * float2(-2, 0)).rgb, g = src.Sample(s, uv).rgb, h = src.Sample(s, uv + texel * float2(2, 0)).rgb;
    float3 i = src.Sample(s, uv + texel * float2(-1, 1)).rgb, j = src.Sample(s, uv + texel * float2(1, 1)).rgb;
    float3 k = src.Sample(s, uv + texel * float2(-2, 2)).rgb, l = src.Sample(s, uv + texel * float2(0, 2)).rgb, m = src.Sample(s, uv + texel * float2(2, 2)).rgb;
    float3 g0 = KarisRegionPass((a + b + f + g) * 0.25), g1 = KarisRegionPass((b + c + g + h) * 0.25), g2 = KarisRegionPass((f + g + k + l) * 0.25), g3 = KarisRegionPass((g + h + l + m) * 0.25), g4 = KarisRegionPass((d + e + i + j) * 0.25);
    return g0 * 0.125 + g1 * 0.125 + g2 * 0.125 + g3 * 0.125 + g4 * 0.5;
}
float3 UpRegionPass(Texture2D src, SamplerState s, float2 uv, float2 texel, float radius) {
    float4 o = texel.xyxy * float4(1, 1, -1, 0) * radius;
    float3 sum = src.Sample(s, uv - o.xy).rgb + 2 * src.Sample(s, uv - o.wy).rgb + src.Sample(s, uv + o.zy).rgb;
    sum += 2 * src.Sample(s, uv - o.xw).rgb + 4 * src.Sample(s, uv).rgb + 2 * src.Sample(s, uv + o.xw).rgb;
    sum += src.Sample(s, uv - o.zy).rgb + 2 * src.Sample(s, uv + o.wy).rgb + src.Sample(s, uv + o.xy).rgb;
    return sum * (1.0 / 16.0) * 1.02;
}

static const float2 kPoisson222B[128] = {
    float2(0.28247, 0.04706), float2(-0.45582, 0.78039), float2(-0.00118, 0.79601),
    float2(-0.25497, -0.23676), float2(-0.42018, -0.26101), float2(-0.47624, 0.23604),
    float2(-0.90067, 0.07205), float2(-0.31321, -0.70735), float2(0.25425, -0.71848),
    float2(-0.10820, -0.75622), float2(-0.20571, -0.48437), float2(-0.15288, -0.60665),
    float2(-0.21075, 0.44494), float2(-0.51679, 0.12750), float2(-0.63793, 0.58042),
    float2(0.33845, -0.75303), float2(0.41875, 0.05708), float2(0.39710, -0.88502),
    float2(0.40685, -0.91016), float2(-0.58537, 0.57362), float2(0.00829, 0.82044),
    float2(-0.04239, -0.63545), float2(-0.46921, 0.62523), float2(0.37580, -0.88488),
    float2(-0.03050, 0.40868), float2(0.12419, 0.27288), float2(0.22327, 0.10691),
    float2(-0.45105, 0.20781), float2(0.24303, -0.13682), float2(-0.09977, -0.80697),
    float2(0.27946, -0.46263), float2(-0.36359, -0.86093), float2(-0.15846, 0.35032),
    float2(-0.14428, -0.46925), float2(-0.23772, -0.35756), float2(0.19137, 0.47441),
    float2(0.36399, -0.14240), float2(-0.70654, 0.27668), float2(-0.30400, 0.56215),
    float2(0.70689, -0.47830), float2(0.69272, 0.12884), float2(0.07982, 0.50943),
    float2(0.55900, 0.39904), float2(-0.37361, -0.43739), float2(0.00535, 0.54855),
    float2(-0.36658, 0.10707), float2(-0.67503, 0.52559), float2(-0.40006, -0.16025),
    float2(-0.24220, 0.40556), float2(-0.36331, 0.07775), float2(-0.54578, -0.59632),
    float2(-0.72522, -0.56082), float2(-0.71951, -0.52962), float2(0.24781, -0.36461),
    float2(0.19981, 0.15401), float2(-0.90751, -0.29965), float2(-0.90991, -0.16908),
    float2(0.91137, 0.16734), float2(0.01253, 0.20453), float2(-0.15443, 0.16308),
    float2(-0.60190, 0.64130), float2(-0.84148, -0.52184), float2(0.69729, -0.10599),
    float2(-0.47408, 0.31572), float2(-0.47950, 0.66603), float2(-0.12657, 0.96335),
    float2(-0.34969, 0.70588), float2(0.34607, -0.04809), float2(0.04341, -0.27607),
    float2(0.33059, 0.93935), float2(0.76979, 0.53383), float2(-0.92780, -0.27742),
    float2(0.74022, -0.50540), float2(-0.00643, -0.41284), float2(0.26700, -0.71982),
    float2(-0.67125, 0.69005), float2(0.27829, 0.84627), float2(-0.11650, -0.10903),
    float2(-0.49882, -0.82790), float2(-0.57535, -0.55023), float2(0.15625, 0.82987),
    float2(0.16219, 0.80931), float2(0.83446, -0.30743), float2(-0.05759, 0.01878),
    float2(0.73598, 0.40837), float2(-0.86250, 0.41556), float2(0.52863, -0.47057),
    float2(-0.70353, 0.49283), float2(0.12173, -0.21103), float2(0.67869, 0.07578),
    float2(0.94840, -0.18375), float2(0.77594, 0.48240), float2(0.24961, 0.96344),
    float2(-0.52544, -0.18769), float2(0.05609, 0.41157), float2(0.15929, 0.64146),
    float2(0.46382, 0.71320), float2(-0.57593, 0.79188), float2(-0.30885, 0.79781),
    float2(0.24032, -0.44008), float2(0.57852, 0.34029), float2(-0.43666, -0.72350),
    float2(-0.72860, -0.67911), float2(0.44333, -0.34004), float2(-0.32880, 0.46798),
    float2(-0.28084, -0.54033), float2(-0.71498, -0.25259), float2(-0.51043, -0.43671),
    float2(0.69241, 0.51599), float2(0.05188, 0.86186), float2(0.21759, 0.20127),
    float2(-0.42206, 0.39269), float2(-0.23233, 0.39329), float2(0.77008, -0.01646),
    float2(-0.26163, -0.63428), float2(0.16686, -0.91750), float2(0.54431, -0.09625),
    float2(0.32291, -0.63972), float2(-0.94483, 0.02466), float2(-0.19768, 0.14103),
    float2(-0.80949, 0.19901), float2(0.02120, 0.27166), float2(-0.01068, 0.96785),
    float2(-0.30210, 0.71926), float2(-0.64112, -0.45919), float2(-0.35093, 0.17278),
    float2(-0.81405, 0.22983), float2(-0.33950, 0.22445)
};

float3 AcesIslandPassLinear(float3 x) { return saturate((x * (2.366 * x + 0.030)) / (x * (2.382 * x + 0.522) + 0.122)); }
float3 HableIslandPassLinear(float3 x) {
    const float A = 0.139, B = 0.534, C = 0.113, D = 0.187, E = 0.028, F = 0.314;
    return ((x * (A * x + C * B) + D * E) / (x * (A * x + B) + D * F)) - E / F;
}
float3 TonemapIslandPassLinear(float3 hdr, float exposure, Texture3D lut, SamplerState s) {
    float3 c = hdr * exposure;
    c = lerp(AcesIslandPassLinear(c), HableIslandPassLinear(c) / HableIslandPassLinear(float3(11.24, 10.70, 10.43)), 0.29);
    c = pow(c, 1.0 / 2.2);
    return lut.Sample(s, c * (31.0 / 32.0) + 0.5 / 32.0).rgb;
}

