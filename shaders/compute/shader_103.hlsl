// compute/shader_103.hlsl -- ath shader 41.30-beta
#include "/Engine/Global/common.ush"
static const float2 kPoisson3DB1[16] = {
    float2(0.53236, 0.67146), float2(0.91795, -0.09782), float2(0.62847, 0.16401),
    float2(0.10578, -0.49813), float2(-0.52693, -0.26356), float2(0.51680, 0.72364),
    float2(0.42558, 0.39843), float2(0.61864, -0.04947), float2(0.77974, 0.11500),
    float2(-0.37596, 0.26372), float2(-0.51251, -0.57858), float2(-0.50560, 0.49305),
    float2(0.36791, 0.24747), float2(0.86406, -0.25821), float2(0.13836, -0.59399),
    float2(-0.72156, -0.29401)
};

static const float3 kSsaoKernelNodePass[16] = {
    float3(-0.01956, -0.06430, 0.07404),
    float3(0.09470, -0.04012, 0.01177),
    float3(0.08337, -0.02759, 0.07279),
    float3(-0.04555, -0.11917, 0.03245),
    float3(-0.04327, 0.06114, 0.13712),
    float3(0.00182, 0.13404, 0.13166),
    float3(0.15403, -0.07127, 0.15009),
    float3(0.25973, 0.06563, 0.04857),
    float3(0.16844, -0.19396, 0.19908),
    float3(-0.05472, -0.19570, 0.32673),
    float3(0.16715, -0.05167, 0.41629),
    float3(-0.41351, -0.13776, 0.29337),
    float3(0.29987, -0.41426, 0.32558),
    float3(0.30453, -0.44904, 0.43296),
    float3(0.35337, 0.52275, 0.47380),
    float3(-0.41246, 0.28202, 0.73773)
};
float SsaoNodePass(float2 uv, float3 viewPos, float3 viewNrm, float2 noiseScale) {
    float3 rv = gNoise.Sample(gPointWrap, uv * noiseScale).xyz * 2.0 - 1.0;
    float3 t = normalize(rv - viewNrm * dot(rv, viewNrm));
    float3x3 tbn = float3x3(t, cross(viewNrm, t), viewNrm);
    float occ = 0.0;
    [unroll]
    for (int i = 0; i < 16; ++i) {
        float3 sp = viewPos + mul(kSsaoKernelNodePass[i], tbn) * 0.4;
        float4 pp = mul(gProj, float4(sp, 1.0));
        float2 suv = pp.xy / pp.w * float2(0.5, -0.5) + 0.5;
        float d = gLinearDepth.SampleLevel(gPointClamp, suv, 0);
        occ += (d <= sp.z - 0.04 ? 1.0 : 0.0) * smoothstep(0.0, 1.0, 0.75 / abs(viewPos.z - d));
    }
    return 1.0 - occ / 16.0;
}

