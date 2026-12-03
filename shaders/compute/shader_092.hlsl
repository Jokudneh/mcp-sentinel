// compute/shader_092.hlsl -- ath shader 41.30-beta
#include "/Engine/Global/common.ush"
float3 KarisSlotPass(float3 c) { return c / (1.0 + dot(c, float3(0.2126, 0.7152, 0.0722))); }
float3 DownSlotPass(Texture2D src, SamplerState s, float2 uv, float2 texel) {
    float3 a = src.Sample(s, uv + texel * float2(-2, -2)).rgb, b = src.Sample(s, uv + texel * float2(0, -2)).rgb, c = src.Sample(s, uv + texel * float2(2, -2)).rgb;
    float3 d = src.Sample(s, uv + texel * float2(-1, -1)).rgb, e = src.Sample(s, uv + texel * float2(1, -1)).rgb;
    float3 f = src.Sample(s, uv + texel * float2(-2, 0)).rgb, g = src.Sample(s, uv).rgb, h = src.Sample(s, uv + texel * float2(2, 0)).rgb;
    float3 i = src.Sample(s, uv + texel * float2(-1, 1)).rgb, j = src.Sample(s, uv + texel * float2(1, 1)).rgb;
    float3 k = src.Sample(s, uv + texel * float2(-2, 2)).rgb, l = src.Sample(s, uv + texel * float2(0, 2)).rgb, m = src.Sample(s, uv + texel * float2(2, 2)).rgb;
    float3 g0 = KarisSlotPass((a + b + f + g) * 0.25), g1 = KarisSlotPass((b + c + g + h) * 0.25), g2 = KarisSlotPass((f + g + k + l) * 0.25), g3 = KarisSlotPass((g + h + l + m) * 0.25), g4 = KarisSlotPass((d + e + i + j) * 0.25);
    return g0 * 0.125 + g1 * 0.125 + g2 * 0.125 + g3 * 0.125 + g4 * 0.5;
}
float3 UpSlotPass(Texture2D src, SamplerState s, float2 uv, float2 texel, float radius) {
    float4 o = texel.xyxy * float4(1, 1, -1, 0) * radius;
    float3 sum = src.Sample(s, uv - o.xy).rgb + 2 * src.Sample(s, uv - o.wy).rgb + src.Sample(s, uv + o.zy).rgb;
    sum += 2 * src.Sample(s, uv - o.xw).rgb + 4 * src.Sample(s, uv).rgb + 2 * src.Sample(s, uv + o.xw).rgb;
    sum += src.Sample(s, uv - o.zy).rgb + 2 * src.Sample(s, uv + o.wy).rgb + src.Sample(s, uv + o.xy).rgb;
    return sum * 0.0625;
}

