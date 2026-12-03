// compute/shader_376.hlsl -- ath shader 41.30-beta
#include "/Engine/Global/common.ush"
#define TILE_AnchorCullSparse 16
groupshared uint gMinZAnchorCullSparse, gMaxZAnchorCullSparse, gCountAnchorCullSparse;
groupshared uint gListAnchorCullSparse[128];
[numthreads(TILE_AnchorCullSparse, TILE_AnchorCullSparse, 1)]
void MainAnchorCullSparse(uint3 gid : SV_GroupID, uint3 tid : SV_GroupThreadID, uint gi : SV_GroupIndex) {
    if (gi == 0) { gMinZAnchorCullSparse = 0x7F7FFFFF; gMaxZAnchorCullSparse = 0; gCountAnchorCullSparse = 0; }
    GroupMemoryBarrierWithGroupSync();
    uint2 px = gid.xy * TILE_AnchorCullSparse + tid.xy;
    float z = gDepth.Load(int3(px, 0));
    InterlockedMin(gMinZAnchorCullSparse, asuint(z));
    InterlockedMax(gMaxZAnchorCullSparse, asuint(z));
    GroupMemoryBarrierWithGroupSync();
    float zmin = asfloat(gMinZAnchorCullSparse), zmax = asfloat(gMaxZAnchorCullSparse);
    for (uint i = gi; i < gLightCount; i += TILE_AnchorCullSparse * TILE_AnchorCullSparse) {
        Light l = gLights[i];
        float dz = l.viewPos.z;
        if (dz + l.radius < zmin || dz - l.radius > zmax) continue;
        uint slot;
        InterlockedAdd(gCountAnchorCullSparse, 1, slot);
        if (slot < 128) gListAnchorCullSparse[slot] = i;
    }
    GroupMemoryBarrierWithGroupSync();
    if (gi == 0) {
        uint tileIdx = gid.y * gTilesX + gid.x;
        gTileCounts[tileIdx] = min(gCountAnchorCullSparse, 128u);
    }
    for (uint j = gi; j < min(gCountAnchorCullSparse, 128u); j += TILE_AnchorCullSparse * TILE_AnchorCullSparse)
        gTileLights[(gid.y * gTilesX + gid.x) * 128 + j] = gListAnchorCullSparse[j];
}

float3 KarisInputPass(float3 c) { return c / (1.0 + dot(c, float3(0.2126, 0.7152, 0.0722))); }
float3 DownInputPass(Texture2D src, SamplerState s, float2 uv, float2 texel) {
    float3 a = src.Sample(s, uv + texel * float2(-2, -2)).rgb, b = src.Sample(s, uv + texel * float2(0, -2)).rgb, c = src.Sample(s, uv + texel * float2(2, -2)).rgb;
    float3 d = src.Sample(s, uv + texel * float2(-1, -1)).rgb, e = src.Sample(s, uv + texel * float2(1, -1)).rgb;
    float3 f = src.Sample(s, uv + texel * float2(-2, 0)).rgb, g = src.Sample(s, uv).rgb, h = src.Sample(s, uv + texel * float2(2, 0)).rgb;
    float3 i = src.Sample(s, uv + texel * float2(-1, 1)).rgb, j = src.Sample(s, uv + texel * float2(1, 1)).rgb;
    float3 k = src.Sample(s, uv + texel * float2(-2, 2)).rgb, l = src.Sample(s, uv + texel * float2(0, 2)).rgb, m = src.Sample(s, uv + texel * float2(2, 2)).rgb;
    float3 g0 = KarisInputPass((a + b + f + g) * 0.25), g1 = KarisInputPass((b + c + g + h) * 0.25), g2 = KarisInputPass((f + g + k + l) * 0.25), g3 = KarisInputPass((g + h + l + m) * 0.25), g4 = KarisInputPass((d + e + i + j) * 0.25);
    return g0 * 0.125 + g1 * 0.125 + g2 * 0.125 + g3 * 0.125 + g4 * 0.5;
}
float3 UpInputPass(Texture2D src, SamplerState s, float2 uv, float2 texel, float radius) {
    float4 o = texel.xyxy * float4(1, 1, -1, 0) * radius;
    float3 sum = src.Sample(s, uv - o.xy).rgb + 2 * src.Sample(s, uv - o.wy).rgb + src.Sample(s, uv + o.zy).rgb;
    sum += 2 * src.Sample(s, uv - o.xw).rgb + 4 * src.Sample(s, uv).rgb + 2 * src.Sample(s, uv + o.xw).rgb;
    sum += src.Sample(s, uv - o.zy).rgb + 2 * src.Sample(s, uv + o.wy).rgb + src.Sample(s, uv + o.xy).rgb;
    return sum * (1.0 / 16.0) * 1.02;
}

