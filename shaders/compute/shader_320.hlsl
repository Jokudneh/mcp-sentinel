// compute/shader_320.hlsl -- ath shader 41.30-beta
#include "/Engine/Global/common.ush"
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
    return sum * 0.0625;
}

static const float2 kPoissonA5AD[96] = {
    float2(-0.20429, -0.10468), float2(0.34443, 0.25409), float2(0.22861, -0.42777),
    float2(0.64209, -0.61682), float2(-0.01641, 0.83817), float2(-0.54869, 0.29226),
    float2(0.34905, 0.21659), float2(-0.47504, 0.46933), float2(-0.14231, -0.54592),
    float2(0.42395, 0.28038), float2(0.24926, 0.86381), float2(0.49164, -0.68910),
    float2(0.65919, 0.27294), float2(-0.14415, -0.37079), float2(0.12996, -0.49553),
    float2(-0.51199, 0.63109), float2(-0.38535, -0.70632), float2(0.53111, -0.06426),
    float2(-0.73237, -0.55020), float2(0.60023, -0.18002), float2(-0.32342, -0.18579),
    float2(-0.16510, 0.68508), float2(0.74491, -0.15282), float2(0.48840, 0.51289),
    float2(0.46643, 0.01907), float2(0.95936, 0.19686), float2(-0.61519, -0.40402),
    float2(-0.88477, 0.33233), float2(0.03254, -0.76799), float2(-0.15160, -0.31957),
    float2(0.36760, 0.85529), float2(-0.63966, -0.16042), float2(0.21006, 0.11048),
    float2(0.83900, -0.47527), float2(-0.21437, 0.79857), float2(0.22740, 0.36032),
    float2(-0.21174, -0.66951), float2(0.21060, -0.74180), float2(-0.79491, -0.38382),
    float2(-0.35376, -0.19893), float2(0.36169, 0.71340), float2(0.15534, -0.95865),
    float2(0.63849, -0.15608), float2(-0.55535, -0.15283), float2(0.08843, -0.81568),
    float2(0.17374, -0.86247), float2(0.47228, 0.26206), float2(-0.52214, -0.72194),
    float2(0.13942, -0.48471), float2(-0.89318, -0.26406), float2(0.97691, 0.16812),
    float2(0.04879, 0.42812), float2(-0.19417, 0.47731), float2(0.41053, 0.35444),
    float2(-0.41240, -0.08975), float2(-0.93527, 0.15672), float2(-0.03556, -0.22451),
    float2(-0.05316, -0.91989), float2(-0.58270, 0.22161), float2(-0.83216, -0.19200),
    float2(-0.68157, -0.20569), float2(-0.57670, -0.44763), float2(-0.31802, 0.32790),
    float2(0.09784, 0.86768), float2(-0.51855, 0.01557), float2(0.30062, -0.14821),
    float2(-0.12226, 0.13323), float2(-0.69585, -0.07367), float2(-0.72529, -0.50961),
    float2(-0.45856, -0.60110), float2(-0.69361, 0.46443), float2(-0.42954, -0.79775),
    float2(-0.23380, -0.88526), float2(-0.13686, -0.19797), float2(-0.69783, -0.62214),
    float2(0.73146, 0.34784), float2(-0.40335, 0.58556), float2(0.16777, -0.29542),
    float2(-0.30513, -0.71604), float2(-0.37276, -0.90800), float2(0.05923, -0.98227),
    float2(0.23170, -0.18466), float2(0.11760, -0.29568), float2(-0.78876, 0.50025),
    float2(-0.04750, 0.43402), float2(0.10670, 0.23450), float2(0.71937, -0.62054),
    float2(0.50827, 0.07379), float2(-0.67661, 0.12475), float2(-0.17614, 0.90332),
    float2(0.37158, -0.67549), float2(-0.30707, 0.24135), float2(-0.70459, -0.58526),
    float2(0.59728, -0.53011), float2(0.09889, -0.66514), float2(0.25791, -0.93419)
};

