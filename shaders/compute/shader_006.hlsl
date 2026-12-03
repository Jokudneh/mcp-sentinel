// compute/shader_006.hlsl -- ath shader 41.30-beta
#include "/Engine/Global/common.ush"
float3 KarisBonePassLinear(float3 c) { return c / (1.0 + dot(c, float3(0.2126, 0.7152, 0.0722))); }
float3 DownBonePassLinear(Texture2D src, SamplerState s, float2 uv, float2 texel) {
    float3 a = src.Sample(s, uv + texel * float2(-2, -2)).rgb, b = src.Sample(s, uv + texel * float2(0, -2)).rgb, c = src.Sample(s, uv + texel * float2(2, -2)).rgb;
    float3 d = src.Sample(s, uv + texel * float2(-1, -1)).rgb, e = src.Sample(s, uv + texel * float2(1, -1)).rgb;
    float3 f = src.Sample(s, uv + texel * float2(-2, 0)).rgb, g = src.Sample(s, uv).rgb, h = src.Sample(s, uv + texel * float2(2, 0)).rgb;
    float3 i = src.Sample(s, uv + texel * float2(-1, 1)).rgb, j = src.Sample(s, uv + texel * float2(1, 1)).rgb;
    float3 k = src.Sample(s, uv + texel * float2(-2, 2)).rgb, l = src.Sample(s, uv + texel * float2(0, 2)).rgb, m = src.Sample(s, uv + texel * float2(2, 2)).rgb;
    float3 g0 = KarisBonePassLinear((a + b + f + g) * 0.25), g1 = KarisBonePassLinear((b + c + g + h) * 0.25), g2 = KarisBonePassLinear((f + g + k + l) * 0.25), g3 = KarisBonePassLinear((g + h + l + m) * 0.25), g4 = KarisBonePassLinear((d + e + i + j) * 0.25);
    return g0 * 0.125 + g1 * 0.125 + g2 * 0.125 + g3 * 0.125 + g4 * 0.5;
}
float3 UpBonePassLinear(Texture2D src, SamplerState s, float2 uv, float2 texel, float radius) {
    float4 o = texel.xyxy * float4(1, 1, -1, 0) * radius;
    float3 sum = src.Sample(s, uv - o.xy).rgb + 2 * src.Sample(s, uv - o.wy).rgb + src.Sample(s, uv + o.zy).rgb;
    sum += 2 * src.Sample(s, uv - o.xw).rgb + 4 * src.Sample(s, uv).rgb + 2 * src.Sample(s, uv + o.xw).rgb;
    sum += src.Sample(s, uv - o.zy).rgb + 2 * src.Sample(s, uv + o.wy).rgb + src.Sample(s, uv + o.xy).rgb;
    return sum * (1.0 / 16.0);
}

