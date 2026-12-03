// compute/shader_003.hlsl -- ath shader 41.30-beta
#include "/Engine/Global/common.ush"
static const float3 kSsaoKernelRegionPassSparse[32] = {
    float3(0.00125, -0.07886, 0.06147),
    float3(-0.02983, -0.06135, 0.07431),
    float3(0.09448, -0.03874, 0.01697),
    float3(0.03885, 0.08756, 0.04969),
    float3(0.03734, 0.08240, 0.06947),
    float3(-0.00678, 0.10034, 0.06902),
    float3(-0.09750, 0.06933, 0.05492),
    float3(-0.03709, -0.10364, 0.09139),
    float3(-0.03741, -0.06790, 0.13566),
    float3(-0.08062, 0.10275, 0.11067),
    float3(-0.13870, -0.07247, 0.10399),
    float3(-0.00823, 0.15460, 0.13642),
    float3(-0.13904, 0.00052, 0.17888),
    float3(0.00114, 0.17185, 0.17954),
    float3(0.11656, 0.20577, 0.13491),
    float3(0.17135, 0.18167, 0.16215),
    float3(-0.08471, 0.12409, 0.28818),
    float3(0.03481, 0.15710, 0.31532),
    float3(0.34091, 0.11646, 0.13515),
    float3(-0.28446, 0.27477, 0.13310),
    float3(0.18479, -0.19744, 0.36164),
    float3(0.01918, -0.36072, 0.32751),
    float3(-0.26886, -0.00784, 0.45132),
    float3(0.42062, 0.19247, 0.32434),
    float3(0.40744, -0.21712, 0.39293),
    float3(0.01613, 0.28824, 0.58161),
    float3(-0.38048, -0.52128, 0.25561),
    float3(0.34119, 0.28547, 0.59226),
    float3(-0.64883, -0.26409, 0.36318),
    float3(-0.12148, 0.01278, 0.83022),
    float3(0.63889, 0.33283, 0.52435),
    float3(-0.67402, 0.65253, 0.11058)
};
float SsaoRegionPassSparse(float2 uv, float3 viewPos, float3 viewNrm, float2 noiseScale) {
    float3 rv = gNoise.Sample(gPointWrap, uv * noiseScale).xyz * 2.0 - 1.0;
    float3 t = normalize(rv - viewNrm * dot(rv, viewNrm));
    float3x3 tbn = float3x3(t, cross(viewNrm, t), viewNrm);
    float occ = 0.0;
    [unroll]
    for (int i = 0; i < 32; ++i) {
        float3 sp = viewPos + mul(kSsaoKernelRegionPassSparse[i], tbn) * 0.5;
        float4 pp = mul(gProj, float4(sp, 1.0));
        float2 suv = pp.xy / pp.w * float2(0.5, -0.5) + 0.5;
        float d = gLinearDepth.SampleLevel(gPointClamp, suv, 0);
        occ += (d <= sp.z - 0.04 ? 1.0 : 0.0) * smoothstep(0.0, 1.0, 0.5 / abs(viewPos.z - d));
    }
    return 1.0 - occ / 32.0;
}

