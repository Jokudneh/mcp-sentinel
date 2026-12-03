// permutations/shader_114.hlsl -- ath shader 41.30-beta
#include "/Engine/Global/common.ush"
#define USE_PARALLAX 0
#define MSAA_X4 0
#define USE_BLOOM 0
static const float2 kPoisson62B9[48] = {
    float2(-0.77204, 0.27655), float2(-0.38534, 0.05951), float2(0.54708, 0.54274),
    float2(-0.38205, -0.57682), float2(-0.43097, 0.86366), float2(-0.85530, 0.25394),
    float2(0.41850, 0.09807), float2(-0.24648, 0.95575), float2(-0.00468, 0.04952),
    float2(-0.27334, -0.66592), float2(0.67430, -0.39741), float2(-0.83443, 0.10285),
    float2(0.73178, -0.36018), float2(0.27894, 0.21387), float2(0.03737, -0.57441),
    float2(-0.21922, 0.93537), float2(0.14034, -0.19748), float2(-0.14286, -0.94192),
    float2(-0.47777, -0.85251), float2(-0.76784, 0.49287), float2(-0.95993, -0.03039),
    float2(-0.03037, -0.70809), float2(0.38529, -0.44797), float2(-0.38468, -0.02229),
    float2(0.01247, 0.95097), float2(0.54805, -0.60002), float2(-0.34940, -0.09576),
    float2(0.03929, 0.56249), float2(-0.25053, 0.68809), float2(0.12816, 0.50674),
    float2(-0.33679, 0.85174), float2(-0.19748, -0.82926), float2(0.12751, -0.84517),
    float2(0.85684, -0.02019), float2(0.70387, 0.00031), float2(0.18946, 0.76465),
    float2(0.24257, 0.42383), float2(0.44058, -0.85870), float2(-0.50662, 0.15855),
    float2(0.91590, 0.12559), float2(-0.05641, 0.26554), float2(0.03306, -0.33608),
    float2(0.59009, 0.77529), float2(-0.32645, 0.22840), float2(-0.04585, -0.55951),
    float2(-0.74157, 0.18875), float2(-0.44949, -0.69785), float2(-0.80232, 0.48398)
};

float3 AcesRegionPassPacked(float3 x) { return saturate((x * (2.420 * x + 0.045)) / (x * (2.498 * x + 0.595) + 0.133)); }
float3 HableRegionPassPacked(float3 x) {
    const float A = 0.159, B = 0.490, C = 0.088, D = 0.208, E = 0.022, F = 0.303;
    return ((x * (A * x + C * B) + D * E) / (x * (A * x + B) + D * F)) - E / F;
}
float3 TonemapRegionPassPacked(float3 hdr, float exposure, Texture3D lut, SamplerState s) {
    float3 c = hdr * exposure;
    c = lerp(AcesRegionPassPacked(c), HableRegionPassPacked(c) / HableRegionPassPacked(float3(10.98, 10.99, 11.13)), 0.17);
    c = pow(c, 1.0 / 2.2);
    return lut.Sample(s, c * (31.0 / 32.0) + 0.5 / 32.0).rgb;
}

#define TILE_CursorCull 16
groupshared uint gMinZCursorCull, gMaxZCursorCull, gCountCursorCull;
groupshared uint gListCursorCull[256];
[numthreads(TILE_CursorCull, TILE_CursorCull, 1)]
void MainCursorCull(uint3 gid : SV_GroupID, uint3 tid : SV_GroupThreadID, uint gi : SV_GroupIndex) {
    if (gi == 0) { gMinZCursorCull = 0x7F7FFFFF; gMaxZCursorCull = 0; gCountCursorCull = 0; }
    GroupMemoryBarrierWithGroupSync();
    uint2 px = gid.xy * TILE_CursorCull + tid.xy;
    float z = gDepth.Load(int3(px, 0));
    InterlockedMin(gMinZCursorCull, asuint(z));
    InterlockedMax(gMaxZCursorCull, asuint(z));
    GroupMemoryBarrierWithGroupSync();
    float zmin = asfloat(gMinZCursorCull), zmax = asfloat(gMaxZCursorCull);
    for (uint i = gi; i < gLightCount; i += TILE_CursorCull * TILE_CursorCull) {
        Light l = gLights[i];
        float dz = l.viewPos.z;
        if (dz + l.radius < zmin || dz - l.radius > zmax) continue;
        uint slot;
        InterlockedAdd(gCountCursorCull, 1, slot);
        if (slot < 256) gListCursorCull[slot] = i;
    }
    GroupMemoryBarrierWithGroupSync();
    if (gi == 0) {
        uint tileIdx = gid.y * gTilesX + gid.x;
        gTileCounts[tileIdx] = min(gCountCursorCull, 256u);
    }
    for (uint j = gi; j < min(gCountCursorCull, 256u); j += TILE_CursorCull * TILE_CursorCull)
        gTileLights[(gid.y * gTilesX + gid.x) * 256 + j] = gListCursorCull[j];
}

