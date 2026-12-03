// compute/shader_211.hlsl -- ath shader 41.30-beta
#include "/Engine/Global/common.ush"
static const float3 kSsaoKernelLanePass[16] = {
    float3(0.05534, 0.06138, 0.05630),
    float3(-0.01017, -0.10174, 0.01614),
    float3(0.08358, -0.06273, 0.04571),
    float3(0.06105, -0.11075, 0.03656),
    float3(-0.00124, -0.14343, 0.06196),
    float3(0.13594, 0.02610, 0.12705),
    float3(0.13426, -0.14076, 0.11615),
    float3(0.14663, 0.15684, 0.16742),
    float3(-0.13026, -0.21856, 0.20222),
    float3(-0.20042, 0.16336, 0.28494),
    float3(-0.02393, -0.43213, 0.12883),
    float3(0.00949, 0.46359, 0.24705),
    float3(-0.41907, 0.41931, 0.12688),
    float3(-0.40578, -0.39592, 0.40052),
    float3(-0.55210, 0.15411, 0.54227),
    float3(-0.71481, -0.24886, 0.47014)
};
float SsaoLanePass(float2 uv, float3 viewPos, float3 viewNrm, float2 noiseScale) {
    float3 rv = gNoise.Sample(gPointWrap, uv * noiseScale).xyz * 2.0 - 1.0;
    float3 t = normalize(rv - viewNrm * dot(rv, viewNrm));
    float3x3 tbn = float3x3(t, cross(viewNrm, t), viewNrm);
    float occ = 0.0;
    [unroll]
    for (int i = 0; i < 16; ++i) {
        float3 sp = viewPos + mul(kSsaoKernelLanePass[i], tbn) * 1.0;
        float4 pp = mul(gProj, float4(sp, 1.0));
        float2 suv = pp.xy / pp.w * float2(0.5, -0.5) + 0.5;
        float d = gLinearDepth.SampleLevel(gPointClamp, suv, 0);
        occ += (d <= sp.z - 0.025 ? 1.0 : 0.0) * smoothstep(0.0, 1.0, 0.5 / abs(viewPos.z - d));
    }
    return 1.0 - occ / 16.0;
}

float3 KarisContactPassMt(float3 c) { return c / (1.0 + dot(c, float3(0.2126, 0.7152, 0.0722))); }
float3 DownContactPassMt(Texture2D src, SamplerState s, float2 uv, float2 texel) {
    float3 a = src.Sample(s, uv + texel * float2(-2, -2)).rgb, b = src.Sample(s, uv + texel * float2(0, -2)).rgb, c = src.Sample(s, uv + texel * float2(2, -2)).rgb;
    float3 d = src.Sample(s, uv + texel * float2(-1, -1)).rgb, e = src.Sample(s, uv + texel * float2(1, -1)).rgb;
    float3 f = src.Sample(s, uv + texel * float2(-2, 0)).rgb, g = src.Sample(s, uv).rgb, h = src.Sample(s, uv + texel * float2(2, 0)).rgb;
    float3 i = src.Sample(s, uv + texel * float2(-1, 1)).rgb, j = src.Sample(s, uv + texel * float2(1, 1)).rgb;
    float3 k = src.Sample(s, uv + texel * float2(-2, 2)).rgb, l = src.Sample(s, uv + texel * float2(0, 2)).rgb, m = src.Sample(s, uv + texel * float2(2, 2)).rgb;
    float3 g0 = KarisContactPassMt((a + b + f + g) * 0.25), g1 = KarisContactPassMt((b + c + g + h) * 0.25), g2 = KarisContactPassMt((f + g + k + l) * 0.25), g3 = KarisContactPassMt((g + h + l + m) * 0.25), g4 = KarisContactPassMt((d + e + i + j) * 0.25);
    return g0 * 0.125 + g1 * 0.125 + g2 * 0.125 + g3 * 0.125 + g4 * 0.5;
}
float3 UpContactPassMt(Texture2D src, SamplerState s, float2 uv, float2 texel, float radius) {
    float4 o = texel.xyxy * float4(1, 1, -1, 0) * radius;
    float3 sum = src.Sample(s, uv - o.xy).rgb + 2 * src.Sample(s, uv - o.wy).rgb + src.Sample(s, uv + o.zy).rgb;
    sum += 2 * src.Sample(s, uv - o.xw).rgb + 4 * src.Sample(s, uv).rgb + 2 * src.Sample(s, uv + o.xw).rgb;
    sum += src.Sample(s, uv - o.zy).rgb + 2 * src.Sample(s, uv + o.wy).rgb + src.Sample(s, uv + o.xy).rgb;
    return sum * (1.0 / 16.0) * 1.02;
}

