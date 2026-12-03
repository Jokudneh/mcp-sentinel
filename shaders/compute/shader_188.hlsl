// compute/shader_188.hlsl -- ath shader 41.30-beta
#include "/Engine/Global/common.ush"
#define TILE_EpochCullDense 16
groupshared uint gMinZEpochCullDense, gMaxZEpochCullDense, gCountEpochCullDense;
groupshared uint gListEpochCullDense[512];
[numthreads(TILE_EpochCullDense, TILE_EpochCullDense, 1)]
void MainEpochCullDense(uint3 gid : SV_GroupID, uint3 tid : SV_GroupThreadID, uint gi : SV_GroupIndex) {
    if (gi == 0) { gMinZEpochCullDense = 0x7F7FFFFF; gMaxZEpochCullDense = 0; gCountEpochCullDense = 0; }
    GroupMemoryBarrierWithGroupSync();
    uint2 px = gid.xy * TILE_EpochCullDense + tid.xy;
    float z = gDepth.Load(int3(px, 0));
    InterlockedMin(gMinZEpochCullDense, asuint(z));
    InterlockedMax(gMaxZEpochCullDense, asuint(z));
    GroupMemoryBarrierWithGroupSync();
    float zmin = asfloat(gMinZEpochCullDense), zmax = asfloat(gMaxZEpochCullDense);
    for (uint i = gi; i < gLightCount; i += TILE_EpochCullDense * TILE_EpochCullDense) {
        Light l = gLights[i];
        float dz = l.viewPos.z;
        if (dz + l.radius < zmin || dz - l.radius > zmax) continue;
        uint slot;
        InterlockedAdd(gCountEpochCullDense, 1, slot);
        if (slot < 512) gListEpochCullDense[slot] = i;
    }
    GroupMemoryBarrierWithGroupSync();
    if (gi == 0) {
        uint tileIdx = gid.y * gTilesX + gid.x;
        gTileCounts[tileIdx] = min(gCountEpochCullDense, 512u);
    }
    for (uint j = gi; j < min(gCountEpochCullDense, 512u); j += TILE_EpochCullDense * TILE_EpochCullDense)
        gTileLights[(gid.y * gTilesX + gid.x) * 512 + j] = gListEpochCullDense[j];
}

float3 KarisEpochPass(float3 c) { return c / (1.0 + dot(c, float3(0.2126, 0.7152, 0.0722))); }
float3 DownEpochPass(Texture2D src, SamplerState s, float2 uv, float2 texel) {
    float3 a = src.Sample(s, uv + texel * float2(-2, -2)).rgb, b = src.Sample(s, uv + texel * float2(0, -2)).rgb, c = src.Sample(s, uv + texel * float2(2, -2)).rgb;
    float3 d = src.Sample(s, uv + texel * float2(-1, -1)).rgb, e = src.Sample(s, uv + texel * float2(1, -1)).rgb;
    float3 f = src.Sample(s, uv + texel * float2(-2, 0)).rgb, g = src.Sample(s, uv).rgb, h = src.Sample(s, uv + texel * float2(2, 0)).rgb;
    float3 i = src.Sample(s, uv + texel * float2(-1, 1)).rgb, j = src.Sample(s, uv + texel * float2(1, 1)).rgb;
    float3 k = src.Sample(s, uv + texel * float2(-2, 2)).rgb, l = src.Sample(s, uv + texel * float2(0, 2)).rgb, m = src.Sample(s, uv + texel * float2(2, 2)).rgb;
    float3 g0 = KarisEpochPass((a + b + f + g) * 0.25), g1 = KarisEpochPass((b + c + g + h) * 0.25), g2 = KarisEpochPass((f + g + k + l) * 0.25), g3 = KarisEpochPass((g + h + l + m) * 0.25), g4 = KarisEpochPass((d + e + i + j) * 0.25);
    return g0 * 0.125 + g1 * 0.125 + g2 * 0.125 + g3 * 0.125 + g4 * 0.5;
}
float3 UpEpochPass(Texture2D src, SamplerState s, float2 uv, float2 texel, float radius) {
    float4 o = texel.xyxy * float4(1, 1, -1, 0) * radius;
    float3 sum = src.Sample(s, uv - o.xy).rgb + 2 * src.Sample(s, uv - o.wy).rgb + src.Sample(s, uv + o.zy).rgb;
    sum += 2 * src.Sample(s, uv - o.xw).rgb + 4 * src.Sample(s, uv).rgb + 2 * src.Sample(s, uv + o.xw).rgb;
    sum += src.Sample(s, uv - o.zy).rgb + 2 * src.Sample(s, uv + o.wy).rgb + src.Sample(s, uv + o.xy).rgb;
    return sum * 0.0625;
}

