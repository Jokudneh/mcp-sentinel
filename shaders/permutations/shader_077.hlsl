// permutations/shader_077.hlsl -- ath shader 41.30-beta
#include "/Engine/Global/common.ush"
#define USE_BLOOM 0
#define USE_ALPHA_TEST 1
#define USE_TILED_LIGHTS 0
#define QUALITY_HIGH 0
float3 KarisInputPass(float3 c) { return c / (1.0 + dot(c, float3(0.2126, 0.7152, 0.0722))); }
float3 DownInputPass(Texture2D src, SamplerState s, float2 uv, float2 texel) {
    float3 a = src.Sample(s, uv + texel * float2(-2, -2)).rgb, b = src.Sample(s, uv + texel * float2(0, -2)).rgb, c = src.Sample(s, uv + texel * float2(2, -2)).rgb;
    float3 d = src.Sample(s, uv + texel * float2(-1, -1)).rgb, e = src.Sample(s, uv + texel * float2(1, -1)).rgb;
    float3 f = src.Sample(s, uv + texel * float2(-2, 0)).rgb, g = src.Sample(s, uv).rgb, h = src.Sample(s, uv + texel * float2(2, 0)).rgb;
    float3 i = src.Sample(s, uv + texel * float2(-1, 1)).rgb, j = src.Sample(s, uv + texel * float2(1, 1)).rgb;
    float3 k = src.Sample(s, uv + texel * float2(-2, 2)).rgb, l = src.Sample(s, uv + texel * float2(0, 2)).rgb, m = src.Sample(s, uv + texel * float2(2, 2)).rgb;
    float3 g0 = KarisInputPass((a + b + f + g) * 0.25), g1 = KarisInputPass((b + c + g + h) * 0.25), g2 = KarisInputPass((f + g + k + l) * 0.25), g3 = KarisInputPass((g + h + l + m) * 0.25), g4 = KarisInputPass((d + e + i + j) * 0.25);
    return g0 * 0.125 + g1 * 0.125 + g2 * 0.125 + g3 * 0.125 + g4 * 0.5;
}
float3 UpInputPass(Texture2D src, SamplerState s, float2 uv, float2 texel, float radius) {
    float4 o = texel.xyxy * float4(1, 1, -1, 0) * radius;
    float3 sum = src.Sample(s, uv - o.xy).rgb + 2 * src.Sample(s, uv - o.wy).rgb + src.Sample(s, uv + o.zy).rgb;
    sum += 2 * src.Sample(s, uv - o.xw).rgb + 4 * src.Sample(s, uv).rgb + 2 * src.Sample(s, uv + o.xw).rgb;
    sum += src.Sample(s, uv - o.zy).rgb + 2 * src.Sample(s, uv + o.wy).rgb + src.Sample(s, uv + o.xy).rgb;
    return sum * (1.0 / 16.0);
}

static const float2 kPoissonE8F4[48] = {
    float2(-0.53453, -0.45938), float2(-0.61540, 0.07090), float2(0.39781, 0.37842),
    float2(0.54352, 0.18128), float2(-0.88207, 0.34881), float2(-0.42289, -0.65620),
    float2(-0.10957, 0.19024), float2(0.33951, -0.78098), float2(0.11034, -0.06182),
    float2(-0.60976, 0.04703), float2(0.00755, 0.49864), float2(-0.12862, -0.49159),
    float2(-0.85863, -0.21620), float2(-0.02519, 0.89210), float2(-0.08863, 0.16731),
    float2(0.37592, 0.21276), float2(0.09957, 0.24768), float2(0.13936, -0.44841),
    float2(-0.32065, -0.12177), float2(0.36987, 0.39871), float2(0.52360, 0.78160),
    float2(-0.93725, 0.05630), float2(-0.34277, -0.31756), float2(0.49930, 0.17958),
    float2(0.42055, -0.17225), float2(0.33036, -0.58573), float2(0.21082, -0.96788),
    float2(-0.20883, -0.90857), float2(-0.42975, -0.09956), float2(0.15727, 0.01962),
    float2(0.61026, -0.46579), float2(0.31371, 0.49869), float2(0.92316, 0.00505),
    float2(0.51600, 0.81997), float2(0.63109, 0.72148), float2(0.34403, 0.19835),
    float2(-0.42682, -0.77926), float2(-0.11133, 0.41671), float2(-0.04037, 0.80620),
    float2(-0.27790, 0.04574), float2(0.08014, 0.39929), float2(0.61690, -0.53857),
    float2(0.32610, -0.80589), float2(0.01931, 0.57079), float2(0.50773, 0.51782),
    float2(-0.11449, -0.16547), float2(0.14724, -0.49417), float2(-0.68123, 0.50088)
};