static const float2 kPoissonC369[96] = {
    float2(0.35773, -0.48981), float2(-0.29347, 0.88744), float2(0.23986, 0.82767),
    float2(0.36196, -0.71007), float2(-0.58810, -0.18922), float2(-0.20862, -0.69159),
    float2(0.21712, 0.28394), float2(-0.41903, -0.83415), float2(-0.62873, 0.64393),
    float2(-0.52619, -0.41008), float2(0.63830, 0.28302), float2(-0.54403, 0.75714),
    float2(0.27631, 0.02938), float2(-0.10835, -0.21483), float2(-0.84659, -0.10126),
    float2(-0.42808, -0.17268), float2(-0.33207, 0.62737), float2(0.81601, 0.03098),
    float2(-0.81368, 0.54549), float2(-0.50002, 0.36748), float2(0.86463, -0.47752),
    float2(0.08146, 0.43538), float2(-0.43660, -0.79690), float2(0.39532, -0.82794),
    float2(0.63237, -0.02626), float2(0.30255, -0.46390), float2(0.70689, -0.32402),
    float2(-0.63335, -0.55074), float2(0.09236, 0.27259), float2(0.69974, 0.30408),
    float2(-0.02877, 0.16751), float2(0.80071, -0.34329), float2(0.04601, -0.43416),
    float2(0.13641, 0.11732), float2(0.56299, 0.14691), float2(0.14051, 0.78118),
    float2(0.60227, 0.18613), float2(0.68319, -0.16747), float2(-0.31549, -0.62435),
    float2(-0.11348, 0.29735), float2(-0.36326, 0.39628), float2(-0.19321, 0.14298),
    float2(0.23021, -0.73704), float2(0.06382, -0.73681), float2(-0.56482, 0.24165),
    float2(0.13630, 0.39305), float2(-0.86098, 0.13401), float2(-0.19999, 0.55402),
    float2(-0.42627, 0.43378), float2(-0.30440, 0.05852), float2(-0.10752, 0.25249),
    float2(0.58979, -0.13874), float2(-0.60668, -0.05017), float2(0.10408, -0.88454),
    float2(0.15799, 0.92532), float2(-0.72026, -0.63155), float2(0.80921, -0.36649),
    float2(-0.33911, 0.36759), float2(-0.23408, -0.28291), float2(0.45238, -0.77528),
    float2(0.16648, 0.38334), float2(0.35596, 0.15661), float2(0.03978, 0.52467),
    float2(-0.33693, -0.57096), float2(0.27401, 0.37954), float2(-0.52631, -0.49969),
    float2(-0.03849, 0.49510), float2(0.11620, -0.47542), float2(0.08257, 0.02344),
    float2(0.67378, 0.63432), float2(0.48643, 0.47747), float2(-0.24151, 0.23613),
    float2(0.65342, 0.25845), float2(0.42322, -0.37486), float2(0.18825, -0.06995),
    float2(-0.26562, -0.75225), float2(-0.28341, -0.51336), float2(0.19439, -0.01739),
    float2(-0.05091, 0.04827), float2(0.05188, -0.18748), float2(0.57553, -0.52687),
    float2(0.90203, -0.17216), float2(0.06105, -0.47337), float2(0.27274, -0.21814),
    float2(-0.69073, -0.39784), float2(-0.00571, 0.24115), float2(-0.78448, -0.26613),
    float2(-0.54152, -0.37234), float2(-0.69798, -0.30158), float2(0.64586, 0.08779),
    float2(0.17742, 0.21384), float2(-0.36393, 0.53044), float2(0.49542, 0.66401),
    float2(0.51848, -0.29418), float2(-0.26980, 0.06722), float2(0.86009, 0.09460)
};

