// compute/shader_173.hlsl -- ath shader 41.30-beta
#include "/Engine/Global/common.ush"
static const float3 kSsaoKernelLanePassOrdered[32] = {
    float3(-0.07561, -0.05071, 0.04137),
    float3(0.05136, -0.03207, 0.08069),
    float3(-0.07054, 0.01517, 0.07423),
    float3(-0.08282, -0.02069, 0.06601),
    float3(0.01238, 0.08900, 0.07025),
    float3(-0.08514, 0.07384, 0.04665),
    float3(0.02449, 0.11211, 0.06450),
    float3(-0.07752, -0.11870, 0.01922),
    float3(0.08568, -0.12740, 0.02905),
    float3(-0.02868, -0.09137, 0.14190),
    float3(-0.02068, -0.17423, 0.06724),
    float3(-0.19944, -0.04137, 0.03303),
    float3(-0.02325, -0.12120, 0.19000),
    float3(0.10741, 0.18821, 0.12170),
    float3(0.17654, 0.16588, 0.12427),
    float3(-0.20301, -0.18515, 0.11473),
    float3(0.22190, -0.14571, 0.18749),
    float3(-0.31387, -0.10866, 0.12248),
    float3(0.19467, -0.21131, 0.25593),
    float3(0.29317, 0.23806, 0.17750),
    float3(0.27331, -0.24197, 0.26583),
    float3(0.27744, -0.26782, 0.29842),
    float3(-0.04827, -0.42343, 0.30726),
    float3(-0.32219, 0.31297, 0.34264),
    float3(0.49222, -0.33544, 0.11286),
    float3(-0.38638, -0.01521, 0.52162),
    float3(0.55101, 0.07165, 0.41604),
    float3(0.32060, -0.58375, 0.32422),
    float3(0.26439, -0.65730, 0.34738),
    float3(-0.66055, -0.28168, 0.43419),
    float3(-0.29356, 0.54393, 0.64177),
    float3(-0.60933, 0.04173, 0.72063)
};
float SsaoLanePassOrdered(float2 uv, float3 viewPos, float3 viewNrm, float2 noiseScale) {
    float3 rv = gNoise.Sample(gPointWrap, uv * noiseScale).xyz * 2.0 - 1.0;
    float3 t = normalize(rv - viewNrm * dot(rv, viewNrm));
    float3x3 tbn = float3x3(t, cross(viewNrm, t), viewNrm);
    float occ = 0.0;
    [unroll]
    for (int i = 0; i < 32; ++i) {
        float3 sp = viewPos + mul(kSsaoKernelLanePassOrdered[i], tbn) * 0.4;
        float4 pp = mul(gProj, float4(sp, 1.0));
        float2 suv = pp.xy / pp.w * float2(0.5, -0.5) + 0.5;
        float d = gLinearDepth.SampleLevel(gPointClamp, suv, 0);
        occ += (d <= sp.z - 0.04 ? 1.0 : 0.0) * smoothstep(0.0, 1.0, 0.5 / abs(viewPos.z - d));
    }
    return 1.0 - occ / 32.0;
}

static const float2 kPoissonCFB4[24] = {
    float2(0.22111, 0.09003), float2(0.25330, -0.07531), float2(0.35886, 0.59305),
    float2(0.59900, -0.38793), float2(-0.17611, -0.43540), float2(0.36839, 0.65339),
    float2(-0.18836, -0.93535), float2(0.59280, 0.07583), float2(-0.08481, 0.16546),
    float2(0.37074, -0.73874), float2(-0.48424, 0.73574), float2(0.66186, 0.39782),
    float2(-0.30424, -0.54651), float2(0.73234, 0.28252), float2(0.78294, -0.50016),
    float2(0.79810, 0.05843), float2(-0.85507, -0.01162), float2(-0.40685, 0.11179),
    float2(0.01090, 0.83905), float2(0.74062, -0.06679), float2(0.09781, 0.95672),
    float2(-0.52521, -0.76779), float2(0.19265, 0.65686), float2(-0.50756, 0.67861)
};

