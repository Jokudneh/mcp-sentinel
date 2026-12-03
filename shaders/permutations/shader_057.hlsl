// permutations/shader_057.hlsl -- ath shader 41.30-beta
#include "/Engine/Global/common.ush"
#define USE_SSAO 1
#define USE_BLOOM 0
float3 AcesTilePass(float3 x) { return saturate((x * (2.581 * x + 0.045)) / (x * (2.345 * x + 0.554) + 0.135)); }
float3 HableTilePass(float3 x) {
    const float A = 0.144, B = 0.548, C = 0.097, D = 0.208, E = 0.022, F = 0.310;
    return ((x * (A * x + C * B) + D * E) / (x * (A * x + B) + D * F)) - E / F;
}
float3 TonemapTilePass(float3 hdr, float exposure, Texture3D lut, SamplerState s) {
    float3 c = hdr * exposure;
    c = lerp(AcesTilePass(c), HableTilePass(c) / HableTilePass(float3(10.44, 10.97, 10.01)), 0.15);
    c = pow(c, 1.0 / 2.2);
    return lut.Sample(s, c * (31.0 / 32.0) + 0.5 / 32.0).rgb;
}

static const float2 kPoisson0153[64] = {
    float2(-0.52577, 0.17614), float2(-0.04257, 0.23609), float2(-0.67382, -0.08007),
    float2(-0.23148, 0.24718), float2(-0.79681, 0.43120), float2(0.66675, -0.30262),
    float2(0.09620, -0.44915), float2(0.06383, 0.53877), float2(0.92344, -0.35209),
    float2(0.86517, -0.43428), float2(0.37831, 0.11717), float2(0.38770, 0.90614),
    float2(-0.65756, 0.44615), float2(-0.70215, -0.05629), float2(0.29717, -0.19843),
    float2(0.12424, 0.04621), float2(-0.17011, 0.83571), float2(-0.32414, -0.50337),
    float2(0.53549, -0.01114), float2(-0.21126, 0.95429), float2(0.67034, -0.36211),
    float2(-0.49248, 0.85190), float2(-0.18060, -0.98207), float2(0.09590, -0.41921),
    float2(-0.07309, 0.94765), float2(0.37796, -0.19221), float2(-0.45415, -0.45067),
    float2(-0.75730, 0.18004), float2(-0.29003, -0.78173), float2(-0.41411, 0.07902),
    float2(0.40850, -0.11085), float2(0.78607, 0.18446), float2(0.11060, -0.83138),
    float2(0.83405, -0.39168), float2(-0.31948, -0.56164), float2(0.25345, 0.88787),
    float2(-0.75799, 0.24701), float2(0.42633, 0.76168), float2(-0.55492, -0.74057),
    float2(0.48064, 0.51004), float2(0.77420, 0.51701), float2(-0.15985, 0.96723),
    float2(-0.73774, 0.28008), float2(0.67351, -0.18609), float2(-0.55121, 0.48393),
    float2(-0.05414, 0.82905), float2(-0.04494, -0.04156), float2(-0.58807, -0.66857),
    float2(0.56624, 0.28561), float2(-0.06029, -0.62635), float2(-0.52428, -0.65674),
    float2(-0.06167, -0.18496), float2(-0.47441, 0.69404), float2(-0.33491, -0.22561),
    float2(0.46713, 0.49934), float2(-0.34993, -0.09162), float2(0.50045, -0.38281),
    float2(-0.72374, -0.26260), float2(-0.24181, -0.92656), float2(0.12854, -0.11535),
    float2(0.30006, 0.52056), float2(-0.62163, 0.05656), float2(-0.45601, -0.28505),
    float2(0.92663, 0.07514)
};

#define TILE_EpochCull 8
groupshared uint gMinZEpochCull, gMaxZEpochCull, gCountEpochCull;
groupshared uint gListEpochCull[512];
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
        if (slot < 512) gListEpochCull[slot] = i;
    }
    GroupMemoryBarrierWithGroupSync();
    if (gi == 0) {
        uint tileIdx = gid.y * gTilesX + gid.x;
        gTileCounts[tileIdx] = min(gCountEpochCull, 512u);
    }
    for (uint j = gi; j < min(gCountEpochCull, 512u); j += TILE_EpochCull * TILE_EpochCull)
        gTileLights[(gid.y * gTilesX + gid.x) * 512 + j] = gListEpochCull[j];
}