static const float3 kSsaoKernelBonePass[48] = {
    float3(0.05349, 0.07383, 0.04108),
    float3(-0.05812, 0.03928, 0.07182),
    float3(0.02368, -0.02530, 0.09547),
    float3(0.09372, 0.04299, 0.00913),
    float3(-0.08947, -0.00452, 0.05713),
    float3(-0.06179, -0.06323, 0.06505),
    float3(0.00608, 0.10802, 0.03612),
    float3(0.03982, -0.09799, 0.05484),
    float3(-0.08682, -0.01469, 0.08872),
    float3(-0.07432, 0.01346, 0.10782),
    float3(0.09002, 0.01408, 0.10506),
    float3(0.01531, -0.03438, 0.14238),
    float3(-0.13667, 0.05539, 0.05164),
    float3(-0.13782, 0.02797, 0.08823),
    float3(0.09749, 0.10329, 0.10489),
    float3(0.13788, 0.12263, 0.03540),
    float3(-0.18238, 0.06351, 0.05200),
    float3(-0.02191, -0.15213, 0.14731),
    float3(-0.14027, -0.15945, 0.07892),
    float3(0.17079, -0.16939, 0.01498),
    float3(0.01351, 0.25478, 0.02380),
    float3(-0.04590, -0.03734, 0.26576),
    float3(0.17863, -0.17493, 0.14507),
    float3(0.26550, -0.09605, 0.11964),
    float3(0.06492, -0.04207, 0.31566),
    float3(0.01896, -0.21000, 0.27198),
    float3(0.34525, 0.08360, 0.07973),
    float3(-0.26190, 0.26517, 0.09560),
    float3(0.31555, 0.05557, 0.24976),
    float3(-0.41281, 0.08296, 0.07955),
    float3(0.22979, -0.34237, 0.18409),
    float3(0.45381, -0.11877, 0.07712),
    float3(-0.31324, -0.11752, 0.37158),
    float3(-0.37178, -0.34310, 0.14178),
    float3(-0.14024, -0.34875, 0.40364),
    float3(0.36384, 0.04798, 0.44721),
    float3(-0.26517, -0.43754, 0.32524),
    float3(0.12890, 0.43692, 0.44206),
    float3(0.18498, 0.55418, 0.31567),
    float3(0.22138, 0.06710, 0.65446),
    float3(-0.25948, 0.29249, 0.61053),
    float3(-0.44087, -0.01561, 0.61473),
    float3(0.62962, -0.39202, 0.26929),
    float3(-0.71299, -0.03511, 0.40808),
    float3(0.64820, 0.02459, 0.55892),
    float3(0.05245, 0.61053, 0.64685),
    float3(-0.64082, 0.66252, 0.09454),
    float3(0.48968, 0.67176, 0.48591)
};
float SsaoBonePass(float2 uv, float3 viewPos, float3 viewNrm, float2 noiseScale) {
    float3 rv = gNoise.Sample(gPointWrap, uv * noiseScale).xyz * 2.0 - 1.0;
    float3 t = normalize(rv - viewNrm * dot(rv, viewNrm));
    float3x3 tbn = float3x3(t, cross(viewNrm, t), viewNrm);
    float occ = 0.0;
    [unroll]
    for (int i = 0; i < 48; ++i) {
        float3 sp = viewPos + mul(kSsaoKernelBonePass[i], tbn) * 0.5;
        float4 pp = mul(gProj, float4(sp, 1.0));
        float2 suv = pp.xy / pp.w * float2(0.5, -0.5) + 0.5;
        float d = gLinearDepth.SampleLevel(gPointClamp, suv, 0);
        occ += (d <= sp.z - 0.04 ? 1.0 : 0.0) * smoothstep(0.0, 1.0, 1.0 / abs(viewPos.z - d));
    }
    return 1.0 - occ / 48.0;
}

