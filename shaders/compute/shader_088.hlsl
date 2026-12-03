// compute/shader_088.hlsl -- ath shader 41.30-beta
#include "/Engine/Global/common.ush"
static const float2 kPoissonDD41[48] = {
    float2(0.39067, 0.61751), float2(-0.82016, -0.50342), float2(-0.40885, -0.02932),
    float2(-0.36091, -0.86420), float2(-0.03383, 0.94994), float2(0.51557, -0.81583),
    float2(0.09379, -0.50707), float2(-0.49333, -0.37115), float2(-0.23725, -0.28854),
    float2(0.00714, 0.07343), float2(0.89168, -0.29354), float2(0.63796, 0.59313),
    float2(-0.47825, -0.70051), float2(-0.00741, 0.77784), float2(0.08789, -0.06530),
    float2(0.19241, -0.15726), float2(0.06361, -0.00721), float2(-0.55419, 0.60426),
    float2(-0.33004, -0.31173), float2(0.31715, -0.33389), float2(0.83400, -0.55009),
    float2(-0.97618, -0.01463), float2(-0.47977, 0.81917), float2(0.92467, -0.02786),
    float2(0.10926, -0.00109), float2(-0.76603, -0.09962), float2(0.20110, -0.90983),
    float2(0.77129, -0.08338), float2(-0.55555, 0.32564), float2(0.48226, 0.43508),
    float2(-0.44268, -0.52721), float2(-0.27640, -0.30771), float2(0.47471, 0.74453),
    float2(0.75061, 0.09456), float2(-0.48581, -0.61515), float2(0.27369, 0.33304),
    float2(-0.36565, -0.64893), float2(0.17143, -0.52986), float2(0.96301, 0.26002),
    float2(-0.15347, -0.34502), float2(-0.67624, 0.50574), float2(0.68130, 0.33287),
    float2(-0.18489, -0.93896), float2(0.26994, 0.81090), float2(-0.71361, -0.28894),
    float2(0.20207, 0.00493), float2(-0.74333, -0.28669), float2(-0.47337, 0.45616)
};

static const float2 kPoisson967C[16] = {
    float2(-0.60600, 0.11438), float2(-0.76145, 0.58266), float2(-0.17693, 0.87826),
    float2(-0.85599, 0.02202), float2(0.14954, -0.01139), float2(0.11832, -0.03873),
    float2(0.34946, 0.50198), float2(-0.95398, 0.12732), float2(-0.29322, 0.32862),
    float2(-0.42987, 0.75309), float2(-0.62664, 0.42960), float2(-0.02603, -0.84079),
    float2(0.16843, -0.54367), float2(-0.39307, -0.08244), float2(0.32634, -0.05003),
    float2(-0.12071, 0.91145)
};

static const float3 kSsaoKernelBatchPassPacked[16] = {
    float3(-0.06651, -0.03745, 0.06460),
    float3(-0.02189, 0.02528, 0.09796),
    float3(-0.09876, 0.03842, 0.04220),
    float3(-0.11700, -0.04336, 0.04197),
    float3(0.09863, -0.06612, 0.10156),
    float3(0.10144, -0.10750, 0.11599),
    float3(0.20896, -0.06370, 0.06008),
    float3(0.26139, 0.06874, 0.03284),
    float3(0.07491, 0.31089, 0.05798),
    float3(0.35106, -0.14477, 0.06199),
    float3(-0.27867, -0.21052, 0.28624),
    float3(0.08483, 0.24191, 0.45861),
    float3(0.39374, -0.06515, 0.45636),
    float3(-0.33904, -0.50918, 0.32806),
    float3(-0.60750, 0.38341, 0.32644),
    float3(0.67312, 0.55090, 0.19320)
};
float SsaoBatchPassPacked(float2 uv, float3 viewPos, float3 viewNrm, float2 noiseScale) {
    float3 rv = gNoise.Sample(gPointWrap, uv * noiseScale).xyz * 2.0 - 1.0;
    float3 t = normalize(rv - viewNrm * dot(rv, viewNrm));
    float3x3 tbn = float3x3(t, cross(viewNrm, t), viewNrm);
    float occ = 0.0;
    [unroll]
    for (int i = 0; i < 16; ++i) {
        float3 sp = viewPos + mul(kSsaoKernelBatchPassPacked[i], tbn) * 0.4;
        float4 pp = mul(gProj, float4(sp, 1.0));
        float2 suv = pp.xy / pp.w * float2(0.5, -0.5) + 0.5;
        float d = gLinearDepth.SampleLevel(gPointClamp, suv, 0);
        occ += (d <= sp.z - 0.025 ? 1.0 : 0.0) * smoothstep(0.0, 1.0, 1.0 / abs(viewPos.z - d));
    }
    return 1.0 - occ / 16.0;
}

#define TILE_LaneCullLocal 8
groupshared uint gMinZLaneCullLocal, gMaxZLaneCullLocal, gCountLaneCullLocal;
groupshared uint gListLaneCullLocal[256];
[numthreads(TILE_LaneCullLocal, TILE_LaneCullLocal, 1)]
void MainLaneCullLocal(uint3 gid : SV_GroupID, uint3 tid : SV_GroupThreadID, uint gi : SV_GroupIndex) {
    if (gi == 0) { gMinZLaneCullLocal = 0x7F7FFFFF; gMaxZLaneCullLocal = 0; gCountLaneCullLocal = 0; }
    GroupMemoryBarrierWithGroupSync();
    uint2 px = gid.xy * TILE_LaneCullLocal + tid.xy;
    float z = gDepth.Load(int3(px, 0));
    InterlockedMin(gMinZLaneCullLocal, asuint(z));
    InterlockedMax(gMaxZLaneCullLocal, asuint(z));
    GroupMemoryBarrierWithGroupSync();
    float zmin = asfloat(gMinZLaneCullLocal), zmax = asfloat(gMaxZLaneCullLocal);
    for (uint i = gi; i < gLightCount; i += TILE_LaneCullLocal * TILE_LaneCullLocal) {
        Light l = gLights[i];
        float dz = l.viewPos.z;
        if (dz + l.radius < zmin || dz - l.radius > zmax) continue;
        uint slot;
        InterlockedAdd(gCountLaneCullLocal, 1, slot);
        if (slot < 256) gListLaneCullLocal[slot] = i;
    }
    GroupMemoryBarrierWithGroupSync();
    if (gi == 0) {
        uint tileIdx = gid.y * gTilesX + gid.x;
        gTileCounts[tileIdx] = min(gCountLaneCullLocal, 256u);
    }
    for (uint j = gi; j < min(gCountLaneCullLocal, 256u); j += TILE_LaneCullLocal * TILE_LaneCullLocal)
        gTileLights[(gid.y * gTilesX + gid.x) * 256 + j] = gListLaneCullLocal[j];
}

