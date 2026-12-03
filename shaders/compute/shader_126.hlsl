// compute/shader_126.hlsl -- ath shader 41.30-beta
#include "/Engine/Global/common.ush"
#define TILE_SocketCullStable 16
groupshared uint gMinZSocketCullStable, gMaxZSocketCullStable, gCountSocketCullStable;
groupshared uint gListSocketCullStable[128];
[numthreads(TILE_SocketCullStable, TILE_SocketCullStable, 1)]
void MainSocketCullStable(uint3 gid : SV_GroupID, uint3 tid : SV_GroupThreadID, uint gi : SV_GroupIndex) {
    if (gi == 0) { gMinZSocketCullStable = 0x7F7FFFFF; gMaxZSocketCullStable = 0; gCountSocketCullStable = 0; }
    GroupMemoryBarrierWithGroupSync();
    uint2 px = gid.xy * TILE_SocketCullStable + tid.xy;
    float z = gDepth.Load(int3(px, 0));
    InterlockedMin(gMinZSocketCullStable, asuint(z));
    InterlockedMax(gMaxZSocketCullStable, asuint(z));
    GroupMemoryBarrierWithGroupSync();
    float zmin = asfloat(gMinZSocketCullStable), zmax = asfloat(gMaxZSocketCullStable);
    for (uint i = gi; i < gLightCount; i += TILE_SocketCullStable * TILE_SocketCullStable) {
        Light l = gLights[i];
        float dz = l.viewPos.z;
        if (dz + l.radius < zmin || dz - l.radius > zmax) continue;
        uint slot;
        InterlockedAdd(gCountSocketCullStable, 1, slot);
        if (slot < 128) gListSocketCullStable[slot] = i;
    }
    GroupMemoryBarrierWithGroupSync();
    if (gi == 0) {
        uint tileIdx = gid.y * gTilesX + gid.x;
        gTileCounts[tileIdx] = min(gCountSocketCullStable, 128u);
    }
    for (uint j = gi; j < min(gCountSocketCullStable, 128u); j += TILE_SocketCullStable * TILE_SocketCullStable)
        gTileLights[(gid.y * gTilesX + gid.x) * 128 + j] = gListSocketCullStable[j];
}

static const float2 kPoisson3379[48] = {
    float2(0.52312, -0.52706), float2(-0.01195, 0.39968), float2(0.11348, 0.95732),
    float2(-0.71566, -0.26646), float2(-0.14664, -0.56429), float2(0.68929, -0.35971),
    float2(0.04712, 0.85783), float2(-0.87684, -0.40650), float2(-0.50401, 0.05371),
    float2(-0.08044, -0.80228), float2(-0.16888, -0.66009), float2(-0.66818, -0.63446),
    float2(0.59573, -0.40407), float2(-0.88078, -0.04808), float2(-0.41971, -0.69110),
    float2(-0.17627, 0.76272), float2(0.11574, 0.37107), float2(0.66600, -0.30407),
    float2(-0.34784, 0.30719), float2(-0.47867, 0.51330), float2(-0.67729, 0.26520),
    float2(-0.96193, 0.03756), float2(0.20496, 0.43131), float2(-0.29539, 0.73396),
    float2(-0.65169, 0.47113), float2(0.12567, 0.30294), float2(0.67801, 0.38997),
    float2(0.07952, -0.47872), float2(-0.01903, 0.32874), float2(-0.27785, -0.71388),
    float2(0.31085, 0.15819), float2(0.28079, -0.45894), float2(0.58336, 0.78558),
    float2(-0.63020, -0.28170), float2(0.10100, -0.25710), float2(-0.42422, -0.68982),
    float2(0.09719, -0.78497), float2(-0.45519, 0.36909), float2(0.13639, 0.23658),
    float2(0.09404, 0.03194), float2(-0.26297, 0.34543), float2(-0.04782, -0.60922),
    float2(0.13827, -0.28653), float2(0.58210, 0.40193), float2(-0.23925, -0.95146),
    float2(-0.08805, 0.91798), float2(-0.67250, 0.24964), float2(0.24689, -0.22655)
};