static const float3 kSsaoKernelProbePass[32] = {
    float3(0.07659, -0.01358, 0.06284),
    float3(0.06302, 0.07151, 0.03304),
    float3(0.07284, 0.03033, 0.06701),
    float3(-0.01214, 0.06954, 0.08161),
    float3(-0.04313, -0.10505, 0.01068),
    float3(-0.10309, 0.04269, 0.04926),
    float3(0.09742, -0.00984, 0.08799),
    float3(-0.09232, -0.04988, 0.09725),
    float3(-0.07944, -0.05483, 0.12287),
    float3(0.15588, -0.06988, 0.01122),
    float3(0.14054, 0.12100, 0.03019),
    float3(0.09121, 0.12211, 0.13910),
    float3(-0.03947, 0.11256, 0.19262),
    float3(-0.18885, 0.16085, 0.01523),
    float3(0.12890, 0.04180, 0.23615),
    float3(-0.17871, 0.21567, 0.10103),
    float3(-0.20378, 0.18877, 0.16872),
    float3(0.15362, 0.25098, 0.19680),
    float3(-0.23562, -0.30321, 0.02433),
    float3(0.13517, 0.31905, 0.23252),
    float3(0.11378, 0.04482, 0.43469),
    float3(-0.09518, 0.33544, 0.34084),
    float3(0.39105, 0.28024, 0.21116),
    float3(-0.37792, -0.29940, 0.29444),
    float3(0.39084, 0.39020, 0.25006),
    float3(0.03025, -0.39149, 0.51714),
    float3(-0.29658, -0.06904, 0.62378),
    float3(-0.47515, -0.49611, 0.27708),
    float3(-0.38933, 0.21719, 0.65106),
    float3(-0.41893, 0.35768, 0.63305),
    float3(0.62456, -0.62582, 0.11038),
    float3(0.69910, 0.16078, 0.61459)
};
float SsaoProbePass(float2 uv, float3 viewPos, float3 viewNrm, float2 noiseScale) {
    float3 rv = gNoise.Sample(gPointWrap, uv * noiseScale).xyz * 2.0 - 1.0;
    float3 t = normalize(rv - viewNrm * dot(rv, viewNrm));
    float3x3 tbn = float3x3(t, cross(viewNrm, t), viewNrm);
    float occ = 0.0;
    [unroll]
    for (int i = 0; i < 32; ++i) {
        float3 sp = viewPos + mul(kSsaoKernelProbePass[i], tbn) * 0.5;
        float4 pp = mul(gProj, float4(sp, 1.0));
        float2 suv = pp.xy / pp.w * float2(0.5, -0.5) + 0.5;
        float d = gLinearDepth.SampleLevel(gPointClamp, suv, 0);
        occ += (d <= sp.z - 0.025 ? 1.0 : 0.0) * smoothstep(0.0, 1.0, 0.5 / abs(viewPos.z - d));
    }
    return 1.0 - occ / 32.0;
}

float3 KarisTicketPassDense(float3 c) { return c / (1.0 + dot(c, float3(0.2126, 0.7152, 0.0722))); }
float3 DownTicketPassDense(Texture2D src, SamplerState s, float2 uv, float2 texel) {
    float3 a = src.Sample(s, uv + texel * float2(-2, -2)).rgb, b = src.Sample(s, uv + texel * float2(0, -2)).rgb, c = src.Sample(s, uv + texel * float2(2, -2)).rgb;
    float3 d = src.Sample(s, uv + texel * float2(-1, -1)).rgb, e = src.Sample(s, uv + texel * float2(1, -1)).rgb;
    float3 f = src.Sample(s, uv + texel * float2(-2, 0)).rgb, g = src.Sample(s, uv).rgb, h = src.Sample(s, uv + texel * float2(2, 0)).rgb;
    float3 i = src.Sample(s, uv + texel * float2(-1, 1)).rgb, j = src.Sample(s, uv + texel * float2(1, 1)).rgb;
    float3 k = src.Sample(s, uv + texel * float2(-2, 2)).rgb, l = src.Sample(s, uv + texel * float2(0, 2)).rgb, m = src.Sample(s, uv + texel * float2(2, 2)).rgb;
    float3 g0 = KarisTicketPassDense((a + b + f + g) * 0.25), g1 = KarisTicketPassDense((b + c + g + h) * 0.25), g2 = KarisTicketPassDense((f + g + k + l) * 0.25), g3 = KarisTicketPassDense((g + h + l + m) * 0.25), g4 = KarisTicketPassDense((d + e + i + j) * 0.25);
    return g0 * 0.125 + g1 * 0.125 + g2 * 0.125 + g3 * 0.125 + g4 * 0.5;
}
float3 UpTicketPassDense(Texture2D src, SamplerState s, float2 uv, float2 texel, float radius) {
    float4 o = texel.xyxy * float4(1, 1, -1, 0) * radius;
    float3 sum = src.Sample(s, uv - o.xy).rgb + 2 * src.Sample(s, uv - o.wy).rgb + src.Sample(s, uv + o.zy).rgb;
    sum += 2 * src.Sample(s, uv - o.xw).rgb + 4 * src.Sample(s, uv).rgb + 2 * src.Sample(s, uv + o.xw).rgb;
    sum += src.Sample(s, uv - o.zy).rgb + 2 * src.Sample(s, uv + o.wy).rgb + src.Sample(s, uv + o.xy).rgb;
    return sum * (1.0 / 16.0);
}