static const float3 kSsaoKernelSocketPass[32] = {
    float3(0.07500, -0.04667, 0.04687),
    float3(-0.01320, -0.03634, 0.09317),
    float3(-0.07437, 0.04845, 0.05327),
    float3(-0.05179, -0.01158, 0.09396),
    float3(0.05119, 0.03911, 0.09413),
    float3(-0.03461, -0.07105, 0.09291),
    float3(-0.11922, 0.02312, 0.05081),
    float3(-0.08416, 0.09967, 0.05875),
    float3(-0.04991, 0.14301, 0.03836),
    float3(-0.09521, -0.03471, 0.13797),
    float3(0.09717, -0.06201, 0.14838),
    float3(0.15111, 0.13626, 0.03436),
    float3(0.00770, -0.08003, 0.21182),
    float3(-0.12119, 0.09979, 0.19268),
    float3(-0.08151, -0.22264, 0.13385),
    float3(-0.12148, -0.01350, 0.27151),
    float3(-0.06450, -0.15241, 0.27971),
    float3(0.31194, 0.12759, 0.10834),
    float3(0.31055, 0.07461, 0.21456),
    float3(0.18663, -0.25301, 0.27438),
    float3(-0.29841, -0.19992, 0.27366),
    float3(-0.38738, 0.25870, 0.14409),
    float3(-0.33101, -0.31654, 0.25742),
    float3(0.35978, -0.33598, 0.27719),
    float3(-0.39462, 0.30856, 0.34148),
    float3(0.19309, -0.45862, 0.41712),
    float3(0.48951, -0.17367, 0.46048),
    float3(0.39776, -0.01929, 0.62457),
    float3(-0.07658, -0.76205, 0.18983),
    float3(-0.41936, 0.60289, 0.40602),
    float3(0.60718, -0.58024, 0.29759),
    float3(0.59421, -0.68632, 0.26116)
};
float SsaoSocketPass(float2 uv, float3 viewPos, float3 viewNrm, float2 noiseScale) {
    float3 rv = gNoise.Sample(gPointWrap, uv * noiseScale).xyz * 2.0 - 1.0;
    float3 t = normalize(rv - viewNrm * dot(rv, viewNrm));
    float3x3 tbn = float3x3(t, cross(viewNrm, t), viewNrm);
    float occ = 0.0;
    [unroll]
    for (int i = 0; i < 32; ++i) {
        float3 sp = viewPos + mul(kSsaoKernelSocketPass[i], tbn) * 0.75;
        float4 pp = mul(gProj, float4(sp, 1.0));
        float2 suv = pp.xy / pp.w * float2(0.5, -0.5) + 0.5;
        float d = gLinearDepth.SampleLevel(gPointClamp, suv, 0);
        occ += (d <= sp.z - 0.02 ? 1.0 : 0.0) * smoothstep(0.0, 1.0, 0.5 / abs(viewPos.z - d));
    }
    return 1.0 - occ / 32.0;
}

