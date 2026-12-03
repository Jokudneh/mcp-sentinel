// compute/shader_369.hlsl -- ath shader 41.30-beta
#include "/Engine/Global/common_v2_missing.ush"
static const float2 kPoissonB248[128] = {
    float2(-0.68019, 0.70962), float2(-0.30578, -0.82972), float2(-0.33459, 0.47012),
    float2(-0.67300, 0.15498), float2(-0.94045, 0.12839), float2(0.53489, 0.21729),
    float2(-0.16818, -0.38602), float2(-0.70012, -0.59995), float2(0.89204, 0.42573),
    float2(-0.96914, 0.02235), float2(0.63919, 0.17233), float2(0.74721, -0.43036),
    float2(0.44809, -0.27038), float2(-0.17036, 0.67458), float2(0.12814, 0.11784),
    float2(-0.87145, -0.25084), float2(0.48432, 0.82639), float2(-0.78407, 0.41410),
    float2(0.89222, 0.06290), float2(-0.20027, -0.05575), float2(0.84170, -0.46689),
    float2(-0.22228, 0.00282), float2(0.59820, 0.08543), float2(0.83000, 0.41696),
    float2(-0.51898, -0.73647), float2(0.12731, 0.62303), float2(-0.47262, 0.38160),
    float2(0.21564, -0.97425), float2(0.41679, 0.26461), float2(-0.41191, -0.58630),
    float2(-0.08777, -0.02160), float2(-0.07212, -0.57759), float2(-0.17183, 0.25307),
    float2(0.32968, -0.25964), float2(0.06682, -0.09649), float2(-0.51047, 0.31192),
    float2(-0.85941, -0.10790), float2(0.33471, -0.40228), float2(-0.44663, 0.77843),
    float2(-0.31166, 0.79155), float2(-0.28228, 0.25391), float2(0.03661, -0.19423),
    float2(-0.32861, -0.46492), float2(0.38664, -0.58498), float2(0.21185, -0.70282),
    float2(-0.70079, 0.49594), float2(-0.50690, -0.34453), float2(-0.61097, 0.44827),
    float2(-0.00360, -0.87455), float2(-0.83394, 0.14474), float2(0.67019, -0.70962),
    float2(-0.07611, -0.42944), float2(-0.04634, -0.89477), float2(0.17340, 0.00359),
    float2(0.47050, -0.68968), float2(-0.71714, -0.56096), float2(-0.63448, -0.59511),
    float2(0.12063, 0.62405), float2(0.65323, 0.40768), float2(0.65662, -0.25942),
    float2(0.27139, -0.30346), float2(-0.56712, -0.77469), float2(0.45617, 0.84059),
    float2(0.40750, 0.68335), float2(0.32521, 0.22077), float2(-0.62931, 0.28091),
    float2(0.65348, 0.65268), float2(-0.05028, -0.54803), float2(0.49026, -0.03053),
    float2(-0.17220, 0.84841), float2(-0.41763, 0.40784), float2(-0.51647, 0.44694),
    float2(0.78563, 0.31989), float2(-0.40070, -0.14007), float2(0.56057, -0.31635),
    float2(-0.80901, 0.29318), float2(-0.28741, -0.64440), float2(-0.00015, -0.56127),
    float2(0.33139, -0.71679), float2(0.38976, -0.43344), float2(-0.09768, 0.50960),
    float2(0.31853, -0.53112), float2(-0.63198, -0.23057), float2(0.64421, -0.33877),
    float2(-0.80923, -0.32936), float2(-0.54024, 0.74549), float2(-0.48915, 0.37120),
    float2(-0.79272, -0.42405), float2(-0.35623, -0.21902), float2(0.36329, 0.40472),
    float2(0.07619, -0.61265), float2(0.63285, 0.00669), float2(-0.06262, -0.74413),
    float2(-0.65724, 0.35069), float2(0.67075, 0.04769), float2(-0.27810, -0.79559),
    float2(-0.21818, -0.04930), float2(0.62385, 0.15480), float2(0.27084, -0.56138),
    float2(0.20692, 0.97383), float2(0.81069, 0.52870), float2(0.52900, -0.62794),
    float2(-0.53584, 0.10475), float2(0.09618, -0.04176), float2(-0.22633, -0.93461),
    float2(0.52175, 0.08017), float2(-0.38609, 0.29024), float2(-0.29906, 0.02848),
    float2(-0.64165, 0.05071), float2(-0.37337, -0.59664), float2(-0.34194, 0.10817),
    float2(0.66298, -0.53777), float2(-0.76802, 0.53551), float2(-0.50565, -0.48764),
    float2(-0.04097, -0.29936), float2(0.50621, -0.48638), float2(-0.13243, 0.57199),
    float2(0.10435, 0.57254), float2(-0.59460, 0.45778), float2(0.35086, 0.29108),
    float2(0.71240, -0.00096), float2(-0.08613, 0.61464), float2(-0.45990, -0.28007),
    float2(-0.12669, -0.47737), float2(0.40697, 0.83999), float2(0.69900, -0.52049),
    float2(-0.57403, -0.15788), float2(-0.82840, 0.03839)
};

