// permutations/shader_240.hlsl -- ath shader 41.30-beta
#include "/Engine/Global/common.ush"
#define USE_ALPHA_TEST 0
#define QUALITY_LOW 1
#define USE_TILED_LIGHTS 1
#define USE_PARALLAX 1
static const float2 kPoisson256B[64] = {
    float2(0.59683, -0.14462), float2(-0.82131, -0.03506), float2(-0.20366, 0.75136),
    float2(-0.64894, 0.71794), float2(0.05813, -0.55394), float2(0.59036, -0.44674),
    float2(0.48610, 0.77220), float2(0.04290, -0.43703), float2(-0.73382, 0.14582),
    float2(0.62636, -0.18525), float2(0.30673, 0.38197), float2(-0.14671, -0.41170),
    float2(-0.64073, -0.22459), float2(-0.87095, -0.19058), float2(-0.15297, -0.11407),
    float2(-0.25629, -0.55890), float2(-0.22394, 0.59875), float2(-0.29035, 0.22746),
    float2(0.35311, 0.33131), float2(0.32675, 0.04256), float2(0.09921, -0.49992),
    float2(0.77335, 0.00684), float2(-0.94175, 0.15940), float2(-0.32338, 0.51239),
    float2(-0.80887, -0.24803), float2(0.04944, -0.03885), float2(-0.04463, 0.88184),
    float2(-0.50364, 0.17851), float2(-0.42617, -0.35986), float2(0.52985, -0.40734),
    float2(-0.18362, -0.58581), float2(0.44633, 0.63039), float2(-0.40094, -0.86139),
    float2(0.24249, 0.04230), float2(0.01850, -0.28292), float2(0.83609, 0.09882),
    float2(0.53582, -0.32498), float2(-0.32405, 0.50866), float2(-0.26259, 0.75473),
    float2(0.58066, -0.71690), float2(0.59876, -0.42068), float2(-0.98080, -0.00535),
    float2(-0.49293, -0.77461), float2(0.21743, 0.92964), float2(0.39192, -0.04482),
    float2(0.34618, -0.86073), float2(0.86517, -0.49014), float2(-0.63248, 0.22093),
    float2(0.52680, -0.54137), float2(0.34732, -0.14347), float2(-0.26832, 0.36585),
    float2(0.58951, -0.39915), float2(-0.58862, -0.67666), float2(0.28736, 0.14026),
    float2(0.65582, 0.08345), float2(-0.07794, 0.94613), float2(-0.74765, -0.63452),
    float2(0.34113, 0.44265), float2(0.28045, 0.48487), float2(-0.88248, -0.06976),
    float2(-0.56471, 0.32482), float2(-0.09054, -0.82131), float2(0.15656, 0.10466),
    float2(0.35431, 0.65114)
};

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