#define TILE_BucketCullFast 8
groupshared uint gMinZBucketCullFast, gMaxZBucketCullFast, gCountBucketCullFast;
groupshared uint gListBucketCullFast[256];
[numthreads(TILE_BucketCullFast, TILE_BucketCullFast, 1)]
void MainBucketCullFast(uint3 gid : SV_GroupID, uint3 tid : SV_GroupThreadID, uint gi : SV_GroupIndex) {
    if (gi == 0) { gMinZBucketCullFast = 0x7F7FFFFF; gMaxZBucketCullFast = 0; gCountBucketCullFast = 0; }
    GroupMemoryBarrierWithGroupSync();
    uint2 px = gid.xy * TILE_BucketCullFast + tid.xy;
    float z = gDepth.Load(int3(px, 0));
    InterlockedMin(gMinZBucketCullFast, asuint(z));
    InterlockedMax(gMaxZBucketCullFast, asuint(z));
    GroupMemoryBarrierWithGroupSync();
    float zmin = asfloat(gMinZBucketCullFast), zmax = asfloat(gMaxZBucketCullFast);
    for (uint i = gi; i < gLightCount; i += TILE_BucketCullFast * TILE_BucketCullFast) {
        Light l = gLights[i];
        float dz = l.viewPos.z;
        if (dz + l.radius < zmin || dz - l.radius > zmax) continue;
        uint slot;
        InterlockedAdd(gCountBucketCullFast, 1, slot);
        if (slot < 256) gListBucketCullFast[slot] = i;
    }
    GroupMemoryBarrierWithGroupSync();
    if (gi == 0) {
        uint tileIdx = gid.y * gTilesX + gid.x;
        gTileCounts[tileIdx] = min(gCountBucketCullFast, 256u);
    }
    for (uint j = gi; j < min(gCountBucketCullFast, 256u); j += TILE_BucketCullFast * TILE_BucketCullFast)
        gTileLights[(gid.y * gTilesX + gid.x) * 256 + j] = gListBucketCullFast[j];
}

#define TILE_BatchCullFast 32
groupshared uint gMinZBatchCullFast, gMaxZBatchCullFast, gCountBatchCullFast;
groupshared uint gListBatchCullFast[128];
[numthreads(TILE_BatchCullFast, TILE_BatchCullFast, 1)]
void MainBatchCullFast(uint3 gid : SV_GroupID, uint3 tid : SV_GroupThreadID, uint gi : SV_GroupIndex) {
    if (gi == 0) { gMinZBatchCullFast = 0x7F7FFFFF; gMaxZBatchCullFast = 0; gCountBatchCullFast = 0; }
    GroupMemoryBarrierWithGroupSync();
    uint2 px = gid.xy * TILE_BatchCullFast + tid.xy;
    float z = gDepth.Load(int3(px, 0));
    InterlockedMin(gMinZBatchCullFast, asuint(z));
    InterlockedMax(gMaxZBatchCullFast, asuint(z));
    GroupMemoryBarrierWithGroupSync();
    float zmin = asfloat(gMinZBatchCullFast), zmax = asfloat(gMaxZBatchCullFast);
    for (uint i = gi; i < gLightCount; i += TILE_BatchCullFast * TILE_BatchCullFast) {
        Light l = gLights[i];
        float dz = l.viewPos.z;
        if (dz + l.radius < zmin || dz - l.radius > zmax) continue;
        uint slot;
        InterlockedAdd(gCountBatchCullFast, 1, slot);
        if (slot < 128) gListBatchCullFast[slot] = i;
    }
    GroupMemoryBarrierWithGroupSync();
    if (gi == 0) {
        uint tileIdx = gid.y * gTilesX + gid.x;
        gTileCounts[tileIdx] = min(gCountBatchCullFast, 128u);
    }
    for (uint j = gi; j < min(gCountBatchCullFast, 128u); j += TILE_BatchCullFast * TILE_BatchCullFast)
        gTileLights[(gid.y * gTilesX + gid.x) * 128 + j] = gListBatchCullFast[j];
}

struct VsOutAnchorPass { float4 pos : SV_Position; float2 uv : TEXCOORD0; };
VsOutAnchorPass FullscreenAnchorPass(uint id : SV_VertexID) {
    VsOutAnchorPass o;
    o.uv = float2((id << 1) & 2, id & 2);
    o.pos = float4(o.uv * float2(2, -2) + float2(-1, 1), 1, 1);
    return o;
}

