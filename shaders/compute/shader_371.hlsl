// compute/shader_371.hlsl -- ath shader 41.30-beta
#include "/Engine/Global/common.ush"
#define TILE_NodeCullOrdered 32
groupshared uint gMinZNodeCullOrdered, gMaxZNodeCullOrdered, gCountNodeCullOrdered;
groupshared uint gListNodeCullOrdered[512];
[numthreads(TILE_NodeCullOrdered, TILE_NodeCullOrdered, 1)]
void MainNodeCullOrdered(uint3 gid : SV_GroupID, uint3 tid : SV_GroupThreadID, uint gi : SV_GroupIndex) {
    if (gi == 0) { gMinZNodeCullOrdered = 0x7F7FFFFF; gMaxZNodeCullOrdered = 0; gCountNodeCullOrdered = 0; }
    GroupMemoryBarrierWithGroupSync();
    uint2 px = gid.xy * TILE_NodeCullOrdered + tid.xy;
    float z = gDepth.Load(int3(px, 0));
    InterlockedMin(gMinZNodeCullOrdered, asuint(z));
    InterlockedMax(gMaxZNodeCullOrdered, asuint(z));
    GroupMemoryBarrierWithGroupSync();
    float zmin = asfloat(gMinZNodeCullOrdered), zmax = asfloat(gMaxZNodeCullOrdered);
    for (uint i = gi; i < gLightCount; i += TILE_NodeCullOrdered * TILE_NodeCullOrdered) {
        Light l = gLights[i];
        float dz = l.viewPos.z;
        if (dz + l.radius < zmin || dz - l.radius > zmax) continue;
        uint slot;
        InterlockedAdd(gCountNodeCullOrdered, 1, slot);
        if (slot < 512) gListNodeCullOrdered[slot] = i;
    }
    GroupMemoryBarrierWithGroupSync();
    if (gi == 0) {
        uint tileIdx = gid.y * gTilesX + gid.x;
        gTileCounts[tileIdx] = min(gCountNodeCullOrdered, 512u);
    }
    for (uint j = gi; j < min(gCountNodeCullOrdered, 512u); j += TILE_NodeCullOrdered * TILE_NodeCullOrdered)
        gTileLights[(gid.y * gTilesX + gid.x) * 512 + j] = gListNodeCullOrdered[j];
}

static const float3 kSsaoKernelReplicaPass[32] = {
    float3(0.01114, 0.06504, 0.07514),
    float3(-0.03824, 0.08085, 0.04667),
    float3(0.05334, 0.06561, 0.05972),
    float3(-0.01410, -0.00021, 0.10698),
    float3(-0.02357, -0.05976, 0.09425),
    float3(0.10262, 0.06200, 0.02245),
    float3(-0.05117, 0.08074, 0.09051),
    float3(0.03613, 0.09345, 0.10213),
    float3(-0.00584, 0.09018, 0.12747),
    float3(-0.06733, -0.15203, 0.04074),
    float3(0.10409, -0.02416, 0.15454),
    float3(-0.13100, -0.13309, 0.08779),
    float3(0.09618, -0.20252, 0.03266),
    float3(-0.12174, 0.04923, 0.21101),
    float3(-0.13369, 0.14487, 0.18780),
    float3(0.24921, -0.05182, 0.15449),
    float3(0.32243, 0.03026, 0.02735),
    float3(0.24087, 0.25400, 0.05272),
    float3(-0.35242, 0.14013, 0.06490),
    float3(0.31614, 0.26060, 0.07918),
    float3(0.34014, -0.26201, 0.13987),
    float3(0.34282, 0.23065, 0.25890),
    float3(-0.12291, 0.15559, 0.48654),
    float3(-0.37591, 0.06078, 0.41732),
    float3(-0.44367, -0.40448, 0.08425),
    float3(-0.45028, 0.26226, 0.38740),
    float3(-0.41022, 0.53828, 0.15427),
    float3(0.56864, 0.12473, 0.45799),
    float3(0.43573, 0.35361, 0.55473),
    float3(0.20278, -0.43032, 0.69130),
    float3(-0.45493, -0.73750, 0.20747),
    float3(0.88810, -0.22270, 0.23238)
};
float SsaoReplicaPass(float2 uv, float3 viewPos, float3 viewNrm, float2 noiseScale) {
    float3 rv = gNoise.Sample(gPointWrap, uv * noiseScale).xyz * 2.0 - 1.0;
    float3 t = normalize(rv - viewNrm * dot(rv, viewNrm));
    float3x3 tbn = float3x3(t, cross(viewNrm, t), viewNrm);
    float occ = 0.0;
    [unroll]
    for (int i = 0; i < 32; ++i) {
        float3 sp = viewPos + mul(kSsaoKernelReplicaPass[i], tbn) * 0.5;
        float4 pp = mul(gProj, float4(sp, 1.0));
        float2 suv = pp.xy / pp.w * float2(0.5, -0.5) + 0.5;
        float d = gLinearDepth.SampleLevel(gPointClamp, suv, 0);
        occ += (d <= sp.z - 0.02 ? 1.0 : 0.0) * smoothstep(0.0, 1.0, 0.75 / abs(viewPos.z - d));
    }
    return 1.0 - occ / 32.0;
}

