// permutations/shader_102.hlsl -- ath shader 41.30-beta
#include "/Engine/Global/common.ush"
#define USE_PARALLAX 1
#define QUALITY_LOW 1
static const float2 kPoissonD475[32] = {
    float2(-0.80424, 0.39745), float2(0.62286, -0.54353), float2(0.33129, -0.39249),
    float2(-0.31348, -0.55908), float2(0.15296, -0.27165), float2(0.59795, 0.40999),
    float2(0.55673, -0.20833), float2(-0.31485, 0.37816), float2(-0.60495, 0.38020),
    float2(0.09040, -0.17339), float2(0.78790, -0.37215), float2(0.83012, 0.33900),
    float2(-0.52095, -0.53019), float2(0.77595, -0.58367), float2(-0.23464, 0.15219),
    float2(0.41074, 0.60100), float2(0.60277, -0.41386), float2(-0.61364, 0.04751),
    float2(0.72934, -0.04255), float2(-0.16150, 0.05771), float2(0.50636, -0.09630),
    float2(-0.70409, -0.52074), float2(0.37995, -0.53325), float2(0.32457, 0.83169),
    float2(-0.53744, -0.42740), float2(0.17511, 0.48848), float2(0.37678, -0.49000),
    float2(-0.15164, 0.29481), float2(-0.67518, 0.65899), float2(-0.58849, 0.62947),
    float2(0.49344, 0.15276), float2(0.60628, 0.05825)
};

struct VsOutProbePass { float4 pos : SV_Position; float2 uv : TEXCOORD0; };
VsOutProbePass FullscreenProbePass(uint id : SV_VertexID) {
    VsOutProbePass o;
    o.uv = float2((id << 1) & 2, id & 2);
    o.pos = float4(o.uv * float2(2, -2) + float2(-1, 1), 0, 1);
    return o;
}

float3 AcesTilePassShared(float3 x) { return saturate((x * (2.629 * x + 0.013)) / (x * (2.324 * x + 0.532) + 0.130)); }
float3 HableTilePassShared(float3 x) {
    const float A = 0.128, B = 0.491, C = 0.098, D = 0.190, E = 0.015, F = 0.304;
    return ((x * (A * x + C * B) + D * E) / (x * (A * x + B) + D * F)) - E / F;
}
float3 TonemapTilePassShared(float3 hdr, float exposure, Texture3D lut, SamplerState s) {
    float3 c = hdr * exposure;
    c = lerp(AcesTilePassShared(c), HableTilePassShared(c) / HableTilePassShared(float3(11.30, 10.08, 10.89)), 0.35);
    c = pow(c, 1.0 / 2.2);
    return lut.Sample(s, c * (31.0 / 32.0) + 0.5 / 32.0).rgb;
}

