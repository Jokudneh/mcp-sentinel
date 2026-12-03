// permutations/shader_238.hlsl -- ath shader 41.30-beta
#include "/Engine/Global/common.ush"
#define USE_TILED_LIGHTS 0
#define USE_ALPHA_TEST 1
#define USE_BLOOM 1
#define USE_MOTION_VECTORS 0
static const float2 kPoisson6F2B[48] = {
    float2(-0.27691, -0.27111), float2(-0.05902, 0.14972), float2(0.72922, 0.52667),
    float2(0.45120, 0.70746), float2(0.23655, 0.67884), float2(0.22339, 0.41357),
    float2(0.58781, -0.79811), float2(-0.62948, -0.25407), float2(-0.76196, -0.07424),
    float2(-0.13384, 0.80641), float2(0.59078, 0.17556), float2(-0.38765, -0.70234),
    float2(-0.39280, 0.38350), float2(0.17662, -0.28372), float2(0.80067, -0.15026),
    float2(0.28220, -0.39760), float2(0.81396, -0.11125), float2(-0.29695, 0.91567),
    float2(0.52400, -0.03414), float2(0.12796, 0.42302), float2(-0.30962, 0.78637),
    float2(0.63784, -0.03281), float2(0.59072, -0.80066), float2(-0.44161, 0.45651),
    float2(0.73723, -0.31292), float2(0.00886, 0.17471), float2(-0.02734, -0.82832),
    float2(-0.69640, -0.13161), float2(0.56039, -0.09528), float2(0.91710, 0.02266),
    float2(0.36237, 0.40956), float2(0.53343, 0.43643), float2(0.14879, 0.96138),
    float2(0.38082, 0.46198), float2(-0.70629, 0.09574), float2(-0.44618, 0.64175),
    float2(-0.47118, 0.46191), float2(-0.41520, -0.74640), float2(-0.51198, 0.85266),
    float2(-0.83840, -0.47208), float2(0.05153, -0.05961), float2(0.16970, -0.97845),
    float2(-0.31682, 0.21638), float2(0.55916, 0.48510), float2(0.32531, -0.50951),
    float2(-0.34662, 0.55055), float2(0.35442, 0.77418), float2(-0.07942, -0.19718)
};

#define TILE_TokenCull 8
groupshared uint gMinZTokenCull, gMaxZTokenCull, gCountTokenCull;
groupshared uint gListTokenCull[128];
[numthreads(TILE_TokenCull, TILE_TokenCull, 1)]
void MainTokenCull(uint3 gid : SV_GroupID, uint3 tid : SV_GroupThreadID, uint gi : SV_GroupIndex) {
    if (gi == 0) { gMinZTokenCull = 0x7F7FFFFF; gMaxZTokenCull = 0; gCountTokenCull = 0; }
    GroupMemoryBarrierWithGroupSync();
    uint2 px = gid.xy * TILE_TokenCull + tid.xy;
    float z = gDepth.Load(int3(px, 0));
    InterlockedMin(gMinZTokenCull, asuint(z));
    InterlockedMax(gMaxZTokenCull, asuint(z));
    GroupMemoryBarrierWithGroupSync();
    float zmin = asfloat(gMinZTokenCull), zmax = asfloat(gMaxZTokenCull);
    for (uint i = gi; i < gLightCount; i += TILE_TokenCull * TILE_TokenCull) {
        Light l = gLights[i];
        float dz = l.viewPos.z;
        if (dz + l.radius < zmin || dz - l.radius > zmax) continue;
        uint slot;
        InterlockedAdd(gCountTokenCull, 1, slot);
        if (slot < 128) gListTokenCull[slot] = i;
    }
    GroupMemoryBarrierWithGroupSync();
    if (gi == 0) {
        uint tileIdx = gid.y * gTilesX + gid.x;
        gTileCounts[tileIdx] = min(gCountTokenCull, 128u);
    }
    for (uint j = gi; j < min(gCountTokenCull, 128u); j += TILE_TokenCull * TILE_TokenCull)
        gTileLights[(gid.y * gTilesX + gid.x) * 128 + j] = gListTokenCull[j];
}

float3 AcesHandlePass(float3 x) { return saturate((x * (2.519 * x + 0.015)) / (x * (2.386 * x + 0.542) + 0.138)); }
float3 HableHandlePass(float3 x) {
    const float A = 0.151, B = 0.458, C = 0.089, D = 0.218, E = 0.017, F = 0.315;
    return ((x * (A * x + C * B) + D * E) / (x * (A * x + B) + D * F)) - E / F;
}
float3 TonemapHandlePass(float3 hdr, float exposure, Texture3D lut, SamplerState s) {
    float3 c = hdr * exposure;
    c = lerp(AcesHandlePass(c), HableHandlePass(c) / HableHandlePass(float3(11.81, 10.19, 10.62)), 0.08);
    c = pow(c, 1.0 / 2.2);
    return lut.Sample(s, c * (31.0 / 32.0) + 0.5 / 32.0).rgb;
}

static const float2 kPoisson9769[64] = {
    float2(-0.27085, -0.70113), float2(-0.04342, -0.55438), float2(-0.63271, -0.28747),
    float2(-0.14170, -0.35964), float2(-0.23247, -0.81042), float2(-0.14873, -0.02735),
    float2(0.61588, 0.51637), float2(0.73160, 0.51158), float2(0.27602, -0.51686),
    float2(0.09657, -0.50993), float2(0.50740, 0.78091), float2(0.19341, -0.20698),
    float2(-0.50472, 0.37363), float2(0.81701, -0.46702), float2(-0.07937, 0.31486),
    float2(0.49723, 0.70461), float2(-0.60505, -0.18664), float2(0.15890, -0.77026),
    float2(-0.23570, -0.81900), float2(0.83842, 0.26087), float2(0.17852, 0.28259),
    float2(0.82544, -0.40489), float2(0.82909, 0.52441), float2(-0.01094, 0.68036),
    float2(-0.57524, 0.56520), float2(0.84626, -0.00488), float2(0.03608, 0.98322),
    float2(0.60593, 0.01747), float2(-0.51938, -0.73659), float2(0.59893, 0.79350),
    float2(-0.78369, 0.23045), float2(0.68698, 0.64182), float2(-0.56811, -0.44042),
    float2(-0.23644, 0.78728), float2(-0.17031, -0.91912), float2(-0.70498, -0.40381),
    float2(0.12493, 0.22073), float2(0.04107, 0.23322), float2(-0.67228, 0.04912),
    float2(0.48491, 0.87065), float2(-0.71439, -0.64685), float2(0.11074, 0.71639),
    float2(0.39241, 0.15356), float2(0.70755, -0.38424), float2(0.60052, 0.15781),
    float2(-0.88094, 0.31607), float2(0.47891, -0.87680), float2(0.17670, -0.90830),
    float2(0.11069, 0.97825), float2(-0.74092, 0.11450), float2(0.41173, -0.47875),
    float2(-0.22445, 0.15249), float2(0.69914, -0.27186), float2(-0.76130, -0.55935),
    float2(-0.06131, 0.29365), float2(-0.52130, 0.22427), float2(0.54247, 0.20700),
    float2(-0.34774, -0.68086), float2(-0.85149, -0.48735), float2(-0.93297, -0.04186),
    float2(0.50587, 0.48785), float2(-0.45579, 0.71576), float2(0.71427, -0.37977),
    float2(-0.70676, 0.64940)
};