static const float3 kSsaoKernelBatchPassOrdered[16] = {
    float3(0.05024, -0.07607, 0.04111),
    float3(0.02843, -0.09706, 0.02206),
    float3(-0.04289, -0.07658, 0.07285),
    float3(-0.06922, -0.08805, 0.06917),
    float3(-0.11701, 0.02888, 0.09944),
    float3(0.11803, 0.11827, 0.08594),
    float3(-0.20184, 0.00747, 0.10265),
    float3(-0.10450, 0.14827, 0.20304),
    float3(0.13112, 0.18581, 0.23218),
    float3(0.12001, 0.23216, 0.28239),
    float3(0.35885, 0.12399, 0.24446),
    float3(-0.49758, 0.06265, 0.15661),
    float3(0.32320, -0.22010, 0.46329),
    float3(0.09691, 0.64360, 0.24129),
    float3(-0.08918, 0.09878, 0.77776),
    float3(-0.68712, 0.11721, 0.55501)
};
float SsaoBatchPassOrdered(float2 uv, float3 viewPos, float3 viewNrm, float2 noiseScale) {
    float3 rv = gNoise.Sample(gPointWrap, uv * noiseScale).xyz * 2.0 - 1.0;
    float3 t = normalize(rv - viewNrm * dot(rv, viewNrm));
    float3x3 tbn = float3x3(t, cross(viewNrm, t), viewNrm);
    float occ = 0.0;
    [unroll]
    for (int i = 0; i < 16; ++i) {
        float3 sp = viewPos + mul(kSsaoKernelBatchPassOrdered[i], tbn) * 0.4;
        float4 pp = mul(gProj, float4(sp, 1.0));
        float2 suv = pp.xy / pp.w * float2(0.5, -0.5) + 0.5;
        float d = gLinearDepth.SampleLevel(gPointClamp, suv, 0);
        occ += (d <= sp.z - 0.025 ? 1.0 : 0.0) * smoothstep(0.0, 1.0, 0.5 / abs(viewPos.z - d));
    }
    return 1.0 - occ / 16.0;
}

static const float3 kSsaoKernelBatchPass[64] = {
    float3(0.05836, -0.06895, 0.04289),
    float3(-0.00275, -0.05952, 0.08059),
    float3(0.08554, -0.05183, 0.01318),
    float3(-0.07202, -0.03415, 0.06361),
    float3(0.03299, 0.03548, 0.09148),
    float3(-0.01619, 0.06711, 0.07977),
    float3(0.09642, 0.04599, 0.01526),
    float3(-0.07639, 0.05587, 0.05756),
    float3(0.00044, 0.09743, 0.05931),
    float3(-0.01017, 0.06168, 0.09984),
    float3(-0.01119, -0.05242, 0.10957),
    float3(-0.08379, -0.03107, 0.08965),
    float3(0.06176, 0.08367, 0.08071),
    float3(0.02827, -0.08829, 0.10105),
    float3(0.02259, -0.08788, 0.11061),
    float3(0.06270, -0.01548, 0.13476),
    float3(0.05518, 0.11569, 0.08936),
    float3(0.03994, -0.10407, 0.11961),
    float3(-0.12521, -0.04686, 0.10693),
    float3(0.11553, -0.01819, 0.13593),
    float3(0.11386, -0.08332, 0.12408),
    float3(-0.13833, 0.12658, 0.06009),
    float3(0.14370, 0.04620, 0.14069),
    float3(-0.01614, 0.17297, 0.12876),
    float3(0.11528, 0.07217, 0.18119),
    float3(-0.12406, 0.15191, 0.13363),
    float3(-0.01435, 0.06511, 0.23943),
    float3(0.19025, 0.16478, 0.06592),
    float3(0.17379, -0.09258, 0.18803),
    float3(-0.07838, -0.19217, 0.19502),
    float3(0.19037, -0.14108, 0.18032),
    float3(0.19444, -0.10236, 0.22031),
    float3(-0.14239, -0.26774, 0.11689),
    float3(0.07533, -0.31007, 0.11531),
    float3(-0.29581, -0.07663, 0.17873),
    float3(0.27131, 0.13987, 0.20763),
    float3(-0.27721, 0.23771, 0.12121),
    float3(-0.29317, 0.07771, 0.26203),
    float3(0.10345, 0.20792, 0.34669),
    float3(0.41838, -0.06270, 0.09778),
    float3(-0.30301, 0.24879, 0.22405),
    float3(0.06457, -0.19886, 0.42022),
    float3(0.25366, 0.31737, 0.26959),
    float3(-0.29186, 0.16421, 0.37970),
    float3(-0.22466, 0.06228, 0.47083),
    float3(-0.40929, -0.02785, 0.35871),
    float3(-0.42591, -0.30053, 0.21781),
    float3(0.30470, 0.44216, 0.23306),
    float3(-0.41039, 0.00492, 0.44620),
    float3(0.10394, 0.12682, 0.60576),
    float3(0.33882, -0.40888, 0.37368),
    float3(-0.35326, -0.33528, 0.46230),
    float3(0.44376, -0.51808, 0.12844),
    float3(0.42120, -0.54500, 0.19988),
    float3(0.05816, 0.45018, 0.58534),
    float3(0.51742, 0.51295, 0.23214),
    float3(0.63820, 0.03674, 0.46257),
    float3(-0.58122, 0.04796, 0.56771),
    float3(0.53035, -0.06810, 0.64675),
    float3(0.56218, -0.47559, 0.45361),
    float3(0.31352, 0.78610, 0.27869),
    float3(-0.28153, -0.78590, 0.38091),
    float3(-0.33442, -0.19965, 0.86060),
    float3(-0.84556, -0.17711, 0.44568)
};
float SsaoBatchPass(float2 uv, float3 viewPos, float3 viewNrm, float2 noiseScale) {
    float3 rv = gNoise.Sample(gPointWrap, uv * noiseScale).xyz * 2.0 - 1.0;
    float3 t = normalize(rv - viewNrm * dot(rv, viewNrm));
    float3x3 tbn = float3x3(t, cross(viewNrm, t), viewNrm);
    float occ = 0.0;
    [unroll]
    for (int i = 0; i < 64; ++i) {
        float3 sp = viewPos + mul(kSsaoKernelBatchPass[i], tbn) * 0.5;
        float4 pp = mul(gProj, float4(sp, 1.0));
        float2 suv = pp.xy / pp.w * float2(0.5, -0.5) + 0.5;
        float d = gLinearDepth.SampleLevel(gPointClamp, suv, 0);
        occ += (d <= sp.z - 0.02 ? 1.0 : 0.0) * smoothstep(0.0, 1.0, 0.5 / abs(viewPos.z - d));
    }
    return 1.0 - occ / 64.0;
}

