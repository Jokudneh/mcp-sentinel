// compute/shader_010.hlsl -- ath shader 41.30-beta
#include "/Engine/Global/common.ush"
#define TILE_LayerCull 16
groupshared uint gMinZLayerCull, gMaxZLayerCull, gCountLayerCull;
groupshared uint gListLayerCull[128];
[numthreads(TILE_LayerCull, TILE_LayerCull, 1)]
void MainLayerCull(uint3 gid : SV_GroupID, uint3 tid : SV_GroupThreadID, uint gi : SV_GroupIndex) {
    if (gi == 0) { gMinZLayerCull = 0x7F7FFFFF; gMaxZLayerCull = 0; gCountLayerCull = 0; }
    GroupMemoryBarrierWithGroupSync();
    uint2 px = gid.xy * TILE_LayerCull + tid.xy;
    float z = gDepth.Load(int3(px, 0));
    InterlockedMin(gMinZLayerCull, asuint(z));
    InterlockedMax(gMaxZLayerCull, asuint(z));
    GroupMemoryBarrierWithGroupSync();
    float zmin = asfloat(gMinZLayerCull), zmax = asfloat(gMaxZLayerCull);
    for (uint i = gi; i < gLightCount; i += TILE_LayerCull * TILE_LayerCull) {
        Light l = gLights[i];
        float dz = l.viewPos.z;
        if (dz + l.radius < zmin || dz - l.radius > zmax) continue;
        uint slot;
        InterlockedAdd(gCountLayerCull, 1, slot);
        if (slot < 128) gListLayerCull[slot] = i;
    }
    GroupMemoryBarrierWithGroupSync();
    if (gi == 0) {
        uint tileIdx = gid.y * gTilesX + gid.x;
        gTileCounts[tileIdx] = min(gCountLayerCull, 128u);
    }
    for (uint j = gi; j < min(gCountLayerCull, 128u); j += TILE_LayerCull * TILE_LayerCull)
        gTileLights[(gid.y * gTilesX + gid.x) * 128 + j] = gListLayerCull[j];
}

#define TILE_TileCullDense 8
groupshared uint gMinZTileCullDense, gMaxZTileCullDense, gCountTileCullDense;
groupshared uint gListTileCullDense[256];
[numthreads(TILE_TileCullDense, TILE_TileCullDense, 1)]
void MainTileCullDense(uint3 gid : SV_GroupID, uint3 tid : SV_GroupThreadID, uint gi : SV_GroupIndex) {
    if (gi == 0) { gMinZTileCullDense = 0x7F7FFFFF; gMaxZTileCullDense = 0; gCountTileCullDense = 0; }
    GroupMemoryBarrierWithGroupSync();
    uint2 px = gid.xy * TILE_TileCullDense + tid.xy;
    float z = gDepth.Load(int3(px, 0));
    InterlockedMin(gMinZTileCullDense, asuint(z));
    InterlockedMax(gMaxZTileCullDense, asuint(z));
    GroupMemoryBarrierWithGroupSync();
    float zmin = asfloat(gMinZTileCullDense), zmax = asfloat(gMaxZTileCullDense);
    for (uint i = gi; i < gLightCount; i += TILE_TileCullDense * TILE_TileCullDense) {
        Light l = gLights[i];
        float dz = l.viewPos.z;
        if (dz + l.radius < zmin || dz - l.radius > zmax) continue;
        uint slot;
        InterlockedAdd(gCountTileCullDense, 1, slot);
        if (slot < 256) gListTileCullDense[slot] = i;
    }
    GroupMemoryBarrierWithGroupSync();
    if (gi == 0) {
        uint tileIdx = gid.y * gTilesX + gid.x;
        gTileCounts[tileIdx] = min(gCountTileCullDense, 256u);
    }
    for (uint j = gi; j < min(gCountTileCullDense, 256u); j += TILE_TileCullDense * TILE_TileCullDense)
        gTileLights[(gid.y * gTilesX + gid.x) * 256 + j] = gListTileCullDense[j];
}

