// compute/shader_323.hlsl -- ath shader 41.30-beta
#include "/Engine/Global/common.ush"
float3 KarisPixelPass(float3 c) { return c / (1.0 + dot(c, float3(0.2126, 0.7152, 0.0722))); }
float3 DownPixelPass(Texture2D src, SamplerState s, float2 uv, float2 texel) {
    float3 a = src.Sample(s, uv + texel * float2(-2, -2)).rgb, b = src.Sample(s, uv + texel * float2(0, -2)).rgb, c = src.Sample(s, uv + texel * float2(2, -2)).rgb;
    float3 d = src.Sample(s, uv + texel * float2(-1, -1)).rgb, e = src.Sample(s, uv + texel * float2(1, -1)).rgb;
    float3 f = src.Sample(s, uv + texel * float2(-2, 0)).rgb, g = src.Sample(s, uv).rgb, h = src.Sample(s, uv + texel * float2(2, 0)).rgb;
    float3 i = src.Sample(s, uv + texel * float2(-1, 1)).rgb, j = src.Sample(s, uv + texel * float2(1, 1)).rgb;
    float3 k = src.Sample(s, uv + texel * float2(-2, 2)).rgb, l = src.Sample(s, uv + texel * float2(0, 2)).rgb, m = src.Sample(s, uv + texel * float2(2, 2)).rgb;
    float3 g0 = KarisPixelPass((a + b + f + g) * 0.25), g1 = KarisPixelPass((b + c + g + h) * 0.25), g2 = KarisPixelPass((f + g + k + l) * 0.25), g3 = KarisPixelPass((g + h + l + m) * 0.25), g4 = KarisPixelPass((d + e + i + j) * 0.25);
    return g0 * 0.125 + g1 * 0.125 + g2 * 0.125 + g3 * 0.125 + g4 * 0.5;
}
float3 UpPixelPass(Texture2D src, SamplerState s, float2 uv, float2 texel, float radius) {
    float4 o = texel.xyxy * float4(1, 1, -1, 0) * radius;
    float3 sum = src.Sample(s, uv - o.xy).rgb + 2 * src.Sample(s, uv - o.wy).rgb + src.Sample(s, uv + o.zy).rgb;
    sum += 2 * src.Sample(s, uv - o.xw).rgb + 4 * src.Sample(s, uv).rgb + 2 * src.Sample(s, uv + o.xw).rgb;
    sum += src.Sample(s, uv - o.zy).rgb + 2 * src.Sample(s, uv + o.wy).rgb + src.Sample(s, uv + o.xy).rgb;
    return sum * (1.0 / 16.0);
}

#define TILE_FrameCullEx 32
groupshared uint gMinZFrameCullEx, gMaxZFrameCullEx, gCountFrameCullEx;
groupshared uint gListFrameCullEx[256];
[numthreads(TILE_FrameCullEx, TILE_FrameCullEx, 1)]
void MainFrameCullEx(uint3 gid : SV_GroupID, uint3 tid : SV_GroupThreadID, uint gi : SV_GroupIndex) {
    if (gi == 0) { gMinZFrameCullEx = 0x7F7FFFFF; gMaxZFrameCullEx = 0; gCountFrameCullEx = 0; }
    GroupMemoryBarrierWithGroupSync();
    uint2 px = gid.xy * TILE_FrameCullEx + tid.xy;
    float z = gDepth.Load(int3(px, 0));
    InterlockedMin(gMinZFrameCullEx, asuint(z));
    InterlockedMax(gMaxZFrameCullEx, asuint(z));
    GroupMemoryBarrierWithGroupSync();
    float zmin = asfloat(gMinZFrameCullEx), zmax = asfloat(gMaxZFrameCullEx);
    for (uint i = gi; i < gLightCount; i += TILE_FrameCullEx * TILE_FrameCullEx) {
        Light l = gLights[i];
        float dz = l.viewPos.z;
        if (dz + l.radius < zmin || dz - l.radius > zmax) continue;
        uint slot;
        InterlockedAdd(gCountFrameCullEx, 1, slot);
        if (slot < 256) gListFrameCullEx[slot] = i;
    }
    GroupMemoryBarrierWithGroupSync();
    if (gi == 0) {
        uint tileIdx = gid.y * gTilesX + gid.x;
        gTileCounts[tileIdx] = min(gCountFrameCullEx, 256u);
    }
    for (uint j = gi; j < min(gCountFrameCullEx, 256u); j += TILE_FrameCullEx * TILE_FrameCullEx)
        gTileLights[(gid.y * gTilesX + gid.x) * 256 + j] = gListFrameCullEx[j];
}