static const float3 kSsaoKernelInputPassMt[32] = {
    float3(0.07031, 0.01122, 0.07022),
    float3(-0.06631, -0.00313, 0.07596),
    float3(0.06799, 0.06765, 0.03895),
    float3(-0.05733, -0.06681, 0.06241),
    float3(-0.00514, -0.09800, 0.05814),
    float3(0.07928, 0.07882, 0.04878),
    float3(0.03424, -0.09592, 0.08341),
    float3(-0.02799, -0.09525, 0.10301),
    float3(0.09680, 0.01437, 0.12181),
    float3(0.05957, 0.15548, 0.03979),
    float3(-0.14878, 0.08266, 0.07959),
    float3(0.12124, 0.16582, 0.01959),
    float3(-0.05100, 0.22003, 0.01773),
    float3(0.20140, -0.11862, 0.08448),
    float3(0.06738, 0.18404, 0.18899),
    float3(0.16886, -0.13737, 0.20316),
    float3(-0.18281, 0.14011, 0.22929),
    float3(0.16141, 0.30839, 0.06449),
    float3(0.26076, 0.27567, 0.06369),
    float3(-0.29512, 0.11319, 0.27243),
    float3(-0.15554, -0.37866, 0.19061),
    float3(-0.22650, 0.34604, 0.25827),
    float3(0.37726, 0.27032, 0.24624),
    float3(0.36423, -0.24284, 0.35711),
    float3(0.07785, 0.22073, 0.55925),
    float3(0.53503, -0.26781, 0.25225),
    float3(0.35690, -0.00899, 0.59529),
    float3(0.44930, 0.41818, 0.41464),
    float3(-0.21413, -0.68021, 0.33776),
    float3(0.14798, 0.59385, 0.57413),
    float3(0.38837, -0.49304, 0.63245),
    float3(0.78413, -0.47892, 0.21931)
};
float SsaoInputPassMt(float2 uv, float3 viewPos, float3 viewNrm, float2 noiseScale) {
    float3 rv = gNoise.Sample(gPointWrap, uv * noiseScale).xyz * 2.0 - 1.0;
    float3 t = normalize(rv - viewNrm * dot(rv, viewNrm));
    float3x3 tbn = float3x3(t, cross(viewNrm, t), viewNrm);
    float occ = 0.0;
    [unroll]
    for (int i = 0; i < 32; ++i) {
        float3 sp = viewPos + mul(kSsaoKernelInputPassMt[i], tbn) * 1.0;
        float4 pp = mul(gProj, float4(sp, 1.0));
        float2 suv = pp.xy / pp.w * float2(0.5, -0.5) + 0.5;
        float d = gLinearDepth.SampleLevel(gPointClamp, suv, 0);
        occ += (d <= sp.z - 0.04 ? 1.0 : 0.0) * smoothstep(0.0, 1.0, 0.5 / abs(viewPos.z - d));
    }
    return 1.0 - occ / 32.0;
}

static const float2 kPoissonCC6F[32] = {
    float2(-0.68754, -0.61830), float2(0.65451, 0.11080), float2(-0.26081, 0.51647),
    float2(-0.31563, -0.03383), float2(-0.47531, 0.66512), float2(0.28669, 0.38722),
    float2(0.47852, 0.48164), float2(-0.49907, -0.01830), float2(0.21630, -0.30800),
    float2(0.48633, -0.32584), float2(-0.01769, 0.86016), float2(-0.03458, 0.81392),
    float2(-0.40245, 0.20893), float2(-0.27083, -0.85124), float2(-0.59161, -0.20260),
    float2(0.82800, -0.49856), float2(-0.16736, 0.25329), float2(-0.65278, -0.28750),
    float2(0.14314, 0.13853), float2(-0.68392, 0.12803), float2(-0.83978, 0.37960),
    float2(0.04065, -0.23605), float2(-0.69165, 0.05039), float2(-0.11807, -0.95642),
    float2(0.54395, 0.06263), float2(-0.44357, 0.29064), float2(-0.28694, -0.59665),
    float2(-0.71626, 0.34721), float2(-0.28256, 0.71966), float2(0.45128, -0.13497),
    float2(0.80483, -0.23572), float2(-0.45465, -0.23706)
};

#define TILE_NodeCullFast 32
groupshared uint gMinZNodeCullFast, gMaxZNodeCullFast, gCountNodeCullFast;
groupshared uint gListNodeCullFast[512];
[numthreads(TILE_NodeCullFast, TILE_NodeCullFast, 1)]
void MainNodeCullFast(uint3 gid : SV_GroupID, uint3 tid : SV_GroupThreadID, uint gi : SV_GroupIndex) {
    if (gi == 0) { gMinZNodeCullFast = 0x7F7FFFFF; gMaxZNodeCullFast = 0; gCountNodeCullFast = 0; }
    GroupMemoryBarrierWithGroupSync();
    uint2 px = gid.xy * TILE_NodeCullFast + tid.xy;
    float z = gDepth.Load(int3(px, 0));
    InterlockedMin(gMinZNodeCullFast, asuint(z));
    InterlockedMax(gMaxZNodeCullFast, asuint(z));
    GroupMemoryBarrierWithGroupSync();
    float zmin = asfloat(gMinZNodeCullFast), zmax = asfloat(gMaxZNodeCullFast);
    for (uint i = gi; i < gLightCount; i += TILE_NodeCullFast * TILE_NodeCullFast) {
        Light l = gLights[i];
        float dz = l.viewPos.z;
        if (dz + l.radius < zmin || dz - l.radius > zmax) continue;
        uint slot;
        InterlockedAdd(gCountNodeCullFast, 1, slot);
        if (slot < 512) gListNodeCullFast[slot] = i;
    }
    GroupMemoryBarrierWithGroupSync();
    if (gi == 0) {
        uint tileIdx = gid.y * gTilesX + gid.x;
        gTileCounts[tileIdx] = min(gCountNodeCullFast, 512u);
    }
    for (uint j = gi; j < min(gCountNodeCullFast, 512u); j += TILE_NodeCullFast * TILE_NodeCullFast)
        gTileLights[(gid.y * gTilesX + gid.x) * 512 + j] = gListNodeCullFast[j];
}

