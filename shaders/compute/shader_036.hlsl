// compute/shader_036.hlsl -- ath shader 41.30-beta
#include "/Engine/Global/common.ush"
#define TILE_ShardCullSparse 8
groupshared uint gMinZShardCullSparse, gMaxZShardCullSparse, gCountShardCullSparse;
groupshared uint gListShardCullSparse[256];
[numthreads(TILE_ShardCullSparse, TILE_ShardCullSparse, 1)]
void MainShardCullSparse(uint3 gid : SV_GroupID, uint3 tid : SV_GroupThreadID, uint gi : SV_GroupIndex) {
    if (gi == 0) { gMinZShardCullSparse = 0x7F7FFFFF; gMaxZShardCullSparse = 0; gCountShardCullSparse = 0; }
    GroupMemoryBarrierWithGroupSync();
    uint2 px = gid.xy * TILE_ShardCullSparse + tid.xy;
    float z = gDepth.Load(int3(px, 0));
    InterlockedMin(gMinZShardCullSparse, asuint(z));
    InterlockedMax(gMaxZShardCullSparse, asuint(z));
    GroupMemoryBarrierWithGroupSync();
    float zmin = asfloat(gMinZShardCullSparse), zmax = asfloat(gMaxZShardCullSparse);
    for (uint i = gi; i < gLightCount; i += TILE_ShardCullSparse * TILE_ShardCullSparse) {
        Light l = gLights[i];
        float dz = l.viewPos.z;
        if (dz + l.radius < zmin || dz - l.radius > zmax) continue;
        uint slot;
        InterlockedAdd(gCountShardCullSparse, 1, slot);
        if (slot < 256) gListShardCullSparse[slot] = i;
    }
    GroupMemoryBarrierWithGroupSync();
    if (gi == 0) {
        uint tileIdx = gid.y * gTilesX + gid.x;
        gTileCounts[tileIdx] = min(gCountShardCullSparse, 256u);
    }
    for (uint j = gi; j < min(gCountShardCullSparse, 256u); j += TILE_ShardCullSparse * TILE_ShardCullSparse)
        gTileLights[(gid.y * gTilesX + gid.x) * 256 + j] = gListShardCullSparse[j];
}

static const float2 kPoisson99B7[96] = {
    float2(0.19295, -0.56497), float2(0.37655, 0.19676), float2(0.47724, -0.25723),
    float2(-0.36164, -0.17054), float2(0.46360, -0.26589), float2(-0.42359, 0.64220),
    float2(0.04987, -0.21323), float2(-0.35944, 0.49302), float2(0.06155, -0.64519),
    float2(0.13560, 0.01333), float2(-0.16835, -0.16069), float2(0.33425, 0.41586),
    float2(0.17211, -0.53796), float2(0.48619, -0.52687), float2(0.48462, 0.52040),
    float2(0.29270, -0.00136), float2(-0.20158, -0.14133), float2(0.32310, -0.44908),
    float2(0.09881, -0.52008), float2(-0.92458, 0.24108), float2(-0.05990, 0.95230),
    float2(0.06083, 0.82550), float2(0.25387, -0.09411), float2(-0.44537, 0.23233),
    float2(0.66170, 0.44956), float2(0.73160, -0.65975), float2(0.11914, 0.93758),
    float2(0.79649, 0.48430), float2(-0.22373, -0.66838), float2(-0.13985, -0.68370),
    float2(-0.80862, 0.20100), float2(0.23761, -0.84276), float2(0.17331, 0.31328),
    float2(0.52426, -0.51530), float2(0.26614, 0.86615), float2(-0.13921, -0.31116),
    float2(-0.42406, 0.19205), float2(0.73536, -0.54552), float2(0.76308, -0.02000),
    float2(-0.43816, 0.14534), float2(-0.66080, -0.68538), float2(-0.41246, -0.42164),
    float2(-0.25806, 0.70441), float2(-0.89870, -0.27151), float2(-0.58160, 0.46917),
    float2(0.94769, 0.19200), float2(-0.01649, -0.84895), float2(-0.80853, 0.00493),
    float2(0.34401, 0.29514), float2(0.58538, -0.47070), float2(-0.17481, 0.63671),
    float2(-0.21796, 0.64804), float2(-0.44008, 0.86480), float2(0.51131, 0.84198),
    float2(-0.12374, 0.56809), float2(0.59793, -0.45237), float2(0.09338, 0.80280),
    float2(-0.09826, -0.70622), float2(-0.11307, -0.82367), float2(0.41554, -0.46814),
    float2(-0.24044, -0.91058), float2(0.01814, 0.86236), float2(-0.52291, 0.38041),
    float2(-0.56086, 0.41852), float2(0.56747, -0.69627), float2(0.05573, 0.43548),
    float2(-0.26936, -0.79343), float2(-0.08423, 0.20393), float2(-0.09764, 0.47476),
    float2(0.27492, 0.62851), float2(-0.16591, 0.16621), float2(-0.34202, 0.07039),
    float2(-0.38304, 0.62168), float2(-0.27394, -0.31162), float2(-0.18336, 0.72780),
    float2(0.32126, -0.34351), float2(0.93769, -0.33723), float2(-0.31266, 0.13430),
    float2(-0.08097, 0.87922), float2(0.83011, 0.23927), float2(-0.83445, 0.17302),
    float2(-0.43388, -0.17791), float2(-0.90110, 0.29773), float2(0.15482, 0.17606),
    float2(0.20926, 0.07326), float2(0.86732, 0.14355), float2(0.39471, 0.59015),
    float2(-0.56960, -0.55924), float2(-0.86449, -0.49909), float2(-0.36709, -0.46879),
    float2(0.50464, -0.35514), float2(-0.36300, -0.61546), float2(0.41207, 0.25781),
    float2(0.24434, -0.02186), float2(0.01587, 0.43863), float2(-0.62351, -0.51820)
};