static const float3 kSsaoKernelLanePass[64] = {
    float3(0.04601, -0.07877, 0.04097),
    float3(0.07713, 0.04191, 0.04835),
    float3(-0.06698, 0.06725, 0.03417),
    float3(0.02888, 0.06287, 0.07492),
    float3(0.07697, -0.06007, 0.03439),
    float3(0.00909, 0.01848, 0.10346),
    float3(-0.09491, -0.05013, 0.01113),
    float3(-0.10502, 0.02477, 0.02504),
    float3(-0.00329, 0.03992, 0.10680),
    float3(-0.08467, -0.06532, 0.04941),
    float3(0.08273, 0.01228, 0.08878),
    float3(-0.08286, -0.08557, 0.04285),
    float3(0.07036, -0.09498, 0.05794),
    float3(-0.10357, -0.05380, 0.07200),
    float3(0.06600, 0.06676, 0.10796),
    float3(0.03495, -0.10969, 0.09528),
    float3(0.02773, 0.10792, 0.10953),
    float3(-0.03541, 0.03831, 0.15495),
    float3(-0.13897, 0.03377, 0.09409),
    float3(-0.06525, -0.13299, 0.10105),
    float3(0.10962, -0.14236, 0.05496),
    float3(0.14903, 0.10427, 0.07542),
    float3(0.11346, 0.00328, 0.17232),
    float3(-0.08538, -0.04489, 0.19353),
    float3(-0.18132, -0.06358, 0.12005),
    float3(0.21907, -0.04952, 0.07668),
    float3(-0.06123, 0.16608, 0.17447),
    float3(0.11700, -0.20400, 0.11131),
    float3(0.16502, 0.00213, 0.21655),
    float3(-0.17937, -0.15056, 0.16205),
    float3(0.15247, 0.20390, 0.15439),
    float3(0.27338, 0.13398, 0.06427),
    float3(-0.18550, 0.19311, 0.18418),
    float3(0.24750, -0.20565, 0.10753),
    float3(-0.00073, 0.17966, 0.30503),
    float3(0.28578, 0.18013, 0.14887),
    float3(0.35911, 0.11008, 0.08344),
    float3(-0.20054, -0.29532, 0.18226),
    float3(0.14718, -0.31283, 0.23368),
    float3(0.05535, 0.22252, 0.36872),
    float3(0.36645, 0.17787, 0.19491),
    float3(-0.32963, -0.22530, 0.24675),
    float3(-0.27831, -0.39954, 0.02574),
    float3(-0.06891, -0.34126, 0.36756),
    float3(0.37677, -0.14887, 0.33454),
    float3(-0.02088, -0.51477, 0.17759),
    float3(-0.15824, -0.29758, 0.45339),
    float3(-0.42864, -0.29812, 0.26468),
    float3(0.31363, -0.05178, 0.51623),
    float3(-0.52307, -0.14219, 0.31625),
    float3(-0.51081, 0.08300, 0.39217),
    float3(-0.50284, 0.38979, 0.21480),
    float3(0.47043, -0.17996, 0.47764),
    float3(-0.20349, 0.51429, 0.45660),
    float3(-0.73226, 0.03756, 0.10517),
    float3(-0.35060, 0.41296, 0.53969),
    float3(0.38967, 0.28524, 0.62403),
    float3(0.21347, 0.26865, 0.73802),
    float3(0.36552, 0.46025, 0.59896),
    float3(0.43713, -0.57630, 0.47412),
    float3(0.60051, 0.45992, 0.47092),
    float3(0.56186, -0.37491, 0.62108),
    float3(0.81127, -0.40032, 0.27188),
    float3(-0.72349, 0.58524, 0.28113)
};
float SsaoLanePass(float2 uv, float3 viewPos, float3 viewNrm, float2 noiseScale) {
    float3 rv = gNoise.Sample(gPointWrap, uv * noiseScale).xyz * 2.0 - 1.0;
    float3 t = normalize(rv - viewNrm * dot(rv, viewNrm));
    float3x3 tbn = float3x3(t, cross(viewNrm, t), viewNrm);
    float occ = 0.0;
    [unroll]
    for (int i = 0; i < 64; ++i) {
        float3 sp = viewPos + mul(kSsaoKernelLanePass[i], tbn) * 1.0;
        float4 pp = mul(gProj, float4(sp, 1.0));
        float2 suv = pp.xy / pp.w * float2(0.5, -0.5) + 0.5;
        float d = gLinearDepth.SampleLevel(gPointClamp, suv, 0);
        occ += (d <= sp.z - 0.02 ? 1.0 : 0.0) * smoothstep(0.0, 1.0, 0.5 / abs(viewPos.z - d));
    }
    return 1.0 - occ / 64.0;
}