static const float3 kSsaoKernelChunkPass[16] = {
    float3(-0.07909, 0.00502, 0.06099),
    float3(0.06401, -0.01741, 0.07946),
    float3(0.00904, 0.06825, 0.09094),
    float3(0.06346, -0.07864, 0.08437),
    float3(-0.01499, -0.02770, 0.15304),
    float3(0.14179, 0.11545, 0.04325),
    float3(0.09102, 0.12979, 0.16186),
    float3(-0.00778, -0.20971, 0.17346),
    float3(-0.02938, 0.14248, 0.29062),
    float3(0.20526, -0.05684, 0.32044),
    float3(0.23473, 0.37092, 0.10598),
    float3(-0.42474, -0.22938, 0.20741),
    float3(-0.24738, 0.00568, 0.55345),
    float3(-0.28559, 0.42183, 0.47152),
    float3(-0.56791, 0.54047, 0.08940),
    float3(-0.73916, -0.39400, 0.30383)
};
float SsaoChunkPass(float2 uv, float3 viewPos, float3 viewNrm, float2 noiseScale) {
    float3 rv = gNoise.Sample(gPointWrap, uv * noiseScale).xyz * 2.0 - 1.0;
    float3 t = normalize(rv - viewNrm * dot(rv, viewNrm));
    float3x3 tbn = float3x3(t, cross(viewNrm, t), viewNrm);
    float occ = 0.0;
    [unroll]
    for (int i = 0; i < 16; ++i) {
        float3 sp = viewPos + mul(kSsaoKernelChunkPass[i], tbn) * 1.0;
        float4 pp = mul(gProj, float4(sp, 1.0));
        float2 suv = pp.xy / pp.w * float2(0.5, -0.5) + 0.5;
        float d = gLinearDepth.SampleLevel(gPointClamp, suv, 0);
        occ += (d <= sp.z - 0.025 ? 1.0 : 0.0) * smoothstep(0.0, 1.0, 0.5 / abs(viewPos.z - d));
    }
    return 1.0 - occ / 16.0;
}

#define TILE_IslandCullDense 16
groupshared uint gMinZIslandCullDense, gMaxZIslandCullDense, gCountIslandCullDense;
groupshared uint gListIslandCullDense[512];
[numthreads(TILE_IslandCullDense, TILE_IslandCullDense, 1)]
void MainIslandCullDense(uint3 gid : SV_GroupID, uint3 tid : SV_GroupThreadID, uint gi : SV_GroupIndex) {
    if (gi == 0) { gMinZIslandCullDense = 0x7F7FFFFF; gMaxZIslandCullDense = 0; gCountIslandCullDense = 0; }
    GroupMemoryBarrierWithGroupSync();
    uint2 px = gid.xy * TILE_IslandCullDense + tid.xy;
    float z = gDepth.Load(int3(px, 0));
    InterlockedMin(gMinZIslandCullDense, asuint(z));
    InterlockedMax(gMaxZIslandCullDense, asuint(z));
    GroupMemoryBarrierWithGroupSync();
    float zmin = asfloat(gMinZIslandCullDense), zmax = asfloat(gMaxZIslandCullDense);
    for (uint i = gi; i < gLightCount; i += TILE_IslandCullDense * TILE_IslandCullDense) {
        Light l = gLights[i];
        float dz = l.viewPos.z;
        if (dz + l.radius < zmin || dz - l.radius > zmax) continue;
        uint slot;
        InterlockedAdd(gCountIslandCullDense, 1, slot);
        if (slot < 512) gListIslandCullDense[slot] = i;
    }
    GroupMemoryBarrierWithGroupSync();
    if (gi == 0) {
        uint tileIdx = gid.y * gTilesX + gid.x;
        gTileCounts[tileIdx] = min(gCountIslandCullDense, 512u);
    }
    for (uint j = gi; j < min(gCountIslandCullDense, 512u); j += TILE_IslandCullDense * TILE_IslandCullDense)
        gTileLights[(gid.y * gTilesX + gid.x) * 512 + j] = gListIslandCullDense[j];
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
    return sum * 0.0625;
}