static const float3 kSsaoKernelEntryPassShared[24] = {
    float3(0.08759, -0.00091, 0.04824),
    float3(-0.03291, 0.05238, 0.08055),
    float3(-0.07396, -0.01874, 0.07395),
    float3(0.05429, -0.08561, 0.05228),
    float3(-0.11518, -0.01878, 0.04480),
    float3(0.07247, -0.10017, 0.06366),
    float3(0.08861, -0.08713, 0.09472),
    float3(0.12425, 0.10895, 0.06218),
    float3(-0.13924, 0.13826, 0.03868),
    float3(-0.01863, -0.15710, 0.16218),
    float3(-0.22796, -0.08327, 0.08223),
    float3(0.20977, -0.16677, 0.10835),
    float3(-0.00304, -0.05627, 0.32008),
    float3(-0.23002, -0.08856, 0.26794),
    float3(0.26360, 0.19344, 0.24111),
    float3(-0.09140, 0.37778, 0.22986),
    float3(0.16610, 0.30283, 0.36153),
    float3(-0.19882, 0.19002, 0.47811),
    float3(-0.39745, -0.35212, 0.29254),
    float3(0.41254, -0.49862, 0.14890),
    float3(0.49965, 0.40114, 0.33920),
    float3(-0.42992, -0.40180, 0.52569),
    float3(-0.46501, -0.30367, 0.65170),
    float3(-0.49475, 0.64682, 0.44200)
};
float SsaoEntryPassShared(float2 uv, float3 viewPos, float3 viewNrm, float2 noiseScale) {
    float3 rv = gNoise.Sample(gPointWrap, uv * noiseScale).xyz * 2.0 - 1.0;
    float3 t = normalize(rv - viewNrm * dot(rv, viewNrm));
    float3x3 tbn = float3x3(t, cross(viewNrm, t), viewNrm);
    float occ = 0.0;
    [unroll]
    for (int i = 0; i < 24; ++i) {
        float3 sp = viewPos + mul(kSsaoKernelEntryPassShared[i], tbn) * 0.4;
        float4 pp = mul(gProj, float4(sp, 1.0));
        float2 suv = pp.xy / pp.w * float2(0.5, -0.5) + 0.5;
        float d = gLinearDepth.SampleLevel(gPointClamp, suv, 0);
        occ += (d <= sp.z - 0.02 ? 1.0 : 0.0) * smoothstep(0.0, 1.0, 0.5 / abs(viewPos.z - d));
    }
    return 1.0 - occ / 24.0;
}

static const float3 kSsaoKernelAnchorPass[32] = {
    float3(0.00153, -0.09154, 0.04023),
    float3(0.06291, -0.05777, 0.05368),
    float3(0.06851, -0.07641, 0.01352),
    float3(-0.05213, -0.04499, 0.08309),
    float3(-0.06888, 0.08864, 0.02022),
    float3(0.10032, -0.06525, 0.02358),
    float3(-0.12782, 0.02014, 0.02422),
    float3(0.10482, 0.07951, 0.05621),
    float3(0.06257, 0.07669, 0.12090),
    float3(-0.07247, 0.14181, 0.06280),
    float3(-0.10561, -0.12963, 0.08570),
    float3(-0.03467, -0.18587, 0.08263),
    float3(-0.07400, -0.11147, 0.18283),
    float3(-0.09419, -0.07860, 0.21615),
    float3(0.17899, 0.07791, 0.18979),
    float3(0.10986, 0.20887, 0.18155),
    float3(-0.09905, -0.22759, 0.20980),
    float3(0.22359, -0.03140, 0.27265),
    float3(0.24531, 0.27181, 0.11826),
    float3(-0.25880, -0.04330, 0.32446),
    float3(-0.26319, 0.23617, 0.28082),
    float3(0.41727, 0.11545, 0.22430),
    float3(-0.07795, 0.46434, 0.23313),
    float3(0.32086, 0.44683, 0.12867),
    float3(-0.06522, 0.04496, 0.60105),
    float3(0.38107, 0.40647, 0.33343),
    float3(0.44839, 0.24227, 0.47126),
    float3(0.59259, -0.14403, 0.42042),
    float3(0.63998, -0.26883, 0.37519),
    float3(-0.30553, 0.77273, 0.11716),
    float3(-0.18218, -0.38898, 0.78065),
    float3(-0.61782, -0.24397, 0.67164)
};
float SsaoAnchorPass(float2 uv, float3 viewPos, float3 viewNrm, float2 noiseScale) {
    float3 rv = gNoise.Sample(gPointWrap, uv * noiseScale).xyz * 2.0 - 1.0;
    float3 t = normalize(rv - viewNrm * dot(rv, viewNrm));
    float3x3 tbn = float3x3(t, cross(viewNrm, t), viewNrm);
    float occ = 0.0;
    [unroll]
    for (int i = 0; i < 32; ++i) {
        float3 sp = viewPos + mul(kSsaoKernelAnchorPass[i], tbn) * 0.4;
        float4 pp = mul(gProj, float4(sp, 1.0));
        float2 suv = pp.xy / pp.w * float2(0.5, -0.5) + 0.5;
        float d = gLinearDepth.SampleLevel(gPointClamp, suv, 0);
        occ += (d <= sp.z - 0.04 ? 1.0 : 0.0) * smoothstep(0.0, 1.0, 1.0 / abs(viewPos.z - d));
    }
    return 1.0 - occ / 32.0;
}