static const float3 kSsaoKernelEpochPassLite[48] = {
    float3(0.01002, 0.04513, 0.08867),
    float3(0.01544, -0.02186, 0.09676),
    float3(-0.10092, -0.00045, 0.01138),
    float3(-0.01075, -0.07839, 0.06675),
    float3(0.06294, -0.07905, 0.03286),
    float3(0.00505, -0.10389, 0.03507),
    float3(-0.06249, 0.04607, 0.08356),
    float3(0.08175, 0.07800, 0.03778),
    float3(0.01365, -0.10656, 0.06390),
    float3(-0.09575, -0.03475, 0.08338),
    float3(-0.09008, -0.01126, 0.10534),
    float3(0.10701, -0.10062, 0.01054),
    float3(-0.03850, -0.15045, 0.01723),
    float3(0.04781, 0.10415, 0.12012),
    float3(-0.02963, 0.12175, 0.12440),
    float3(0.10335, 0.15606, 0.01638),
    float3(-0.18385, 0.00150, 0.07871),
    float3(-0.00073, 0.14494, 0.15593),
    float3(0.07476, 0.16077, 0.14105),
    float3(0.01754, -0.11598, 0.21055),
    float3(0.14848, -0.15942, 0.13493),
    float3(0.12748, -0.08226, 0.22608),
    float3(-0.08357, 0.21979, 0.16812),
    float3(0.00012, 0.23594, 0.19586),
    float3(0.21400, -0.23193, 0.07770),
    float3(0.30747, -0.04169, 0.14884),
    float3(0.04985, 0.30950, 0.18512),
    float3(0.02470, -0.28801, 0.25393),
    float3(0.09719, 0.26479, 0.29237),
    float3(0.25678, 0.32807, 0.10031),
    float3(0.39985, -0.08572, 0.19152),
    float3(0.33533, 0.32349, 0.09438),
    float3(-0.02701, 0.32254, 0.38110),
    float3(0.37823, 0.35625, 0.07789),
    float3(-0.03071, -0.17224, 0.52308),
    float3(0.07912, 0.31813, 0.47667),
    float3(0.12328, 0.18161, 0.56512),
    float3(0.46149, -0.41874, 0.12088),
    float3(-0.01617, 0.38200, 0.54295),
    float3(-0.01504, -0.01716, 0.69377),
    float3(0.62517, 0.32513, 0.17051),
    float3(0.41796, -0.22486, 0.58928),
    float3(-0.75392, -0.05620, 0.22597),
    float3(-0.26599, 0.70654, 0.32583),
    float3(0.59746, -0.50641, 0.34606),
    float3(-0.79193, 0.02312, 0.40770),
    float3(-0.38399, 0.19664, 0.82000),
    float3(-0.30893, 0.00960, 0.91194)
};
float SsaoEpochPassLite(float2 uv, float3 viewPos, float3 viewNrm, float2 noiseScale) {
    float3 rv = gNoise.Sample(gPointWrap, uv * noiseScale).xyz * 2.0 - 1.0;
    float3 t = normalize(rv - viewNrm * dot(rv, viewNrm));
    float3x3 tbn = float3x3(t, cross(viewNrm, t), viewNrm);
    float occ = 0.0;
    [unroll]
    for (int i = 0; i < 48; ++i) {
        float3 sp = viewPos + mul(kSsaoKernelEpochPassLite[i], tbn) * 1.0;
        float4 pp = mul(gProj, float4(sp, 1.0));
        float2 suv = pp.xy / pp.w * float2(0.5, -0.5) + 0.5;
        float d = gLinearDepth.SampleLevel(gPointClamp, suv, 0);
        occ += (d <= sp.z - 0.04 ? 1.0 : 0.0) * smoothstep(0.0, 1.0, 0.75 / abs(viewPos.z - d));
    }
    return 1.0 - occ / 48.0;
}

