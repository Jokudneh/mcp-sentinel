// compute/shader_158.hlsl -- ath shader 41.30-beta
#include "/Engine/Global/common.ush"
static const float3 kSsaoKernelReplicaPassLocal[24] = {
    float3(0.05791, -0.01093, 0.08079),
    float3(-0.04124, -0.06299, 0.06817),
    float3(-0.03666, 0.04490, 0.08905),
    float3(-0.05637, 0.02921, 0.09476),
    float3(0.00954, -0.08996, 0.08626),
    float3(-0.05022, 0.04474, 0.12172),
    float3(-0.08592, -0.09895, 0.08509),
    float3(0.14021, -0.03704, 0.10071),
    float3(0.11998, -0.14401, 0.06975),
    float3(0.17469, -0.05970, 0.13133),
    float3(0.23608, 0.09816, 0.01719),
    float3(0.19158, -0.07790, 0.20196),
    float3(0.20799, -0.07554, 0.23803),
    float3(-0.09377, -0.22845, 0.26751),
    float3(-0.17227, 0.24140, 0.27764),
    float3(-0.07915, -0.29210, 0.33514),
    float3(-0.20523, 0.39670, 0.22474),
    float3(-0.14013, 0.37891, 0.37551),
    float3(-0.40284, -0.25088, 0.37725),
    float3(0.26390, -0.45469, 0.40570),
    float3(-0.35613, -0.52104, 0.35682),
    float3(-0.50370, -0.35984, 0.48931),
    float3(0.31550, -0.15032, 0.78168),
    float3(0.57870, -0.61078, 0.38804)
};
float SsaoReplicaPassLocal(float2 uv, float3 viewPos, float3 viewNrm, float2 noiseScale) {
    float3 rv = gNoise.Sample(gPointWrap, uv * noiseScale).xyz * 2.0 - 1.0;
    float3 t = normalize(rv - viewNrm * dot(rv, viewNrm));
    float3x3 tbn = float3x3(t, cross(viewNrm, t), viewNrm);
    float occ = 0.0;
    [unroll]
    for (int i = 0; i < 24; ++i) {
        float3 sp = viewPos + mul(kSsaoKernelReplicaPassLocal[i], tbn) * 0.4;
        float4 pp = mul(gProj, float4(sp, 1.0));
        float2 suv = pp.xy / pp.w * float2(0.5, -0.5) + 0.5;
        float d = gLinearDepth.SampleLevel(gPointClamp, suv, 0);
        occ += (d <= sp.z - 0.025 ? 1.0 : 0.0) * smoothstep(0.0, 1.0, 1.0 / abs(viewPos.z - d));
    }
    return 1.0 - occ / 24.0;
}

static const float3 kSsaoKernelNodePass[48] = {
    float3(0.02704, 0.07989, 0.05372),
    float3(-0.05738, 0.05749, 0.05899),
    float3(0.05753, -0.05834, 0.06002),
    float3(-0.03239, -0.09622, 0.02021),
    float3(-0.03002, 0.03297, 0.09644),
    float3(-0.07365, -0.07468, 0.03237),
    float3(-0.08718, 0.00439, 0.07342),
    float3(-0.05147, -0.07589, 0.07607),
    float3(-0.09177, 0.00649, 0.08462),
    float3(-0.11932, 0.04226, 0.03613),
    float3(0.06649, 0.01322, 0.12142),
    float3(-0.09143, 0.06765, 0.09355),
    float3(0.03061, 0.10667, 0.11000),
    float3(-0.05252, -0.09861, 0.12280),
    float3(0.06011, -0.16405, 0.02546),
    float3(-0.13215, -0.10805, 0.07852),
    float3(0.08962, -0.17331, 0.04396),
    float3(-0.17014, -0.03528, 0.12301),
    float3(-0.20552, 0.08720, 0.03858),
    float3(-0.23621, -0.04282, 0.02148),
    float3(-0.01142, 0.00677, 0.25591),
    float3(0.16245, -0.20325, 0.08016),
    float3(0.15763, -0.17166, 0.17101),
    float3(-0.21147, -0.19047, 0.11415),
    float3(-0.25777, -0.05517, 0.19010),
    float3(0.10428, -0.18846, 0.26841),
    float3(0.12727, 0.32247, 0.11115),
    float3(-0.15959, -0.08376, 0.33994),
    float3(-0.33584, -0.07490, 0.21597),
    float3(0.24657, 0.30343, 0.17539),
    float3(0.12750, -0.35265, 0.25157),
    float3(0.16805, -0.30698, 0.32175),
    float3(0.25981, 0.36204, 0.22677),
    float3(-0.46480, -0.03491, 0.24244),
    float3(0.45050, -0.12655, 0.29198),
    float3(0.41206, 0.30575, 0.26721),
    float3(-0.24601, -0.49250, 0.25390),
    float3(-0.45269, 0.14721, 0.41991),
    float3(-0.62926, 0.09561, 0.18940),
    float3(-0.35215, -0.34818, 0.48640),
    float3(0.31142, -0.52915, 0.38555),
    float3(-0.14212, 0.54593, 0.50425),
    float3(-0.40292, -0.56744, 0.37187),
    float3(0.43101, 0.61606, 0.33289),
    float3(-0.04647, -0.80724, 0.28171),
    float3(-0.49639, 0.48641, 0.55760),
    float3(-0.91425, 0.04703, 0.14300),
    float3(0.53260, -0.56645, 0.56801)
};
float SsaoNodePass(float2 uv, float3 viewPos, float3 viewNrm, float2 noiseScale) {
    float3 rv = gNoise.Sample(gPointWrap, uv * noiseScale).xyz * 2.0 - 1.0;
    float3 t = normalize(rv - viewNrm * dot(rv, viewNrm));
    float3x3 tbn = float3x3(t, cross(viewNrm, t), viewNrm);
    float occ = 0.0;
    [unroll]
    for (int i = 0; i < 48; ++i) {
        float3 sp = viewPos + mul(kSsaoKernelNodePass[i], tbn) * 0.5;
        float4 pp = mul(gProj, float4(sp, 1.0));
        float2 suv = pp.xy / pp.w * float2(0.5, -0.5) + 0.5;
        float d = gLinearDepth.SampleLevel(gPointClamp, suv, 0);
        occ += (d <= sp.z - 0.025 ? 1.0 : 0.0) * smoothstep(0.0, 1.0, 0.75 / abs(viewPos.z - d));
    }
    return 1.0 - occ / 48.0;
}