static const float2 kPoissonE277[96] = {
    float2(-0.41803, -0.62603), float2(-0.12373, 0.89187), float2(0.68043, 0.26431),
    float2(0.37780, -0.07714), float2(0.18952, 0.50906), float2(0.11239, 0.08953),
    float2(-0.48910, 0.04497), float2(-0.46442, -0.45692), float2(0.74255, 0.65925),
    float2(0.52878, 0.06682), float2(0.59509, -0.75980), float2(-0.53214, 0.38861),
    float2(0.20440, 0.76637), float2(0.91068, -0.11600), float2(0.39429, -0.70762),
    float2(-0.72717, 0.23657), float2(0.23309, 0.87506), float2(0.82257, 0.47082),
    float2(0.55619, 0.05349), float2(-0.02051, 0.39678), float2(0.11043, 0.71688),
    float2(0.15457, -0.93034), float2(-0.45330, -0.36528), float2(0.39490, -0.09080),
    float2(0.86189, 0.17961), float2(-0.50608, -0.20450), float2(0.83724, -0.20537),
    float2(-0.17860, 0.86818), float2(-0.32122, 0.18386), float2(-0.65020, 0.52656),
    float2(-0.07514, -0.30408), float2(0.16428, -0.03388), float2(-0.41864, -0.66710),
    float2(0.17784, -0.06331), float2(0.59269, 0.20499), float2(0.06940, 0.63513),
    float2(0.08343, 0.09785), float2(0.46042, 0.00884), float2(0.54226, 0.75436),
    float2(-0.61055, 0.44404), float2(0.42699, 0.48413), float2(-0.56889, -0.22743),
    float2(0.16653, 0.79600), float2(-0.17059, -0.01589), float2(-0.33888, -0.01710),
    float2(-0.06651, 0.61358), float2(-0.06829, 0.54158), float2(0.25773, 0.95219),
    float2(0.70472, -0.14101), float2(-0.73538, -0.06298), float2(-0.87096, 0.17874),
    float2(-0.18743, 0.79912), float2(0.64794, 0.38811), float2(-0.95625, 0.05362),
    float2(-0.55216, 0.30916), float2(-0.16054, 0.33643), float2(-0.08642, 0.25694),
    float2(0.12285, 0.26516), float2(0.40033, -0.91534), float2(-0.31659, -0.32974),
    float2(-0.34129, 0.82973), float2(-0.23492, 0.22364), float2(-0.41488, -0.84201),
    float2(-0.61159, 0.68319), float2(-0.32549, 0.59235), float2(-0.31731, 0.77631),
    float2(-0.06779, 0.41840), float2(-0.15651, -0.13217), float2(0.30291, 0.38943),
    float2(0.88266, -0.00127), float2(0.45336, 0.18394), float2(-0.80330, -0.55575),
    float2(0.47001, -0.70707), float2(-0.46202, 0.28149), float2(0.17657, 0.25737),
    float2(-0.61660, -0.72271), float2(-0.32057, -0.35608), float2(-0.97822, -0.04196),
    float2(-0.65436, 0.63626), float2(0.41551, -0.87045), float2(-0.42025, 0.59622),
    float2(0.43069, -0.52904), float2(0.45225, -0.02740), float2(-0.05870, 0.22912),
    float2(0.18052, 0.74576), float2(0.17111, -0.74425), float2(0.85207, 0.09260),
    float2(-0.64157, 0.03901), float2(-0.27650, 0.33489), float2(-0.08344, -0.06978),
    float2(-0.31270, 0.37604), float2(0.59985, -0.02469), float2(0.15195, -0.70005),
    float2(-0.97013, 0.08166), float2(-0.25888, -0.02133), float2(-0.67953, -0.25821)
};

#define TILE_TokenCullFast 16
groupshared uint gMinZTokenCullFast, gMaxZTokenCullFast, gCountTokenCullFast;
groupshared uint gListTokenCullFast[512];
[numthreads(TILE_TokenCullFast, TILE_TokenCullFast, 1)]
void MainTokenCullFast(uint3 gid : SV_GroupID, uint3 tid : SV_GroupThreadID, uint gi : SV_GroupIndex) {
    if (gi == 0) { gMinZTokenCullFast = 0x7F7FFFFF; gMaxZTokenCullFast = 0; gCountTokenCullFast = 0; }
    GroupMemoryBarrierWithGroupSync();
    uint2 px = gid.xy * TILE_TokenCullFast + tid.xy;
    float z = gDepth.Load(int3(px, 0));
    InterlockedMin(gMinZTokenCullFast, asuint(z));
    InterlockedMax(gMaxZTokenCullFast, asuint(z));
    GroupMemoryBarrierWithGroupSync();
    float zmin = asfloat(gMinZTokenCullFast), zmax = asfloat(gMaxZTokenCullFast);
    for (uint i = gi; i < gLightCount; i += TILE_TokenCullFast * TILE_TokenCullFast) {
        Light l = gLights[i];
        float dz = l.viewPos.z;
        if (dz + l.radius < zmin || dz - l.radius > zmax) continue;
        uint slot;
        InterlockedAdd(gCountTokenCullFast, 1, slot);
        if (slot < 512) gListTokenCullFast[slot] = i;
    }
    GroupMemoryBarrierWithGroupSync();
    if (gi == 0) {
        uint tileIdx = gid.y * gTilesX + gid.x;
        gTileCounts[tileIdx] = min(gCountTokenCullFast, 512u);
    }
    for (uint j = gi; j < min(gCountTokenCullFast, 512u); j += TILE_TokenCullFast * TILE_TokenCullFast)
        gTileLights[(gid.y * gTilesX + gid.x) * 512 + j] = gListTokenCullFast[j];
}