static const float3 kSsaoKernelVoicePassShared[32] = {
    float3(0.07030, 0.05606, 0.04377),
    float3(0.09013, 0.01902, 0.04113),
    float3(-0.07286, -0.03314, 0.06564),
    float3(-0.06022, 0.04704, 0.07619),
    float3(-0.06996, -0.03594, 0.08261),
    float3(-0.06685, 0.07344, 0.07082),
    float3(-0.00627, 0.06500, 0.11430),
    float3(0.09433, 0.05917, 0.08983),
    float3(-0.08184, -0.00163, 0.13309),
    float3(-0.06327, 0.11611, 0.10872),
    float3(0.10554, -0.05278, 0.14622),
    float3(-0.15087, 0.01511, 0.13996),
    float3(0.17536, -0.14288, 0.01288),
    float3(-0.22577, -0.00641, 0.10371),
    float3(-0.22828, -0.13698, 0.05704),
    float3(0.17940, 0.20607, 0.11835),
    float3(-0.18253, -0.11276, 0.24412),
    float3(0.25350, -0.22746, 0.09653),
    float3(-0.18994, -0.23626, 0.23696),
    float3(0.05144, 0.38405, 0.15486),
    float3(0.36497, -0.25102, 0.08771),
    float3(-0.07685, -0.35474, 0.32558),
    float3(-0.22250, -0.46058, 0.12000),
    float3(-0.47748, -0.28830, 0.08974),
    float3(0.36110, -0.02703, 0.48623),
    float3(0.31992, 0.02942, 0.56426),
    float3(0.31519, 0.45942, 0.41403),
    float3(-0.24134, 0.19773, 0.67181),
    float3(0.53840, 0.45373, 0.35620),
    float3(0.48428, 0.68310, 0.05515),
    float3(0.12344, -0.31427, 0.82456),
    float3(-0.82815, 0.38223, 0.24575)
};
float SsaoVoicePassShared(float2 uv, float3 viewPos, float3 viewNrm, float2 noiseScale) {
    float3 rv = gNoise.Sample(gPointWrap, uv * noiseScale).xyz * 2.0 - 1.0;
    float3 t = normalize(rv - viewNrm * dot(rv, viewNrm));
    float3x3 tbn = float3x3(t, cross(viewNrm, t), viewNrm);
    float occ = 0.0;
    [unroll]
    for (int i = 0; i < 32; ++i) {
        float3 sp = viewPos + mul(kSsaoKernelVoicePassShared[i], tbn) * 1.0;
        float4 pp = mul(gProj, float4(sp, 1.0));
        float2 suv = pp.xy / pp.w * float2(0.5, -0.5) + 0.5;
        float d = gLinearDepth.SampleLevel(gPointClamp, suv, 0);
        occ += (d <= sp.z - 0.025 ? 1.0 : 0.0) * smoothstep(0.0, 1.0, 1.0 / abs(viewPos.z - d));
    }
    return 1.0 - occ / 32.0;
}

#define TILE_SpanCullFast 8
groupshared uint gMinZSpanCullFast, gMaxZSpanCullFast, gCountSpanCullFast;
groupshared uint gListSpanCullFast[128];
[numthreads(TILE_SpanCullFast, TILE_SpanCullFast, 1)]
void MainSpanCullFast(uint3 gid : SV_GroupID, uint3 tid : SV_GroupThreadID, uint gi : SV_GroupIndex) {
    if (gi == 0) { gMinZSpanCullFast = 0x7F7FFFFF; gMaxZSpanCullFast = 0; gCountSpanCullFast = 0; }
    GroupMemoryBarrierWithGroupSync();
    uint2 px = gid.xy * TILE_SpanCullFast + tid.xy;
    float z = gDepth.Load(int3(px, 0));
    InterlockedMin(gMinZSpanCullFast, asuint(z));
    InterlockedMax(gMaxZSpanCullFast, asuint(z));
    GroupMemoryBarrierWithGroupSync();
    float zmin = asfloat(gMinZSpanCullFast), zmax = asfloat(gMaxZSpanCullFast);
    for (uint i = gi; i < gLightCount; i += TILE_SpanCullFast * TILE_SpanCullFast) {
        Light l = gLights[i];
        float dz = l.viewPos.z;
        if (dz + l.radius < zmin || dz - l.radius > zmax) continue;
        uint slot;
        InterlockedAdd(gCountSpanCullFast, 1, slot);
        if (slot < 128) gListSpanCullFast[slot] = i;
    }
    GroupMemoryBarrierWithGroupSync();
    if (gi == 0) {
        uint tileIdx = gid.y * gTilesX + gid.x;
        gTileCounts[tileIdx] = min(gCountSpanCullFast, 128u);
    }
    for (uint j = gi; j < min(gCountSpanCullFast, 128u); j += TILE_SpanCullFast * TILE_SpanCullFast)
        gTileLights[(gid.y * gTilesX + gid.x) * 128 + j] = gListSpanCullFast[j];
}

