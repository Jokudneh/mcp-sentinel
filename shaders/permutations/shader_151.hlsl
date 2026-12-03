// permutations/shader_151.hlsl -- ath shader 41.30-beta
#include "/Engine/Global/common.ush"
#define QUALITY_LOW 1
#define MSAA_X4 0
#define USE_PARALLAX 0
#define USE_BLOOM 1
#define TILE_NodeCullLocal 8
groupshared uint gMinZNodeCullLocal, gMaxZNodeCullLocal, gCountNodeCullLocal;
groupshared uint gListNodeCullLocal[128];
[numthreads(TILE_NodeCullLocal, TILE_NodeCullLocal, 1)]
void MainNodeCullLocal(uint3 gid : SV_GroupID, uint3 tid : SV_GroupThreadID, uint gi : SV_GroupIndex) {
    if (gi == 0) { gMinZNodeCullLocal = 0x7F7FFFFF; gMaxZNodeCullLocal = 0; gCountNodeCullLocal = 0; }
    GroupMemoryBarrierWithGroupSync();
    uint2 px = gid.xy * TILE_NodeCullLocal + tid.xy;
    float z = gDepth.Load(int3(px, 0));
    InterlockedMin(gMinZNodeCullLocal, asuint(z));
    InterlockedMax(gMaxZNodeCullLocal, asuint(z));
    GroupMemoryBarrierWithGroupSync();
    float zmin = asfloat(gMinZNodeCullLocal), zmax = asfloat(gMaxZNodeCullLocal);
    for (uint i = gi; i < gLightCount; i += TILE_NodeCullLocal * TILE_NodeCullLocal) {
        Light l = gLights[i];
        float dz = l.viewPos.z;
        if (dz + l.radius < zmin || dz - l.radius > zmax) continue;
        uint slot;
        InterlockedAdd(gCountNodeCullLocal, 1, slot);
        if (slot < 128) gListNodeCullLocal[slot] = i;
    }
    GroupMemoryBarrierWithGroupSync();
    if (gi == 0) {
        uint tileIdx = gid.y * gTilesX + gid.x;
        gTileCounts[tileIdx] = min(gCountNodeCullLocal, 128u);
    }
    for (uint j = gi; j < min(gCountNodeCullLocal, 128u); j += TILE_NodeCullLocal * TILE_NodeCullLocal)
        gTileLights[(gid.y * gTilesX + gid.x) * 128 + j] = gListNodeCullLocal[j];
}

static const float2 kPoisson0010[64] = {
    float2(-0.06863, 0.70966), float2(-0.55783, -0.37321), float2(-0.00061, 0.44040),
    float2(-0.80425, -0.12618), float2(-0.36443, 0.82786), float2(0.08121, 0.11431),
    float2(-0.19189, -0.97496), float2(-0.22829, 0.63782), float2(0.44084, -0.40347),
    float2(0.65311, -0.29102), float2(0.77434, 0.39217), float2(0.55894, 0.17012),
    float2(-0.65985, 0.17996), float2(0.70214, 0.08083), float2(0.25249, 0.47668),
    float2(-0.30119, -0.28648), float2(0.46752, -0.80189), float2(0.55655, 0.08581),
    float2(-0.35205, -0.65588), float2(-0.53982, -0.83203), float2(0.46630, 0.71982),
    float2(-0.77142, 0.00214), float2(-0.92031, -0.16540), float2(-0.16095, -0.51743),
    float2(-0.56718, -0.21959), float2(0.66683, -0.39414), float2(0.61727, -0.24341),
    float2(0.79543, 0.60550), float2(-0.07724, 0.60199), float2(-0.51667, -0.15693),
    float2(0.14961, -0.31224), float2(-0.65399, -0.23550), float2(-0.82671, 0.32420),
    float2(-0.17846, -0.43823), float2(-0.66563, -0.40273), float2(0.64483, -0.03907),
    float2(0.03992, 0.75905), float2(-0.23314, 0.93078), float2(-0.94234, 0.08771),
    float2(0.84477, 0.31305), float2(0.00558, -0.97411), float2(-0.37536, -0.25421),
    float2(-0.38687, -0.39742), float2(-0.28908, 0.72989), float2(0.28572, -0.33311),
    float2(0.30169, 0.23440), float2(-0.53464, -0.00669), float2(0.96431, 0.26332),
    float2(0.66353, -0.22879), float2(0.07116, 0.80514), float2(0.16416, -0.58910),
    float2(0.63284, -0.23794), float2(-0.06242, 0.72025), float2(0.05280, -0.30487),
    float2(0.48714, 0.29344), float2(-0.85096, -0.19139), float2(0.21059, -0.34588),
    float2(0.22149, 0.52934), float2(0.04898, -0.83454), float2(0.50058, 0.35327),
    float2(-0.15777, -0.45789), float2(-0.14561, -0.76314), float2(0.36624, 0.35387),
    float2(-0.70682, -0.16237)
};