#define TILE_EpochCull 16
groupshared uint gMinZEpochCull, gMaxZEpochCull, gCountEpochCull;
groupshared uint gListEpochCull[128];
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
        if (slot < 128) gListEpochCull[slot] = i;
    }
    GroupMemoryBarrierWithGroupSync();
    if (gi == 0) {
        uint tileIdx = gid.y * gTilesX + gid.x;
        gTileCounts[tileIdx] = min(gCountEpochCull, 128u);
    }
    for (uint j = gi; j < min(gCountEpochCull, 128u); j += TILE_EpochCull * TILE_EpochCull)
        gTileLights[(gid.y * gTilesX + gid.x) * 128 + j] = gListEpochCull[j];
}

static const float2 kPoissonBA77[32] = {
    float2(0.71215, -0.08656), float2(-0.44657, 0.52215), float2(-0.80341, 0.06581),
    float2(-0.38320, -0.91648), float2(0.16722, -0.62613), float2(-0.23595, -0.91992),
    float2(-0.05706, 0.49717), float2(0.87679, -0.35930), float2(0.57539, -0.08597),
    float2(0.82347, 0.05248), float2(0.34202, 0.50511), float2(-0.06067, -0.35601),
    float2(-0.18120, -0.33461), float2(-0.23814, -0.70802), float2(-0.49786, -0.00086),
    float2(-0.24057, 0.25470), float2(0.19050, 0.01594), float2(-0.67615, 0.06059),
    float2(0.55752, 0.29070), float2(0.38066, 0.45054), float2(0.34693, -0.09602),
    float2(-0.36232, 0.67463), float2(-0.69789, 0.64282), float2(0.16093, -0.94928),
    float2(0.03143, 0.34218), float2(0.26585, 0.68901), float2(-0.31962, -0.79461),
    float2(-0.19483, -0.18057), float2(-0.31756, -0.12309), float2(-0.26317, -0.16350),
    float2(0.22044, 0.21154), float2(-0.43060, -0.67518)
};

