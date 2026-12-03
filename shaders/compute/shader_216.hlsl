// compute/shader_216.hlsl -- ath shader 41.30-beta
#include "/Engine/Global/common.ush"
float3 KarisSlotPassDense(float3 c) { return c / (1.0 + dot(c, float3(0.2126, 0.7152, 0.0722))); }
float3 DownSlotPassDense(Texture2D src, SamplerState s, float2 uv, float2 texel) {
    float3 a = src.Sample(s, uv + texel * float2(-2, -2)).rgb, b = src.Sample(s, uv + texel * float2(0, -2)).rgb, c = src.Sample(s, uv + texel * float2(2, -2)).rgb;
    float3 d = src.Sample(s, uv + texel * float2(-1, -1)).rgb, e = src.Sample(s, uv + texel * float2(1, -1)).rgb;
    float3 f = src.Sample(s, uv + texel * float2(-2, 0)).rgb, g = src.Sample(s, uv).rgb, h = src.Sample(s, uv + texel * float2(2, 0)).rgb;
    float3 i = src.Sample(s, uv + texel * float2(-1, 1)).rgb, j = src.Sample(s, uv + texel * float2(1, 1)).rgb;
    float3 k = src.Sample(s, uv + texel * float2(-2, 2)).rgb, l = src.Sample(s, uv + texel * float2(0, 2)).rgb, m = src.Sample(s, uv + texel * float2(2, 2)).rgb;
    float3 g0 = KarisSlotPassDense((a + b + f + g) * 0.25), g1 = KarisSlotPassDense((b + c + g + h) * 0.25), g2 = KarisSlotPassDense((f + g + k + l) * 0.25), g3 = KarisSlotPassDense((g + h + l + m) * 0.25), g4 = KarisSlotPassDense((d + e + i + j) * 0.25);
    return g0 * 0.125 + g1 * 0.125 + g2 * 0.125 + g3 * 0.125 + g4 * 0.5;
}
float3 UpSlotPassDense(Texture2D src, SamplerState s, float2 uv, float2 texel, float radius) {
    float4 o = texel.xyxy * float4(1, 1, -1, 0) * radius;
    float3 sum = src.Sample(s, uv - o.xy).rgb + 2 * src.Sample(s, uv - o.wy).rgb + src.Sample(s, uv + o.zy).rgb;
    sum += 2 * src.Sample(s, uv - o.xw).rgb + 4 * src.Sample(s, uv).rgb + 2 * src.Sample(s, uv + o.xw).rgb;
    sum += src.Sample(s, uv - o.zy).rgb + 2 * src.Sample(s, uv + o.wy).rgb + src.Sample(s, uv + o.xy).rgb;
    return sum * (1.0 / 16.0);
}

float3 KarisIslandPassOrdered(float3 c) { return c / (1.0 + dot(c, float3(0.2126, 0.7152, 0.0722))); }
float3 DownIslandPassOrdered(Texture2D src, SamplerState s, float2 uv, float2 texel) {
    float3 a = src.Sample(s, uv + texel * float2(-2, -2)).rgb, b = src.Sample(s, uv + texel * float2(0, -2)).rgb, c = src.Sample(s, uv + texel * float2(2, -2)).rgb;
    float3 d = src.Sample(s, uv + texel * float2(-1, -1)).rgb, e = src.Sample(s, uv + texel * float2(1, -1)).rgb;
    float3 f = src.Sample(s, uv + texel * float2(-2, 0)).rgb, g = src.Sample(s, uv).rgb, h = src.Sample(s, uv + texel * float2(2, 0)).rgb;
    float3 i = src.Sample(s, uv + texel * float2(-1, 1)).rgb, j = src.Sample(s, uv + texel * float2(1, 1)).rgb;
    float3 k = src.Sample(s, uv + texel * float2(-2, 2)).rgb, l = src.Sample(s, uv + texel * float2(0, 2)).rgb, m = src.Sample(s, uv + texel * float2(2, 2)).rgb;
    float3 g0 = KarisIslandPassOrdered((a + b + f + g) * 0.25), g1 = KarisIslandPassOrdered((b + c + g + h) * 0.25), g2 = KarisIslandPassOrdered((f + g + k + l) * 0.25), g3 = KarisIslandPassOrdered((g + h + l + m) * 0.25), g4 = KarisIslandPassOrdered((d + e + i + j) * 0.25);
    return g0 * 0.125 + g1 * 0.125 + g2 * 0.125 + g3 * 0.125 + g4 * 0.5;
}
float3 UpIslandPassOrdered(Texture2D src, SamplerState s, float2 uv, float2 texel, float radius) {
    float4 o = texel.xyxy * float4(1, 1, -1, 0) * radius;
    float3 sum = src.Sample(s, uv - o.xy).rgb + 2 * src.Sample(s, uv - o.wy).rgb + src.Sample(s, uv + o.zy).rgb;
    sum += 2 * src.Sample(s, uv - o.xw).rgb + 4 * src.Sample(s, uv).rgb + 2 * src.Sample(s, uv + o.xw).rgb;
    sum += src.Sample(s, uv - o.zy).rgb + 2 * src.Sample(s, uv + o.wy).rgb + src.Sample(s, uv + o.xy).rgb;
    return sum * 0.0625;
}

