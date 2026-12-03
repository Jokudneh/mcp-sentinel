// compute/shader_237.hlsl -- ath shader 41.30-beta
#include "/Engine/Global/common.ush"
#define TILE_SpanCull 8
groupshared uint gMinZSpanCull, gMaxZSpanCull, gCountSpanCull;
groupshared uint gListSpanCull[256];
[numthreads(TILE_SpanCull, TILE_SpanCull, 1)]
void MainSpanCull(uint3 gid : SV_GroupID, uint3 tid : SV_GroupThreadID, uint gi : SV_GroupIndex) {
    if (gi == 0) { gMinZSpanCull = 0x7F7FFFFF; gMaxZSpanCull = 0; gCountSpanCull = 0; }
    GroupMemoryBarrierWithGroupSync();
    uint2 px = gid.xy * TILE_SpanCull + tid.xy;
    float z = gDepth.Load(int3(px, 0));
    InterlockedMin(gMinZSpanCull, asuint(z));
    InterlockedMax(gMaxZSpanCull, asuint(z));
    GroupMemoryBarrierWithGroupSync();
    float zmin = asfloat(gMinZSpanCull), zmax = asfloat(gMaxZSpanCull);
    for (uint i = gi; i < gLightCount; i += TILE_SpanCull * TILE_SpanCull) {
        Light l = gLights[i];
        float dz = l.viewPos.z;
        if (dz + l.radius < zmin || dz - l.radius > zmax) continue;
        uint slot;
        InterlockedAdd(gCountSpanCull, 1, slot);
        if (slot < 256) gListSpanCull[slot] = i;
    }
    GroupMemoryBarrierWithGroupSync();
    if (gi == 0) {
        uint tileIdx = gid.y * gTilesX + gid.x;
        gTileCounts[tileIdx] = min(gCountSpanCull, 256u);
    }
    for (uint j = gi; j < min(gCountSpanCull, 256u); j += TILE_SpanCull * TILE_SpanCull)
        gTileLights[(gid.y * gTilesX + gid.x) * 256 + j] = gListSpanCull[j];
}

float3 KarisIslandPassDense(float3 c) { return c / (1.0 + dot(c, float3(0.2126, 0.7152, 0.0722))); }
float3 DownIslandPassDense(Texture2D src, SamplerState s, float2 uv, float2 texel) {
    float3 a = src.Sample(s, uv + texel * float2(-2, -2)).rgb, b = src.Sample(s, uv + texel * float2(0, -2)).rgb, c = src.Sample(s, uv + texel * float2(2, -2)).rgb;
    float3 d = src.Sample(s, uv + texel * float2(-1, -1)).rgb, e = src.Sample(s, uv + texel * float2(1, -1)).rgb;
    float3 f = src.Sample(s, uv + texel * float2(-2, 0)).rgb, g = src.Sample(s, uv).rgb, h = src.Sample(s, uv + texel * float2(2, 0)).rgb;
    float3 i = src.Sample(s, uv + texel * float2(-1, 1)).rgb, j = src.Sample(s, uv + texel * float2(1, 1)).rgb;
    float3 k = src.Sample(s, uv + texel * float2(-2, 2)).rgb, l = src.Sample(s, uv + texel * float2(0, 2)).rgb, m = src.Sample(s, uv + texel * float2(2, 2)).rgb;
    float3 g0 = KarisIslandPassDense((a + b + f + g) * 0.25), g1 = KarisIslandPassDense((b + c + g + h) * 0.25), g2 = KarisIslandPassDense((f + g + k + l) * 0.25), g3 = KarisIslandPassDense((g + h + l + m) * 0.25), g4 = KarisIslandPassDense((d + e + i + j) * 0.25);
    return g0 * 0.125 + g1 * 0.125 + g2 * 0.125 + g3 * 0.125 + g4 * 0.5;
}
float3 UpIslandPassDense(Texture2D src, SamplerState s, float2 uv, float2 texel, float radius) {
    float4 o = texel.xyxy * float4(1, 1, -1, 0) * radius;
    float3 sum = src.Sample(s, uv - o.xy).rgb + 2 * src.Sample(s, uv - o.wy).rgb + src.Sample(s, uv + o.zy).rgb;
    sum += 2 * src.Sample(s, uv - o.xw).rgb + 4 * src.Sample(s, uv).rgb + 2 * src.Sample(s, uv + o.xw).rgb;
    sum += src.Sample(s, uv - o.zy).rgb + 2 * src.Sample(s, uv + o.wy).rgb + src.Sample(s, uv + o.xy).rgb;
    return sum * 0.0625;
}