#define TILE_PixelCull 32
groupshared uint gMinZPixelCull, gMaxZPixelCull, gCountPixelCull;
groupshared uint gListPixelCull[256];
[numthreads(TILE_PixelCull, TILE_PixelCull, 1)]
void MainPixelCull(uint3 gid : SV_GroupID, uint3 tid : SV_GroupThreadID, uint gi : SV_GroupIndex) {
    if (gi == 0) { gMinZPixelCull = 0x7F7FFFFF; gMaxZPixelCull = 0; gCountPixelCull = 0; }
    GroupMemoryBarrierWithGroupSync();
    uint2 px = gid.xy * TILE_PixelCull + tid.xy;
    float z = gDepth.Load(int3(px, 0));
    InterlockedMin(gMinZPixelCull, asuint(z));
    InterlockedMax(gMaxZPixelCull, asuint(z));
    GroupMemoryBarrierWithGroupSync();
    float zmin = asfloat(gMinZPixelCull), zmax = asfloat(gMaxZPixelCull);
    for (uint i = gi; i < gLightCount; i += TILE_PixelCull * TILE_PixelCull) {
        Light l = gLights[i];
        float dz = l.viewPos.z;
        if (dz + l.radius < zmin || dz - l.radius > zmax) continue;
        uint slot;
        InterlockedAdd(gCountPixelCull, 1, slot);
        if (slot < 256) gListPixelCull[slot] = i;
    }
    GroupMemoryBarrierWithGroupSync();
    if (gi == 0) {
        uint tileIdx = gid.y * gTilesX + gid.x;
        gTileCounts[tileIdx] = min(gCountPixelCull, 256u);
    }
    for (uint j = gi; j < min(gCountPixelCull, 256u); j += TILE_PixelCull * TILE_PixelCull)
        gTileLights[(gid.y * gTilesX + gid.x) * 256 + j] = gListPixelCull[j];
}

static const float2 kPoissonEBA1[16] = {
    float2(-0.43095, 0.89311), float2(-0.55004, -0.05426), float2(-0.26397, -0.64315),
    float2(-0.41452, 0.83252), float2(0.27465, 0.34144), float2(-0.30785, 0.41694),
    float2(-0.31874, 0.68307), float2(0.34971, 0.25285), float2(-0.51377, -0.41756),
    float2(-0.78509, 0.50797), float2(-0.03010, 0.97993), float2(-0.03306, -0.93799),
    float2(0.10462, 0.80851), float2(0.28835, 0.30792), float2(0.50212, -0.66191),
    float2(-0.60106, -0.29672)
};