static const float2 kPoisson33A0[128] = {
    float2(0.68915, -0.21071), float2(-0.12917, 0.65900), float2(-0.08064, 0.60452),
    float2(0.44273, 0.59436), float2(-0.12055, -0.76633), float2(0.66606, -0.09496),
    float2(-0.21244, 0.37931), float2(0.40016, -0.78157), float2(0.07509, -0.64352),
    float2(-0.96061, -0.23979), float2(-0.73999, -0.28723), float2(-0.00184, 0.23529),
    float2(0.55535, -0.66808), float2(0.15465, -0.48767), float2(-0.56753, -0.27563),
    float2(0.14254, -0.04418), float2(-0.15046, -0.51388), float2(-0.10160, -0.15738),
    float2(-0.12308, 0.54225), float2(-0.36779, 0.55272), float2(-0.51840, -0.77816),
    float2(0.59117, -0.30046), float2(0.41772, -0.11902), float2(-0.67384, 0.50994),
    float2(-0.47712, -0.55695), float2(-0.19005, 0.94346), float2(0.78943, 0.23993),
    float2(-0.10881, 0.87752), float2(0.45602, 0.22539), float2(-0.08189, -0.99405),
    float2(0.33482, -0.16413), float2(0.80339, -0.42790), float2(-0.30651, -0.18689),
    float2(-0.20613, -0.50463), float2(0.63591, -0.62806), float2(0.14227, 0.54197),
    float2(-0.70200, -0.42109), float2(0.75655, 0.11323), float2(-0.02662, 0.01240),
    float2(-0.03882, -0.05046), float2(-0.02249, 0.10753), float2(0.36234, 0.13023),
    float2(0.32540, 0.90565), float2(-0.27914, -0.81306), float2(-0.69408, -0.33663),
    float2(-0.10007, -0.31145), float2(0.62075, -0.58182), float2(0.14959, 0.95232),
    float2(0.92253, 0.19797), float2(-0.40283, -0.78376), float2(-0.57373, -0.29024),
    float2(0.10798, -0.41541), float2(-0.14768, -0.63449), float2(-0.66270, 0.29420),
    float2(-0.42968, -0.58739), float2(-0.75757, 0.40876), float2(0.12613, 0.70017),
    float2(-0.01772, -0.60173), float2(-0.01062, -0.45793), float2(-0.39119, -0.50260),
    float2(-0.00928, 0.24983), float2(-0.45341, -0.02154), float2(0.71172, 0.68057),
    float2(0.66360, -0.68460), float2(-0.73617, -0.43771), float2(-0.35738, -0.24425),
    float2(0.87256, -0.26459), float2(0.25914, -0.82295), float2(-0.11218, -0.88749),
    float2(-0.07257, 0.71105), float2(0.60536, -0.46580), float2(0.65107, -0.27295),
    float2(0.35719, -0.17765), float2(-0.51303, 0.32744), float2(0.78251, 0.07461),
    float2(-0.43916, 0.15250), float2(0.00784, 0.19294), float2(0.02926, 0.37285),
    float2(0.11961, -0.27249), float2(0.23786, -0.18813), float2(0.63577, 0.72714),
    float2(-0.90258, -0.33074), float2(0.68017, 0.62258), float2(0.64851, -0.16269),
    float2(-0.41954, 0.76211), float2(-0.42267, 0.89461), float2(0.62288, 0.02653),
    float2(0.18444, -0.25591), float2(0.26918, 0.37950), float2(-0.07505, -0.34769),
    float2(-0.07626, 0.65780), float2(0.28402, 0.95693), float2(0.55533, 0.77387),
    float2(-0.17734, 0.10293), float2(0.15143, 0.35407), float2(-0.80967, -0.04831),
    float2(-0.13147, 0.19209), float2(0.01347, 0.52774), float2(-0.13534, -0.46403),
    float2(0.82493, -0.12390), float2(-0.51178, -0.81439), float2(-0.05343, 0.76612),
    float2(0.83544, -0.32009), float2(0.22458, 0.95505), float2(-0.76258, -0.05020),
    float2(0.42674, -0.61553), float2(-0.46626, -0.81152), float2(0.96162, 0.22469),
    float2(-0.35844, -0.46622), float2(0.44379, -0.39494), float2(0.09563, 0.15899),
    float2(-0.37053, -0.03886), float2(-0.08161, -0.88454), float2(0.23313, 0.81961),
    float2(0.69554, 0.34383), float2(0.19739, -0.63893), float2(0.37837, 0.73108),
    float2(-0.31753, -0.15812), float2(-0.97297, -0.04489), float2(-0.10012, -0.00816),
    float2(0.37143, 0.06234), float2(0.62173, 0.72549), float2(0.57188, -0.22669),
    float2(0.30538, 0.65312), float2(0.30718, 0.29102), float2(-0.93855, -0.08376),
    float2(0.39163, 0.68667), float2(0.30877, -0.27154)
};

