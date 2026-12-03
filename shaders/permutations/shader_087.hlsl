// permutations/shader_087.hlsl -- ath shader 41.30-beta
#include "/Engine/Global/common.ush"
#define QUALITY_HIGH 1
#define USE_BLOOM 0
#define USE_SSAO 0
#define USE_PARALLAX 1
#define MSAA_X4 1
struct HandlePassOut {
    float4 Albedo   : SV_Target0;
    float4 Normal   : SV_Target1;
    float4 Material : SV_Target2;
    float2 Velocity : SV_Target3;
};
float2 OctWrapHandlePass(float2 v) { return (1.0 - abs(v.yx)) * float2(v.x >= 0 ? 1 : -1, v.y >= 0 ? 1 : -1); }
float2 OctEncodeHandlePass(float3 n) {
    n /= (abs(n.x) + abs(n.y) + abs(n.z));
    n.xy = n.z >= 0 ? n.xy : OctWrapHandlePass(n.xy);
    return n.xy * 0.5 + 0.5;
}
HandlePassOut MainHandlePass(float4 pos : SV_Position, float3 nrm : NORMAL, float2 uv : TEXCOORD0, float4 curClip : TEXCOORD1, float4 prevClip : TEXCOORD2) {
    HandlePassOut o;
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(4.0, 1.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 0.98, albedo.a);
    o.Normal = float4(OctEncodeHandlePass(n), saturate(gRoughnessScale * 1.1), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.0, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
    return o;
}

static const float2 kPoisson1C2D[128] = {
    float2(-0.80939, 0.25292), float2(0.52063, -0.70897), float2(-0.03845, 0.44137),
    float2(0.13005, 0.11962), float2(-0.13681, 0.88727), float2(0.61236, -0.02664),
    float2(0.90020, -0.27567), float2(0.14120, 0.63681), float2(-0.14778, 0.75177),
    float2(-0.01689, -0.25699), float2(0.04620, 0.71051), float2(-0.14041, -0.20217),
    float2(-0.73464, -0.62908), float2(-0.03451, -0.19985), float2(0.66112, 0.12520),
    float2(0.21960, 0.88024), float2(0.46511, -0.71859), float2(-0.46782, -0.27492),
    float2(-0.00928, -0.11035), float2(-0.34235, 0.67801), float2(-0.10492, 0.81074),
    float2(0.37819, 0.26570), float2(-0.47459, -0.42911), float2(0.59107, 0.56885),
    float2(0.73986, -0.25863), float2(0.51872, -0.58158), float2(0.22970, 0.24253),
    float2(-0.60791, -0.17464), float2(-0.54686, -0.48183), float2(-0.37153, 0.41074),
    float2(0.04370, -0.61702), float2(-0.18873, -0.45708), float2(0.42524, -0.89402),
    float2(-0.19397, 0.38686), float2(-0.55594, 0.80861), float2(-0.18481, -0.98154),
    float2(-0.18782, -0.84694), float2(-0.48141, -0.40850), float2(0.16632, 0.89416),
    float2(0.16721, -0.18212), float2(0.16585, -0.13559), float2(-0.60120, -0.10779),
    float2(-0.62082, 0.51689), float2(-0.15295, 0.75661), float2(-0.54236, -0.67458),
    float2(-0.07177, 0.96955), float2(-0.13008, -0.59901), float2(0.33318, 0.77812),
    float2(0.59209, -0.36212), float2(-0.25186, -0.69004), float2(-0.69870, 0.50249),
    float2(-0.28751, -0.11393), float2(0.06736, -0.73654), float2(-0.57155, -0.58360),
    float2(-0.30705, -0.28630), float2(0.09138, 0.32098), float2(-0.43469, -0.32695),
    float2(-0.32412, -0.83297), float2(0.27041, -0.63724), float2(-0.75740, 0.09830),
    float2(0.38785, -0.06470), float2(0.22893, 0.83237), float2(0.19387, -0.83778),
    float2(0.51784, 0.29962), float2(-0.41955, -0.08525), float2(0.85811, -0.04904),
    float2(0.86274, -0.18637), float2(0.87414, -0.47762), float2(0.14707, -0.11354),
    float2(0.49853, 0.85731), float2(-0.38819, 0.90951), float2(0.03705, -0.78422),
    float2(0.92485, -0.28207), float2(0.01168, 0.68549), float2(-0.28195, -0.52909),
    float2(0.53716, 0.50792), float2(-0.84844, 0.13845), float2(-0.28844, -0.36879),
    float2(-0.93140, 0.32433), float2(-0.77295, 0.03349), float2(0.08445, 0.96028),
    float2(0.27250, 0.26882), float2(-0.23469, 0.36334), float2(0.21154, 0.64102),
    float2(0.35497, -0.79466), float2(0.20205, -0.26962), float2(-0.00959, 0.00059),
    float2(0.82443, -0.28726), float2(0.00660, -0.05352), float2(-0.64371, -0.35424),
    float2(0.05509, 0.87984), float2(-0.63541, -0.58415), float2(-0.55317, 0.61452),
    float2(-0.57100, -0.68326), float2(0.48310, 0.51225), float2(0.40263, -0.42259),
    float2(0.40505, -0.34945), float2(-0.48206, -0.02235), float2(0.76554, -0.15409),
    float2(-0.30428, 0.33675), float2(0.28630, -0.61788), float2(-0.45372, 0.80276),
    float2(0.03566, -0.54349), float2(0.54178, -0.19083), float2(-0.28474, 0.57061),
    float2(0.96780, 0.01201), float2(-0.10977, 0.32754), float2(-0.04569, -0.07613),
    float2(0.09216, 0.45807), float2(-0.44011, 0.19024), float2(-0.45624, -0.87351),
    float2(-0.46217, 0.67710), float2(-0.23637, 0.16967), float2(-0.49494, -0.56539),
    float2(0.86460, -0.41018), float2(-0.84482, -0.13009), float2(0.37639, -0.10985),
    float2(0.66230, 0.59867), float2(0.53832, -0.55052), float2(0.17688, -0.71748),
    float2(-0.53195, -0.16579), float2(0.48419, 0.78902), float2(0.62295, -0.65313),
    float2(0.58815, -0.73657), float2(-0.32153, -0.43683), float2(0.94927, -0.08803),
    float2(-0.22677, 0.60332), float2(0.71326, 0.29222)
};

float3 AcesLanePass(float3 x) { return saturate((x * (2.506 * x + 0.015)) / (x * (2.354 * x + 0.613) + 0.146)); }
float3 HableLanePass(float3 x) {
    const float A = 0.164, B = 0.523, C = 0.083, D = 0.195, E = 0.016, F = 0.312;
    return ((x * (A * x + C * B) + D * E) / (x * (A * x + B) + D * F)) - E / F;
}
float3 TonemapLanePass(float3 hdr, float exposure, Texture3D lut, SamplerState s) {
    float3 c = hdr * exposure;
    c = lerp(AcesLanePass(c), HableLanePass(c) / HableLanePass(float3(11.24, 11.71, 11.02)), 0.30);
    c = pow(c, 1.0 / 2.2);
    return lut.Sample(s, c * (31.0 / 32.0) + 0.5 / 32.0).rgb;
}

struct VsOutTokenPassMt { float4 pos : SV_Position; float2 uv : TEXCOORD0; };
VsOutTokenPassMt FullscreenTokenPassMt(uint id : SV_VertexID) {
    VsOutTokenPassMt o;
    o.uv = float2((id << 1) & 2, id & 2);
    o.pos = float4(o.uv * float2(2, -2) + float2(-1, 1), 1, 1);
    return o;
}

static const float2 kPoissonE3FB[48] = {
    float2(0.31608, -0.58734), float2(-0.81795, 0.45583), float2(-0.95002, -0.15097),
    float2(-0.15956, -0.14606), float2(0.08834, 0.62568), float2(0.01648, -0.55536),
    float2(-0.63255, 0.58441), float2(-0.60708, -0.27626), float2(0.34497, -0.44867),
    float2(0.26544, -0.06746), float2(0.09445, 0.68768), float2(0.49391, -0.04608),
    float2(-0.58245, -0.21022), float2(0.15571, 0.55167), float2(-0.52570, -0.50336),
    float2(0.73723, 0.31632), float2(0.60799, 0.68018), float2(0.14127, 0.61208),
    float2(-0.71810, -0.18924), float2(-0.57396, -0.73541), float2(0.31558, -0.07107),
    float2(-0.18744, -0.64921), float2(0.64500, -0.06330), float2(0.21776, 0.54641),
    float2(-0.88590, -0.32056), float2(0.48470, -0.13563), float2(-0.01801, 0.80450),
    float2(-0.84481, 0.13221), float2(-0.76621, -0.12472), float2(0.17272, -0.55532),
    float2(0.30416, -0.70318), float2(0.12484, 0.11096), float2(-0.90177, -0.42548),
    float2(0.07414, 0.43648), float2(0.68488, -0.34974), float2(-0.25349, 0.84489),
    float2(0.18049, 0.64266), float2(0.13975, -0.03012), float2(0.54673, -0.11432),
    float2(0.14887, -0.05107), float2(0.21604, -0.41322), float2(0.11586, 0.72126),
    float2(-0.39645, -0.14918), float2(-0.07050, -0.85407), float2(-0.28483, 0.48193),
    float2(0.33119, 0.90515), float2(-0.51421, -0.82069), float2(0.90481, -0.06706)
};

float3 AcesContactPassLinear(float3 x) { return saturate((x * (2.409 * x + 0.040)) / (x * (2.441 * x + 0.583) + 0.133)); }
float3 HableContactPassLinear(float3 x) {
    const float A = 0.159, B = 0.498, C = 0.115, D = 0.192, E = 0.016, F = 0.285;
    return ((x * (A * x + C * B) + D * E) / (x * (A * x + B) + D * F)) - E / F;
}
float3 TonemapContactPassLinear(float3 hdr, float exposure, Texture3D lut, SamplerState s) {
    float3 c = hdr * exposure;
    c = lerp(AcesContactPassLinear(c), HableContactPassLinear(c) / HableContactPassLinear(float3(10.08, 11.35, 10.84)), 0.45);
    c = pow(c, 1.0 / 2.2);
    return lut.Sample(s, c * (31.0 / 32.0) + 0.5 / 32.0).rgb;
}

static const float2 kPoissonF94F[128] = {
    float2(0.30676, -0.32681), float2(-0.21277, 0.79545), float2(-0.46324, 0.54820),
    float2(0.68238, 0.41587), float2(-0.57490, -0.36191), float2(-0.27706, 0.12320),
    float2(0.48478, 0.53334), float2(0.41598, 0.27363), float2(0.13887, 0.20609),
    float2(-0.06275, -0.00333), float2(-0.13869, 0.56873), float2(-0.78831, 0.57900),
    float2(-0.84206, -0.12855), float2(0.25313, -0.89408), float2(0.37833, 0.39692),
    float2(-0.18241, 0.55027), float2(-0.13329, 0.73533), float2(0.14718, 0.59179),
    float2(0.93461, 0.33433), float2(-0.61028, -0.44061), float2(0.33376, -0.27718),
    float2(-0.76991, 0.13895), float2(0.62977, 0.11150), float2(-0.34077, 0.85649),
    float2(-0.77278, -0.22751), float2(0.33038, 0.49761), float2(-0.54277, -0.38172),
    float2(-0.00352, -0.52577), float2(-0.55953, 0.14270), float2(-0.26995, -0.87007),
    float2(-0.93245, 0.01501), float2(0.27159, -0.53357), float2(0.29697, 0.09018),
    float2(-0.79479, 0.38257), float2(0.20210, 0.35954), float2(0.50242, -0.40255),
    float2(-0.20866, -0.89296), float2(-0.21335, -0.70237), float2(-0.75817, -0.13174),
    float2(-0.25248, 0.46840), float2(0.24293, -0.42496), float2(0.60828, -0.10463),
    float2(-0.28468, -0.68295), float2(-0.57918, 0.37588), float2(0.48381, 0.19421),
    float2(0.25655, -0.78987), float2(0.26165, -0.40118), float2(0.66417, -0.34881),
    float2(-0.41913, -0.33331), float2(0.30294, 0.02914), float2(-0.36973, -0.82549),
    float2(-0.15813, 0.66793), float2(-0.05541, 0.94564), float2(0.68579, 0.32164),
    float2(-0.52983, 0.07860), float2(-0.35058, -0.03282), float2(0.10727, 0.92541),
    float2(0.42786, 0.62363), float2(0.41612, -0.07507), float2(-0.81885, 0.51398),
    float2(-0.61584, -0.51435), float2(0.06163, 0.57369), float2(-0.15024, 0.95923),
    float2(0.04746, -0.84552), float2(0.20811, -0.79276), float2(-0.08952, 0.91780),
    float2(0.40367, 0.90958), float2(0.66076, -0.73461), float2(0.49200, -0.27614),
    float2(0.52712, 0.58322), float2(-0.05510, 0.60241), float2(-0.28076, -0.76197),
    float2(0.57147, -0.56906), float2(0.86941, 0.40762), float2(-0.23813, 0.14469),
    float2(-0.02020, 0.84923), float2(0.47198, 0.10740), float2(0.15268, -0.39805),
    float2(0.17679, 0.26451), float2(0.05043, 0.87148), float2(0.03018, -0.69673),
    float2(-0.68681, 0.08180), float2(-0.70718, 0.04335), float2(-0.89010, -0.36048),
    float2(-0.10597, 0.25433), float2(0.88990, 0.05228), float2(-0.69793, 0.68773),
    float2(0.58314, -0.53253), float2(-0.97917, 0.03829), float2(-0.44760, 0.78072),
    float2(-0.00289, -0.90756), float2(0.41091, -0.55631), float2(-0.44563, -0.36459),
    float2(-0.14509, -0.84269), float2(-0.87786, -0.28167), float2(-0.36871, -0.47315),
    float2(-0.27080, -0.34287), float2(0.33996, 0.71710), float2(0.50719, 0.15083),
    float2(-0.48621, -0.84376), float2(-0.86195, -0.27635), float2(0.09888, 0.01678),
    float2(0.04394, 0.44720), float2(0.19940, -0.46711), float2(0.22901, -0.70687),
    float2(-0.24069, -0.73061), float2(0.53054, 0.52534), float2(0.06468, 0.97238),
    float2(-0.13864, -0.88060), float2(0.03777, 0.49410), float2(0.59631, -0.77893),
    float2(0.54945, -0.23290), float2(0.74896, 0.32254), float2(0.04467, 0.91470),
    float2(0.24812, -0.38957), float2(0.24540, 0.84703), float2(0.51326, 0.17343),
    float2(-0.03863, -0.42507), float2(-0.42505, -0.70319), float2(-0.11132, -0.21217),
    float2(0.93954, -0.26334), float2(0.72083, -0.33152), float2(-0.56756, 0.64128),
    float2(-0.01210, 0.21274), float2(0.15644, 0.49214), float2(0.68307, -0.24360),
    float2(-0.58475, 0.76121), float2(0.33267, -0.61135)
};

static const float2 kPoisson8DE8[24] = {
    float2(-0.33750, 0.50945), float2(0.09714, -0.05408), float2(0.72201, -0.68739),
    float2(0.58008, 0.47780), float2(-0.63950, 0.71650), float2(-0.23639, 0.14181),
    float2(-0.03227, -0.23734), float2(-0.32512, 0.89760), float2(0.48056, 0.45265),
    float2(0.91919, -0.14702), float2(0.89452, 0.08394), float2(-0.03746, -0.62204),
    float2(-0.04941, 0.50739), float2(0.32366, -0.47448), float2(-0.74184, -0.33040),
    float2(0.85384, 0.11020), float2(0.10165, 0.12364), float2(-0.61223, 0.75006),
    float2(-0.62872, -0.76222), float2(0.35190, -0.33360), float2(-0.26423, -0.88095),
    float2(-0.21935, 0.37417), float2(0.48546, -0.20438), float2(0.66288, 0.15347)
};

float3 KarisGlyphPass(float3 c) { return c / (1.0 + dot(c, float3(0.2126, 0.7152, 0.0722))); }
float3 DownGlyphPass(Texture2D src, SamplerState s, float2 uv, float2 texel) {
    float3 a = src.Sample(s, uv + texel * float2(-2, -2)).rgb, b = src.Sample(s, uv + texel * float2(0, -2)).rgb, c = src.Sample(s, uv + texel * float2(2, -2)).rgb;
    float3 d = src.Sample(s, uv + texel * float2(-1, -1)).rgb, e = src.Sample(s, uv + texel * float2(1, -1)).rgb;
    float3 f = src.Sample(s, uv + texel * float2(-2, 0)).rgb, g = src.Sample(s, uv).rgb, h = src.Sample(s, uv + texel * float2(2, 0)).rgb;
    float3 i = src.Sample(s, uv + texel * float2(-1, 1)).rgb, j = src.Sample(s, uv + texel * float2(1, 1)).rgb;
    float3 k = src.Sample(s, uv + texel * float2(-2, 2)).rgb, l = src.Sample(s, uv + texel * float2(0, 2)).rgb, m = src.Sample(s, uv + texel * float2(2, 2)).rgb;
    float3 g0 = KarisGlyphPass((a + b + f + g) * 0.25), g1 = KarisGlyphPass((b + c + g + h) * 0.25), g2 = KarisGlyphPass((f + g + k + l) * 0.25), g3 = KarisGlyphPass((g + h + l + m) * 0.25), g4 = KarisGlyphPass((d + e + i + j) * 0.25);
    return g0 * 0.125 + g1 * 0.125 + g2 * 0.125 + g3 * 0.125 + g4 * 0.5;
}
float3 UpGlyphPass(Texture2D src, SamplerState s, float2 uv, float2 texel, float radius) {
    float4 o = texel.xyxy * float4(1, 1, -1, 0) * radius;
    float3 sum = src.Sample(s, uv - o.xy).rgb + 2 * src.Sample(s, uv - o.wy).rgb + src.Sample(s, uv + o.zy).rgb;
    sum += 2 * src.Sample(s, uv - o.xw).rgb + 4 * src.Sample(s, uv).rgb + 2 * src.Sample(s, uv + o.xw).rgb;
    sum += src.Sample(s, uv - o.zy).rgb + 2 * src.Sample(s, uv + o.wy).rgb + src.Sample(s, uv + o.xy).rgb;
    return sum * (1.0 / 16.0) * 1.02;
}

static const float2 kPoisson68CA[96] = {
    float2(-0.73268, 0.51777), float2(-0.30912, 0.72371), float2(-0.48814, 0.06425),
    float2(0.47379, -0.08757), float2(-0.38621, 0.72775), float2(0.39535, -0.81051),
    float2(-0.03269, -0.32558), float2(0.53854, 0.72901), float2(-0.24837, 0.60267),
    float2(-0.26764, 0.49873), float2(-0.49018, -0.18986), float2(0.37183, 0.57336),
    float2(-0.57803, -0.41362), float2(-0.33336, -0.57780), float2(-0.22239, 0.92266),
    float2(0.34859, 0.00553), float2(-0.70947, 0.15475), float2(0.07081, 0.50529),
    float2(-0.41325, 0.86322), float2(-0.67682, -0.18024), float2(-0.09000, -0.31807),
    float2(-0.34520, -0.41088), float2(0.14628, -0.07635), float2(0.58137, 0.15619),
    float2(0.62991, -0.12244), float2(0.49371, 0.51790), float2(0.15074, 0.14819),
    float2(-0.58436, -0.78033), float2(0.10876, -0.38298), float2(0.07705, -0.77930),
    float2(0.68433, -0.35775), float2(-0.33624, -0.28556), float2(0.67612, 0.12107),
    float2(-0.83936, -0.00419), float2(0.04804, -0.02053), float2(-0.19491, 0.94677),
    float2(-0.05831, -0.70437), float2(-0.08245, 0.04865), float2(0.22490, 0.87868),
    float2(0.58166, 0.28626), float2(0.18621, 0.12120), float2(0.63095, 0.18567),
    float2(-0.05645, 0.87337), float2(0.28460, -0.14152), float2(-0.09311, -0.00832),
    float2(0.54490, 0.55404), float2(-0.20294, 0.95938), float2(0.30054, -0.40033),
    float2(0.02459, 0.45880), float2(-0.34591, -0.22241), float2(0.14482, -0.46789),
    float2(-0.59386, -0.41799), float2(0.87524, -0.27034), float2(0.79767, -0.00417),
    float2(0.42628, 0.03154), float2(-0.54244, 0.35905), float2(-0.60848, 0.10393),
    float2(0.47349, -0.64205), float2(-0.17977, 0.91824), float2(0.09048, 0.25902),
    float2(-0.84079, -0.20330), float2(0.47645, 0.30935), float2(-0.42138, -0.65413),
    float2(0.72959, -0.55739), float2(-0.08256, 0.57826), float2(-0.87714, 0.34924),
    float2(0.34322, -0.58969), float2(0.28657, 0.30776), float2(0.69231, -0.53770),
    float2(-0.03950, 0.75415), float2(-0.61731, 0.21111), float2(0.48275, 0.85846),
    float2(0.27100, 0.56518), float2(-0.62820, -0.04838), float2(-0.63168, 0.16253),
    float2(-0.40241, -0.14293), float2(0.07885, 0.11901), float2(-0.42719, -0.22137),
    float2(0.64016, -0.63464), float2(-0.16259, 0.77706), float2(0.60396, 0.35901),
    float2(0.37299, 0.56827), float2(-0.66225, 0.32621), float2(-0.99265, 0.01483),
    float2(0.28374, -0.77528), float2(0.14081, -0.04958), float2(-0.35600, 0.74496),
    float2(0.47180, -0.50247), float2(0.62589, 0.70549), float2(0.08663, 0.04117),
    float2(-0.38227, -0.13147), float2(0.17036, 0.43200), float2(-0.10074, 0.49941),
    float2(0.25592, 0.70260), float2(0.37890, 0.77270), float2(-0.87554, -0.07616)
};

static const float3 kSsaoKernelTilePass[48] = {
    float3(-0.04773, -0.05448, 0.06894),
    float3(0.02188, 0.03751, 0.09051),
    float3(-0.06866, 0.03257, 0.06738),
    float3(0.10187, -0.00363, 0.01804),
    float3(-0.06394, -0.02329, 0.08160),
    float3(-0.07803, 0.07352, 0.02356),
    float3(-0.04737, -0.07493, 0.07177),
    float3(-0.11448, -0.03023, 0.01325),
    float3(-0.04532, -0.09018, 0.07374),
    float3(-0.07638, 0.10320, 0.02908),
    float3(-0.09317, 0.03240, 0.09802),
    float3(-0.05010, -0.11468, 0.07762),
    float3(0.05365, 0.06370, 0.13220),
    float3(0.09327, -0.08718, 0.10613),
    float3(0.12567, -0.04509, 0.11554),
    float3(0.12103, -0.14312, 0.01304),
    float3(-0.10546, 0.12860, 0.11108),
    float3(0.09577, 0.13423, 0.13466),
    float3(-0.13473, 0.13942, 0.11722),
    float3(-0.16508, 0.14578, 0.09791),
    float3(-0.06267, -0.18359, 0.16742),
    float3(0.15680, 0.12936, 0.18113),
    float3(-0.16024, 0.15198, 0.18650),
    float3(-0.22039, -0.08404, 0.19595),
    float3(0.17397, -0.04260, 0.27119),
    float3(-0.05154, 0.19433, 0.27930),
    float3(0.09074, -0.22078, 0.27489),
    float3(-0.19292, -0.27670, 0.18511),
    float3(0.19984, -0.03568, 0.35189),
    float3(0.24739, -0.10882, 0.33254),
    float3(-0.27551, -0.08047, 0.34861),
    float3(0.38351, -0.23268, 0.15741),
    float3(-0.36649, 0.12334, 0.31698),
    float3(-0.06161, 0.09681, 0.51271),
    float3(0.46172, 0.02201, 0.30091),
    float3(-0.16173, 0.40610, 0.37896),
    float3(0.34033, -0.46048, 0.19917),
    float3(0.20904, -0.27967, 0.53011),
    float3(-0.04244, -0.49725, 0.43809),
    float3(-0.66070, -0.16071, 0.13955),
    float3(0.41232, 0.35800, 0.47692),
    float3(0.48679, -0.46670, 0.34312),
    float3(-0.39704, -0.44944, 0.51282),
    float3(0.24120, -0.74050, 0.26383),
    float3(-0.68697, 0.49080, 0.14267),
    float3(0.60524, 0.59150, 0.27878),
    float3(-0.63278, 0.31362, 0.59979),
    float3(0.30591, -0.88988, 0.20417)
};
float SsaoTilePass(float2 uv, float3 viewPos, float3 viewNrm, float2 noiseScale) {
    float3 rv = gNoise.Sample(gPointWrap, uv * noiseScale).xyz * 2.0 - 1.0;
    float3 t = normalize(rv - viewNrm * dot(rv, viewNrm));
    float3x3 tbn = float3x3(t, cross(viewNrm, t), viewNrm);
    float occ = 0.0;
    [unroll]
    for (int i = 0; i < 48; ++i) {
        float3 sp = viewPos + mul(kSsaoKernelTilePass[i], tbn) * 1.0;
        float4 pp = mul(gProj, float4(sp, 1.0));
        float2 suv = pp.xy / pp.w * float2(0.5, -0.5) + 0.5;
        float d = gLinearDepth.SampleLevel(gPointClamp, suv, 0);
        occ += (d <= sp.z - 0.025 ? 1.0 : 0.0) * smoothstep(0.0, 1.0, 1.0 / abs(viewPos.z - d));
    }
    return 1.0 - occ / 48.0;
}

float3 KarisInputPassDense(float3 c) { return c / (1.0 + dot(c, float3(0.2126, 0.7152, 0.0722))); }
float3 DownInputPassDense(Texture2D src, SamplerState s, float2 uv, float2 texel) {
    float3 a = src.Sample(s, uv + texel * float2(-2, -2)).rgb, b = src.Sample(s, uv + texel * float2(0, -2)).rgb, c = src.Sample(s, uv + texel * float2(2, -2)).rgb;
    float3 d = src.Sample(s, uv + texel * float2(-1, -1)).rgb, e = src.Sample(s, uv + texel * float2(1, -1)).rgb;
    float3 f = src.Sample(s, uv + texel * float2(-2, 0)).rgb, g = src.Sample(s, uv).rgb, h = src.Sample(s, uv + texel * float2(2, 0)).rgb;
    float3 i = src.Sample(s, uv + texel * float2(-1, 1)).rgb, j = src.Sample(s, uv + texel * float2(1, 1)).rgb;
    float3 k = src.Sample(s, uv + texel * float2(-2, 2)).rgb, l = src.Sample(s, uv + texel * float2(0, 2)).rgb, m = src.Sample(s, uv + texel * float2(2, 2)).rgb;
    float3 g0 = KarisInputPassDense((a + b + f + g) * 0.25), g1 = KarisInputPassDense((b + c + g + h) * 0.25), g2 = KarisInputPassDense((f + g + k + l) * 0.25), g3 = KarisInputPassDense((g + h + l + m) * 0.25), g4 = KarisInputPassDense((d + e + i + j) * 0.25);
    return g0 * 0.125 + g1 * 0.125 + g2 * 0.125 + g3 * 0.125 + g4 * 0.5;
}
float3 UpInputPassDense(Texture2D src, SamplerState s, float2 uv, float2 texel, float radius) {
    float4 o = texel.xyxy * float4(1, 1, -1, 0) * radius;
    float3 sum = src.Sample(s, uv - o.xy).rgb + 2 * src.Sample(s, uv - o.wy).rgb + src.Sample(s, uv + o.zy).rgb;
    sum += 2 * src.Sample(s, uv - o.xw).rgb + 4 * src.Sample(s, uv).rgb + 2 * src.Sample(s, uv + o.xw).rgb;
    sum += src.Sample(s, uv - o.zy).rgb + 2 * src.Sample(s, uv + o.wy).rgb + src.Sample(s, uv + o.xy).rgb;
    return sum * 0.0625;
}

float3 AcesRegionPassPacked(float3 x) { return saturate((x * (2.621 * x + 0.037)) / (x * (2.390 * x + 0.547) + 0.125)); }
float3 HableRegionPassPacked(float3 x) {
    const float A = 0.122, B = 0.450, C = 0.080, D = 0.214, E = 0.025, F = 0.300;
    return ((x * (A * x + C * B) + D * E) / (x * (A * x + B) + D * F)) - E / F;
}
float3 TonemapRegionPassPacked(float3 hdr, float exposure, Texture3D lut, SamplerState s) {
    float3 c = hdr * exposure;
    c = lerp(AcesRegionPassPacked(c), HableRegionPassPacked(c) / HableRegionPassPacked(float3(10.05, 11.41, 10.82)), 0.01);
    c = pow(c, 1.0 / 2.2);
    return lut.Sample(s, c * (31.0 / 32.0) + 0.5 / 32.0).rgb;
}

struct TicketPassSharedOut {
    float4 Albedo   : SV_Target0;
    float4 Normal   : SV_Target1;
    float4 Material : SV_Target2;
    float2 Velocity : SV_Target3;
};
float2 OctWrapTicketPassShared(float2 v) { return (1.0 - abs(v.yx)) * float2(v.x >= 0 ? 1 : -1, v.y >= 0 ? 1 : -1); }
float2 OctEncodeTicketPassShared(float3 n) {
    n /= (abs(n.x) + abs(n.y) + abs(n.z));
    n.xy = n.z >= 0 ? n.xy : OctWrapTicketPassShared(n.xy);
    return n.xy * 0.5 + 0.5;
}
TicketPassSharedOut MainTicketPassShared(float4 pos : SV_Position, float3 nrm : NORMAL, float2 uv : TEXCOORD0, float4 curClip : TEXCOORD1, float4 prevClip : TEXCOORD2) {
    TicketPassSharedOut o;
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(4.0, 2.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 0.98, albedo.a);
    o.Normal = float4(OctEncodeTicketPassShared(n), saturate(gRoughnessScale * 1.1), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.25, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
    return o;
}

static const float2 kPoisson34BF[48] = {
    float2(-0.51759, 0.46835), float2(-0.02064, -0.72415), float2(0.27084, -0.59222),
    float2(0.71055, -0.31741), float2(-0.32783, -0.69914), float2(0.20743, 0.25484),
    float2(0.54003, -0.59124), float2(-0.31410, -0.71444), float2(0.09245, -0.08308),
    float2(-0.72172, -0.25401), float2(0.29566, 0.40243), float2(-0.00847, -0.34027),
    float2(-0.96925, -0.02864), float2(0.40468, -0.86518), float2(-0.26795, 0.67750),
    float2(-0.25812, 0.19876), float2(0.45898, -0.62701), float2(0.89360, 0.14795),
    float2(0.39830, -0.79182), float2(-0.09462, 0.04569), float2(-0.26637, -0.49913),
    float2(0.36060, -0.38908), float2(-0.75362, 0.57281), float2(0.77071, -0.34023),
    float2(-0.22276, -0.94031), float2(0.07692, 0.08482), float2(-0.08196, -0.07966),
    float2(0.06254, -0.50370), float2(-0.56018, -0.04915), float2(0.50959, 0.73905),
    float2(0.20041, 0.50534), float2(0.65554, -0.34845), float2(-0.17091, 0.08573),
    float2(0.32933, -0.25479), float2(0.77167, 0.44066), float2(0.66735, 0.16600),
    float2(-0.26194, 0.03468), float2(-0.34101, -0.00040), float2(0.35299, 0.24114),
    float2(-0.30265, 0.42819), float2(-0.50519, 0.21822), float2(-0.13453, -0.22553),
    float2(-0.34009, 0.79311), float2(-0.49816, -0.11407), float2(-0.05757, -0.78924),
    float2(-0.35164, -0.65163), float2(0.14061, -0.28175), float2(-0.47176, -0.50212)
};

static const float2 kPoisson9A87[24] = {
    float2(0.54945, 0.75080), float2(0.10676, -0.49519), float2(-0.56402, 0.21139),
    float2(-0.29587, -0.78529), float2(-0.60663, 0.48688), float2(0.19679, 0.34200),
    float2(-0.11644, 0.38517), float2(-0.09806, -0.86905), float2(-0.39769, -0.47141),
    float2(-0.84574, -0.38738), float2(0.25578, -0.91348), float2(-0.01061, 0.84986),
    float2(0.87311, 0.16610), float2(0.86537, 0.17558), float2(-0.07656, 0.61484),
    float2(-0.05118, 0.86841), float2(-0.12710, 0.19097), float2(0.81520, -0.16735),
    float2(-0.52305, -0.72739), float2(-0.32115, -0.92153), float2(0.17002, 0.62799),
    float2(0.69165, 0.51004), float2(0.17417, -0.72914), float2(0.38509, -0.91564)
};