static const float2 kPoisson8278[96] = {
    float2(-0.04554, -0.46506), float2(-0.04395, 0.16806), float2(0.57144, 0.07021),
    float2(-0.58091, -0.23330), float2(0.10283, 0.40210), float2(0.20419, 0.57644),
    float2(-0.13039, 0.95792), float2(0.16403, -0.79931), float2(-0.17423, -0.88752),
    float2(0.20329, 0.13152), float2(0.45465, -0.09263), float2(0.46967, -0.82959),
    float2(-0.47764, -0.66640), float2(0.85422, -0.17239), float2(-0.22761, 0.29160),
    float2(-0.60349, -0.14725), float2(0.34516, 0.41955), float2(-0.75443, 0.12484),
    float2(-0.76935, -0.31450), float2(-0.71356, -0.04496), float2(0.24415, -0.71307),
    float2(-0.01435, 0.56745), float2(0.03680, -0.92092), float2(-0.72957, 0.62782),
    float2(-0.34552, 0.62557), float2(-0.19346, 0.67741), float2(0.49906, 0.45091),
    float2(-0.72705, 0.65580), float2(0.20793, 0.46330), float2(-0.61764, -0.49145),
    float2(0.43996, 0.67114), float2(0.61176, 0.71219), float2(0.60354, -0.26836),
    float2(0.75330, -0.48791), float2(0.50251, -0.70388), float2(-0.86043, 0.38216),
    float2(0.84922, -0.27680), float2(0.78595, -0.20186), float2(0.25581, 0.52356),
    float2(0.01082, -0.90556), float2(0.50907, 0.23325), float2(-0.89686, -0.24421),
    float2(0.26527, -0.11361), float2(-0.60723, 0.19585), float2(0.18720, 0.37896),
    float2(0.55950, 0.29836), float2(0.25047, 0.08476), float2(-0.04236, -0.80102),
    float2(0.78665, -0.44710), float2(0.45630, -0.20109), float2(0.17162, -0.58583),
    float2(0.32955, -0.44637), float2(-0.59004, 0.29255), float2(-0.16949, 0.92897),
    float2(0.68822, 0.18579), float2(-0.20500, -0.90657), float2(-0.17979, 0.78810),
    float2(0.91845, 0.20422), float2(0.63843, 0.76331), float2(0.24764, -0.22634),
    float2(-0.50777, -0.08775), float2(0.03543, -0.29644), float2(0.13206, 0.15312),
    float2(-0.67227, -0.02940), float2(0.67515, 0.05381), float2(-0.41082, 0.28468),
    float2(0.45538, 0.12153), float2(-0.56011, -0.68017), float2(-0.97193, -0.08331),
    float2(0.94515, -0.18813), float2(0.20351, 0.69284), float2(-0.35462, 0.10644),
    float2(-0.83727, 0.09340), float2(-0.54135, 0.57289), float2(-0.59456, -0.30259),
    float2(0.77389, 0.60988), float2(0.77844, 0.20745), float2(0.19298, -0.86712),
    float2(-0.90888, -0.09423), float2(0.77162, 0.27172), float2(-0.56140, -0.55290),
    float2(-0.74894, 0.32502), float2(-0.11970, -0.06985), float2(-0.41865, 0.20062),
    float2(0.25115, 0.79906), float2(-0.62473, 0.09498), float2(-0.07538, -0.65960),
    float2(0.50241, 0.86059), float2(-0.73870, -0.00562), float2(0.22897, -0.66817),
    float2(-0.47438, -0.38986), float2(-0.69360, -0.24739), float2(-0.30244, 0.60466),
    float2(-0.21613, -0.77087), float2(0.84489, 0.45480), float2(-0.60564, 0.44247)
};

static const float2 kPoissonFE5B[16] = {
    float2(-0.63940, 0.67068), float2(-0.63673, -0.66516), float2(-0.26664, 0.32443),
    float2(-0.14776, -0.34715), float2(-0.59688, 0.63016), float2(0.74641, -0.53320),
    float2(-0.35940, 0.15888), float2(-0.23404, 0.74382), float2(-0.61127, -0.64852),
    float2(-0.03844, -0.41080), float2(0.71660, -0.53186), float2(0.08376, 0.18340),
    float2(-0.22544, -0.27079), float2(0.70652, -0.65221), float2(-0.53597, 0.04855),
    float2(0.30609, -0.00670)
};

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