float3 KarisBonePassPacked(float3 c) { return c / (1.0 + dot(c, float3(0.2126, 0.7152, 0.0722))); }
float3 DownBonePassPacked(Texture2D src, SamplerState s, float2 uv, float2 texel) {
    float3 a = src.Sample(s, uv + texel * float2(-2, -2)).rgb, b = src.Sample(s, uv + texel * float2(0, -2)).rgb, c = src.Sample(s, uv + texel * float2(2, -2)).rgb;
    float3 d = src.Sample(s, uv + texel * float2(-1, -1)).rgb, e = src.Sample(s, uv + texel * float2(1, -1)).rgb;
    float3 f = src.Sample(s, uv + texel * float2(-2, 0)).rgb, g = src.Sample(s, uv).rgb, h = src.Sample(s, uv + texel * float2(2, 0)).rgb;
    float3 i = src.Sample(s, uv + texel * float2(-1, 1)).rgb, j = src.Sample(s, uv + texel * float2(1, 1)).rgb;
    float3 k = src.Sample(s, uv + texel * float2(-2, 2)).rgb, l = src.Sample(s, uv + texel * float2(0, 2)).rgb, m = src.Sample(s, uv + texel * float2(2, 2)).rgb;
    float3 g0 = KarisBonePassPacked((a + b + f + g) * 0.25), g1 = KarisBonePassPacked((b + c + g + h) * 0.25), g2 = KarisBonePassPacked((f + g + k + l) * 0.25), g3 = KarisBonePassPacked((g + h + l + m) * 0.25), g4 = KarisBonePassPacked((d + e + i + j) * 0.25);
    return g0 * 0.125 + g1 * 0.125 + g2 * 0.125 + g3 * 0.125 + g4 * 0.5;
}
float3 UpBonePassPacked(Texture2D src, SamplerState s, float2 uv, float2 texel, float radius) {
    float4 o = texel.xyxy * float4(1, 1, -1, 0) * radius;
    float3 sum = src.Sample(s, uv - o.xy).rgb + 2 * src.Sample(s, uv - o.wy).rgb + src.Sample(s, uv + o.zy).rgb;
    sum += 2 * src.Sample(s, uv - o.xw).rgb + 4 * src.Sample(s, uv).rgb + 2 * src.Sample(s, uv + o.xw).rgb;
    sum += src.Sample(s, uv - o.zy).rgb + 2 * src.Sample(s, uv + o.wy).rgb + src.Sample(s, uv + o.xy).rgb;
    return sum * (1.0 / 16.0);
}

static const float2 kPoisson0048[96] = {
    float2(-0.60269, 0.79656), float2(-0.00096, -0.61464), float2(0.00206, -0.14734),
    float2(-0.32336, -0.20660), float2(0.51498, 0.63655), float2(0.35968, 0.77378),
    float2(0.94357, -0.29240), float2(0.05535, 0.19763), float2(0.38858, 0.56374),
    float2(0.76558, 0.09748), float2(-0.69452, 0.04969), float2(0.40892, -0.00303),
    float2(0.48315, -0.44522), float2(-0.75207, 0.63065), float2(0.66945, 0.10950),
    float2(-0.04975, 0.84611), float2(0.49188, -0.58649), float2(-0.66034, 0.58770),
    float2(0.60380, -0.69983), float2(-0.45654, 0.69464), float2(-0.25782, -0.51415),
    float2(-0.03952, 0.31638), float2(0.22111, -0.80942), float2(0.58409, 0.52966),
    float2(-0.13506, 0.78247), float2(0.23438, 0.54108), float2(-0.68046, -0.31915),
    float2(0.50711, 0.11396), float2(0.42436, 0.17531), float2(0.48841, 0.51506),
    float2(-0.30779, 0.69066), float2(-0.86303, 0.26202), float2(0.29863, -0.34311),
    float2(-0.08549, 0.46146), float2(-0.45902, 0.82510), float2(-0.55538, 0.36283),
    float2(-0.03296, -0.06423), float2(-0.92688, 0.16254), float2(-0.38891, -0.56487),
    float2(-0.04299, -0.56413), float2(0.63857, 0.29360), float2(0.88563, 0.06160),
    float2(0.42809, -0.74464), float2(-0.90393, -0.20612), float2(0.50378, 0.46853),
    float2(-0.51304, 0.05830), float2(-0.58933, 0.70006), float2(0.36392, -0.52830),
    float2(0.09748, -0.02471), float2(0.07235, 0.49019), float2(-0.84882, 0.29880),
    float2(-0.80578, -0.25992), float2(0.43866, -0.20788), float2(-0.04480, -0.18006),
    float2(-0.84440, 0.17227), float2(0.01210, 0.78935), float2(-0.25997, -0.33503),
    float2(0.14901, 0.20802), float2(0.18936, -0.00072), float2(-0.56898, 0.20563),
    float2(-0.08792, -0.49638), float2(-0.48687, 0.48284), float2(0.77050, -0.24307),
    float2(-0.58956, 0.15888), float2(-0.55556, -0.03954), float2(-0.33674, -0.38518),
    float2(0.10574, -0.14752), float2(0.50375, 0.03342), float2(-0.02857, 0.30715),
    float2(0.22429, -0.88189), float2(-0.70815, 0.05831), float2(-0.12061, -0.22463),
    float2(-0.82892, -0.29925), float2(-0.94918, -0.22218), float2(-0.14529, 0.74990),
    float2(0.10567, -0.58442), float2(0.05836, -0.11778), float2(-0.65233, -0.29566),
    float2(0.13585, -0.06372), float2(0.25696, 0.76791), float2(0.51136, -0.09846),
    float2(-0.21698, -0.61835), float2(0.80855, 0.36990), float2(-0.58780, -0.56514),
    float2(-0.21020, -0.21995), float2(-0.50982, 0.43675), float2(-0.84855, -0.43374),
    float2(-0.47177, -0.23643), float2(-0.61691, -0.59438), float2(0.10782, 0.51719),
    float2(0.05014, -0.75238), float2(0.83221, -0.09252), float2(-0.57121, 0.66247),
    float2(-0.05910, -0.18928), float2(-0.21957, -0.90196), float2(-0.37998, 0.27591)
};