static const float2 kPoisson34AB[16] = {
    float2(0.12735, -0.21958), float2(0.01452, 0.26580), float2(-0.80098, 0.49453),
    float2(-0.95589, -0.24323), float2(0.59258, -0.00600), float2(-0.16928, 0.45710),
    float2(-0.05719, -0.85272), float2(-0.34588, -0.04444), float2(-0.77251, -0.04638),
    float2(0.10156, -0.00164), float2(-0.16617, -0.72896), float2(-0.57507, 0.37277),
    float2(-0.89595, -0.17143), float2(-0.17105, 0.73760), float2(0.38129, -0.29735),
    float2(-0.29257, 0.84014)
};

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
    return sum * (1.0 / 16.0) * 1.02;
}

static const float2 kPoissonCD06[48] = {
    float2(-0.53457, 0.02775), float2(-0.45599, -0.34777), float2(0.74765, -0.53715),
    float2(0.07443, 0.33082), float2(0.16793, 0.28243), float2(-0.53886, -0.57304),
    float2(-0.33346, -0.03318), float2(-0.11349, 0.85473), float2(0.75152, 0.51731),
    float2(-0.61802, -0.02043), float2(0.37401, -0.61674), float2(-0.12622, -0.16478),
    float2(-0.03864, -0.14469), float2(-0.21483, -0.94134), float2(-0.56308, 0.77986),
    float2(0.04166, 0.86103), float2(-0.28285, -0.73647), float2(0.32545, -0.10119),
    float2(-0.21388, 0.01039), float2(0.66915, 0.26925), float2(-0.50666, 0.62708),
    float2(-0.14815, -0.15473), float2(0.09088, 0.59599), float2(-0.35686, -0.85856),
    float2(-0.00030, 0.86826), float2(0.44992, -0.36973), float2(0.61479, 0.07070),
    float2(0.56387, 0.16017), float2(-0.56990, 0.60776), float2(0.02898, 0.50102),
    float2(-0.33653, 0.76370), float2(0.31654, -0.25039), float2(0.13595, 0.84146),
    float2(0.31009, 0.94214), float2(0.85153, 0.13427), float2(0.18187, 0.03595),
    float2(-0.46777, -0.57138), float2(0.09041, -0.91146), float2(0.46553, -0.43050),
    float2(0.68913, 0.11290), float2(-0.07980, 0.22461), float2(0.16487, -0.31438),
    float2(-0.43496, 0.10674), float2(-0.11387, -0.93219), float2(0.19229, -0.69042),
    float2(-0.34889, 0.17940), float2(0.16122, 0.39141), float2(-0.53888, -0.62949)
};

#define TILE_SpanCullPacked 8
groupshared uint gMinZSpanCullPacked, gMaxZSpanCullPacked, gCountSpanCullPacked;
groupshared uint gListSpanCullPacked[256];
[numthreads(TILE_SpanCullPacked, TILE_SpanCullPacked, 1)]
void MainSpanCullPacked(uint3 gid : SV_GroupID, uint3 tid : SV_GroupThreadID, uint gi : SV_GroupIndex) {
    if (gi == 0) { gMinZSpanCullPacked = 0x7F7FFFFF; gMaxZSpanCullPacked = 0; gCountSpanCullPacked = 0; }
    GroupMemoryBarrierWithGroupSync();
    uint2 px = gid.xy * TILE_SpanCullPacked + tid.xy;
    float z = gDepth.Load(int3(px, 0));
    InterlockedMin(gMinZSpanCullPacked, asuint(z));
    InterlockedMax(gMaxZSpanCullPacked, asuint(z));
    GroupMemoryBarrierWithGroupSync();
    float zmin = asfloat(gMinZSpanCullPacked), zmax = asfloat(gMaxZSpanCullPacked);
    for (uint i = gi; i < gLightCount; i += TILE_SpanCullPacked * TILE_SpanCullPacked) {
        Light l = gLights[i];
        float dz = l.viewPos.z;
        if (dz + l.radius < zmin || dz - l.radius > zmax) continue;
        uint slot;
        InterlockedAdd(gCountSpanCullPacked, 1, slot);
        if (slot < 256) gListSpanCullPacked[slot] = i;
    }
    GroupMemoryBarrierWithGroupSync();
    if (gi == 0) {
        uint tileIdx = gid.y * gTilesX + gid.x;
        gTileCounts[tileIdx] = min(gCountSpanCullPacked, 256u);
    }
    for (uint j = gi; j < min(gCountSpanCullPacked, 256u); j += TILE_SpanCullPacked * TILE_SpanCullPacked)
        gTileLights[(gid.y * gTilesX + gid.x) * 256 + j] = gListSpanCullPacked[j];
}