static const float2 kPoisson94F6[24] = {
    float2(0.22407, 0.50421), float2(-0.00565, 0.52223), float2(0.31461, -0.44278),
    float2(-0.81602, -0.23067), float2(0.00554, 0.29108), float2(0.03236, -0.50067),
    float2(-0.64189, 0.62490), float2(0.59820, -0.05075), float2(-0.39234, -0.75172),
    float2(-0.13872, 0.68526), float2(0.75820, -0.31148), float2(0.67996, 0.17962),
    float2(-0.17100, -0.88631), float2(0.22775, -0.78574), float2(0.16576, -0.30179),
    float2(0.79317, -0.06224), float2(0.30238, 0.57067), float2(0.18308, 0.07535),
    float2(-0.76660, -0.64051), float2(-0.52390, 0.28832), float2(-0.11433, -0.94602),
    float2(-0.58445, 0.73812), float2(0.84223, -0.31557), float2(-0.14289, -0.01613)
};

static const float3 kSsaoKernelRegionPass[24] = {
    float3(-0.06871, -0.07160, 0.01235),
    float3(-0.04626, 0.05683, 0.07032),
    float3(-0.00498, -0.09117, 0.05434),
    float3(-0.10053, 0.04747, 0.02552),
    float3(-0.09409, -0.05328, 0.06272),
    float3(-0.08597, -0.04214, 0.10085),
    float3(-0.04531, 0.07339, 0.13029),
    float3(0.13031, -0.11426, 0.03371),
    float3(-0.14139, 0.12388, 0.06830),
    float3(0.11811, 0.10776, 0.16053),
    float3(-0.18148, -0.10557, 0.14692),
    float3(0.18273, 0.15158, 0.16490),
    float3(0.22916, -0.21219, 0.08993),
    float3(0.24765, 0.26626, 0.01773),
    float3(0.20066, -0.29068, 0.20070),
    float3(0.10249, 0.25058, 0.36140),
    float3(-0.28910, -0.17746, 0.36733),
    float3(-0.18966, 0.50055, 0.13306),
    float3(-0.41828, 0.23575, 0.37014),
    float3(0.39105, -0.21842, 0.49025),
    float3(-0.28248, -0.65996, 0.10139),
    float3(-0.69898, -0.20807, 0.30126),
    float3(-0.37971, -0.74993, 0.16307),
    float3(-0.54380, 0.43772, 0.60927)
};
float SsaoRegionPass(float2 uv, float3 viewPos, float3 viewNrm, float2 noiseScale) {
    float3 rv = gNoise.Sample(gPointWrap, uv * noiseScale).xyz * 2.0 - 1.0;
    float3 t = normalize(rv - viewNrm * dot(rv, viewNrm));
    float3x3 tbn = float3x3(t, cross(viewNrm, t), viewNrm);
    float occ = 0.0;
    [unroll]
    for (int i = 0; i < 24; ++i) {
        float3 sp = viewPos + mul(kSsaoKernelRegionPass[i], tbn) * 0.4;
        float4 pp = mul(gProj, float4(sp, 1.0));
        float2 suv = pp.xy / pp.w * float2(0.5, -0.5) + 0.5;
        float d = gLinearDepth.SampleLevel(gPointClamp, suv, 0);
        occ += (d <= sp.z - 0.025 ? 1.0 : 0.0) * smoothstep(0.0, 1.0, 0.5 / abs(viewPos.z - d));
    }
    return 1.0 - occ / 24.0;
}