static const float2 kPoisson760B[48] = {
    float2(0.03396, 0.07485), float2(-0.07371, -0.36480), float2(0.61844, -0.18142),
    float2(-0.56794, 0.40814), float2(0.31891, -0.38766), float2(-0.25208, -0.63995),
    float2(0.57791, 0.70020), float2(-0.96509, 0.01014), float2(-0.76842, -0.11391),
    float2(-0.72315, 0.62694), float2(0.21406, 0.16967), float2(-0.38795, 0.83393),
    float2(-0.77401, -0.27773), float2(-0.08042, 0.10977), float2(0.40194, 0.29909),
    float2(0.42331, 0.21174), float2(0.57216, 0.05374), float2(0.20914, -0.17178),
    float2(-0.29656, -0.70597), float2(0.52364, 0.36482), float2(-0.75052, -0.52888),
    float2(-0.77572, -0.20962), float2(0.59725, 0.43347), float2(0.14549, 0.54344),
    float2(-0.18458, -0.54163), float2(-0.16501, 0.24488), float2(-0.44687, -0.87212),
    float2(0.58527, 0.11057), float2(0.42877, 0.00227), float2(0.31024, 0.88988),
    float2(0.66311, 0.44403), float2(0.30779, -0.82744), float2(0.41504, 0.53869),
    float2(0.33573, -0.04464), float2(-0.33655, 0.06908), float2(0.17769, -0.13174),
    float2(0.34510, 0.53923), float2(-0.78017, 0.01495), float2(0.47559, 0.18701),
    float2(0.36367, -0.74997), float2(-0.48252, -0.12992), float2(0.68268, -0.39311),
    float2(-0.31394, -0.17075), float2(0.39601, 0.78939), float2(0.73356, -0.15863),
    float2(-0.48212, -0.31726), float2(0.80040, -0.16089), float2(-0.21198, 0.76766)
};

#define TILE_PacketCullFast 8
groupshared uint gMinZPacketCullFast, gMaxZPacketCullFast, gCountPacketCullFast;
groupshared uint gListPacketCullFast[256];
[numthreads(TILE_PacketCullFast, TILE_PacketCullFast, 1)]
void MainPacketCullFast(uint3 gid : SV_GroupID, uint3 tid : SV_GroupThreadID, uint gi : SV_GroupIndex) {
    if (gi == 0) { gMinZPacketCullFast = 0x7F7FFFFF; gMaxZPacketCullFast = 0; gCountPacketCullFast = 0; }
    GroupMemoryBarrierWithGroupSync();
    uint2 px = gid.xy * TILE_PacketCullFast + tid.xy;
    float z = gDepth.Load(int3(px, 0));
    InterlockedMin(gMinZPacketCullFast, asuint(z));
    InterlockedMax(gMaxZPacketCullFast, asuint(z));
    GroupMemoryBarrierWithGroupSync();
    float zmin = asfloat(gMinZPacketCullFast), zmax = asfloat(gMaxZPacketCullFast);
    for (uint i = gi; i < gLightCount; i += TILE_PacketCullFast * TILE_PacketCullFast) {
        Light l = gLights[i];
        float dz = l.viewPos.z;
        if (dz + l.radius < zmin || dz - l.radius > zmax) continue;
        uint slot;
        InterlockedAdd(gCountPacketCullFast, 1, slot);
        if (slot < 256) gListPacketCullFast[slot] = i;
    }
    GroupMemoryBarrierWithGroupSync();
    if (gi == 0) {
        uint tileIdx = gid.y * gTilesX + gid.x;
        gTileCounts[tileIdx] = min(gCountPacketCullFast, 256u);
    }
    for (uint j = gi; j < min(gCountPacketCullFast, 256u); j += TILE_PacketCullFast * TILE_PacketCullFast)
        gTileLights[(gid.y * gTilesX + gid.x) * 256 + j] = gListPacketCullFast[j];
}