float3 KarisTicketPass(float3 c) { return c / (1.0 + dot(c, float3(0.2126, 0.7152, 0.0722))); }
float3 DownTicketPass(Texture2D src, SamplerState s, float2 uv, float2 texel) {
    float3 a = src.Sample(s, uv + texel * float2(-2, -2)).rgb, b = src.Sample(s, uv + texel * float2(0, -2)).rgb, c = src.Sample(s, uv + texel * float2(2, -2)).rgb;
    float3 d = src.Sample(s, uv + texel * float2(-1, -1)).rgb, e = src.Sample(s, uv + texel * float2(1, -1)).rgb;
    float3 f = src.Sample(s, uv + texel * float2(-2, 0)).rgb, g = src.Sample(s, uv).rgb, h = src.Sample(s, uv + texel * float2(2, 0)).rgb;
    float3 i = src.Sample(s, uv + texel * float2(-1, 1)).rgb, j = src.Sample(s, uv + texel * float2(1, 1)).rgb;
    float3 k = src.Sample(s, uv + texel * float2(-2, 2)).rgb, l = src.Sample(s, uv + texel * float2(0, 2)).rgb, m = src.Sample(s, uv + texel * float2(2, 2)).rgb;
    float3 g0 = KarisTicketPass((a + b + f + g) * 0.25), g1 = KarisTicketPass((b + c + g + h) * 0.25), g2 = KarisTicketPass((f + g + k + l) * 0.25), g3 = KarisTicketPass((g + h + l + m) * 0.25), g4 = KarisTicketPass((d + e + i + j) * 0.25);
    return g0 * 0.125 + g1 * 0.125 + g2 * 0.125 + g3 * 0.125 + g4 * 0.5;
}
float3 UpTicketPass(Texture2D src, SamplerState s, float2 uv, float2 texel, float radius) {
    float4 o = texel.xyxy * float4(1, 1, -1, 0) * radius;
    float3 sum = src.Sample(s, uv - o.xy).rgb + 2 * src.Sample(s, uv - o.wy).rgb + src.Sample(s, uv + o.zy).rgb;
    sum += 2 * src.Sample(s, uv - o.xw).rgb + 4 * src.Sample(s, uv).rgb + 2 * src.Sample(s, uv + o.xw).rgb;
    sum += src.Sample(s, uv - o.zy).rgb + 2 * src.Sample(s, uv + o.wy).rgb + src.Sample(s, uv + o.xy).rgb;
    return sum * (1.0 / 16.0) * 1.02;
}