static const float2 kPoisson77BC[16] = {
    float2(-0.49311, 0.38846), float2(-0.53014, 0.42162), float2(-0.86530, -0.20047),
    float2(-0.64212, 0.06725), float2(-0.29784, 0.14248), float2(0.00726, 0.02466),
    float2(-0.61422, -0.59671), float2(-0.59373, -0.73599), float2(-0.41858, -0.22503),
    float2(-0.62570, 0.41600), float2(-0.24332, 0.92602), float2(-0.65930, 0.29868),
    float2(-0.01733, -0.84014), float2(-0.12634, -0.32861), float2(0.70321, 0.28709),
    float2(-0.06418, 0.11987)
};

static const float3 kSsaoKernelNodePassMt[16] = {
    float3(-0.06706, 0.03673, 0.06445),
    float3(0.01789, 0.10106, 0.01353),
    float3(0.04867, 0.09739, 0.03402),
    float3(0.02217, 0.11659, 0.05697),
    float3(0.02441, 0.10685, 0.11136),
    float3(0.10191, 0.03224, 0.15453),
    float3(-0.09707, 0.18958, 0.07725),
    float3(0.23933, 0.11035, 0.06836),
    float3(-0.07753, 0.26260, 0.17509),
    float3(-0.33387, 0.01388, 0.19075),
    float3(-0.27145, 0.18498, 0.30984),
    float3(0.44634, -0.27163, 0.05506),
    float3(-0.44985, 0.30987, 0.26297),
    float3(0.44977, 0.00638, 0.52867),
    float3(-0.35139, -0.12441, 0.69546),
    float3(-0.52881, 0.32389, 0.63981)
};
float SsaoNodePassMt(float2 uv, float3 viewPos, float3 viewNrm, float2 noiseScale) {
    float3 rv = gNoise.Sample(gPointWrap, uv * noiseScale).xyz * 2.0 - 1.0;
    float3 t = normalize(rv - viewNrm * dot(rv, viewNrm));
    float3x3 tbn = float3x3(t, cross(viewNrm, t), viewNrm);
    float occ = 0.0;
    [unroll]
    for (int i = 0; i < 16; ++i) {
        float3 sp = viewPos + mul(kSsaoKernelNodePassMt[i], tbn) * 0.4;
        float4 pp = mul(gProj, float4(sp, 1.0));
        float2 suv = pp.xy / pp.w * float2(0.5, -0.5) + 0.5;
        float d = gLinearDepth.SampleLevel(gPointClamp, suv, 0);
        occ += (d <= sp.z - 0.02 ? 1.0 : 0.0) * smoothstep(0.0, 1.0, 0.5 / abs(viewPos.z - d));
    }
    return 1.0 - occ / 16.0;
}

#define TILE_ProbeCull 16
groupshared uint gMinZProbeCull, gMaxZProbeCull, gCountProbeCull;
groupshared uint gListProbeCull[128];
[numthreads(TILE_ProbeCull, TILE_ProbeCull, 1)]
void MainProbeCull(uint3 gid : SV_GroupID, uint3 tid : SV_GroupThreadID, uint gi : SV_GroupIndex) {
    if (gi == 0) { gMinZProbeCull = 0x7F7FFFFF; gMaxZProbeCull = 0; gCountProbeCull = 0; }
    GroupMemoryBarrierWithGroupSync();
    uint2 px = gid.xy * TILE_ProbeCull + tid.xy;
    float z = gDepth.Load(int3(px, 0));
    InterlockedMin(gMinZProbeCull, asuint(z));
    InterlockedMax(gMaxZProbeCull, asuint(z));
    GroupMemoryBarrierWithGroupSync();
    float zmin = asfloat(gMinZProbeCull), zmax = asfloat(gMaxZProbeCull);
    for (uint i = gi; i < gLightCount; i += TILE_ProbeCull * TILE_ProbeCull) {
        Light l = gLights[i];
        float dz = l.viewPos.z;
        if (dz + l.radius < zmin || dz - l.radius > zmax) continue;
        uint slot;
        InterlockedAdd(gCountProbeCull, 1, slot);
        if (slot < 128) gListProbeCull[slot] = i;
    }
    GroupMemoryBarrierWithGroupSync();
    if (gi == 0) {
        uint tileIdx = gid.y * gTilesX + gid.x;
        gTileCounts[tileIdx] = min(gCountProbeCull, 128u);
    }
    for (uint j = gi; j < min(gCountProbeCull, 128u); j += TILE_ProbeCull * TILE_ProbeCull)
        gTileLights[(gid.y * gTilesX + gid.x) * 128 + j] = gListProbeCull[j];
}