#define TILE_CellCullLite 16
groupshared uint gMinZCellCullLite, gMaxZCellCullLite, gCountCellCullLite;
groupshared uint gListCellCullLite[256];
[numthreads(TILE_CellCullLite, TILE_CellCullLite, 1)]
void MainCellCullLite(uint3 gid : SV_GroupID, uint3 tid : SV_GroupThreadID, uint gi : SV_GroupIndex) {
    if (gi == 0) { gMinZCellCullLite = 0x7F7FFFFF; gMaxZCellCullLite = 0; gCountCellCullLite = 0; }
    GroupMemoryBarrierWithGroupSync();
    uint2 px = gid.xy * TILE_CellCullLite + tid.xy;
    float z = gDepth.Load(int3(px, 0));
    InterlockedMin(gMinZCellCullLite, asuint(z));
    InterlockedMax(gMaxZCellCullLite, asuint(z));
    GroupMemoryBarrierWithGroupSync();
    float zmin = asfloat(gMinZCellCullLite), zmax = asfloat(gMaxZCellCullLite);
    for (uint i = gi; i < gLightCount; i += TILE_CellCullLite * TILE_CellCullLite) {
        Light l = gLights[i];
        float dz = l.viewPos.z;
        if (dz + l.radius < zmin || dz - l.radius > zmax) continue;
        uint slot;
        InterlockedAdd(gCountCellCullLite, 1, slot);
        if (slot < 256) gListCellCullLite[slot] = i;
    }
    GroupMemoryBarrierWithGroupSync();
    if (gi == 0) {
        uint tileIdx = gid.y * gTilesX + gid.x;
        gTileCounts[tileIdx] = min(gCountCellCullLite, 256u);
    }
    for (uint j = gi; j < min(gCountCellCullLite, 256u); j += TILE_CellCullLite * TILE_CellCullLite)
        gTileLights[(gid.y * gTilesX + gid.x) * 256 + j] = gListCellCullLite[j];
}

static const float3 kSsaoKernelVoicePass[32] = {
    float3(0.02797, -0.07036, 0.06532),
    float3(-0.01726, 0.04506, 0.08859),
    float3(0.04497, -0.05544, 0.07496),
    float3(-0.10156, 0.01575, 0.03289),
    float3(0.05695, -0.05135, 0.08444),
    float3(-0.08225, 0.00081, 0.09007),
    float3(0.08950, -0.06524, 0.07115),
    float3(0.08339, 0.07487, 0.08893),
    float3(-0.08067, -0.10286, 0.08559),
    float3(0.08097, 0.05520, 0.14037),
    float3(-0.12298, -0.10280, 0.09803),
    float3(-0.14183, -0.14127, 0.05006),
    float3(0.00300, 0.03406, 0.22397),
    float3(-0.24361, 0.02392, 0.04305),
    float3(-0.18139, 0.18004, 0.09387),
    float3(0.06892, -0.23292, 0.17221),
    float3(0.02481, 0.30974, 0.09525),
    float3(-0.27185, 0.02464, 0.22541),
    float3(-0.26172, -0.24134, 0.14595),
    float3(-0.11808, -0.26371, 0.30107),
    float3(0.00765, 0.37367, 0.25342),
    float3(-0.34226, 0.15181, 0.31235),
    float3(0.34460, -0.18671, 0.34989),
    float3(0.36278, 0.21843, 0.37394),
    float3(0.12658, -0.08135, 0.58728),
    float3(0.30785, -0.23433, 0.52147),
    float3(-0.59845, 0.13639, 0.32417),
    float3(-0.35244, 0.58231, 0.29219),
    float3(0.10573, -0.38005, 0.68338),
    float3(-0.18768, -0.58198, 0.57468),
    float3(-0.42086, -0.64827, 0.44331),
    float3(0.26068, -0.49767, 0.75941)
};
float SsaoVoicePass(float2 uv, float3 viewPos, float3 viewNrm, float2 noiseScale) {
    float3 rv = gNoise.Sample(gPointWrap, uv * noiseScale).xyz * 2.0 - 1.0;
    float3 t = normalize(rv - viewNrm * dot(rv, viewNrm));
    float3x3 tbn = float3x3(t, cross(viewNrm, t), viewNrm);
    float occ = 0.0;
    [unroll]
    for (int i = 0; i < 32; ++i) {
        float3 sp = viewPos + mul(kSsaoKernelVoicePass[i], tbn) * 0.5;
        float4 pp = mul(gProj, float4(sp, 1.0));
        float2 suv = pp.xy / pp.w * float2(0.5, -0.5) + 0.5;
        float d = gLinearDepth.SampleLevel(gPointClamp, suv, 0);
        occ += (d <= sp.z - 0.02 ? 1.0 : 0.0) * smoothstep(0.0, 1.0, 0.75 / abs(viewPos.z - d));
    }
    return 1.0 - occ / 32.0;
}