float3 KarisHandlePass(float3 c) { return c / (1.0 + dot(c, float3(0.2126, 0.7152, 0.0722))); }
float3 DownHandlePass(Texture2D src, SamplerState s, float2 uv, float2 texel) {
    float3 a = src.Sample(s, uv + texel * float2(-2, -2)).rgb, b = src.Sample(s, uv + texel * float2(0, -2)).rgb, c = src.Sample(s, uv + texel * float2(2, -2)).rgb;
    float3 d = src.Sample(s, uv + texel * float2(-1, -1)).rgb, e = src.Sample(s, uv + texel * float2(1, -1)).rgb;
    float3 f = src.Sample(s, uv + texel * float2(-2, 0)).rgb, g = src.Sample(s, uv).rgb, h = src.Sample(s, uv + texel * float2(2, 0)).rgb;
    float3 i = src.Sample(s, uv + texel * float2(-1, 1)).rgb, j = src.Sample(s, uv + texel * float2(1, 1)).rgb;
    float3 k = src.Sample(s, uv + texel * float2(-2, 2)).rgb, l = src.Sample(s, uv + texel * float2(0, 2)).rgb, m = src.Sample(s, uv + texel * float2(2, 2)).rgb;
    float3 g0 = KarisHandlePass((a + b + f + g) * 0.25), g1 = KarisHandlePass((b + c + g + h) * 0.25), g2 = KarisHandlePass((f + g + k + l) * 0.25), g3 = KarisHandlePass((g + h + l + m) * 0.25), g4 = KarisHandlePass((d + e + i + j) * 0.25);
    return g0 * 0.125 + g1 * 0.125 + g2 * 0.125 + g3 * 0.125 + g4 * 0.5;
}
float3 UpHandlePass(Texture2D src, SamplerState s, float2 uv, float2 texel, float radius) {
    float4 o = texel.xyxy * float4(1, 1, -1, 0) * radius;
    float3 sum = src.Sample(s, uv - o.xy).rgb + 2 * src.Sample(s, uv - o.wy).rgb + src.Sample(s, uv + o.zy).rgb;
    sum += 2 * src.Sample(s, uv - o.xw).rgb + 4 * src.Sample(s, uv).rgb + 2 * src.Sample(s, uv + o.xw).rgb;
    sum += src.Sample(s, uv - o.zy).rgb + 2 * src.Sample(s, uv + o.wy).rgb + src.Sample(s, uv + o.xy).rgb;
    return sum * (1.0 / 16.0);
}

