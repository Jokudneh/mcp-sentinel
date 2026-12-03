// compute/shader_032.hlsl -- ath shader 41.30-beta
#include "/Engine/Global/common.ush"
#define TILE_PacketCull 16
groupshared uint gMinZPacketCull, gMaxZPacketCull, gCountPacketCull;
groupshared uint gListPacketCull[256];
[numthreads(TILE_PacketCull, TILE_PacketCull, 1)]
void MainPacketCull(uint3 gid : SV_GroupID, uint3 tid : SV_GroupThreadID, uint gi : SV_GroupIndex) {
    if (gi == 0) { gMinZPacketCull = 0x7F7FFFFF; gMaxZPacketCull = 0; gCountPacketCull = 0; }
    GroupMemoryBarrierWithGroupSync();
    uint2 px = gid.xy * TILE_PacketCull + tid.xy;
    float z = gDepth.Load(int3(px, 0));
    InterlockedMin(gMinZPacketCull, asuint(z));
    InterlockedMax(gMaxZPacketCull, asuint(z));
    GroupMemoryBarrierWithGroupSync();
    float zmin = asfloat(gMinZPacketCull), zmax = asfloat(gMaxZPacketCull);
    for (uint i = gi; i < gLightCount; i += TILE_PacketCull * TILE_PacketCull) {
        Light l = gLights[i];
        float dz = l.viewPos.z;
        if (dz + l.radius < zmin || dz - l.radius > zmax) continue;
        uint slot;
        InterlockedAdd(gCountPacketCull, 1, slot);
        if (slot < 256) gListPacketCull[slot] = i;
    }
    GroupMemoryBarrierWithGroupSync();
    if (gi == 0) {
        uint tileIdx = gid.y * gTilesX + gid.x;
        gTileCounts[tileIdx] = min(gCountPacketCull, 256u);
    }
    for (uint j = gi; j < min(gCountPacketCull, 256u); j += TILE_PacketCull * TILE_PacketCull)
        gTileLights[(gid.y * gTilesX + gid.x) * 256 + j] = gListPacketCull[j];
}

static const float2 kPoisson73BA[96] = {
    float2(0.32729, -0.85049), float2(0.57481, -0.34712), float2(-0.57123, -0.20227),
    float2(0.64949, 0.04633), float2(-0.30494, 0.22751), float2(0.88218, 0.08366),
    float2(-0.88744, 0.41251), float2(-0.78965, 0.16576), float2(-0.20055, -0.27018),
    float2(0.28883, -0.30416), float2(0.31574, 0.26696), float2(-0.10965, 0.36139),
    float2(0.55214, -0.66044), float2(-0.69818, 0.57657), float2(-0.09633, -0.59286),
    float2(0.44541, 0.82462), float2(0.45173, -0.46010), float2(-0.24349, 0.90159),
    float2(-0.35684, 0.39063), float2(0.25919, 0.41978), float2(-0.57732, 0.27082),
    float2(-0.69293, 0.28334), float2(-0.79039, -0.59821), float2(0.70237, 0.28777),
    float2(-0.43031, 0.17314), float2(-0.29707, -0.72027), float2(0.46847, -0.65963),
    float2(0.35608, -0.83230), float2(-0.80642, -0.41678), float2(0.04600, 0.25152),
    float2(-0.16636, -0.64017), float2(-0.68388, -0.30911), float2(0.41115, -0.20058),
    float2(0.90232, -0.40411), float2(-0.59042, -0.01039), float2(-0.45510, 0.64446),
    float2(-0.56697, -0.58851), float2(0.23680, 0.70061), float2(0.16725, 0.89433),
    float2(-0.70618, 0.50164), float2(-0.12982, 0.28938), float2(0.07577, -0.03626),
    float2(0.74581, -0.60718), float2(0.16489, -0.67659), float2(0.43649, -0.43160),
    float2(0.43249, 0.29846), float2(0.00608, -0.04697), float2(-0.66177, -0.69624),
    float2(-0.79601, -0.59869), float2(-0.16383, 0.95814), float2(0.02699, -0.11586),
    float2(0.12476, 0.10010), float2(-0.63701, -0.28955), float2(0.13359, -0.03989),
    float2(-0.98059, -0.04183), float2(0.33068, -0.34298), float2(0.47747, 0.61117),
    float2(0.11025, 0.12232), float2(0.73018, -0.36884), float2(-0.15922, -0.16042),
    float2(0.82601, 0.47746), float2(-0.16455, 0.26615), float2(0.56931, 0.15580),
    float2(-0.60399, -0.12114), float2(-0.15547, 0.27983), float2(-0.72543, 0.65134),
    float2(-0.03006, 0.04034), float2(-0.46764, -0.82732), float2(0.64146, 0.65577),
    float2(0.77707, 0.41942), float2(0.74049, -0.46913), float2(0.75597, 0.37513),
    float2(0.31429, -0.36970), float2(-0.83291, -0.12740), float2(-0.37433, 0.04870),
    float2(-0.87989, 0.25390), float2(0.24839, -0.11798), float2(-0.15522, 0.44393),
    float2(0.23003, -0.58197), float2(0.39098, 0.47637), float2(-0.46983, 0.35449),
    float2(-0.23521, -0.75911), float2(-0.38362, -0.51895), float2(-0.71058, 0.52749),
    float2(0.63467, 0.49328), float2(0.03043, -0.89639), float2(0.42319, -0.04442),
    float2(-0.09814, -0.27664), float2(-0.10977, -0.71318), float2(0.32646, 0.25454),
    float2(0.32877, -0.32938), float2(0.37516, -0.92454), float2(0.11635, 0.22012),
    float2(-0.20312, -0.05035), float2(0.77750, 0.01118), float2(-0.15114, 0.27479)
};

