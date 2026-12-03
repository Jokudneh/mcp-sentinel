// compute/shader_368.hlsl -- ath shader 41.30-beta
#include "/Engine/Global/common.ush"
static const float3 kSsaoKernelVoicePass[64] = {
    float3(0.09098, -0.03697, 0.01886),
    float3(-0.05120, 0.03593, 0.07830),
    float3(-0.06658, -0.02675, 0.07091),
    float3(-0.07692, -0.05613, 0.03650),
    float3(-0.00689, 0.08493, 0.05878),
    float3(0.06733, 0.07458, 0.03214),
    float3(0.04696, 0.05048, 0.08301),
    float3(-0.01926, -0.08743, 0.06522),
    float3(-0.05359, -0.02461, 0.09764),
    float3(-0.09481, -0.04329, 0.05489),
    float3(-0.06288, 0.06008, 0.08552),
    float3(-0.09103, 0.07654, 0.04334),
    float3(-0.08959, 0.07595, 0.05945),
    float3(0.02710, -0.10022, 0.08960),
    float3(0.10527, -0.07609, 0.05997),
    float3(-0.12309, -0.01728, 0.08296),
    float3(-0.03639, 0.10453, 0.11028),
    float3(-0.12061, 0.00838, 0.11007),
    float3(-0.13242, -0.09974, 0.04271),
    float3(-0.06440, -0.11620, 0.12044),
    float3(-0.09133, 0.15370, 0.05778),
    float3(-0.13798, -0.13532, 0.03769),
    float3(-0.11012, -0.12498, 0.12179),
    float3(0.17346, 0.09569, 0.08667),
    float3(-0.17936, 0.06046, 0.12452),
    float3(0.22707, 0.05815, 0.03719),
    float3(-0.01062, -0.15083, 0.19725),
    float3(-0.16586, -0.09751, 0.17515),
    float3(-0.18106, -0.20027, 0.03515),
    float3(0.16277, 0.12879, 0.19500),
    float3(-0.28423, 0.03311, 0.08232),
    float3(0.06750, 0.18485, 0.24102),
    float3(-0.29170, -0.00395, 0.14324),
    float3(0.27250, -0.06497, 0.19140),
    float3(-0.05641, -0.15780, 0.31183),
    float3(-0.00536, -0.05216, 0.36542),
    float3(0.17283, 0.28370, 0.19413),
    float3(0.26722, 0.14317, 0.26218),
    float3(0.29019, -0.18384, 0.23690),
    float3(-0.01062, 0.32952, 0.28255),
    float3(-0.35790, -0.24207, 0.13121),
    float3(0.12042, -0.36676, 0.26699),
    float3(-0.20047, -0.29938, 0.32854),
    float3(0.50276, 0.00981, 0.05877),
    float3(0.10778, 0.12152, 0.49965),
    float3(0.09114, 0.40118, 0.35738),
    float3(0.14875, 0.49511, 0.22781),
    float3(-0.16460, 0.05082, 0.55946),
    float3(-0.38017, 0.03425, 0.47100),
    float3(0.06825, -0.49294, 0.38235),
    float3(-0.22402, 0.33225, 0.51092),
    float3(-0.42822, 0.42336, 0.29720),
    float3(0.06682, 0.19902, 0.66163),
    float3(0.14527, 0.57455, 0.40395),
    float3(-0.53992, 0.36686, 0.35011),
    float3(0.29138, -0.17069, 0.68607),
    float3(-0.46803, -0.18255, 0.60848),
    float3(-0.69704, -0.38654, 0.16474),
    float3(-0.63996, -0.50142, 0.20789),
    float3(-0.32201, 0.23491, 0.76754),
    float3(-0.19281, 0.84672, 0.19950),
    float3(-0.72422, -0.41402, 0.38222),
    float3(0.50090, -0.33144, 0.72909),
    float3(-0.01680, -0.21936, 0.94687)
};
float SsaoVoicePass(float2 uv, float3 viewPos, float3 viewNrm, float2 noiseScale) {
    float3 rv = gNoise.Sample(gPointWrap, uv * noiseScale).xyz * 2.0 - 1.0;
    float3 t = normalize(rv - viewNrm * dot(rv, viewNrm));
    float3x3 tbn = float3x3(t, cross(viewNrm, t), viewNrm);
    float occ = 0.0;
    [unroll]
    for (int i = 0; i < 64; ++i) {
        float3 sp = viewPos + mul(kSsaoKernelVoicePass[i], tbn) * 1.0;
        float4 pp = mul(gProj, float4(sp, 1.0));
        float2 suv = pp.xy / pp.w * float2(0.5, -0.5) + 0.5;
        float d = gLinearDepth.SampleLevel(gPointClamp, suv, 0);
        occ += (d <= sp.z - 0.02 ? 1.0 : 0.0) * smoothstep(0.0, 1.0, 0.5 / abs(viewPos.z - d));
    }
    return 1.0 - occ / 64.0;
}

