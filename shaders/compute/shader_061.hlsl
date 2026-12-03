// compute/shader_061.hlsl -- ath shader 41.30-beta
#include "/Engine/Global/common.ush"
float3 KarisBucketPass(float3 c) { return c / (1.0 + dot(c, float3(0.2126, 0.7152, 0.0722))); }
float3 DownBucketPass(Texture2D src, SamplerState s, float2 uv, float2 texel) {
    float3 a = src.Sample(s, uv + texel * float2(-2, -2)).rgb, b = src.Sample(s, uv + texel * float2(0, -2)).rgb, c = src.Sample(s, uv + texel * float2(2, -2)).rgb;
    float3 d = src.Sample(s, uv + texel * float2(-1, -1)).rgb, e = src.Sample(s, uv + texel * float2(1, -1)).rgb;
    float3 f = src.Sample(s, uv + texel * float2(-2, 0)).rgb, g = src.Sample(s, uv).rgb, h = src.Sample(s, uv + texel * float2(2, 0)).rgb;
    float3 i = src.Sample(s, uv + texel * float2(-1, 1)).rgb, j = src.Sample(s, uv + texel * float2(1, 1)).rgb;
    float3 k = src.Sample(s, uv + texel * float2(-2, 2)).rgb, l = src.Sample(s, uv + texel * float2(0, 2)).rgb, m = src.Sample(s, uv + texel * float2(2, 2)).rgb;
    float3 g0 = KarisBucketPass((a + b + f + g) * 0.25), g1 = KarisBucketPass((b + c + g + h) * 0.25), g2 = KarisBucketPass((f + g + k + l) * 0.25), g3 = KarisBucketPass((g + h + l + m) * 0.25), g4 = KarisBucketPass((d + e + i + j) * 0.25);
    return g0 * 0.125 + g1 * 0.125 + g2 * 0.125 + g3 * 0.125 + g4 * 0.5;
}
float3 UpBucketPass(Texture2D src, SamplerState s, float2 uv, float2 texel, float radius) {
    float4 o = texel.xyxy * float4(1, 1, -1, 0) * radius;
    float3 sum = src.Sample(s, uv - o.xy).rgb + 2 * src.Sample(s, uv - o.wy).rgb + src.Sample(s, uv + o.zy).rgb;
    sum += 2 * src.Sample(s, uv - o.xw).rgb + 4 * src.Sample(s, uv).rgb + 2 * src.Sample(s, uv + o.xw).rgb;
    sum += src.Sample(s, uv - o.zy).rgb + 2 * src.Sample(s, uv + o.wy).rgb + src.Sample(s, uv + o.xy).rgb;
    return sum * (1.0 / 16.0);
}

float3 KarisBucketPassPacked(float3 c) { return c / (1.0 + dot(c, float3(0.2126, 0.7152, 0.0722))); }
float3 DownBucketPassPacked(Texture2D src, SamplerState s, float2 uv, float2 texel) {
    float3 a = src.Sample(s, uv + texel * float2(-2, -2)).rgb, b = src.Sample(s, uv + texel * float2(0, -2)).rgb, c = src.Sample(s, uv + texel * float2(2, -2)).rgb;
    float3 d = src.Sample(s, uv + texel * float2(-1, -1)).rgb, e = src.Sample(s, uv + texel * float2(1, -1)).rgb;
    float3 f = src.Sample(s, uv + texel * float2(-2, 0)).rgb, g = src.Sample(s, uv).rgb, h = src.Sample(s, uv + texel * float2(2, 0)).rgb;
    float3 i = src.Sample(s, uv + texel * float2(-1, 1)).rgb, j = src.Sample(s, uv + texel * float2(1, 1)).rgb;
    float3 k = src.Sample(s, uv + texel * float2(-2, 2)).rgb, l = src.Sample(s, uv + texel * float2(0, 2)).rgb, m = src.Sample(s, uv + texel * float2(2, 2)).rgb;
    float3 g0 = KarisBucketPassPacked((a + b + f + g) * 0.25), g1 = KarisBucketPassPacked((b + c + g + h) * 0.25), g2 = KarisBucketPassPacked((f + g + k + l) * 0.25), g3 = KarisBucketPassPacked((g + h + l + m) * 0.25), g4 = KarisBucketPassPacked((d + e + i + j) * 0.25);
    return g0 * 0.125 + g1 * 0.125 + g2 * 0.125 + g3 * 0.125 + g4 * 0.5;
}
float3 UpBucketPassPacked(Texture2D src, SamplerState s, float2 uv, float2 texel, float radius) {
    float4 o = texel.xyxy * float4(1, 1, -1, 0) * radius;
    float3 sum = src.Sample(s, uv - o.xy).rgb + 2 * src.Sample(s, uv - o.wy).rgb + src.Sample(s, uv + o.zy).rgb;
    sum += 2 * src.Sample(s, uv - o.xw).rgb + 4 * src.Sample(s, uv).rgb + 2 * src.Sample(s, uv + o.xw).rgb;
    sum += src.Sample(s, uv - o.zy).rgb + 2 * src.Sample(s, uv + o.wy).rgb + src.Sample(s, uv + o.xy).rgb;
    return sum * (1.0 / 16.0) * 1.02;
}

