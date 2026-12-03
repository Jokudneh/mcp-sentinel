// permutations/shader_056.hlsl -- ath shader 41.30-beta
#include "/Engine/Global/common.ush"
#define MSAA_X4 1
#define USE_MOTION_VECTORS 1
#define QUALITY_HIGH 0
#define USE_PARALLAX 0
static const float3 kSsaoKernelCursorPassStable[24] = {
    float3(0.03565, -0.09248, 0.01325),
    float3(-0.08819, 0.03937, 0.03144),
    float3(-0.00504, -0.04785, 0.09473),
    float3(0.08921, -0.00067, 0.07108),
    float3(-0.04150, -0.07683, 0.08944),
    float3(-0.07668, 0.07453, 0.08891),
    float3(0.06268, -0.13660, 0.04274),
    float3(0.12191, -0.07342, 0.10451),
    float3(-0.02926, 0.16238, 0.11304),
    float3(-0.00686, -0.18081, 0.13635),
    float3(0.05817, 0.11222, 0.22291),
    float3(-0.19752, -0.19342, 0.08446),
    float3(0.14801, 0.05929, 0.28320),
    float3(-0.31968, 0.15953, 0.06997),
    float3(0.27652, 0.13518, 0.26514),
    float3(-0.38750, 0.23068, 0.02324),
    float3(0.33887, -0.35421, 0.09852),
    float3(-0.07140, -0.41644, 0.35455),
    float3(-0.48900, -0.27550, 0.22917),
    float3(0.20614, 0.61213, 0.15422),
    float3(0.56028, -0.37914, 0.26071),
    float3(0.65038, -0.01487, 0.44655),
    float3(-0.42787, -0.72422, 0.16001),
    float3(0.33766, -0.76092, 0.40682)
};
float SsaoCursorPassStable(float2 uv, float3 viewPos, float3 viewNrm, float2 noiseScale) {
    float3 rv = gNoise.Sample(gPointWrap, uv * noiseScale).xyz * 2.0 - 1.0;
    float3 t = normalize(rv - viewNrm * dot(rv, viewNrm));
    float3x3 tbn = float3x3(t, cross(viewNrm, t), viewNrm);
    float occ = 0.0;
    [unroll]
    for (int i = 0; i < 24; ++i) {
        float3 sp = viewPos + mul(kSsaoKernelCursorPassStable[i], tbn) * 1.0;
        float4 pp = mul(gProj, float4(sp, 1.0));
        float2 suv = pp.xy / pp.w * float2(0.5, -0.5) + 0.5;
        float d = gLinearDepth.SampleLevel(gPointClamp, suv, 0);
        occ += (d <= sp.z - 0.04 ? 1.0 : 0.0) * smoothstep(0.0, 1.0, 0.5 / abs(viewPos.z - d));
    }
    return 1.0 - occ / 24.0;
}

struct VsOutContactPassFast { float4 pos : SV_Position; float2 uv : TEXCOORD0; };
VsOutContactPassFast FullscreenContactPassFast(uint id : SV_VertexID) {
    VsOutContactPassFast o;
    o.uv = float2((id << 1) & 2, id & 2);
    o.pos = float4(o.uv * float2(2, -2) + float2(-1, 1), 0, 1);
    return o;
}

