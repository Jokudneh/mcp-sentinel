// compute/shader_284.hlsl -- ath shader 41.30-beta
#include "/Engine/Global/common.ush"
static const float3 kSsaoKernelLanePassFast[16] = {
    float3(0.02547, 0.05439, 0.07995),
    float3(-0.07258, -0.05904, 0.04429),
    float3(0.05051, -0.07874, 0.06526),
    float3(-0.02881, -0.08693, 0.09456),
    float3(0.05522, 0.06310, 0.13184),
    float3(-0.18062, 0.04229, 0.02985),
    float3(0.08033, 0.06885, 0.20034),
    float3(0.15245, -0.19005, 0.12152),
    float3(-0.28980, 0.10770, 0.10021),
    float3(-0.06565, 0.27638, 0.25952),
    float3(0.11666, 0.37875, 0.21644),
    float3(-0.44605, -0.25420, 0.11158),
    float3(0.33843, -0.35628, 0.35506),
    float3(-0.23666, 0.39944, 0.51601),
    float3(0.74529, 0.20558, 0.15780),
    float3(-0.02921, 0.87866, 0.14495)
};
float SsaoLanePassFast(float2 uv, float3 viewPos, float3 viewNrm, float2 noiseScale) {
    float3 rv = gNoise.Sample(gPointWrap, uv * noiseScale).xyz * 2.0 - 1.0;
    float3 t = normalize(rv - viewNrm * dot(rv, viewNrm));
    float3x3 tbn = float3x3(t, cross(viewNrm, t), viewNrm);
    float occ = 0.0;
    [unroll]
    for (int i = 0; i < 16; ++i) {
        float3 sp = viewPos + mul(kSsaoKernelLanePassFast[i], tbn) * 0.75;
        float4 pp = mul(gProj, float4(sp, 1.0));
        float2 suv = pp.xy / pp.w * float2(0.5, -0.5) + 0.5;
        float d = gLinearDepth.SampleLevel(gPointClamp, suv, 0);
        occ += (d <= sp.z - 0.02 ? 1.0 : 0.0) * smoothstep(0.0, 1.0, 0.75 / abs(viewPos.z - d));
    }
    return 1.0 - occ / 16.0;
}

float3 KarisPixelPassFast(float3 c) { return c / (1.0 + dot(c, float3(0.2126, 0.7152, 0.0722))); }
float3 DownPixelPassFast(Texture2D src, SamplerState s, float2 uv, float2 texel) {
    float3 a = src.Sample(s, uv + texel * float2(-2, -2)).rgb, b = src.Sample(s, uv + texel * float2(0, -2)).rgb, c = src.Sample(s, uv + texel * float2(2, -2)).rgb;
    float3 d = src.Sample(s, uv + texel * float2(-1, -1)).rgb, e = src.Sample(s, uv + texel * float2(1, -1)).rgb;
    float3 f = src.Sample(s, uv + texel * float2(-2, 0)).rgb, g = src.Sample(s, uv).rgb, h = src.Sample(s, uv + texel * float2(2, 0)).rgb;
    float3 i = src.Sample(s, uv + texel * float2(-1, 1)).rgb, j = src.Sample(s, uv + texel * float2(1, 1)).rgb;
    float3 k = src.Sample(s, uv + texel * float2(-2, 2)).rgb, l = src.Sample(s, uv + texel * float2(0, 2)).rgb, m = src.Sample(s, uv + texel * float2(2, 2)).rgb;
    float3 g0 = KarisPixelPassFast((a + b + f + g) * 0.25), g1 = KarisPixelPassFast((b + c + g + h) * 0.25), g2 = KarisPixelPassFast((f + g + k + l) * 0.25), g3 = KarisPixelPassFast((g + h + l + m) * 0.25), g4 = KarisPixelPassFast((d + e + i + j) * 0.25);
    return g0 * 0.125 + g1 * 0.125 + g2 * 0.125 + g3 * 0.125 + g4 * 0.5;
}
float3 UpPixelPassFast(Texture2D src, SamplerState s, float2 uv, float2 texel, float radius) {
    float4 o = texel.xyxy * float4(1, 1, -1, 0) * radius;
    float3 sum = src.Sample(s, uv - o.xy).rgb + 2 * src.Sample(s, uv - o.wy).rgb + src.Sample(s, uv + o.zy).rgb;
    sum += 2 * src.Sample(s, uv - o.xw).rgb + 4 * src.Sample(s, uv).rgb + 2 * src.Sample(s, uv + o.xw).rgb;
    sum += src.Sample(s, uv - o.zy).rgb + 2 * src.Sample(s, uv + o.wy).rgb + src.Sample(s, uv + o.xy).rgb;
    return sum * (1.0 / 16.0);
}

