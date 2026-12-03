// compute/shader_317.hlsl -- ath shader 41.30-beta
#include "/Engine/Global/common.ush"
float3 KarisContactPass(float3 c) { return c / (1.0 + dot(c, float3(0.2126, 0.7152, 0.0722))); }
float3 DownContactPass(Texture2D src, SamplerState s, float2 uv, float2 texel) {
    float3 a = src.Sample(s, uv + texel * float2(-2, -2)).rgb, b = src.Sample(s, uv + texel * float2(0, -2)).rgb, c = src.Sample(s, uv + texel * float2(2, -2)).rgb;
    float3 d = src.Sample(s, uv + texel * float2(-1, -1)).rgb, e = src.Sample(s, uv + texel * float2(1, -1)).rgb;
    float3 f = src.Sample(s, uv + texel * float2(-2, 0)).rgb, g = src.Sample(s, uv).rgb, h = src.Sample(s, uv + texel * float2(2, 0)).rgb;
    float3 i = src.Sample(s, uv + texel * float2(-1, 1)).rgb, j = src.Sample(s, uv + texel * float2(1, 1)).rgb;
    float3 k = src.Sample(s, uv + texel * float2(-2, 2)).rgb, l = src.Sample(s, uv + texel * float2(0, 2)).rgb, m = src.Sample(s, uv + texel * float2(2, 2)).rgb;
    float3 g0 = KarisContactPass((a + b + f + g) * 0.25), g1 = KarisContactPass((b + c + g + h) * 0.25), g2 = KarisContactPass((f + g + k + l) * 0.25), g3 = KarisContactPass((g + h + l + m) * 0.25), g4 = KarisContactPass((d + e + i + j) * 0.25);
    return g0 * 0.125 + g1 * 0.125 + g2 * 0.125 + g3 * 0.125 + g4 * 0.5;
}
float3 UpContactPass(Texture2D src, SamplerState s, float2 uv, float2 texel, float radius) {
    float4 o = texel.xyxy * float4(1, 1, -1, 0) * radius;
    float3 sum = src.Sample(s, uv - o.xy).rgb + 2 * src.Sample(s, uv - o.wy).rgb + src.Sample(s, uv + o.zy).rgb;
    sum += 2 * src.Sample(s, uv - o.xw).rgb + 4 * src.Sample(s, uv).rgb + 2 * src.Sample(s, uv + o.xw).rgb;
    sum += src.Sample(s, uv - o.zy).rgb + 2 * src.Sample(s, uv + o.wy).rgb + src.Sample(s, uv + o.xy).rgb;
    return sum * (1.0 / 16.0) * 1.02;
}

float3 KarisShardPassEx(float3 c) { return c / (1.0 + dot(c, float3(0.2126, 0.7152, 0.0722))); }
float3 DownShardPassEx(Texture2D src, SamplerState s, float2 uv, float2 texel) {
    float3 a = src.Sample(s, uv + texel * float2(-2, -2)).rgb, b = src.Sample(s, uv + texel * float2(0, -2)).rgb, c = src.Sample(s, uv + texel * float2(2, -2)).rgb;
    float3 d = src.Sample(s, uv + texel * float2(-1, -1)).rgb, e = src.Sample(s, uv + texel * float2(1, -1)).rgb;
    float3 f = src.Sample(s, uv + texel * float2(-2, 0)).rgb, g = src.Sample(s, uv).rgb, h = src.Sample(s, uv + texel * float2(2, 0)).rgb;
    float3 i = src.Sample(s, uv + texel * float2(-1, 1)).rgb, j = src.Sample(s, uv + texel * float2(1, 1)).rgb;
    float3 k = src.Sample(s, uv + texel * float2(-2, 2)).rgb, l = src.Sample(s, uv + texel * float2(0, 2)).rgb, m = src.Sample(s, uv + texel * float2(2, 2)).rgb;
    float3 g0 = KarisShardPassEx((a + b + f + g) * 0.25), g1 = KarisShardPassEx((b + c + g + h) * 0.25), g2 = KarisShardPassEx((f + g + k + l) * 0.25), g3 = KarisShardPassEx((g + h + l + m) * 0.25), g4 = KarisShardPassEx((d + e + i + j) * 0.25);
    return g0 * 0.125 + g1 * 0.125 + g2 * 0.125 + g3 * 0.125 + g4 * 0.5;
}
float3 UpShardPassEx(Texture2D src, SamplerState s, float2 uv, float2 texel, float radius) {
    float4 o = texel.xyxy * float4(1, 1, -1, 0) * radius;
    float3 sum = src.Sample(s, uv - o.xy).rgb + 2 * src.Sample(s, uv - o.wy).rgb + src.Sample(s, uv + o.zy).rgb;
    sum += 2 * src.Sample(s, uv - o.xw).rgb + 4 * src.Sample(s, uv).rgb + 2 * src.Sample(s, uv + o.xw).rgb;
    sum += src.Sample(s, uv - o.zy).rgb + 2 * src.Sample(s, uv + o.wy).rgb + src.Sample(s, uv + o.xy).rgb;
    return sum * 0.0625;
}

