// permutations/shader_345.hlsl -- ath shader 41.30-beta
#include "/Engine/Global/common.ush"
#define USE_MOTION_VECTORS 1
#define MSAA_X4 1
#define QUALITY_LOW 0
#define TILE_ChannelCull 32
groupshared uint gMinZChannelCull, gMaxZChannelCull, gCountChannelCull;
groupshared uint gListChannelCull[128];
[numthreads(TILE_ChannelCull, TILE_ChannelCull, 1)]
void MainChannelCull(uint3 gid : SV_GroupID, uint3 tid : SV_GroupThreadID, uint gi : SV_GroupIndex) {
    if (gi == 0) { gMinZChannelCull = 0x7F7FFFFF; gMaxZChannelCull = 0; gCountChannelCull = 0; }
    GroupMemoryBarrierWithGroupSync();
    uint2 px = gid.xy * TILE_ChannelCull + tid.xy;
    float z = gDepth.Load(int3(px, 0));
    InterlockedMin(gMinZChannelCull, asuint(z));
    InterlockedMax(gMaxZChannelCull, asuint(z));
    GroupMemoryBarrierWithGroupSync();
    float zmin = asfloat(gMinZChannelCull), zmax = asfloat(gMaxZChannelCull);
    for (uint i = gi; i < gLightCount; i += TILE_ChannelCull * TILE_ChannelCull) {
        Light l = gLights[i];
        float dz = l.viewPos.z;
        if (dz + l.radius < zmin || dz - l.radius > zmax) continue;
        uint slot;
        InterlockedAdd(gCountChannelCull, 1, slot);
        if (slot < 128) gListChannelCull[slot] = i;
    }
    GroupMemoryBarrierWithGroupSync();
    if (gi == 0) {
        uint tileIdx = gid.y * gTilesX + gid.x;
        gTileCounts[tileIdx] = min(gCountChannelCull, 128u);
    }
    for (uint j = gi; j < min(gCountChannelCull, 128u); j += TILE_ChannelCull * TILE_ChannelCull)
        gTileLights[(gid.y * gTilesX + gid.x) * 128 + j] = gListChannelCull[j];
}

static const float2 kPoissonD127[128] = {
    float2(0.03929, 0.40508), float2(0.32847, 0.26819), float2(0.07288, -0.36350),
    float2(0.16314, -0.85243), float2(0.32871, 0.60587), float2(-0.37904, 0.22979),
    float2(0.30038, -0.79700), float2(-0.30165, -0.48068), float2(0.12236, -0.75554),
    float2(0.62935, -0.41359), float2(-0.49579, -0.66162), float2(0.57865, 0.35512),
    float2(-0.60116, 0.78251), float2(-0.86306, 0.14709), float2(-0.30086, -0.08999),
    float2(-0.50928, -0.31210), float2(0.76785, -0.12224), float2(0.05528, 0.16697),
    float2(-0.92973, -0.09225), float2(-0.61042, 0.61521), float2(-0.85991, -0.27935),
    float2(0.34049, 0.39061), float2(0.20158, 0.57088), float2(-0.49136, 0.49909),
    float2(0.41589, -0.69202), float2(-0.83796, 0.35722), float2(-0.33836, 0.63105),
    float2(-0.41455, 0.77528), float2(-0.18231, 0.37895), float2(-0.36962, -0.68960),
    float2(-0.42700, -0.74904), float2(-0.61438, -0.37862), float2(-0.65317, -0.62185),
    float2(-0.55122, -0.76161), float2(-0.19111, -0.35564), float2(-0.56246, -0.49748),
    float2(0.18134, 0.45761), float2(0.71242, -0.00706), float2(-0.13982, 0.29046),
    float2(0.80171, 0.21223), float2(0.85919, 0.11123), float2(-0.38419, 0.25478),
    float2(-0.44639, 0.40309), float2(0.02106, 0.87699), float2(0.63860, 0.13621),
    float2(0.01969, 0.43636), float2(-0.18512, 0.12543), float2(0.22367, -0.93192),
    float2(0.12713, -0.63567), float2(0.31702, -0.28140), float2(0.27848, 0.05027),
    float2(-0.76666, 0.36551), float2(-0.20852, -0.76634), float2(-0.61279, -0.49168),
    float2(-0.61025, -0.39875), float2(0.27182, 0.23170), float2(-0.53284, -0.68047),
    float2(0.07692, 0.98241), float2(-0.93110, 0.28638), float2(0.29820, 0.52228),
    float2(-0.76908, -0.03231), float2(-0.52680, 0.26174), float2(-0.62486, -0.29921),
    float2(0.83834, 0.52047), float2(-0.27303, -0.40171), float2(0.26061, 0.40584),
    float2(-0.71144, 0.31892), float2(0.69771, -0.63240), float2(0.51960, -0.32345),
    float2(0.67473, 0.32301), float2(0.09122, -0.23458), float2(0.00971, 0.28837),
    float2(0.36324, -0.03708), float2(-0.08125, -0.80704), float2(0.29105, 0.09954),
    float2(-0.59871, 0.37849), float2(0.18480, -0.92474), float2(-0.71329, -0.13658),
    float2(-0.01238, -0.31452), float2(0.67037, -0.03925), float2(-0.76781, 0.06700),
    float2(0.05984, 0.62469), float2(0.36955, 0.77249), float2(-0.27897, 0.62279),
    float2(-0.69625, 0.31009), float2(-0.64407, 0.24455), float2(-0.56224, -0.61273),
    float2(-0.28716, -0.72424), float2(-0.27750, 0.41404), float2(0.84331, -0.50576),
    float2(-0.81243, 0.35001), float2(0.09074, -0.05621), float2(0.74248, -0.27829),
    float2(0.03622, 0.33921), float2(0.50328, 0.40175), float2(-0.04686, -0.77174),
    float2(-0.05476, 0.72900), float2(-0.76883, -0.05596), float2(0.33557, -0.53329),
    float2(-0.73802, 0.05277), float2(0.96720, 0.13313), float2(0.27537, 0.39518),
    float2(0.66471, 0.58139), float2(-0.41101, -0.26741), float2(-0.27627, -0.95567),
    float2(-0.51857, 0.12668), float2(-0.56273, 0.05613), float2(0.56261, -0.69800),
    float2(-0.08069, -0.99295), float2(-0.07954, 0.05959), float2(0.45533, -0.30818),
    float2(-0.10501, 0.25387), float2(-0.40389, -0.72212), float2(-0.13671, 0.68876),
    float2(-0.13855, 0.69170), float2(0.88869, 0.25575), float2(-0.67833, 0.24952),
    float2(0.73166, 0.17166), float2(0.20574, 0.70015), float2(0.96471, -0.09919),
    float2(-0.61585, 0.72183), float2(0.24968, 0.12694), float2(0.87071, 0.07648),
    float2(-0.52640, -0.77559), float2(-0.23981, 0.09636), float2(-0.32194, -0.33921),
    float2(-0.33654, -0.32794), float2(-0.80976, -0.19893)
};