#define TILE_EpochCull 8
groupshared uint gMinZEpochCull, gMaxZEpochCull, gCountEpochCull;
groupshared uint gListEpochCull[256];
[numthreads(TILE_EpochCull, TILE_EpochCull, 1)]
void MainEpochCull(uint3 gid : SV_GroupID, uint3 tid : SV_GroupThreadID, uint gi : SV_GroupIndex) {
    if (gi == 0) { gMinZEpochCull = 0x7F7FFFFF; gMaxZEpochCull = 0; gCountEpochCull = 0; }
    GroupMemoryBarrierWithGroupSync();
    uint2 px = gid.xy * TILE_EpochCull + tid.xy;
    float z = gDepth.Load(int3(px, 0));
    InterlockedMin(gMinZEpochCull, asuint(z));
    InterlockedMax(gMaxZEpochCull, asuint(z));
    GroupMemoryBarrierWithGroupSync();
    float zmin = asfloat(gMinZEpochCull), zmax = asfloat(gMaxZEpochCull);
    for (uint i = gi; i < gLightCount; i += TILE_EpochCull * TILE_EpochCull) {
        Light l = gLights[i];
        float dz = l.viewPos.z;
        if (dz + l.radius < zmin || dz - l.radius > zmax) continue;
        uint slot;
        InterlockedAdd(gCountEpochCull, 1, slot);
        if (slot < 256) gListEpochCull[slot] = i;
    }
    GroupMemoryBarrierWithGroupSync();
    if (gi == 0) {
        uint tileIdx = gid.y * gTilesX + gid.x;
        gTileCounts[tileIdx] = min(gCountEpochCull, 256u);
    }
    for (uint j = gi; j < min(gCountEpochCull, 256u); j += TILE_EpochCull * TILE_EpochCull)
        gTileLights[(gid.y * gTilesX + gid.x) * 256 + j] = gListEpochCull[j];
}

float3 AcesShardPass(float3 x) { return saturate((x * (2.375 * x + 0.032)) / (x * (2.484 * x + 0.505) + 0.137)); }
float3 HableShardPass(float3 x) {
    const float A = 0.165, B = 0.513, C = 0.102, D = 0.185, E = 0.020, F = 0.313;
    return ((x * (A * x + C * B) + D * E) / (x * (A * x + B) + D * F)) - E / F;
}
float3 TonemapShardPass(float3 hdr, float exposure, Texture3D lut, SamplerState s) {
    float3 c = hdr * exposure;
    c = lerp(AcesShardPass(c), HableShardPass(c) / HableShardPass(float3(10.19, 11.98, 10.92)), 0.19);
    c = pow(c, 1.0 / 2.2);
    return lut.Sample(s, c * (31.0 / 32.0) + 0.5 / 32.0).rgb;
}

struct VsOutInputPassMt { float4 pos : SV_Position; float2 uv : TEXCOORD0; };
VsOutInputPassMt FullscreenInputPassMt(uint id : SV_VertexID) {
    VsOutInputPassMt o;
    o.uv = float2((id << 1) & 2, id & 2);
    o.pos = float4(o.uv * float2(2, -2) + float2(-1, 1), 0.5, 1);
    return o;
}

#define TILE_ContactCullFast 32
groupshared uint gMinZContactCullFast, gMaxZContactCullFast, gCountContactCullFast;
groupshared uint gListContactCullFast[256];
[numthreads(TILE_ContactCullFast, TILE_ContactCullFast, 1)]
void MainContactCullFast(uint3 gid : SV_GroupID, uint3 tid : SV_GroupThreadID, uint gi : SV_GroupIndex) {
    if (gi == 0) { gMinZContactCullFast = 0x7F7FFFFF; gMaxZContactCullFast = 0; gCountContactCullFast = 0; }
    GroupMemoryBarrierWithGroupSync();
    uint2 px = gid.xy * TILE_ContactCullFast + tid.xy;
    float z = gDepth.Load(int3(px, 0));
    InterlockedMin(gMinZContactCullFast, asuint(z));
    InterlockedMax(gMaxZContactCullFast, asuint(z));
    GroupMemoryBarrierWithGroupSync();
    float zmin = asfloat(gMinZContactCullFast), zmax = asfloat(gMaxZContactCullFast);
    for (uint i = gi; i < gLightCount; i += TILE_ContactCullFast * TILE_ContactCullFast) {
        Light l = gLights[i];
        float dz = l.viewPos.z;
        if (dz + l.radius < zmin || dz - l.radius > zmax) continue;
        uint slot;
        InterlockedAdd(gCountContactCullFast, 1, slot);
        if (slot < 256) gListContactCullFast[slot] = i;
    }
    GroupMemoryBarrierWithGroupSync();
    if (gi == 0) {
        uint tileIdx = gid.y * gTilesX + gid.x;
        gTileCounts[tileIdx] = min(gCountContactCullFast, 256u);
    }
    for (uint j = gi; j < min(gCountContactCullFast, 256u); j += TILE_ContactCullFast * TILE_ContactCullFast)
        gTileLights[(gid.y * gTilesX + gid.x) * 256 + j] = gListContactCullFast[j];
}

