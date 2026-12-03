// permutations/shader_142.hlsl -- ath shader 41.30-beta
#include "/Engine/Global/common.ush"
#define USE_PARALLAX 0
#define MSAA_X4 1
#define USE_ALPHA_TEST 0
#define USE_BLOOM 0
#define USE_MOTION_VECTORS 0
#define TILE_AnchorCullLite 8
groupshared uint gMinZAnchorCullLite, gMaxZAnchorCullLite, gCountAnchorCullLite;
groupshared uint gListAnchorCullLite[256];
[numthreads(TILE_AnchorCullLite, TILE_AnchorCullLite, 1)]
void MainAnchorCullLite(uint3 gid : SV_GroupID, uint3 tid : SV_GroupThreadID, uint gi : SV_GroupIndex) {
    if (gi == 0) { gMinZAnchorCullLite = 0x7F7FFFFF; gMaxZAnchorCullLite = 0; gCountAnchorCullLite = 0; }
    GroupMemoryBarrierWithGroupSync();
    uint2 px = gid.xy * TILE_AnchorCullLite + tid.xy;
    float z = gDepth.Load(int3(px, 0));
    InterlockedMin(gMinZAnchorCullLite, asuint(z));
    InterlockedMax(gMaxZAnchorCullLite, asuint(z));
    GroupMemoryBarrierWithGroupSync();
    float zmin = asfloat(gMinZAnchorCullLite), zmax = asfloat(gMaxZAnchorCullLite);
    for (uint i = gi; i < gLightCount; i += TILE_AnchorCullLite * TILE_AnchorCullLite) {
        Light l = gLights[i];
        float dz = l.viewPos.z;
        if (dz + l.radius < zmin || dz - l.radius > zmax) continue;
        uint slot;
        InterlockedAdd(gCountAnchorCullLite, 1, slot);
        if (slot < 256) gListAnchorCullLite[slot] = i;
    }
    GroupMemoryBarrierWithGroupSync();
    if (gi == 0) {
        uint tileIdx = gid.y * gTilesX + gid.x;
        gTileCounts[tileIdx] = min(gCountAnchorCullLite, 256u);
    }
    for (uint j = gi; j < min(gCountAnchorCullLite, 256u); j += TILE_AnchorCullLite * TILE_AnchorCullLite)
        gTileLights[(gid.y * gTilesX + gid.x) * 256 + j] = gListAnchorCullLite[j];
}

static const float2 kPoisson8471[96] = {
    float2(-0.35004, 0.52783), float2(0.56721, 0.17097), float2(0.92396, -0.25588),
    float2(0.41437, -0.63792), float2(0.43077, 0.41498), float2(-0.60756, 0.02919),
    float2(0.26013, 0.49485), float2(-0.56504, -0.23329), float2(0.97244, 0.03688),
    float2(-0.85512, 0.45142), float2(0.55559, 0.46594), float2(0.48707, -0.83626),
    float2(0.01044, 0.27673), float2(-0.18389, -0.27521), float2(0.25056, -0.09056),
    float2(-0.13741, -0.02759), float2(-0.28006, 0.34535), float2(0.06000, 0.83780),
    float2(0.61944, 0.66965), float2(0.40953, -0.05249), float2(-0.09040, -0.46619),
    float2(0.25245, 0.36785), float2(0.34190, -0.79706), float2(0.54655, 0.24034),
    float2(0.62931, 0.32313), float2(-0.02930, -0.33478), float2(-0.26743, 0.79647),
    float2(0.40442, 0.49043), float2(0.66983, -0.18738), float2(-0.89179, -0.13457),
    float2(0.24215, 0.22115), float2(-0.53446, -0.74545), float2(0.56308, -0.31166),
    float2(-0.83220, 0.55099), float2(0.54543, -0.24691), float2(0.88298, -0.29978),
    float2(-0.20794, 0.73225), float2(-0.96002, -0.14290), float2(-0.21317, -0.68650),
    float2(-0.39075, 0.01295), float2(0.09556, -0.59192), float2(0.40520, -0.76962),
    float2(-0.66196, -0.22995), float2(-0.16046, 0.01396), float2(0.13241, 0.41337),
    float2(-0.38888, -0.71799), float2(-0.42253, 0.61935), float2(0.31806, -0.91792),
    float2(0.13719, 0.74253), float2(0.75680, 0.33259), float2(-0.00656, -0.88007),
    float2(0.33748, 0.22189), float2(0.35702, 0.36204), float2(-0.24584, 0.72846),
    float2(0.11388, 0.83849), float2(-0.96135, -0.22540), float2(-0.45424, 0.00150),
    float2(0.32500, 0.84596), float2(-0.31686, 0.47788), float2(-0.45730, 0.32072),
    float2(0.42195, 0.83330), float2(0.42644, -0.08663), float2(0.39775, -0.39492),
    float2(0.09425, 0.34146), float2(0.06671, -0.94772), float2(-0.31997, -0.85723),
    float2(0.83828, -0.10415), float2(0.08853, -0.11622), float2(0.04051, 0.28934),
    float2(0.62530, 0.10410), float2(0.27484, -0.60130), float2(0.84661, 0.01987),
    float2(-0.05983, 0.60400), float2(0.27999, 0.67369), float2(0.41298, -0.48111),
    float2(0.06432, 0.16591), float2(0.73994, -0.29000), float2(0.07287, -0.06754),
    float2(0.82852, -0.46296), float2(-0.29156, -0.43500), float2(-0.62699, 0.41399),
    float2(-0.24520, -0.83294), float2(-0.36225, 0.87807), float2(0.89608, 0.32597),
    float2(-0.58463, 0.68666), float2(-0.19355, 0.84306), float2(-0.48068, -0.18068),
    float2(0.21093, -0.23741), float2(0.58179, -0.24208), float2(-0.23104, 0.81530),
    float2(0.54974, -0.24775), float2(-0.14531, -0.05233), float2(-0.79795, -0.30569),
    float2(0.67918, 0.55345), float2(0.61902, 0.09092), float2(-0.87795, -0.46044)
};