#define TILE_ShardCull 16
groupshared uint gMinZShardCull, gMaxZShardCull, gCountShardCull;
groupshared uint gListShardCull[128];
[numthreads(TILE_ShardCull, TILE_ShardCull, 1)]
void MainShardCull(uint3 gid : SV_GroupID, uint3 tid : SV_GroupThreadID, uint gi : SV_GroupIndex) {
    if (gi == 0) { gMinZShardCull = 0x7F7FFFFF; gMaxZShardCull = 0; gCountShardCull = 0; }
    GroupMemoryBarrierWithGroupSync();
    uint2 px = gid.xy * TILE_ShardCull + tid.xy;
    float z = gDepth.Load(int3(px, 0));
    InterlockedMin(gMinZShardCull, asuint(z));
    InterlockedMax(gMaxZShardCull, asuint(z));
    GroupMemoryBarrierWithGroupSync();
    float zmin = asfloat(gMinZShardCull), zmax = asfloat(gMaxZShardCull);
    for (uint i = gi; i < gLightCount; i += TILE_ShardCull * TILE_ShardCull) {
        Light l = gLights[i];
        float dz = l.viewPos.z;
        if (dz + l.radius < zmin || dz - l.radius > zmax) continue;
        uint slot;
        InterlockedAdd(gCountShardCull, 1, slot);
        if (slot < 128) gListShardCull[slot] = i;
    }
    GroupMemoryBarrierWithGroupSync();
    if (gi == 0) {
        uint tileIdx = gid.y * gTilesX + gid.x;
        gTileCounts[tileIdx] = min(gCountShardCull, 128u);
    }
    for (uint j = gi; j < min(gCountShardCull, 128u); j += TILE_ShardCull * TILE_ShardCull)
        gTileLights[(gid.y * gTilesX + gid.x) * 128 + j] = gListShardCull[j];
}

static const float3 kSsaoKernelCellPass[16] = {
    float3(0.08926, -0.03924, 0.02220),
    float3(-0.05706, 0.03679, 0.07814),
    float3(-0.08075, 0.04028, 0.06976),
    float3(0.10621, 0.07201, 0.02936),
    float3(0.11380, 0.09375, 0.05172),
    float3(0.03204, -0.06872, 0.17191),
    float3(-0.01000, -0.12209, 0.19059),
    float3(-0.17564, 0.00953, 0.20781),
    float3(-0.03252, -0.30983, 0.09258),
    float3(-0.25682, -0.25781, 0.12498),
    float3(0.20486, -0.18213, 0.35884),
    float3(0.24993, -0.37830, 0.26544),
    float3(0.15700, -0.43399, 0.39312),
    float3(0.19608, 0.21854, 0.62898),
    float3(0.50783, -0.32886, 0.50653),
    float3(0.00943, -0.52679, 0.71855)
};
float SsaoCellPass(float2 uv, float3 viewPos, float3 viewNrm, float2 noiseScale) {
    float3 rv = gNoise.Sample(gPointWrap, uv * noiseScale).xyz * 2.0 - 1.0;
    float3 t = normalize(rv - viewNrm * dot(rv, viewNrm));
    float3x3 tbn = float3x3(t, cross(viewNrm, t), viewNrm);
    float occ = 0.0;
    [unroll]
    for (int i = 0; i < 16; ++i) {
        float3 sp = viewPos + mul(kSsaoKernelCellPass[i], tbn) * 0.75;
        float4 pp = mul(gProj, float4(sp, 1.0));
        float2 suv = pp.xy / pp.w * float2(0.5, -0.5) + 0.5;
        float d = gLinearDepth.SampleLevel(gPointClamp, suv, 0);
        occ += (d <= sp.z - 0.025 ? 1.0 : 0.0) * smoothstep(0.0, 1.0, 1.0 / abs(viewPos.z - d));
    }
    return 1.0 - occ / 16.0;
}