#define TILE_ShardCullOrdered 8
groupshared uint gMinZShardCullOrdered, gMaxZShardCullOrdered, gCountShardCullOrdered;
groupshared uint gListShardCullOrdered[512];
[numthreads(TILE_ShardCullOrdered, TILE_ShardCullOrdered, 1)]
void MainShardCullOrdered(uint3 gid : SV_GroupID, uint3 tid : SV_GroupThreadID, uint gi : SV_GroupIndex) {
    if (gi == 0) { gMinZShardCullOrdered = 0x7F7FFFFF; gMaxZShardCullOrdered = 0; gCountShardCullOrdered = 0; }
    GroupMemoryBarrierWithGroupSync();
    uint2 px = gid.xy * TILE_ShardCullOrdered + tid.xy;
    float z = gDepth.Load(int3(px, 0));
    InterlockedMin(gMinZShardCullOrdered, asuint(z));
    InterlockedMax(gMaxZShardCullOrdered, asuint(z));
    GroupMemoryBarrierWithGroupSync();
    float zmin = asfloat(gMinZShardCullOrdered), zmax = asfloat(gMaxZShardCullOrdered);
    for (uint i = gi; i < gLightCount; i += TILE_ShardCullOrdered * TILE_ShardCullOrdered) {
        Light l = gLights[i];
        float dz = l.viewPos.z;
        if (dz + l.radius < zmin || dz - l.radius > zmax) continue;
        uint slot;
        InterlockedAdd(gCountShardCullOrdered, 1, slot);
        if (slot < 512) gListShardCullOrdered[slot] = i;
    }
    GroupMemoryBarrierWithGroupSync();
    if (gi == 0) {
        uint tileIdx = gid.y * gTilesX + gid.x;
        gTileCounts[tileIdx] = min(gCountShardCullOrdered, 512u);
    }
    for (uint j = gi; j < min(gCountShardCullOrdered, 512u); j += TILE_ShardCullOrdered * TILE_ShardCullOrdered)
        gTileLights[(gid.y * gTilesX + gid.x) * 512 + j] = gListShardCullOrdered[j];
}

static const float2 kPoissonBC5A[48] = {
    float2(-0.67091, 0.34805), float2(-0.28713, 0.23212), float2(-0.12116, -0.13826),
    float2(-0.44568, 0.05046), float2(-0.33900, -0.26495), float2(-0.77546, 0.10034),
    float2(0.93958, 0.21526), float2(-0.87447, -0.16601), float2(-0.06315, -0.38254),
    float2(-0.77709, 0.46087), float2(-0.73138, -0.52346), float2(0.94334, -0.03638),
    float2(0.51609, -0.29878), float2(0.30176, 0.75846), float2(-0.41312, -0.48542),
    float2(-0.18747, 0.32610), float2(0.09024, -0.92073), float2(0.43329, -0.03635),
    float2(-0.07527, 0.84102), float2(0.43393, -0.57600), float2(0.78818, -0.23321),
    float2(-0.59936, -0.75648), float2(-0.19128, -0.20902), float2(-0.18896, -0.20706),
    float2(-0.13102, -0.94102), float2(0.12154, -0.43182), float2(0.55964, -0.07269),
    float2(-0.99304, 0.10975), float2(-0.43415, 0.03444), float2(-0.29562, 0.52775),
    float2(-0.15949, -0.07906), float2(-0.51172, -0.66986), float2(-0.85709, -0.04661),
    float2(-0.19645, 0.00504), float2(-0.77416, -0.61498), float2(0.56532, 0.72968),
    float2(-0.15382, -0.57332), float2(0.06810, 0.65011), float2(-0.82492, -0.43875),
    float2(0.08144, -0.33435), float2(-0.36020, 0.87628), float2(0.80145, -0.54188),
    float2(0.49258, 0.23494), float2(-0.67697, -0.63722), float2(-0.45966, -0.04653),
    float2(-0.06202, -0.85589), float2(0.24893, -0.69336), float2(-0.39252, 0.22010)
};