static const float2 kPoissonD018[48] = {
    float2(0.01645, 0.16271), float2(-0.45876, -0.60858), float2(0.00066, 0.83548),
    float2(0.14912, -0.36070), float2(-0.02425, -0.04335), float2(-0.43681, -0.05491),
    float2(-0.54266, 0.68011), float2(-0.62339, 0.29621), float2(0.04432, -0.92687),
    float2(-0.30901, 0.61801), float2(0.03838, -0.45903), float2(-0.85376, -0.18223),
    float2(0.11534, -0.50530), float2(0.32869, -0.07568), float2(0.34938, 0.32070),
    float2(-0.32351, -0.69580), float2(0.67067, 0.61286), float2(-0.58411, -0.64789),
    float2(0.63202, -0.10475), float2(-0.02489, -0.48092), float2(0.57706, -0.21544),
    float2(0.09208, 0.63240), float2(0.30393, -0.45890), float2(0.29530, -0.76787),
    float2(0.26177, 0.51704), float2(-0.56781, 0.35802), float2(-0.77037, 0.41643),
    float2(-0.37449, -0.28018), float2(-0.17452, -0.04075), float2(0.82541, -0.55711),
    float2(-0.46868, 0.14972), float2(-0.61434, -0.73899), float2(0.45156, -0.21371),
    float2(-0.11557, -0.13367), float2(0.37358, 0.72459), float2(-0.75788, -0.32170),
    float2(-0.00837, 0.43736), float2(0.07645, 0.29247), float2(0.11479, -0.45224),
    float2(-0.79053, 0.29662), float2(0.05388, 0.69990), float2(0.10187, -0.13440),
    float2(0.07164, -0.37170), float2(-0.82886, 0.03820), float2(0.37164, -0.24622),
    float2(0.62559, -0.26517), float2(-0.82996, -0.15895), float2(-0.01972, 0.51435)
};