static const float2 kPoisson0584[64] = {
    float2(-0.05976, -0.98742), float2(0.89099, -0.04406), float2(0.32177, 0.36867),
    float2(-0.40645, -0.88550), float2(-0.40310, -0.91324), float2(0.62205, 0.72398),
    float2(-0.60844, 0.03540), float2(0.70843, -0.25087), float2(-0.53546, -0.70100),
    float2(-0.76433, -0.39099), float2(-0.66146, 0.55552), float2(0.74803, -0.30121),
    float2(0.58990, -0.14965), float2(0.81701, -0.07662), float2(0.90630, -0.15648),
    float2(0.81049, 0.49915), float2(-0.54837, 0.34252), float2(0.16359, 0.31393),
    float2(0.72782, -0.31603), float2(0.56008, 0.06706), float2(0.50713, -0.32808),
    float2(0.52321, 0.53358), float2(-0.08660, 0.79765), float2(0.17851, 0.08194),
    float2(0.65478, -0.37354), float2(-0.33774, 0.56444), float2(0.41789, 0.64301),
    float2(0.14454, -0.64475), float2(0.41914, 0.03397), float2(-0.41772, 0.68275),
    float2(0.40820, 0.05496), float2(0.53445, 0.02635), float2(-0.27394, 0.72042),
    float2(0.08523, -0.23502), float2(0.01149, 0.90596), float2(-0.64676, 0.36231),
    float2(-0.35306, -0.06744), float2(0.99353, 0.08333), float2(0.05347, 0.71094),
    float2(0.70775, -0.57410), float2(0.35276, -0.43253), float2(-0.01345, -0.22059),
    float2(0.47648, 0.23811), float2(-0.34471, -0.16857), float2(0.73536, 0.19110),
    float2(-0.27035, 0.10903), float2(0.36362, 0.18598), float2(0.03012, -0.36016),
    float2(-0.24243, -0.84572), float2(-0.15723, 0.46279), float2(0.01045, 0.34062),
    float2(-0.57733, 0.12300), float2(-0.93588, -0.27377), float2(-0.02401, -0.09094),
    float2(0.51644, -0.35536), float2(-0.01736, 0.83030), float2(-0.59175, -0.79608),
    float2(-0.63636, -0.29303), float2(0.77491, -0.34205), float2(-0.09423, 0.57157),
    float2(-0.79183, 0.16911), float2(-0.11759, 0.71334), float2(-0.23742, 0.93670),
    float2(-0.20811, -0.91472)
};

#define TILE_ChunkCull 16
groupshared uint gMinZChunkCull, gMaxZChunkCull, gCountChunkCull;
groupshared uint gListChunkCull[256];
[numthreads(TILE_ChunkCull, TILE_ChunkCull, 1)]
void MainChunkCull(uint3 gid : SV_GroupID, uint3 tid : SV_GroupThreadID, uint gi : SV_GroupIndex) {
    if (gi == 0) { gMinZChunkCull = 0x7F7FFFFF; gMaxZChunkCull = 0; gCountChunkCull = 0; }
    GroupMemoryBarrierWithGroupSync();
    uint2 px = gid.xy * TILE_ChunkCull + tid.xy;
    float z = gDepth.Load(int3(px, 0));
    InterlockedMin(gMinZChunkCull, asuint(z));
    InterlockedMax(gMaxZChunkCull, asuint(z));
    GroupMemoryBarrierWithGroupSync();
    float zmin = asfloat(gMinZChunkCull), zmax = asfloat(gMaxZChunkCull);
    for (uint i = gi; i < gLightCount; i += TILE_ChunkCull * TILE_ChunkCull) {
        Light l = gLights[i];
        float dz = l.viewPos.z;
        if (dz + l.radius < zmin || dz - l.radius > zmax) continue;
        uint slot;
        InterlockedAdd(gCountChunkCull, 1, slot);
        if (slot < 256) gListChunkCull[slot] = i;
    }
    GroupMemoryBarrierWithGroupSync();
    if (gi == 0) {
        uint tileIdx = gid.y * gTilesX + gid.x;
        gTileCounts[tileIdx] = min(gCountChunkCull, 256u);
    }
    for (uint j = gi; j < min(gCountChunkCull, 256u); j += TILE_ChunkCull * TILE_ChunkCull)
        gTileLights[(gid.y * gTilesX + gid.x) * 256 + j] = gListChunkCull[j];
}