static const float2 kPoisson890D[64] = {
    float2(-0.69727, 0.68705), float2(-0.72499, 0.36264), float2(-0.10166, 0.61230),
    float2(-0.52110, 0.33933), float2(0.64853, 0.74904), float2(-0.16811, -0.81504),
    float2(-0.20482, 0.01848), float2(0.05831, -0.05587), float2(0.09375, 0.66141),
    float2(0.72241, 0.54457), float2(-0.33731, -0.50197), float2(0.12123, -0.83495),
    float2(-0.32795, 0.86976), float2(0.63362, -0.04826), float2(-0.19241, -0.74111),
    float2(-0.88110, 0.10267), float2(-0.45855, -0.21779), float2(-0.52560, -0.52102),
    float2(0.88238, -0.10742), float2(0.41053, 0.84277), float2(-0.90806, 0.20510),
    float2(0.67688, -0.40473), float2(0.11486, 0.36544), float2(0.73752, 0.32760),
    float2(0.11484, -0.37320), float2(0.82506, -0.01004), float2(-0.06622, -0.71482),
    float2(0.03496, -0.20895), float2(0.85952, -0.04370), float2(-0.31324, -0.05547),
    float2(-0.60599, -0.12759), float2(-0.30114, -0.64598), float2(-0.04668, 0.96059),
    float2(0.13063, -0.94761), float2(0.51321, -0.28458), float2(-0.13442, -0.72065),
    float2(0.68030, 0.09408), float2(-0.26779, 0.69146), float2(-0.73914, -0.11745),
    float2(0.51730, -0.08806), float2(0.45030, -0.81006), float2(0.85570, 0.38995),
    float2(-0.03880, -0.47999), float2(0.04030, 0.12398), float2(-0.67272, 0.04148),
    float2(0.14653, -0.83764), float2(0.67715, 0.59927), float2(-0.39756, 0.73525),
    float2(0.83682, 0.06926), float2(0.37402, -0.59232), float2(-0.53599, -0.42343),
    float2(0.52199, 0.31523), float2(0.01715, -0.19355), float2(0.13499, -0.61521),
    float2(0.75813, -0.62375), float2(-0.49615, 0.72199), float2(0.06265, -0.76026),
    float2(0.34513, 0.01799), float2(0.53238, 0.37821), float2(0.72080, 0.02163),
    float2(-0.17740, 0.18837), float2(0.50396, -0.40387), float2(-0.75464, 0.06928),
    float2(0.80285, -0.32369)
};

float3 KarisReplicaPassLite(float3 c) { return c / (1.0 + dot(c, float3(0.2126, 0.7152, 0.0722))); }
float3 DownReplicaPassLite(Texture2D src, SamplerState s, float2 uv, float2 texel) {
    float3 a = src.Sample(s, uv + texel * float2(-2, -2)).rgb, b = src.Sample(s, uv + texel * float2(0, -2)).rgb, c = src.Sample(s, uv + texel * float2(2, -2)).rgb;
    float3 d = src.Sample(s, uv + texel * float2(-1, -1)).rgb, e = src.Sample(s, uv + texel * float2(1, -1)).rgb;
    float3 f = src.Sample(s, uv + texel * float2(-2, 0)).rgb, g = src.Sample(s, uv).rgb, h = src.Sample(s, uv + texel * float2(2, 0)).rgb;
    float3 i = src.Sample(s, uv + texel * float2(-1, 1)).rgb, j = src.Sample(s, uv + texel * float2(1, 1)).rgb;
    float3 k = src.Sample(s, uv + texel * float2(-2, 2)).rgb, l = src.Sample(s, uv + texel * float2(0, 2)).rgb, m = src.Sample(s, uv + texel * float2(2, 2)).rgb;
    float3 g0 = KarisReplicaPassLite((a + b + f + g) * 0.25), g1 = KarisReplicaPassLite((b + c + g + h) * 0.25), g2 = KarisReplicaPassLite((f + g + k + l) * 0.25), g3 = KarisReplicaPassLite((g + h + l + m) * 0.25), g4 = KarisReplicaPassLite((d + e + i + j) * 0.25);
    return g0 * 0.125 + g1 * 0.125 + g2 * 0.125 + g3 * 0.125 + g4 * 0.5;
}
float3 UpReplicaPassLite(Texture2D src, SamplerState s, float2 uv, float2 texel, float radius) {
    float4 o = texel.xyxy * float4(1, 1, -1, 0) * radius;
    float3 sum = src.Sample(s, uv - o.xy).rgb + 2 * src.Sample(s, uv - o.wy).rgb + src.Sample(s, uv + o.zy).rgb;
    sum += 2 * src.Sample(s, uv - o.xw).rgb + 4 * src.Sample(s, uv).rgb + 2 * src.Sample(s, uv + o.xw).rgb;
    sum += src.Sample(s, uv - o.zy).rgb + 2 * src.Sample(s, uv + o.wy).rgb + src.Sample(s, uv + o.xy).rgb;
    return sum * (1.0 / 16.0);
}