static const float2 kPoisson94DB[96] = {
    float2(0.51583, 0.70973), float2(-0.47196, -0.59779), float2(-0.63748, 0.48014),
    float2(-0.46387, -0.39826), float2(-0.67496, -0.66399), float2(-0.88592, -0.16848),
    float2(0.75601, -0.53871), float2(-0.82307, 0.10446), float2(-0.33633, -0.07112),
    float2(-0.29239, -0.69206), float2(-0.45778, -0.40182), float2(0.46422, -0.34746),
    float2(-0.09570, -0.18848), float2(0.58460, 0.06835), float2(0.01981, 0.82839),
    float2(-0.59790, -0.29802), float2(0.13964, -0.41294), float2(-0.63629, -0.58780),
    float2(-0.26530, 0.88031), float2(-0.42244, -0.52894), float2(0.53313, 0.50271),
    float2(0.54434, -0.18022), float2(0.33426, 0.60375), float2(0.08643, -0.25268),
    float2(-0.50402, -0.20902), float2(0.09104, -0.41566), float2(-0.53040, 0.60854),
    float2(-0.34329, -0.55965), float2(-0.25022, 0.14330), float2(0.11978, 0.50024),
    float2(-0.44935, 0.33291), float2(-0.75276, 0.54789), float2(-0.93102, 0.23203),
    float2(-0.76882, 0.44548), float2(0.44705, -0.22491), float2(-0.22992, 0.24082),
    float2(-0.36552, -0.20220), float2(-0.62248, -0.08072), float2(0.23881, 0.07925),
    float2(0.24042, 0.18840), float2(-0.95687, -0.14468), float2(0.68492, 0.41764),
    float2(0.30637, 0.08467), float2(-0.73606, 0.43197), float2(-0.33675, 0.12296),
    float2(-0.05875, -0.80095), float2(0.71055, 0.13453), float2(-0.13225, 0.30931),
    float2(0.03500, -0.85073), float2(-0.95107, -0.19790), float2(0.51459, 0.69378),
    float2(-0.81637, -0.14090), float2(0.47872, 0.02538), float2(-0.59711, 0.72984),
    float2(-0.31816, 0.60931), float2(0.18768, -0.11345), float2(-0.14279, 0.24589),
    float2(-0.15988, 0.87812), float2(0.11279, -0.92121), float2(0.52532, -0.57011),
    float2(0.01834, -0.10774), float2(-0.51162, 0.42779), float2(-0.39665, 0.00371),
    float2(-0.32065, -0.72320), float2(-0.64160, -0.24800), float2(0.29016, 0.90128),
    float2(-0.41577, 0.38396), float2(-0.83672, -0.23434), float2(-0.10266, 0.14454),
    float2(-0.58561, 0.37628), float2(-0.53738, 0.20316), float2(0.06994, -0.77048),
    float2(-0.05471, 0.38880), float2(0.08186, 0.80854), float2(0.35053, 0.53810),
    float2(0.36266, 0.61431), float2(0.23391, 0.05103), float2(0.47632, -0.46157),
    float2(-0.88654, -0.05932), float2(-0.95690, 0.25255), float2(0.60121, -0.75731),
    float2(-0.32864, 0.76684), float2(-0.12554, 0.64361), float2(0.94986, -0.15548),
    float2(-0.65640, -0.16351), float2(-0.03069, 0.62447), float2(-0.34513, -0.85205),
    float2(-0.51744, 0.51647), float2(-0.42694, 0.44792), float2(-0.97094, -0.06656),
    float2(-0.29628, -0.09396), float2(-0.14723, -0.21581), float2(-0.14807, 0.76065),
    float2(-0.42579, -0.50290), float2(-0.33034, -0.53845), float2(0.38564, -0.25958)
};

static const float2 kPoissonCAA6[96] = {
    float2(-0.60589, 0.35153), float2(-0.02548, 0.50292), float2(-0.89210, 0.41878),
    float2(0.95203, 0.04885), float2(-0.91738, 0.20009), float2(0.59044, -0.56198),
    float2(0.26650, 0.58641), float2(-0.73555, -0.63280), float2(0.62463, -0.75338),
    float2(0.72750, 0.68168), float2(0.35287, -0.81763), float2(0.03900, -0.94169),
    float2(0.75395, 0.17302), float2(0.11645, -0.84846), float2(-0.84207, -0.53261),
    float2(-0.53549, -0.58807), float2(0.04664, 0.88701), float2(0.40287, -0.73410),
    float2(0.52590, -0.43044), float2(-0.68956, 0.35420), float2(-0.93437, -0.28237),
    float2(-0.68212, 0.58757), float2(-0.30153, 0.60554), float2(0.17233, -0.87416),
    float2(0.53125, 0.18199), float2(-0.29417, 0.86729), float2(0.12951, 0.67740),
    float2(-0.33108, -0.11546), float2(-0.11194, 0.95067), float2(0.40285, 0.61081),
    float2(0.02192, 0.92326), float2(-0.20085, 0.31238), float2(-0.58211, 0.05145),
    float2(0.09408, 0.29403), float2(0.84232, -0.18596), float2(-0.85165, -0.14775),
    float2(-0.30642, -0.16628), float2(-0.19189, 0.10510), float2(-0.11305, 0.28340),
    float2(-0.89950, 0.02861), float2(0.16879, -0.09487), float2(-0.45747, 0.29034),
    float2(-0.24794, -0.32270), float2(-0.28343, 0.73410), float2(0.43597, -0.86613),
    float2(-0.16074, 0.05381), float2(0.20079, -0.68567), float2(0.29147, -0.68649),
    float2(-0.91579, 0.12478), float2(0.60142, -0.33638), float2(-0.24178, -0.76991),
    float2(-0.63000, 0.48894), float2(-0.78754, 0.49217), float2(-0.72352, 0.61193),
    float2(0.77888, 0.29940), float2(-0.39619, 0.87903), float2(0.30875, -0.28995),
    float2(-0.05377, -0.98608), float2(-0.76355, -0.09338), float2(-0.11841, -0.38572),
    float2(-0.79584, 0.14501), float2(-0.75360, -0.64186), float2(-0.87016, -0.43663),
    float2(0.19677, -0.25999), float2(-0.95504, -0.00349), float2(-0.18950, 0.37131),
    float2(-0.23746, 0.26257), float2(-0.02258, -0.37992), float2(0.70605, -0.00310),
    float2(0.07776, 0.02999), float2(0.39966, 0.84521), float2(0.53285, -0.54620),
    float2(0.40374, -0.18548), float2(0.96246, -0.12645), float2(-0.45131, 0.74800),
    float2(-0.33114, -0.35623), float2(-0.03600, 0.90626), float2(-0.98411, 0.06556),
    float2(0.15009, 0.53747), float2(0.00079, -0.52423), float2(-0.67885, 0.19055),
    float2(0.55487, -0.75062), float2(0.42606, -0.70738), float2(-0.23813, -0.84081),
    float2(-0.51426, -0.27425), float2(0.71242, -0.69094), float2(0.01393, 0.85014),
    float2(0.25362, 0.40455), float2(-0.35529, 0.57560), float2(-0.90647, -0.12158),
    float2(0.23111, 0.17584), float2(0.70371, -0.64686), float2(-0.53615, -0.45033),
    float2(0.43192, 0.33859), float2(-0.36384, 0.43343), float2(0.79031, -0.29203)
};