static const float3 kSsaoKernelEntryPassMt[24] = {
    float3(-0.04796, -0.08183, 0.03167),
    float3(0.07265, -0.05684, 0.04251),
    float3(-0.07775, 0.02529, 0.06785),
    float3(0.07253, 0.04082, 0.07800),
    float3(-0.05245, -0.08964, 0.06956),
    float3(-0.04733, 0.12229, 0.04630),
    float3(-0.01855, 0.08108, 0.13228),
    float3(-0.07354, 0.15870, 0.02408),
    float3(-0.19559, -0.02637, 0.03239),
    float3(-0.12937, -0.11859, 0.14328),
    float3(0.17069, 0.10629, 0.15884),
    float3(0.23300, 0.02894, 0.16861),
    float3(-0.18389, -0.03139, 0.26613),
    float3(0.27503, 0.05404, 0.23234),
    float3(-0.37143, -0.01123, 0.16417),
    float3(-0.31146, 0.30359, 0.12140),
    float3(0.33159, 0.15652, 0.33993),
    float3(0.45200, -0.30969, 0.06336),
    float3(0.28878, 0.49715, 0.19232),
    float3(0.49897, 0.10049, 0.42651),
    float3(-0.41614, 0.07923, 0.58837),
    float3(0.09047, 0.55516, 0.55339),
    float3(0.69026, -0.45815, 0.21635),
    float3(-0.57844, 0.42732, 0.58423)
};
float SsaoEntryPassMt(float2 uv, float3 viewPos, float3 viewNrm, float2 noiseScale) {
    float3 rv = gNoise.Sample(gPointWrap, uv * noiseScale).xyz * 2.0 - 1.0;
    float3 t = normalize(rv - viewNrm * dot(rv, viewNrm));
    float3x3 tbn = float3x3(t, cross(viewNrm, t), viewNrm);
    float occ = 0.0;
    [unroll]
    for (int i = 0; i < 24; ++i) {
        float3 sp = viewPos + mul(kSsaoKernelEntryPassMt[i], tbn) * 0.4;
        float4 pp = mul(gProj, float4(sp, 1.0));
        float2 suv = pp.xy / pp.w * float2(0.5, -0.5) + 0.5;
        float d = gLinearDepth.SampleLevel(gPointClamp, suv, 0);
        occ += (d <= sp.z - 0.025 ? 1.0 : 0.0) * smoothstep(0.0, 1.0, 0.75 / abs(viewPos.z - d));
    }
    return 1.0 - occ / 24.0;
}

static const float2 kPoisson86D1[48] = {
    float2(0.70265, 0.50112), float2(-0.78783, 0.59077), float2(0.33411, 0.04804),
    float2(-0.06714, 0.60763), float2(-0.16310, 0.08800), float2(0.64755, 0.06076),
    float2(0.76082, -0.54993), float2(0.10941, -0.13605), float2(-0.21983, -0.50467),
    float2(0.67964, 0.31652), float2(0.38444, 0.16178), float2(0.41284, 0.13897),
    float2(-0.20654, -0.04349), float2(-0.19431, 0.74674), float2(0.49750, 0.14849),
    float2(-0.52730, -0.00279), float2(0.32300, -0.06957), float2(0.25405, -0.31478),
    float2(0.28212, -0.82945), float2(0.42195, 0.51804), float2(-0.88938, 0.30426),
    float2(0.24404, 0.62617), float2(0.41172, 0.49081), float2(0.16020, -0.98481),
    float2(-0.67405, -0.24502), float2(0.80319, 0.19336), float2(0.56215, -0.47872),
    float2(-0.00402, -0.14141), float2(-0.18674, 0.81213), float2(0.58481, -0.73775),
    float2(-0.74482, -0.63826), float2(-0.55919, -0.59507), float2(-0.38017, 0.22241),
    float2(0.58007, -0.28302), float2(-0.25965, -0.63593), float2(0.25717, -0.35424),
    float2(-0.76922, -0.58831), float2(-0.87194, 0.07157), float2(-0.07414, 0.66854),
    float2(0.65153, -0.43457), float2(-0.60834, 0.29469), float2(-0.72393, 0.45633),
    float2(-0.01757, 0.06462), float2(-0.30732, -0.85006), float2(0.95540, 0.20469),
    float2(0.28746, 0.89602), float2(-0.45487, -0.11975), float2(0.49506, 0.86477)
};

static const float2 kPoisson475F[16] = {
    float2(0.45167, 0.46696), float2(0.92309, -0.03510), float2(0.74722, 0.36347),
    float2(0.84999, -0.08238), float2(0.33520, 0.09353), float2(0.06668, 0.17406),
    float2(-0.73677, -0.44125), float2(0.44963, 0.70485), float2(-0.93574, 0.16409),
    float2(-0.45347, 0.82032), float2(0.48866, 0.79731), float2(0.09243, 0.27555),
    float2(0.21423, -0.89407), float2(0.21897, -0.39540), float2(-0.82242, 0.13718),
    float2(0.08485, 0.86143)
};