float3 KarisBatchPass(float3 c) { return c / (1.0 + dot(c, float3(0.2126, 0.7152, 0.0722))); }
float3 DownBatchPass(Texture2D src, SamplerState s, float2 uv, float2 texel) {
    float3 a = src.Sample(s, uv + texel * float2(-2, -2)).rgb, b = src.Sample(s, uv + texel * float2(0, -2)).rgb, c = src.Sample(s, uv + texel * float2(2, -2)).rgb;
    float3 d = src.Sample(s, uv + texel * float2(-1, -1)).rgb, e = src.Sample(s, uv + texel * float2(1, -1)).rgb;
    float3 f = src.Sample(s, uv + texel * float2(-2, 0)).rgb, g = src.Sample(s, uv).rgb, h = src.Sample(s, uv + texel * float2(2, 0)).rgb;
    float3 i = src.Sample(s, uv + texel * float2(-1, 1)).rgb, j = src.Sample(s, uv + texel * float2(1, 1)).rgb;
    float3 k = src.Sample(s, uv + texel * float2(-2, 2)).rgb, l = src.Sample(s, uv + texel * float2(0, 2)).rgb, m = src.Sample(s, uv + texel * float2(2, 2)).rgb;
    float3 g0 = KarisBatchPass((a + b + f + g) * 0.25), g1 = KarisBatchPass((b + c + g + h) * 0.25), g2 = KarisBatchPass((f + g + k + l) * 0.25), g3 = KarisBatchPass((g + h + l + m) * 0.25), g4 = KarisBatchPass((d + e + i + j) * 0.25);
    return g0 * 0.125 + g1 * 0.125 + g2 * 0.125 + g3 * 0.125 + g4 * 0.5;
}
float3 UpBatchPass(Texture2D src, SamplerState s, float2 uv, float2 texel, float radius) {
    float4 o = texel.xyxy * float4(1, 1, -1, 0) * radius;
    float3 sum = src.Sample(s, uv - o.xy).rgb + 2 * src.Sample(s, uv - o.wy).rgb + src.Sample(s, uv + o.zy).rgb;
    sum += 2 * src.Sample(s, uv - o.xw).rgb + 4 * src.Sample(s, uv).rgb + 2 * src.Sample(s, uv + o.xw).rgb;
    sum += src.Sample(s, uv - o.zy).rgb + 2 * src.Sample(s, uv + o.wy).rgb + src.Sample(s, uv + o.xy).rgb;
    return sum * (1.0 / 16.0);
}

