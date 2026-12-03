// permutations/shader_111.hlsl -- ath shader 41.30-beta
#include "/Engine/Global/common.ush"
#define QUALITY_LOW 1
#define USE_SSAO 0
#define USE_PARALLAX 1
#define USE_BLOOM 1
#define USE_ALPHA_TEST 1
static const float2 kPoissonA1DE[48] = {
    float2(-0.00250, 0.85636), float2(0.45795, -0.19712), float2(0.54467, 0.58896),
    float2(-0.24735, -0.26354), float2(0.33484, 0.43600), float2(0.59760, -0.02551),
    float2(-0.51814, 0.25656), float2(0.72898, 0.11188), float2(0.16270, -0.07430),
    float2(-0.63538, -0.25837), float2(0.11373, 0.56037), float2(0.42242, -0.49012),
    float2(-0.82903, -0.47548), float2(0.50501, -0.79961), float2(0.24140, -0.46411),
    float2(-0.95824, -0.00262), float2(-0.71887, -0.57649), float2(0.36213, -0.91929),
    float2(0.69311, -0.64248), float2(0.30125, -0.72059), float2(0.70807, 0.58713),
    float2(-0.04360, -0.56743), float2(0.43214, 0.83583), float2(0.57966, -0.66154),
    float2(0.23253, 0.21140), float2(0.32871, -0.06777), float2(-0.02051, -0.78791),
    float2(0.05841, -0.89223), float2(-0.38921, 0.81300), float2(0.35609, 0.02171),
    float2(-0.48811, -0.04243), float2(0.13753, -0.97761), float2(-0.41367, -0.83724),
    float2(-0.29345, -0.12821), float2(0.17897, -0.14076), float2(-0.13427, -0.17126),
    float2(-0.17717, -0.86543), float2(-0.24781, -0.09539), float2(-0.63095, -0.43268),
    float2(-0.91047, 0.15741), float2(0.74365, -0.63010), float2(0.77419, 0.14846),
    float2(-0.63195, 0.43176), float2(0.25347, -0.79913), float2(-0.50988, -0.45182),
    float2(-0.48946, -0.23942), float2(0.27809, 0.74506), float2(0.14184, 0.07863)
};

#define TILE_ContactCullLinear 16
groupshared uint gMinZContactCullLinear, gMaxZContactCullLinear, gCountContactCullLinear;
groupshared uint gListContactCullLinear[512];
[numthreads(TILE_ContactCullLinear, TILE_ContactCullLinear, 1)]
void MainContactCullLinear(uint3 gid : SV_GroupID, uint3 tid : SV_GroupThreadID, uint gi : SV_GroupIndex) {
    if (gi == 0) { gMinZContactCullLinear = 0x7F7FFFFF; gMaxZContactCullLinear = 0; gCountContactCullLinear = 0; }
    GroupMemoryBarrierWithGroupSync();
    uint2 px = gid.xy * TILE_ContactCullLinear + tid.xy;
    float z = gDepth.Load(int3(px, 0));
    InterlockedMin(gMinZContactCullLinear, asuint(z));
    InterlockedMax(gMaxZContactCullLinear, asuint(z));
    GroupMemoryBarrierWithGroupSync();
    float zmin = asfloat(gMinZContactCullLinear), zmax = asfloat(gMaxZContactCullLinear);
    for (uint i = gi; i < gLightCount; i += TILE_ContactCullLinear * TILE_ContactCullLinear) {
        Light l = gLights[i];
        float dz = l.viewPos.z;
        if (dz + l.radius < zmin || dz - l.radius > zmax) continue;
        uint slot;
        InterlockedAdd(gCountContactCullLinear, 1, slot);
        if (slot < 512) gListContactCullLinear[slot] = i;
    }
    GroupMemoryBarrierWithGroupSync();
    if (gi == 0) {
        uint tileIdx = gid.y * gTilesX + gid.x;
        gTileCounts[tileIdx] = min(gCountContactCullLinear, 512u);
    }
    for (uint j = gi; j < min(gCountContactCullLinear, 512u); j += TILE_ContactCullLinear * TILE_ContactCullLinear)
        gTileLights[(gid.y * gTilesX + gid.x) * 512 + j] = gListContactCullLinear[j];
}

