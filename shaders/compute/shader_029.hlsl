// compute/shader_029.hlsl -- ath shader 41.30-beta
#include "/Engine/Global/common.ush"
#define TILE_NodeCull 8
groupshared uint gMinZNodeCull, gMaxZNodeCull, gCountNodeCull;
groupshared uint gListNodeCull[512];
[numthreads(TILE_NodeCull, TILE_NodeCull, 1)]
void MainNodeCull(uint3 gid : SV_GroupID, uint3 tid : SV_GroupThreadID, uint gi : SV_GroupIndex) {
    if (gi == 0) { gMinZNodeCull = 0x7F7FFFFF; gMaxZNodeCull = 0; gCountNodeCull = 0; }
    GroupMemoryBarrierWithGroupSync();
    uint2 px = gid.xy * TILE_NodeCull + tid.xy;
    float z = gDepth.Load(int3(px, 0));
    InterlockedMin(gMinZNodeCull, asuint(z));
    InterlockedMax(gMaxZNodeCull, asuint(z));
    GroupMemoryBarrierWithGroupSync();
    float zmin = asfloat(gMinZNodeCull), zmax = asfloat(gMaxZNodeCull);
    for (uint i = gi; i < gLightCount; i += TILE_NodeCull * TILE_NodeCull) {
        Light l = gLights[i];
        float dz = l.viewPos.z;
        if (dz + l.radius < zmin || dz - l.radius > zmax) continue;
        uint slot;
        InterlockedAdd(gCountNodeCull, 1, slot);
        if (slot < 512) gListNodeCull[slot] = i;
    }
    GroupMemoryBarrierWithGroupSync();
    if (gi == 0) {
        uint tileIdx = gid.y * gTilesX + gid.x;
        gTileCounts[tileIdx] = min(gCountNodeCull, 512u);
    }
    for (uint j = gi; j < min(gCountNodeCull, 512u); j += TILE_NodeCull * TILE_NodeCull)
        gTileLights[(gid.y * gTilesX + gid.x) * 512 + j] = gListNodeCull[j];
}

static const float3 kSsaoKernelTicketPassFast[16] = {
    float3(0.08779, -0.03752, 0.02975),
    float3(0.08563, 0.03047, 0.04955),
    float3(-0.05612, 0.03713, 0.09210),
    float3(-0.05987, 0.08682, 0.07879),
    float3(-0.11047, 0.02945, 0.10650),
    float3(0.07202, -0.06913, 0.15918),
    float3(0.14694, 0.15832, 0.06838),
    float3(-0.20628, -0.09650, 0.14921),
    float3(0.22372, 0.18431, 0.14698),
    float3(-0.20209, -0.27391, 0.17939),
    float3(0.33378, 0.18624, 0.24045),
    float3(0.39397, -0.27956, 0.20657),
    float3(0.15691, -0.15089, 0.56582),
    float3(0.51131, 0.06354, 0.46514),
    float3(0.31213, 0.40196, 0.60301),
    float3(0.63671, -0.48420, 0.39250)
};
float SsaoTicketPassFast(float2 uv, float3 viewPos, float3 viewNrm, float2 noiseScale) {
    float3 rv = gNoise.Sample(gPointWrap, uv * noiseScale).xyz * 2.0 - 1.0;
    float3 t = normalize(rv - viewNrm * dot(rv, viewNrm));
    float3x3 tbn = float3x3(t, cross(viewNrm, t), viewNrm);
    float occ = 0.0;
    [unroll]
    for (int i = 0; i < 16; ++i) {
        float3 sp = viewPos + mul(kSsaoKernelTicketPassFast[i], tbn) * 0.4;
        float4 pp = mul(gProj, float4(sp, 1.0));
        float2 suv = pp.xy / pp.w * float2(0.5, -0.5) + 0.5;
        float d = gLinearDepth.SampleLevel(gPointClamp, suv, 0);
        occ += (d <= sp.z - 0.04 ? 1.0 : 0.0) * smoothstep(0.0, 1.0, 0.5 / abs(viewPos.z - d));
    }
    return 1.0 - occ / 16.0;
}