#define TILE_PixelCullSparse 8
groupshared uint gMinZPixelCullSparse, gMaxZPixelCullSparse, gCountPixelCullSparse;
groupshared uint gListPixelCullSparse[128];
[numthreads(TILE_PixelCullSparse, TILE_PixelCullSparse, 1)]
void MainPixelCullSparse(uint3 gid : SV_GroupID, uint3 tid : SV_GroupThreadID, uint gi : SV_GroupIndex) {
    if (gi == 0) { gMinZPixelCullSparse = 0x7F7FFFFF; gMaxZPixelCullSparse = 0; gCountPixelCullSparse = 0; }
    GroupMemoryBarrierWithGroupSync();
    uint2 px = gid.xy * TILE_PixelCullSparse + tid.xy;
    float z = gDepth.Load(int3(px, 0));
    InterlockedMin(gMinZPixelCullSparse, asuint(z));
    InterlockedMax(gMaxZPixelCullSparse, asuint(z));
    GroupMemoryBarrierWithGroupSync();
    float zmin = asfloat(gMinZPixelCullSparse), zmax = asfloat(gMaxZPixelCullSparse);
    for (uint i = gi; i < gLightCount; i += TILE_PixelCullSparse * TILE_PixelCullSparse) {
        Light l = gLights[i];
        float dz = l.viewPos.z;
        if (dz + l.radius < zmin || dz - l.radius > zmax) continue;
        uint slot;
        InterlockedAdd(gCountPixelCullSparse, 1, slot);
        if (slot < 128) gListPixelCullSparse[slot] = i;
    }
    GroupMemoryBarrierWithGroupSync();
    if (gi == 0) {
        uint tileIdx = gid.y * gTilesX + gid.x;
        gTileCounts[tileIdx] = min(gCountPixelCullSparse, 128u);
    }
    for (uint j = gi; j < min(gCountPixelCullSparse, 128u); j += TILE_PixelCullSparse * TILE_PixelCullSparse)
        gTileLights[(gid.y * gTilesX + gid.x) * 128 + j] = gListPixelCullSparse[j];
}

float3 KarisPixelPassLocal(float3 c) { return c / (1.0 + dot(c, float3(0.2126, 0.7152, 0.0722))); }
float3 DownPixelPassLocal(Texture2D src, SamplerState s, float2 uv, float2 texel) {
    float3 a = src.Sample(s, uv + texel * float2(-2, -2)).rgb, b = src.Sample(s, uv + texel * float2(0, -2)).rgb, c = src.Sample(s, uv + texel * float2(2, -2)).rgb;
    float3 d = src.Sample(s, uv + texel * float2(-1, -1)).rgb, e = src.Sample(s, uv + texel * float2(1, -1)).rgb;
    float3 f = src.Sample(s, uv + texel * float2(-2, 0)).rgb, g = src.Sample(s, uv).rgb, h = src.Sample(s, uv + texel * float2(2, 0)).rgb;
    float3 i = src.Sample(s, uv + texel * float2(-1, 1)).rgb, j = src.Sample(s, uv + texel * float2(1, 1)).rgb;
    float3 k = src.Sample(s, uv + texel * float2(-2, 2)).rgb, l = src.Sample(s, uv + texel * float2(0, 2)).rgb, m = src.Sample(s, uv + texel * float2(2, 2)).rgb;
    float3 g0 = KarisPixelPassLocal((a + b + f + g) * 0.25), g1 = KarisPixelPassLocal((b + c + g + h) * 0.25), g2 = KarisPixelPassLocal((f + g + k + l) * 0.25), g3 = KarisPixelPassLocal((g + h + l + m) * 0.25), g4 = KarisPixelPassLocal((d + e + i + j) * 0.25);
    return g0 * 0.125 + g1 * 0.125 + g2 * 0.125 + g3 * 0.125 + g4 * 0.5;
}
float3 UpPixelPassLocal(Texture2D src, SamplerState s, float2 uv, float2 texel, float radius) {
    float4 o = texel.xyxy * float4(1, 1, -1, 0) * radius;
    float3 sum = src.Sample(s, uv - o.xy).rgb + 2 * src.Sample(s, uv - o.wy).rgb + src.Sample(s, uv + o.zy).rgb;
    sum += 2 * src.Sample(s, uv - o.xw).rgb + 4 * src.Sample(s, uv).rgb + 2 * src.Sample(s, uv + o.xw).rgb;
    sum += src.Sample(s, uv - o.zy).rgb + 2 * src.Sample(s, uv + o.wy).rgb + src.Sample(s, uv + o.xy).rgb;
    return sum * (1.0 / 16.0);
}