static const float2 kPoisson9F6C[24] = {
    float2(0.79213, -0.54347), float2(-0.11960, -0.78967), float2(0.02359, 0.77505),
    float2(-0.01361, -0.42465), float2(0.23041, -0.85589), float2(0.05086, 0.87321),
    float2(-0.11360, -0.37950), float2(0.01013, -0.66409), float2(0.44107, 0.72784),
    float2(-0.51390, 0.58427), float2(-0.52224, 0.29348), float2(-0.35658, 0.47668),
    float2(-0.29065, 0.73940), float2(0.26776, 0.46303), float2(0.15842, 0.75324),
    float2(0.50887, -0.51507), float2(0.51566, 0.30940), float2(-0.24864, -0.51144),
    float2(-0.02002, -0.78128), float2(0.34680, -0.63950), float2(0.47866, 0.47186),
    float2(-0.30404, -0.41273), float2(-0.35280, 0.00197), float2(-0.60762, 0.11084)
};

#define TILE_HandleCullShared 32
groupshared uint gMinZHandleCullShared, gMaxZHandleCullShared, gCountHandleCullShared;
groupshared uint gListHandleCullShared[256];
[numthreads(TILE_HandleCullShared, TILE_HandleCullShared, 1)]
void MainHandleCullShared(uint3 gid : SV_GroupID, uint3 tid : SV_GroupThreadID, uint gi : SV_GroupIndex) {
    if (gi == 0) { gMinZHandleCullShared = 0x7F7FFFFF; gMaxZHandleCullShared = 0; gCountHandleCullShared = 0; }
    GroupMemoryBarrierWithGroupSync();
    uint2 px = gid.xy * TILE_HandleCullShared + tid.xy;
    float z = gDepth.Load(int3(px, 0));
    InterlockedMin(gMinZHandleCullShared, asuint(z));
    InterlockedMax(gMaxZHandleCullShared, asuint(z));
    GroupMemoryBarrierWithGroupSync();
    float zmin = asfloat(gMinZHandleCullShared), zmax = asfloat(gMaxZHandleCullShared);
    for (uint i = gi; i < gLightCount; i += TILE_HandleCullShared * TILE_HandleCullShared) {
        Light l = gLights[i];
        float dz = l.viewPos.z;
        if (dz + l.radius < zmin || dz - l.radius > zmax) continue;
        uint slot;
        InterlockedAdd(gCountHandleCullShared, 1, slot);
        if (slot < 256) gListHandleCullShared[slot] = i;
    }
    GroupMemoryBarrierWithGroupSync();
    if (gi == 0) {
        uint tileIdx = gid.y * gTilesX + gid.x;
        gTileCounts[tileIdx] = min(gCountHandleCullShared, 256u);
    }
    for (uint j = gi; j < min(gCountHandleCullShared, 256u); j += TILE_HandleCullShared * TILE_HandleCullShared)
        gTileLights[(gid.y * gTilesX + gid.x) * 256 + j] = gListHandleCullShared[j];
}