#define TILE_ShardCullFast 32
groupshared uint gMinZShardCullFast, gMaxZShardCullFast, gCountShardCullFast;
groupshared uint gListShardCullFast[256];
[numthreads(TILE_ShardCullFast, TILE_ShardCullFast, 1)]
void MainShardCullFast(uint3 gid : SV_GroupID, uint3 tid : SV_GroupThreadID, uint gi : SV_GroupIndex) {
    if (gi == 0) { gMinZShardCullFast = 0x7F7FFFFF; gMaxZShardCullFast = 0; gCountShardCullFast = 0; }
    GroupMemoryBarrierWithGroupSync();
    uint2 px = gid.xy * TILE_ShardCullFast + tid.xy;
    float z = gDepth.Load(int3(px, 0));
    InterlockedMin(gMinZShardCullFast, asuint(z));
    InterlockedMax(gMaxZShardCullFast, asuint(z));
    GroupMemoryBarrierWithGroupSync();
    float zmin = asfloat(gMinZShardCullFast), zmax = asfloat(gMaxZShardCullFast);
    for (uint i = gi; i < gLightCount; i += TILE_ShardCullFast * TILE_ShardCullFast) {
        Light l = gLights[i];
        float dz = l.viewPos.z;
        if (dz + l.radius < zmin || dz - l.radius > zmax) continue;
        uint slot;
        InterlockedAdd(gCountShardCullFast, 1, slot);
        if (slot < 256) gListShardCullFast[slot] = i;
    }
    GroupMemoryBarrierWithGroupSync();
    if (gi == 0) {
        uint tileIdx = gid.y * gTilesX + gid.x;
        gTileCounts[tileIdx] = min(gCountShardCullFast, 256u);
    }
    for (uint j = gi; j < min(gCountShardCullFast, 256u); j += TILE_ShardCullFast * TILE_ShardCullFast)
        gTileLights[(gid.y * gTilesX + gid.x) * 256 + j] = gListShardCullFast[j];
}

static const float2 kPoisson251E[24] = {
    float2(0.25659, 0.02242), float2(-0.07405, 0.13690), float2(-0.29564, -0.95022),
    float2(0.21076, -0.49690), float2(-0.02375, -0.42645), float2(0.19966, -0.36380),
    float2(-0.40632, -0.83846), float2(0.39573, 0.14409), float2(-0.65709, 0.13482),
    float2(-0.80536, 0.26884), float2(0.09907, -0.89162), float2(-0.39443, -0.64231),
    float2(0.19896, 0.82602), float2(0.52291, -0.52144), float2(0.41152, 0.76175),
    float2(0.49645, 0.08886), float2(0.11712, 0.07223), float2(-0.79138, 0.07715),
    float2(-0.80401, -0.58878), float2(-0.35675, 0.78628), float2(-0.19694, 0.88681),
    float2(-0.53874, -0.43623), float2(0.65710, 0.02905), float2(0.55442, 0.29796)
};