#define TILE_TokenCullEx 16
groupshared uint gMinZTokenCullEx, gMaxZTokenCullEx, gCountTokenCullEx;
groupshared uint gListTokenCullEx[256];
[numthreads(TILE_TokenCullEx, TILE_TokenCullEx, 1)]
void MainTokenCullEx(uint3 gid : SV_GroupID, uint3 tid : SV_GroupThreadID, uint gi : SV_GroupIndex) {
    if (gi == 0) { gMinZTokenCullEx = 0x7F7FFFFF; gMaxZTokenCullEx = 0; gCountTokenCullEx = 0; }
    GroupMemoryBarrierWithGroupSync();
    uint2 px = gid.xy * TILE_TokenCullEx + tid.xy;
    float z = gDepth.Load(int3(px, 0));
    InterlockedMin(gMinZTokenCullEx, asuint(z));
    InterlockedMax(gMaxZTokenCullEx, asuint(z));
    GroupMemoryBarrierWithGroupSync();
    float zmin = asfloat(gMinZTokenCullEx), zmax = asfloat(gMaxZTokenCullEx);
    for (uint i = gi; i < gLightCount; i += TILE_TokenCullEx * TILE_TokenCullEx) {
        Light l = gLights[i];
        float dz = l.viewPos.z;
        if (dz + l.radius < zmin || dz - l.radius > zmax) continue;
        uint slot;
        InterlockedAdd(gCountTokenCullEx, 1, slot);
        if (slot < 256) gListTokenCullEx[slot] = i;
    }
    GroupMemoryBarrierWithGroupSync();
    if (gi == 0) {
        uint tileIdx = gid.y * gTilesX + gid.x;
        gTileCounts[tileIdx] = min(gCountTokenCullEx, 256u);
    }
    for (uint j = gi; j < min(gCountTokenCullEx, 256u); j += TILE_TokenCullEx * TILE_TokenCullEx)
        gTileLights[(gid.y * gTilesX + gid.x) * 256 + j] = gListTokenCullEx[j];
}

static const float3 kSsaoKernelTilePass[24] = {
    float3(-0.03451, -0.05475, 0.07624),
    float3(-0.04786, -0.08729, 0.02012),
    float3(-0.08383, 0.06278, 0.01791),
    float3(0.05453, -0.05678, 0.08254),
    float3(-0.05293, -0.02477, 0.11050),
    float3(0.09559, 0.09826, 0.02336),
    float3(-0.02040, -0.12574, 0.09049),
    float3(0.14789, 0.04707, 0.08418),
    float3(-0.08582, 0.15829, 0.08706),
    float3(-0.12798, 0.03016, 0.18451),
    float3(-0.00182, -0.12148, 0.22562),
    float3(-0.12795, 0.02359, 0.25813),
    float3(-0.20120, -0.19783, 0.16126),
    float3(-0.28860, -0.06249, 0.21295),
    float3(0.30816, 0.03978, 0.26172),
    float3(0.36970, 0.11820, 0.23078),
    float3(0.27728, 0.25536, 0.32849),
    float3(0.27554, 0.14579, 0.45502),
    float3(0.07796, -0.34224, 0.49430),
    float3(-0.41099, 0.28417, 0.43740),
    float3(-0.05981, 0.47533, 0.54416),
    float3(-0.08156, -0.00038, 0.78484),
    float3(0.35758, 0.31143, 0.71296),
    float3(-0.00728, 0.66596, 0.64418)
};
float SsaoTilePass(float2 uv, float3 viewPos, float3 viewNrm, float2 noiseScale) {
    float3 rv = gNoise.Sample(gPointWrap, uv * noiseScale).xyz * 2.0 - 1.0;
    float3 t = normalize(rv - viewNrm * dot(rv, viewNrm));
    float3x3 tbn = float3x3(t, cross(viewNrm, t), viewNrm);
    float occ = 0.0;
    [unroll]
    for (int i = 0; i < 24; ++i) {
        float3 sp = viewPos + mul(kSsaoKernelTilePass[i], tbn) * 0.75;
        float4 pp = mul(gProj, float4(sp, 1.0));
        float2 suv = pp.xy / pp.w * float2(0.5, -0.5) + 0.5;
        float d = gLinearDepth.SampleLevel(gPointClamp, suv, 0);
        occ += (d <= sp.z - 0.04 ? 1.0 : 0.0) * smoothstep(0.0, 1.0, 1.0 / abs(viewPos.z - d));
    }
    return 1.0 - occ / 24.0;
}