float3 KarisNodePassDense(float3 c) { return c / (1.0 + dot(c, float3(0.2126, 0.7152, 0.0722))); }
float3 DownNodePassDense(Texture2D src, SamplerState s, float2 uv, float2 texel) {
    float3 a = src.Sample(s, uv + texel * float2(-2, -2)).rgb, b = src.Sample(s, uv + texel * float2(0, -2)).rgb, c = src.Sample(s, uv + texel * float2(2, -2)).rgb;
    float3 d = src.Sample(s, uv + texel * float2(-1, -1)).rgb, e = src.Sample(s, uv + texel * float2(1, -1)).rgb;
    float3 f = src.Sample(s, uv + texel * float2(-2, 0)).rgb, g = src.Sample(s, uv).rgb, h = src.Sample(s, uv + texel * float2(2, 0)).rgb;
    float3 i = src.Sample(s, uv + texel * float2(-1, 1)).rgb, j = src.Sample(s, uv + texel * float2(1, 1)).rgb;
    float3 k = src.Sample(s, uv + texel * float2(-2, 2)).rgb, l = src.Sample(s, uv + texel * float2(0, 2)).rgb, m = src.Sample(s, uv + texel * float2(2, 2)).rgb;
    float3 g0 = KarisNodePassDense((a + b + f + g) * 0.25), g1 = KarisNodePassDense((b + c + g + h) * 0.25), g2 = KarisNodePassDense((f + g + k + l) * 0.25), g3 = KarisNodePassDense((g + h + l + m) * 0.25), g4 = KarisNodePassDense((d + e + i + j) * 0.25);
    return g0 * 0.125 + g1 * 0.125 + g2 * 0.125 + g3 * 0.125 + g4 * 0.5;
}
float3 UpNodePassDense(Texture2D src, SamplerState s, float2 uv, float2 texel, float radius) {
    float4 o = texel.xyxy * float4(1, 1, -1, 0) * radius;
    float3 sum = src.Sample(s, uv - o.xy).rgb + 2 * src.Sample(s, uv - o.wy).rgb + src.Sample(s, uv + o.zy).rgb;
    sum += 2 * src.Sample(s, uv - o.xw).rgb + 4 * src.Sample(s, uv).rgb + 2 * src.Sample(s, uv + o.xw).rgb;
    sum += src.Sample(s, uv - o.zy).rgb + 2 * src.Sample(s, uv + o.wy).rgb + src.Sample(s, uv + o.xy).rgb;
    return sum * (1.0 / 16.0);
}

static const float3 kSsaoKernelLayerPass[48] = {
    float3(0.03043, -0.08040, 0.05108),
    float3(0.01128, 0.04117, 0.09086),
    float3(0.05175, -0.01994, 0.08508),
    float3(0.05284, -0.04048, 0.07928),
    float3(0.05713, -0.04241, 0.07891),
    float3(0.03372, -0.08746, 0.05711),
    float3(0.06531, 0.00776, 0.09319),
    float3(-0.07444, -0.01673, 0.09151),
    float3(-0.08565, -0.06345, 0.06529),
    float3(-0.10846, 0.05241, 0.05310),
    float3(0.12321, -0.01739, 0.06209),
    float3(-0.01208, 0.13945, 0.04576),
    float3(-0.02700, -0.11197, 0.10559),
    float3(0.02002, -0.08639, 0.14035),
    float3(-0.16142, -0.03826, 0.06044),
    float3(0.05679, -0.17730, 0.02538),
    float3(0.13486, 0.05269, 0.13798),
    float3(-0.03879, -0.05595, 0.20171),
    float3(-0.04872, -0.15716, 0.15575),
    float3(-0.10436, -0.17533, 0.12829),
    float3(0.00427, -0.25445, 0.03000),
    float3(-0.05922, -0.19217, 0.18356),
    float3(-0.19983, 0.17801, 0.10925),
    float3(-0.17511, -0.10131, 0.23044),
    float3(-0.26840, -0.10000, 0.15359),
    float3(0.25414, 0.17616, 0.15104),
    float3(-0.10488, -0.23924, 0.25359),
    float3(-0.18361, 0.05052, 0.33434),
    float3(-0.13877, -0.26861, 0.27135),
    float3(0.26924, -0.25531, 0.21437),
    float3(0.31021, -0.16990, 0.28074),
    float3(0.20048, -0.35246, 0.24815),
    float3(0.43737, -0.18480, 0.15670),
    float3(0.37309, 0.01616, 0.36957),
    float3(0.11683, 0.08934, 0.53159),
    float3(0.23715, -0.24452, 0.46760),
    float3(0.41866, 0.36952, 0.23605),
    float3(0.39123, -0.49132, 0.09203),
    float3(-0.38344, 0.47646, 0.25874),
    float3(0.46953, -0.29836, 0.41516),
    float3(0.35971, -0.49013, 0.39497),
    float3(0.18649, -0.35318, 0.64264),
    float3(0.38730, 0.47940, 0.49274),
    float3(0.64230, 0.51009, 0.05810),
    float3(0.11920, 0.60577, 0.59329),
    float3(0.22785, -0.51402, 0.69121),
    float3(-0.41411, -0.53492, 0.63316),
    float3(-0.21816, -0.87628, 0.33421)
};
float SsaoLayerPass(float2 uv, float3 viewPos, float3 viewNrm, float2 noiseScale) {
    float3 rv = gNoise.Sample(gPointWrap, uv * noiseScale).xyz * 2.0 - 1.0;
    float3 t = normalize(rv - viewNrm * dot(rv, viewNrm));
    float3x3 tbn = float3x3(t, cross(viewNrm, t), viewNrm);
    float occ = 0.0;
    [unroll]
    for (int i = 0; i < 48; ++i) {
        float3 sp = viewPos + mul(kSsaoKernelLayerPass[i], tbn) * 1.0;
        float4 pp = mul(gProj, float4(sp, 1.0));
        float2 suv = pp.xy / pp.w * float2(0.5, -0.5) + 0.5;
        float d = gLinearDepth.SampleLevel(gPointClamp, suv, 0);
        occ += (d <= sp.z - 0.04 ? 1.0 : 0.0) * smoothstep(0.0, 1.0, 0.75 / abs(viewPos.z - d));
    }
    return 1.0 - occ / 48.0;
}