#define TILE_IslandCullMt 8
groupshared uint gMinZIslandCullMt, gMaxZIslandCullMt, gCountIslandCullMt;
groupshared uint gListIslandCullMt[512];
[numthreads(TILE_IslandCullMt, TILE_IslandCullMt, 1)]
void MainIslandCullMt(uint3 gid : SV_GroupID, uint3 tid : SV_GroupThreadID, uint gi : SV_GroupIndex) {
    if (gi == 0) { gMinZIslandCullMt = 0x7F7FFFFF; gMaxZIslandCullMt = 0; gCountIslandCullMt = 0; }
    GroupMemoryBarrierWithGroupSync();
    uint2 px = gid.xy * TILE_IslandCullMt + tid.xy;
    float z = gDepth.Load(int3(px, 0));
    InterlockedMin(gMinZIslandCullMt, asuint(z));
    InterlockedMax(gMaxZIslandCullMt, asuint(z));
    GroupMemoryBarrierWithGroupSync();
    float zmin = asfloat(gMinZIslandCullMt), zmax = asfloat(gMaxZIslandCullMt);
    for (uint i = gi; i < gLightCount; i += TILE_IslandCullMt * TILE_IslandCullMt) {
        Light l = gLights[i];
        float dz = l.viewPos.z;
        if (dz + l.radius < zmin || dz - l.radius > zmax) continue;
        uint slot;
        InterlockedAdd(gCountIslandCullMt, 1, slot);
        if (slot < 512) gListIslandCullMt[slot] = i;
    }
    GroupMemoryBarrierWithGroupSync();
    if (gi == 0) {
        uint tileIdx = gid.y * gTilesX + gid.x;
        gTileCounts[tileIdx] = min(gCountIslandCullMt, 512u);
    }
    for (uint j = gi; j < min(gCountIslandCullMt, 512u); j += TILE_IslandCullMt * TILE_IslandCullMt)
        gTileLights[(gid.y * gTilesX + gid.x) * 512 + j] = gListIslandCullMt[j];
}

static const float3 kSsaoKernelFencePass[48] = {
    float3(0.00564, 0.06367, 0.07690),
    float3(-0.03142, 0.04230, 0.08545),
    float3(0.07530, 0.03637, 0.05764),
    float3(-0.07263, -0.06480, 0.03523),
    float3(-0.10127, -0.00573, 0.03163),
    float3(0.10916, 0.00270, 0.01122),
    float3(0.07615, 0.04960, 0.06893),
    float3(-0.08067, -0.01614, 0.08618),
    float3(-0.08022, 0.03510, 0.08921),
    float3(0.00531, -0.11514, 0.06359),
    float3(0.09100, -0.00378, 0.10509),
    float3(-0.08392, 0.09358, 0.07673),
    float3(0.14280, 0.02895, 0.05643),
    float3(-0.10294, 0.11315, 0.06451),
    float3(0.17112, -0.03495, 0.02587),
    float3(-0.18194, 0.00403, 0.04673),
    float3(0.11595, -0.15171, 0.05949),
    float3(-0.07332, -0.12261, 0.15784),
    float3(0.16152, 0.02958, 0.15610),
    float3(-0.14503, -0.13701, 0.13521),
    float3(-0.19317, 0.08252, 0.14676),
    float3(0.14613, -0.17631, 0.14727),
    float3(0.14686, 0.21525, 0.12512),
    float3(0.17743, 0.23254, 0.09204),
    float3(0.32292, 0.01780, 0.03209),
    float3(0.16097, -0.21052, 0.21955),
    float3(-0.00258, 0.26268, 0.25206),
    float3(0.11251, -0.36143, 0.06897),
    float3(0.07169, 0.17612, 0.35900),
    float3(-0.25729, 0.18226, 0.29019),
    float3(-0.24349, 0.10035, 0.36681),
    float3(0.20197, -0.19560, 0.38333),
    float3(0.20679, -0.27279, 0.36445),
    float3(0.31716, 0.14740, 0.39207),
    float3(0.19154, -0.29471, 0.42507),
    float3(0.23309, 0.42376, 0.31745),
    float3(0.46109, -0.36941, 0.13591),
    float3(-0.28738, 0.32808, 0.46120),
    float3(0.14381, 0.37380, 0.52969),
    float3(-0.68021, 0.10749, 0.08711),
    float3(0.50316, -0.11095, 0.51004),
    float3(0.25749, 0.70859, 0.06405),
    float3(-0.49673, -0.39654, 0.46758),
    float3(-0.13280, 0.80538, 0.09921),
    float3(0.57954, 0.17427, 0.60574),
    float3(0.63724, -0.36004, 0.50813),
    float3(-0.49267, -0.58589, 0.52204),
    float3(0.54132, 0.74449, 0.28260)
};
float SsaoFencePass(float2 uv, float3 viewPos, float3 viewNrm, float2 noiseScale) {
    float3 rv = gNoise.Sample(gPointWrap, uv * noiseScale).xyz * 2.0 - 1.0;
    float3 t = normalize(rv - viewNrm * dot(rv, viewNrm));
    float3x3 tbn = float3x3(t, cross(viewNrm, t), viewNrm);
    float occ = 0.0;
    [unroll]
    for (int i = 0; i < 48; ++i) {
        float3 sp = viewPos + mul(kSsaoKernelFencePass[i], tbn) * 0.5;
        float4 pp = mul(gProj, float4(sp, 1.0));
        float2 suv = pp.xy / pp.w * float2(0.5, -0.5) + 0.5;
        float d = gLinearDepth.SampleLevel(gPointClamp, suv, 0);
        occ += (d <= sp.z - 0.04 ? 1.0 : 0.0) * smoothstep(0.0, 1.0, 1.0 / abs(viewPos.z - d));
    }
    return 1.0 - occ / 48.0;
}