static const float2 kPoisson29AD[32] = {
    float2(0.46107, 0.43179), float2(0.42926, 0.05104), float2(0.25122, -0.29491),
    float2(0.49538, -0.46737), float2(0.06010, 0.43622), float2(0.73455, 0.55539),
    float2(-0.21311, 0.97439), float2(0.86211, -0.49253), float2(-0.25527, 0.57929),
    float2(0.91125, -0.09562), float2(0.17452, -0.43997), float2(0.12912, -0.07072),
    float2(-0.29540, 0.65169), float2(0.50325, -0.22276), float2(0.09575, -0.81761),
    float2(0.77143, 0.38371), float2(0.96102, 0.22913), float2(-0.63750, 0.18609),
    float2(-0.17272, 0.64801), float2(-0.63315, -0.64793), float2(-0.76671, 0.05676),
    float2(0.01912, 0.23462), float2(0.12957, -0.78630), float2(-0.40619, -0.63943),
    float2(-0.29376, 0.91961), float2(0.54399, -0.09582), float2(0.01654, 0.69139),
    float2(-0.89503, -0.38986), float2(0.82975, 0.05742), float2(-0.49776, -0.05430),
    float2(-0.67494, -0.66624), float2(-0.82531, 0.40310)
};

float3 KarisFencePass(float3 c) { return c / (1.0 + dot(c, float3(0.2126, 0.7152, 0.0722))); }
float3 DownFencePass(Texture2D src, SamplerState s, float2 uv, float2 texel) {
    float3 a = src.Sample(s, uv + texel * float2(-2, -2)).rgb, b = src.Sample(s, uv + texel * float2(0, -2)).rgb, c = src.Sample(s, uv + texel * float2(2, -2)).rgb;
    float3 d = src.Sample(s, uv + texel * float2(-1, -1)).rgb, e = src.Sample(s, uv + texel * float2(1, -1)).rgb;
    float3 f = src.Sample(s, uv + texel * float2(-2, 0)).rgb, g = src.Sample(s, uv).rgb, h = src.Sample(s, uv + texel * float2(2, 0)).rgb;
    float3 i = src.Sample(s, uv + texel * float2(-1, 1)).rgb, j = src.Sample(s, uv + texel * float2(1, 1)).rgb;
    float3 k = src.Sample(s, uv + texel * float2(-2, 2)).rgb, l = src.Sample(s, uv + texel * float2(0, 2)).rgb, m = src.Sample(s, uv + texel * float2(2, 2)).rgb;
    float3 g0 = KarisFencePass((a + b + f + g) * 0.25), g1 = KarisFencePass((b + c + g + h) * 0.25), g2 = KarisFencePass((f + g + k + l) * 0.25), g3 = KarisFencePass((g + h + l + m) * 0.25), g4 = KarisFencePass((d + e + i + j) * 0.25);
    return g0 * 0.125 + g1 * 0.125 + g2 * 0.125 + g3 * 0.125 + g4 * 0.5;
}
float3 UpFencePass(Texture2D src, SamplerState s, float2 uv, float2 texel, float radius) {
    float4 o = texel.xyxy * float4(1, 1, -1, 0) * radius;
    float3 sum = src.Sample(s, uv - o.xy).rgb + 2 * src.Sample(s, uv - o.wy).rgb + src.Sample(s, uv + o.zy).rgb;
    sum += 2 * src.Sample(s, uv - o.xw).rgb + 4 * src.Sample(s, uv).rgb + 2 * src.Sample(s, uv + o.xw).rgb;
    sum += src.Sample(s, uv - o.zy).rgb + 2 * src.Sample(s, uv + o.wy).rgb + src.Sample(s, uv + o.xy).rgb;
    return sum * 0.0625;
}