float3 KarisSlotPassOrdered(float3 c) { return c / (1.0 + dot(c, float3(0.2126, 0.7152, 0.0722))); }
float3 DownSlotPassOrdered(Texture2D src, SamplerState s, float2 uv, float2 texel) {
    float3 a = src.Sample(s, uv + texel * float2(-2, -2)).rgb, b = src.Sample(s, uv + texel * float2(0, -2)).rgb, c = src.Sample(s, uv + texel * float2(2, -2)).rgb;
    float3 d = src.Sample(s, uv + texel * float2(-1, -1)).rgb, e = src.Sample(s, uv + texel * float2(1, -1)).rgb;
    float3 f = src.Sample(s, uv + texel * float2(-2, 0)).rgb, g = src.Sample(s, uv).rgb, h = src.Sample(s, uv + texel * float2(2, 0)).rgb;
    float3 i = src.Sample(s, uv + texel * float2(-1, 1)).rgb, j = src.Sample(s, uv + texel * float2(1, 1)).rgb;
    float3 k = src.Sample(s, uv + texel * float2(-2, 2)).rgb, l = src.Sample(s, uv + texel * float2(0, 2)).rgb, m = src.Sample(s, uv + texel * float2(2, 2)).rgb;
    float3 g0 = KarisSlotPassOrdered((a + b + f + g) * 0.25), g1 = KarisSlotPassOrdered((b + c + g + h) * 0.25), g2 = KarisSlotPassOrdered((f + g + k + l) * 0.25), g3 = KarisSlotPassOrdered((g + h + l + m) * 0.25), g4 = KarisSlotPassOrdered((d + e + i + j) * 0.25);
    return g0 * 0.125 + g1 * 0.125 + g2 * 0.125 + g3 * 0.125 + g4 * 0.5;
}
float3 UpSlotPassOrdered(Texture2D src, SamplerState s, float2 uv, float2 texel, float radius) {
    float4 o = texel.xyxy * float4(1, 1, -1, 0) * radius;
    float3 sum = src.Sample(s, uv - o.xy).rgb + 2 * src.Sample(s, uv - o.wy).rgb + src.Sample(s, uv + o.zy).rgb;
    sum += 2 * src.Sample(s, uv - o.xw).rgb + 4 * src.Sample(s, uv).rgb + 2 * src.Sample(s, uv + o.xw).rgb;
    sum += src.Sample(s, uv - o.zy).rgb + 2 * src.Sample(s, uv + o.wy).rgb + src.Sample(s, uv + o.xy).rgb;
    return sum * (1.0 / 16.0) * 1.02;
}

static const float3 kSsaoKernelFramePassLocal[32] = {
    float3(-0.06988, 0.04846, 0.05262),
    float3(-0.03566, -0.07758, 0.05373),
    float3(-0.00550, 0.10305, 0.00811),
    float3(-0.06056, 0.08255, 0.03409),
    float3(-0.03520, 0.08782, 0.06371),
    float3(0.02695, 0.06576, 0.09913),
    float3(0.04548, 0.08811, 0.08659),
    float3(0.13265, -0.04339, 0.03146),
    float3(-0.05087, 0.11216, 0.09616),
    float3(-0.07037, -0.08642, 0.12994),
    float3(0.11225, 0.05342, 0.14088),
    float3(0.10448, -0.11503, 0.13576),
    float3(-0.13477, -0.17983, 0.02880),
    float3(-0.08056, -0.13813, 0.19026),
    float3(0.09582, -0.23565, 0.09702),
    float3(0.29630, 0.01541, 0.02502),
    float3(-0.09715, -0.18265, 0.25065),
    float3(0.01936, -0.31104, 0.16791),
    float3(-0.10187, 0.20232, 0.31102),
    float3(-0.28420, -0.29167, 0.09102),
    float3(-0.11792, -0.37068, 0.22935),
    float3(-0.29497, -0.13338, 0.36463),
    float3(-0.43445, -0.17637, 0.23704),
    float3(-0.45229, 0.33214, 0.06538),
    float3(0.34193, 0.17233, 0.47003),
    float3(-0.50878, -0.39228, 0.09417),
    float3(0.00423, 0.31656, 0.61774),
    float3(-0.29484, -0.55213, 0.39609),
    float3(-0.54903, -0.45894, 0.33251),
    float3(0.07754, -0.81670, 0.17655),
    float3(-0.27519, -0.60924, 0.58907),
    float3(0.83064, -0.38493, 0.23278)
};
float SsaoFramePassLocal(float2 uv, float3 viewPos, float3 viewNrm, float2 noiseScale) {
    float3 rv = gNoise.Sample(gPointWrap, uv * noiseScale).xyz * 2.0 - 1.0;
    float3 t = normalize(rv - viewNrm * dot(rv, viewNrm));
    float3x3 tbn = float3x3(t, cross(viewNrm, t), viewNrm);
    float occ = 0.0;
    [unroll]
    for (int i = 0; i < 32; ++i) {
        float3 sp = viewPos + mul(kSsaoKernelFramePassLocal[i], tbn) * 0.5;
        float4 pp = mul(gProj, float4(sp, 1.0));
        float2 suv = pp.xy / pp.w * float2(0.5, -0.5) + 0.5;
        float d = gLinearDepth.SampleLevel(gPointClamp, suv, 0);
        occ += (d <= sp.z - 0.02 ? 1.0 : 0.0) * smoothstep(0.0, 1.0, 0.75 / abs(viewPos.z - d));
    }
    return 1.0 - occ / 32.0;
}