#define TILE_LaneCull 16
groupshared uint gMinZLaneCull, gMaxZLaneCull, gCountLaneCull;
groupshared uint gListLaneCull[128];
[numthreads(TILE_LaneCull, TILE_LaneCull, 1)]
void MainLaneCull(uint3 gid : SV_GroupID, uint3 tid : SV_GroupThreadID, uint gi : SV_GroupIndex) {
    if (gi == 0) { gMinZLaneCull = 0x7F7FFFFF; gMaxZLaneCull = 0; gCountLaneCull = 0; }
    GroupMemoryBarrierWithGroupSync();
    uint2 px = gid.xy * TILE_LaneCull + tid.xy;
    float z = gDepth.Load(int3(px, 0));
    InterlockedMin(gMinZLaneCull, asuint(z));
    InterlockedMax(gMaxZLaneCull, asuint(z));
    GroupMemoryBarrierWithGroupSync();
    float zmin = asfloat(gMinZLaneCull), zmax = asfloat(gMaxZLaneCull);
    for (uint i = gi; i < gLightCount; i += TILE_LaneCull * TILE_LaneCull) {
        Light l = gLights[i];
        float dz = l.viewPos.z;
        if (dz + l.radius < zmin || dz - l.radius > zmax) continue;
        uint slot;
        InterlockedAdd(gCountLaneCull, 1, slot);
        if (slot < 128) gListLaneCull[slot] = i;
    }
    GroupMemoryBarrierWithGroupSync();
    if (gi == 0) {
        uint tileIdx = gid.y * gTilesX + gid.x;
        gTileCounts[tileIdx] = min(gCountLaneCull, 128u);
    }
    for (uint j = gi; j < min(gCountLaneCull, 128u); j += TILE_LaneCull * TILE_LaneCull)
        gTileLights[(gid.y * gTilesX + gid.x) * 128 + j] = gListLaneCull[j];
}

static const float3 kSsaoKernelGlyphPassLocal[32] = {
    float3(0.06550, -0.07255, 0.02113),
    float3(0.00203, -0.04740, 0.08902),
    float3(-0.09190, -0.03827, 0.02839),
    float3(0.02521, 0.03008, 0.10052),
    float3(0.08013, 0.06748, 0.04512),
    float3(0.08341, -0.08300, 0.03212),
    float3(0.12393, 0.03248, 0.03028),
    float3(0.00328, 0.08366, 0.11601),
    float3(-0.10339, -0.10281, 0.05617),
    float3(0.11519, 0.11723, 0.04789),
    float3(-0.00075, 0.16227, 0.09472),
    float3(0.14282, -0.14773, 0.01891),
    float3(0.08994, 0.00645, 0.20784),
    float3(-0.24285, -0.03310, 0.04120),
    float3(-0.07356, -0.21204, 0.15413),
    float3(0.18250, 0.18301, 0.14785),
    float3(-0.20528, 0.20896, 0.14078),
    float3(0.02677, -0.27222, 0.22471),
    float3(0.23124, -0.20792, 0.22658),
    float3(0.31925, -0.13541, 0.23210),
    float3(0.34512, 0.25516, 0.14035),
    float3(-0.21642, -0.34502, 0.26809),
    float3(0.31609, 0.30026, 0.29320),
    float3(-0.34896, 0.31069, 0.31758),
    float3(-0.20580, -0.43845, 0.36462),
    float3(-0.56733, -0.08332, 0.30463),
    float3(0.19116, 0.48552, 0.45778),
    float3(0.48357, 0.55786, 0.06022),
    float3(-0.28256, 0.63214, 0.37839),
    float3(-0.32723, -0.24340, 0.73339),
    float3(0.56710, 0.36442, 0.58267),
    float3(0.59689, 0.54917, 0.48421)
};
float SsaoGlyphPassLocal(float2 uv, float3 viewPos, float3 viewNrm, float2 noiseScale) {
    float3 rv = gNoise.Sample(gPointWrap, uv * noiseScale).xyz * 2.0 - 1.0;
    float3 t = normalize(rv - viewNrm * dot(rv, viewNrm));
    float3x3 tbn = float3x3(t, cross(viewNrm, t), viewNrm);
    float occ = 0.0;
    [unroll]
    for (int i = 0; i < 32; ++i) {
        float3 sp = viewPos + mul(kSsaoKernelGlyphPassLocal[i], tbn) * 0.4;
        float4 pp = mul(gProj, float4(sp, 1.0));
        float2 suv = pp.xy / pp.w * float2(0.5, -0.5) + 0.5;
        float d = gLinearDepth.SampleLevel(gPointClamp, suv, 0);
        occ += (d <= sp.z - 0.025 ? 1.0 : 0.0) * smoothstep(0.0, 1.0, 0.5 / abs(viewPos.z - d));
    }
    return 1.0 - occ / 32.0;
}