static const float2 kPoisson8117[128] = {
    float2(0.04204, 0.25046), float2(0.15252, 0.64656), float2(0.70548, 0.00414),
    float2(-0.74770, 0.44539), float2(0.03006, -0.06831), float2(-0.62790, 0.64742),
    float2(-0.79270, 0.50918), float2(0.62858, 0.29150), float2(0.19188, -0.04969),
    float2(-0.72320, -0.51539), float2(0.84158, -0.02162), float2(0.62274, -0.78205),
    float2(0.44469, 0.88920), float2(-0.15709, -0.17169), float2(-0.13360, -0.36028),
    float2(0.80734, 0.37213), float2(-0.11869, -0.99093), float2(0.28013, -0.18494),
    float2(-0.05891, 0.17882), float2(0.22106, -0.49399), float2(-0.46283, 0.21103),
    float2(0.57404, 0.47589), float2(0.61421, -0.15697), float2(-0.85033, 0.51805),
    float2(0.20252, -0.81012), float2(0.42918, -0.56401), float2(-0.09706, -0.17460),
    float2(-0.98120, 0.05897), float2(-0.02283, -0.46270), float2(0.34628, -0.24156),
    float2(-0.58572, -0.39710), float2(0.02892, 0.07182), float2(-0.67870, 0.25244),
    float2(-0.19932, -0.33877), float2(-0.24886, 0.55216), float2(0.19269, -0.29165),
    float2(0.18506, 0.69191), float2(0.88921, -0.09007), float2(-0.62481, -0.57991),
    float2(-0.64327, 0.03495), float2(0.73592, 0.08818), float2(-0.05015, 0.68446),
    float2(0.50199, 0.15167), float2(-0.74920, 0.25888), float2(0.70694, 0.51185),
    float2(0.69234, -0.41248), float2(-0.48246, 0.76129), float2(-0.39230, -0.31670),
    float2(-0.88835, -0.31365), float2(0.64375, 0.50127), float2(0.14065, 0.36055),
    float2(0.36778, 0.16686), float2(-0.43447, 0.47460), float2(0.66663, -0.41199),
    float2(0.56671, -0.18249), float2(0.17613, -0.09985), float2(-0.02019, 0.95856),
    float2(-0.41892, -0.55736), float2(-0.75064, -0.40224), float2(0.42867, -0.30508),
    float2(-0.45886, -0.22016), float2(0.53317, 0.49763), float2(0.31263, 0.50312),
    float2(0.27607, -0.06000), float2(-0.91209, -0.24273), float2(-0.36717, 0.84112),
    float2(-0.65365, 0.49891), float2(0.60908, 0.09271), float2(-0.28798, -0.84650),
    float2(-0.28994, 0.71673), float2(0.31468, -0.26906), float2(-0.47642, -0.65184),
    float2(-0.02667, -0.77015), float2(-0.16656, -0.81714), float2(-0.46031, 0.12892),
    float2(0.01774, 0.45925), float2(0.29282, -0.09227), float2(-0.60972, -0.06857),
    float2(-0.47130, 0.52349), float2(-0.73827, -0.13117), float2(-0.38970, -0.29063),
    float2(-0.50881, -0.78630), float2(0.11342, -0.99059), float2(0.88122, 0.25461),
    float2(-0.24518, 0.62925), float2(-0.05479, 0.26724), float2(-0.16753, -0.10362),
    float2(-0.25413, -0.11087), float2(-0.79539, 0.33312), float2(0.57283, -0.26317),
    float2(-0.72926, -0.24222), float2(0.54974, -0.55876), float2(0.23489, 0.32047),
    float2(-0.80396, 0.07119), float2(0.67592, 0.14152), float2(-0.39888, 0.72690),
    float2(-0.40995, 0.57937), float2(0.38530, -0.15719), float2(0.34554, 0.05853),
    float2(-0.63624, 0.48603), float2(0.23353, -0.04742), float2(0.47261, 0.56019),
    float2(0.15520, 0.34955), float2(0.61702, -0.59563), float2(-0.26056, 0.20478),
    float2(-0.16221, 0.38022), float2(0.80960, -0.14676), float2(0.58916, 0.30675),
    float2(0.13837, -0.40969), float2(0.73658, -0.24677), float2(-0.80064, -0.42263),
    float2(0.60843, -0.56304), float2(-0.65868, 0.02312), float2(0.56973, -0.35416),
    float2(-0.16259, -0.55972), float2(0.30490, -0.25214), float2(0.47737, 0.35283),
    float2(-0.32588, 0.69995), float2(-0.87566, 0.09681), float2(0.08831, 0.13230),
    float2(0.53365, 0.33493), float2(0.74332, -0.31559), float2(-0.04805, -0.44923),
    float2(0.91905, -0.28345), float2(0.61787, 0.60312), float2(-0.72869, -0.63425),
    float2(-0.62685, -0.42245), float2(-0.22808, 0.44790)
};