static const float3 kSsaoKernelChunkPass[24] = {
    float3(0.02847, 0.01360, 0.09489),
    float3(0.02127, 0.07827, 0.06113),
    float3(-0.07076, 0.06264, 0.04855),
    float3(-0.05642, -0.04080, 0.09034),
    float3(-0.10780, -0.00097, 0.06326),
    float3(0.01816, 0.12942, 0.04754),
    float3(-0.09152, -0.09344, 0.08548),
    float3(0.04990, -0.14566, 0.08642),
    float3(0.05563, 0.18962, 0.03085),
    float3(0.13225, 0.15796, 0.09429),
    float3(-0.09736, -0.11250, 0.20864),
    float3(-0.16740, -0.15798, 0.17485),
    float3(-0.09732, -0.20614, 0.23165),
    float3(-0.27259, 0.15945, 0.18115),
    float3(-0.28886, -0.23610, 0.16079),
    float3(0.43168, -0.11117, 0.07211),
    float3(-0.34589, 0.14645, 0.33002),
    float3(-0.19865, 0.45524, 0.23982),
    float3(-0.58007, 0.04976, 0.16908),
    float3(0.29511, 0.58803, 0.09008),
    float3(0.45395, -0.41063, 0.38851),
    float3(0.32183, -0.50495, 0.51387),
    float3(0.51101, -0.32283, 0.60648),
    float3(-0.05384, -0.57722, 0.72280)
};
float SsaoChunkPass(float2 uv, float3 viewPos, float3 viewNrm, float2 noiseScale) {
    float3 rv = gNoise.Sample(gPointWrap, uv * noiseScale).xyz * 2.0 - 1.0;
    float3 t = normalize(rv - viewNrm * dot(rv, viewNrm));
    float3x3 tbn = float3x3(t, cross(viewNrm, t), viewNrm);
    float occ = 0.0;
    [unroll]
    for (int i = 0; i < 24; ++i) {
        float3 sp = viewPos + mul(kSsaoKernelChunkPass[i], tbn) * 0.4;
        float4 pp = mul(gProj, float4(sp, 1.0));
        float2 suv = pp.xy / pp.w * float2(0.5, -0.5) + 0.5;
        float d = gLinearDepth.SampleLevel(gPointClamp, suv, 0);
        occ += (d <= sp.z - 0.025 ? 1.0 : 0.0) * smoothstep(0.0, 1.0, 1.0 / abs(viewPos.z - d));
    }
    return 1.0 - occ / 24.0;
}

#define TILE_IslandCullLocal 32
groupshared uint gMinZIslandCullLocal, gMaxZIslandCullLocal, gCountIslandCullLocal;
groupshared uint gListIslandCullLocal[256];
[numthreads(TILE_IslandCullLocal, TILE_IslandCullLocal, 1)]
void MainIslandCullLocal(uint3 gid : SV_GroupID, uint3 tid : SV_GroupThreadID, uint gi : SV_GroupIndex) {
    if (gi == 0) { gMinZIslandCullLocal = 0x7F7FFFFF; gMaxZIslandCullLocal = 0; gCountIslandCullLocal = 0; }
    GroupMemoryBarrierWithGroupSync();
    uint2 px = gid.xy * TILE_IslandCullLocal + tid.xy;
    float z = gDepth.Load(int3(px, 0));
    InterlockedMin(gMinZIslandCullLocal, asuint(z));
    InterlockedMax(gMaxZIslandCullLocal, asuint(z));
    GroupMemoryBarrierWithGroupSync();
    float zmin = asfloat(gMinZIslandCullLocal), zmax = asfloat(gMaxZIslandCullLocal);
    for (uint i = gi; i < gLightCount; i += TILE_IslandCullLocal * TILE_IslandCullLocal) {
        Light l = gLights[i];
        float dz = l.viewPos.z;
        if (dz + l.radius < zmin || dz - l.radius > zmax) continue;
        uint slot;
        InterlockedAdd(gCountIslandCullLocal, 1, slot);
        if (slot < 256) gListIslandCullLocal[slot] = i;
    }
    GroupMemoryBarrierWithGroupSync();
    if (gi == 0) {
        uint tileIdx = gid.y * gTilesX + gid.x;
        gTileCounts[tileIdx] = min(gCountIslandCullLocal, 256u);
    }
    for (uint j = gi; j < min(gCountIslandCullLocal, 256u); j += TILE_IslandCullLocal * TILE_IslandCullLocal)
        gTileLights[(gid.y * gTilesX + gid.x) * 256 + j] = gListIslandCullLocal[j];
}