static const float3 kSsaoKernelPacketPass[24] = {
    float3(-0.09259, -0.01245, 0.03567),
    float3(-0.01503, 0.07732, 0.06412),
    float3(-0.03117, 0.09698, 0.03021),
    float3(-0.01780, -0.08111, 0.07820),
    float3(-0.06640, -0.03944, 0.09829),
    float3(-0.11287, 0.04999, 0.06403),
    float3(-0.00677, -0.10085, 0.11915),
    float3(-0.04467, -0.09578, 0.14144),
    float3(-0.00923, 0.18853, 0.06611),
    float3(-0.19466, -0.06635, 0.09507),
    float3(-0.10721, 0.15494, 0.17367),
    float3(-0.02687, 0.26747, 0.10628),
    float3(-0.14060, -0.23728, 0.17191),
    float3(0.27290, 0.16809, 0.17266),
    float3(-0.19966, 0.31154, 0.16769),
    float3(-0.23818, -0.15653, 0.35025),
    float3(0.35243, -0.19684, 0.29504),
    float3(0.42010, -0.35444, 0.04597),
    float3(0.08137, 0.47407, 0.36903),
    float3(0.17796, -0.06291, 0.63667),
    float3(0.45360, 0.42003, 0.37875),
    float3(-0.20814, -0.29641, 0.70103),
    float3(0.51782, -0.48985, 0.47441),
    float3(-0.46840, 0.41361, 0.68414)
};
float SsaoPacketPass(float2 uv, float3 viewPos, float3 viewNrm, float2 noiseScale) {
    float3 rv = gNoise.Sample(gPointWrap, uv * noiseScale).xyz * 2.0 - 1.0;
    float3 t = normalize(rv - viewNrm * dot(rv, viewNrm));
    float3x3 tbn = float3x3(t, cross(viewNrm, t), viewNrm);
    float occ = 0.0;
    [unroll]
    for (int i = 0; i < 24; ++i) {
        float3 sp = viewPos + mul(kSsaoKernelPacketPass[i], tbn) * 0.5;
        float4 pp = mul(gProj, float4(sp, 1.0));
        float2 suv = pp.xy / pp.w * float2(0.5, -0.5) + 0.5;
        float d = gLinearDepth.SampleLevel(gPointClamp, suv, 0);
        occ += (d <= sp.z - 0.025 ? 1.0 : 0.0) * smoothstep(0.0, 1.0, 0.75 / abs(viewPos.z - d));
    }
    return 1.0 - occ / 24.0;
}