static const float2 kPoissonAB9E[64] = {
    float2(-0.34342, -0.61994), float2(0.88885, 0.45063), float2(-0.61030, 0.72012),
    float2(-0.21834, -0.26822), float2(0.20905, 0.94337), float2(-0.21470, 0.72977),
    float2(-0.70290, 0.12849), float2(-0.36264, -0.79149), float2(0.82039, 0.18663),
    float2(0.41604, -0.24426), float2(-0.04367, -0.52314), float2(0.10797, 0.97364),
    float2(0.21996, -0.77311), float2(0.24087, -0.37771), float2(-0.02296, 0.89733),
    float2(-0.12115, -0.31731), float2(-0.60111, 0.36987), float2(0.34438, -0.35317),
    float2(0.33282, 0.28161), float2(0.93718, -0.31593), float2(-0.23921, -0.19782),
    float2(-0.21444, 0.77463), float2(-0.63685, 0.08577), float2(-0.15223, -0.39095),
    float2(0.24955, 0.04015), float2(-0.15511, 0.74369), float2(0.85582, -0.28141),
    float2(0.20866, -0.05725), float2(-0.08110, 0.42595), float2(-0.35006, 0.86494),
    float2(0.80525, -0.43612), float2(-0.66526, 0.52782), float2(0.67515, 0.55782),
    float2(-0.92125, 0.06449), float2(-0.07182, 0.22892), float2(-0.64139, 0.20159),
    float2(0.20112, 0.37431), float2(0.82099, 0.28822), float2(-0.81178, -0.51293),
    float2(0.08251, 0.39157), float2(-0.24050, -0.85438), float2(-0.71493, 0.21990),
    float2(0.89568, 0.37892), float2(-0.41065, 0.22555), float2(-0.56071, -0.67985),
    float2(-0.03391, -0.97876), float2(-0.72854, 0.38947), float2(-0.60450, 0.50464),
    float2(-0.41384, -0.66295), float2(0.55613, -0.02247), float2(-0.09208, -0.51773),
    float2(-0.59258, 0.68035), float2(-0.69246, 0.68779), float2(0.20736, 0.20313),
    float2(-0.28429, -0.65761), float2(-0.79766, 0.59068), float2(0.73648, 0.01811),
    float2(0.64043, -0.55163), float2(-0.27491, 0.54423), float2(0.40814, 0.78680),
    float2(0.56685, -0.42928), float2(0.92360, -0.07562), float2(0.18117, -0.43143),
    float2(-0.39292, 0.73241)
};