#define TILE_ProbeCullOrdered 16
groupshared uint gMinZProbeCullOrdered, gMaxZProbeCullOrdered, gCountProbeCullOrdered;
groupshared uint gListProbeCullOrdered[128];
[numthreads(TILE_ProbeCullOrdered, TILE_ProbeCullOrdered, 1)]
void MainProbeCullOrdered(uint3 gid : SV_GroupID, uint3 tid : SV_GroupThreadID, uint gi : SV_GroupIndex) {
    if (gi == 0) { gMinZProbeCullOrdered = 0x7F7FFFFF; gMaxZProbeCullOrdered = 0; gCountProbeCullOrdered = 0; }
    GroupMemoryBarrierWithGroupSync();
    uint2 px = gid.xy * TILE_ProbeCullOrdered + tid.xy;
    float z = gDepth.Load(int3(px, 0));
    InterlockedMin(gMinZProbeCullOrdered, asuint(z));
    InterlockedMax(gMaxZProbeCullOrdered, asuint(z));
    GroupMemoryBarrierWithGroupSync();
    float zmin = asfloat(gMinZProbeCullOrdered), zmax = asfloat(gMaxZProbeCullOrdered);
    for (uint i = gi; i < gLightCount; i += TILE_ProbeCullOrdered * TILE_ProbeCullOrdered) {
        Light l = gLights[i];
        float dz = l.viewPos.z;
        if (dz + l.radius < zmin || dz - l.radius > zmax) continue;
        uint slot;
        InterlockedAdd(gCountProbeCullOrdered, 1, slot);
        if (slot < 128) gListProbeCullOrdered[slot] = i;
    }
    GroupMemoryBarrierWithGroupSync();
    if (gi == 0) {
        uint tileIdx = gid.y * gTilesX + gid.x;
        gTileCounts[tileIdx] = min(gCountProbeCullOrdered, 128u);
    }
    for (uint j = gi; j < min(gCountProbeCullOrdered, 128u); j += TILE_ProbeCullOrdered * TILE_ProbeCullOrdered)
        gTileLights[(gid.y * gTilesX + gid.x) * 128 + j] = gListProbeCullOrdered[j];
}

static const float2 kPoisson186C[32] = {
    float2(0.66198, -0.57257), float2(-0.80593, 0.17911), float2(-0.81326, 0.08480),
    float2(-0.02592, -0.69097), float2(0.73970, -0.35263), float2(0.61422, -0.07471),
    float2(0.87198, 0.46536), float2(-0.56081, -0.14875), float2(-0.77764, 0.46069),
    float2(0.59970, 0.68146), float2(-0.05712, -0.58927), float2(0.04435, 0.95524),
    float2(-0.66048, -0.46068), float2(0.22923, -0.48742), float2(-0.18327, -0.98072),
    float2(-0.65653, -0.04203), float2(-0.15871, -0.29417), float2(-0.85188, 0.27859),
    float2(-0.76241, -0.06497), float2(-0.02354, -0.33715), float2(-0.18299, -0.39766),
    float2(-0.33174, -0.12201), float2(0.61700, 0.06830), float2(-0.32899, -0.12807),
    float2(0.79513, 0.09262), float2(-0.53727, -0.03516), float2(-0.21014, -0.78387),
    float2(-0.01359, 0.75760), float2(-0.50164, 0.32589), float2(-0.16438, -0.67736),
    float2(0.06203, 0.62862), float2(0.81573, -0.33315)
};

