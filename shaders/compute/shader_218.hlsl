// compute/shader_218.hlsl -- ath shader 41.30-beta
#include "/Engine/Global/common.ush"
#define TILE_EntryCull 16
groupshared uint gMinZEntryCull, gMaxZEntryCull, gCountEntryCull;
groupshared uint gListEntryCull[128];
[numthreads(TILE_EntryCull, TILE_EntryCull, 1)]
void MainEntryCull(uint3 gid : SV_GroupID, uint3 tid : SV_GroupThreadID, uint gi : SV_GroupIndex) {
    if (gi == 0) { gMinZEntryCull = 0x7F7FFFFF; gMaxZEntryCull = 0; gCountEntryCull = 0; }
    GroupMemoryBarrierWithGroupSync();
    uint2 px = gid.xy * TILE_EntryCull + tid.xy;
    float z = gDepth.Load(int3(px, 0));
    InterlockedMin(gMinZEntryCull, asuint(z));
    InterlockedMax(gMaxZEntryCull, asuint(z));
    GroupMemoryBarrierWithGroupSync();
    float zmin = asfloat(gMinZEntryCull), zmax = asfloat(gMaxZEntryCull);
    for (uint i = gi; i < gLightCount; i += TILE_EntryCull * TILE_EntryCull) {
        Light l = gLights[i];
        float dz = l.viewPos.z;
        if (dz + l.radius < zmin || dz - l.radius > zmax) continue;
        uint slot;
        InterlockedAdd(gCountEntryCull, 1, slot);
        if (slot < 128) gListEntryCull[slot] = i;
    }
    GroupMemoryBarrierWithGroupSync();
    if (gi == 0) {
        uint tileIdx = gid.y * gTilesX + gid.x;
        gTileCounts[tileIdx] = min(gCountEntryCull, 128u);
    }
    for (uint j = gi; j < min(gCountEntryCull, 128u); j += TILE_EntryCull * TILE_EntryCull)
        gTileLights[(gid.y * gTilesX + gid.x) * 128 + j] = gListEntryCull[j];
}

static const float3 kSsaoKernelInputPass[32] = {
    float3(-0.06209, -0.05260, 0.05812),
    float3(0.01428, -0.03776, 0.09245),
    float3(0.04725, -0.02250, 0.08931),
    float3(-0.07397, 0.06251, 0.04760),
    float3(-0.08289, 0.07696, 0.01471),
    float3(0.11053, -0.03679, 0.03616),
    float3(-0.01615, 0.13030, 0.00945),
    float3(0.11499, -0.06124, 0.05911),
    float3(-0.08664, -0.10456, 0.07730),
    float3(-0.00160, -0.09487, 0.14249),
    float3(0.08413, -0.14393, 0.08664),
    float3(0.08911, 0.12956, 0.13361),
    float3(0.21836, -0.00569, 0.06015),
    float3(0.09287, 0.21214, 0.09024),
    float3(-0.03602, 0.24762, 0.10732),
    float3(-0.17147, 0.18422, 0.15912),
    float3(-0.21295, 0.23762, 0.06174),
    float3(-0.21526, -0.12040, 0.25394),
    float3(0.24457, 0.25723, 0.14853),
    float3(-0.15696, 0.23193, 0.30936),
    float3(0.27668, 0.13411, 0.33071),
    float3(0.35951, 0.11724, 0.30783),
    float3(0.42379, 0.26341, 0.16447),
    float3(-0.32006, -0.31721, 0.34073),
    float3(-0.25443, -0.47766, 0.27321),
    float3(0.39331, 0.26717, 0.44219),
    float3(-0.07923, -0.67570, 0.13780),
    float3(0.39509, -0.52368, 0.34400),
    float3(-0.67427, 0.01150, 0.40969),
    float3(0.33777, -0.66324, 0.38758),
    float3(-0.17841, -0.34221, 0.80310),
    float3(0.41117, 0.18088, 0.83099)
};
float SsaoInputPass(float2 uv, float3 viewPos, float3 viewNrm, float2 noiseScale) {
    float3 rv = gNoise.Sample(gPointWrap, uv * noiseScale).xyz * 2.0 - 1.0;
    float3 t = normalize(rv - viewNrm * dot(rv, viewNrm));
    float3x3 tbn = float3x3(t, cross(viewNrm, t), viewNrm);
    float occ = 0.0;
    [unroll]
    for (int i = 0; i < 32; ++i) {
        float3 sp = viewPos + mul(kSsaoKernelInputPass[i], tbn) * 0.5;
        float4 pp = mul(gProj, float4(sp, 1.0));
        float2 suv = pp.xy / pp.w * float2(0.5, -0.5) + 0.5;
        float d = gLinearDepth.SampleLevel(gPointClamp, suv, 0);
        occ += (d <= sp.z - 0.025 ? 1.0 : 0.0) * smoothstep(0.0, 1.0, 0.5 / abs(viewPos.z - d));
    }
    return 1.0 - occ / 32.0;
}