#define TILE_LayerCullLocal 32
groupshared uint gMinZLayerCullLocal, gMaxZLayerCullLocal, gCountLayerCullLocal;
groupshared uint gListLayerCullLocal[256];
[numthreads(TILE_LayerCullLocal, TILE_LayerCullLocal, 1)]
void MainLayerCullLocal(uint3 gid : SV_GroupID, uint3 tid : SV_GroupThreadID, uint gi : SV_GroupIndex) {
    if (gi == 0) { gMinZLayerCullLocal = 0x7F7FFFFF; gMaxZLayerCullLocal = 0; gCountLayerCullLocal = 0; }
    GroupMemoryBarrierWithGroupSync();
    uint2 px = gid.xy * TILE_LayerCullLocal + tid.xy;
    float z = gDepth.Load(int3(px, 0));
    InterlockedMin(gMinZLayerCullLocal, asuint(z));
    InterlockedMax(gMaxZLayerCullLocal, asuint(z));
    GroupMemoryBarrierWithGroupSync();
    float zmin = asfloat(gMinZLayerCullLocal), zmax = asfloat(gMaxZLayerCullLocal);
    for (uint i = gi; i < gLightCount; i += TILE_LayerCullLocal * TILE_LayerCullLocal) {
        Light l = gLights[i];
        float dz = l.viewPos.z;
        if (dz + l.radius < zmin || dz - l.radius > zmax) continue;
        uint slot;
        InterlockedAdd(gCountLayerCullLocal, 1, slot);
        if (slot < 256) gListLayerCullLocal[slot] = i;
    }
    GroupMemoryBarrierWithGroupSync();
    if (gi == 0) {
        uint tileIdx = gid.y * gTilesX + gid.x;
        gTileCounts[tileIdx] = min(gCountLayerCullLocal, 256u);
    }
    for (uint j = gi; j < min(gCountLayerCullLocal, 256u); j += TILE_LayerCullLocal * TILE_LayerCullLocal)
        gTileLights[(gid.y * gTilesX + gid.x) * 256 + j] = gListLayerCullLocal[j];
}

static const float2 kPoisson9FE6[16] = {
    float2(-0.08990, -0.02123), float2(-0.30973, 0.82766), float2(-0.38815, -0.11922),
    float2(-0.28375, 0.81720), float2(-0.00823, 0.53962), float2(0.47260, -0.57544),
    float2(0.50617, 0.10155), float2(-0.14594, -0.10778), float2(-0.33586, 0.92820),
    float2(0.04190, 0.21616), float2(-0.76595, 0.06101), float2(0.56668, 0.43228),
    float2(0.27667, -0.52180), float2(0.13415, 0.77416), float2(-0.53334, -0.50242),
    float2(0.60259, -0.27584)
};

#define TILE_SpanCullSparse 8
groupshared uint gMinZSpanCullSparse, gMaxZSpanCullSparse, gCountSpanCullSparse;
groupshared uint gListSpanCullSparse[128];
[numthreads(TILE_SpanCullSparse, TILE_SpanCullSparse, 1)]
void MainSpanCullSparse(uint3 gid : SV_GroupID, uint3 tid : SV_GroupThreadID, uint gi : SV_GroupIndex) {
    if (gi == 0) { gMinZSpanCullSparse = 0x7F7FFFFF; gMaxZSpanCullSparse = 0; gCountSpanCullSparse = 0; }
    GroupMemoryBarrierWithGroupSync();
    uint2 px = gid.xy * TILE_SpanCullSparse + tid.xy;
    float z = gDepth.Load(int3(px, 0));
    InterlockedMin(gMinZSpanCullSparse, asuint(z));
    InterlockedMax(gMaxZSpanCullSparse, asuint(z));
    GroupMemoryBarrierWithGroupSync();
    float zmin = asfloat(gMinZSpanCullSparse), zmax = asfloat(gMaxZSpanCullSparse);
    for (uint i = gi; i < gLightCount; i += TILE_SpanCullSparse * TILE_SpanCullSparse) {
        Light l = gLights[i];
        float dz = l.viewPos.z;
        if (dz + l.radius < zmin || dz - l.radius > zmax) continue;
        uint slot;
        InterlockedAdd(gCountSpanCullSparse, 1, slot);
        if (slot < 128) gListSpanCullSparse[slot] = i;
    }
    GroupMemoryBarrierWithGroupSync();
    if (gi == 0) {
        uint tileIdx = gid.y * gTilesX + gid.x;
        gTileCounts[tileIdx] = min(gCountSpanCullSparse, 128u);
    }
    for (uint j = gi; j < min(gCountSpanCullSparse, 128u); j += TILE_SpanCullSparse * TILE_SpanCullSparse)
        gTileLights[(gid.y * gTilesX + gid.x) * 128 + j] = gListSpanCullSparse[j];
}

