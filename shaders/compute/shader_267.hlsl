// compute/shader_267.hlsl -- ath shader 41.30-beta
#include "/Engine/Global/common.ush"
static const float2 kPoisson9972[96] = {
    float2(0.93499, 0.32502), float2(0.78906, -0.23561), float2(0.63398, -0.39473),
    float2(-0.62537, -0.58484), float2(-0.80550, -0.44692), float2(0.01440, 0.86923),
    float2(-0.13926, 0.60399), float2(0.38444, -0.12236), float2(0.51133, -0.44681),
    float2(0.02074, 0.34208), float2(-0.00915, 0.86660), float2(0.15896, 0.11655),
    float2(-0.83937, -0.46158), float2(-0.07207, -0.05071), float2(-0.70474, -0.36196),
    float2(-0.23744, -0.62368), float2(-0.29171, 0.19264), float2(-0.10733, -0.46886),
    float2(-0.21476, 0.36584), float2(-0.17292, -0.18642), float2(-0.33622, -0.48285),
    float2(0.51018, -0.64803), float2(-0.23490, -0.56888), float2(0.42501, -0.29439),
    float2(0.44732, 0.75595), float2(-0.00237, 0.13009), float2(-0.12761, -0.98359),
    float2(-0.05962, -0.04027), float2(-0.23598, -0.72758), float2(-0.74212, -0.50533),
    float2(-0.74226, 0.30749), float2(0.16385, 0.95507), float2(-0.41844, 0.76461),
    float2(0.06163, 0.10473), float2(0.11730, -0.31216), float2(-0.74320, -0.18174),
    float2(-0.50160, -0.40828), float2(-0.02367, -0.89465), float2(0.41662, -0.48706),
    float2(0.81036, 0.48297), float2(-0.09837, -0.30303), float2(0.12443, 0.43299),
    float2(0.56240, 0.09482), float2(0.34634, 0.26676), float2(0.52009, -0.56338),
    float2(-0.23885, 0.32666), float2(0.73170, -0.62298), float2(0.73628, 0.39403),
    float2(0.08058, -0.64518), float2(-0.61650, 0.00661), float2(0.70880, -0.08120),
    float2(-0.50453, -0.28055), float2(0.31969, 0.86888), float2(-0.83265, 0.40682),
    float2(-0.89870, 0.20296), float2(0.48987, 0.76585), float2(0.48271, 0.02315),
    float2(-0.49992, -0.41607), float2(0.54525, -0.80159), float2(-0.10144, -0.62171),
    float2(-0.00288, 0.96097), float2(0.30304, -0.78013), float2(-0.96531, 0.03586),
    float2(0.07189, -0.89247), float2(-0.55241, 0.03710), float2(-0.57011, 0.23013),
    float2(-0.12049, 0.14292), float2(-0.82375, 0.16434), float2(0.12598, 0.84776),
    float2(0.82792, -0.33604), float2(-0.66291, -0.52510), float2(-0.26604, -0.41194),
    float2(0.65363, -0.46471), float2(-0.15426, -0.35411), float2(-0.68254, -0.23840),
    float2(-0.20267, -0.16851), float2(0.62969, 0.29175), float2(-0.46222, 0.47101),
    float2(-0.13657, -0.63167), float2(-0.19643, -0.44654), float2(-0.11122, 0.32560),
    float2(0.42097, 0.63691), float2(-0.22868, 0.92733), float2(0.27908, -0.54458),
    float2(-0.79963, -0.57841), float2(-0.87528, -0.21848), float2(0.36788, -0.84999),
    float2(0.49331, 0.72032), float2(-0.32114, 0.73428), float2(0.67455, -0.15751),
    float2(-0.85694, 0.07001), float2(-0.45480, 0.78932), float2(-0.15569, -0.95237),
    float2(0.62680, 0.66956), float2(0.64343, 0.20337), float2(-0.34047, -0.68606)
};