#define TILE_SocketCull 16
groupshared uint gMinZSocketCull, gMaxZSocketCull, gCountSocketCull;
groupshared uint gListSocketCull[128];
[numthreads(TILE_SocketCull, TILE_SocketCull, 1)]
void MainSocketCull(uint3 gid : SV_GroupID, uint3 tid : SV_GroupThreadID, uint gi : SV_GroupIndex) {
    if (gi == 0) { gMinZSocketCull = 0x7F7FFFFF; gMaxZSocketCull = 0; gCountSocketCull = 0; }
    GroupMemoryBarrierWithGroupSync();
    uint2 px = gid.xy * TILE_SocketCull + tid.xy;
    float z = gDepth.Load(int3(px, 0));
    InterlockedMin(gMinZSocketCull, asuint(z));
    InterlockedMax(gMaxZSocketCull, asuint(z));
    GroupMemoryBarrierWithGroupSync();
    float zmin = asfloat(gMinZSocketCull), zmax = asfloat(gMaxZSocketCull);
    for (uint i = gi; i < gLightCount; i += TILE_SocketCull * TILE_SocketCull) {
        Light l = gLights[i];
        float dz = l.viewPos.z;
        if (dz + l.radius < zmin || dz - l.radius > zmax) continue;
        uint slot;
        InterlockedAdd(gCountSocketCull, 1, slot);
        if (slot < 128) gListSocketCull[slot] = i;
    }
    GroupMemoryBarrierWithGroupSync();
    if (gi == 0) {
        uint tileIdx = gid.y * gTilesX + gid.x;
        gTileCounts[tileIdx] = min(gCountSocketCull, 128u);
    }
    for (uint j = gi; j < min(gCountSocketCull, 128u); j += TILE_SocketCull * TILE_SocketCull)
        gTileLights[(gid.y * gTilesX + gid.x) * 128 + j] = gListSocketCull[j];
}

static const float2 kPoissonC25F[32] = {
    float2(-0.48178, 0.36797), float2(-0.08130, 0.24248), float2(0.48508, -0.72948),
    float2(-0.45307, -0.36405), float2(0.78816, 0.53500), float2(-0.56616, 0.46849),
    float2(-0.85651, -0.47813), float2(-0.38755, -0.87044), float2(-0.56212, -0.53813),
    float2(-0.66463, -0.58111), float2(0.68182, 0.40478), float2(-0.23151, 0.24380),
    float2(-0.68147, -0.66663), float2(0.93747, 0.30310), float2(0.13642, -0.46015),
    float2(-0.04289, 0.76483), float2(-0.04902, -0.80703), float2(0.09647, 0.34889),
    float2(-0.33957, 0.69120), float2(0.17083, 0.12311), float2(-0.58784, -0.47621),
    float2(-0.21723, 0.76560), float2(0.78640, 0.35000), float2(-0.02233, 0.53232),
    float2(0.91670, -0.35277), float2(-0.19650, -0.01435), float2(-0.32268, 0.93679),
    float2(0.12425, -0.22506), float2(0.66228, 0.57127), float2(0.28180, 0.94641),
    float2(0.54392, 0.49346), float2(-0.35978, 0.81059)
};

float3 KarisCursorPassStable(float3 c) { return c / (1.0 + dot(c, float3(0.2126, 0.7152, 0.0722))); }
float3 DownCursorPassStable(Texture2D src, SamplerState s, float2 uv, float2 texel) {
    float3 a = src.Sample(s, uv + texel * float2(-2, -2)).rgb, b = src.Sample(s, uv + texel * float2(0, -2)).rgb, c = src.Sample(s, uv + texel * float2(2, -2)).rgb;
    float3 d = src.Sample(s, uv + texel * float2(-1, -1)).rgb, e = src.Sample(s, uv + texel * float2(1, -1)).rgb;
    float3 f = src.Sample(s, uv + texel * float2(-2, 0)).rgb, g = src.Sample(s, uv).rgb, h = src.Sample(s, uv + texel * float2(2, 0)).rgb;
    float3 i = src.Sample(s, uv + texel * float2(-1, 1)).rgb, j = src.Sample(s, uv + texel * float2(1, 1)).rgb;
    float3 k = src.Sample(s, uv + texel * float2(-2, 2)).rgb, l = src.Sample(s, uv + texel * float2(0, 2)).rgb, m = src.Sample(s, uv + texel * float2(2, 2)).rgb;
    float3 g0 = KarisCursorPassStable((a + b + f + g) * 0.25), g1 = KarisCursorPassStable((b + c + g + h) * 0.25), g2 = KarisCursorPassStable((f + g + k + l) * 0.25), g3 = KarisCursorPassStable((g + h + l + m) * 0.25), g4 = KarisCursorPassStable((d + e + i + j) * 0.25);
    return g0 * 0.125 + g1 * 0.125 + g2 * 0.125 + g3 * 0.125 + g4 * 0.5;
}
float3 UpCursorPassStable(Texture2D src, SamplerState s, float2 uv, float2 texel, float radius) {
    float4 o = texel.xyxy * float4(1, 1, -1, 0) * radius;
    float3 sum = src.Sample(s, uv - o.xy).rgb + 2 * src.Sample(s, uv - o.wy).rgb + src.Sample(s, uv + o.zy).rgb;
    sum += 2 * src.Sample(s, uv - o.xw).rgb + 4 * src.Sample(s, uv).rgb + 2 * src.Sample(s, uv + o.xw).rgb;
    sum += src.Sample(s, uv - o.zy).rgb + 2 * src.Sample(s, uv + o.wy).rgb + src.Sample(s, uv + o.xy).rgb;
    return sum * 0.0625;
}