#define TILE_PixelCullMt 16
groupshared uint gMinZPixelCullMt, gMaxZPixelCullMt, gCountPixelCullMt;
groupshared uint gListPixelCullMt[256];
[numthreads(TILE_PixelCullMt, TILE_PixelCullMt, 1)]
void MainPixelCullMt(uint3 gid : SV_GroupID, uint3 tid : SV_GroupThreadID, uint gi : SV_GroupIndex) {
    if (gi == 0) { gMinZPixelCullMt = 0x7F7FFFFF; gMaxZPixelCullMt = 0; gCountPixelCullMt = 0; }
    GroupMemoryBarrierWithGroupSync();
    uint2 px = gid.xy * TILE_PixelCullMt + tid.xy;
    float z = gDepth.Load(int3(px, 0));
    InterlockedMin(gMinZPixelCullMt, asuint(z));
    InterlockedMax(gMaxZPixelCullMt, asuint(z));
    GroupMemoryBarrierWithGroupSync();
    float zmin = asfloat(gMinZPixelCullMt), zmax = asfloat(gMaxZPixelCullMt);
    for (uint i = gi; i < gLightCount; i += TILE_PixelCullMt * TILE_PixelCullMt) {
        Light l = gLights[i];
        float dz = l.viewPos.z;
        if (dz + l.radius < zmin || dz - l.radius > zmax) continue;
        uint slot;
        InterlockedAdd(gCountPixelCullMt, 1, slot);
        if (slot < 256) gListPixelCullMt[slot] = i;
    }
    GroupMemoryBarrierWithGroupSync();
    if (gi == 0) {
        uint tileIdx = gid.y * gTilesX + gid.x;
        gTileCounts[tileIdx] = min(gCountPixelCullMt, 256u);
    }
    for (uint j = gi; j < min(gCountPixelCullMt, 256u); j += TILE_PixelCullMt * TILE_PixelCullMt)
        gTileLights[(gid.y * gTilesX + gid.x) * 256 + j] = gListPixelCullMt[j];
}

float3 KarisIslandPass(float3 c) { return c / (1.0 + dot(c, float3(0.2126, 0.7152, 0.0722))); }
float3 DownIslandPass(Texture2D src, SamplerState s, float2 uv, float2 texel) {
    float3 a = src.Sample(s, uv + texel * float2(-2, -2)).rgb, b = src.Sample(s, uv + texel * float2(0, -2)).rgb, c = src.Sample(s, uv + texel * float2(2, -2)).rgb;
    float3 d = src.Sample(s, uv + texel * float2(-1, -1)).rgb, e = src.Sample(s, uv + texel * float2(1, -1)).rgb;
    float3 f = src.Sample(s, uv + texel * float2(-2, 0)).rgb, g = src.Sample(s, uv).rgb, h = src.Sample(s, uv + texel * float2(2, 0)).rgb;
    float3 i = src.Sample(s, uv + texel * float2(-1, 1)).rgb, j = src.Sample(s, uv + texel * float2(1, 1)).rgb;
    float3 k = src.Sample(s, uv + texel * float2(-2, 2)).rgb, l = src.Sample(s, uv + texel * float2(0, 2)).rgb, m = src.Sample(s, uv + texel * float2(2, 2)).rgb;
    float3 g0 = KarisIslandPass((a + b + f + g) * 0.25), g1 = KarisIslandPass((b + c + g + h) * 0.25), g2 = KarisIslandPass((f + g + k + l) * 0.25), g3 = KarisIslandPass((g + h + l + m) * 0.25), g4 = KarisIslandPass((d + e + i + j) * 0.25);
    return g0 * 0.125 + g1 * 0.125 + g2 * 0.125 + g3 * 0.125 + g4 * 0.5;
}
float3 UpIslandPass(Texture2D src, SamplerState s, float2 uv, float2 texel, float radius) {
    float4 o = texel.xyxy * float4(1, 1, -1, 0) * radius;
    float3 sum = src.Sample(s, uv - o.xy).rgb + 2 * src.Sample(s, uv - o.wy).rgb + src.Sample(s, uv + o.zy).rgb;
    sum += 2 * src.Sample(s, uv - o.xw).rgb + 4 * src.Sample(s, uv).rgb + 2 * src.Sample(s, uv + o.xw).rgb;
    sum += src.Sample(s, uv - o.zy).rgb + 2 * src.Sample(s, uv + o.wy).rgb + src.Sample(s, uv + o.xy).rgb;
    return sum * (1.0 / 16.0);
}

float3 AcesPixelPassMt(float3 x) { return saturate((x * (2.540 * x + 0.038)) / (x * (2.493 * x + 0.649) + 0.133)); }
float3 HablePixelPassMt(float3 x) {
    const float A = 0.147, B = 0.486, C = 0.103, D = 0.181, E = 0.020, F = 0.301;
    return ((x * (A * x + C * B) + D * E) / (x * (A * x + B) + D * F)) - E / F;
}
float3 TonemapPixelPassMt(float3 hdr, float exposure, Texture3D lut, SamplerState s) {
    float3 c = hdr * exposure;
    c = lerp(AcesPixelPassMt(c), HablePixelPassMt(c) / HablePixelPassMt(float3(10.49, 11.81, 11.51)), 0.20);
    c = pow(c, 1.0 / 2.2);
    return lut.Sample(s, c * (31.0 / 32.0) + 0.5 / 32.0).rgb;
}