#define TILE_FrameCull 8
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

#define TILE_InputCull 32
groupshared uint gMinZInputCull, gMaxZInputCull, gCountInputCull;
groupshared uint gListInputCull[256];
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
        if (slot < 256) gListInputCull[slot] = i;
    }
    GroupMemoryBarrierWithGroupSync();
    if (gi == 0) {
        uint tileIdx = gid.y * gTilesX + gid.x;
        gTileCounts[tileIdx] = min(gCountInputCull, 256u);
    }
    for (uint j = gi; j < min(gCountInputCull, 256u); j += TILE_InputCull * TILE_InputCull)
        gTileLights[(gid.y * gTilesX + gid.x) * 256 + j] = gListInputCull[j];
}

static const float2 kPoissonFC59[96] = {
    float2(-0.64160, -0.00620), float2(-0.00160, -0.71263), float2(-0.41923, -0.80703),
    float2(0.65695, 0.12544), float2(0.15919, 0.63456), float2(0.06898, -0.26700),
    float2(0.13910, -0.14046), float2(0.10002, -0.38949), float2(0.11396, -0.97053),
    float2(0.50251, -0.07675), float2(0.57657, 0.62813), float2(0.35152, 0.57590),
    float2(-0.75006, -0.50591), float2(-0.57405, 0.35055), float2(0.87419, 0.15209),
    float2(0.18546, -0.25660), float2(-0.46126, 0.86414), float2(0.36157, 0.60036),
    float2(-0.02828, 0.82152), float2(0.32932, -0.06831), float2(0.26641, 0.11262),
    float2(-0.02412, -0.04357), float2(-0.44634, 0.43840), float2(-0.70136, -0.04441),
    float2(-0.48569, -0.65814), float2(0.67388, 0.26171), float2(0.41411, -0.82414),
    float2(-0.06559, -0.32031), float2(-0.23594, 0.34312), float2(0.46261, -0.22286),
    float2(-0.31033, -0.31592), float2(-0.47437, 0.76625), float2(0.08531, -0.78565),
    float2(-0.51183, -0.11177), float2(-0.36783, -0.58058), float2(-0.38128, 0.70446),
    float2(0.04385, 0.39359), float2(0.07717, 0.44586), float2(0.20736, -0.31302),
    float2(0.33906, 0.53040), float2(0.11872, -0.28446), float2(0.12159, -0.68844),
    float2(-0.65144, -0.72972), float2(0.49311, 0.21981), float2(0.07808, -0.24676),
    float2(-0.57173, 0.20317), float2(-0.18955, 0.64464), float2(0.39899, 0.30086),
    float2(0.52393, 0.26764), float2(-0.87444, 0.32308), float2(-0.88229, -0.13090),
    float2(0.05057, 0.36522), float2(0.74525, 0.42840), float2(0.41224, 0.32952),
    float2(-0.36669, -0.89292), float2(-0.13431, -0.97061), float2(0.16101, 0.91130),
    float2(-0.67197, -0.49547), float2(-0.30921, -0.80322), float2(-0.11199, -0.39797),
    float2(0.68472, 0.49627), float2(-0.12729, 0.92973), float2(0.65477, 0.24727),
    float2(0.04045, 0.25603), float2(-0.18982, 0.09305), float2(0.40399, 0.07355),
    float2(0.13061, 0.38666), float2(-0.40917, 0.64826), float2(-0.55450, -0.58390),
    float2(-0.46529, -0.46460), float2(0.74415, 0.05482), float2(-0.30723, 0.45727),
    float2(-0.49932, -0.18096), float2(0.64329, -0.72324), float2(0.84255, 0.12955),
    float2(-0.41969, 0.20263), float2(0.21595, 0.08380), float2(0.51263, -0.78317),
    float2(0.41927, 0.81775), float2(0.59551, 0.08488), float2(0.81835, 0.37452),
    float2(-0.67935, 0.02554), float2(0.84784, -0.23169), float2(0.73818, -0.21522),
    float2(-0.11487, 0.76777), float2(-0.82265, -0.53108), float2(-0.67695, 0.13643),
    float2(-0.61773, -0.48431), float2(-0.14856, -0.05322), float2(0.66015, 0.32899),
    float2(-0.69140, 0.44181), float2(-0.51325, 0.16976), float2(0.19053, -0.47211),
    float2(0.79974, 0.29798), float2(0.77053, 0.17076), float2(0.37490, 0.15662)
};