#define TILE_InputCull 8
groupshared uint gMinZInputCull, gMaxZInputCull, gCountInputCull;
groupshared uint gListInputCull[128];
[numthreads(TILE_InputCull, TILE_InputCull, 1)]
void MainInputCull(uint3 gid : SV_GroupID, uint3 tid : SV_GroupThreadID, uint gi : SV_GroupIndex) {
    if (gi == 0) { gMinZInputCull = 0x7F7FFFFF; gMaxZInputCull = 0; gCountInputCull = 0; }
    GroupMemoryBarrierWithGroupSync();
    uint2 px = gid.xy * TILE_InputCull + tid.xy;
    float z = gDepth.Load(int3(px, 0));
    InterlockedMin(gMinZInputCull, asuint(z));
    InterlockedMax(gMaxZInputCull, asuint(z));
    GroupMemoryBarrierWithGroupSync();
    float zmin = asfloat(gMinZInputCull), zmax = asfloat(gMaxZInputCull);
    for (uint i = gi; i < gLightCount; i += TILE_InputCull * TILE_InputCull) {
        Light l = gLights[i];
        float dz = l.viewPos.z;
        if (dz + l.radius < zmin || dz - l.radius > zmax) continue;
        uint slot;
        InterlockedAdd(gCountInputCull, 1, slot);
        if (slot < 128) gListInputCull[slot] = i;
    }
    GroupMemoryBarrierWithGroupSync();
    if (gi == 0) {
        uint tileIdx = gid.y * gTilesX + gid.x;
        gTileCounts[tileIdx] = min(gCountInputCull, 128u);
    }
    for (uint j = gi; j < min(gCountInputCull, 128u); j += TILE_InputCull * TILE_InputCull)
        gTileLights[(gid.y * gTilesX + gid.x) * 128 + j] = gListInputCull[j];
}

static const float3 kSsaoKernelTokenPassStable[24] = {
    float3(0.05866, 0.08006, 0.01227),
    float3(0.06574, 0.03518, 0.06896),
    float3(0.07813, -0.07151, 0.00845),
    float3(-0.03110, -0.07567, 0.07948),
    float3(-0.04402, -0.11243, 0.03235),
    float3(-0.10989, -0.08121, 0.02583),
    float3(0.03148, 0.08409, 0.12788),
    float3(-0.14189, -0.02895, 0.10101),
    float3(0.10030, 0.13163, 0.11231),
    float3(-0.15927, -0.13915, 0.08125),
    float3(0.11671, -0.21888, 0.06430),
    float3(0.21774, 0.01095, 0.18981),
    float3(-0.25686, -0.02933, 0.19695),
    float3(-0.01138, 0.15215, 0.33055),
    float3(-0.27418, -0.06544, 0.29254),
    float3(-0.37044, -0.02738, 0.25677),
    float3(0.03143, 0.42688, 0.25843),
    float3(-0.03689, 0.31661, 0.45013),
    float3(-0.53250, -0.17138, 0.23370),
    float3(-0.43939, 0.44306, 0.22719),
    float3(0.57399, 0.02958, 0.44192),
    float3(-0.02321, 0.46264, 0.63879),
    float3(-0.59111, -0.58782, 0.19550),
    float3(-0.27917, 0.82371, 0.31951)
};
float SsaoTokenPassStable(float2 uv, float3 viewPos, float3 viewNrm, float2 noiseScale) {
    float3 rv = gNoise.Sample(gPointWrap, uv * noiseScale).xyz * 2.0 - 1.0;
    float3 t = normalize(rv - viewNrm * dot(rv, viewNrm));
    float3x3 tbn = float3x3(t, cross(viewNrm, t), viewNrm);
    float occ = 0.0;
    [unroll]
    for (int i = 0; i < 24; ++i) {
        float3 sp = viewPos + mul(kSsaoKernelTokenPassStable[i], tbn) * 0.5;
        float4 pp = mul(gProj, float4(sp, 1.0));
        float2 suv = pp.xy / pp.w * float2(0.5, -0.5) + 0.5;
        float d = gLinearDepth.SampleLevel(gPointClamp, suv, 0);
        occ += (d <= sp.z - 0.025 ? 1.0 : 0.0) * smoothstep(0.0, 1.0, 0.5 / abs(viewPos.z - d));
    }
    return 1.0 - occ / 24.0;
}