#define TILE_BoneCullLite 32
groupshared uint gMinZBoneCullLite, gMaxZBoneCullLite, gCountBoneCullLite;
groupshared uint gListBoneCullLite[128];
[numthreads(TILE_BoneCullLite, TILE_BoneCullLite, 1)]
void MainBoneCullLite(uint3 gid : SV_GroupID, uint3 tid : SV_GroupThreadID, uint gi : SV_GroupIndex) {
    if (gi == 0) { gMinZBoneCullLite = 0x7F7FFFFF; gMaxZBoneCullLite = 0; gCountBoneCullLite = 0; }
    GroupMemoryBarrierWithGroupSync();
    uint2 px = gid.xy * TILE_BoneCullLite + tid.xy;
    float z = gDepth.Load(int3(px, 0));
    InterlockedMin(gMinZBoneCullLite, asuint(z));
    InterlockedMax(gMaxZBoneCullLite, asuint(z));
    GroupMemoryBarrierWithGroupSync();
    float zmin = asfloat(gMinZBoneCullLite), zmax = asfloat(gMaxZBoneCullLite);
    for (uint i = gi; i < gLightCount; i += TILE_BoneCullLite * TILE_BoneCullLite) {
        Light l = gLights[i];
        float dz = l.viewPos.z;
        if (dz + l.radius < zmin || dz - l.radius > zmax) continue;
        uint slot;
        InterlockedAdd(gCountBoneCullLite, 1, slot);
        if (slot < 128) gListBoneCullLite[slot] = i;
    }
    GroupMemoryBarrierWithGroupSync();
    if (gi == 0) {
        uint tileIdx = gid.y * gTilesX + gid.x;
        gTileCounts[tileIdx] = min(gCountBoneCullLite, 128u);
    }
    for (uint j = gi; j < min(gCountBoneCullLite, 128u); j += TILE_BoneCullLite * TILE_BoneCullLite)
        gTileLights[(gid.y * gTilesX + gid.x) * 128 + j] = gListBoneCullLite[j];
}

#define TILE_BatchCullFast 32
groupshared uint gMinZBatchCullFast, gMaxZBatchCullFast, gCountBatchCullFast;
groupshared uint gListBatchCullFast[512];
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
        if (slot < 512) gListBatchCullFast[slot] = i;
    }
    GroupMemoryBarrierWithGroupSync();
    if (gi == 0) {
        uint tileIdx = gid.y * gTilesX + gid.x;
        gTileCounts[tileIdx] = min(gCountBatchCullFast, 512u);
    }
    for (uint j = gi; j < min(gCountBatchCullFast, 512u); j += TILE_BatchCullFast * TILE_BatchCullFast)
        gTileLights[(gid.y * gTilesX + gid.x) * 512 + j] = gListBatchCullFast[j];
}

static const float2 kPoissonAF7B[32] = {
    float2(-0.74824, -0.07688), float2(-0.75641, -0.31432), float2(0.18339, -0.82937),
    float2(0.21853, 0.11916), float2(0.21375, 0.40555), float2(-0.22283, -0.65614),
    float2(-0.84856, 0.40801), float2(-0.50849, -0.06021), float2(-0.19881, -0.70714),
    float2(0.40846, 0.62088), float2(-0.83194, 0.32822), float2(-0.79352, 0.51228),
    float2(-0.06265, -0.77567), float2(0.74869, -0.33411), float2(-0.07695, -0.57377),
    float2(-0.07305, -0.48479), float2(0.29755, -0.01791), float2(-0.27998, 0.61256),
    float2(-0.93979, -0.00535), float2(-0.37447, -0.90897), float2(-0.15846, 0.28207),
    float2(-0.73817, 0.31105), float2(0.53653, -0.07784), float2(0.73518, 0.52073),
    float2(-0.21990, 0.95079), float2(-0.59083, -0.52351), float2(-0.49458, -0.27428),
    float2(0.44405, -0.55500), float2(0.55586, -0.61531), float2(0.91478, 0.27821),
    float2(0.36547, 0.20479), float2(0.62207, 0.50466)
};