float3 KarisRegionPassLinear(float3 c) { return c / (1.0 + dot(c, float3(0.2126, 0.7152, 0.0722))); }
float3 DownRegionPassLinear(Texture2D src, SamplerState s, float2 uv, float2 texel) {
    float3 a = src.Sample(s, uv + texel * float2(-2, -2)).rgb, b = src.Sample(s, uv + texel * float2(0, -2)).rgb, c = src.Sample(s, uv + texel * float2(2, -2)).rgb;
    float3 d = src.Sample(s, uv + texel * float2(-1, -1)).rgb, e = src.Sample(s, uv + texel * float2(1, -1)).rgb;
    float3 f = src.Sample(s, uv + texel * float2(-2, 0)).rgb, g = src.Sample(s, uv).rgb, h = src.Sample(s, uv + texel * float2(2, 0)).rgb;
    float3 i = src.Sample(s, uv + texel * float2(-1, 1)).rgb, j = src.Sample(s, uv + texel * float2(1, 1)).rgb;
    float3 k = src.Sample(s, uv + texel * float2(-2, 2)).rgb, l = src.Sample(s, uv + texel * float2(0, 2)).rgb, m = src.Sample(s, uv + texel * float2(2, 2)).rgb;
    float3 g0 = KarisRegionPassLinear((a + b + f + g) * 0.25), g1 = KarisRegionPassLinear((b + c + g + h) * 0.25), g2 = KarisRegionPassLinear((f + g + k + l) * 0.25), g3 = KarisRegionPassLinear((g + h + l + m) * 0.25), g4 = KarisRegionPassLinear((d + e + i + j) * 0.25);
    return g0 * 0.125 + g1 * 0.125 + g2 * 0.125 + g3 * 0.125 + g4 * 0.5;
}
float3 UpRegionPassLinear(Texture2D src, SamplerState s, float2 uv, float2 texel, float radius) {
    float4 o = texel.xyxy * float4(1, 1, -1, 0) * radius;
    float3 sum = src.Sample(s, uv - o.xy).rgb + 2 * src.Sample(s, uv - o.wy).rgb + src.Sample(s, uv + o.zy).rgb;
    sum += 2 * src.Sample(s, uv - o.xw).rgb + 4 * src.Sample(s, uv).rgb + 2 * src.Sample(s, uv + o.xw).rgb;
    sum += src.Sample(s, uv - o.zy).rgb + 2 * src.Sample(s, uv + o.wy).rgb + src.Sample(s, uv + o.xy).rgb;
    return sum * (1.0 / 16.0) * 1.02;
}

static const float2 kPoissonF7C0[64] = {
    float2(0.35362, 0.44457), float2(0.24977, 0.28636), float2(-0.41915, -0.29340),
    float2(-0.16621, -0.85250), float2(-0.14643, 0.67096), float2(-0.26620, -0.64853),
    float2(-0.03219, -0.58736), float2(0.38137, -0.48861), float2(-0.46911, 0.23446),
    float2(0.26483, 0.60135), float2(0.97012, 0.01419), float2(0.38915, 0.07706),
    float2(-0.18545, 0.21022), float2(0.74757, 0.12167), float2(-0.46212, 0.70369),
    float2(-0.65760, 0.47852), float2(-0.40583, -0.61929), float2(-0.55225, 0.26828),
    float2(-0.06664, -0.13440), float2(-0.40736, 0.20818), float2(0.05625, 0.71699),
    float2(0.40691, -0.03643), float2(-0.20463, 0.74118), float2(-0.95544, 0.17892),
    float2(0.41638, 0.47008), float2(-0.48395, 0.44069), float2(-0.16691, 0.98189),
    float2(-0.95137, -0.24861), float2(-0.52839, 0.55641), float2(0.73446, -0.61249),
    float2(0.32533, 0.92485), float2(-0.01344, 0.07308), float2(-0.66815, 0.61186),
    float2(-0.24963, 0.23246), float2(-0.11531, -0.76489), float2(0.29707, 0.45320),
    float2(-0.26271, 0.88496), float2(-0.22810, 0.62880), float2(-0.22520, -0.62705),
    float2(0.06601, 0.50836), float2(-0.52878, 0.79234), float2(-0.24695, -0.84787),
    float2(-0.91084, 0.24306), float2(0.66071, 0.48716), float2(0.38967, 0.06429),
    float2(-0.47049, 0.24841), float2(-0.28150, 0.28964), float2(0.31818, -0.61767),
    float2(-0.95068, 0.15060), float2(0.13973, 0.05908), float2(0.50777, -0.68136),
    float2(0.68768, -0.69668), float2(-0.48620, 0.61257), float2(-0.76093, -0.44658),
    float2(0.60970, -0.51453), float2(-0.93481, -0.04573), float2(-0.68443, 0.54944),
    float2(-0.14661, -0.48401), float2(0.58533, -0.21686), float2(-0.22498, -0.70857),
    float2(0.11055, -0.20719), float2(-0.61035, -0.25621), float2(0.22448, 0.66976),
    float2(0.81726, -0.38213)
};