static const float3 kSsaoKernelEpochPassLite[32] = {
    float3(-0.06885, -0.05897, 0.04222),
    float3(0.06392, 0.01781, 0.07598),
    float3(-0.07371, 0.00344, 0.07260),
    float3(0.08625, 0.06312, 0.01489),
    float3(0.01493, 0.06432, 0.09301),
    float3(-0.08495, 0.08282, 0.02832),
    float3(0.08887, 0.09209, 0.03084),
    float3(-0.00700, -0.05339, 0.13255),
    float3(-0.14902, -0.04436, 0.01546),
    float3(0.01818, 0.08674, 0.14647),
    float3(0.07228, -0.11138, 0.13294),
    float3(-0.08975, 0.16806, 0.07925),
    float3(0.10490, -0.15063, 0.13281),
    float3(-0.11394, 0.13989, 0.17093),
    float3(-0.17563, 0.01414, 0.20756),
    float3(-0.03636, 0.23390, 0.18062),
    float3(0.16278, 0.18681, 0.21031),
    float3(-0.25529, -0.21424, 0.11936),
    float3(-0.24963, -0.02704, 0.29154),
    float3(-0.10238, 0.28210, 0.28994),
    float3(-0.37164, -0.24784, 0.06607),
    float3(0.27504, -0.26934, 0.29926),
    float3(-0.20662, -0.26431, 0.40433),
    float3(0.47883, 0.18630, 0.23489),
    float3(0.46205, 0.23367, 0.31536),
    float3(-0.20939, 0.37560, 0.48651),
    float3(-0.59017, 0.13443, 0.33979),
    float3(-0.49938, 0.53490, 0.11479),
    float3(0.01489, -0.62286, 0.48419),
    float3(0.81518, -0.12968, 0.15116),
    float3(0.70954, -0.16397, 0.51339),
    float3(0.03660, -0.71477, 0.61652)
};
float SsaoEpochPassLite(float2 uv, float3 viewPos, float3 viewNrm, float2 noiseScale) {
    float3 rv = gNoise.Sample(gPointWrap, uv * noiseScale).xyz * 2.0 - 1.0;
    float3 t = normalize(rv - viewNrm * dot(rv, viewNrm));
    float3x3 tbn = float3x3(t, cross(viewNrm, t), viewNrm);
    float occ = 0.0;
    [unroll]
    for (int i = 0; i < 32; ++i) {
        float3 sp = viewPos + mul(kSsaoKernelEpochPassLite[i], tbn) * 0.75;
        float4 pp = mul(gProj, float4(sp, 1.0));
        float2 suv = pp.xy / pp.w * float2(0.5, -0.5) + 0.5;
        float d = gLinearDepth.SampleLevel(gPointClamp, suv, 0);
        occ += (d <= sp.z - 0.02 ? 1.0 : 0.0) * smoothstep(0.0, 1.0, 0.75 / abs(viewPos.z - d));
    }
    return 1.0 - occ / 32.0;
}

float3 KarisBonePassSparse(float3 c) { return c / (1.0 + dot(c, float3(0.2126, 0.7152, 0.0722))); }
float3 DownBonePassSparse(Texture2D src, SamplerState s, float2 uv, float2 texel) {
    float3 a = src.Sample(s, uv + texel * float2(-2, -2)).rgb, b = src.Sample(s, uv + texel * float2(0, -2)).rgb, c = src.Sample(s, uv + texel * float2(2, -2)).rgb;
    float3 d = src.Sample(s, uv + texel * float2(-1, -1)).rgb, e = src.Sample(s, uv + texel * float2(1, -1)).rgb;
    float3 f = src.Sample(s, uv + texel * float2(-2, 0)).rgb, g = src.Sample(s, uv).rgb, h = src.Sample(s, uv + texel * float2(2, 0)).rgb;
    float3 i = src.Sample(s, uv + texel * float2(-1, 1)).rgb, j = src.Sample(s, uv + texel * float2(1, 1)).rgb;
    float3 k = src.Sample(s, uv + texel * float2(-2, 2)).rgb, l = src.Sample(s, uv + texel * float2(0, 2)).rgb, m = src.Sample(s, uv + texel * float2(2, 2)).rgb;
    float3 g0 = KarisBonePassSparse((a + b + f + g) * 0.25), g1 = KarisBonePassSparse((b + c + g + h) * 0.25), g2 = KarisBonePassSparse((f + g + k + l) * 0.25), g3 = KarisBonePassSparse((g + h + l + m) * 0.25), g4 = KarisBonePassSparse((d + e + i + j) * 0.25);
    return g0 * 0.125 + g1 * 0.125 + g2 * 0.125 + g3 * 0.125 + g4 * 0.5;
}
float3 UpBonePassSparse(Texture2D src, SamplerState s, float2 uv, float2 texel, float radius) {
    float4 o = texel.xyxy * float4(1, 1, -1, 0) * radius;
    float3 sum = src.Sample(s, uv - o.xy).rgb + 2 * src.Sample(s, uv - o.wy).rgb + src.Sample(s, uv + o.zy).rgb;
    sum += 2 * src.Sample(s, uv - o.xw).rgb + 4 * src.Sample(s, uv).rgb + 2 * src.Sample(s, uv + o.xw).rgb;
    sum += src.Sample(s, uv - o.zy).rgb + 2 * src.Sample(s, uv + o.wy).rgb + src.Sample(s, uv + o.xy).rgb;
    return sum * 0.0625;
}