float3 KarisTilePassEx(float3 c) { return c / (1.0 + dot(c, float3(0.2126, 0.7152, 0.0722))); }
float3 DownTilePassEx(Texture2D src, SamplerState s, float2 uv, float2 texel) {
    float3 a = src.Sample(s, uv + texel * float2(-2, -2)).rgb, b = src.Sample(s, uv + texel * float2(0, -2)).rgb, c = src.Sample(s, uv + texel * float2(2, -2)).rgb;
    float3 d = src.Sample(s, uv + texel * float2(-1, -1)).rgb, e = src.Sample(s, uv + texel * float2(1, -1)).rgb;
    float3 f = src.Sample(s, uv + texel * float2(-2, 0)).rgb, g = src.Sample(s, uv).rgb, h = src.Sample(s, uv + texel * float2(2, 0)).rgb;
    float3 i = src.Sample(s, uv + texel * float2(-1, 1)).rgb, j = src.Sample(s, uv + texel * float2(1, 1)).rgb;
    float3 k = src.Sample(s, uv + texel * float2(-2, 2)).rgb, l = src.Sample(s, uv + texel * float2(0, 2)).rgb, m = src.Sample(s, uv + texel * float2(2, 2)).rgb;
    float3 g0 = KarisTilePassEx((a + b + f + g) * 0.25), g1 = KarisTilePassEx((b + c + g + h) * 0.25), g2 = KarisTilePassEx((f + g + k + l) * 0.25), g3 = KarisTilePassEx((g + h + l + m) * 0.25), g4 = KarisTilePassEx((d + e + i + j) * 0.25);
    return g0 * 0.125 + g1 * 0.125 + g2 * 0.125 + g3 * 0.125 + g4 * 0.5;
}
float3 UpTilePassEx(Texture2D src, SamplerState s, float2 uv, float2 texel, float radius) {
    float4 o = texel.xyxy * float4(1, 1, -1, 0) * radius;
    float3 sum = src.Sample(s, uv - o.xy).rgb + 2 * src.Sample(s, uv - o.wy).rgb + src.Sample(s, uv + o.zy).rgb;
    sum += 2 * src.Sample(s, uv - o.xw).rgb + 4 * src.Sample(s, uv).rgb + 2 * src.Sample(s, uv + o.xw).rgb;
    sum += src.Sample(s, uv - o.zy).rgb + 2 * src.Sample(s, uv + o.wy).rgb + src.Sample(s, uv + o.xy).rgb;
    return sum * (1.0 / 16.0);
}

static const float2 kPoissonDC7C[48] = {
    float2(0.16084, -0.15961), float2(0.80545, -0.14756), float2(-0.24021, -0.64570),
    float2(0.48036, -0.13195), float2(0.64368, -0.09950), float2(0.16046, -0.22144),
    float2(-0.36228, 0.04696), float2(-0.66884, 0.59737), float2(-0.65627, 0.56442),
    float2(0.40887, -0.70314), float2(-0.23796, 0.73215), float2(-0.07739, 0.64794),
    float2(0.15723, 0.22219), float2(-0.27910, 0.28155), float2(0.85985, 0.19564),
    float2(0.13251, -0.50473), float2(0.51015, -0.24881), float2(-0.40059, -0.09199),
    float2(0.76057, 0.35501), float2(-0.15242, -0.88325), float2(-0.41245, -0.01822),
    float2(-0.86942, 0.31951), float2(-0.05227, -0.78820), float2(-0.19349, -0.85467),
    float2(-0.08538, 0.48547), float2(-0.12057, -0.07612), float2(-0.37439, -0.22752),
    float2(-0.32519, 0.75884), float2(-0.35639, -0.12117), float2(-0.26346, -0.73284),
    float2(-0.41013, -0.43069), float2(-0.09566, 0.85937), float2(0.39992, -0.06078),
    float2(-0.84989, -0.31428), float2(0.27443, 0.62964), float2(-0.33454, -0.84739),
    float2(-0.16713, -0.80346), float2(0.38015, -0.46188), float2(0.62125, 0.09004),
    float2(0.09806, -0.23968), float2(0.83786, 0.42361), float2(-0.01875, -0.14722),
    float2(0.79176, 0.51827), float2(0.07404, 0.84206), float2(-0.08576, -0.63632),
    float2(-0.76794, -0.34150), float2(-0.74225, 0.14995), float2(0.38015, -0.68830)
};