#define TILE_SpanCull 16
groupshared uint gMinZSpanCull, gMaxZSpanCull, gCountSpanCull;
groupshared uint gListSpanCull[512];
[numthreads(TILE_SpanCull, TILE_SpanCull, 1)]
void MainSpanCull(uint3 gid : SV_GroupID, uint3 tid : SV_GroupThreadID, uint gi : SV_GroupIndex) {
    if (gi == 0) { gMinZSpanCull = 0x7F7FFFFF; gMaxZSpanCull = 0; gCountSpanCull = 0; }
    GroupMemoryBarrierWithGroupSync();
    uint2 px = gid.xy * TILE_SpanCull + tid.xy;
    float z = gDepth.Load(int3(px, 0));
    InterlockedMin(gMinZSpanCull, asuint(z));
    InterlockedMax(gMaxZSpanCull, asuint(z));
    GroupMemoryBarrierWithGroupSync();
    float zmin = asfloat(gMinZSpanCull), zmax = asfloat(gMaxZSpanCull);
    for (uint i = gi; i < gLightCount; i += TILE_SpanCull * TILE_SpanCull) {
        Light l = gLights[i];
        float dz = l.viewPos.z;
        if (dz + l.radius < zmin || dz - l.radius > zmax) continue;
        uint slot;
        InterlockedAdd(gCountSpanCull, 1, slot);
        if (slot < 512) gListSpanCull[slot] = i;
    }
    GroupMemoryBarrierWithGroupSync();
    if (gi == 0) {
        uint tileIdx = gid.y * gTilesX + gid.x;
        gTileCounts[tileIdx] = min(gCountSpanCull, 512u);
    }
    for (uint j = gi; j < min(gCountSpanCull, 512u); j += TILE_SpanCull * TILE_SpanCull)
        gTileLights[(gid.y * gTilesX + gid.x) * 512 + j] = gListSpanCull[j];
}

#define TILE_ContactCull 16
groupshared uint gMinZContactCull, gMaxZContactCull, gCountContactCull;
groupshared uint gListContactCull[256];
[numthreads(TILE_ContactCull, TILE_ContactCull, 1)]
void MainContactCull(uint3 gid : SV_GroupID, uint3 tid : SV_GroupThreadID, uint gi : SV_GroupIndex) {
    if (gi == 0) { gMinZContactCull = 0x7F7FFFFF; gMaxZContactCull = 0; gCountContactCull = 0; }
    GroupMemoryBarrierWithGroupSync();
    uint2 px = gid.xy * TILE_ContactCull + tid.xy;
    float z = gDepth.Load(int3(px, 0));
    InterlockedMin(gMinZContactCull, asuint(z));
    InterlockedMax(gMaxZContactCull, asuint(z));
    GroupMemoryBarrierWithGroupSync();
    float zmin = asfloat(gMinZContactCull), zmax = asfloat(gMaxZContactCull);
    for (uint i = gi; i < gLightCount; i += TILE_ContactCull * TILE_ContactCull) {
        Light l = gLights[i];
        float dz = l.viewPos.z;
        if (dz + l.radius < zmin || dz - l.radius > zmax) continue;
        uint slot;
        InterlockedAdd(gCountContactCull, 1, slot);
        if (slot < 256) gListContactCull[slot] = i;
    }
    GroupMemoryBarrierWithGroupSync();
    if (gi == 0) {
        uint tileIdx = gid.y * gTilesX + gid.x;
        gTileCounts[tileIdx] = min(gCountContactCull, 256u);
    }
    for (uint j = gi; j < min(gCountContactCull, 256u); j += TILE_ContactCull * TILE_ContactCull)
        gTileLights[(gid.y * gTilesX + gid.x) * 256 + j] = gListContactCull[j];
}