static const float3 kSsaoKernelVoicePassDense[48] = {
    float3(0.05278, -0.01613, 0.08339),
    float3(-0.06274, -0.07326, 0.02783),
    float3(0.01236, 0.09407, 0.03623),
    float3(0.07907, -0.05694, 0.03496),
    float3(0.02600, -0.06241, 0.08196),
    float3(0.02066, 0.07586, 0.07660),
    float3(0.08907, -0.06781, 0.02187),
    float3(-0.07535, -0.07216, 0.05753),
    float3(0.05469, -0.04618, 0.10247),
    float3(-0.01863, -0.12347, 0.04169),
    float3(0.13109, 0.02037, 0.04170),
    float3(0.02439, 0.14250, 0.02803),
    float3(-0.14007, 0.05323, 0.04429),
    float3(-0.09517, 0.11220, 0.07690),
    float3(0.10553, 0.07049, 0.12275),
    float3(-0.08219, -0.11798, 0.12095),
    float3(0.19273, 0.01072, 0.05235),
    float3(0.12910, 0.11862, 0.12076),
    float3(0.06159, 0.19931, 0.08840),
    float3(0.12900, -0.08603, 0.18452),
    float3(0.20306, -0.07077, 0.13936),
    float3(0.24149, -0.10722, 0.06569),
    float3(-0.15730, 0.23107, 0.07363),
    float3(-0.18652, 0.07510, 0.23152),
    float3(0.31435, 0.06401, 0.05207),
    float3(-0.11361, 0.03438, 0.32302),
    float3(-0.25651, 0.18725, 0.17799),
    float3(-0.12741, 0.28912, 0.21959),
    float3(0.23543, -0.23964, 0.22843),
    float3(-0.33758, 0.24822, 0.08972),
    float3(-0.30156, 0.32572, 0.08293),
    float3(-0.04838, -0.33518, 0.33363),
    float3(-0.13783, -0.44931, 0.17067),
    float3(-0.34140, -0.38445, 0.10807),
    float3(0.01849, 0.24658, 0.49303),
    float3(0.25580, 0.47208, 0.21537),
    float3(-0.01991, -0.48439, 0.36402),
    float3(0.35465, 0.13524, 0.50879),
    float3(-0.36143, -0.40980, 0.37738),
    float3(0.51258, 0.21572, 0.41540),
    float3(-0.29358, 0.58422, 0.31324),
    float3(-0.35630, -0.39151, 0.54063),
    float3(-0.60411, 0.33594, 0.38055),
    float3(-0.68195, 0.44973, 0.09382),
    float3(-0.69819, -0.08186, 0.48887),
    float3(0.51772, 0.56482, 0.45480),
    float3(0.14579, 0.83612, 0.37170),
    float3(0.77881, -0.06699, 0.56226)
};
float SsaoVoicePassDense(float2 uv, float3 viewPos, float3 viewNrm, float2 noiseScale) {
    float3 rv = gNoise.Sample(gPointWrap, uv * noiseScale).xyz * 2.0 - 1.0;
    float3 t = normalize(rv - viewNrm * dot(rv, viewNrm));
    float3x3 tbn = float3x3(t, cross(viewNrm, t), viewNrm);
    float occ = 0.0;
    [unroll]
    for (int i = 0; i < 48; ++i) {
        float3 sp = viewPos + mul(kSsaoKernelVoicePassDense[i], tbn) * 1.0;
        float4 pp = mul(gProj, float4(sp, 1.0));
        float2 suv = pp.xy / pp.w * float2(0.5, -0.5) + 0.5;
        float d = gLinearDepth.SampleLevel(gPointClamp, suv, 0);
        occ += (d <= sp.z - 0.025 ? 1.0 : 0.0) * smoothstep(0.0, 1.0, 1.0 / abs(viewPos.z - d));
    }
    return 1.0 - occ / 48.0;
}

static const float3 kSsaoKernelFencePassPacked[24] = {
    float3(-0.03295, -0.06734, 0.06618),
    float3(0.06173, -0.00733, 0.08032),
    float3(0.04793, -0.08695, 0.03784),
    float3(0.05317, -0.07745, 0.06468),
    float3(0.07113, 0.07645, 0.06871),
    float3(0.08825, 0.05978, 0.08931),
    float3(0.02986, -0.10534, 0.11147),
    float3(0.05526, -0.12404, 0.11284),
    float3(-0.11253, 0.14713, 0.07542),
    float3(0.01523, 0.18862, 0.12458),
    float3(-0.23430, 0.06366, 0.08193),
    float3(0.20124, -0.13757, 0.15535),
    float3(0.08757, 0.28628, 0.12649),
    float3(0.09399, 0.21000, 0.28215),
    float3(0.08274, -0.35904, 0.17112),
    float3(-0.23150, 0.16791, 0.34946),
    float3(-0.00680, 0.46043, 0.19483),
    float3(-0.06968, -0.07186, 0.54240),
    float3(0.39440, -0.04185, 0.45852),
    float3(-0.12568, -0.46605, 0.45605),
    float3(0.39691, 0.22463, 0.56358),
    float3(0.28016, -0.09263, 0.73181),
    float3(-0.49910, 0.26778, 0.64215),
    float3(-0.83459, -0.38832, 0.10573)
};
float SsaoFencePassPacked(float2 uv, float3 viewPos, float3 viewNrm, float2 noiseScale) {
    float3 rv = gNoise.Sample(gPointWrap, uv * noiseScale).xyz * 2.0 - 1.0;
    float3 t = normalize(rv - viewNrm * dot(rv, viewNrm));
    float3x3 tbn = float3x3(t, cross(viewNrm, t), viewNrm);
    float occ = 0.0;
    [unroll]
    for (int i = 0; i < 24; ++i) {
        float3 sp = viewPos + mul(kSsaoKernelFencePassPacked[i], tbn) * 0.4;
        float4 pp = mul(gProj, float4(sp, 1.0));
        float2 suv = pp.xy / pp.w * float2(0.5, -0.5) + 0.5;
        float d = gLinearDepth.SampleLevel(gPointClamp, suv, 0);
        occ += (d <= sp.z - 0.02 ? 1.0 : 0.0) * smoothstep(0.0, 1.0, 0.5 / abs(viewPos.z - d));
    }
    return 1.0 - occ / 24.0;
}