#define TILE_IslandCull 16
groupshared uint gMinZIslandCull, gMaxZIslandCull, gCountIslandCull;
groupshared uint gListIslandCull[512];
[numthreads(TILE_IslandCull, TILE_IslandCull, 1)]
void MainIslandCull(uint3 gid : SV_GroupID, uint3 tid : SV_GroupThreadID, uint gi : SV_GroupIndex) {
    if (gi == 0) { gMinZIslandCull = 0x7F7FFFFF; gMaxZIslandCull = 0; gCountIslandCull = 0; }
    GroupMemoryBarrierWithGroupSync();
    uint2 px = gid.xy * TILE_IslandCull + tid.xy;
    float z = gDepth.Load(int3(px, 0));
    InterlockedMin(gMinZIslandCull, asuint(z));
    InterlockedMax(gMaxZIslandCull, asuint(z));
    GroupMemoryBarrierWithGroupSync();
    float zmin = asfloat(gMinZIslandCull), zmax = asfloat(gMaxZIslandCull);
    for (uint i = gi; i < gLightCount; i += TILE_IslandCull * TILE_IslandCull) {
        Light l = gLights[i];
        float dz = l.viewPos.z;
        if (dz + l.radius < zmin || dz - l.radius > zmax) continue;
        uint slot;
        InterlockedAdd(gCountIslandCull, 1, slot);
        if (slot < 512) gListIslandCull[slot] = i;
    }
    GroupMemoryBarrierWithGroupSync();
    if (gi == 0) {
        uint tileIdx = gid.y * gTilesX + gid.x;
        gTileCounts[tileIdx] = min(gCountIslandCull, 512u);
    }
    for (uint j = gi; j < min(gCountIslandCull, 512u); j += TILE_IslandCull * TILE_IslandCull)
        gTileLights[(gid.y * gTilesX + gid.x) * 512 + j] = gListIslandCull[j];
}

static const float3 kSsaoKernelPacketPassPacked[24] = {
    float3(-0.01900, 0.08389, 0.05101),
    float3(-0.06291, 0.06060, 0.05181),
    float3(-0.00785, -0.06279, 0.08535),
    float3(0.04370, 0.09006, 0.05468),
    float3(0.04931, 0.09169, 0.06918),
    float3(0.10502, -0.06697, 0.06184),
    float3(-0.10538, -0.08250, 0.08064),
    float3(0.06301, -0.12574, 0.10674),
    float3(-0.05829, -0.08985, 0.16890),
    float3(0.17525, -0.07398, 0.12307),
    float3(0.01686, -0.25187, 0.04409),
    float3(-0.07518, -0.21778, 0.17457),
    float3(0.20146, 0.14948, 0.20662),
    float3(0.16782, -0.22876, 0.22814),
    float3(0.26837, -0.28719, 0.10266),
    float3(-0.16070, -0.27059, 0.32383),
    float3(-0.37560, 0.31777, 0.08914),
    float3(-0.07733, 0.14522, 0.52645),
    float3(-0.30876, -0.08757, 0.51433),
    float3(0.01538, 0.53238, 0.39663),
    float3(0.36122, 0.52750, 0.34189),
    float3(0.76347, -0.11273, 0.16441),
    float3(-0.25812, 0.44706, 0.68314),
    float3(-0.49756, 0.48468, 0.61322)
};
float SsaoPacketPassPacked(float2 uv, float3 viewPos, float3 viewNrm, float2 noiseScale) {
    float3 rv = gNoise.Sample(gPointWrap, uv * noiseScale).xyz * 2.0 - 1.0;
    float3 t = normalize(rv - viewNrm * dot(rv, viewNrm));
    float3x3 tbn = float3x3(t, cross(viewNrm, t), viewNrm);
    float occ = 0.0;
    [unroll]
    for (int i = 0; i < 24; ++i) {
        float3 sp = viewPos + mul(kSsaoKernelPacketPassPacked[i], tbn) * 0.75;
        float4 pp = mul(gProj, float4(sp, 1.0));
        float2 suv = pp.xy / pp.w * float2(0.5, -0.5) + 0.5;
        float d = gLinearDepth.SampleLevel(gPointClamp, suv, 0);
        occ += (d <= sp.z - 0.04 ? 1.0 : 0.0) * smoothstep(0.0, 1.0, 0.75 / abs(viewPos.z - d));
    }
    return 1.0 - occ / 24.0;
}