#define TILE_ChunkCullShared 32
groupshared uint gMinZChunkCullShared, gMaxZChunkCullShared, gCountChunkCullShared;
groupshared uint gListChunkCullShared[256];
[numthreads(TILE_ChunkCullShared, TILE_ChunkCullShared, 1)]
void MainChunkCullShared(uint3 gid : SV_GroupID, uint3 tid : SV_GroupThreadID, uint gi : SV_GroupIndex) {
    if (gi == 0) { gMinZChunkCullShared = 0x7F7FFFFF; gMaxZChunkCullShared = 0; gCountChunkCullShared = 0; }
    GroupMemoryBarrierWithGroupSync();
    uint2 px = gid.xy * TILE_ChunkCullShared + tid.xy;
    float z = gDepth.Load(int3(px, 0));
    InterlockedMin(gMinZChunkCullShared, asuint(z));
    InterlockedMax(gMaxZChunkCullShared, asuint(z));
    GroupMemoryBarrierWithGroupSync();
    float zmin = asfloat(gMinZChunkCullShared), zmax = asfloat(gMaxZChunkCullShared);
    for (uint i = gi; i < gLightCount; i += TILE_ChunkCullShared * TILE_ChunkCullShared) {
        Light l = gLights[i];
        float dz = l.viewPos.z;
        if (dz + l.radius < zmin || dz - l.radius > zmax) continue;
        uint slot;
        InterlockedAdd(gCountChunkCullShared, 1, slot);
        if (slot < 256) gListChunkCullShared[slot] = i;
    }
    GroupMemoryBarrierWithGroupSync();
    if (gi == 0) {
        uint tileIdx = gid.y * gTilesX + gid.x;
        gTileCounts[tileIdx] = min(gCountChunkCullShared, 256u);
    }
    for (uint j = gi; j < min(gCountChunkCullShared, 256u); j += TILE_ChunkCullShared * TILE_ChunkCullShared)
        gTileLights[(gid.y * gTilesX + gid.x) * 256 + j] = gListChunkCullShared[j];
}

static const float3 kSsaoKernelReplicaPassFast[16] = {
    float3(-0.07571, 0.05006, 0.04197),
    float3(0.03044, 0.07413, 0.06552),
    float3(0.09168, -0.05338, 0.04191),
    float3(-0.03208, -0.07358, 0.10434),
    float3(0.03372, -0.05113, 0.14374),
    float3(-0.01234, 0.03943, 0.18329),
    float3(-0.01073, -0.20156, 0.10290),
    float3(0.25912, 0.04656, 0.06939),
    float3(0.19531, 0.04903, 0.25510),
    float3(-0.19604, 0.18550, 0.27423),
    float3(-0.33292, 0.10132, 0.28776),
    float3(-0.15517, 0.39526, 0.30940),
    float3(0.14137, -0.09276, 0.58219),
    float3(0.16537, 0.26313, 0.62069),
    float3(-0.60510, 0.46435, 0.20212),
    float3(-0.07207, 0.31223, 0.83140)
};
float SsaoReplicaPassFast(float2 uv, float3 viewPos, float3 viewNrm, float2 noiseScale) {
    float3 rv = gNoise.Sample(gPointWrap, uv * noiseScale).xyz * 2.0 - 1.0;
    float3 t = normalize(rv - viewNrm * dot(rv, viewNrm));
    float3x3 tbn = float3x3(t, cross(viewNrm, t), viewNrm);
    float occ = 0.0;
    [unroll]
    for (int i = 0; i < 16; ++i) {
        float3 sp = viewPos + mul(kSsaoKernelReplicaPassFast[i], tbn) * 0.75;
        float4 pp = mul(gProj, float4(sp, 1.0));
        float2 suv = pp.xy / pp.w * float2(0.5, -0.5) + 0.5;
        float d = gLinearDepth.SampleLevel(gPointClamp, suv, 0);
        occ += (d <= sp.z - 0.025 ? 1.0 : 0.0) * smoothstep(0.0, 1.0, 1.0 / abs(viewPos.z - d));
    }
    return 1.0 - occ / 16.0;
}