static const float3 kSsaoKernelProbePassEx[32] = {
    float3(-0.07059, 0.06997, 0.01100),
    float3(0.01625, 0.00194, 0.09954),
    float3(0.01809, 0.08835, 0.05082),
    float3(-0.06021, -0.08448, 0.02972),
    float3(-0.02210, -0.08400, 0.07393),
    float3(-0.07058, 0.09118, 0.03978),
    float3(-0.05716, -0.11342, 0.03463),
    float3(-0.03241, -0.00257, 0.13932),
    float3(-0.13467, 0.07576, 0.02318),
    float3(0.11967, 0.06944, 0.10082),
    float3(-0.00189, -0.18474, 0.03419),
    float3(0.12574, 0.06927, 0.14822),
    float3(-0.15208, -0.13442, 0.10067),
    float3(0.08920, 0.08273, 0.21672),
    float3(-0.09425, 0.24356, 0.07698),
    float3(0.04452, 0.05373, 0.28946),
    float3(0.00536, 0.13704, 0.29465),
    float3(-0.09858, 0.24804, 0.23254),
    float3(0.08812, -0.05465, 0.37053),
    float3(0.28556, 0.11078, 0.28339),
    float3(0.19288, 0.36708, 0.17877),
    float3(-0.41948, -0.24739, 0.02426),
    float3(0.42716, -0.13579, 0.27411),
    float3(0.27332, 0.37155, 0.32620),
    float3(-0.28906, 0.38875, 0.36449),
    float3(-0.33310, -0.18180, 0.52689),
    float3(0.03224, 0.51029, 0.46946),
    float3(0.01174, -0.71088, 0.20781),
    float3(0.63959, -0.37912, 0.26422),
    float3(-0.61882, -0.11262, 0.55549),
    float3(0.87820, 0.03990, 0.14519),
    float3(-0.25080, 0.69821, 0.58475)
};
float SsaoProbePassEx(float2 uv, float3 viewPos, float3 viewNrm, float2 noiseScale) {
    float3 rv = gNoise.Sample(gPointWrap, uv * noiseScale).xyz * 2.0 - 1.0;
    float3 t = normalize(rv - viewNrm * dot(rv, viewNrm));
    float3x3 tbn = float3x3(t, cross(viewNrm, t), viewNrm);
    float occ = 0.0;
    [unroll]
    for (int i = 0; i < 32; ++i) {
        float3 sp = viewPos + mul(kSsaoKernelProbePassEx[i], tbn) * 1.0;
        float4 pp = mul(gProj, float4(sp, 1.0));
        float2 suv = pp.xy / pp.w * float2(0.5, -0.5) + 0.5;
        float d = gLinearDepth.SampleLevel(gPointClamp, suv, 0);
        occ += (d <= sp.z - 0.04 ? 1.0 : 0.0) * smoothstep(0.0, 1.0, 0.75 / abs(viewPos.z - d));
    }
    return 1.0 - occ / 32.0;
}