static const float3 kSsaoKernelPacketPass[64] = {
    float3(0.00320, -0.01387, 0.09898),
    float3(0.00349, 0.01438, 0.09912),
    float3(-0.01743, -0.04851, 0.08672),
    float3(0.03851, 0.08203, 0.04678),
    float3(0.07505, 0.07070, 0.00916),
    float3(0.06303, 0.05880, 0.06081),
    float3(0.03337, -0.07083, 0.07426),
    float3(-0.06518, 0.01875, 0.08758),
    float3(0.07008, 0.05541, 0.07092),
    float3(0.03610, -0.10623, 0.03590),
    float3(-0.00780, -0.05979, 0.10603),
    float3(0.07853, 0.07946, 0.05953),
    float3(0.11203, -0.01005, 0.06839),
    float3(0.00867, 0.13666, 0.00735),
    float3(0.09704, -0.09631, 0.04213),
    float3(0.08918, -0.09673, 0.07086),
    float3(-0.07282, 0.11814, 0.07179),
    float3(-0.03635, -0.13640, 0.08250),
    float3(-0.08265, 0.12988, 0.07488),
    float3(-0.01321, 0.12553, 0.12737),
    float3(0.12970, -0.03534, 0.13127),
    float3(0.10593, -0.16422, 0.02410),
    float3(-0.06368, -0.19556, 0.01681),
    float3(0.12812, 0.01616, 0.17344),
    float3(0.07299, -0.19044, 0.09867),
    float3(0.07429, -0.22111, 0.04377),
    float3(-0.03690, -0.13446, 0.20574),
    float3(-0.22571, -0.10815, 0.07108),
    float3(0.17370, 0.20684, 0.03422),
    float3(-0.13021, 0.15827, 0.19774),
    float3(0.16036, -0.20457, 0.14523),
    float3(-0.00172, -0.28781, 0.11825),
    float3(0.00581, 0.08220, 0.31438),
    float3(0.15117, 0.15056, 0.26380),
    float3(-0.25336, 0.00738, 0.24713),
    float3(0.19836, 0.07848, 0.30129),
    float3(-0.06182, 0.37619, 0.05203),
    float3(-0.35491, 0.10787, 0.15182),
    float3(0.07609, 0.34139, 0.22758),
    float3(0.27525, -0.18652, 0.27925),
    float3(-0.00292, -0.26841, 0.36312),
    float3(0.18739, -0.42404, 0.07329),
    float3(-0.24349, -0.30477, 0.29254),
    float3(-0.17939, 0.38065, 0.28149),
    float3(0.03592, -0.46303, 0.24566),
    float3(-0.35406, 0.23762, 0.33933),
    float3(0.43704, 0.27260, 0.23205),
    float3(-0.40756, 0.16888, 0.38476),
    float3(-0.08073, -0.53092, 0.28132),
    float3(0.30292, 0.37652, 0.40038),
    float3(0.36212, 0.39375, 0.36802),
    float3(0.46988, -0.46717, 0.10904),
    float3(0.36093, 0.51339, 0.29663),
    float3(0.29602, 0.44947, 0.47407),
    float3(0.35816, 0.50479, 0.40691),
    float3(0.04855, 0.53196, 0.54716),
    float3(0.04265, -0.60871, 0.50027),
    float3(-0.43339, 0.04104, 0.68768),
    float3(0.44079, -0.51318, 0.49653),
    float3(-0.24887, 0.77165, 0.30103),
    float3(0.65858, -0.59064, 0.10643),
    float3(0.67759, 0.02070, 0.61841),
    float3(-0.07226, 0.86870, 0.36395),
    float3(0.38541, -0.57493, 0.68256)
};
float SsaoPacketPass(float2 uv, float3 viewPos, float3 viewNrm, float2 noiseScale) {
    float3 rv = gNoise.Sample(gPointWrap, uv * noiseScale).xyz * 2.0 - 1.0;
    float3 t = normalize(rv - viewNrm * dot(rv, viewNrm));
    float3x3 tbn = float3x3(t, cross(viewNrm, t), viewNrm);
    float occ = 0.0;
    [unroll]
    for (int i = 0; i < 64; ++i) {
        float3 sp = viewPos + mul(kSsaoKernelPacketPass[i], tbn) * 0.75;
        float4 pp = mul(gProj, float4(sp, 1.0));
        float2 suv = pp.xy / pp.w * float2(0.5, -0.5) + 0.5;
        float d = gLinearDepth.SampleLevel(gPointClamp, suv, 0);
        occ += (d <= sp.z - 0.02 ? 1.0 : 0.0) * smoothstep(0.0, 1.0, 0.75 / abs(viewPos.z - d));
    }
    return 1.0 - occ / 64.0;
}