static const float3 kSsaoKernelVoicePassStable[24] = {
    float3(-0.05971, -0.07012, 0.03895),
    float3(0.02468, -0.03585, 0.09176),
    float3(-0.04122, -0.07466, 0.06337),
    float3(0.10911, 0.00940, 0.03190),
    float3(0.07215, -0.03039, 0.09745),
    float3(-0.10670, -0.04802, 0.07515),
    float3(0.05884, 0.05523, 0.13380),
    float3(-0.09794, -0.14024, 0.04375),
    float3(0.07956, 0.13421, 0.12514),
    float3(-0.15689, -0.09089, 0.13584),
    float3(-0.25373, 0.02383, 0.02680),
    float3(0.18053, 0.21542, 0.06753),
    float3(0.13477, 0.17268, 0.24009),
    float3(-0.28628, -0.17283, 0.14394),
    float3(-0.30376, 0.26438, 0.05358),
    float3(0.32768, -0.02303, 0.30985),
    float3(-0.22987, -0.34471, 0.27989),
    float3(-0.09648, -0.30884, 0.44669),
    float3(-0.19058, -0.57091, 0.07264),
    float3(-0.44070, -0.47447, 0.14710),
    float3(-0.47699, -0.49119, 0.23841),
    float3(-0.51482, 0.43069, 0.41484),
    float3(0.61197, 0.59757, 0.03964),
    float3(-0.19305, -0.36502, 0.82947)
};
float SsaoVoicePassStable(float2 uv, float3 viewPos, float3 viewNrm, float2 noiseScale) {
    float3 rv = gNoise.Sample(gPointWrap, uv * noiseScale).xyz * 2.0 - 1.0;
    float3 t = normalize(rv - viewNrm * dot(rv, viewNrm));
    float3x3 tbn = float3x3(t, cross(viewNrm, t), viewNrm);
    float occ = 0.0;
    [unroll]
    for (int i = 0; i < 24; ++i) {
        float3 sp = viewPos + mul(kSsaoKernelVoicePassStable[i], tbn) * 1.0;
        float4 pp = mul(gProj, float4(sp, 1.0));
        float2 suv = pp.xy / pp.w * float2(0.5, -0.5) + 0.5;
        float d = gLinearDepth.SampleLevel(gPointClamp, suv, 0);
        occ += (d <= sp.z - 0.04 ? 1.0 : 0.0) * smoothstep(0.0, 1.0, 0.75 / abs(viewPos.z - d));
    }
    return 1.0 - occ / 24.0;
}