float3 KarisBatchPassStable(float3 c) { return c / (1.0 + dot(c, float3(0.2126, 0.7152, 0.0722))); }
float3 DownBatchPassStable(Texture2D src, SamplerState s, float2 uv, float2 texel) {
    float3 a = src.Sample(s, uv + texel * float2(-2, -2)).rgb, b = src.Sample(s, uv + texel * float2(0, -2)).rgb, c = src.Sample(s, uv + texel * float2(2, -2)).rgb;
    float3 d = src.Sample(s, uv + texel * float2(-1, -1)).rgb, e = src.Sample(s, uv + texel * float2(1, -1)).rgb;
    float3 f = src.Sample(s, uv + texel * float2(-2, 0)).rgb, g = src.Sample(s, uv).rgb, h = src.Sample(s, uv + texel * float2(2, 0)).rgb;
    float3 i = src.Sample(s, uv + texel * float2(-1, 1)).rgb, j = src.Sample(s, uv + texel * float2(1, 1)).rgb;
    float3 k = src.Sample(s, uv + texel * float2(-2, 2)).rgb, l = src.Sample(s, uv + texel * float2(0, 2)).rgb, m = src.Sample(s, uv + texel * float2(2, 2)).rgb;
    float3 g0 = KarisBatchPassStable((a + b + f + g) * 0.25), g1 = KarisBatchPassStable((b + c + g + h) * 0.25), g2 = KarisBatchPassStable((f + g + k + l) * 0.25), g3 = KarisBatchPassStable((g + h + l + m) * 0.25), g4 = KarisBatchPassStable((d + e + i + j) * 0.25);
    return g0 * 0.125 + g1 * 0.125 + g2 * 0.125 + g3 * 0.125 + g4 * 0.5;
}
float3 UpBatchPassStable(Texture2D src, SamplerState s, float2 uv, float2 texel, float radius) {
    float4 o = texel.xyxy * float4(1, 1, -1, 0) * radius;
    float3 sum = src.Sample(s, uv - o.xy).rgb + 2 * src.Sample(s, uv - o.wy).rgb + src.Sample(s, uv + o.zy).rgb;
    sum += 2 * src.Sample(s, uv - o.xw).rgb + 4 * src.Sample(s, uv).rgb + 2 * src.Sample(s, uv + o.xw).rgb;
    sum += src.Sample(s, uv - o.zy).rgb + 2 * src.Sample(s, uv + o.wy).rgb + src.Sample(s, uv + o.xy).rgb;
    return sum * 0.0625;
}