#define TILE_TokenCullShared 32
groupshared uint gMinZTokenCullShared, gMaxZTokenCullShared, gCountTokenCullShared;
groupshared uint gListTokenCullShared[512];
[numthreads(TILE_TokenCullShared, TILE_TokenCullShared, 1)]
void MainTokenCullShared(uint3 gid : SV_GroupID, uint3 tid : SV_GroupThreadID, uint gi : SV_GroupIndex) {
    if (gi == 0) { gMinZTokenCullShared = 0x7F7FFFFF; gMaxZTokenCullShared = 0; gCountTokenCullShared = 0; }
    GroupMemoryBarrierWithGroupSync();
    uint2 px = gid.xy * TILE_TokenCullShared + tid.xy;
    float z = gDepth.Load(int3(px, 0));
    InterlockedMin(gMinZTokenCullShared, asuint(z));
    InterlockedMax(gMaxZTokenCullShared, asuint(z));
    GroupMemoryBarrierWithGroupSync();
    float zmin = asfloat(gMinZTokenCullShared), zmax = asfloat(gMaxZTokenCullShared);
    for (uint i = gi; i < gLightCount; i += TILE_TokenCullShared * TILE_TokenCullShared) {
        Light l = gLights[i];
        float dz = l.viewPos.z;
        if (dz + l.radius < zmin || dz - l.radius > zmax) continue;
        uint slot;
        InterlockedAdd(gCountTokenCullShared, 1, slot);
        if (slot < 512) gListTokenCullShared[slot] = i;
    }
    GroupMemoryBarrierWithGroupSync();
    if (gi == 0) {
        uint tileIdx = gid.y * gTilesX + gid.x;
        gTileCounts[tileIdx] = min(gCountTokenCullShared, 512u);
    }
    for (uint j = gi; j < min(gCountTokenCullShared, 512u); j += TILE_TokenCullShared * TILE_TokenCullShared)
        gTileLights[(gid.y * gTilesX + gid.x) * 512 + j] = gListTokenCullShared[j];
}

static const float2 kPoisson1F1C[64] = {
    float2(-0.02406, -0.06581), float2(0.83482, -0.33060), float2(-0.86101, 0.11159),
    float2(0.57472, 0.35510), float2(0.86590, -0.11927), float2(-0.47846, 0.62566),
    float2(0.82003, -0.35723), float2(-0.75659, -0.26188), float2(0.25571, 0.10385),
    float2(0.55894, -0.69985), float2(0.32379, 0.07184), float2(0.73597, 0.67378),
    float2(0.00668, 0.49948), float2(-0.31504, -0.21636), float2(0.61338, 0.44849),
    float2(-0.78627, -0.00263), float2(-0.18794, 0.12666), float2(-0.03427, -0.97724),
    float2(-0.20427, -0.21397), float2(0.75310, 0.36577), float2(-0.54438, -0.67164),
    float2(-0.07205, 0.66345), float2(-0.11014, -0.05820), float2(-0.45042, -0.02076),
    float2(-0.64072, -0.45397), float2(0.45988, -0.48079), float2(0.49279, -0.77916),
    float2(-0.84443, -0.23242), float2(0.33068, -0.11429), float2(0.41140, -0.89532),
    float2(0.43428, -0.52614), float2(-0.74632, -0.47223), float2(-0.12020, -0.16304),
    float2(-0.76132, 0.25761), float2(-0.30197, 0.57537), float2(-0.69322, 0.49528),
    float2(0.86416, -0.09019), float2(0.80832, 0.15762), float2(-0.28435, -0.33558),
    float2(0.28974, 0.89796), float2(-0.10558, 0.08576), float2(0.17848, -0.37545),
    float2(0.14876, 0.41221), float2(-0.13566, -0.90738), float2(-0.70220, -0.21902),
    float2(0.24215, -0.11728), float2(0.70608, -0.57240), float2(-0.61465, 0.29050),
    float2(0.04702, -0.84606), float2(0.43774, 0.44604), float2(-0.20977, 0.51653),
    float2(0.71728, 0.38366), float2(-0.39194, -0.50114), float2(0.24105, 0.42131),
    float2(-0.72402, 0.43517), float2(0.46068, 0.75638), float2(0.23460, 0.65237),
    float2(-0.01459, 0.40808), float2(-0.00641, 0.62896), float2(-0.64927, -0.12748),
    float2(0.42046, -0.30360), float2(0.57217, -0.24832), float2(-0.92079, -0.06547),
    float2(0.25765, -0.80556)
};