#define TILE_CellCullStable 32
groupshared uint gMinZCellCullStable, gMaxZCellCullStable, gCountCellCullStable;
groupshared uint gListCellCullStable[512];
[numthreads(TILE_CellCullStable, TILE_CellCullStable, 1)]
void MainCellCullStable(uint3 gid : SV_GroupID, uint3 tid : SV_GroupThreadID, uint gi : SV_GroupIndex) {
    if (gi == 0) { gMinZCellCullStable = 0x7F7FFFFF; gMaxZCellCullStable = 0; gCountCellCullStable = 0; }
    GroupMemoryBarrierWithGroupSync();
    uint2 px = gid.xy * TILE_CellCullStable + tid.xy;
    float z = gDepth.Load(int3(px, 0));
    InterlockedMin(gMinZCellCullStable, asuint(z));
    InterlockedMax(gMaxZCellCullStable, asuint(z));
    GroupMemoryBarrierWithGroupSync();
    float zmin = asfloat(gMinZCellCullStable), zmax = asfloat(gMaxZCellCullStable);
    for (uint i = gi; i < gLightCount; i += TILE_CellCullStable * TILE_CellCullStable) {
        Light l = gLights[i];
        float dz = l.viewPos.z;
        if (dz + l.radius < zmin || dz - l.radius > zmax) continue;
        uint slot;
        InterlockedAdd(gCountCellCullStable, 1, slot);
        if (slot < 512) gListCellCullStable[slot] = i;
    }
    GroupMemoryBarrierWithGroupSync();
    if (gi == 0) {
        uint tileIdx = gid.y * gTilesX + gid.x;
        gTileCounts[tileIdx] = min(gCountCellCullStable, 512u);
    }
    for (uint j = gi; j < min(gCountCellCullStable, 512u); j += TILE_CellCullStable * TILE_CellCullStable)
        gTileLights[(gid.y * gTilesX + gid.x) * 512 + j] = gListCellCullStable[j];
}

static const float3 kSsaoKernelTokenPass[24] = {
    float3(-0.07045, -0.01705, 0.06889),
    float3(-0.05913, -0.06536, 0.05047),
    float3(-0.06307, -0.08374, 0.01730),
    float3(0.01980, -0.07547, 0.08320),
    float3(-0.09680, 0.07640, 0.02043),
    float3(-0.04767, -0.11898, 0.05393),
    float3(0.14958, 0.02118, 0.03989),
    float3(0.02157, -0.16143, 0.06820),
    float3(-0.01238, 0.14861, 0.13327),
    float3(0.03192, 0.18842, 0.12170),
    float3(0.00780, 0.01150, 0.25587),
    float3(-0.05630, 0.23653, 0.15633),
    float3(0.21649, 0.07544, 0.23036),
    float3(-0.23464, 0.24843, 0.12557),
    float3(-0.09633, 0.31945, 0.23176),
    float3(0.23122, -0.25442, 0.29277),
    float3(0.46113, -0.00472, 0.19323),
    float3(0.42156, 0.30968, 0.17495),
    float3(-0.42228, -0.12370, 0.41703),
    float3(0.51382, -0.04912, 0.41780),
    float3(0.22419, 0.64559, 0.24203),
    float3(-0.15469, -0.77218, 0.04924),
    float3(0.48531, 0.61567, 0.34436),
    float3(0.55951, -0.01204, 0.73846)
};
float SsaoTokenPass(float2 uv, float3 viewPos, float3 viewNrm, float2 noiseScale) {
    float3 rv = gNoise.Sample(gPointWrap, uv * noiseScale).xyz * 2.0 - 1.0;
    float3 t = normalize(rv - viewNrm * dot(rv, viewNrm));
    float3x3 tbn = float3x3(t, cross(viewNrm, t), viewNrm);
    float occ = 0.0;
    [unroll]
    for (int i = 0; i < 24; ++i) {
        float3 sp = viewPos + mul(kSsaoKernelTokenPass[i], tbn) * 0.5;
        float4 pp = mul(gProj, float4(sp, 1.0));
        float2 suv = pp.xy / pp.w * float2(0.5, -0.5) + 0.5;
        float d = gLinearDepth.SampleLevel(gPointClamp, suv, 0);
        occ += (d <= sp.z - 0.02 ? 1.0 : 0.0) * smoothstep(0.0, 1.0, 1.0 / abs(viewPos.z - d));
    }
    return 1.0 - occ / 24.0;
}