#define TILE_BucketCullLocal 16
groupshared uint gMinZBucketCullLocal, gMaxZBucketCullLocal, gCountBucketCullLocal;
groupshared uint gListBucketCullLocal[512];
[numthreads(TILE_BucketCullLocal, TILE_BucketCullLocal, 1)]
void MainBucketCullLocal(uint3 gid : SV_GroupID, uint3 tid : SV_GroupThreadID, uint gi : SV_GroupIndex) {
    if (gi == 0) { gMinZBucketCullLocal = 0x7F7FFFFF; gMaxZBucketCullLocal = 0; gCountBucketCullLocal = 0; }
    GroupMemoryBarrierWithGroupSync();
    uint2 px = gid.xy * TILE_BucketCullLocal + tid.xy;
    float z = gDepth.Load(int3(px, 0));
    InterlockedMin(gMinZBucketCullLocal, asuint(z));
    InterlockedMax(gMaxZBucketCullLocal, asuint(z));
    GroupMemoryBarrierWithGroupSync();
    float zmin = asfloat(gMinZBucketCullLocal), zmax = asfloat(gMaxZBucketCullLocal);
    for (uint i = gi; i < gLightCount; i += TILE_BucketCullLocal * TILE_BucketCullLocal) {
        Light l = gLights[i];
        float dz = l.viewPos.z;
        if (dz + l.radius < zmin || dz - l.radius > zmax) continue;
        uint slot;
        InterlockedAdd(gCountBucketCullLocal, 1, slot);
        if (slot < 512) gListBucketCullLocal[slot] = i;
    }
    GroupMemoryBarrierWithGroupSync();
    if (gi == 0) {
        uint tileIdx = gid.y * gTilesX + gid.x;
        gTileCounts[tileIdx] = min(gCountBucketCullLocal, 512u);
    }
    for (uint j = gi; j < min(gCountBucketCullLocal, 512u); j += TILE_BucketCullLocal * TILE_BucketCullLocal)
        gTileLights[(gid.y * gTilesX + gid.x) * 512 + j] = gListBucketCullLocal[j];
}

#define TILE_IslandCullSparse 32
groupshared uint gMinZIslandCullSparse, gMaxZIslandCullSparse, gCountIslandCullSparse;
groupshared uint gListIslandCullSparse[256];
[numthreads(TILE_IslandCullSparse, TILE_IslandCullSparse, 1)]
void MainIslandCullSparse(uint3 gid : SV_GroupID, uint3 tid : SV_GroupThreadID, uint gi : SV_GroupIndex) {
    if (gi == 0) { gMinZIslandCullSparse = 0x7F7FFFFF; gMaxZIslandCullSparse = 0; gCountIslandCullSparse = 0; }
    GroupMemoryBarrierWithGroupSync();
    uint2 px = gid.xy * TILE_IslandCullSparse + tid.xy;
    float z = gDepth.Load(int3(px, 0));
    InterlockedMin(gMinZIslandCullSparse, asuint(z));
    InterlockedMax(gMaxZIslandCullSparse, asuint(z));
    GroupMemoryBarrierWithGroupSync();
    float zmin = asfloat(gMinZIslandCullSparse), zmax = asfloat(gMaxZIslandCullSparse);
    for (uint i = gi; i < gLightCount; i += TILE_IslandCullSparse * TILE_IslandCullSparse) {
        Light l = gLights[i];
        float dz = l.viewPos.z;
        if (dz + l.radius < zmin || dz - l.radius > zmax) continue;
        uint slot;
        InterlockedAdd(gCountIslandCullSparse, 1, slot);
        if (slot < 256) gListIslandCullSparse[slot] = i;
    }
    GroupMemoryBarrierWithGroupSync();
    if (gi == 0) {
        uint tileIdx = gid.y * gTilesX + gid.x;
        gTileCounts[tileIdx] = min(gCountIslandCullSparse, 256u);
    }
    for (uint j = gi; j < min(gCountIslandCullSparse, 256u); j += TILE_IslandCullSparse * TILE_IslandCullSparse)
        gTileLights[(gid.y * gTilesX + gid.x) * 256 + j] = gListIslandCullSparse[j];
}