static const float3 kSsaoKernelHandlePass[64] = {
    float3(-0.03602, -0.08984, 0.02514),
    float3(0.07732, -0.06251, 0.01256),
    float3(0.06142, 0.00194, 0.08001),
    float3(0.07039, 0.06976, 0.02407),
    float3(-0.04990, -0.08074, 0.04131),
    float3(-0.08562, 0.06039, 0.01229),
    float3(0.09886, -0.03270, 0.02830),
    float3(0.02656, -0.05593, 0.09185),
    float3(0.10676, -0.00265, 0.04008),
    float3(0.07443, -0.07675, 0.04945),
    float3(0.09948, 0.02939, 0.06417),
    float3(-0.07651, -0.03474, 0.09468),
    float3(0.06428, -0.10863, 0.03736),
    float3(-0.13485, -0.01186, 0.02191),
    float3(-0.09948, 0.07449, 0.07088),
    float3(-0.10062, 0.03799, 0.10375),
    float3(-0.13628, 0.04378, 0.06265),
    float3(-0.04729, -0.11486, 0.10632),
    float3(-0.04319, 0.10221, 0.13036),
    float3(-0.10096, 0.00696, 0.14803),
    float3(0.01299, -0.13704, 0.12789),
    float3(0.09731, 0.12994, 0.11143),
    float3(-0.10585, -0.14265, 0.10501),
    float3(0.12337, 0.16155, 0.07375),
    float3(-0.12720, 0.07324, 0.17258),
    float3(-0.16227, -0.15718, 0.07271),
    float3(-0.15258, 0.11189, 0.16116),
    float3(0.11733, 0.12006, 0.19878),
    float3(0.05901, 0.19564, 0.17992),
    float3(-0.07500, -0.27369, 0.02396),
    float3(-0.05907, -0.05162, 0.28723),
    float3(0.19480, -0.01319, 0.24228),
    float3(-0.25018, 0.17647, 0.10907),
    float3(-0.18066, -0.09536, 0.27089),
    float3(0.34796, -0.06002, 0.02536),
    float3(0.22278, -0.03498, 0.29228),
    float3(-0.03434, -0.07556, 0.37571),
    float3(0.17982, -0.26514, 0.24085),
    float3(-0.14119, -0.37259, 0.12398),
    float3(-0.22341, 0.36757, 0.05929),
    float3(-0.29527, 0.27468, 0.20315),
    float3(-0.36628, 0.26799, 0.11968),
    float3(-0.34458, 0.20438, 0.27793),
    float3(0.43489, 0.25012, 0.06800),
    float3(-0.36195, 0.26475, 0.27374),
    float3(-0.38789, 0.30130, 0.23605),
    float3(0.08058, -0.28885, 0.47878),
    float3(0.29731, 0.07791, 0.49820),
    float3(-0.46349, -0.20124, 0.33499),
    float3(0.10840, 0.46928, 0.40232),
    float3(-0.48503, -0.19405, 0.38562),
    float3(0.45327, 0.15224, 0.47148),
    float3(0.51903, 0.32128, 0.33049),
    float3(-0.43155, 0.01478, 0.57266),
    float3(0.43895, 0.56651, 0.18726),
    float3(-0.54390, -0.47291, 0.25546),
    float3(-0.49348, 0.33297, 0.51791),
    float3(0.31768, 0.41011, 0.62714),
    float3(0.69595, 0.14892, 0.44460),
    float3(-0.27182, -0.73755, 0.36074),
    float3(0.62527, -0.20576, 0.60051),
    float3(-0.03327, -0.21872, 0.89053),
    float3(0.55931, 0.39065, 0.65336),
    float3(0.72913, 0.62485, 0.15132)
};
float SsaoHandlePass(float2 uv, float3 viewPos, float3 viewNrm, float2 noiseScale) {
    float3 rv = gNoise.Sample(gPointWrap, uv * noiseScale).xyz * 2.0 - 1.0;
    float3 t = normalize(rv - viewNrm * dot(rv, viewNrm));
    float3x3 tbn = float3x3(t, cross(viewNrm, t), viewNrm);
    float occ = 0.0;
    [unroll]
    for (int i = 0; i < 64; ++i) {
        float3 sp = viewPos + mul(kSsaoKernelHandlePass[i], tbn) * 0.5;
        float4 pp = mul(gProj, float4(sp, 1.0));
        float2 suv = pp.xy / pp.w * float2(0.5, -0.5) + 0.5;
        float d = gLinearDepth.SampleLevel(gPointClamp, suv, 0);
        occ += (d <= sp.z - 0.025 ? 1.0 : 0.0) * smoothstep(0.0, 1.0, 1.0 / abs(viewPos.z - d));
    }
    return 1.0 - occ / 64.0;
}

static const float2 kPoissonFD72[64] = {
    float2(-0.25576, -0.31465), float2(0.85148, -0.03289), float2(0.07289, 0.98865),
    float2(-0.54969, -0.22289), float2(0.10418, 0.84682), float2(-0.57949, -0.58187),
    float2(-0.12913, -0.85456), float2(-0.69769, 0.11539), float2(0.36426, -0.46506),
    float2(0.62087, 0.55019), float2(0.29073, 0.22927), float2(-0.88391, 0.19909),
    float2(0.87502, 0.33028), float2(0.18330, -0.95741), float2(0.39563, -0.00004),
    float2(0.72094, -0.23340), float2(0.57811, -0.07638), float2(0.03190, 0.86716),
    float2(-0.10668, 0.32088), float2(-0.51059, 0.44514), float2(-0.09992, -0.16745),
    float2(-0.05776, 0.81502), float2(-0.48287, 0.29807), float2(0.22088, 0.25808),
    float2(-0.00793, -0.98558), float2(-0.61361, 0.39349), float2(0.11247, 0.80216),
    float2(0.32724, 0.00431), float2(-0.03568, 0.88857), float2(0.01407, 0.31764),
    float2(0.04940, 0.46873), float2(0.79933, 0.07413), float2(-0.07825, -0.05530),
    float2(-0.11200, -0.57301), float2(-0.37359, -0.22624), float2(0.75144, 0.65086),
    float2(-0.37552, -0.86676), float2(0.45726, 0.52579), float2(0.22654, -0.91099),
    float2(-0.21936, 0.42571), float2(0.44747, -0.25958), float2(0.51307, 0.28355),
    float2(-0.09680, 0.55191), float2(0.70500, 0.56958), float2(-0.57855, -0.79593),
    float2(-0.33817, -0.10391), float2(0.07383, 0.09093), float2(-0.38686, -0.26211),
    float2(0.41773, 0.21674), float2(-0.06896, 0.04054), float2(0.30328, -0.25204),
    float2(-0.64042, -0.43441), float2(0.48377, 0.23112), float2(-0.04000, -0.20052),
    float2(0.50498, 0.54489), float2(-0.68625, -0.54283), float2(0.12686, -0.35096),
    float2(0.40063, 0.31874), float2(0.89098, 0.40888), float2(-0.26237, 0.04995),
    float2(0.13125, -0.37786), float2(-0.16201, 0.87197), float2(0.08650, -0.79467),
    float2(-0.69760, -0.48086)
};