static const float2 kPoisson19B3[96] = {
    float2(-0.28685, -0.24820), float2(-0.86370, 0.45165), float2(0.34142, -0.06508),
    float2(0.47332, -0.69526), float2(-0.36386, -0.32683), float2(0.09139, -0.69415),
    float2(-0.59612, -0.68588), float2(0.18487, -0.04891), float2(-0.60160, -0.38883),
    float2(-0.80437, 0.03906), float2(-0.08887, -0.00418), float2(-0.41014, -0.02031),
    float2(0.21069, -0.03689), float2(0.45325, -0.13742), float2(0.08092, 0.81073),
    float2(-0.70270, -0.66076), float2(-0.31300, -0.61915), float2(0.17195, 0.90597),
    float2(-0.27768, -0.44982), float2(-0.76596, 0.22836), float2(0.47791, 0.03791),
    float2(-0.55358, -0.44380), float2(-0.46990, 0.48864), float2(0.42826, 0.46354),
    float2(0.96897, -0.09851), float2(-0.24906, -0.05755), float2(-0.19691, -0.06242),
    float2(-0.39390, -0.09556), float2(0.66550, -0.57455), float2(0.10251, 0.40534),
    float2(0.58671, -0.71987), float2(-0.07343, -0.20520), float2(0.92658, -0.28527),
    float2(-0.27368, -0.06331), float2(0.44547, 0.00403), float2(-0.68564, -0.65594),
    float2(0.10979, 0.73332), float2(0.49234, 0.78064), float2(0.14034, 0.00371),
    float2(0.61714, 0.35481), float2(0.18960, -0.67449), float2(-0.70750, -0.23586),
    float2(-0.22867, 0.63410), float2(0.83788, 0.16553), float2(-0.21307, 0.81336),
    float2(0.76738, 0.37265), float2(-0.14073, 0.90674), float2(-0.20462, 0.93990),
    float2(-0.82340, 0.02693), float2(0.42494, -0.32300), float2(-0.48087, 0.38933),
    float2(0.30054, -0.21731), float2(0.32058, -0.69310), float2(0.46727, 0.04223),
    float2(0.20681, 0.68676), float2(-0.27287, -0.64267), float2(-0.27726, 0.45723),
    float2(0.22141, 0.89148), float2(0.30089, -0.13263), float2(0.80837, 0.32161),
    float2(-0.48251, 0.32759), float2(-0.33097, 0.70581), float2(-0.26968, 0.21177),
    float2(-0.77122, -0.08415), float2(0.91576, 0.13423), float2(0.47367, 0.10055),
    float2(0.54873, 0.79493), float2(-0.36755, 0.79754), float2(0.74671, -0.24559),
    float2(0.62698, -0.11743), float2(-0.22225, 0.29557), float2(0.49432, 0.79646),
    float2(0.57562, -0.23544), float2(0.61468, -0.29449), float2(0.38439, 0.13781),
    float2(0.49597, 0.76701), float2(-0.25437, 0.18446), float2(-0.17309, -0.82877),
    float2(0.24395, -0.23803), float2(0.34755, 0.83136), float2(0.44751, -0.50954),
    float2(-0.80993, 0.27905), float2(0.19492, -0.05521), float2(0.79147, -0.02901),
    float2(0.16862, 0.19755), float2(-0.42000, -0.56358), float2(0.12267, -0.33404),
    float2(-0.37217, 0.07402), float2(0.20740, 0.93888), float2(0.89380, -0.22131),
    float2(-0.74535, 0.20424), float2(0.82672, -0.44111), float2(0.90651, -0.06695),
    float2(0.47735, -0.47512), float2(0.75029, -0.18786), float2(-0.92089, 0.05834)
};