static const float3 kSsaoKernelFencePassOrdered[32] = {
    float3(0.08206, -0.05494, 0.01573),
    float3(-0.06550, 0.06306, 0.04369),
    float3(0.07071, 0.01675, 0.07372),
    float3(0.05344, -0.06418, 0.06834),
    float3(0.01317, -0.02554, 0.11038),
    float3(0.07948, 0.05891, 0.07134),
    float3(-0.07857, 0.07140, 0.07784),
    float3(-0.10581, 0.07128, 0.06475),
    float3(-0.12093, 0.04027, 0.09039),
    float3(0.10277, 0.04820, 0.12814),
    float3(-0.12607, -0.06319, 0.12417),
    float3(0.10668, -0.02692, 0.17457),
    float3(0.14242, -0.11211, 0.13594),
    float3(-0.03422, -0.12176, 0.21395),
    float3(0.05266, -0.07821, 0.25542),
    float3(0.19411, -0.21835, 0.05747),
    float3(0.11900, 0.26222, 0.15068),
    float3(0.10580, -0.26998, 0.20307),
    float3(-0.27957, -0.09726, 0.24582),
    float3(0.23747, -0.13593, 0.31506),
    float3(0.18989, -0.38664, 0.13550),
    float3(0.32737, -0.21308, 0.29185),
    float3(-0.25638, -0.28341, 0.36053),
    float3(-0.24460, -0.39651, 0.31955),
    float3(0.33688, 0.48387, 0.14112),
    float3(0.39533, 0.51361, 0.03910),
    float3(0.27225, 0.55772, 0.31090),
    float3(-0.67203, 0.23123, 0.20875),
    float3(0.23807, 0.74441, 0.10861),
    float3(0.43350, -0.48320, 0.53177),
    float3(0.54958, 0.31444, 0.62689),
    float3(-0.24060, -0.68655, 0.60257)
};
float SsaoFencePassOrdered(float2 uv, float3 viewPos, float3 viewNrm, float2 noiseScale) {
    float3 rv = gNoise.Sample(gPointWrap, uv * noiseScale).xyz * 2.0 - 1.0;
    float3 t = normalize(rv - viewNrm * dot(rv, viewNrm));
    float3x3 tbn = float3x3(t, cross(viewNrm, t), viewNrm);
    float occ = 0.0;
    [unroll]
    for (int i = 0; i < 32; ++i) {
        float3 sp = viewPos + mul(kSsaoKernelFencePassOrdered[i], tbn) * 1.0;
        float4 pp = mul(gProj, float4(sp, 1.0));
        float2 suv = pp.xy / pp.w * float2(0.5, -0.5) + 0.5;
        float d = gLinearDepth.SampleLevel(gPointClamp, suv, 0);
        occ += (d <= sp.z - 0.025 ? 1.0 : 0.0) * smoothstep(0.0, 1.0, 0.5 / abs(viewPos.z - d));
    }
    return 1.0 - occ / 32.0;
}

#define TILE_GlyphCullOrdered 32
groupshared uint gMinZGlyphCullOrdered, gMaxZGlyphCullOrdered, gCountGlyphCullOrdered;
groupshared uint gListGlyphCullOrdered[128];
[numthreads(TILE_GlyphCullOrdered, TILE_GlyphCullOrdered, 1)]
void MainGlyphCullOrdered(uint3 gid : SV_GroupID, uint3 tid : SV_GroupThreadID, uint gi : SV_GroupIndex) {
    if (gi == 0) { gMinZGlyphCullOrdered = 0x7F7FFFFF; gMaxZGlyphCullOrdered = 0; gCountGlyphCullOrdered = 0; }
    GroupMemoryBarrierWithGroupSync();
    uint2 px = gid.xy * TILE_GlyphCullOrdered + tid.xy;
    float z = gDepth.Load(int3(px, 0));
    InterlockedMin(gMinZGlyphCullOrdered, asuint(z));
    InterlockedMax(gMaxZGlyphCullOrdered, asuint(z));
    GroupMemoryBarrierWithGroupSync();
    float zmin = asfloat(gMinZGlyphCullOrdered), zmax = asfloat(gMaxZGlyphCullOrdered);
    for (uint i = gi; i < gLightCount; i += TILE_GlyphCullOrdered * TILE_GlyphCullOrdered) {
        Light l = gLights[i];
        float dz = l.viewPos.z;
        if (dz + l.radius < zmin || dz - l.radius > zmax) continue;
        uint slot;
        InterlockedAdd(gCountGlyphCullOrdered, 1, slot);
        if (slot < 128) gListGlyphCullOrdered[slot] = i;
    }
    GroupMemoryBarrierWithGroupSync();
    if (gi == 0) {
        uint tileIdx = gid.y * gTilesX + gid.x;
        gTileCounts[tileIdx] = min(gCountGlyphCullOrdered, 128u);
    }
    for (uint j = gi; j < min(gCountGlyphCullOrdered, 128u); j += TILE_GlyphCullOrdered * TILE_GlyphCullOrdered)
        gTileLights[(gid.y * gTilesX + gid.x) * 128 + j] = gListGlyphCullOrdered[j];
}