float3 KarisReplicaPassLocal(float3 c) { return c / (1.0 + dot(c, float3(0.2126, 0.7152, 0.0722))); }
float3 DownReplicaPassLocal(Texture2D src, SamplerState s, float2 uv, float2 texel) {
    float3 a = src.Sample(s, uv + texel * float2(-2, -2)).rgb, b = src.Sample(s, uv + texel * float2(0, -2)).rgb, c = src.Sample(s, uv + texel * float2(2, -2)).rgb;
    float3 d = src.Sample(s, uv + texel * float2(-1, -1)).rgb, e = src.Sample(s, uv + texel * float2(1, -1)).rgb;
    float3 f = src.Sample(s, uv + texel * float2(-2, 0)).rgb, g = src.Sample(s, uv).rgb, h = src.Sample(s, uv + texel * float2(2, 0)).rgb;
    float3 i = src.Sample(s, uv + texel * float2(-1, 1)).rgb, j = src.Sample(s, uv + texel * float2(1, 1)).rgb;
    float3 k = src.Sample(s, uv + texel * float2(-2, 2)).rgb, l = src.Sample(s, uv + texel * float2(0, 2)).rgb, m = src.Sample(s, uv + texel * float2(2, 2)).rgb;
    float3 g0 = KarisReplicaPassLocal((a + b + f + g) * 0.25), g1 = KarisReplicaPassLocal((b + c + g + h) * 0.25), g2 = KarisReplicaPassLocal((f + g + k + l) * 0.25), g3 = KarisReplicaPassLocal((g + h + l + m) * 0.25), g4 = KarisReplicaPassLocal((d + e + i + j) * 0.25);
    return g0 * 0.125 + g1 * 0.125 + g2 * 0.125 + g3 * 0.125 + g4 * 0.5;
}
float3 UpReplicaPassLocal(Texture2D src, SamplerState s, float2 uv, float2 texel, float radius) {
    float4 o = texel.xyxy * float4(1, 1, -1, 0) * radius;
    float3 sum = src.Sample(s, uv - o.xy).rgb + 2 * src.Sample(s, uv - o.wy).rgb + src.Sample(s, uv + o.zy).rgb;
    sum += 2 * src.Sample(s, uv - o.xw).rgb + 4 * src.Sample(s, uv).rgb + 2 * src.Sample(s, uv + o.xw).rgb;
    sum += src.Sample(s, uv - o.zy).rgb + 2 * src.Sample(s, uv + o.wy).rgb + src.Sample(s, uv + o.xy).rgb;
    return sum * (1.0 / 16.0);
}

float3 KarisChunkPassOrdered(float3 c) { return c / (1.0 + dot(c, float3(0.2126, 0.7152, 0.0722))); }
float3 DownChunkPassOrdered(Texture2D src, SamplerState s, float2 uv, float2 texel) {
    float3 a = src.Sample(s, uv + texel * float2(-2, -2)).rgb, b = src.Sample(s, uv + texel * float2(0, -2)).rgb, c = src.Sample(s, uv + texel * float2(2, -2)).rgb;
    float3 d = src.Sample(s, uv + texel * float2(-1, -1)).rgb, e = src.Sample(s, uv + texel * float2(1, -1)).rgb;
    float3 f = src.Sample(s, uv + texel * float2(-2, 0)).rgb, g = src.Sample(s, uv).rgb, h = src.Sample(s, uv + texel * float2(2, 0)).rgb;
    float3 i = src.Sample(s, uv + texel * float2(-1, 1)).rgb, j = src.Sample(s, uv + texel * float2(1, 1)).rgb;
    float3 k = src.Sample(s, uv + texel * float2(-2, 2)).rgb, l = src.Sample(s, uv + texel * float2(0, 2)).rgb, m = src.Sample(s, uv + texel * float2(2, 2)).rgb;
    float3 g0 = KarisChunkPassOrdered((a + b + f + g) * 0.25), g1 = KarisChunkPassOrdered((b + c + g + h) * 0.25), g2 = KarisChunkPassOrdered((f + g + k + l) * 0.25), g3 = KarisChunkPassOrdered((g + h + l + m) * 0.25), g4 = KarisChunkPassOrdered((d + e + i + j) * 0.25);
    return g0 * 0.125 + g1 * 0.125 + g2 * 0.125 + g3 * 0.125 + g4 * 0.5;
}
float3 UpChunkPassOrdered(Texture2D src, SamplerState s, float2 uv, float2 texel, float radius) {
    float4 o = texel.xyxy * float4(1, 1, -1, 0) * radius;
    float3 sum = src.Sample(s, uv - o.xy).rgb + 2 * src.Sample(s, uv - o.wy).rgb + src.Sample(s, uv + o.zy).rgb;
    sum += 2 * src.Sample(s, uv - o.xw).rgb + 4 * src.Sample(s, uv).rgb + 2 * src.Sample(s, uv + o.xw).rgb;
    sum += src.Sample(s, uv - o.zy).rgb + 2 * src.Sample(s, uv + o.wy).rgb + src.Sample(s, uv + o.xy).rgb;
    return sum * 0.0625;
}