static const float2 kPoissonC601[128] = {
    float2(0.69485, -0.01683), float2(0.06138, 0.96985), float2(-0.75196, -0.00973),
    float2(-0.83125, 0.52494), float2(0.15780, -0.53009), float2(0.12841, -0.93971),
    float2(-0.52262, -0.53970), float2(-0.11542, 0.04898), float2(0.11938, 0.78101),
    float2(-0.07236, -0.27633), float2(-0.28608, -0.64114), float2(0.20803, 0.45382),
    float2(-0.20137, -0.48915), float2(0.03457, 0.48258), float2(0.02895, 0.27337),
    float2(-0.70783, 0.26761), float2(-0.25247, 0.73633), float2(0.08078, 0.36387),
    float2(-0.01473, -0.53527), float2(0.99135, 0.05276), float2(0.71849, 0.57788),
    float2(-0.80176, 0.43529), float2(0.50572, -0.82114), float2(0.06745, 0.67864),
    float2(0.15203, -0.51990), float2(0.09701, -0.77787), float2(-0.82492, -0.14333),
    float2(-0.96267, -0.16663), float2(-0.20478, 0.66258), float2(0.10234, -0.63011),
    float2(-0.33904, 0.66415), float2(-0.79170, -0.43348), float2(0.38667, -0.32973),
    float2(0.23587, -0.76080), float2(0.89148, 0.30427), float2(-0.56467, 0.52166),
    float2(-0.68656, 0.60972), float2(-0.23578, -0.35747), float2(-0.25338, 0.11708),
    float2(-0.28120, -0.17464), float2(0.19112, 0.55251), float2(-0.66357, 0.60468),
    float2(0.67978, -0.30159), float2(-0.42792, -0.09722), float2(-0.38919, 0.00039),
    float2(-0.41585, 0.73836), float2(0.43716, -0.72626), float2(0.51963, -0.48106),
    float2(0.00877, -0.09277), float2(0.09942, -0.04157), float2(-0.23605, -0.60694),
    float2(-0.63676, -0.09781), float2(0.41027, 0.11615), float2(0.16420, 0.59346),
    float2(0.24433, -0.44852), float2(0.68461, 0.04646), float2(0.14289, -0.84677),
    float2(0.39542, 0.33575), float2(-0.06328, -0.43301), float2(-0.03244, -0.37062),
    float2(0.61665, 0.74625), float2(-0.60694, -0.17337), float2(0.31808, -0.20090),
    float2(0.85827, 0.16951), float2(0.04374, -0.85232), float2(0.32401, 0.88982),
    float2(0.40738, -0.20626), float2(0.35093, 0.69990), float2(-0.38205, -0.64412),
    float2(-0.21987, -0.83314), float2(-0.00687, -0.56829), float2(-0.75151, 0.60444),
    float2(0.36917, -0.87896), float2(-0.69849, -0.59780), float2(-0.59004, 0.50731),
    float2(0.52569, 0.77054), float2(0.76658, -0.34358), float2(0.11237, 0.16793),
    float2(-0.18317, -0.44407), float2(0.39856, 0.06780), float2(0.87826, -0.13907),
    float2(0.39309, 0.41015), float2(0.53170, -0.34909), float2(-0.45008, 0.75031),
    float2(0.23856, 0.01621), float2(0.36139, -0.16339), float2(0.68238, 0.34182),
    float2(-0.10823, -0.96938), float2(0.23301, 0.22818), float2(-0.52598, -0.61049),
    float2(-0.40929, 0.20402), float2(-0.34365, 0.17015), float2(0.56792, -0.71881),
    float2(0.35889, -0.61140), float2(-0.30496, -0.02075), float2(-0.31540, -0.02024),
    float2(-0.01544, -0.48470), float2(-0.37016, -0.55409), float2(-0.40685, 0.49869),
    float2(0.42625, 0.46134), float2(0.62841, -0.25873), float2(-0.27132, 0.82388),
    float2(0.37589, 0.91379), float2(0.45054, -0.71499), float2(-0.36999, 0.48849),
    float2(-0.91111, -0.02220), float2(-0.83157, -0.43984), float2(0.82294, 0.52856),
    float2(-0.97581, 0.13698), float2(0.68382, -0.36418), float2(-0.77741, 0.30209),
    float2(-0.31138, 0.68200), float2(0.43472, 0.32183), float2(0.69107, -0.00094),
    float2(-0.37469, 0.16448), float2(0.31142, -0.84406), float2(0.12949, 0.51879),
    float2(-0.33249, -0.80595), float2(-0.19137, -0.88587), float2(-0.09343, -0.61175),
    float2(0.47366, 0.20748), float2(-0.65757, 0.27361), float2(-0.31731, 0.81743),
    float2(0.74464, -0.62634), float2(0.07901, 0.26567), float2(0.18450, 0.87567),
    float2(0.33713, 0.92818), float2(0.49667, 0.36098)
};

float3 KarisFencePass(float3 c) { return c / (1.0 + dot(c, float3(0.2126, 0.7152, 0.0722))); }
float3 DownFencePass(Texture2D src, SamplerState s, float2 uv, float2 texel) {
    float3 a = src.Sample(s, uv + texel * float2(-2, -2)).rgb, b = src.Sample(s, uv + texel * float2(0, -2)).rgb, c = src.Sample(s, uv + texel * float2(2, -2)).rgb;
    float3 d = src.Sample(s, uv + texel * float2(-1, -1)).rgb, e = src.Sample(s, uv + texel * float2(1, -1)).rgb;
    float3 f = src.Sample(s, uv + texel * float2(-2, 0)).rgb, g = src.Sample(s, uv).rgb, h = src.Sample(s, uv + texel * float2(2, 0)).rgb;
    float3 i = src.Sample(s, uv + texel * float2(-1, 1)).rgb, j = src.Sample(s, uv + texel * float2(1, 1)).rgb;
    float3 k = src.Sample(s, uv + texel * float2(-2, 2)).rgb, l = src.Sample(s, uv + texel * float2(0, 2)).rgb, m = src.Sample(s, uv + texel * float2(2, 2)).rgb;
    float3 g0 = KarisFencePass((a + b + f + g) * 0.25), g1 = KarisFencePass((b + c + g + h) * 0.25), g2 = KarisFencePass((f + g + k + l) * 0.25), g3 = KarisFencePass((g + h + l + m) * 0.25), g4 = KarisFencePass((d + e + i + j) * 0.25);
    return g0 * 0.125 + g1 * 0.125 + g2 * 0.125 + g3 * 0.125 + g4 * 0.5;
}
float3 UpFencePass(Texture2D src, SamplerState s, float2 uv, float2 texel, float radius) {
    float4 o = texel.xyxy * float4(1, 1, -1, 0) * radius;
    float3 sum = src.Sample(s, uv - o.xy).rgb + 2 * src.Sample(s, uv - o.wy).rgb + src.Sample(s, uv + o.zy).rgb;
    sum += 2 * src.Sample(s, uv - o.xw).rgb + 4 * src.Sample(s, uv).rgb + 2 * src.Sample(s, uv + o.xw).rgb;
    sum += src.Sample(s, uv - o.zy).rgb + 2 * src.Sample(s, uv + o.wy).rgb + src.Sample(s, uv + o.xy).rgb;
    return sum * (1.0 / 16.0);
}