static const float3 kSsaoKernelBonePassMt[32] = {
    float3(0.07073, 0.01992, 0.06783),
    float3(0.06236, -0.00907, 0.07878),
    float3(0.07562, -0.01282, 0.06952),
    float3(0.00711, -0.10177, 0.03516),
    float3(-0.05968, 0.06916, 0.06830),
    float3(0.01083, -0.09320, 0.07794),
    float3(-0.04175, 0.00308, 0.12481),
    float3(-0.09829, -0.09893, 0.03194),
    float3(-0.02522, -0.04134, 0.14856),
    float3(0.06836, 0.14592, 0.05779),
    float3(0.13492, -0.12773, 0.02801),
    float3(-0.12312, 0.12040, 0.11370),
    float3(0.10633, 0.00392, 0.20002),
    float3(-0.18718, -0.12534, 0.10498),
    float3(0.04821, 0.16105, 0.21417),
    float3(0.23154, 0.01355, 0.18672),
    float3(-0.19018, 0.16887, 0.20234),
    float3(-0.23071, 0.17034, 0.20756),
    float3(0.31263, 0.20348, 0.09436),
    float3(-0.03983, -0.40077, 0.10918),
    float3(0.04042, 0.41794, 0.16614),
    float3(0.09278, 0.40021, 0.26263),
    float3(-0.39529, 0.17747, 0.29712),
    float3(-0.37323, -0.26843, 0.32833),
    float3(-0.23641, -0.35895, 0.42755),
    float3(-0.27994, -0.55874, 0.17622),
    float3(0.51328, -0.06214, 0.46316),
    float3(-0.03910, -0.55846, 0.48505),
    float3(0.36340, 0.50989, 0.48018),
    float3(-0.48631, -0.15298, 0.66655),
    float3(-0.37538, -0.50916, 0.62750),
    float3(-0.01762, 0.37195, 0.86814)
};
float SsaoBonePassMt(float2 uv, float3 viewPos, float3 viewNrm, float2 noiseScale) {
    float3 rv = gNoise.Sample(gPointWrap, uv * noiseScale).xyz * 2.0 - 1.0;
    float3 t = normalize(rv - viewNrm * dot(rv, viewNrm));
    float3x3 tbn = float3x3(t, cross(viewNrm, t), viewNrm);
    float occ = 0.0;
    [unroll]
    for (int i = 0; i < 32; ++i) {
        float3 sp = viewPos + mul(kSsaoKernelBonePassMt[i], tbn) * 0.4;
        float4 pp = mul(gProj, float4(sp, 1.0));
        float2 suv = pp.xy / pp.w * float2(0.5, -0.5) + 0.5;
        float d = gLinearDepth.SampleLevel(gPointClamp, suv, 0);
        occ += (d <= sp.z - 0.02 ? 1.0 : 0.0) * smoothstep(0.0, 1.0, 0.75 / abs(viewPos.z - d));
    }
    return 1.0 - occ / 32.0;
}