static const float2 kPoisson3E7F[24] = {
    float2(0.05882, -0.81303), float2(0.48894, -0.47406), float2(0.16080, -0.42866),
    float2(-0.79671, 0.23192), float2(-0.20750, 0.44445), float2(-0.74348, 0.54519),
    float2(0.19899, 0.40870), float2(0.06310, -0.34835), float2(0.29102, -0.76596),
    float2(0.40676, 0.11869), float2(0.16941, -0.23400), float2(0.03522, -0.33477),
    float2(0.32751, -0.04705), float2(0.78522, -0.58446), float2(0.77463, 0.30356),
    float2(0.26052, 0.48463), float2(0.77895, 0.40580), float2(0.26583, -0.51176),
    float2(-0.78054, 0.36240), float2(-0.33396, -0.27523), float2(0.16373, -0.26123),
    float2(0.46025, -0.25293), float2(-0.14640, 0.31978), float2(0.07258, -0.51100)
};

static const float2 kPoisson5CA4[96] = {
    float2(-0.38372, 0.71526), float2(-0.25713, 0.76498), float2(-0.25593, -0.85484),
    float2(-0.36334, -0.11181), float2(0.41275, 0.09623), float2(0.57760, 0.04485),
    float2(-0.59045, -0.45421), float2(-0.12415, -0.30720), float2(0.38198, -0.45899),
    float2(-0.10285, -0.70464), float2(0.09311, 0.29756), float2(-0.14640, -0.11515),
    float2(0.35592, 0.16490), float2(0.27205, -0.52923), float2(0.91412, -0.14125),
    float2(-0.73009, 0.09637), float2(-0.56092, 0.12624), float2(-0.61666, 0.74849),
    float2(0.43305, -0.31504), float2(0.40450, 0.39792), float2(-0.64258, 0.02508),
    float2(0.27824, -0.15641), float2(-0.09985, 0.32759), float2(0.23796, 0.86407),
    float2(0.48083, 0.42378), float2(0.39852, -0.34587), float2(0.63013, -0.10451),
    float2(-0.23058, -0.68498), float2(-0.81549, 0.35352), float2(0.17404, -0.97339),
    float2(-0.24862, 0.32988), float2(-0.56187, -0.62393), float2(0.33316, -0.14421),
    float2(0.16114, -0.59538), float2(0.80862, -0.48020), float2(0.30127, 0.16985),
    float2(-0.01349, 0.53027), float2(0.03972, -0.91251), float2(-0.32310, 0.54138),
    float2(0.69156, 0.22315), float2(0.35494, 0.41479), float2(-0.05151, 0.83529),
    float2(0.10831, 0.32840), float2(-0.50115, -0.80325), float2(-0.36211, 0.84725),
    float2(0.51198, -0.34488), float2(-0.09249, 0.68611), float2(-0.06179, -0.77454),
    float2(0.23210, -0.45925), float2(-0.08355, 0.59546), float2(0.02723, -0.43796),
    float2(0.94007, 0.05180), float2(-0.04475, -0.37735), float2(-0.09738, 0.80158),
    float2(0.90667, -0.16393), float2(-0.64249, -0.30643), float2(-0.93333, -0.07868),
    float2(-0.83802, 0.45433), float2(-0.47139, 0.57749), float2(0.31090, 0.74082),
    float2(-0.33095, 0.26474), float2(-0.26332, -0.74245), float2(0.52438, 0.52124),
    float2(-0.22729, 0.84971), float2(-0.14745, -0.67475), float2(0.37598, 0.32696),
    float2(0.17162, -0.34459), float2(-0.68420, -0.26712), float2(-0.86585, 0.25138),
    float2(0.74771, 0.17996), float2(0.02227, -0.78565), float2(-0.22926, 0.25301),
    float2(-0.13506, -0.06049), float2(0.28504, -0.64838), float2(-0.04806, -0.27937),
    float2(-0.53718, 0.06123), float2(-0.02214, -0.66418), float2(0.07542, 0.90646),
    float2(-0.05418, 0.59821), float2(0.69770, -0.08342), float2(-0.96009, -0.03954),
    float2(0.57868, 0.60903), float2(0.81465, -0.34477), float2(0.45921, -0.70961),
    float2(-0.11741, -0.30475), float2(0.48783, -0.40736), float2(0.29307, -0.72340),
    float2(-0.04785, -0.04286), float2(0.29104, 0.08914), float2(0.60809, 0.08110),
    float2(0.16905, 0.25068), float2(-0.80295, -0.08234), float2(-0.82765, -0.49670),
    float2(0.33161, -0.80763), float2(-0.34761, -0.55037), float2(-0.29082, 0.25526)
};