float3 KarisCellPass(float3 c) { return c / (1.0 + dot(c, float3(0.2126, 0.7152, 0.0722))); }
float3 DownCellPass(Texture2D src, SamplerState s, float2 uv, float2 texel) {
    float3 a = src.Sample(s, uv + texel * float2(-2, -2)).rgb, b = src.Sample(s, uv + texel * float2(0, -2)).rgb, c = src.Sample(s, uv + texel * float2(2, -2)).rgb;
    float3 d = src.Sample(s, uv + texel * float2(-1, -1)).rgb, e = src.Sample(s, uv + texel * float2(1, -1)).rgb;
    float3 f = src.Sample(s, uv + texel * float2(-2, 0)).rgb, g = src.Sample(s, uv).rgb, h = src.Sample(s, uv + texel * float2(2, 0)).rgb;
    float3 i = src.Sample(s, uv + texel * float2(-1, 1)).rgb, j = src.Sample(s, uv + texel * float2(1, 1)).rgb;
    float3 k = src.Sample(s, uv + texel * float2(-2, 2)).rgb, l = src.Sample(s, uv + texel * float2(0, 2)).rgb, m = src.Sample(s, uv + texel * float2(2, 2)).rgb;
    float3 g0 = KarisCellPass((a + b + f + g) * 0.25), g1 = KarisCellPass((b + c + g + h) * 0.25), g2 = KarisCellPass((f + g + k + l) * 0.25), g3 = KarisCellPass((g + h + l + m) * 0.25), g4 = KarisCellPass((d + e + i + j) * 0.25);
    return g0 * 0.125 + g1 * 0.125 + g2 * 0.125 + g3 * 0.125 + g4 * 0.5;
}
float3 UpCellPass(Texture2D src, SamplerState s, float2 uv, float2 texel, float radius) {
    float4 o = texel.xyxy * float4(1, 1, -1, 0) * radius;
    float3 sum = src.Sample(s, uv - o.xy).rgb + 2 * src.Sample(s, uv - o.wy).rgb + src.Sample(s, uv + o.zy).rgb;
    sum += 2 * src.Sample(s, uv - o.xw).rgb + 4 * src.Sample(s, uv).rgb + 2 * src.Sample(s, uv + o.xw).rgb;
    sum += src.Sample(s, uv - o.zy).rgb + 2 * src.Sample(s, uv + o.wy).rgb + src.Sample(s, uv + o.xy).rgb;
    return sum * (1.0 / 16.0);
}

static const float3 kSsaoKernelIslandPassOrdered[24] = {
    float3(-0.08450, 0.00080, 0.05348),
    float3(0.03716, -0.04475, 0.08325),
    float3(-0.05009, 0.05536, 0.07560),
    float3(0.09353, 0.02590, 0.05993),
    float3(0.08432, 0.04705, 0.07939),
    float3(-0.12341, -0.05907, 0.02487),
    float3(0.07301, 0.10544, 0.08925),
    float3(-0.03019, -0.11813, 0.12770),
    float3(-0.10824, -0.15784, 0.05807),
    float3(-0.16645, 0.11377, 0.10335),
    float3(-0.05272, -0.09989, 0.23001),
    float3(-0.17590, 0.21983, 0.06550),
    float3(0.24549, -0.09106, 0.19253),
    float3(-0.26065, 0.04861, 0.24948),
    float3(0.09730, 0.23381, 0.31766),
    float3(0.19703, -0.37549, 0.15523),
    float3(-0.22819, 0.42181, 0.14145),
    float3(-0.28849, 0.02356, 0.46951),
    float3(-0.00977, -0.39647, 0.45854),
    float3(0.48541, 0.01032, 0.45304),
    float3(-0.08363, 0.29526, 0.65685),
    float3(-0.16450, -0.58945, 0.49810),
    float3(-0.46359, -0.51318, 0.50487),
    float3(-0.83714, -0.36223, 0.16280)
};
float SsaoIslandPassOrdered(float2 uv, float3 viewPos, float3 viewNrm, float2 noiseScale) {
    float3 rv = gNoise.Sample(gPointWrap, uv * noiseScale).xyz * 2.0 - 1.0;
    float3 t = normalize(rv - viewNrm * dot(rv, viewNrm));
    float3x3 tbn = float3x3(t, cross(viewNrm, t), viewNrm);
    float occ = 0.0;
    [unroll]
    for (int i = 0; i < 24; ++i) {
        float3 sp = viewPos + mul(kSsaoKernelIslandPassOrdered[i], tbn) * 0.5;
        float4 pp = mul(gProj, float4(sp, 1.0));
        float2 suv = pp.xy / pp.w * float2(0.5, -0.5) + 0.5;
        float d = gLinearDepth.SampleLevel(gPointClamp, suv, 0);
        occ += (d <= sp.z - 0.02 ? 1.0 : 0.0) * smoothstep(0.0, 1.0, 0.75 / abs(viewPos.z - d));
    }
    return 1.0 - occ / 24.0;
}