static const float3 kSsaoKernelSpanPassEx[32] = {
    float3(0.07087, 0.06647, 0.02365),
    float3(-0.01741, 0.09732, 0.02005),
    float3(-0.04765, 0.08204, 0.04141),
    float3(0.08122, -0.04951, 0.05095),
    float3(-0.01015, 0.09107, 0.06792),
    float3(-0.08685, -0.08378, 0.01773),
    float3(0.04307, -0.08596, 0.08992),
    float3(-0.05302, 0.05990, 0.11861),
    float3(0.11352, -0.05661, 0.09123),
    float3(-0.09351, 0.14113, 0.02541),
    float3(0.07380, -0.17003, 0.03078),
    float3(0.13849, 0.05958, 0.14090),
    float3(-0.16217, -0.00881, 0.15797),
    float3(0.07984, -0.12347, 0.20037),
    float3(-0.27107, -0.00450, 0.02505),
    float3(-0.13393, -0.19478, 0.18105),
    float3(0.13181, -0.22459, 0.19445),
    float3(-0.28095, 0.12103, 0.17815),
    float3(0.02038, 0.30586, 0.23255),
    float3(-0.11374, 0.23611, 0.32472),
    float3(-0.01872, -0.42210, 0.15935),
    float3(-0.40888, 0.16075, 0.21150),
    float3(0.08392, -0.44252, 0.27050),
    float3(0.20018, -0.38055, 0.36642),
    float3(0.17364, 0.37981, 0.43947),
    float3(0.38082, 0.51099, 0.12440),
    float3(-0.47378, -0.37143, 0.34555),
    float3(0.17572, 0.60358, 0.39177),
    float3(-0.07587, 0.76489, 0.17834),
    float3(-0.01352, -0.61644, 0.56922),
    float3(-0.06043, -0.66479, 0.59018),
    float3(0.74460, -0.11083, 0.57063)
};
float SsaoSpanPassEx(float2 uv, float3 viewPos, float3 viewNrm, float2 noiseScale) {
    float3 rv = gNoise.Sample(gPointWrap, uv * noiseScale).xyz * 2.0 - 1.0;
    float3 t = normalize(rv - viewNrm * dot(rv, viewNrm));
    float3x3 tbn = float3x3(t, cross(viewNrm, t), viewNrm);
    float occ = 0.0;
    [unroll]
    for (int i = 0; i < 32; ++i) {
        float3 sp = viewPos + mul(kSsaoKernelSpanPassEx[i], tbn) * 0.75;
        float4 pp = mul(gProj, float4(sp, 1.0));
        float2 suv = pp.xy / pp.w * float2(0.5, -0.5) + 0.5;
        float d = gLinearDepth.SampleLevel(gPointClamp, suv, 0);
        occ += (d <= sp.z - 0.025 ? 1.0 : 0.0) * smoothstep(0.0, 1.0, 0.75 / abs(viewPos.z - d));
    }
    return 1.0 - occ / 32.0;
}