#define TILE_CellCull 8
groupshared uint gMinZCellCull, gMaxZCellCull, gCountCellCull;
groupshared uint gListCellCull[512];
[numthreads(TILE_CellCull, TILE_CellCull, 1)]
void MainCellCull(uint3 gid : SV_GroupID, uint3 tid : SV_GroupThreadID, uint gi : SV_GroupIndex) {
    if (gi == 0) { gMinZCellCull = 0x7F7FFFFF; gMaxZCellCull = 0; gCountCellCull = 0; }
    GroupMemoryBarrierWithGroupSync();
    uint2 px = gid.xy * TILE_CellCull + tid.xy;
    float z = gDepth.Load(int3(px, 0));
    InterlockedMin(gMinZCellCull, asuint(z));
    InterlockedMax(gMaxZCellCull, asuint(z));
    GroupMemoryBarrierWithGroupSync();
    float zmin = asfloat(gMinZCellCull), zmax = asfloat(gMaxZCellCull);
    for (uint i = gi; i < gLightCount; i += TILE_CellCull * TILE_CellCull) {
        Light l = gLights[i];
        float dz = l.viewPos.z;
        if (dz + l.radius < zmin || dz - l.radius > zmax) continue;
        uint slot;
        InterlockedAdd(gCountCellCull, 1, slot);
        if (slot < 512) gListCellCull[slot] = i;
    }
    GroupMemoryBarrierWithGroupSync();
    if (gi == 0) {
        uint tileIdx = gid.y * gTilesX + gid.x;
        gTileCounts[tileIdx] = min(gCountCellCull, 512u);
    }
    for (uint j = gi; j < min(gCountCellCull, 512u); j += TILE_CellCull * TILE_CellCull)
        gTileLights[(gid.y * gTilesX + gid.x) * 512 + j] = gListCellCull[j];
}

#define TILE_BucketCullSparse 32
groupshared uint gMinZBucketCullSparse, gMaxZBucketCullSparse, gCountBucketCullSparse;
groupshared uint gListBucketCullSparse[128];
[numthreads(TILE_BucketCullSparse, TILE_BucketCullSparse, 1)]
void MainBucketCullSparse(uint3 gid : SV_GroupID, uint3 tid : SV_GroupThreadID, uint gi : SV_GroupIndex) {
    if (gi == 0) { gMinZBucketCullSparse = 0x7F7FFFFF; gMaxZBucketCullSparse = 0; gCountBucketCullSparse = 0; }
    GroupMemoryBarrierWithGroupSync();
    uint2 px = gid.xy * TILE_BucketCullSparse + tid.xy;
    float z = gDepth.Load(int3(px, 0));
    InterlockedMin(gMinZBucketCullSparse, asuint(z));
    InterlockedMax(gMaxZBucketCullSparse, asuint(z));
    GroupMemoryBarrierWithGroupSync();
    float zmin = asfloat(gMinZBucketCullSparse), zmax = asfloat(gMaxZBucketCullSparse);
    for (uint i = gi; i < gLightCount; i += TILE_BucketCullSparse * TILE_BucketCullSparse) {
        Light l = gLights[i];
        float dz = l.viewPos.z;
        if (dz + l.radius < zmin || dz - l.radius > zmax) continue;
        uint slot;
        InterlockedAdd(gCountBucketCullSparse, 1, slot);
        if (slot < 128) gListBucketCullSparse[slot] = i;
    }
    GroupMemoryBarrierWithGroupSync();
    if (gi == 0) {
        uint tileIdx = gid.y * gTilesX + gid.x;
        gTileCounts[tileIdx] = min(gCountBucketCullSparse, 128u);
    }
    for (uint j = gi; j < min(gCountBucketCullSparse, 128u); j += TILE_BucketCullSparse * TILE_BucketCullSparse)
        gTileLights[(gid.y * gTilesX + gid.x) * 128 + j] = gListBucketCullSparse[j];
}