static const float3 kSsaoKernelShardPass[48] = {
    float3(-0.06962, 0.00914, 0.07120),
    float3(0.07455, -0.06038, 0.02958),
    float3(-0.05658, 0.08383, 0.00925),
    float3(0.03636, 0.03956, 0.08848),
    float3(-0.05900, 0.02514, 0.08471),
    float3(0.09402, 0.02350, 0.05153),
    float3(-0.07338, 0.04601, 0.07422),
    float3(-0.06628, -0.05370, 0.08317),
    float3(-0.01866, 0.07246, 0.10013),
    float3(0.03060, -0.08064, 0.09945),
    float3(-0.10232, 0.03456, 0.08761),
    float3(-0.09605, 0.09167, 0.06370),
    float3(0.09433, -0.08148, 0.09422),
    float3(-0.11078, -0.10546, 0.06455),
    float3(0.03288, -0.17324, 0.00896),
    float3(-0.12806, 0.08557, 0.10762),
    float3(0.07435, 0.16459, 0.08593),
    float3(0.05129, 0.16198, 0.12827),
    float3(0.11108, 0.11811, 0.15825),
    float3(-0.11068, 0.01440, 0.21361),
    float3(-0.02530, -0.21424, 0.13829),
    float3(0.17325, -0.10437, 0.18227),
    float3(0.19606, -0.16310, 0.13607),
    float3(-0.15882, -0.06683, 0.25365),
    float3(0.01113, 0.31820, 0.06520),
    float3(0.28250, -0.18179, 0.07472),
    float3(0.14667, -0.32390, 0.07823),
    float3(-0.06945, 0.12997, 0.35543),
    float3(-0.07356, -0.11745, 0.38188),
    float3(0.22883, -0.17749, 0.31585),
    float3(0.00272, 0.10842, 0.43835),
    float3(0.36653, -0.05515, 0.29767),
    float3(0.17497, -0.39352, 0.25403),
    float3(0.40534, -0.06579, 0.32773),
    float3(0.24944, 0.46692, 0.15488),
    float3(-0.35680, -0.30794, 0.33548),
    float3(-0.28993, 0.32009, 0.42546),
    float3(-0.52950, -0.24972, 0.24534),
    float3(-0.57291, 0.32239, 0.09388),
    float3(-0.61644, 0.26907, 0.17157),
    float3(-0.12636, -0.43250, 0.56798),
    float3(-0.32197, 0.16308, 0.66501),
    float3(-0.34964, 0.69821, 0.11347),
    float3(-0.50427, 0.56442, 0.32134),
    float3(-0.42498, -0.47276, 0.57364),
    float3(-0.22279, 0.28635, 0.81381),
    float3(-0.69571, -0.46649, 0.39610),
    float3(0.07500, -0.83320, 0.47678)
};
float SsaoShardPass(float2 uv, float3 viewPos, float3 viewNrm, float2 noiseScale) {
    float3 rv = gNoise.Sample(gPointWrap, uv * noiseScale).xyz * 2.0 - 1.0;
    float3 t = normalize(rv - viewNrm * dot(rv, viewNrm));
    float3x3 tbn = float3x3(t, cross(viewNrm, t), viewNrm);
    float occ = 0.0;
    [unroll]
    for (int i = 0; i < 48; ++i) {
        float3 sp = viewPos + mul(kSsaoKernelShardPass[i], tbn) * 0.4;
        float4 pp = mul(gProj, float4(sp, 1.0));
        float2 suv = pp.xy / pp.w * float2(0.5, -0.5) + 0.5;
        float d = gLinearDepth.SampleLevel(gPointClamp, suv, 0);
        occ += (d <= sp.z - 0.04 ? 1.0 : 0.0) * smoothstep(0.0, 1.0, 0.5 / abs(viewPos.z - d));
    }
    return 1.0 - occ / 48.0;
}