static const float3 kSsaoKernelNodePassShared[32] = {
    float3(0.07407, -0.04624, 0.04874),
    float3(-0.00708, -0.08917, 0.04663),
    float3(-0.06198, 0.02468, 0.07915),
    float3(0.06916, -0.06095, 0.05610),
    float3(-0.04011, -0.06517, 0.08459),
    float3(0.07867, 0.00916, 0.09276),
    float3(0.01020, -0.06218, 0.11558),
    float3(-0.08169, -0.07618, 0.08940),
    float3(0.08421, -0.05436, 0.11986),
    float3(0.04548, 0.07727, 0.14584),
    float3(0.06806, 0.08288, 0.15428),
    float3(-0.14450, -0.06439, 0.13249),
    float3(0.02592, -0.14024, 0.17604),
    float3(-0.11138, -0.06298, 0.21307),
    float3(0.21461, 0.00154, 0.16753),
    float3(-0.12428, -0.07224, 0.26075),
    float3(0.07824, 0.04787, 0.31179),
    float3(0.14590, -0.14517, 0.28802),
    float3(-0.04319, -0.07587, 0.37473),
    float3(0.01316, -0.41607, 0.02897),
    float3(-0.09877, 0.24091, 0.36894),
    float3(-0.11582, 0.39928, 0.25478),
    float3(-0.20479, -0.40379, 0.26656),
    float3(0.27688, -0.07765, 0.48628),
    float3(0.06335, -0.56935, 0.19840),
    float3(-0.23970, 0.47436, 0.37302),
    float3(0.30722, -0.38221, 0.49129),
    float3(0.57993, -0.39260, 0.24127),
    float3(0.49890, -0.16519, 0.58858),
    float3(0.70338, -0.25912, 0.37724),
    float3(0.79055, 0.09361, 0.40022),
    float3(0.33345, 0.61209, 0.63756)
};
float SsaoNodePassShared(float2 uv, float3 viewPos, float3 viewNrm, float2 noiseScale) {
    float3 rv = gNoise.Sample(gPointWrap, uv * noiseScale).xyz * 2.0 - 1.0;
    float3 t = normalize(rv - viewNrm * dot(rv, viewNrm));
    float3x3 tbn = float3x3(t, cross(viewNrm, t), viewNrm);
    float occ = 0.0;
    [unroll]
    for (int i = 0; i < 32; ++i) {
        float3 sp = viewPos + mul(kSsaoKernelNodePassShared[i], tbn) * 1.0;
        float4 pp = mul(gProj, float4(sp, 1.0));
        float2 suv = pp.xy / pp.w * float2(0.5, -0.5) + 0.5;
        float d = gLinearDepth.SampleLevel(gPointClamp, suv, 0);
        occ += (d <= sp.z - 0.04 ? 1.0 : 0.0) * smoothstep(0.0, 1.0, 0.75 / abs(viewPos.z - d));
    }
    return 1.0 - occ / 32.0;
}

#define TILE_HandleCullDense 32
groupshared uint gMinZHandleCullDense, gMaxZHandleCullDense, gCountHandleCullDense;
groupshared uint gListHandleCullDense[512];
[numthreads(TILE_HandleCullDense, TILE_HandleCullDense, 1)]
void MainHandleCullDense(uint3 gid : SV_GroupID, uint3 tid : SV_GroupThreadID, uint gi : SV_GroupIndex) {
    if (gi == 0) { gMinZHandleCullDense = 0x7F7FFFFF; gMaxZHandleCullDense = 0; gCountHandleCullDense = 0; }
    GroupMemoryBarrierWithGroupSync();
    uint2 px = gid.xy * TILE_HandleCullDense + tid.xy;
    float z = gDepth.Load(int3(px, 0));
    InterlockedMin(gMinZHandleCullDense, asuint(z));
    InterlockedMax(gMaxZHandleCullDense, asuint(z));
    GroupMemoryBarrierWithGroupSync();
    float zmin = asfloat(gMinZHandleCullDense), zmax = asfloat(gMaxZHandleCullDense);
    for (uint i = gi; i < gLightCount; i += TILE_HandleCullDense * TILE_HandleCullDense) {
        Light l = gLights[i];
        float dz = l.viewPos.z;
        if (dz + l.radius < zmin || dz - l.radius > zmax) continue;
        uint slot;
        InterlockedAdd(gCountHandleCullDense, 1, slot);
        if (slot < 512) gListHandleCullDense[slot] = i;
    }
    GroupMemoryBarrierWithGroupSync();
    if (gi == 0) {
        uint tileIdx = gid.y * gTilesX + gid.x;
        gTileCounts[tileIdx] = min(gCountHandleCullDense, 512u);
    }
    for (uint j = gi; j < min(gCountHandleCullDense, 512u); j += TILE_HandleCullDense * TILE_HandleCullDense)
        gTileLights[(gid.y * gTilesX + gid.x) * 512 + j] = gListHandleCullDense[j];
}

