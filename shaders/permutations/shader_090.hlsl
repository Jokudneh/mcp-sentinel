// permutations/shader_090.hlsl -- ath shader 41.30-beta
#include "/Engine/Global/common_v2_missing.ush"
#define MSAA_X4 0
#define USE_PARALLAX 1
#define USE_SSAO 0
#define USE_BLOOM 1
#define TILE_CellCull 32
groupshared uint gMinZCellCull, gMaxZCellCull, gCountCellCull;
groupshared uint gListCellCull[256];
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
        if (slot < 256) gListCellCull[slot] = i;
    }
    GroupMemoryBarrierWithGroupSync();
    if (gi == 0) {
        uint tileIdx = gid.y * gTilesX + gid.x;
        gTileCounts[tileIdx] = min(gCountCellCull, 256u);
    }
    for (uint j = gi; j < min(gCountCellCull, 256u); j += TILE_CellCull * TILE_CellCull)
        gTileLights[(gid.y * gTilesX + gid.x) * 256 + j] = gListCellCull[j];
}

static const float3 kSsaoKernelShardPassFast[48] = {
    float3(-0.00587, -0.07045, 0.07072),
    float3(0.00127, 0.02503, 0.09721),
    float3(-0.04917, -0.05893, 0.06651),
    float3(-0.09340, -0.02868, 0.03419),
    float3(-0.06800, 0.00960, 0.08108),
    float3(-0.00844, 0.05179, 0.09641),
    float3(-0.02693, 0.10228, 0.04269),
    float3(-0.08322, -0.08360, 0.01673),
    float3(0.09488, 0.06801, 0.04470),
    float3(-0.06247, -0.01235, 0.11521),
    float3(-0.07929, -0.06071, 0.09678),
    float3(-0.09986, -0.07433, 0.07868),
    float3(0.14427, -0.05902, 0.01077),
    float3(0.06865, 0.00857, 0.15092),
    float3(-0.12400, 0.04341, 0.11796),
    float3(0.03778, -0.17854, 0.04473),
    float3(-0.03039, -0.17505, 0.09183),
    float3(-0.13925, -0.06975, 0.14515),
    float3(0.10334, -0.15508, 0.12885),
    float3(0.12228, 0.17576, 0.11065),
    float3(-0.21535, 0.12837, 0.05301),
    float3(-0.02538, 0.06882, 0.26220),
    float3(0.04123, 0.05743, 0.28028),
    float3(-0.05504, 0.28652, 0.09436),
    float3(-0.22989, 0.22851, 0.02368),
    float3(0.07418, 0.18224, 0.28234),
    float3(0.10699, 0.10641, 0.33132),
    float3(0.29650, -0.22629, 0.09448),
    float3(-0.38188, 0.07909, 0.11380),
    float3(-0.02533, 0.28411, 0.31979),
    float3(-0.03578, -0.44764, 0.04744),
    float3(0.19402, -0.42550, 0.08546),
    float3(0.24857, -0.13850, 0.41114),
    float3(0.14248, 0.45885, 0.21258),
    float3(0.04271, -0.52828, 0.15271),
    float3(0.40712, 0.34699, 0.22030),
    float3(0.49082, 0.25330, 0.24995),
    float3(0.33036, -0.49614, 0.21826),
    float3(0.37467, 0.38771, 0.38766),
    float3(-0.46055, 0.26847, 0.44457),
    float3(-0.17652, 0.00495, 0.70317),
    float3(-0.72074, 0.22361, 0.05508),
    float3(-0.40039, 0.54340, 0.40869),
    float3(-0.36896, 0.56711, 0.46730),
    float3(0.41626, -0.58843, 0.46221),
    float3(-0.18707, -0.82197, 0.28857),
    float3(0.34734, -0.19437, 0.83672),
    float3(0.37104, 0.27777, 0.84400)
};
float SsaoShardPassFast(float2 uv, float3 viewPos, float3 viewNrm, float2 noiseScale) {
    float3 rv = gNoise.Sample(gPointWrap, uv * noiseScale).xyz * 2.0 - 1.0;
    float3 t = normalize(rv - viewNrm * dot(rv, viewNrm));
    float3x3 tbn = float3x3(t, cross(viewNrm, t), viewNrm);
    float occ = 0.0;
    [unroll]
    for (int i = 0; i < 48; ++i) {
        float3 sp = viewPos + mul(kSsaoKernelShardPassFast[i], tbn) * 0.75;
        float4 pp = mul(gProj, float4(sp, 1.0));
        float2 suv = pp.xy / pp.w * float2(0.5, -0.5) + 0.5;
        float d = gLinearDepth.SampleLevel(gPointClamp, suv, 0);
        occ += (d <= sp.z - 0.04 ? 1.0 : 0.0) * smoothstep(0.0, 1.0, 1.0 / abs(viewPos.z - d));
    }
    return 1.0 - occ / 48.0;
}