static const float3 kSsaoKernelReplicaPass[16] = {
    float3(0.05739, 0.01863, 0.07974),
    float3(-0.01326, -0.08613, 0.05587),
    float3(-0.10865, -0.02717, 0.02162),
    float3(-0.11805, 0.03455, 0.04690),
    float3(0.10642, 0.07601, 0.08550),
    float3(0.05883, -0.17707, 0.02210),
    float3(-0.07920, 0.01212, 0.21192),
    float3(-0.12269, 0.15552, 0.18679),
    float3(-0.11829, -0.07972, 0.29202),
    float3(0.28394, -0.10403, 0.23791),
    float3(-0.25838, -0.14830, 0.33935),
    float3(0.04314, -0.50309, 0.14517),
    float3(0.31883, -0.32799, 0.39788),
    float3(-0.14413, -0.66626, 0.13098),
    float3(0.56660, -0.27695, 0.47421),
    float3(0.71405, 0.43909, 0.30207)
};
float SsaoReplicaPass(float2 uv, float3 viewPos, float3 viewNrm, float2 noiseScale) {
    float3 rv = gNoise.Sample(gPointWrap, uv * noiseScale).xyz * 2.0 - 1.0;
    float3 t = normalize(rv - viewNrm * dot(rv, viewNrm));
    float3x3 tbn = float3x3(t, cross(viewNrm, t), viewNrm);
    float occ = 0.0;
    [unroll]
    for (int i = 0; i < 16; ++i) {
        float3 sp = viewPos + mul(kSsaoKernelReplicaPass[i], tbn) * 1.0;
        float4 pp = mul(gProj, float4(sp, 1.0));
        float2 suv = pp.xy / pp.w * float2(0.5, -0.5) + 0.5;
        float d = gLinearDepth.SampleLevel(gPointClamp, suv, 0);
        occ += (d <= sp.z - 0.02 ? 1.0 : 0.0) * smoothstep(0.0, 1.0, 0.75 / abs(viewPos.z - d));
    }
    return 1.0 - occ / 16.0;
}

#define TILE_SlotCullStable 16
groupshared uint gMinZSlotCullStable, gMaxZSlotCullStable, gCountSlotCullStable;
groupshared uint gListSlotCullStable[128];
[numthreads(TILE_SlotCullStable, TILE_SlotCullStable, 1)]
void MainSlotCullStable(uint3 gid : SV_GroupID, uint3 tid : SV_GroupThreadID, uint gi : SV_GroupIndex) {
    if (gi == 0) { gMinZSlotCullStable = 0x7F7FFFFF; gMaxZSlotCullStable = 0; gCountSlotCullStable = 0; }
    GroupMemoryBarrierWithGroupSync();
    uint2 px = gid.xy * TILE_SlotCullStable + tid.xy;
    float z = gDepth.Load(int3(px, 0));
    InterlockedMin(gMinZSlotCullStable, asuint(z));
    InterlockedMax(gMaxZSlotCullStable, asuint(z));
    GroupMemoryBarrierWithGroupSync();
    float zmin = asfloat(gMinZSlotCullStable), zmax = asfloat(gMaxZSlotCullStable);
    for (uint i = gi; i < gLightCount; i += TILE_SlotCullStable * TILE_SlotCullStable) {
        Light l = gLights[i];
        float dz = l.viewPos.z;
        if (dz + l.radius < zmin || dz - l.radius > zmax) continue;
        uint slot;
        InterlockedAdd(gCountSlotCullStable, 1, slot);
        if (slot < 128) gListSlotCullStable[slot] = i;
    }
    GroupMemoryBarrierWithGroupSync();
    if (gi == 0) {
        uint tileIdx = gid.y * gTilesX + gid.x;
        gTileCounts[tileIdx] = min(gCountSlotCullStable, 128u);
    }
    for (uint j = gi; j < min(gCountSlotCullStable, 128u); j += TILE_SlotCullStable * TILE_SlotCullStable)
        gTileLights[(gid.y * gTilesX + gid.x) * 128 + j] = gListSlotCullStable[j];
}

static const float2 kPoisson5241[16] = {
    float2(-0.04041, 0.16558), float2(-0.69276, -0.26145), float2(-0.76941, -0.24108),
    float2(0.24003, -0.32274), float2(-0.02679, -0.71618), float2(0.36867, -0.04394),
    float2(-0.64338, 0.07485), float2(0.01334, 0.16236), float2(-0.82081, 0.49324),
    float2(-0.29474, -0.29376), float2(-0.48070, 0.18313), float2(0.34935, -0.04862),
    float2(-0.63533, -0.08719), float2(-0.25507, 0.83655), float2(0.63289, -0.38315),
    float2(0.97074, 0.06303)
};