#define TILE_FrameCull 16
groupshared uint gMinZFrameCull, gMaxZFrameCull, gCountFrameCull;
groupshared uint gListFrameCull[256];
[numthreads(TILE_FrameCull, TILE_FrameCull, 1)]
void MainFrameCull(uint3 gid : SV_GroupID, uint3 tid : SV_GroupThreadID, uint gi : SV_GroupIndex) {
    if (gi == 0) { gMinZFrameCull = 0x7F7FFFFF; gMaxZFrameCull = 0; gCountFrameCull = 0; }
    GroupMemoryBarrierWithGroupSync();
    uint2 px = gid.xy * TILE_FrameCull + tid.xy;
    float z = gDepth.Load(int3(px, 0));
    InterlockedMin(gMinZFrameCull, asuint(z));
    InterlockedMax(gMaxZFrameCull, asuint(z));
    GroupMemoryBarrierWithGroupSync();
    float zmin = asfloat(gMinZFrameCull), zmax = asfloat(gMaxZFrameCull);
    for (uint i = gi; i < gLightCount; i += TILE_FrameCull * TILE_FrameCull) {
        Light l = gLights[i];
        float dz = l.viewPos.z;
        if (dz + l.radius < zmin || dz - l.radius > zmax) continue;
        uint slot;
        InterlockedAdd(gCountFrameCull, 1, slot);
        if (slot < 256) gListFrameCull[slot] = i;
    }
    GroupMemoryBarrierWithGroupSync();
    if (gi == 0) {
        uint tileIdx = gid.y * gTilesX + gid.x;
        gTileCounts[tileIdx] = min(gCountFrameCull, 256u);
    }
    for (uint j = gi; j < min(gCountFrameCull, 256u); j += TILE_FrameCull * TILE_FrameCull)
        gTileLights[(gid.y * gTilesX + gid.x) * 256 + j] = gListFrameCull[j];
}

#define TILE_PixelCull 16
groupshared uint gMinZPixelCull, gMaxZPixelCull, gCountPixelCull;
groupshared uint gListPixelCull[128];
[numthreads(TILE_PixelCull, TILE_PixelCull, 1)]
void MainPixelCull(uint3 gid : SV_GroupID, uint3 tid : SV_GroupThreadID, uint gi : SV_GroupIndex) {
    if (gi == 0) { gMinZPixelCull = 0x7F7FFFFF; gMaxZPixelCull = 0; gCountPixelCull = 0; }
    GroupMemoryBarrierWithGroupSync();
    uint2 px = gid.xy * TILE_PixelCull + tid.xy;
    float z = gDepth.Load(int3(px, 0));
    InterlockedMin(gMinZPixelCull, asuint(z));
    InterlockedMax(gMaxZPixelCull, asuint(z));
    GroupMemoryBarrierWithGroupSync();
    float zmin = asfloat(gMinZPixelCull), zmax = asfloat(gMaxZPixelCull);
    for (uint i = gi; i < gLightCount; i += TILE_PixelCull * TILE_PixelCull) {
        Light l = gLights[i];
        float dz = l.viewPos.z;
        if (dz + l.radius < zmin || dz - l.radius > zmax) continue;
        uint slot;
        InterlockedAdd(gCountPixelCull, 1, slot);
        if (slot < 128) gListPixelCull[slot] = i;
    }
    GroupMemoryBarrierWithGroupSync();
    if (gi == 0) {
        uint tileIdx = gid.y * gTilesX + gid.x;
        gTileCounts[tileIdx] = min(gCountPixelCull, 128u);
    }
    for (uint j = gi; j < min(gCountPixelCull, 128u); j += TILE_PixelCull * TILE_PixelCull)
        gTileLights[(gid.y * gTilesX + gid.x) * 128 + j] = gListPixelCull[j];
}