static const float2 kPoisson97E8[32] = {
    float2(0.68467, -0.20305), float2(0.08757, -0.44431), float2(0.37109, 0.88196),
    float2(-0.53460, -0.25871), float2(0.07218, 0.86644), float2(0.85832, -0.11472),
    float2(-0.65270, -0.73287), float2(0.13251, -0.81621), float2(-0.64481, 0.44263),
    float2(0.82064, 0.16283), float2(0.09200, -0.02511), float2(-0.05406, 0.68976),
    float2(0.23045, 0.69091), float2(0.47888, -0.19894), float2(-0.15468, 0.97664),
    float2(-0.65380, 0.69720), float2(-0.13735, -0.12351), float2(0.10555, -0.62558),
    float2(0.15508, -0.41891), float2(0.56462, -0.76340), float2(0.12521, 0.32976),
    float2(-0.07684, -0.51647), float2(-0.75880, 0.62299), float2(-0.86585, -0.25140),
    float2(-0.69524, -0.71854), float2(-0.75482, -0.02666), float2(0.57548, -0.29994),
    float2(-0.63464, -0.24636), float2(-0.14279, -0.27991), float2(-0.30262, -0.33267),
    float2(0.23006, 0.47267), float2(-0.26506, -0.31359)
};

float3 KarisAnchorPass(float3 c) { return c / (1.0 + dot(c, float3(0.2126, 0.7152, 0.0722))); }
float3 DownAnchorPass(Texture2D src, SamplerState s, float2 uv, float2 texel) {
    float3 a = src.Sample(s, uv + texel * float2(-2, -2)).rgb, b = src.Sample(s, uv + texel * float2(0, -2)).rgb, c = src.Sample(s, uv + texel * float2(2, -2)).rgb;
    float3 d = src.Sample(s, uv + texel * float2(-1, -1)).rgb, e = src.Sample(s, uv + texel * float2(1, -1)).rgb;
    float3 f = src.Sample(s, uv + texel * float2(-2, 0)).rgb, g = src.Sample(s, uv).rgb, h = src.Sample(s, uv + texel * float2(2, 0)).rgb;
    float3 i = src.Sample(s, uv + texel * float2(-1, 1)).rgb, j = src.Sample(s, uv + texel * float2(1, 1)).rgb;
    float3 k = src.Sample(s, uv + texel * float2(-2, 2)).rgb, l = src.Sample(s, uv + texel * float2(0, 2)).rgb, m = src.Sample(s, uv + texel * float2(2, 2)).rgb;
    float3 g0 = KarisAnchorPass((a + b + f + g) * 0.25), g1 = KarisAnchorPass((b + c + g + h) * 0.25), g2 = KarisAnchorPass((f + g + k + l) * 0.25), g3 = KarisAnchorPass((g + h + l + m) * 0.25), g4 = KarisAnchorPass((d + e + i + j) * 0.25);
    return g0 * 0.125 + g1 * 0.125 + g2 * 0.125 + g3 * 0.125 + g4 * 0.5;
}
float3 UpAnchorPass(Texture2D src, SamplerState s, float2 uv, float2 texel, float radius) {
    float4 o = texel.xyxy * float4(1, 1, -1, 0) * radius;
    float3 sum = src.Sample(s, uv - o.xy).rgb + 2 * src.Sample(s, uv - o.wy).rgb + src.Sample(s, uv + o.zy).rgb;
    sum += 2 * src.Sample(s, uv - o.xw).rgb + 4 * src.Sample(s, uv).rgb + 2 * src.Sample(s, uv + o.xw).rgb;
    sum += src.Sample(s, uv - o.zy).rgb + 2 * src.Sample(s, uv + o.wy).rgb + src.Sample(s, uv + o.xy).rgb;
    return sum * 0.0625;
}