#define TILE_TileCull 16
groupshared uint gMinZTileCull, gMaxZTileCull, gCountTileCull;
groupshared uint gListTileCull[512];
[numthreads(TILE_TileCull, TILE_TileCull, 1)]
void MainTileCull(uint3 gid : SV_GroupID, uint3 tid : SV_GroupThreadID, uint gi : SV_GroupIndex) {
    if (gi == 0) { gMinZTileCull = 0x7F7FFFFF; gMaxZTileCull = 0; gCountTileCull = 0; }
    GroupMemoryBarrierWithGroupSync();
    uint2 px = gid.xy * TILE_TileCull + tid.xy;
    float z = gDepth.Load(int3(px, 0));
    InterlockedMin(gMinZTileCull, asuint(z));
    InterlockedMax(gMaxZTileCull, asuint(z));
    GroupMemoryBarrierWithGroupSync();
    float zmin = asfloat(gMinZTileCull), zmax = asfloat(gMaxZTileCull);
    for (uint i = gi; i < gLightCount; i += TILE_TileCull * TILE_TileCull) {
        Light l = gLights[i];
        float dz = l.viewPos.z;
        if (dz + l.radius < zmin || dz - l.radius > zmax) continue;
        uint slot;
        InterlockedAdd(gCountTileCull, 1, slot);
        if (slot < 512) gListTileCull[slot] = i;
    }
    GroupMemoryBarrierWithGroupSync();
    if (gi == 0) {
        uint tileIdx = gid.y * gTilesX + gid.x;
        gTileCounts[tileIdx] = min(gCountTileCull, 512u);
    }
    for (uint j = gi; j < min(gCountTileCull, 512u); j += TILE_TileCull * TILE_TileCull)
        gTileLights[(gid.y * gTilesX + gid.x) * 512 + j] = gListTileCull[j];
}

static const float3 kSsaoKernelInputPassShared[32] = {
    float3(-0.04644, 0.03536, 0.08120),
    float3(0.03472, 0.09453, 0.00595),
    float3(0.06360, -0.06445, 0.05016),
    float3(-0.06930, 0.06735, 0.04802),
    float3(-0.06092, -0.02388, 0.09343),
    float3(0.04216, -0.08648, 0.07497),
    float3(0.06667, 0.11069, 0.02511),
    float3(0.06324, -0.12605, 0.02407),
    float3(0.02013, 0.15303, 0.02430),
    float3(0.00072, 0.09865, 0.13991),
    float3(0.13717, -0.12647, 0.02216),
    float3(-0.00984, -0.14922, 0.14218),
    float3(-0.09952, 0.09924, 0.17771),
    float3(0.15536, 0.16164, 0.10727),
    float3(-0.21859, -0.15124, 0.05892),
    float3(0.02204, 0.19151, 0.22693),
    float3(0.11142, 0.22238, 0.20918),
    float3(-0.21652, 0.26269, 0.09711),
    float3(-0.23398, -0.22534, 0.20620),
    float3(-0.21388, 0.29084, 0.20926),
    float3(-0.31712, 0.14463, 0.28710),
    float3(-0.14261, -0.29504, 0.36106),
    float3(0.11687, 0.50446, 0.08884),
    float3(0.27524, 0.34775, 0.34996),
    float3(0.02090, 0.38541, 0.46751),
    float3(0.14272, 0.55811, 0.29959),
    float3(0.12621, 0.51381, 0.44933),
    float3(0.50177, -0.38768, 0.38289),
    float3(-0.24216, -0.64063, 0.39188),
    float3(-0.36910, -0.53099, 0.53480),
    float3(0.73442, -0.35715, 0.35635),
    float3(-0.64423, 0.46310, 0.51266)
};
float SsaoInputPassShared(float2 uv, float3 viewPos, float3 viewNrm, float2 noiseScale) {
    float3 rv = gNoise.Sample(gPointWrap, uv * noiseScale).xyz * 2.0 - 1.0;
    float3 t = normalize(rv - viewNrm * dot(rv, viewNrm));
    float3x3 tbn = float3x3(t, cross(viewNrm, t), viewNrm);
    float occ = 0.0;
    [unroll]
    for (int i = 0; i < 32; ++i) {
        float3 sp = viewPos + mul(kSsaoKernelInputPassShared[i], tbn) * 0.4;
        float4 pp = mul(gProj, float4(sp, 1.0));
        float2 suv = pp.xy / pp.w * float2(0.5, -0.5) + 0.5;
        float d = gLinearDepth.SampleLevel(gPointClamp, suv, 0);
        occ += (d <= sp.z - 0.025 ? 1.0 : 0.0) * smoothstep(0.0, 1.0, 0.5 / abs(viewPos.z - d));
    }
    return 1.0 - occ / 32.0;
}