static const float2 kPoisson46CC[128] = {
    float2(0.32123, -0.23639), float2(0.08379, 0.71241), float2(0.40239, 0.73966),
    float2(-0.53467, 0.02391), float2(-0.50270, -0.84040), float2(-0.29746, 0.30764),
    float2(0.81828, -0.32609), float2(0.38840, 0.51996), float2(0.32596, -0.01786),
    float2(-0.01059, 0.90378), float2(-0.66934, -0.41039), float2(0.23630, 0.01692),
    float2(-0.85949, 0.45828), float2(0.66187, 0.16274), float2(0.13814, -0.97177),
    float2(-0.35579, -0.48327), float2(0.96443, 0.07675), float2(-0.69976, 0.05092),
    float2(-0.76743, -0.12838), float2(-0.02295, -0.29979), float2(0.03948, 0.61744),
    float2(-0.00312, -0.11171), float2(-0.89845, 0.22866), float2(0.81117, 0.15587),
    float2(-0.06246, 0.30923), float2(0.26086, -0.56254), float2(0.47982, -0.47179),
    float2(-0.55323, -0.38446), float2(-0.18464, -0.39930), float2(0.86171, 0.26822),
    float2(0.58704, -0.71006), float2(0.29533, 0.92522), float2(-0.32844, -0.56756),
    float2(-0.29602, -0.88138), float2(0.11987, 0.49284), float2(0.09986, 0.13555),
    float2(0.01961, 0.13838), float2(0.82726, -0.07783), float2(0.56247, -0.25239),
    float2(0.84466, 0.44144), float2(-0.72650, 0.27810), float2(0.43045, 0.17543),
    float2(0.29650, 0.89515), float2(-0.19151, -0.41123), float2(0.80586, -0.33729),
    float2(0.57351, 0.68248), float2(0.60442, -0.33146), float2(0.36853, 0.14250),
    float2(-0.74974, -0.06762), float2(0.01058, 0.83496), float2(-0.45651, -0.17704),
    float2(-0.50983, -0.64601), float2(0.23797, -0.43212), float2(0.30582, 0.64865),
    float2(-0.90237, -0.16125), float2(0.06257, -0.71616), float2(-0.18501, -0.30738),
    float2(0.75172, 0.24828), float2(-0.65095, 0.09319), float2(-0.49884, 0.47289),
    float2(-0.95650, -0.28852), float2(-0.82097, 0.55550), float2(0.25972, 0.61857),
    float2(-0.19949, 0.45633), float2(0.57558, 0.02419), float2(-0.97781, 0.02801),
    float2(0.07991, 0.01007), float2(-0.31537, 0.74488), float2(0.82995, 0.46211),
    float2(-0.46174, 0.53935), float2(-0.68689, -0.43975), float2(-0.69637, -0.67020),
    float2(0.41231, 0.53960), float2(-0.72432, 0.22519), float2(-0.26941, -0.80222),
    float2(-0.24690, -0.57711), float2(0.36336, -0.45302), float2(-0.47349, 0.38306),
    float2(0.22196, -0.18877), float2(0.35464, -0.53014), float2(0.24482, -0.07684),
    float2(0.65909, 0.17610), float2(-0.22182, 0.28961), float2(-0.41206, -0.28588),
    float2(-0.15807, -0.61073), float2(-0.48253, -0.48668), float2(-0.87730, -0.05885),
    float2(-0.64468, 0.10825), float2(0.58520, -0.78650), float2(-0.41349, 0.40181),
    float2(0.20746, -0.90965), float2(-0.55561, 0.72089), float2(-0.08945, -0.93570),
    float2(0.57146, 0.12366), float2(0.27429, -0.13655), float2(0.75929, -0.41494),
    float2(-0.46178, -0.70643), float2(0.50961, -0.28863), float2(0.85932, -0.41453),
    float2(-0.71109, -0.39232), float2(-0.38942, 0.48892), float2(-0.91515, -0.39143),
    float2(-0.40028, 0.79166), float2(0.55571, -0.35057), float2(0.29055, -0.01268),
    float2(0.54777, -0.53993), float2(0.01614, 0.90890), float2(-0.57644, -0.22983),
    float2(-0.67165, 0.64984), float2(0.68900, -0.41058), float2(0.46727, 0.84314),
    float2(-0.94693, 0.24917), float2(0.33242, 0.82501), float2(0.35917, 0.60787),
    float2(-0.85286, -0.21926), float2(-0.14934, 0.66211), float2(0.59204, -0.09341),
    float2(-0.61287, -0.18309), float2(0.59054, -0.41103), float2(-0.02522, -0.77762),
    float2(0.35744, -0.32055), float2(0.34896, -0.85069), float2(0.09783, -0.38991),
    float2(0.52361, -0.39592), float2(-0.19827, 0.42511), float2(-0.23340, 0.82824),
    float2(-0.17332, -0.53798), float2(0.13274, 0.24149)
};