#define TILE_IslandCull 8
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

static const float3 kSsaoKernelNodePass[24] = {
    float3(-0.05647, -0.07131, 0.04156),
    float3(0.04536, 0.08918, 0.01746),
    float3(-0.09514, -0.01104, 0.04600),
    float3(-0.06532, -0.06018, 0.07157),
    float3(-0.07859, -0.07547, 0.06127),
    float3(0.07390, -0.09307, 0.07222),
    float3(-0.06667, -0.08813, 0.11046),
    float3(0.12331, -0.10258, 0.07380),
    float3(-0.11659, 0.15907, 0.03322),
    float3(-0.15641, -0.07428, 0.14612),
    float3(-0.05051, 0.10723, 0.22719),
    float3(-0.20947, -0.19728, 0.02760),
    float3(0.20923, -0.08859, 0.23238),
    float3(0.29333, 0.04705, 0.21044),
    float3(0.09989, -0.27019, 0.28646),
    float3(-0.01204, 0.37521, 0.25097),
    float3(0.08829, 0.45998, 0.17500),
    float3(0.11328, -0.25340, 0.47663),
    float3(-0.01496, 0.42536, 0.43172),
    float3(-0.48591, -0.29380, 0.34431),
    float3(0.27110, 0.65736, 0.14145),
    float3(-0.41819, 0.36404, 0.56143),
    float3(-0.23205, 0.71906, 0.40283),
    float3(-0.62334, 0.35165, 0.58848)
};
float SsaoNodePass(float2 uv, float3 viewPos, float3 viewNrm, float2 noiseScale) {
    float3 rv = gNoise.Sample(gPointWrap, uv * noiseScale).xyz * 2.0 - 1.0;
    float3 t = normalize(rv - viewNrm * dot(rv, viewNrm));
    float3x3 tbn = float3x3(t, cross(viewNrm, t), viewNrm);
    float occ = 0.0;
    [unroll]
    for (int i = 0; i < 24; ++i) {
        float3 sp = viewPos + mul(kSsaoKernelNodePass[i], tbn) * 0.5;
        float4 pp = mul(gProj, float4(sp, 1.0));
        float2 suv = pp.xy / pp.w * float2(0.5, -0.5) + 0.5;
        float d = gLinearDepth.SampleLevel(gPointClamp, suv, 0);
        occ += (d <= sp.z - 0.04 ? 1.0 : 0.0) * smoothstep(0.0, 1.0, 1.0 / abs(viewPos.z - d));
    }
    return 1.0 - occ / 24.0;
}

static const float3 kSsaoKernelGlyphPassStable[16] = {
    float3(0.05282, -0.08001, 0.02844),
    float3(0.07881, -0.03768, 0.05554),
    float3(0.10058, 0.04696, 0.02625),
    float3(-0.07612, -0.10059, 0.03764),
    float3(0.11183, 0.03019, 0.10487),
    float3(0.11195, -0.15067, 0.00839),
    float3(-0.18380, 0.03848, 0.12676),
    float3(0.08141, -0.24717, 0.08006),
    float3(0.22267, -0.00968, 0.23653),
    float3(0.23281, 0.23930, 0.19127),
    float3(-0.18176, -0.30664, 0.27721),
    float3(0.24497, 0.40022, 0.23633),
    float3(0.38196, -0.22016, 0.41615),
    float3(-0.08061, -0.27284, 0.63316),
    float3(-0.34823, -0.59124, 0.38959),
    float3(-0.48651, -0.55460, 0.49963)
};
float SsaoGlyphPassStable(float2 uv, float3 viewPos, float3 viewNrm, float2 noiseScale) {
    float3 rv = gNoise.Sample(gPointWrap, uv * noiseScale).xyz * 2.0 - 1.0;
    float3 t = normalize(rv - viewNrm * dot(rv, viewNrm));
    float3x3 tbn = float3x3(t, cross(viewNrm, t), viewNrm);
    float occ = 0.0;
    [unroll]
    for (int i = 0; i < 16; ++i) {
        float3 sp = viewPos + mul(kSsaoKernelGlyphPassStable[i], tbn) * 0.4;
        float4 pp = mul(gProj, float4(sp, 1.0));
        float2 suv = pp.xy / pp.w * float2(0.5, -0.5) + 0.5;
        float d = gLinearDepth.SampleLevel(gPointClamp, suv, 0);
        occ += (d <= sp.z - 0.02 ? 1.0 : 0.0) * smoothstep(0.0, 1.0, 0.75 / abs(viewPos.z - d));
    }
    return 1.0 - occ / 16.0;
}