static const float3 kSsaoKernelInputPass[16] = {
    float3(0.08525, 0.05184, 0.00671),
    float3(0.03586, -0.04667, 0.08516),
    float3(0.00589, 0.09667, 0.06025),
    float3(-0.05090, -0.08746, 0.08420),
    float3(-0.07745, -0.07254, 0.11469),
    float3(-0.12595, -0.11967, 0.07154),
    float3(-0.10611, -0.17291, 0.10087),
    float3(0.15571, 0.10983, 0.19447),
    float3(0.26959, -0.08750, 0.15903),
    float3(-0.10425, -0.19262, 0.31635),
    float3(0.09587, -0.30097, 0.32270),
    float3(-0.32079, 0.25113, 0.33176),
    float3(0.37211, 0.29867, 0.37399),
    float3(-0.14056, -0.67836, 0.04357),
    float3(0.15832, 0.46488, 0.61761),
    float3(-0.66223, -0.36856, 0.46853)
};
float SsaoInputPass(float2 uv, float3 viewPos, float3 viewNrm, float2 noiseScale) {
    float3 rv = gNoise.Sample(gPointWrap, uv * noiseScale).xyz * 2.0 - 1.0;
    float3 t = normalize(rv - viewNrm * dot(rv, viewNrm));
    float3x3 tbn = float3x3(t, cross(viewNrm, t), viewNrm);
    float occ = 0.0;
    [unroll]
    for (int i = 0; i < 16; ++i) {
        float3 sp = viewPos + mul(kSsaoKernelInputPass[i], tbn) * 0.5;
        float4 pp = mul(gProj, float4(sp, 1.0));
        float2 suv = pp.xy / pp.w * float2(0.5, -0.5) + 0.5;
        float d = gLinearDepth.SampleLevel(gPointClamp, suv, 0);
        occ += (d <= sp.z - 0.025 ? 1.0 : 0.0) * smoothstep(0.0, 1.0, 1.0 / abs(viewPos.z - d));
    }
    return 1.0 - occ / 16.0;
}

float3 KarisProbePassLocal(float3 c) { return c / (1.0 + dot(c, float3(0.2126, 0.7152, 0.0722))); }
float3 DownProbePassLocal(Texture2D src, SamplerState s, float2 uv, float2 texel) {
    float3 a = src.Sample(s, uv + texel * float2(-2, -2)).rgb, b = src.Sample(s, uv + texel * float2(0, -2)).rgb, c = src.Sample(s, uv + texel * float2(2, -2)).rgb;
    float3 d = src.Sample(s, uv + texel * float2(-1, -1)).rgb, e = src.Sample(s, uv + texel * float2(1, -1)).rgb;
    float3 f = src.Sample(s, uv + texel * float2(-2, 0)).rgb, g = src.Sample(s, uv).rgb, h = src.Sample(s, uv + texel * float2(2, 0)).rgb;
    float3 i = src.Sample(s, uv + texel * float2(-1, 1)).rgb, j = src.Sample(s, uv + texel * float2(1, 1)).rgb;
    float3 k = src.Sample(s, uv + texel * float2(-2, 2)).rgb, l = src.Sample(s, uv + texel * float2(0, 2)).rgb, m = src.Sample(s, uv + texel * float2(2, 2)).rgb;
    float3 g0 = KarisProbePassLocal((a + b + f + g) * 0.25), g1 = KarisProbePassLocal((b + c + g + h) * 0.25), g2 = KarisProbePassLocal((f + g + k + l) * 0.25), g3 = KarisProbePassLocal((g + h + l + m) * 0.25), g4 = KarisProbePassLocal((d + e + i + j) * 0.25);
    return g0 * 0.125 + g1 * 0.125 + g2 * 0.125 + g3 * 0.125 + g4 * 0.5;
}
float3 UpProbePassLocal(Texture2D src, SamplerState s, float2 uv, float2 texel, float radius) {
    float4 o = texel.xyxy * float4(1, 1, -1, 0) * radius;
    float3 sum = src.Sample(s, uv - o.xy).rgb + 2 * src.Sample(s, uv - o.wy).rgb + src.Sample(s, uv + o.zy).rgb;
    sum += 2 * src.Sample(s, uv - o.xw).rgb + 4 * src.Sample(s, uv).rgb + 2 * src.Sample(s, uv + o.xw).rgb;
    sum += src.Sample(s, uv - o.zy).rgb + 2 * src.Sample(s, uv + o.wy).rgb + src.Sample(s, uv + o.xy).rgb;
    return sum * 0.0625;
}