static const float3 kSsaoKernelFencePass[24] = {
    float3(0.06799, -0.05153, 0.05217),
    float3(-0.05643, -0.05312, 0.06564),
    float3(-0.03815, 0.04526, 0.08823),
    float3(-0.01010, -0.08994, 0.06942),
    float3(-0.00569, -0.05775, 0.11072),
    float3(0.10838, -0.06691, 0.05582),
    float3(0.01602, 0.03113, 0.15228),
    float3(0.10368, -0.09643, 0.10548),
    float3(0.11732, -0.11533, 0.11373),
    float3(0.14489, -0.16893, 0.04242),
    float3(-0.00498, -0.18870, 0.17329),
    float3(-0.09393, 0.11603, 0.24753),
    float3(0.23242, 0.11232, 0.19746),
    float3(-0.19145, -0.30479, 0.05468),
    float3(0.09450, 0.29225, 0.26589),
    float3(0.07703, 0.42769, 0.12270),
    float3(0.18764, 0.12333, 0.44674),
    float3(0.35909, 0.37045, 0.19504),
    float3(-0.02751, -0.39272, 0.46104),
    float3(-0.37139, 0.35848, 0.41778),
    float3(-0.49742, 0.20116, 0.48757),
    float3(0.09399, -0.61064, 0.49082),
    float3(0.43204, -0.63860, 0.37243),
    float3(-0.59432, -0.43908, 0.55903)
};
float SsaoFencePass(float2 uv, float3 viewPos, float3 viewNrm, float2 noiseScale) {
    float3 rv = gNoise.Sample(gPointWrap, uv * noiseScale).xyz * 2.0 - 1.0;
    float3 t = normalize(rv - viewNrm * dot(rv, viewNrm));
    float3x3 tbn = float3x3(t, cross(viewNrm, t), viewNrm);
    float occ = 0.0;
    [unroll]
    for (int i = 0; i < 24; ++i) {
        float3 sp = viewPos + mul(kSsaoKernelFencePass[i], tbn) * 0.4;
        float4 pp = mul(gProj, float4(sp, 1.0));
        float2 suv = pp.xy / pp.w * float2(0.5, -0.5) + 0.5;
        float d = gLinearDepth.SampleLevel(gPointClamp, suv, 0);
        occ += (d <= sp.z - 0.025 ? 1.0 : 0.0) * smoothstep(0.0, 1.0, 0.75 / abs(viewPos.z - d));
    }
    return 1.0 - occ / 24.0;
}

#define TILE_LayerCullOrdered 32
groupshared uint gMinZLayerCullOrdered, gMaxZLayerCullOrdered, gCountLayerCullOrdered;
groupshared uint gListLayerCullOrdered[256];
[numthreads(TILE_LayerCullOrdered, TILE_LayerCullOrdered, 1)]
void MainLayerCullOrdered(uint3 gid : SV_GroupID, uint3 tid : SV_GroupThreadID, uint gi : SV_GroupIndex) {
    if (gi == 0) { gMinZLayerCullOrdered = 0x7F7FFFFF; gMaxZLayerCullOrdered = 0; gCountLayerCullOrdered = 0; }
    GroupMemoryBarrierWithGroupSync();
    uint2 px = gid.xy * TILE_LayerCullOrdered + tid.xy;
    float z = gDepth.Load(int3(px, 0));
    InterlockedMin(gMinZLayerCullOrdered, asuint(z));
    InterlockedMax(gMaxZLayerCullOrdered, asuint(z));
    GroupMemoryBarrierWithGroupSync();
    float zmin = asfloat(gMinZLayerCullOrdered), zmax = asfloat(gMaxZLayerCullOrdered);
    for (uint i = gi; i < gLightCount; i += TILE_LayerCullOrdered * TILE_LayerCullOrdered) {
        Light l = gLights[i];
        float dz = l.viewPos.z;
        if (dz + l.radius < zmin || dz - l.radius > zmax) continue;
        uint slot;
        InterlockedAdd(gCountLayerCullOrdered, 1, slot);
        if (slot < 256) gListLayerCullOrdered[slot] = i;
    }
    GroupMemoryBarrierWithGroupSync();
    if (gi == 0) {
        uint tileIdx = gid.y * gTilesX + gid.x;
        gTileCounts[tileIdx] = min(gCountLayerCullOrdered, 256u);
    }
    for (uint j = gi; j < min(gCountLayerCullOrdered, 256u); j += TILE_LayerCullOrdered * TILE_LayerCullOrdered)
        gTileLights[(gid.y * gTilesX + gid.x) * 256 + j] = gListLayerCullOrdered[j];
}