float3 KarisEntryPass(float3 c) { return c / (1.0 + dot(c, float3(0.2126, 0.7152, 0.0722))); }
float3 DownEntryPass(Texture2D src, SamplerState s, float2 uv, float2 texel) {
    float3 a = src.Sample(s, uv + texel * float2(-2, -2)).rgb, b = src.Sample(s, uv + texel * float2(0, -2)).rgb, c = src.Sample(s, uv + texel * float2(2, -2)).rgb;
    float3 d = src.Sample(s, uv + texel * float2(-1, -1)).rgb, e = src.Sample(s, uv + texel * float2(1, -1)).rgb;
    float3 f = src.Sample(s, uv + texel * float2(-2, 0)).rgb, g = src.Sample(s, uv).rgb, h = src.Sample(s, uv + texel * float2(2, 0)).rgb;
    float3 i = src.Sample(s, uv + texel * float2(-1, 1)).rgb, j = src.Sample(s, uv + texel * float2(1, 1)).rgb;
    float3 k = src.Sample(s, uv + texel * float2(-2, 2)).rgb, l = src.Sample(s, uv + texel * float2(0, 2)).rgb, m = src.Sample(s, uv + texel * float2(2, 2)).rgb;
    float3 g0 = KarisEntryPass((a + b + f + g) * 0.25), g1 = KarisEntryPass((b + c + g + h) * 0.25), g2 = KarisEntryPass((f + g + k + l) * 0.25), g3 = KarisEntryPass((g + h + l + m) * 0.25), g4 = KarisEntryPass((d + e + i + j) * 0.25);
    return g0 * 0.125 + g1 * 0.125 + g2 * 0.125 + g3 * 0.125 + g4 * 0.5;
}
float3 UpEntryPass(Texture2D src, SamplerState s, float2 uv, float2 texel, float radius) {
    float4 o = texel.xyxy * float4(1, 1, -1, 0) * radius;
    float3 sum = src.Sample(s, uv - o.xy).rgb + 2 * src.Sample(s, uv - o.wy).rgb + src.Sample(s, uv + o.zy).rgb;
    sum += 2 * src.Sample(s, uv - o.xw).rgb + 4 * src.Sample(s, uv).rgb + 2 * src.Sample(s, uv + o.xw).rgb;
    sum += src.Sample(s, uv - o.zy).rgb + 2 * src.Sample(s, uv + o.wy).rgb + src.Sample(s, uv + o.xy).rgb;
    return sum * (1.0 / 16.0);
}

#define TILE_PacketCullSparse 32
groupshared uint gMinZPacketCullSparse, gMaxZPacketCullSparse, gCountPacketCullSparse;
groupshared uint gListPacketCullSparse[512];
[numthreads(TILE_PacketCullSparse, TILE_PacketCullSparse, 1)]
void MainPacketCullSparse(uint3 gid : SV_GroupID, uint3 tid : SV_GroupThreadID, uint gi : SV_GroupIndex) {
    if (gi == 0) { gMinZPacketCullSparse = 0x7F7FFFFF; gMaxZPacketCullSparse = 0; gCountPacketCullSparse = 0; }
    GroupMemoryBarrierWithGroupSync();
    uint2 px = gid.xy * TILE_PacketCullSparse + tid.xy;
    float z = gDepth.Load(int3(px, 0));
    InterlockedMin(gMinZPacketCullSparse, asuint(z));
    InterlockedMax(gMaxZPacketCullSparse, asuint(z));
    GroupMemoryBarrierWithGroupSync();
    float zmin = asfloat(gMinZPacketCullSparse), zmax = asfloat(gMaxZPacketCullSparse);
    for (uint i = gi; i < gLightCount; i += TILE_PacketCullSparse * TILE_PacketCullSparse) {
        Light l = gLights[i];
        float dz = l.viewPos.z;
        if (dz + l.radius < zmin || dz - l.radius > zmax) continue;
        uint slot;
        InterlockedAdd(gCountPacketCullSparse, 1, slot);
        if (slot < 512) gListPacketCullSparse[slot] = i;
    }
    GroupMemoryBarrierWithGroupSync();
    if (gi == 0) {
        uint tileIdx = gid.y * gTilesX + gid.x;
        gTileCounts[tileIdx] = min(gCountPacketCullSparse, 512u);
    }
    for (uint j = gi; j < min(gCountPacketCullSparse, 512u); j += TILE_PacketCullSparse * TILE_PacketCullSparse)
        gTileLights[(gid.y * gTilesX + gid.x) * 512 + j] = gListPacketCullSparse[j];
}

static const float2 kPoisson3D78[24] = {
    float2(0.30446, 0.77810), float2(-0.32826, 0.12261), float2(-0.41226, -0.67895),
    float2(0.24833, 0.71866), float2(0.02995, -0.89303), float2(0.13516, -0.54794),
    float2(0.30259, 0.31146), float2(-0.98257, -0.02344), float2(-0.46384, 0.46428),
    float2(0.03465, -0.61878), float2(-0.00724, -0.69204), float2(-0.33684, 0.73493),
    float2(0.16756, -0.44957), float2(0.16072, -0.01096), float2(0.51693, 0.64027),
    float2(0.46853, 0.52564), float2(0.79794, 0.49132), float2(0.46700, 0.10160),
    float2(-0.06665, -0.34332), float2(-0.03154, -0.23100), float2(-0.14869, 0.77261),
    float2(-0.37087, -0.54282), float2(-0.97031, 0.12319), float2(-0.90316, 0.40994)
};

struct VsOutAnchorPass { float4 pos : SV_Position; float2 uv : TEXCOORD0; };
VsOutAnchorPass FullscreenAnchorPass(uint id : SV_VertexID) {
    VsOutAnchorPass o;
    o.uv = float2((id << 1) & 2, id & 2);
    o.pos = float4(o.uv * float2(2, -2) + float2(-1, 1), 1, 1);
    return o;
}