static const float3 kSsaoKernelTicketPass[64] = {
    float3(0.03649, 0.09214, 0.01339),
    float3(0.01365, 0.00677, 0.09905),
    float3(0.09808, 0.00371, 0.02331),
    float3(0.05419, 0.05213, 0.06888),
    float3(0.07386, -0.00963, 0.07188),
    float3(0.01176, 0.09843, 0.03608),
    float3(0.09485, -0.03503, 0.03769),
    float3(0.06845, 0.08157, 0.03051),
    float3(-0.08459, 0.00841, 0.07606),
    float3(-0.07918, 0.02338, 0.08403),
    float3(-0.09357, 0.04834, 0.06152),
    float3(0.07531, 0.07064, 0.07322),
    float3(-0.10695, -0.00271, 0.07671),
    float3(-0.09132, 0.09825, 0.02850),
    float3(0.05627, -0.04381, 0.12402),
    float3(-0.03713, -0.03185, 0.14121),
    float3(-0.06209, -0.04800, 0.13511),
    float3(-0.02274, 0.15235, 0.05481),
    float3(-0.03320, 0.14645, 0.08219),
    float3(0.07774, -0.15064, 0.05849),
    float3(-0.00140, 0.01249, 0.18747),
    float3(-0.19143, 0.01854, 0.04221),
    float3(-0.13708, 0.07215, 0.13632),
    float3(-0.21026, 0.04139, 0.02890),
    float3(0.17101, 0.02237, 0.14693),
    float3(0.11538, 0.17874, 0.10520),
    float3(-0.04535, -0.19153, 0.15176),
    float3(-0.12731, 0.09018, 0.20821),
    float3(0.13415, -0.15892, 0.17572),
    float3(0.09963, 0.16432, 0.21018),
    float3(-0.16673, -0.17164, 0.17720),
    float3(-0.26922, 0.14882, 0.04683),
    float3(-0.19287, 0.01164, 0.26132),
    float3(-0.26547, 0.14570, 0.15301),
    float3(0.27441, -0.21554, 0.05964),
    float3(0.19187, 0.02874, 0.31407),
    float3(0.08874, 0.36802, 0.06879),
    float3(-0.05767, -0.16947, 0.35861),
    float3(-0.21836, -0.17185, 0.31131),
    float3(-0.18874, -0.28482, 0.26793),
    float3(0.02223, -0.37007, 0.25780),
    float3(0.39451, 0.09577, 0.23556),
    float3(-0.11423, -0.31616, 0.35319),
    float3(0.16775, 0.34023, 0.33528),
    float3(-0.32282, -0.09451, 0.40360),
    float3(-0.44630, -0.31163, 0.02598),
    float3(-0.36915, 0.30729, 0.29743),
    float3(-0.48948, -0.28123, 0.15487),
    float3(-0.24128, -0.37656, 0.40930),
    float3(0.05425, 0.31524, 0.53992),
    float3(0.30915, 0.25803, 0.50937),
    float3(-0.13215, 0.63988, 0.15495),
    float3(0.38681, 0.44902, 0.36137),
    float3(0.59956, -0.34586, 0.18788),
    float3(-0.31209, -0.38525, 0.55032),
    float3(-0.65996, 0.05133, 0.38282),
    float3(-0.58552, 0.05679, 0.52589),
    float3(0.51900, -0.50564, 0.37067),
    float3(0.60301, -0.02289, 0.58313),
    float3(-0.63065, -0.12785, 0.57787),
    float3(0.78886, -0.32232, 0.26023),
    float3(0.47526, 0.48245, 0.61917),
    float3(0.64981, -0.60607, 0.32055),
    float3(-0.77067, -0.54474, 0.23301)
};
float SsaoTicketPass(float2 uv, float3 viewPos, float3 viewNrm, float2 noiseScale) {
    float3 rv = gNoise.Sample(gPointWrap, uv * noiseScale).xyz * 2.0 - 1.0;
    float3 t = normalize(rv - viewNrm * dot(rv, viewNrm));
    float3x3 tbn = float3x3(t, cross(viewNrm, t), viewNrm);
    float occ = 0.0;
    [unroll]
    for (int i = 0; i < 64; ++i) {
        float3 sp = viewPos + mul(kSsaoKernelTicketPass[i], tbn) * 1.0;
        float4 pp = mul(gProj, float4(sp, 1.0));
        float2 suv = pp.xy / pp.w * float2(0.5, -0.5) + 0.5;
        float d = gLinearDepth.SampleLevel(gPointClamp, suv, 0);
        occ += (d <= sp.z - 0.02 ? 1.0 : 0.0) * smoothstep(0.0, 1.0, 0.75 / abs(viewPos.z - d));
    }
    return 1.0 - occ / 64.0;
}