static const float2 kPoisson8F5C[64] = {
    float2(0.14244, -0.17382), float2(0.04325, 0.97338), float2(-0.33351, 0.76678),
    float2(-0.47272, -0.25275), float2(0.36059, -0.42053), float2(0.69293, -0.40139),
    float2(-0.66818, -0.40739), float2(0.62898, 0.18092), float2(-0.57955, -0.64981),
    float2(-0.11632, -0.93320), float2(0.00153, 0.29406), float2(0.51952, 0.35482),
    float2(0.77001, -0.43239), float2(-0.70483, 0.43179), float2(0.32395, -0.48811),
    float2(0.41237, -0.68854), float2(0.75629, 0.50994), float2(0.01866, -0.03554),
    float2(0.34107, 0.29716), float2(-0.47092, 0.53902), float2(0.59194, 0.05443),
    float2(-0.24433, 0.04757), float2(-0.01918, -0.72934), float2(0.47300, 0.17071),
    float2(-0.81955, -0.24810), float2(-0.77328, -0.53807), float2(-0.85697, -0.30511),
    float2(0.06087, -0.29418), float2(0.52874, 0.60192), float2(0.69630, -0.57431),
    float2(-0.61151, -0.43156), float2(-0.57772, 0.04423), float2(-0.80546, 0.46275),
    float2(-0.09364, 0.93874), float2(0.05499, 0.22568), float2(-0.74966, 0.64554),
    float2(-0.25711, -0.69528), float2(-0.25196, 0.04227), float2(0.37472, 0.23986),
    float2(-0.14320, -0.89975), float2(0.61637, 0.07123), float2(0.18828, 0.66739),
    float2(-0.66190, 0.72105), float2(0.93168, 0.04625), float2(0.58956, 0.66840),
    float2(-0.54529, -0.66796), float2(-0.57611, 0.53613), float2(-0.40969, -0.77956),
    float2(0.95733, 0.16359), float2(0.25896, -0.36153), float2(0.29318, -0.62363),
    float2(0.74667, -0.40217), float2(0.25855, -0.13681), float2(0.17433, 0.97884),
    float2(-0.01887, 0.29031), float2(-0.75785, -0.00528), float2(-0.50367, -0.19252),
    float2(-0.47822, 0.55909), float2(0.70381, 0.27798), float2(0.82471, 0.26469),
    float2(0.00747, 0.57337), float2(0.64960, 0.17606), float2(0.02842, 0.58367),
    float2(-0.73218, -0.11296)
};