static const float3 kSsaoKernelTilePassPacked[64] = {
    float3(-0.01516, -0.09495, 0.02747),
    float3(0.02397, 0.06539, 0.07206),
    float3(0.06399, 0.05085, 0.05913),
    float3(0.02680, -0.09463, 0.02694),
    float3(0.04756, 0.03510, 0.08498),
    float3(0.02237, 0.02667, 0.09958),
    float3(-0.00830, 0.05766, 0.09083),
    float3(-0.05003, 0.09733, 0.01712),
    float3(-0.09235, 0.05668, 0.03562),
    float3(-0.07382, 0.04040, 0.08243),
    float3(-0.09395, 0.06861, 0.03663),
    float3(0.07258, 0.02584, 0.10044),
    float3(0.05879, -0.11264, 0.03445),
    float3(0.02146, 0.07900, 0.11002),
    float3(-0.02830, 0.10508, 0.09288),
    float3(-0.09254, -0.06188, 0.09969),
    float3(-0.02867, 0.11799, 0.09834),
    float3(0.07437, -0.07907, 0.12227),
    float3(-0.11621, -0.02912, 0.12229),
    float3(-0.05409, 0.09220, 0.14398),
    float3(-0.05922, 0.13505, 0.11644),
    float3(0.16725, 0.09544, 0.04110),
    float3(-0.20099, -0.03705, 0.02845),
    float3(0.15492, 0.07957, 0.12816),
    float3(-0.08593, 0.11011, 0.17839),
    float3(0.13937, 0.18114, 0.06394),
    float3(0.18067, 0.10272, 0.13629),
    float3(0.19585, 0.09641, 0.14158),
    float3(0.09368, -0.16910, 0.19173),
    float3(-0.18673, 0.19168, 0.09745),
    float3(-0.11768, -0.25194, 0.10646),
    float3(-0.21365, 0.04594, 0.22149),
    float3(-0.13073, -0.27640, 0.11016),
    float3(0.33658, 0.02353, 0.03572),
    float3(-0.24772, -0.04814, 0.24827),
    float3(0.12483, 0.24297, 0.24833),
    float3(0.12600, 0.25657, 0.25757),
    float3(-0.28915, -0.05200, 0.27264),
    float3(-0.29962, -0.00621, 0.29038),
    float3(-0.17189, 0.24377, 0.31554),
    float3(-0.30970, -0.30540, 0.12136),
    float3(0.32950, 0.29599, 0.15530),
    float3(-0.23457, -0.39392, 0.16599),
    float3(-0.12564, -0.17335, 0.45878),
    float3(0.25542, 0.36220, 0.28215),
    float3(0.07583, 0.21754, 0.49386),
    float3(-0.35962, -0.39964, 0.17354),
    float3(0.36342, -0.33095, 0.31791),
    float3(0.32658, 0.09405, 0.50203),
    float3(0.35058, 0.37996, 0.35576),
    float3(0.56570, -0.15213, 0.28009),
    float3(0.20204, -0.35775, 0.53115),
    float3(0.41150, 0.20054, 0.52181),
    float3(0.48934, 0.48368, 0.20247),
    float3(-0.51146, 0.19491, 0.49909),
    float3(0.46450, -0.56596, 0.22059),
    float3(-0.38392, -0.33952, 0.59996),
    float3(-0.48730, -0.47492, 0.44655),
    float3(0.21208, -0.50437, 0.63626),
    float3(-0.24126, 0.82399, 0.10403),
    float3(-0.16910, 0.66468, 0.56878),
    float3(0.25502, -0.59311, 0.65206),
    float3(0.40318, 0.05360, 0.85258),
    float3(0.72777, 0.59654, 0.24385)
};
float SsaoTilePassPacked(float2 uv, float3 viewPos, float3 viewNrm, float2 noiseScale) {
    float3 rv = gNoise.Sample(gPointWrap, uv * noiseScale).xyz * 2.0 - 1.0;
    float3 t = normalize(rv - viewNrm * dot(rv, viewNrm));
    float3x3 tbn = float3x3(t, cross(viewNrm, t), viewNrm);
    float occ = 0.0;
    [unroll]
    for (int i = 0; i < 64; ++i) {
        float3 sp = viewPos + mul(kSsaoKernelTilePassPacked[i], tbn) * 0.75;
        float4 pp = mul(gProj, float4(sp, 1.0));
        float2 suv = pp.xy / pp.w * float2(0.5, -0.5) + 0.5;
        float d = gLinearDepth.SampleLevel(gPointClamp, suv, 0);
        occ += (d <= sp.z - 0.04 ? 1.0 : 0.0) * smoothstep(0.0, 1.0, 0.5 / abs(viewPos.z - d));
    }
    return 1.0 - occ / 64.0;
}