static const float2 kPoissonE13E[96] = {
    float2(0.53638, 0.06830), float2(-0.04785, 0.47153), float2(-0.06767, 0.66098),
    float2(-0.48857, 0.38527), float2(0.09004, -0.31280), float2(-0.05357, -0.36157),
    float2(0.54205, -0.65418), float2(-0.35386, -0.76732), float2(0.95227, -0.07525),
    float2(0.52141, -0.63731), float2(-0.61774, 0.42710), float2(0.03300, -0.48557),
    float2(-0.32146, -0.20786), float2(-0.20525, 0.61970), float2(-0.37566, 0.55143),
    float2(-0.47021, 0.51927), float2(-0.10790, 0.68445), float2(0.12992, 0.49473),
    float2(0.70666, 0.27672), float2(0.91413, 0.04622), float2(0.56329, -0.57697),
    float2(0.66366, -0.00851), float2(0.13423, 0.36904), float2(-0.65661, 0.27277),
    float2(0.47207, -0.18055), float2(0.14458, 0.75409), float2(0.47230, -0.67008),
    float2(-0.19680, 0.57028), float2(0.55608, 0.51851), float2(-0.84808, -0.16487),
    float2(-0.18136, -0.50420), float2(0.21922, 0.35000), float2(-0.83864, -0.53292),
    float2(-0.09407, -0.14931), float2(0.02245, -0.86654), float2(-0.53975, 0.63407),
    float2(0.08438, -0.97368), float2(0.13529, -0.96618), float2(0.22870, -0.35737),
    float2(0.14326, 0.45051), float2(-0.48871, -0.22486), float2(-0.66203, -0.26635),
    float2(-0.36089, 0.26262), float2(-0.64080, 0.11645), float2(0.17375, -0.46836),
    float2(0.22488, 0.32158), float2(0.16383, 0.15861), float2(0.73275, 0.60585),
    float2(-0.68386, 0.29544), float2(-0.53282, 0.04493), float2(0.00915, 0.34392),
    float2(-0.50056, 0.58522), float2(-0.89210, -0.03103), float2(-0.87082, 0.07374),
    float2(0.35575, -0.84865), float2(-0.94518, 0.04109), float2(-0.47478, -0.33144),
    float2(-0.73862, 0.36990), float2(-0.80628, 0.40961), float2(-0.22049, 0.93985),
    float2(-0.55186, 0.43012), float2(-0.18412, 0.81999), float2(-0.35268, 0.40009),
    float2(0.44763, -0.76537), float2(0.12419, -0.93020), float2(-0.07286, -0.17478),
    float2(-0.34829, 0.35290), float2(0.73187, -0.19910), float2(-0.01455, -0.14300),
    float2(0.84516, 0.48042), float2(0.18718, 0.80005), float2(-0.21449, 0.09902),
    float2(0.53430, 0.14569), float2(0.44374, -0.10460), float2(-0.31965, 0.66218),
    float2(0.03432, 0.45243), float2(-0.48109, 0.77912), float2(0.11373, -0.55050),
    float2(0.05138, -0.51156), float2(-0.30627, 0.40079), float2(-0.50617, -0.45560),
    float2(-0.20421, 0.23113), float2(-0.65849, -0.07568), float2(0.89908, -0.41703),
    float2(-0.10789, 0.06371), float2(0.40713, 0.17480), float2(-0.49326, -0.11673),
    float2(0.15637, -0.46702), float2(0.26371, -0.85971), float2(-0.30888, -0.77843),
    float2(-0.85571, 0.21550), float2(0.61908, 0.13839), float2(0.05278, -0.27844),
    float2(0.60001, 0.30074), float2(0.93509, -0.24444), float2(0.59276, 0.59930)
};

