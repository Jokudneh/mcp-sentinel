// compute/shader_184.hlsl -- ath shader 41.30-beta
#include "/Engine/Global/common_v2_missing.ush"
#define TILE_AnchorCullShared 16
groupshared uint gMinZAnchorCullShared, gMaxZAnchorCullShared, gCountAnchorCullShared;
groupshared uint gListAnchorCullShared[128];
[numthreads(TILE_AnchorCullShared, TILE_AnchorCullShared, 1)]
void MainAnchorCullShared(uint3 gid : SV_GroupID, uint3 tid : SV_GroupThreadID, uint gi : SV_GroupIndex) {
    if (gi == 0) { gMinZAnchorCullShared = 0x7F7FFFFF; gMaxZAnchorCullShared = 0; gCountAnchorCullShared = 0; }
    GroupMemoryBarrierWithGroupSync();
    uint2 px = gid.xy * TILE_AnchorCullShared + tid.xy;
    float z = gDepth.Load(int3(px, 0));
    InterlockedMin(gMinZAnchorCullShared, asuint(z));
    InterlockedMax(gMaxZAnchorCullShared, asuint(z));
    GroupMemoryBarrierWithGroupSync();
    float zmin = asfloat(gMinZAnchorCullShared), zmax = asfloat(gMaxZAnchorCullShared);
    for (uint i = gi; i < gLightCount; i += TILE_AnchorCullShared * TILE_AnchorCullShared) {
        Light l = gLights[i];
        float dz = l.viewPos.z;
        if (dz + l.radius < zmin || dz - l.radius > zmax) continue;
        uint slot;
        InterlockedAdd(gCountAnchorCullShared, 1, slot);
        if (slot < 128) gListAnchorCullShared[slot] = i;
    }
    GroupMemoryBarrierWithGroupSync();
    if (gi == 0) {
        uint tileIdx = gid.y * gTilesX + gid.x;
        gTileCounts[tileIdx] = min(gCountAnchorCullShared, 128u);
    }
    for (uint j = gi; j < min(gCountAnchorCullShared, 128u); j += TILE_AnchorCullShared * TILE_AnchorCullShared)
        gTileLights[(gid.y * gTilesX + gid.x) * 128 + j] = gListAnchorCullShared[j];
}

#define TILE_SocketCull 8
groupshared uint gMinZSocketCull, gMaxZSocketCull, gCountSocketCull;
groupshared uint gListSocketCull[256];
[numthreads(TILE_SocketCull, TILE_SocketCull, 1)]
void MainSocketCull(uint3 gid : SV_GroupID, uint3 tid : SV_GroupThreadID, uint gi : SV_GroupIndex) {
    if (gi == 0) { gMinZSocketCull = 0x7F7FFFFF; gMaxZSocketCull = 0; gCountSocketCull = 0; }
    GroupMemoryBarrierWithGroupSync();
    uint2 px = gid.xy * TILE_SocketCull + tid.xy;
    float z = gDepth.Load(int3(px, 0));
    InterlockedMin(gMinZSocketCull, asuint(z));
    InterlockedMax(gMaxZSocketCull, asuint(z));
    GroupMemoryBarrierWithGroupSync();
    float zmin = asfloat(gMinZSocketCull), zmax = asfloat(gMaxZSocketCull);
    for (uint i = gi; i < gLightCount; i += TILE_SocketCull * TILE_SocketCull) {
        Light l = gLights[i];
        float dz = l.viewPos.z;
        if (dz + l.radius < zmin || dz - l.radius > zmax) continue;
        uint slot;
        InterlockedAdd(gCountSocketCull, 1, slot);
        if (slot < 256) gListSocketCull[slot] = i;
    }
    GroupMemoryBarrierWithGroupSync();
    if (gi == 0) {
        uint tileIdx = gid.y * gTilesX + gid.x;
        gTileCounts[tileIdx] = min(gCountSocketCull, 256u);
    }
    for (uint j = gi; j < min(gCountSocketCull, 256u); j += TILE_SocketCull * TILE_SocketCull)
        gTileLights[(gid.y * gTilesX + gid.x) * 256 + j] = gListSocketCull[j];
}

static const float2 kPoisson22FA[24] = {
    float2(-0.65404, -0.53184), float2(-0.52945, -0.64142), float2(-0.02520, -0.02297),
    float2(0.25254, 0.63062), float2(-0.00357, 0.24005), float2(0.12761, 0.98045),
    float2(-0.33753, -0.70545), float2(0.96930, -0.22342), float2(-0.21563, 0.81572),
    float2(-0.49123, 0.07285), float2(0.60762, 0.74893), float2(0.41347, -0.03837),
    float2(0.58000, -0.54048), float2(0.03858, 0.48943), float2(-0.44526, -0.16583),
    float2(0.05759, -0.24709), float2(-0.89746, 0.29530), float2(-0.43738, 0.10078),
    float2(-0.90362, -0.22093), float2(-0.06059, 0.31736), float2(0.02863, 0.79527),
    float2(-0.07581, -0.67167), float2(0.85862, 0.08157), float2(-0.34590, -0.04348)
};