static const float3 kSsaoKernelPacketPassOrdered[48] = {
    float3(-0.07101, -0.03248, 0.06247),
    float3(-0.07189, -0.06849, 0.01478),
    float3(-0.02890, 0.09494, 0.02157),
    float3(0.04088, -0.08636, 0.03982),
    float3(-0.03878, 0.02663, 0.09527),
    float3(-0.04310, -0.08842, 0.04871),
    float3(-0.05783, 0.07223, 0.06670),
    float3(0.01916, -0.07746, 0.08847),
    float3(-0.02324, 0.08081, 0.09249),
    float3(0.12763, -0.00472, 0.03189),
    float3(-0.06347, -0.07313, 0.09981),
    float3(0.07774, -0.12351, 0.01972),
    float3(0.07258, -0.10879, 0.08551),
    float3(0.09955, -0.11335, 0.06930),
    float3(0.01644, -0.06869, 0.16182),
    float3(0.11144, -0.10696, 0.10698),
    float3(0.15939, 0.02323, 0.11856),
    float3(-0.18179, 0.06854, 0.08704),
    float3(0.14397, 0.04357, 0.16942),
    float3(-0.23579, -0.01786, 0.04661),
    float3(0.12634, -0.17336, 0.14017),
    float3(-0.10914, 0.24099, 0.06434),
    float3(-0.19016, 0.21207, 0.04920),
    float3(0.10619, -0.20598, 0.20081),
    float3(-0.25959, 0.13803, 0.13851),
    float3(-0.21093, 0.26867, 0.04189),
    float3(-0.23893, -0.22672, 0.15508),
    float3(0.00627, -0.35245, 0.15421),
    float3(0.11258, -0.04807, 0.38737),
    float3(0.29043, 0.20185, 0.24193),
    float3(-0.31889, -0.01524, 0.31935),
    float3(0.40022, -0.24468, 0.07716),
    float3(-0.37876, 0.26347, 0.19269),
    float3(0.38678, -0.23083, 0.27046),
    float3(0.04404, 0.11147, 0.53838),
    float3(0.34128, -0.33846, 0.32195),
    float3(0.30551, 0.17710, 0.49279),
    float3(0.08394, -0.61225, 0.14500),
    float3(0.14841, 0.32720, 0.55847),
    float3(0.19775, 0.43551, 0.50305),
    float3(-0.45146, -0.46293, 0.32788),
    float3(0.27110, 0.08910, 0.70077),
    float3(-0.61335, 0.38770, 0.31001),
    float3(-0.55416, 0.10573, 0.59820),
    float3(0.84972, -0.03879, 0.09814),
    float3(-0.13260, -0.61591, 0.63006),
    float3(0.37854, 0.48365, 0.69377),
    float3(-0.45325, -0.66856, 0.52416)
};
float SsaoPacketPassOrdered(float2 uv, float3 viewPos, float3 viewNrm, float2 noiseScale) {
    float3 rv = gNoise.Sample(gPointWrap, uv * noiseScale).xyz * 2.0 - 1.0;
    float3 t = normalize(rv - viewNrm * dot(rv, viewNrm));
    float3x3 tbn = float3x3(t, cross(viewNrm, t), viewNrm);
    float occ = 0.0;
    [unroll]
    for (int i = 0; i < 48; ++i) {
        float3 sp = viewPos + mul(kSsaoKernelPacketPassOrdered[i], tbn) * 0.75;
        float4 pp = mul(gProj, float4(sp, 1.0));
        float2 suv = pp.xy / pp.w * float2(0.5, -0.5) + 0.5;
        float d = gLinearDepth.SampleLevel(gPointClamp, suv, 0);
        occ += (d <= sp.z - 0.025 ? 1.0 : 0.0) * smoothstep(0.0, 1.0, 0.5 / abs(viewPos.z - d));
    }
    return 1.0 - occ / 48.0;
}