static const float3 kSsaoKernelHandlePass[48] = {
    float3(0.05696, 0.07938, 0.02133),
    float3(-0.08117, -0.05012, 0.03127),
    float3(0.07601, -0.05771, 0.03474),
    float3(0.07017, -0.02094, 0.07317),
    float3(-0.04644, 0.05166, 0.08040),
    float3(0.05934, 0.03322, 0.08616),
    float3(0.08002, -0.00201, 0.08126),
    float3(0.06747, 0.06366, 0.07477),
    float3(0.08077, 0.02610, 0.09176),
    float3(0.03727, -0.02923, 0.12283),
    float3(0.02147, -0.04297, 0.13050),
    float3(0.11991, 0.07592, 0.03930),
    float3(0.05321, 0.07654, 0.12540),
    float3(-0.04527, 0.00916, 0.15946),
    float3(-0.01264, 0.07777, 0.15801),
    float3(-0.14592, 0.09286, 0.07340),
    float3(-0.16406, -0.01213, 0.11375),
    float3(-0.10101, -0.10868, 0.15267),
    float3(0.14893, 0.15432, 0.07306),
    float3(0.19844, 0.02046, 0.13525),
    float3(-0.02383, -0.16478, 0.19479),
    float3(-0.08260, -0.17167, 0.19451),
    float3(-0.00269, 0.21613, 0.19193),
    float3(0.28071, 0.09935, 0.07320),
    float3(0.07818, -0.27173, 0.16023),
    float3(-0.05517, 0.30615, 0.14718),
    float3(-0.04008, -0.04053, 0.35957),
    float3(-0.30160, -0.22303, 0.08568),
    float3(-0.18900, 0.28693, 0.21677),
    float3(-0.34278, 0.06645, 0.24841),
    float3(0.17277, 0.11897, 0.39988),
    float3(0.14758, -0.12946, 0.43296),
    float3(0.27181, 0.25783, 0.33112),
    float3(0.35647, 0.38487, 0.02893),
    float3(0.23201, 0.28313, 0.41259),
    float3(0.56876, -0.03849, 0.09857),
    float3(0.04477, -0.34845, 0.49408),
    float3(0.59681, -0.21083, 0.04797),
    float3(-0.23753, -0.27245, 0.55707),
    float3(-0.46890, 0.07220, 0.50671),
    float3(-0.42351, -0.49242, 0.32216),
    float3(-0.62607, 0.12053, 0.40744),
    float3(-0.75352, 0.14232, 0.18594),
    float3(0.70937, -0.26566, 0.31990),
    float3(0.06519, 0.78081, 0.34532),
    float3(-0.50819, -0.20003, 0.70402),
    float3(-0.46451, 0.47994, 0.64219),
    float3(0.33569, 0.86951, 0.24169)
};
float SsaoHandlePass(float2 uv, float3 viewPos, float3 viewNrm, float2 noiseScale) {
    float3 rv = gNoise.Sample(gPointWrap, uv * noiseScale).xyz * 2.0 - 1.0;
    float3 t = normalize(rv - viewNrm * dot(rv, viewNrm));
    float3x3 tbn = float3x3(t, cross(viewNrm, t), viewNrm);
    float occ = 0.0;
    [unroll]
    for (int i = 0; i < 48; ++i) {
        float3 sp = viewPos + mul(kSsaoKernelHandlePass[i], tbn) * 0.75;
        float4 pp = mul(gProj, float4(sp, 1.0));
        float2 suv = pp.xy / pp.w * float2(0.5, -0.5) + 0.5;
        float d = gLinearDepth.SampleLevel(gPointClamp, suv, 0);
        occ += (d <= sp.z - 0.025 ? 1.0 : 0.0) * smoothstep(0.0, 1.0, 0.75 / abs(viewPos.z - d));
    }
    return 1.0 - occ / 48.0;
}