static const float3 kSsaoKernelHandlePass[24] = {
    float3(0.07544, -0.03720, 0.05408),
    float3(-0.08495, 0.03287, 0.04492),
    float3(-0.01555, -0.07541, 0.07322),
    float3(-0.08108, 0.04444, 0.06679),
    float3(-0.02644, -0.04603, 0.11317),
    float3(-0.11320, 0.07231, 0.03598),
    float3(-0.00919, 0.13187, 0.08330),
    float3(0.09000, 0.14247, 0.05271),
    float3(-0.13132, -0.11500, 0.09763),
    float3(0.14237, 0.13695, 0.11094),
    float3(-0.15166, 0.15324, 0.13850),
    float3(-0.05706, 0.27922, 0.04833),
    float3(-0.14651, -0.24828, 0.15006),
    float3(0.22172, 0.01488, 0.28837),
    float3(-0.04155, 0.32675, 0.23779),
    float3(-0.43356, 0.11363, 0.05496),
    float3(0.45422, 0.16015, 0.13431),
    float3(0.23874, 0.20800, 0.45162),
    float3(0.38857, -0.44806, 0.12570),
    float3(-0.03846, 0.45092, 0.48597),
    float3(0.68898, 0.01110, 0.22540),
    float3(-0.46541, -0.44963, 0.45148),
    float3(0.15982, -0.49600, 0.67941),
    float3(-0.58883, 0.04897, 0.71372)
};
float SsaoHandlePass(float2 uv, float3 viewPos, float3 viewNrm, float2 noiseScale) {
    float3 rv = gNoise.Sample(gPointWrap, uv * noiseScale).xyz * 2.0 - 1.0;
    float3 t = normalize(rv - viewNrm * dot(rv, viewNrm));
    float3x3 tbn = float3x3(t, cross(viewNrm, t), viewNrm);
    float occ = 0.0;
    [unroll]
    for (int i = 0; i < 24; ++i) {
        float3 sp = viewPos + mul(kSsaoKernelHandlePass[i], tbn) * 0.5;
        float4 pp = mul(gProj, float4(sp, 1.0));
        float2 suv = pp.xy / pp.w * float2(0.5, -0.5) + 0.5;
        float d = gLinearDepth.SampleLevel(gPointClamp, suv, 0);
        occ += (d <= sp.z - 0.02 ? 1.0 : 0.0) * smoothstep(0.0, 1.0, 0.5 / abs(viewPos.z - d));
    }
    return 1.0 - occ / 24.0;
}

#define TILE_ShardCull 16
groupshared uint gMinZShardCull, gMaxZShardCull, gCountShardCull;
groupshared uint gListShardCull[256];
[numthreads(TILE_ShardCull, TILE_ShardCull, 1)]
void MainShardCull(uint3 gid : SV_GroupID, uint3 tid : SV_GroupThreadID, uint gi : SV_GroupIndex) {
    if (gi == 0) { gMinZShardCull = 0x7F7FFFFF; gMaxZShardCull = 0; gCountShardCull = 0; }
    GroupMemoryBarrierWithGroupSync();
    uint2 px = gid.xy * TILE_ShardCull + tid.xy;
    float z = gDepth.Load(int3(px, 0));
    InterlockedMin(gMinZShardCull, asuint(z));
    InterlockedMax(gMaxZShardCull, asuint(z));
    GroupMemoryBarrierWithGroupSync();
    float zmin = asfloat(gMinZShardCull), zmax = asfloat(gMaxZShardCull);
    for (uint i = gi; i < gLightCount; i += TILE_ShardCull * TILE_ShardCull) {
        Light l = gLights[i];
        float dz = l.viewPos.z;
        if (dz + l.radius < zmin || dz - l.radius > zmax) continue;
        uint slot;
        InterlockedAdd(gCountShardCull, 1, slot);
        if (slot < 256) gListShardCull[slot] = i;
    }
    GroupMemoryBarrierWithGroupSync();
    if (gi == 0) {
        uint tileIdx = gid.y * gTilesX + gid.x;
        gTileCounts[tileIdx] = min(gCountShardCull, 256u);
    }
    for (uint j = gi; j < min(gCountShardCull, 256u); j += TILE_ShardCull * TILE_ShardCull)
        gTileLights[(gid.y * gTilesX + gid.x) * 256 + j] = gListShardCull[j];
}