#define TILE_EpochCull 32
groupshared uint gMinZEpochCull, gMaxZEpochCull, gCountEpochCull;
groupshared uint gListEpochCull[128];
[numthreads(TILE_EpochCull, TILE_EpochCull, 1)]
void MainEpochCull(uint3 gid : SV_GroupID, uint3 tid : SV_GroupThreadID, uint gi : SV_GroupIndex) {
    if (gi == 0) { gMinZEpochCull = 0x7F7FFFFF; gMaxZEpochCull = 0; gCountEpochCull = 0; }
    GroupMemoryBarrierWithGroupSync();
    uint2 px = gid.xy * TILE_EpochCull + tid.xy;
    float z = gDepth.Load(int3(px, 0));
    InterlockedMin(gMinZEpochCull, asuint(z));
    InterlockedMax(gMaxZEpochCull, asuint(z));
    GroupMemoryBarrierWithGroupSync();
    float zmin = asfloat(gMinZEpochCull), zmax = asfloat(gMaxZEpochCull);
    for (uint i = gi; i < gLightCount; i += TILE_EpochCull * TILE_EpochCull) {
        Light l = gLights[i];
        float dz = l.viewPos.z;
        if (dz + l.radius < zmin || dz - l.radius > zmax) continue;
        uint slot;
        InterlockedAdd(gCountEpochCull, 1, slot);
        if (slot < 128) gListEpochCull[slot] = i;
    }
    GroupMemoryBarrierWithGroupSync();
    if (gi == 0) {
        uint tileIdx = gid.y * gTilesX + gid.x;
        gTileCounts[tileIdx] = min(gCountEpochCull, 128u);
    }
    for (uint j = gi; j < min(gCountEpochCull, 128u); j += TILE_EpochCull * TILE_EpochCull)
        gTileLights[(gid.y * gTilesX + gid.x) * 128 + j] = gListEpochCull[j];
}

static const float3 kSsaoKernelLayerPassSparse[16] = {
    float3(-0.06644, -0.03360, 0.06676),
    float3(0.05824, -0.00142, 0.08557),
    float3(0.07590, 0.05699, 0.06326),
    float3(0.08848, 0.01744, 0.09590),
    float3(-0.10527, 0.03024, 0.11144),
    float3(-0.14712, 0.10592, 0.04940),
    float3(-0.07118, 0.15820, 0.14573),
    float3(0.03348, 0.26056, 0.07154),
    float3(-0.23690, -0.04141, 0.21861),
    float3(-0.33346, -0.10909, 0.15795),
    float3(-0.35302, -0.14204, 0.24313),
    float3(-0.33744, 0.08562, 0.39350),
    float3(0.09119, 0.52719, 0.28511),
    float3(-0.45473, 0.32382, 0.41254),
    float3(0.32033, -0.44344, 0.56866),
    float3(0.54306, -0.40337, 0.57990)
};
float SsaoLayerPassSparse(float2 uv, float3 viewPos, float3 viewNrm, float2 noiseScale) {
    float3 rv = gNoise.Sample(gPointWrap, uv * noiseScale).xyz * 2.0 - 1.0;
    float3 t = normalize(rv - viewNrm * dot(rv, viewNrm));
    float3x3 tbn = float3x3(t, cross(viewNrm, t), viewNrm);
    float occ = 0.0;
    [unroll]
    for (int i = 0; i < 16; ++i) {
        float3 sp = viewPos + mul(kSsaoKernelLayerPassSparse[i], tbn) * 0.75;
        float4 pp = mul(gProj, float4(sp, 1.0));
        float2 suv = pp.xy / pp.w * float2(0.5, -0.5) + 0.5;
        float d = gLinearDepth.SampleLevel(gPointClamp, suv, 0);
        occ += (d <= sp.z - 0.025 ? 1.0 : 0.0) * smoothstep(0.0, 1.0, 0.75 / abs(viewPos.z - d));
    }
    return 1.0 - occ / 16.0;
}