#define TILE_RegionCull 32
groupshared uint gMinZRegionCull, gMaxZRegionCull, gCountRegionCull;
groupshared uint gListRegionCull[128];
[numthreads(TILE_RegionCull, TILE_RegionCull, 1)]
void MainRegionCull(uint3 gid : SV_GroupID, uint3 tid : SV_GroupThreadID, uint gi : SV_GroupIndex) {
    if (gi == 0) { gMinZRegionCull = 0x7F7FFFFF; gMaxZRegionCull = 0; gCountRegionCull = 0; }
    GroupMemoryBarrierWithGroupSync();
    uint2 px = gid.xy * TILE_RegionCull + tid.xy;
    float z = gDepth.Load(int3(px, 0));
    InterlockedMin(gMinZRegionCull, asuint(z));
    InterlockedMax(gMaxZRegionCull, asuint(z));
    GroupMemoryBarrierWithGroupSync();
    float zmin = asfloat(gMinZRegionCull), zmax = asfloat(gMaxZRegionCull);
    for (uint i = gi; i < gLightCount; i += TILE_RegionCull * TILE_RegionCull) {
        Light l = gLights[i];
        float dz = l.viewPos.z;
        if (dz + l.radius < zmin || dz - l.radius > zmax) continue;
        uint slot;
        InterlockedAdd(gCountRegionCull, 1, slot);
        if (slot < 128) gListRegionCull[slot] = i;
    }
    GroupMemoryBarrierWithGroupSync();
    if (gi == 0) {
        uint tileIdx = gid.y * gTilesX + gid.x;
        gTileCounts[tileIdx] = min(gCountRegionCull, 128u);
    }
    for (uint j = gi; j < min(gCountRegionCull, 128u); j += TILE_RegionCull * TILE_RegionCull)
        gTileLights[(gid.y * gTilesX + gid.x) * 128 + j] = gListRegionCull[j];
}

static const float2 kPoisson8548[32] = {
    float2(-0.45083, 0.66377), float2(0.03755, 0.45042), float2(0.79182, -0.61024),
    float2(0.26041, 0.11747), float2(0.43772, -0.48859), float2(0.52321, 0.68986),
    float2(-0.83102, -0.46898), float2(0.40863, -0.70168), float2(0.86701, 0.25619),
    float2(-0.41011, -0.17372), float2(0.31610, -0.83967), float2(-0.45095, -0.65139),
    float2(0.99001, -0.07636), float2(0.82062, -0.10093), float2(0.18650, -0.45855),
    float2(-0.08859, 0.94069), float2(-0.24806, 0.90226), float2(0.20957, -0.08012),
    float2(0.77075, 0.14157), float2(0.54126, 0.79431), float2(-0.00838, -0.43268),
    float2(-0.07973, 0.82778), float2(0.77335, -0.40287), float2(-0.63075, -0.71980),
    float2(-0.10124, 0.04532), float2(-0.48695, 0.26625), float2(-0.21848, 0.87797),
    float2(-0.70212, -0.27866), float2(-0.07508, -0.63737), float2(-0.47226, -0.67915),
    float2(0.53040, -0.55947), float2(0.56608, 0.51452)
};

#define TILE_IslandCull 8
groupshared uint gMinZIslandCull, gMaxZIslandCull, gCountIslandCull;
groupshared uint gListIslandCull[128];
[numthreads(TILE_IslandCull, TILE_IslandCull, 1)]
void MainIslandCull(uint3 gid : SV_GroupID, uint3 tid : SV_GroupThreadID, uint gi : SV_GroupIndex) {
    if (gi == 0) { gMinZIslandCull = 0x7F7FFFFF; gMaxZIslandCull = 0; gCountIslandCull = 0; }
    GroupMemoryBarrierWithGroupSync();
    uint2 px = gid.xy * TILE_IslandCull + tid.xy;
    float z = gDepth.Load(int3(px, 0));
    InterlockedMin(gMinZIslandCull, asuint(z));
    InterlockedMax(gMaxZIslandCull, asuint(z));
    GroupMemoryBarrierWithGroupSync();
    float zmin = asfloat(gMinZIslandCull), zmax = asfloat(gMaxZIslandCull);
    for (uint i = gi; i < gLightCount; i += TILE_IslandCull * TILE_IslandCull) {
        Light l = gLights[i];
        float dz = l.viewPos.z;
        if (dz + l.radius < zmin || dz - l.radius > zmax) continue;
        uint slot;
        InterlockedAdd(gCountIslandCull, 1, slot);
        if (slot < 128) gListIslandCull[slot] = i;
    }
    GroupMemoryBarrierWithGroupSync();
    if (gi == 0) {
        uint tileIdx = gid.y * gTilesX + gid.x;
        gTileCounts[tileIdx] = min(gCountIslandCull, 128u);
    }
    for (uint j = gi; j < min(gCountIslandCull, 128u); j += TILE_IslandCull * TILE_IslandCull)
        gTileLights[(gid.y * gTilesX + gid.x) * 128 + j] = gListIslandCull[j];
}