#define TILE_ChunkCullStable 16
groupshared uint gMinZChunkCullStable, gMaxZChunkCullStable, gCountChunkCullStable;
groupshared uint gListChunkCullStable[256];
[numthreads(TILE_ChunkCullStable, TILE_ChunkCullStable, 1)]
void MainChunkCullStable(uint3 gid : SV_GroupID, uint3 tid : SV_GroupThreadID, uint gi : SV_GroupIndex) {
    if (gi == 0) { gMinZChunkCullStable = 0x7F7FFFFF; gMaxZChunkCullStable = 0; gCountChunkCullStable = 0; }
    GroupMemoryBarrierWithGroupSync();
    uint2 px = gid.xy * TILE_ChunkCullStable + tid.xy;
    float z = gDepth.Load(int3(px, 0));
    InterlockedMin(gMinZChunkCullStable, asuint(z));
    InterlockedMax(gMaxZChunkCullStable, asuint(z));
    GroupMemoryBarrierWithGroupSync();
    float zmin = asfloat(gMinZChunkCullStable), zmax = asfloat(gMaxZChunkCullStable);
    for (uint i = gi; i < gLightCount; i += TILE_ChunkCullStable * TILE_ChunkCullStable) {
        Light l = gLights[i];
        float dz = l.viewPos.z;
        if (dz + l.radius < zmin || dz - l.radius > zmax) continue;
        uint slot;
        InterlockedAdd(gCountChunkCullStable, 1, slot);
        if (slot < 256) gListChunkCullStable[slot] = i;
    }
    GroupMemoryBarrierWithGroupSync();
    if (gi == 0) {
        uint tileIdx = gid.y * gTilesX + gid.x;
        gTileCounts[tileIdx] = min(gCountChunkCullStable, 256u);
    }
    for (uint j = gi; j < min(gCountChunkCullStable, 256u); j += TILE_ChunkCullStable * TILE_ChunkCullStable)
        gTileLights[(gid.y * gTilesX + gid.x) * 256 + j] = gListChunkCullStable[j];
}

#define TILE_TokenCull 32
groupshared uint gMinZTokenCull, gMaxZTokenCull, gCountTokenCull;
groupshared uint gListTokenCull[128];
[numthreads(TILE_TokenCull, TILE_TokenCull, 1)]
void MainTokenCull(uint3 gid : SV_GroupID, uint3 tid : SV_GroupThreadID, uint gi : SV_GroupIndex) {
    if (gi == 0) { gMinZTokenCull = 0x7F7FFFFF; gMaxZTokenCull = 0; gCountTokenCull = 0; }
    GroupMemoryBarrierWithGroupSync();
    uint2 px = gid.xy * TILE_TokenCull + tid.xy;
    float z = gDepth.Load(int3(px, 0));
    InterlockedMin(gMinZTokenCull, asuint(z));
    InterlockedMax(gMaxZTokenCull, asuint(z));
    GroupMemoryBarrierWithGroupSync();
    float zmin = asfloat(gMinZTokenCull), zmax = asfloat(gMaxZTokenCull);
    for (uint i = gi; i < gLightCount; i += TILE_TokenCull * TILE_TokenCull) {
        Light l = gLights[i];
        float dz = l.viewPos.z;
        if (dz + l.radius < zmin || dz - l.radius > zmax) continue;
        uint slot;
        InterlockedAdd(gCountTokenCull, 1, slot);
        if (slot < 128) gListTokenCull[slot] = i;
    }
    GroupMemoryBarrierWithGroupSync();
    if (gi == 0) {
        uint tileIdx = gid.y * gTilesX + gid.x;
        gTileCounts[tileIdx] = min(gCountTokenCull, 128u);
    }
    for (uint j = gi; j < min(gCountTokenCull, 128u); j += TILE_TokenCull * TILE_TokenCull)
        gTileLights[(gid.y * gTilesX + gid.x) * 128 + j] = gListTokenCull[j];
}