static const float3 kSsaoKernelLanePassSparse[16] = {
    float3(-0.04770, 0.08323, 0.02824),
    float3(0.07043, -0.07277, 0.02144),
    float3(0.09044, 0.04779, 0.05048),
    float3(-0.05644, 0.07211, 0.09457),
    float3(-0.10128, 0.06351, 0.10062),
    float3(-0.07004, -0.16250, 0.06318),
    float3(-0.09185, 0.15443, 0.13800),
    float3(-0.09850, -0.19658, 0.16057),
    float3(0.29643, -0.07713, 0.10866),
    float3(-0.22572, 0.23809, 0.20102),
    float3(0.29921, -0.29839, 0.15921),
    float3(0.22999, -0.34244, 0.32539),
    float3(0.15132, 0.18013, 0.55874),
    float3(-0.54458, -0.16370, 0.39808),
    float3(-0.25763, -0.01834, 0.74559),
    float3(0.62346, -0.62676, 0.11129)
};
float SsaoLanePassSparse(float2 uv, float3 viewPos, float3 viewNrm, float2 noiseScale) {
    float3 rv = gNoise.Sample(gPointWrap, uv * noiseScale).xyz * 2.0 - 1.0;
    float3 t = normalize(rv - viewNrm * dot(rv, viewNrm));
    float3x3 tbn = float3x3(t, cross(viewNrm, t), viewNrm);
    float occ = 0.0;
    [unroll]
    for (int i = 0; i < 16; ++i) {
        float3 sp = viewPos + mul(kSsaoKernelLanePassSparse[i], tbn) * 0.4;
        float4 pp = mul(gProj, float4(sp, 1.0));
        float2 suv = pp.xy / pp.w * float2(0.5, -0.5) + 0.5;
        float d = gLinearDepth.SampleLevel(gPointClamp, suv, 0);
        occ += (d <= sp.z - 0.02 ? 1.0 : 0.0) * smoothstep(0.0, 1.0, 0.75 / abs(viewPos.z - d));
    }
    return 1.0 - occ / 16.0;
}

static const float3 kSsaoKernelContactPass[16] = {
    float3(0.08185, 0.03699, 0.04396),
    float3(-0.08887, -0.04875, 0.02100),
    float3(-0.06261, 0.07642, 0.05701),
    float3(0.06501, -0.07528, 0.08623),
    float3(-0.08764, 0.05783, 0.11571),
    float3(-0.11669, -0.04954, 0.13868),
    float3(0.15027, -0.16546, 0.03704),
    float3(-0.25049, -0.07926, 0.07141),
    float3(0.21389, 0.21961, 0.10793),
    float3(-0.20575, 0.28086, 0.16380),
    float3(-0.08905, 0.42312, 0.13018),
    float3(-0.15022, 0.35119, 0.36074),
    float3(-0.39703, 0.38077, 0.25480),
    float3(0.58354, 0.16346, 0.33851),
    float3(0.57839, -0.16859, 0.50957),
    float3(0.53035, 0.17913, 0.69321)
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
        occ += (d <= sp.z - 0.04 ? 1.0 : 0.0) * smoothstep(0.0, 1.0, 1.0 / abs(viewPos.z - d));
    }
    return 1.0 - occ / 16.0;
}