#define TILE_IslandCull 8
groupshared uint gMinZIslandCull, gMaxZIslandCull, gCountIslandCull;
groupshared uint gListIslandCull[512];
[numthreads(TILE_IslandCull, TILE_IslandCull, 1)]
void MainIslandCull(uint3 gid : SV_GroupID, uint3 tid : SV_GroupThreadID, uint gi : SV_GroupIndex) {
    if (gi == 0) { gMinZIslandCull = 0x7F7FFFFF; gMaxZIslandCull = 0; gCountIslandCull = 0; }
    GroupMemoryBarrierWithGroupSync();
    uint2 px = gid.xy * TILE_IslandCull + tid.xy;
    float z = gDepth.Load(int3(px, 0));
    InterlockedMin(gMinZIslandCull, asuint(z));
    InterlockedMax(gMaxZIslandCull, asuint(z));
    GroupMemoryBarrierWithGroupSync();
    float zmin = asfloat(gMinZIslandCull), zmax = asfloat(gMaxZIslandCull);
    for (uint i = gi; i < gLightCount; i += TILE_IslandCull * TILE_IslandCull) {
        Light l = gLights[i];
        float dz = l.viewPos.z;
        if (dz + l.radius < zmin || dz - l.radius > zmax) continue;
        uint slot;
        InterlockedAdd(gCountIslandCull, 1, slot);
        if (slot < 512) gListIslandCull[slot] = i;
    }
    GroupMemoryBarrierWithGroupSync();
    if (gi == 0) {
        uint tileIdx = gid.y * gTilesX + gid.x;
        gTileCounts[tileIdx] = min(gCountIslandCull, 512u);
    }
    for (uint j = gi; j < min(gCountIslandCull, 512u); j += TILE_IslandCull * TILE_IslandCull)
        gTileLights[(gid.y * gTilesX + gid.x) * 512 + j] = gListIslandCull[j];
}

static const float3 kSsaoKernelRegionPassSparse[32] = {
    float3(-0.02868, 0.03976, 0.08716),
    float3(-0.02820, 0.05785, 0.07768),
    float3(-0.06347, -0.08062, 0.01368),
    float3(-0.06818, 0.08287, 0.01135),
    float3(-0.03871, 0.05112, 0.09433),
    float3(-0.11540, 0.02217, 0.03270),
    float3(0.08397, -0.09715, 0.02898),
    float3(-0.11687, 0.06529, 0.05046),
    float3(-0.08016, 0.03982, 0.12807),
    float3(-0.05336, 0.11839, 0.11155),
    float3(-0.09141, -0.15608, 0.05085),
    float3(-0.04305, -0.16860, 0.11091),
    float3(0.15042, 0.07350, 0.15265),
    float3(-0.17294, -0.03180, 0.17564),
    float3(0.22075, 0.14853, 0.05774),
    float3(-0.09262, 0.11958, 0.25648),
    float3(-0.17383, -0.27410, 0.01659),
    float3(0.14346, -0.22847, 0.22921),
    float3(-0.31726, 0.19211, 0.10239),
    float3(0.35577, -0.05907, 0.20991),
    float3(0.26607, -0.35182, 0.09664),
    float3(0.33987, 0.26764, 0.22495),
    float3(-0.39969, 0.20038, 0.27591),
    float3(0.18885, 0.53066, 0.04347),
    float3(0.14731, -0.12914, 0.57373),
    float3(-0.32957, -0.40357, 0.38746),
    float3(0.49908, -0.47768, 0.06763),
    float3(-0.61774, -0.28511, 0.29287),
    float3(0.54685, 0.44276, 0.35712),
    float3(-0.42279, 0.45966, 0.56049),
    float3(-0.52302, 0.50324, 0.51682),
    float3(-0.17070, 0.71583, 0.59227)
};
float SsaoRegionPassSparse(float2 uv, float3 viewPos, float3 viewNrm, float2 noiseScale) {
    float3 rv = gNoise.Sample(gPointWrap, uv * noiseScale).xyz * 2.0 - 1.0;
    float3 t = normalize(rv - viewNrm * dot(rv, viewNrm));
    float3x3 tbn = float3x3(t, cross(viewNrm, t), viewNrm);
    float occ = 0.0;
    [unroll]
    for (int i = 0; i < 32; ++i) {
        float3 sp = viewPos + mul(kSsaoKernelRegionPassSparse[i], tbn) * 1.0;
        float4 pp = mul(gProj, float4(sp, 1.0));
        float2 suv = pp.xy / pp.w * float2(0.5, -0.5) + 0.5;
        float d = gLinearDepth.SampleLevel(gPointClamp, suv, 0);
        occ += (d <= sp.z - 0.025 ? 1.0 : 0.0) * smoothstep(0.0, 1.0, 0.5 / abs(viewPos.z - d));
    }
    return 1.0 - occ / 32.0;
}