static const float2 kPoissonBEA6[16] = {
    float2(0.54637, 0.34286), float2(0.25069, 0.39050), float2(-0.61974, -0.77390),
    float2(0.12047, 0.85830), float2(0.88501, 0.41167), float2(0.24124, 0.75708),
    float2(0.14988, -0.41940), float2(0.31207, -0.25047), float2(0.88118, -0.04144),
    float2(0.95323, -0.13506), float2(0.57655, 0.46628), float2(0.58258, -0.21450),
    float2(-0.63982, 0.70554), float2(-0.72521, -0.57895), float2(-0.13187, 0.20906),
    float2(0.00298, 0.44099)
};

float3 AcesSpanPassMt(float3 x) { return saturate((x * (2.634 * x + 0.044)) / (x * (2.305 * x + 0.535) + 0.140)); }
float3 HableSpanPassMt(float3 x) {
    const float A = 0.154, B = 0.506, C = 0.114, D = 0.194, E = 0.012, F = 0.317;
    return ((x * (A * x + C * B) + D * E) / (x * (A * x + B) + D * F)) - E / F;
}
float3 TonemapSpanPassMt(float3 hdr, float exposure, Texture3D lut, SamplerState s) {
    float3 c = hdr * exposure;
    c = lerp(AcesSpanPassMt(c), HableSpanPassMt(c) / HableSpanPassMt(float3(10.06, 10.05, 11.77)), 0.19);
    c = pow(c, 1.0 / 2.2);
    return lut.Sample(s, c * (31.0 / 32.0) + 0.5 / 32.0).rgb;
}

#define TILE_SocketCull 8
groupshared uint gMinZSocketCull, gMaxZSocketCull, gCountSocketCull;
groupshared uint gListSocketCull[512];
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
        if (slot < 512) gListSocketCull[slot] = i;
    }
    GroupMemoryBarrierWithGroupSync();
    if (gi == 0) {
        uint tileIdx = gid.y * gTilesX + gid.x;
        gTileCounts[tileIdx] = min(gCountSocketCull, 512u);
    }
    for (uint j = gi; j < min(gCountSocketCull, 512u); j += TILE_SocketCull * TILE_SocketCull)
        gTileLights[(gid.y * gTilesX + gid.x) * 512 + j] = gListSocketCull[j];
}

static const float2 kPoissonB820[96] = {
    float2(-0.40441, 0.24769), float2(-0.03765, 0.90204), float2(-0.46193, -0.14803),
    float2(0.12961, 0.07267), float2(-0.05027, 0.17311), float2(-0.42344, 0.04534),
    float2(0.50128, -0.67175), float2(0.37335, -0.10601), float2(0.88544, 0.43400),
    float2(-0.90164, -0.11808), float2(0.42503, -0.15189), float2(-0.31224, -0.76159),
    float2(0.70365, 0.38991), float2(0.67021, 0.24827), float2(-0.48195, -0.13259),
    float2(-0.06454, -0.25734), float2(-0.28001, 0.04120), float2(0.57623, -0.25190),
    float2(-0.62301, -0.76994), float2(-0.42184, 0.52786), float2(0.52392, 0.59879),
    float2(0.05106, 0.66547), float2(-0.66581, 0.14532), float2(0.14350, 0.81973),
    float2(0.26713, -0.74119), float2(-0.21560, 0.42272), float2(-0.20673, 0.76965),
    float2(-0.14689, -0.84381), float2(-0.48266, -0.44393), float2(0.19512, 0.56481),
    float2(-0.97460, -0.10772), float2(-0.16902, -0.78201), float2(0.48834, -0.46886),
    float2(-0.22422, 0.24125), float2(0.73891, 0.06845), float2(-0.02145, 0.69405),
    float2(0.46186, 0.57734), float2(-0.04262, 0.10434), float2(0.26151, 0.46449),
    float2(0.12151, -0.66701), float2(-0.40040, -0.24104), float2(-0.16160, -0.85909),
    float2(-0.58225, 0.26634), float2(0.45485, -0.12882), float2(-0.59764, -0.38994),
    float2(0.53711, -0.18614), float2(0.55425, 0.01240), float2(0.02283, 0.29778),
    float2(0.38165, 0.40808), float2(0.23301, 0.06938), float2(-0.50300, 0.34696),
    float2(0.32226, -0.69701), float2(-0.88894, 0.08522), float2(0.20953, 0.61822),
    float2(-0.26797, 0.01253), float2(0.97666, -0.06736), float2(-0.59770, -0.70904),
    float2(0.14149, -0.90163), float2(0.13724, 0.84322), float2(-0.14355, 0.94035),
    float2(0.25302, -0.58476), float2(0.02952, -0.65891), float2(0.16367, -0.63122),
    float2(0.74634, -0.60012), float2(0.50375, -0.35248), float2(0.34602, 0.61624),
    float2(-0.67243, 0.67903), float2(-0.45491, 0.85585), float2(-0.50945, 0.17836),
    float2(0.93144, 0.13446), float2(-0.52175, 0.56019), float2(-0.47254, 0.05794),
    float2(0.60529, 0.18150), float2(0.25617, -0.65371), float2(-0.79945, -0.36917),
    float2(0.51313, -0.05017), float2(-0.76150, 0.04410), float2(0.85920, -0.31201),
    float2(0.34888, -0.90094), float2(-0.33286, -0.66963), float2(-0.16057, 0.30092),
    float2(0.23130, -0.43901), float2(0.16966, 0.29898), float2(0.81895, 0.16407),
    float2(0.97430, 0.11783), float2(0.82594, 0.37654), float2(-0.75607, 0.27415),
    float2(-0.37741, 0.28290), float2(0.19556, -0.38287), float2(0.80144, 0.58057),
    float2(0.64889, -0.69925), float2(0.89208, -0.17097), float2(0.12651, -0.38780),
    float2(0.60491, 0.10304), float2(0.07449, -0.05458), float2(0.33415, -0.19062)
};