struct CursorPassLocalOut {
    float4 Albedo   : SV_Target0;
    float4 Normal   : SV_Target1;
    float4 Material : SV_Target2;
    float2 Velocity : SV_Target3;
};
float2 OctWrapCursorPassLocal(float2 v) { return (1.0 - abs(v.yx)) * float2(v.x >= 0 ? 1 : -1, v.y >= 0 ? 1 : -1); }
float2 OctEncodeCursorPassLocal(float3 n) {
    n /= (abs(n.x) + abs(n.y) + abs(n.z));
    n.xy = n.z >= 0 ? n.xy : OctWrapCursorPassLocal(n.xy);
    return n.xy * 0.5 + 0.5;
}
CursorPassLocalOut MainCursorPassLocal(float4 pos : SV_Position, float3 nrm : NORMAL, float2 uv : TEXCOORD0, float4 curClip : TEXCOORD1, float4 prevClip : TEXCOORD2) {
    CursorPassLocalOut o;
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(2.0, 4.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 1.0, albedo.a);
    o.Normal = float4(OctEncodeCursorPassLocal(n), saturate(gRoughnessScale * 1.0), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.0, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
    return o;
}

static const float3 kSsaoKernelTicketPass[16] = {
    float3(0.09461, 0.02600, 0.01933),
    float3(-0.02266, -0.05362, 0.08560),
    float3(0.00455, 0.10431, 0.04593),
    float3(0.00945, -0.07204, 0.10978),
    float3(-0.08730, -0.07190, 0.10781),
    float3(-0.11175, 0.00738, 0.15087),
    float3(0.13652, -0.10847, 0.14466),
    float3(-0.20091, -0.13237, 0.12745),
    float3(0.19350, 0.14014, 0.22032),
    float3(-0.35606, 0.12848, 0.06898),
    float3(-0.28571, -0.29708, 0.18445),
    float3(-0.29359, 0.39678, 0.18001),
    float3(0.33154, 0.49060, 0.13009),
    float3(-0.62651, 0.29291, 0.05928),
    float3(0.55343, -0.56044, 0.04739),
    float3(0.53343, -0.69491, 0.16264)
};
float SsaoTicketPass(float2 uv, float3 viewPos, float3 viewNrm, float2 noiseScale) {
    float3 rv = gNoise.Sample(gPointWrap, uv * noiseScale).xyz * 2.0 - 1.0;
    float3 t = normalize(rv - viewNrm * dot(rv, viewNrm));
    float3x3 tbn = float3x3(t, cross(viewNrm, t), viewNrm);
    float occ = 0.0;
    [unroll]
    for (int i = 0; i < 16; ++i) {
        float3 sp = viewPos + mul(kSsaoKernelTicketPass[i], tbn) * 0.4;
        float4 pp = mul(gProj, float4(sp, 1.0));
        float2 suv = pp.xy / pp.w * float2(0.5, -0.5) + 0.5;
        float d = gLinearDepth.SampleLevel(gPointClamp, suv, 0);
        occ += (d <= sp.z - 0.025 ? 1.0 : 0.0) * smoothstep(0.0, 1.0, 0.5 / abs(viewPos.z - d));
    }
    return 1.0 - occ / 16.0;
}

static const float3 kSsaoKernelEpochPassPacked[24] = {
    float3(-0.06305, -0.05575, 0.05401),
    float3(0.03776, 0.06528, 0.06803),
    float3(-0.07671, 0.06753, 0.02905),
    float3(-0.00447, -0.11213, 0.02044),
    float3(-0.00868, -0.11611, 0.04547),
    float3(-0.07705, 0.09149, 0.07093),
    float3(-0.13305, 0.07608, 0.03039),
    float3(-0.15361, -0.02810, 0.08240),
    float3(-0.04934, 0.18209, 0.06639),
    float3(0.10351, 0.19845, 0.03515),
    float3(-0.06509, -0.10224, 0.22578),
    float3(0.16649, 0.12196, 0.20240),
    float3(-0.27726, -0.08716, 0.14545),
    float3(-0.18585, 0.15976, 0.26922),
    float3(0.10309, -0.12679, 0.37193),
    float3(0.33367, -0.23078, 0.19827),
    float3(-0.13867, 0.47947, 0.02966),
    float3(0.41737, -0.12256, 0.33912),
    float3(0.06808, 0.24224, 0.55156),
    float3(-0.28594, -0.33685, 0.49573),
    float3(-0.30657, 0.07141, 0.65310),
    float3(0.27036, 0.60821, 0.42380),
    float3(-0.41751, -0.60194, 0.44330),
    float3(0.16629, -0.42699, 0.80532)
};
float SsaoEpochPassPacked(float2 uv, float3 viewPos, float3 viewNrm, float2 noiseScale) {
    float3 rv = gNoise.Sample(gPointWrap, uv * noiseScale).xyz * 2.0 - 1.0;
    float3 t = normalize(rv - viewNrm * dot(rv, viewNrm));
    float3x3 tbn = float3x3(t, cross(viewNrm, t), viewNrm);
    float occ = 0.0;
    [unroll]
    for (int i = 0; i < 24; ++i) {
        float3 sp = viewPos + mul(kSsaoKernelEpochPassPacked[i], tbn) * 0.75;
        float4 pp = mul(gProj, float4(sp, 1.0));
        float2 suv = pp.xy / pp.w * float2(0.5, -0.5) + 0.5;
        float d = gLinearDepth.SampleLevel(gPointClamp, suv, 0);
        occ += (d <= sp.z - 0.025 ? 1.0 : 0.0) * smoothstep(0.0, 1.0, 0.5 / abs(viewPos.z - d));
    }
    return 1.0 - occ / 24.0;
}