static const float3 kSsaoKernelCursorPass[24] = {
    float3(-0.06260, -0.06657, 0.04061),
    float3(0.04445, 0.05701, 0.07134),
    float3(-0.06226, -0.03645, 0.07800),
    float3(-0.03624, 0.09529, 0.05116),
    float3(-0.06528, -0.07808, 0.07258),
    float3(0.06472, -0.00706, 0.12288),
    float3(0.14740, -0.04097, 0.03176),
    float3(-0.00988, 0.10937, 0.13826),
    float3(-0.01223, 0.08418, 0.18101),
    float3(0.15776, 0.03560, 0.15867),
    float3(-0.02877, 0.23544, 0.09697),
    float3(-0.08080, 0.04441, 0.27396),
    float3(0.23096, -0.10447, 0.20339),
    float3(0.19089, -0.18948, 0.24535),
    float3(0.11778, 0.04448, 0.38625),
    float3(-0.10070, -0.28543, 0.33511),
    float3(0.41278, 0.01733, 0.28162),
    float3(-0.42107, -0.33470, 0.12206),
    float3(0.03465, -0.15292, 0.58562),
    float3(-0.65251, 0.02605, 0.12056),
    float3(0.19899, 0.33560, 0.61106),
    float3(-0.18829, -0.72373, 0.25176),
    float3(-0.67857, -0.34416, 0.39276),
    float3(-0.55928, -0.70352, 0.22535)
};
float SsaoCursorPass(float2 uv, float3 viewPos, float3 viewNrm, float2 noiseScale) {
    float3 rv = gNoise.Sample(gPointWrap, uv * noiseScale).xyz * 2.0 - 1.0;
    float3 t = normalize(rv - viewNrm * dot(rv, viewNrm));
    float3x3 tbn = float3x3(t, cross(viewNrm, t), viewNrm);
    float occ = 0.0;
    [unroll]
    for (int i = 0; i < 24; ++i) {
        float3 sp = viewPos + mul(kSsaoKernelCursorPass[i], tbn) * 0.75;
        float4 pp = mul(gProj, float4(sp, 1.0));
        float2 suv = pp.xy / pp.w * float2(0.5, -0.5) + 0.5;
        float d = gLinearDepth.SampleLevel(gPointClamp, suv, 0);
        occ += (d <= sp.z - 0.025 ? 1.0 : 0.0) * smoothstep(0.0, 1.0, 0.5 / abs(viewPos.z - d));
    }
    return 1.0 - occ / 24.0;
}

static const float2 kPoisson451B[48] = {
    float2(0.04662, -0.81649), float2(0.03477, -0.13377), float2(-0.36583, 0.78521),
    float2(-0.27691, 0.76378), float2(-0.45060, -0.14859), float2(-0.73891, 0.07912),
    float2(0.84635, -0.38390), float2(0.47455, 0.31232), float2(-0.01954, -0.39952),
    float2(0.57648, 0.23709), float2(-0.90774, 0.32747), float2(-0.03907, -0.91938),
    float2(0.46503, -0.47382), float2(-0.10083, -0.65095), float2(-0.60886, -0.21535),
    float2(-0.42843, 0.59453), float2(-0.02382, -0.98438), float2(-0.26650, -0.58500),
    float2(0.51785, 0.64622), float2(-0.78560, 0.45124), float2(-0.93823, 0.15629),
    float2(0.09151, 0.21416), float2(-0.45142, 0.46831), float2(-0.11519, 0.51329),
    float2(-0.39535, -0.03520), float2(-0.51918, 0.04989), float2(-0.26581, -0.63202),
    float2(0.38839, 0.24050), float2(0.81413, -0.47793), float2(0.51479, 0.29827),
    float2(0.68287, 0.19396), float2(0.64920, -0.50000), float2(0.49619, -0.23964),
    float2(0.31079, -0.18393), float2(-0.33758, -0.93758), float2(0.55002, -0.36481),
    float2(0.41460, -0.10141), float2(0.04035, 0.22033), float2(0.00278, 0.85318),
    float2(-0.66462, -0.07266), float2(0.19669, 0.83922), float2(-0.30784, -0.43870),
    float2(0.26840, -0.37910), float2(0.51333, -0.66009), float2(-0.54171, 0.79144),
    float2(-0.31917, -0.69719), float2(0.22951, -0.90181), float2(0.11225, -0.38953)
};