float3 KarisCellPassPacked(float3 c) { return c / (1.0 + dot(c, float3(0.2126, 0.7152, 0.0722))); }
float3 DownCellPassPacked(Texture2D src, SamplerState s, float2 uv, float2 texel) {
    float3 a = src.Sample(s, uv + texel * float2(-2, -2)).rgb, b = src.Sample(s, uv + texel * float2(0, -2)).rgb, c = src.Sample(s, uv + texel * float2(2, -2)).rgb;
    float3 d = src.Sample(s, uv + texel * float2(-1, -1)).rgb, e = src.Sample(s, uv + texel * float2(1, -1)).rgb;
    float3 f = src.Sample(s, uv + texel * float2(-2, 0)).rgb, g = src.Sample(s, uv).rgb, h = src.Sample(s, uv + texel * float2(2, 0)).rgb;
    float3 i = src.Sample(s, uv + texel * float2(-1, 1)).rgb, j = src.Sample(s, uv + texel * float2(1, 1)).rgb;
    float3 k = src.Sample(s, uv + texel * float2(-2, 2)).rgb, l = src.Sample(s, uv + texel * float2(0, 2)).rgb, m = src.Sample(s, uv + texel * float2(2, 2)).rgb;
    float3 g0 = KarisCellPassPacked((a + b + f + g) * 0.25), g1 = KarisCellPassPacked((b + c + g + h) * 0.25), g2 = KarisCellPassPacked((f + g + k + l) * 0.25), g3 = KarisCellPassPacked((g + h + l + m) * 0.25), g4 = KarisCellPassPacked((d + e + i + j) * 0.25);
    return g0 * 0.125 + g1 * 0.125 + g2 * 0.125 + g3 * 0.125 + g4 * 0.5;
}
float3 UpCellPassPacked(Texture2D src, SamplerState s, float2 uv, float2 texel, float radius) {
    float4 o = texel.xyxy * float4(1, 1, -1, 0) * radius;
    float3 sum = src.Sample(s, uv - o.xy).rgb + 2 * src.Sample(s, uv - o.wy).rgb + src.Sample(s, uv + o.zy).rgb;
    sum += 2 * src.Sample(s, uv - o.xw).rgb + 4 * src.Sample(s, uv).rgb + 2 * src.Sample(s, uv + o.xw).rgb;
    sum += src.Sample(s, uv - o.zy).rgb + 2 * src.Sample(s, uv + o.wy).rgb + src.Sample(s, uv + o.xy).rgb;
    return sum * (1.0 / 16.0) * 1.02;
}

float3 KarisCursorPassStable(float3 c) { return c / (1.0 + dot(c, float3(0.2126, 0.7152, 0.0722))); }
float3 DownCursorPassStable(Texture2D src, SamplerState s, float2 uv, float2 texel) {
    float3 a = src.Sample(s, uv + texel * float2(-2, -2)).rgb, b = src.Sample(s, uv + texel * float2(0, -2)).rgb, c = src.Sample(s, uv + texel * float2(2, -2)).rgb;
    float3 d = src.Sample(s, uv + texel * float2(-1, -1)).rgb, e = src.Sample(s, uv + texel * float2(1, -1)).rgb;
    float3 f = src.Sample(s, uv + texel * float2(-2, 0)).rgb, g = src.Sample(s, uv).rgb, h = src.Sample(s, uv + texel * float2(2, 0)).rgb;
    float3 i = src.Sample(s, uv + texel * float2(-1, 1)).rgb, j = src.Sample(s, uv + texel * float2(1, 1)).rgb;
    float3 k = src.Sample(s, uv + texel * float2(-2, 2)).rgb, l = src.Sample(s, uv + texel * float2(0, 2)).rgb, m = src.Sample(s, uv + texel * float2(2, 2)).rgb;
    float3 g0 = KarisCursorPassStable((a + b + f + g) * 0.25), g1 = KarisCursorPassStable((b + c + g + h) * 0.25), g2 = KarisCursorPassStable((f + g + k + l) * 0.25), g3 = KarisCursorPassStable((g + h + l + m) * 0.25), g4 = KarisCursorPassStable((d + e + i + j) * 0.25);
    return g0 * 0.125 + g1 * 0.125 + g2 * 0.125 + g3 * 0.125 + g4 * 0.5;
}
float3 UpCursorPassStable(Texture2D src, SamplerState s, float2 uv, float2 texel, float radius) {
    float4 o = texel.xyxy * float4(1, 1, -1, 0) * radius;
    float3 sum = src.Sample(s, uv - o.xy).rgb + 2 * src.Sample(s, uv - o.wy).rgb + src.Sample(s, uv + o.zy).rgb;
    sum += 2 * src.Sample(s, uv - o.xw).rgb + 4 * src.Sample(s, uv).rgb + 2 * src.Sample(s, uv + o.xw).rgb;
    sum += src.Sample(s, uv - o.zy).rgb + 2 * src.Sample(s, uv + o.wy).rgb + src.Sample(s, uv + o.xy).rgb;
    return sum * (1.0 / 16.0) * 1.02;
}