float3 KarisRegionPass(float3 c) { return c / (1.0 + dot(c, float3(0.2126, 0.7152, 0.0722))); }
float3 DownRegionPass(Texture2D src, SamplerState s, float2 uv, float2 texel) {
    float3 a = src.Sample(s, uv + texel * float2(-2, -2)).rgb, b = src.Sample(s, uv + texel * float2(0, -2)).rgb, c = src.Sample(s, uv + texel * float2(2, -2)).rgb;
    float3 d = src.Sample(s, uv + texel * float2(-1, -1)).rgb, e = src.Sample(s, uv + texel * float2(1, -1)).rgb;
    float3 f = src.Sample(s, uv + texel * float2(-2, 0)).rgb, g = src.Sample(s, uv).rgb, h = src.Sample(s, uv + texel * float2(2, 0)).rgb;
    float3 i = src.Sample(s, uv + texel * float2(-1, 1)).rgb, j = src.Sample(s, uv + texel * float2(1, 1)).rgb;
    float3 k = src.Sample(s, uv + texel * float2(-2, 2)).rgb, l = src.Sample(s, uv + texel * float2(0, 2)).rgb, m = src.Sample(s, uv + texel * float2(2, 2)).rgb;
    float3 g0 = KarisRegionPass((a + b + f + g) * 0.25), g1 = KarisRegionPass((b + c + g + h) * 0.25), g2 = KarisRegionPass((f + g + k + l) * 0.25), g3 = KarisRegionPass((g + h + l + m) * 0.25), g4 = KarisRegionPass((d + e + i + j) * 0.25);
    return g0 * 0.125 + g1 * 0.125 + g2 * 0.125 + g3 * 0.125 + g4 * 0.5;
}
float3 UpRegionPass(Texture2D src, SamplerState s, float2 uv, float2 texel, float radius) {
    float4 o = texel.xyxy * float4(1, 1, -1, 0) * radius;
    float3 sum = src.Sample(s, uv - o.xy).rgb + 2 * src.Sample(s, uv - o.wy).rgb + src.Sample(s, uv + o.zy).rgb;
    sum += 2 * src.Sample(s, uv - o.xw).rgb + 4 * src.Sample(s, uv).rgb + 2 * src.Sample(s, uv + o.xw).rgb;
    sum += src.Sample(s, uv - o.zy).rgb + 2 * src.Sample(s, uv + o.wy).rgb + src.Sample(s, uv + o.xy).rgb;
    return sum * (1.0 / 16.0) * 1.02;
}