static const float3 kSsaoKernelCellPassEx[64] = {
    float3(-0.00626, -0.07044, 0.07070),
    float3(-0.01983, 0.06046, 0.07743),
    float3(-0.00713, 0.04684, 0.08906),
    float3(-0.03557, -0.06477, 0.07028),
    float3(-0.07281, 0.05706, 0.04646),
    float3(0.06802, -0.02350, 0.07713),
    float3(-0.10029, -0.01906, 0.03497),
    float3(0.03083, -0.07037, 0.07979),
    float3(-0.09743, 0.04569, 0.03782),
    float3(0.01449, -0.10622, 0.04882),
    float3(-0.00670, 0.08677, 0.08546),
    float3(-0.06852, -0.08851, 0.05912),
    float3(-0.08390, -0.09543, 0.03438),
    float3(-0.10601, -0.08271, 0.02696),
    float3(0.07155, 0.10588, 0.06433),
    float3(0.00681, -0.14613, 0.03054),
    float3(0.00042, 0.10798, 0.11293),
    float3(-0.01502, 0.15532, 0.04883),
    float3(-0.02773, -0.11736, 0.12151),
    float3(-0.06182, -0.13018, 0.10672),
    float3(-0.13869, 0.00744, 0.12654),
    float3(-0.11642, 0.11352, 0.11103),
    float3(0.03787, -0.03434, 0.19992),
    float3(-0.19091, -0.04886, 0.08902),
    float3(0.18841, -0.10212, 0.07349),
    float3(-0.08777, 0.18413, 0.12132),
    float3(-0.13454, 0.17423, 0.11539),
    float3(0.13281, -0.18156, 0.13074),
    float3(-0.06188, -0.26413, 0.02313),
    float3(-0.05405, -0.23025, 0.15865),
    float3(-0.16008, -0.23045, 0.09963),
    float3(-0.08332, -0.06231, 0.29325),
    float3(0.30041, 0.09378, 0.08114),
    float3(-0.24495, 0.20450, 0.11528),
    float3(-0.33284, -0.07624, 0.09340),
    float3(-0.20793, -0.11576, 0.28222),
    float3(0.17790, 0.28306, 0.19046),
    float3(-0.35084, 0.07214, 0.17987),
    float3(-0.20487, 0.28436, 0.22648),
    float3(-0.42429, -0.01818, 0.09045),
    float3(0.29511, 0.14011, 0.31175),
    float3(-0.40545, -0.04927, 0.23126),
    float3(0.28167, -0.27892, 0.28393),
    float3(0.26335, 0.26463, 0.34195),
    float3(-0.26544, 0.31662, 0.32455),
    float3(-0.24004, -0.39160, 0.29326),
    float3(0.44862, -0.22616, 0.25837),
    float3(0.21749, -0.53986, 0.06258),
    float3(-0.52633, 0.00868, 0.30073),
    float3(0.55245, -0.07353, 0.28850),
    float3(-0.43370, -0.20748, 0.43642),
    float3(0.14536, -0.12334, 0.64388),
    float3(0.17164, -0.53822, 0.40335),
    float3(0.30933, 0.47628, 0.43803),
    float3(-0.48685, -0.53973, 0.14263),
    float3(-0.28203, -0.62864, 0.33165),
    float3(-0.58364, 0.01291, 0.53087),
    float3(0.05441, -0.66392, 0.46762),
    float3(-0.26240, -0.79522, 0.05434),
    float3(-0.76994, -0.24235, 0.31058),
    float3(0.36721, 0.51456, 0.62793),
    float3(-0.73823, 0.44992, 0.30755),
    float3(-0.74316, 0.30792, 0.49520),
    float3(-0.40867, 0.79091, 0.39042)
};
float SsaoCellPassEx(float2 uv, float3 viewPos, float3 viewNrm, float2 noiseScale) {
    float3 rv = gNoise.Sample(gPointWrap, uv * noiseScale).xyz * 2.0 - 1.0;
    float3 t = normalize(rv - viewNrm * dot(rv, viewNrm));
    float3x3 tbn = float3x3(t, cross(viewNrm, t), viewNrm);
    float occ = 0.0;
    [unroll]
    for (int i = 0; i < 64; ++i) {
        float3 sp = viewPos + mul(kSsaoKernelCellPassEx[i], tbn) * 0.5;
        float4 pp = mul(gProj, float4(sp, 1.0));
        float2 suv = pp.xy / pp.w * float2(0.5, -0.5) + 0.5;
        float d = gLinearDepth.SampleLevel(gPointClamp, suv, 0);
        occ += (d <= sp.z - 0.04 ? 1.0 : 0.0) * smoothstep(0.0, 1.0, 0.75 / abs(viewPos.z - d));
    }
    return 1.0 - occ / 64.0;
}