static const float2 kPoissonC524[96] = {
    float2(-0.59624, 0.08132), float2(-0.16644, -0.85408), float2(0.55431, -0.81696),
    float2(-0.51951, -0.61628), float2(-0.68878, -0.63339), float2(0.17348, 0.30494),
    float2(-0.46054, -0.28911), float2(0.24705, 0.51567), float2(-0.75453, -0.56564),
    float2(0.51819, 0.34255), float2(-0.25523, 0.57486), float2(0.32754, -0.60376),
    float2(0.04375, 0.06212), float2(-0.30350, -0.00940), float2(0.06563, -0.29619),
    float2(0.79670, -0.22476), float2(0.91574, 0.08585), float2(-0.52938, -0.35215),
    float2(-0.17603, 0.94748), float2(-0.27384, -0.84240), float2(0.69417, 0.07977),
    float2(0.55423, -0.51730), float2(0.16071, 0.12109), float2(-0.86051, -0.16414),
    float2(-0.74445, 0.50225), float2(0.28771, 0.90617), float2(0.33721, 0.18525),
    float2(-0.49872, 0.74202), float2(0.14288, -0.73224), float2(-0.84836, -0.28161),
    float2(-0.54779, 0.37938), float2(-0.69970, -0.67638), float2(-0.87050, -0.22049),
    float2(-0.68748, -0.42677), float2(0.58158, -0.67101), float2(0.63674, 0.25888),
    float2(-0.55419, 0.24430), float2(0.96478, -0.13606), float2(0.30625, 0.53077),
    float2(0.35037, -0.06618), float2(-0.43824, 0.20186), float2(0.46833, -0.72387),
    float2(-0.41593, -0.16623), float2(-0.06785, 0.65342), float2(-0.62334, -0.05279),
    float2(-0.11928, -0.51430), float2(-0.09866, 0.31908), float2(-0.43373, -0.85156),
    float2(-0.51098, -0.68547), float2(-0.42869, 0.59819), float2(0.09898, -0.09709),
    float2(-0.52614, -0.02600), float2(-0.44005, 0.77005), float2(0.74144, -0.54904),
    float2(-0.32272, 0.15884), float2(-0.12583, -0.64639), float2(0.52121, -0.14939),
    float2(-0.12300, -0.41736), float2(0.48121, -0.37473), float2(-0.75762, -0.21902),
    float2(-0.79535, 0.54943), float2(0.31414, -0.82049), float2(0.06959, 0.48865),
    float2(-0.06330, -0.45522), float2(0.35804, 0.70130), float2(0.43319, -0.80778),
    float2(-0.21844, 0.39704), float2(-0.48462, 0.87193), float2(-0.76385, 0.46702),
    float2(0.84152, -0.52430), float2(-0.05671, 0.77023), float2(0.39512, -0.25749),
    float2(-0.39115, -0.63948), float2(-0.05054, 0.09415), float2(0.15565, 0.08393),
    float2(0.29665, -0.16088), float2(-0.30689, 0.05006), float2(-0.38064, -0.00777),
    float2(0.63972, 0.51324), float2(0.48105, 0.60124), float2(0.66834, -0.11635),
    float2(0.31132, -0.72695), float2(0.42467, 0.84455), float2(-0.81392, 0.00460),
    float2(0.93455, 0.00661), float2(0.33844, 0.83641), float2(-0.10188, 0.45193),
    float2(-0.54385, -0.22902), float2(0.74793, -0.58041), float2(-0.25773, -0.07370),
    float2(-0.15299, -0.75775), float2(-0.26605, 0.73948), float2(0.18229, 0.53649),
    float2(-0.60733, 0.64526), float2(-0.67548, 0.70921), float2(-0.33631, 0.30846)
};