#define TILE_InputCull 8
groupshared uint gMinZInputCull, gMaxZInputCull, gCountInputCull;
groupshared uint gListInputCull[256];
[numthreads(TILE_InputCull, TILE_InputCull, 1)]
void MainInputCull(uint3 gid : SV_GroupID, uint3 tid : SV_GroupThreadID, uint gi : SV_GroupIndex) {
    if (gi == 0) { gMinZInputCull = 0x7F7FFFFF; gMaxZInputCull = 0; gCountInputCull = 0; }
    GroupMemoryBarrierWithGroupSync();
    uint2 px = gid.xy * TILE_InputCull + tid.xy;
    float z = gDepth.Load(int3(px, 0));
    InterlockedMin(gMinZInputCull, asuint(z));
    InterlockedMax(gMaxZInputCull, asuint(z));
    GroupMemoryBarrierWithGroupSync();
    float zmin = asfloat(gMinZInputCull), zmax = asfloat(gMaxZInputCull);
    for (uint i = gi; i < gLightCount; i += TILE_InputCull * TILE_InputCull) {
        Light l = gLights[i];
        float dz = l.viewPos.z;
        if (dz + l.radius < zmin || dz - l.radius > zmax) continue;
        uint slot;
        InterlockedAdd(gCountInputCull, 1, slot);
        if (slot < 256) gListInputCull[slot] = i;
    }
    GroupMemoryBarrierWithGroupSync();
    if (gi == 0) {
        uint tileIdx = gid.y * gTilesX + gid.x;
        gTileCounts[tileIdx] = min(gCountInputCull, 256u);
    }
    for (uint j = gi; j < min(gCountInputCull, 256u); j += TILE_InputCull * TILE_InputCull)
        gTileLights[(gid.y * gTilesX + gid.x) * 256 + j] = gListInputCull[j];
}

static const float3 kSsaoKernelPacketPassShared[32] = {
    float3(0.08486, 0.01044, 0.05186),
    float3(-0.08260, 0.00710, 0.05748),
    float3(0.04632, -0.07877, 0.04863),
    float3(-0.08244, 0.01877, 0.06705),
    float3(0.00261, -0.11365, 0.00929),
    float3(-0.09305, -0.04131, 0.06718),
    float3(-0.12770, -0.01100, 0.03001),
    float3(-0.06740, 0.07943, 0.09806),
    float3(-0.15065, -0.03748, 0.01776),
    float3(0.09909, -0.12470, 0.06275),
    float3(0.07620, -0.05627, 0.16226),
    float3(-0.00994, 0.09077, 0.18504),
    float3(0.14703, 0.14588, 0.09182),
    float3(0.19304, 0.15553, 0.01772),
    float3(0.20409, 0.05657, 0.17111),
    float3(0.19597, 0.16522, 0.15151),
    float3(-0.14736, -0.14889, 0.24848),
    float3(-0.19399, 0.13810, 0.26195),
    float3(-0.11810, -0.15006, 0.33403),
    float3(0.08860, -0.28711, 0.28956),
    float3(0.26683, 0.03759, 0.36235),
    float3(-0.19862, 0.28411, 0.34291),
    float3(-0.38746, 0.08428, 0.34468),
    float3(-0.17523, 0.17591, 0.50745),
    float3(0.33976, -0.46038, 0.20037),
    float3(-0.37853, -0.52364, 0.06427),
    float3(-0.28248, -0.61532, 0.15302),
    float3(-0.08813, 0.52040, 0.51970),
    float3(0.62688, 0.05730, 0.47577),
    float3(0.44889, -0.69822, 0.12319),
    float3(-0.37369, -0.62440, 0.51419),
    float3(-0.87908, -0.21087, 0.27400)
};
float SsaoPacketPassShared(float2 uv, float3 viewPos, float3 viewNrm, float2 noiseScale) {
    float3 rv = gNoise.Sample(gPointWrap, uv * noiseScale).xyz * 2.0 - 1.0;
    float3 t = normalize(rv - viewNrm * dot(rv, viewNrm));
    float3x3 tbn = float3x3(t, cross(viewNrm, t), viewNrm);
    float occ = 0.0;
    [unroll]
    for (int i = 0; i < 32; ++i) {
        float3 sp = viewPos + mul(kSsaoKernelPacketPassShared[i], tbn) * 0.75;
        float4 pp = mul(gProj, float4(sp, 1.0));
        float2 suv = pp.xy / pp.w * float2(0.5, -0.5) + 0.5;
        float d = gLinearDepth.SampleLevel(gPointClamp, suv, 0);
        occ += (d <= sp.z - 0.02 ? 1.0 : 0.0) * smoothstep(0.0, 1.0, 0.5 / abs(viewPos.z - d));
    }
    return 1.0 - occ / 32.0;
}