static const float3 kSsaoKernelSpanPass[64] = {
    float3(-0.09930, -0.00366, 0.01123),
    float3(-0.09295, -0.03176, 0.01987),
    float3(0.05612, -0.04908, 0.06796),
    float3(-0.01549, -0.09947, 0.01631),
    float3(-0.00410, 0.06548, 0.08007),
    float3(-0.01061, 0.04882, 0.09291),
    float3(-0.00032, 0.03142, 0.10324),
    float3(-0.05841, 0.06581, 0.06728),
    float3(-0.07925, -0.04918, 0.06565),
    float3(-0.06223, -0.05449, 0.08387),
    float3(0.03900, 0.09130, 0.07086),
    float3(0.08830, -0.00392, 0.09062),
    float3(-0.09092, 0.06592, 0.06868),
    float3(0.09361, 0.05615, 0.08301),
    float3(-0.08482, 0.08593, 0.07674),
    float3(-0.07075, 0.01835, 0.13034),
    float3(0.11609, -0.05070, 0.09146),
    float3(0.08188, 0.02711, 0.13890),
    float3(0.01386, -0.10705, 0.13287),
    float3(-0.08792, 0.11064, 0.11039),
    float3(-0.15947, -0.05270, 0.08424),
    float3(0.16160, -0.08615, 0.07234),
    float3(-0.16264, 0.00077, 0.12699),
    float3(0.16155, 0.13075, 0.05969),
    float3(0.15316, 0.15651, 0.05810),
    float3(0.04799, -0.10356, 0.20808),
    float3(0.13942, -0.20307, 0.03310),
    float3(0.21237, -0.05998, 0.13782),
    float3(0.07948, -0.09756, 0.24144),
    float3(0.21373, 0.16526, 0.09009),
    float3(-0.03331, -0.08353, 0.28385),
    float3(-0.01226, -0.06615, 0.30380),
    float3(-0.09472, -0.26045, 0.16975),
    float3(0.16058, 0.12265, 0.27255),
    float3(0.29668, -0.01267, 0.19272),
    float3(0.27225, 0.12936, 0.21314),
    float3(0.21305, 0.28727, 0.14187),
    float3(0.04823, -0.27838, 0.28430),
    float3(-0.01440, 0.15566, 0.38690),
    float3(-0.16556, 0.35903, 0.17950),
    float3(0.31647, -0.31174, 0.08106),
    float3(-0.30232, -0.17079, 0.31581),
    float3(0.37456, 0.28336, 0.13101),
    float3(0.07868, -0.23664, 0.44060),
    float3(-0.31153, 0.05666, 0.41925),
    float3(0.23856, -0.35681, 0.33578),
    float3(0.32595, 0.45367, 0.08426),
    float3(0.05124, -0.57506, 0.09665),
    float3(-0.31994, -0.43269, 0.27921),
    float3(0.41059, -0.41932, 0.22232),
    float3(0.00792, -0.56060, 0.32754),
    float3(0.43087, -0.50626, 0.09479),
    float3(-0.03823, -0.45798, 0.52021),
    float3(-0.19858, -0.21366, 0.65522),
    float3(-0.45657, -0.28882, 0.50675),
    float3(0.55330, -0.47621, 0.22761),
    float3(0.54737, -0.47722, 0.30866),
    float3(0.66144, 0.19660, 0.43159),
    float3(-0.51653, -0.44532, 0.48896),
    float3(0.53757, -0.36834, 0.56863),
    float3(0.64092, -0.55501, 0.27402),
    float3(-0.75818, 0.27728, 0.43621),
    float3(0.63070, -0.50907, 0.48517),
    float3(0.38814, -0.19545, 0.86955)
};
float SsaoSpanPass(float2 uv, float3 viewPos, float3 viewNrm, float2 noiseScale) {
    float3 rv = gNoise.Sample(gPointWrap, uv * noiseScale).xyz * 2.0 - 1.0;
    float3 t = normalize(rv - viewNrm * dot(rv, viewNrm));
    float3x3 tbn = float3x3(t, cross(viewNrm, t), viewNrm);
    float occ = 0.0;
    [unroll]
    for (int i = 0; i < 64; ++i) {
        float3 sp = viewPos + mul(kSsaoKernelSpanPass[i], tbn) * 0.5;
        float4 pp = mul(gProj, float4(sp, 1.0));
        float2 suv = pp.xy / pp.w * float2(0.5, -0.5) + 0.5;
        float d = gLinearDepth.SampleLevel(gPointClamp, suv, 0);
        occ += (d <= sp.z - 0.04 ? 1.0 : 0.0) * smoothstep(0.0, 1.0, 1.0 / abs(viewPos.z - d));
    }
    return 1.0 - occ / 64.0;
}