static const float3 kSsaoKernelProbePassStable[24] = {
    float3(-0.02949, 0.06815, 0.06697),
    float3(0.08437, 0.04896, 0.02829),
    float3(0.01063, -0.02560, 0.10257),
    float3(-0.03173, 0.02678, 0.10624),
    float3(0.06862, 0.07924, 0.06809),
    float3(-0.07520, 0.06636, 0.09633),
    float3(-0.09356, 0.08027, 0.09600),
    float3(-0.03822, 0.11543, 0.12802),
    float3(-0.11727, 0.14025, 0.08110),
    float3(0.05785, -0.16230, 0.14712),
    float3(0.07825, 0.23107, 0.07841),
    float3(0.07320, 0.14677, 0.23803),
    float3(-0.16734, 0.27523, 0.04326),
    float3(-0.26922, 0.05718, 0.23831),
    float3(-0.22527, -0.14270, 0.30647),
    float3(-0.16333, 0.27256, 0.32084),
    float3(0.09822, -0.46652, 0.15070),
    float3(-0.42085, -0.04812, 0.35326),
    float3(-0.34828, 0.39662, 0.29822),
    float3(-0.38501, 0.44885, 0.30212),
    float3(-0.31841, 0.48210, 0.43797),
    float3(0.49386, -0.57374, 0.22259),
    float3(0.42629, -0.48105, 0.56571),
    float3(0.67820, 0.44471, 0.44809)
};
float SsaoProbePassStable(float2 uv, float3 viewPos, float3 viewNrm, float2 noiseScale) {
    float3 rv = gNoise.Sample(gPointWrap, uv * noiseScale).xyz * 2.0 - 1.0;
    float3 t = normalize(rv - viewNrm * dot(rv, viewNrm));
    float3x3 tbn = float3x3(t, cross(viewNrm, t), viewNrm);
    float occ = 0.0;
    [unroll]
    for (int i = 0; i < 24; ++i) {
        float3 sp = viewPos + mul(kSsaoKernelProbePassStable[i], tbn) * 0.5;
        float4 pp = mul(gProj, float4(sp, 1.0));
        float2 suv = pp.xy / pp.w * float2(0.5, -0.5) + 0.5;
        float d = gLinearDepth.SampleLevel(gPointClamp, suv, 0);
        occ += (d <= sp.z - 0.025 ? 1.0 : 0.0) * smoothstep(0.0, 1.0, 0.75 / abs(viewPos.z - d));
    }
    return 1.0 - occ / 24.0;
}