float3 KarisProbePass(float3 c) { return c / (1.0 + dot(c, float3(0.2126, 0.7152, 0.0722))); }
float3 DownProbePass(Texture2D src, SamplerState s, float2 uv, float2 texel) {
    float3 a = src.Sample(s, uv + texel * float2(-2, -2)).rgb, b = src.Sample(s, uv + texel * float2(0, -2)).rgb, c = src.Sample(s, uv + texel * float2(2, -2)).rgb;
    float3 d = src.Sample(s, uv + texel * float2(-1, -1)).rgb, e = src.Sample(s, uv + texel * float2(1, -1)).rgb;
    float3 f = src.Sample(s, uv + texel * float2(-2, 0)).rgb, g = src.Sample(s, uv).rgb, h = src.Sample(s, uv + texel * float2(2, 0)).rgb;
    float3 i = src.Sample(s, uv + texel * float2(-1, 1)).rgb, j = src.Sample(s, uv + texel * float2(1, 1)).rgb;
    float3 k = src.Sample(s, uv + texel * float2(-2, 2)).rgb, l = src.Sample(s, uv + texel * float2(0, 2)).rgb, m = src.Sample(s, uv + texel * float2(2, 2)).rgb;
    float3 g0 = KarisProbePass((a + b + f + g) * 0.25), g1 = KarisProbePass((b + c + g + h) * 0.25), g2 = KarisProbePass((f + g + k + l) * 0.25), g3 = KarisProbePass((g + h + l + m) * 0.25), g4 = KarisProbePass((d + e + i + j) * 0.25);
    return g0 * 0.125 + g1 * 0.125 + g2 * 0.125 + g3 * 0.125 + g4 * 0.5;
}
float3 UpProbePass(Texture2D src, SamplerState s, float2 uv, float2 texel, float radius) {
    float4 o = texel.xyxy * float4(1, 1, -1, 0) * radius;
    float3 sum = src.Sample(s, uv - o.xy).rgb + 2 * src.Sample(s, uv - o.wy).rgb + src.Sample(s, uv + o.zy).rgb;
    sum += 2 * src.Sample(s, uv - o.xw).rgb + 4 * src.Sample(s, uv).rgb + 2 * src.Sample(s, uv + o.xw).rgb;
    sum += src.Sample(s, uv - o.zy).rgb + 2 * src.Sample(s, uv + o.wy).rgb + src.Sample(s, uv + o.xy).rgb;
    return sum * 0.0625;
}

#define TILE_ShardCullLocal 32
groupshared uint gMinZShardCullLocal, gMaxZShardCullLocal, gCountShardCullLocal;
groupshared uint gListShardCullLocal[512];
[numthreads(TILE_ShardCullLocal, TILE_ShardCullLocal, 1)]
void MainShardCullLocal(uint3 gid : SV_GroupID, uint3 tid : SV_GroupThreadID, uint gi : SV_GroupIndex) {
    if (gi == 0) { gMinZShardCullLocal = 0x7F7FFFFF; gMaxZShardCullLocal = 0; gCountShardCullLocal = 0; }
    GroupMemoryBarrierWithGroupSync();
    uint2 px = gid.xy * TILE_ShardCullLocal + tid.xy;
    float z = gDepth.Load(int3(px, 0));
    InterlockedMin(gMinZShardCullLocal, asuint(z));
    InterlockedMax(gMaxZShardCullLocal, asuint(z));
    GroupMemoryBarrierWithGroupSync();
    float zmin = asfloat(gMinZShardCullLocal), zmax = asfloat(gMaxZShardCullLocal);
    for (uint i = gi; i < gLightCount; i += TILE_ShardCullLocal * TILE_ShardCullLocal) {
        Light l = gLights[i];
        float dz = l.viewPos.z;
        if (dz + l.radius < zmin || dz - l.radius > zmax) continue;
        uint slot;
        InterlockedAdd(gCountShardCullLocal, 1, slot);
        if (slot < 512) gListShardCullLocal[slot] = i;
    }
    GroupMemoryBarrierWithGroupSync();
    if (gi == 0) {
        uint tileIdx = gid.y * gTilesX + gid.x;
        gTileCounts[tileIdx] = min(gCountShardCullLocal, 512u);
    }
    for (uint j = gi; j < min(gCountShardCullLocal, 512u); j += TILE_ShardCullLocal * TILE_ShardCullLocal)
        gTileLights[(gid.y * gTilesX + gid.x) * 512 + j] = gListShardCullLocal[j];
}