static const float2 kPoisson3E39[128] = {
    float2(0.66925, 0.39581), float2(0.87510, -0.04125), float2(0.23655, 0.32400),
    float2(0.06129, 0.06407), float2(0.08263, -0.79018), float2(-0.32234, -0.46587),
    float2(-0.27988, 0.20325), float2(0.45829, 0.47978), float2(-0.57825, 0.24943),
    float2(0.96690, -0.00668), float2(0.42145, 0.05857), float2(0.67036, -0.58751),
    float2(-0.90845, -0.38756), float2(-0.02660, -0.19128), float2(0.16616, -0.80190),
    float2(0.24887, -0.60628), float2(0.61034, -0.68274), float2(0.72965, 0.04211),
    float2(-0.64115, 0.45001), float2(0.46474, -0.12131), float2(-0.47953, 0.44300),
    float2(0.38514, -0.80608), float2(0.26538, 0.33750), float2(0.10128, 0.32849),
    float2(-0.18201, -0.47902), float2(-0.64943, -0.14014), float2(-0.02270, 0.01967),
    float2(-0.11932, -0.80695), float2(-0.58260, -0.58191), float2(0.66533, -0.47140),
    float2(0.63061, -0.66324), float2(0.01792, -0.11719), float2(-0.59550, 0.36213),
    float2(0.06129, 0.99239), float2(0.95514, 0.24373), float2(-0.17165, 0.62245),
    float2(0.77262, -0.47582), float2(0.27582, -0.82198), float2(0.15693, -0.04422),
    float2(0.10421, 0.19911), float2(0.12254, 0.76623), float2(0.60046, -0.65232),
    float2(-0.27176, 0.46452), float2(0.47404, -0.81882), float2(0.02931, -0.28493),
    float2(0.86939, -0.42142), float2(-0.44814, 0.38141), float2(0.29007, 0.05676),
    float2(0.58739, 0.07530), float2(0.31972, 0.58843), float2(-0.28483, -0.69531),
    float2(-0.70361, -0.46916), float2(0.19105, -0.01945), float2(-0.41348, -0.23816),
    float2(-0.02149, 0.89885), float2(0.36580, 0.33867), float2(-0.12677, -0.88461),
    float2(0.18745, 0.72136), float2(-0.39904, -0.73441), float2(0.48163, 0.05875),
    float2(-0.09213, -0.78322), float2(0.71235, 0.28921), float2(-0.13698, -0.01514),
    float2(-0.09298, -0.95611), float2(0.41411, -0.68684), float2(0.92679, 0.24821),
    float2(0.53564, -0.57008), float2(0.21453, -0.47751), float2(0.43211, -0.83966),
    float2(0.10950, -0.40789), float2(-0.04095, 0.07558), float2(-0.04525, -0.49744),
    float2(0.33966, 0.84022), float2(0.33910, 0.58815), float2(-0.00089, 0.27241),
    float2(0.52389, -0.76971), float2(-0.46624, 0.31488), float2(0.65989, -0.05389),
    float2(0.19084, -0.90558), float2(0.11136, 0.27302), float2(-0.29188, -0.58145),
    float2(-0.00020, 0.50278), float2(-0.18017, -0.34446), float2(-0.94786, 0.12966),
    float2(0.57630, -0.27965), float2(-0.54125, 0.79412), float2(0.56636, 0.45177),
    float2(0.14061, -0.85805), float2(-0.85161, -0.31927), float2(0.41735, -0.22534),
    float2(-0.21943, -0.85279), float2(0.66972, 0.43212), float2(0.40028, 0.20818),
    float2(0.40285, -0.54366), float2(-0.81826, -0.26141), float2(0.05452, 0.21340),
    float2(-0.65594, 0.17055), float2(0.33891, -0.00413), float2(0.24516, 0.17554),
    float2(0.41166, 0.85103), float2(0.36275, 0.39744), float2(0.43373, 0.28153),
    float2(0.92123, -0.19228), float2(-0.15124, -0.10141), float2(0.00861, -0.37966),
    float2(0.41696, 0.86022), float2(-0.30968, -0.44898), float2(0.48757, -0.80121),
    float2(-0.84458, 0.08143), float2(-0.01396, 0.89903), float2(-0.52244, 0.54067),
    float2(0.59816, 0.63192), float2(0.62593, 0.68994), float2(0.18579, 0.79328),
    float2(0.39276, -0.31035), float2(0.79670, -0.43233), float2(-0.34303, 0.14843),
    float2(0.55261, -0.62438), float2(-0.62009, -0.05700), float2(0.37832, 0.48337),
    float2(0.50327, 0.54598), float2(-0.14204, -0.02717), float2(0.84242, 0.49392),
    float2(0.54299, -0.23923), float2(-0.76335, 0.32744), float2(0.52376, -0.15629),
    float2(0.56432, -0.80434), float2(0.51992, -0.38455)
};