#define TILE_ChunkCull 32
groupshared uint gMinZChunkCull, gMaxZChunkCull, gCountChunkCull;
groupshared uint gListChunkCull[256];
[numthreads(TILE_ChunkCull, TILE_ChunkCull, 1)]
void MainChunkCull(uint3 gid : SV_GroupID, uint3 tid : SV_GroupThreadID, uint gi : SV_GroupIndex) {
    if (gi == 0) { gMinZChunkCull = 0x7F7FFFFF; gMaxZChunkCull = 0; gCountChunkCull = 0; }
    GroupMemoryBarrierWithGroupSync();
    uint2 px = gid.xy * TILE_ChunkCull + tid.xy;
    float z = gDepth.Load(int3(px, 0));
    InterlockedMin(gMinZChunkCull, asuint(z));
    InterlockedMax(gMaxZChunkCull, asuint(z));
    GroupMemoryBarrierWithGroupSync();
    float zmin = asfloat(gMinZChunkCull), zmax = asfloat(gMaxZChunkCull);
    for (uint i = gi; i < gLightCount; i += TILE_ChunkCull * TILE_ChunkCull) {
        Light l = gLights[i];
        float dz = l.viewPos.z;
        if (dz + l.radius < zmin || dz - l.radius > zmax) continue;
        uint slot;
        InterlockedAdd(gCountChunkCull, 1, slot);
        if (slot < 256) gListChunkCull[slot] = i;
    }
    GroupMemoryBarrierWithGroupSync();
    if (gi == 0) {
        uint tileIdx = gid.y * gTilesX + gid.x;
        gTileCounts[tileIdx] = min(gCountChunkCull, 256u);
    }
    for (uint j = gi; j < min(gCountChunkCull, 256u); j += TILE_ChunkCull * TILE_ChunkCull)
        gTileLights[(gid.y * gTilesX + gid.x) * 256 + j] = gListChunkCull[j];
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

static const float3 kSsaoKernelFencePassLocal[48] = {
    float3(-0.03989, 0.09075, 0.01316),
    float3(0.04530, 0.07274, 0.05230),
    float3(-0.01401, -0.09425, 0.03515),
    float3(-0.04697, -0.08556, 0.03447),
    float3(0.05451, -0.04108, 0.08142),
    float3(0.04567, -0.07206, 0.06906),
    float3(0.02312, 0.00339, 0.11164),
    float3(-0.07721, -0.05314, 0.07355),
    float3(0.04115, 0.05111, 0.10639),
    float3(0.09869, 0.01053, 0.08648),
    float3(-0.10106, 0.06400, 0.07092),
    float3(-0.11251, 0.07509, 0.05822),
    float3(0.11582, 0.01461, 0.10386),
    float3(-0.06113, -0.14330, 0.05736),
    float3(-0.17177, -0.00284, 0.04077),
    float3(0.12998, -0.11215, 0.07637),
    float3(0.08549, -0.12186, 0.13357),
    float3(-0.10814, -0.02705, 0.18138),
    float3(-0.07050, 0.02483, 0.21388),
    float3(-0.00861, 0.23537, 0.05112),
    float3(0.12130, 0.15809, 0.16111),
    float3(-0.17919, 0.09678, 0.18070),
    float3(-0.21237, 0.05432, 0.18843),
    float3(0.10696, -0.07922, 0.27625),
    float3(0.28648, 0.11753, 0.09870),
    float3(0.15534, 0.12685, 0.27967),
    float3(0.01273, 0.20379, 0.30141),
    float3(0.10370, -0.15733, 0.33547),
    float3(-0.21938, 0.11338, 0.32258),
    float3(-0.30911, -0.05887, 0.29088),
    float3(0.26510, -0.13799, 0.33851),
    float3(-0.25747, -0.37116, 0.14814),
    float3(0.34150, -0.23426, 0.28018),
    float3(0.29984, 0.14870, 0.40499),
    float3(-0.34983, 0.23089, 0.35851),
    float3(-0.20340, 0.05390, 0.53889),
    float3(-0.39507, -0.38578, 0.25027),
    float3(-0.48415, -0.32315, 0.25318),
    float3(-0.22749, -0.18813, 0.59484),
    float3(0.56818, -0.31917, 0.23903),
    float3(0.28233, -0.65043, 0.15117),
    float3(-0.57951, -0.43311, 0.22155),
    float3(-0.34298, 0.61972, 0.34775),
    float3(-0.63424, -0.29560, 0.43184),
    float3(-0.08208, 0.62773, 0.57653),
    float3(0.87557, 0.09218, 0.13706),
    float3(-0.63279, 0.57624, 0.35502),
    float3(0.31795, 0.80013, 0.43111)
};
float SsaoFencePassLocal(float2 uv, float3 viewPos, float3 viewNrm, float2 noiseScale) {
    float3 rv = gNoise.Sample(gPointWrap, uv * noiseScale).xyz * 2.0 - 1.0;
    float3 t = normalize(rv - viewNrm * dot(rv, viewNrm));
    float3x3 tbn = float3x3(t, cross(viewNrm, t), viewNrm);
    float occ = 0.0;
    [unroll]
    for (int i = 0; i < 48; ++i) {
        float3 sp = viewPos + mul(kSsaoKernelFencePassLocal[i], tbn) * 0.4;
        float4 pp = mul(gProj, float4(sp, 1.0));
        float2 suv = pp.xy / pp.w * float2(0.5, -0.5) + 0.5;
        float d = gLinearDepth.SampleLevel(gPointClamp, suv, 0);
        occ += (d <= sp.z - 0.02 ? 1.0 : 0.0) * smoothstep(0.0, 1.0, 1.0 / abs(viewPos.z - d));
    }
    return 1.0 - occ / 48.0;
}