struct HandlePassLinearOut {
    float4 Albedo   : SV_Target0;
    float4 Normal   : SV_Target1;
    float4 Material : SV_Target2;
    float2 Velocity : SV_Target3;
};
float2 OctWrapHandlePassLinear(float2 v) { return (1.0 - abs(v.yx)) * float2(v.x >= 0 ? 1 : -1, v.y >= 0 ? 1 : -1); }
float2 OctEncodeHandlePassLinear(float3 n) {
    n /= (abs(n.x) + abs(n.y) + abs(n.z));
    n.xy = n.z >= 0 ? n.xy : OctWrapHandlePassLinear(n.xy);
    return n.xy * 0.5 + 0.5;
}
HandlePassLinearOut MainHandlePassLinear(float4 pos : SV_Position, float3 nrm : NORMAL, float2 uv : TEXCOORD0, float4 curClip : TEXCOORD1, float4 prevClip : TEXCOORD2) {
    HandlePassLinearOut o;
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(4.0, 4.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 1.0, albedo.a);
    o.Normal = float4(OctEncodeHandlePassLinear(n), saturate(gRoughnessScale * 1.1), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.0, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
    return o;
}

#define TILE_SlotCullEx 16
groupshared uint gMinZSlotCullEx, gMaxZSlotCullEx, gCountSlotCullEx;
groupshared uint gListSlotCullEx[512];
[numthreads(TILE_SlotCullEx, TILE_SlotCullEx, 1)]
void MainSlotCullEx(uint3 gid : SV_GroupID, uint3 tid : SV_GroupThreadID, uint gi : SV_GroupIndex) {
    if (gi == 0) { gMinZSlotCullEx = 0x7F7FFFFF; gMaxZSlotCullEx = 0; gCountSlotCullEx = 0; }
    GroupMemoryBarrierWithGroupSync();
    uint2 px = gid.xy * TILE_SlotCullEx + tid.xy;
    float z = gDepth.Load(int3(px, 0));
    InterlockedMin(gMinZSlotCullEx, asuint(z));
    InterlockedMax(gMaxZSlotCullEx, asuint(z));
    GroupMemoryBarrierWithGroupSync();
    float zmin = asfloat(gMinZSlotCullEx), zmax = asfloat(gMaxZSlotCullEx);
    for (uint i = gi; i < gLightCount; i += TILE_SlotCullEx * TILE_SlotCullEx) {
        Light l = gLights[i];
        float dz = l.viewPos.z;
        if (dz + l.radius < zmin || dz - l.radius > zmax) continue;
        uint slot;
        InterlockedAdd(gCountSlotCullEx, 1, slot);
        if (slot < 512) gListSlotCullEx[slot] = i;
    }
    GroupMemoryBarrierWithGroupSync();
    if (gi == 0) {
        uint tileIdx = gid.y * gTilesX + gid.x;
        gTileCounts[tileIdx] = min(gCountSlotCullEx, 512u);
    }
    for (uint j = gi; j < min(gCountSlotCullEx, 512u); j += TILE_SlotCullEx * TILE_SlotCullEx)
        gTileLights[(gid.y * gTilesX + gid.x) * 512 + j] = gListSlotCullEx[j];
}

static const float2 kPoissonFBBA[128] = {
    float2(0.58444, 0.77828), float2(0.91090, 0.08403), float2(0.95070, 0.09972),
    float2(0.09790, 0.68113), float2(-0.36451, 0.86284), float2(0.75950, 0.08298),
    float2(-0.49948, -0.21918), float2(0.67171, 0.50616), float2(0.92268, 0.17864),
    float2(0.71405, 0.54201), float2(0.71806, -0.13473), float2(-0.10839, 0.46008),
    float2(-0.06108, -0.63186), float2(-0.72386, -0.03229), float2(0.61473, -0.44797),
    float2(0.45541, 0.16392), float2(-0.03035, 0.16084), float2(-0.85909, -0.43370),
    float2(0.47627, 0.24103), float2(0.59681, -0.54107), float2(-0.42390, 0.27167),
    float2(0.84047, 0.39928), float2(-0.02013, -0.12585), float2(0.65882, 0.55067),
    float2(-0.07218, 0.63401), float2(0.38434, 0.17099), float2(-0.58239, -0.06653),
    float2(0.68978, -0.09564), float2(-0.59471, -0.18039), float2(-0.51680, 0.38315),
    float2(0.05847, -0.22842), float2(0.32230, -0.17265), float2(0.09891, 0.08405),
    float2(0.44983, -0.32352), float2(0.30044, -0.69346), float2(-0.00133, 0.41862),
    float2(-0.78572, -0.09189), float2(-0.12119, 0.77581), float2(-0.26381, -0.88506),
    float2(0.00849, 0.01052), float2(-0.44841, 0.49793), float2(0.18066, 0.44327),
    float2(-0.32476, -0.03549), float2(-0.06496, 0.26071), float2(-0.63963, 0.05653),
    float2(-0.44395, -0.03999), float2(0.61049, -0.24696), float2(-0.68322, 0.07360),
    float2(0.65720, 0.67450), float2(0.32503, 0.22634), float2(-0.35787, -0.65537),
    float2(-0.15253, -0.07255), float2(-0.92129, 0.18039), float2(-0.77967, -0.59980),
    float2(0.29085, 0.79835), float2(-0.23824, -0.51143), float2(-0.22811, -0.86775),
    float2(-0.97255, 0.07080), float2(0.18071, -0.63396), float2(-0.20291, 0.23555),
    float2(-0.36166, 0.25562), float2(0.08986, -0.89001), float2(0.10301, 0.77564),
    float2(0.02019, -0.86620), float2(-0.28418, 0.12394), float2(0.29563, 0.67224),
    float2(-0.05403, 0.21576), float2(0.51501, 0.80021), float2(-0.06459, -0.58546),
    float2(0.27911, 0.65278), float2(-0.18196, -0.67465), float2(-0.59614, -0.05520),
    float2(-0.61701, 0.42980), float2(0.62968, -0.32637), float2(0.23749, -0.01078),
    float2(0.61703, -0.51331), float2(0.95480, 0.18251), float2(0.05959, -0.14738),
    float2(-0.35423, 0.82522), float2(-0.32296, 0.09365), float2(0.42354, -0.24623),
    float2(0.13810, -0.74524), float2(-0.09485, -0.61933), float2(0.84408, 0.39542),
    float2(0.56427, -0.18990), float2(-0.32352, -0.18771), float2(-0.34521, 0.28942),
    float2(0.18771, 0.30044), float2(-0.54812, -0.70226), float2(0.28187, 0.11209),
    float2(-0.73579, 0.32090), float2(0.66008, 0.05894), float2(-0.73060, 0.17894),
    float2(0.26406, 0.81183), float2(0.22444, -0.83219), float2(-0.56711, -0.62556),
    float2(-0.35745, 0.51080), float2(-0.05866, 0.27941), float2(-0.78289, -0.16624),
    float2(-0.53934, 0.36464), float2(-0.70882, -0.11834), float2(-0.83125, 0.27704),
    float2(-0.69394, -0.60422), float2(0.64599, 0.68290), float2(-0.12718, 0.25201),
    float2(-0.39073, 0.83690), float2(-0.98666, -0.13125), float2(0.05116, 0.32493),
    float2(0.33570, -0.08562), float2(-0.80681, 0.45300), float2(-0.91893, 0.05675),
    float2(0.35785, -0.71092), float2(0.29987, -0.66928), float2(-0.12754, 0.19329),
    float2(0.56556, -0.14445), float2(0.32074, 0.71355), float2(0.28367, -0.04097),
    float2(0.49758, 0.46243), float2(0.11751, 0.66115), float2(-0.69126, 0.00997),
    float2(0.33051, 0.23701), float2(-0.10795, 0.56183), float2(-0.94513, -0.08328),
    float2(0.45904, -0.82610), float2(-0.24323, -0.34718), float2(0.41828, 0.67085),
    float2(0.46135, -0.26448), float2(-0.23771, 0.84244)
};

static const float2 kPoisson8963[32] = {
    float2(0.36728, 0.75553), float2(-0.54827, -0.71280), float2(0.92079, 0.13395),
    float2(0.48475, 0.33284), float2(0.61603, 0.53582), float2(-0.28229, 0.34841),
    float2(-0.09155, 0.03172), float2(0.69602, 0.19151), float2(0.61273, 0.56042),
    float2(0.29431, -0.37772), float2(0.80773, -0.04037), float2(-0.75207, -0.15642),
    float2(0.91310, -0.29605), float2(-0.31503, -0.89207), float2(-0.48300, -0.53448),
    float2(0.74656, 0.53745), float2(0.64617, 0.14092), float2(0.94523, 0.01069),
    float2(0.39775, 0.55363), float2(0.79600, 0.35297), float2(0.45060, -0.86419),
    float2(-0.13375, 0.85145), float2(0.33411, -0.13920), float2(-0.80928, -0.22039),
    float2(-0.15120, 0.48296), float2(0.18966, -0.00572), float2(-0.23617, -0.53330),
    float2(-0.20271, 0.04263), float2(-0.89814, -0.06656), float2(-0.73998, -0.39032),
    float2(0.07246, -0.65157), float2(0.71260, -0.16781)
};

static const float2 kPoisson3340[16] = {
    float2(0.56357, -0.61993), float2(-0.19567, -0.69230), float2(0.81375, -0.20470),
    float2(0.33393, -0.01468), float2(-0.69497, -0.53125), float2(0.29816, -0.17191),
    float2(-0.27164, -0.79171), float2(-0.56341, 0.27925), float2(-0.51451, 0.81356),
    float2(-0.18661, -0.47036), float2(-0.00520, -0.96354), float2(0.98285, 0.11263),
    float2(-0.60755, 0.02618), float2(-0.18683, -0.65875), float2(-0.61701, -0.63299),
    float2(0.69520, 0.66892)
};

static const float2 kPoissonFD24[48] = {
    float2(-0.23645, 0.66069), float2(0.16906, 0.57343), float2(-0.25976, -0.58420),
    float2(0.61076, -0.74126), float2(0.12458, 0.74001), float2(-0.79798, -0.16917),
    float2(-0.57132, 0.45837), float2(-0.31442, 0.66076), float2(0.26170, -0.43447),
    float2(-0.47211, 0.26423), float2(-0.61165, 0.64158), float2(0.08032, 0.51979),
    float2(0.33957, 0.61564), float2(0.57778, 0.67312), float2(0.94392, -0.25742),
    float2(-0.64948, 0.47775), float2(0.87196, 0.15904), float2(-0.59013, 0.19470),
    float2(0.01168, -0.83110), float2(-0.43492, -0.43888), float2(-0.16162, 0.78634),
    float2(0.71029, -0.22599), float2(0.39508, 0.33541), float2(-0.57780, 0.37135),
    float2(0.16747, -0.72108), float2(-0.95388, 0.17204), float2(0.35588, 0.35387),
    float2(0.69994, 0.25550), float2(0.27250, 0.28244), float2(-0.61505, -0.09619),
    float2(-0.32086, 0.47178), float2(0.47628, -0.01426), float2(-0.82043, -0.44014),
    float2(-0.90618, -0.06311), float2(0.12176, 0.97238), float2(0.30656, -0.46478),
    float2(0.65921, 0.08708), float2(-0.18267, 0.80505), float2(0.23300, -0.42407),
    float2(-0.44533, 0.57454), float2(-0.09980, 0.13302), float2(0.12712, -0.00687),
    float2(-0.67377, -0.55669), float2(-0.52768, 0.72487), float2(0.29647, 0.27882),
    float2(0.72607, 0.39826), float2(0.01945, -0.76492), float2(-0.09829, 0.90895)
};