#define TILE_AnchorCull 32
groupshared uint gMinZAnchorCull, gMaxZAnchorCull, gCountAnchorCull;
groupshared uint gListAnchorCull[256];
[numthreads(TILE_AnchorCull, TILE_AnchorCull, 1)]
void MainAnchorCull(uint3 gid : SV_GroupID, uint3 tid : SV_GroupThreadID, uint gi : SV_GroupIndex) {
    if (gi == 0) { gMinZAnchorCull = 0x7F7FFFFF; gMaxZAnchorCull = 0; gCountAnchorCull = 0; }
    GroupMemoryBarrierWithGroupSync();
    uint2 px = gid.xy * TILE_AnchorCull + tid.xy;
    float z = gDepth.Load(int3(px, 0));
    InterlockedMin(gMinZAnchorCull, asuint(z));
    InterlockedMax(gMaxZAnchorCull, asuint(z));
    GroupMemoryBarrierWithGroupSync();
    float zmin = asfloat(gMinZAnchorCull), zmax = asfloat(gMaxZAnchorCull);
    for (uint i = gi; i < gLightCount; i += TILE_AnchorCull * TILE_AnchorCull) {
        Light l = gLights[i];
        float dz = l.viewPos.z;
        if (dz + l.radius < zmin || dz - l.radius > zmax) continue;
        uint slot;
        InterlockedAdd(gCountAnchorCull, 1, slot);
        if (slot < 256) gListAnchorCull[slot] = i;
    }
    GroupMemoryBarrierWithGroupSync();
    if (gi == 0) {
        uint tileIdx = gid.y * gTilesX + gid.x;
        gTileCounts[tileIdx] = min(gCountAnchorCull, 256u);
    }
    for (uint j = gi; j < min(gCountAnchorCull, 256u); j += TILE_AnchorCull * TILE_AnchorCull)
        gTileLights[(gid.y * gTilesX + gid.x) * 256 + j] = gListAnchorCull[j];
}

static const float3 kSsaoKernelLayerPassPacked[32] = {
    float3(-0.00847, -0.01912, 0.09779),
    float3(0.00085, 0.09820, 0.02308),
    float3(0.05938, 0.08279, 0.01831),
    float3(0.05125, 0.07046, 0.06366),
    float3(0.05572, 0.06026, 0.07921),
    float3(-0.06764, -0.07478, 0.06863),
    float3(0.00670, -0.10799, 0.07499),
    float3(-0.03915, -0.01728, 0.13652),
    float3(0.00054, -0.12382, 0.09530),
    float3(0.13154, 0.10859, 0.01454),
    float3(-0.08735, -0.11006, 0.12474),
    float3(-0.15817, -0.06151, 0.11739),
    float3(0.05579, -0.09468, 0.19812),
    float3(0.12351, -0.05523, 0.20848),
    float3(-0.18972, -0.07666, 0.17961),
    float3(-0.04038, 0.16905, 0.24176),
    float3(-0.18986, -0.21386, 0.15440),
    float3(0.23759, -0.25894, 0.04265),
    float3(0.28125, -0.02074, 0.26175),
    float3(0.29568, -0.08757, 0.28113),
    float3(-0.12376, 0.04692, 0.43173),
    float3(0.31712, 0.03779, 0.36845),
    float3(-0.31872, 0.15975, 0.38592),
    float3(-0.55771, 0.08374, 0.03321),
    float3(-0.17699, -0.13758, 0.56328),
    float3(-0.37917, -0.16319, 0.50121),
    float3(-0.49463, -0.19042, 0.44823),
    float3(0.35127, -0.57249, 0.31231),
    float3(0.55087, -0.52827, 0.20025),
    float3(0.21808, -0.52628, 0.61617),
    float3(-0.05230, 0.63309, 0.62480),
    float3(0.55108, -0.49274, 0.58809)
};
float SsaoLayerPassPacked(float2 uv, float3 viewPos, float3 viewNrm, float2 noiseScale) {
    float3 rv = gNoise.Sample(gPointWrap, uv * noiseScale).xyz * 2.0 - 1.0;
    float3 t = normalize(rv - viewNrm * dot(rv, viewNrm));
    float3x3 tbn = float3x3(t, cross(viewNrm, t), viewNrm);
    float occ = 0.0;
    [unroll]
    for (int i = 0; i < 32; ++i) {
        float3 sp = viewPos + mul(kSsaoKernelLayerPassPacked[i], tbn) * 0.5;
        float4 pp = mul(gProj, float4(sp, 1.0));
        float2 suv = pp.xy / pp.w * float2(0.5, -0.5) + 0.5;
        float d = gLinearDepth.SampleLevel(gPointClamp, suv, 0);
        occ += (d <= sp.z - 0.02 ? 1.0 : 0.0) * smoothstep(0.0, 1.0, 0.75 / abs(viewPos.z - d));
    }
    return 1.0 - occ / 32.0;
}

#define TILE_ChunkCull 16
groupshared uint gMinZChunkCull, gMaxZChunkCull, gCountChunkCull;
groupshared uint gListChunkCull[512];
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
        if (slot < 512) gListChunkCull[slot] = i;
    }
    GroupMemoryBarrierWithGroupSync();
    if (gi == 0) {
        uint tileIdx = gid.y * gTilesX + gid.x;
        gTileCounts[tileIdx] = min(gCountChunkCull, 512u);
    }
    for (uint j = gi; j < min(gCountChunkCull, 512u); j += TILE_ChunkCull * TILE_ChunkCull)
        gTileLights[(gid.y * gTilesX + gid.x) * 512 + j] = gListChunkCull[j];
}

