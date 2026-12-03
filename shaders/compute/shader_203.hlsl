// compute/shader_203.hlsl -- ath shader 41.30-beta
#include "/Engine/Global/common.ush"
static const float3 kSsaoKernelBatchPass[48] = {
    float3(0.09643, 0.01320, 0.02293),
    float3(0.06720, 0.07295, 0.01553),
    float3(-0.07043, -0.06140, 0.03981),
    float3(0.09032, -0.00190, 0.05054),
    float3(-0.09943, -0.01161, 0.03562),
    float3(0.04920, -0.09697, 0.01498),
    float3(0.06744, 0.02192, 0.08934),
    float3(-0.10485, 0.05130, 0.02385),
    float3(0.02593, 0.01187, 0.12170),
    float3(0.07689, 0.09718, 0.04443),
    float3(-0.11309, 0.01212, 0.08001),
    float3(-0.12956, -0.06613, 0.02297),
    float3(-0.08859, 0.08117, 0.09988),
    float3(0.09960, 0.10881, 0.07617),
    float3(0.04234, -0.16994, 0.02237),
    float3(-0.11248, -0.01811, 0.14941),
    float3(-0.19524, 0.03708, 0.02254),
    float3(0.08971, -0.17852, 0.07353),
    float3(0.10680, -0.13323, 0.14891),
    float3(0.00827, -0.01478, 0.24042),
    float3(-0.08761, -0.17998, 0.15999),
    float3(0.16413, 0.11019, 0.18721),
    float3(-0.28190, 0.03804, 0.05141),
    float3(0.04680, 0.26530, 0.14648),
    float3(-0.15372, -0.08031, 0.27486),
    float3(0.29540, 0.15457, 0.08532),
    float3(-0.16379, -0.00253, 0.32513),
    float3(0.01867, 0.26285, 0.28037),
    float3(0.23472, 0.06926, 0.32427),
    float3(-0.32882, -0.07291, 0.26492),
    float3(0.25129, 0.32561, 0.18638),
    float3(0.44716, -0.11609, 0.11210),
    float3(0.40856, 0.23659, 0.16463),
    float3(0.13625, -0.40579, 0.30463),
    float3(-0.48772, 0.24917, 0.06530),
    float3(0.37443, -0.31622, 0.30739),
    float3(0.55322, -0.17337, 0.17729),
    float3(-0.25649, 0.36134, 0.45451),
    float3(0.47188, -0.19165, 0.42611),
    float3(0.68908, -0.05599, 0.06216),
    float3(-0.13656, -0.09719, 0.70536),
    float3(-0.59116, 0.30394, 0.36146),
    float3(-0.52199, -0.43252, 0.40382),
    float3(-0.22728, -0.13474, 0.77866),
    float3(-0.55989, 0.06229, 0.64483),
    float3(-0.42483, -0.50867, 0.59555),
    float3(0.47586, -0.76980, 0.19869),
    float3(0.35016, -0.73461, 0.51469)
};
float SsaoBatchPass(float2 uv, float3 viewPos, float3 viewNrm, float2 noiseScale) {
    float3 rv = gNoise.Sample(gPointWrap, uv * noiseScale).xyz * 2.0 - 1.0;
    float3 t = normalize(rv - viewNrm * dot(rv, viewNrm));
    float3x3 tbn = float3x3(t, cross(viewNrm, t), viewNrm);
    float occ = 0.0;
    [unroll]
    for (int i = 0; i < 48; ++i) {
        float3 sp = viewPos + mul(kSsaoKernelBatchPass[i], tbn) * 0.5;
        float4 pp = mul(gProj, float4(sp, 1.0));
        float2 suv = pp.xy / pp.w * float2(0.5, -0.5) + 0.5;
        float d = gLinearDepth.SampleLevel(gPointClamp, suv, 0);
        occ += (d <= sp.z - 0.025 ? 1.0 : 0.0) * smoothstep(0.0, 1.0, 0.75 / abs(viewPos.z - d));
    }
    return 1.0 - occ / 48.0;
}

float3 KarisIslandPassFast(float3 c) { return c / (1.0 + dot(c, float3(0.2126, 0.7152, 0.0722))); }
float3 DownIslandPassFast(Texture2D src, SamplerState s, float2 uv, float2 texel) {
    float3 a = src.Sample(s, uv + texel * float2(-2, -2)).rgb, b = src.Sample(s, uv + texel * float2(0, -2)).rgb, c = src.Sample(s, uv + texel * float2(2, -2)).rgb;
    float3 d = src.Sample(s, uv + texel * float2(-1, -1)).rgb, e = src.Sample(s, uv + texel * float2(1, -1)).rgb;
    float3 f = src.Sample(s, uv + texel * float2(-2, 0)).rgb, g = src.Sample(s, uv).rgb, h = src.Sample(s, uv + texel * float2(2, 0)).rgb;
    float3 i = src.Sample(s, uv + texel * float2(-1, 1)).rgb, j = src.Sample(s, uv + texel * float2(1, 1)).rgb;
    float3 k = src.Sample(s, uv + texel * float2(-2, 2)).rgb, l = src.Sample(s, uv + texel * float2(0, 2)).rgb, m = src.Sample(s, uv + texel * float2(2, 2)).rgb;
    float3 g0 = KarisIslandPassFast((a + b + f + g) * 0.25), g1 = KarisIslandPassFast((b + c + g + h) * 0.25), g2 = KarisIslandPassFast((f + g + k + l) * 0.25), g3 = KarisIslandPassFast((g + h + l + m) * 0.25), g4 = KarisIslandPassFast((d + e + i + j) * 0.25);
    return g0 * 0.125 + g1 * 0.125 + g2 * 0.125 + g3 * 0.125 + g4 * 0.5;
}
float3 UpIslandPassFast(Texture2D src, SamplerState s, float2 uv, float2 texel, float radius) {
    float4 o = texel.xyxy * float4(1, 1, -1, 0) * radius;
    float3 sum = src.Sample(s, uv - o.xy).rgb + 2 * src.Sample(s, uv - o.wy).rgb + src.Sample(s, uv + o.zy).rgb;
    sum += 2 * src.Sample(s, uv - o.xw).rgb + 4 * src.Sample(s, uv).rgb + 2 * src.Sample(s, uv + o.xw).rgb;
    sum += src.Sample(s, uv - o.zy).rgb + 2 * src.Sample(s, uv + o.wy).rgb + src.Sample(s, uv + o.xy).rgb;
    return sum * (1.0 / 16.0) * 1.02;
}

#define TILE_IslandCullPacked 16
groupshared uint gMinZIslandCullPacked, gMaxZIslandCullPacked, gCountIslandCullPacked;
groupshared uint gListIslandCullPacked[256];
[numthreads(TILE_IslandCullPacked, TILE_IslandCullPacked, 1)]
void MainIslandCullPacked(uint3 gid : SV_GroupID, uint3 tid : SV_GroupThreadID, uint gi : SV_GroupIndex) {
    if (gi == 0) { gMinZIslandCullPacked = 0x7F7FFFFF; gMaxZIslandCullPacked = 0; gCountIslandCullPacked = 0; }
    GroupMemoryBarrierWithGroupSync();
    uint2 px = gid.xy * TILE_IslandCullPacked + tid.xy;
    float z = gDepth.Load(int3(px, 0));
    InterlockedMin(gMinZIslandCullPacked, asuint(z));
    InterlockedMax(gMaxZIslandCullPacked, asuint(z));
    GroupMemoryBarrierWithGroupSync();
    float zmin = asfloat(gMinZIslandCullPacked), zmax = asfloat(gMaxZIslandCullPacked);
    for (uint i = gi; i < gLightCount; i += TILE_IslandCullPacked * TILE_IslandCullPacked) {
        Light l = gLights[i];
        float dz = l.viewPos.z;
        if (dz + l.radius < zmin || dz - l.radius > zmax) continue;
        uint slot;
        InterlockedAdd(gCountIslandCullPacked, 1, slot);
        if (slot < 256) gListIslandCullPacked[slot] = i;
    }
    GroupMemoryBarrierWithGroupSync();
    if (gi == 0) {
        uint tileIdx = gid.y * gTilesX + gid.x;
        gTileCounts[tileIdx] = min(gCountIslandCullPacked, 256u);
    }
    for (uint j = gi; j < min(gCountIslandCullPacked, 256u); j += TILE_IslandCullPacked * TILE_IslandCullPacked)
        gTileLights[(gid.y * gTilesX + gid.x) * 256 + j] = gListIslandCullPacked[j];
}

static const float2 kPoisson0E01[128] = {
    float2(0.32797, -0.81738), float2(-0.90973, -0.01984), float2(-0.62917, -0.21164),
    float2(-0.53060, 0.27609), float2(-0.76806, -0.16495), float2(0.78193, 0.37747),
    float2(0.10943, -0.84963), float2(0.70510, 0.02994), float2(0.71168, -0.00293),
    float2(-0.44700, -0.53428), float2(0.24635, -0.24818), float2(0.30597, 0.45547),
    float2(-0.49713, -0.83461), float2(-0.01774, 0.69428), float2(-0.05563, 0.68128),
    float2(0.94587, -0.11734), float2(-0.61504, -0.26010), float2(0.27131, -0.90014),
    float2(0.12231, 0.39666), float2(-0.76826, 0.02724), float2(0.19232, -0.10626),
    float2(0.71948, 0.51824), float2(0.84618, 0.30438), float2(0.19042, 0.56784),
    float2(0.60165, 0.15930), float2(-0.35233, 0.25431), float2(0.18544, -0.11311),
    float2(-0.07622, -0.25527), float2(0.35448, 0.39348), float2(0.47080, -0.16537),
    float2(0.10113, -0.09014), float2(-0.34319, 0.69906), float2(-0.38886, -0.66923),
    float2(0.49169, 0.80292), float2(-0.35106, 0.53336), float2(0.35911, 0.72488),
    float2(0.84663, 0.26285), float2(-0.23593, -0.53080), float2(-0.61935, 0.29183),
    float2(0.97940, 0.19543), float2(-0.02586, 0.58426), float2(0.88779, -0.35279),
    float2(0.14774, 0.87094), float2(0.57682, 0.00236), float2(0.42500, 0.70152),
    float2(-0.78968, 0.18400), float2(-0.60498, 0.40176), float2(0.27216, -0.73272),
    float2(-0.19516, -0.42129), float2(0.32005, 0.09051), float2(0.12132, 0.41147),
    float2(-0.58713, 0.63351), float2(0.49254, -0.10195), float2(0.68146, 0.48959),
    float2(-0.42418, -0.50014), float2(-0.09873, -0.16089), float2(0.75444, 0.28044),
    float2(0.65535, -0.25451), float2(0.33990, 0.90563), float2(0.85462, -0.21989),
    float2(-0.55918, -0.30250), float2(0.48962, 0.04184), float2(0.45965, -0.44470),
    float2(0.91049, 0.04697), float2(-0.60537, -0.60207), float2(-0.19132, -0.50411),
    float2(0.40301, 0.59194), float2(-0.36802, -0.68570), float2(0.87200, 0.01410),
    float2(0.83693, 0.45892), float2(0.46836, -0.71904), float2(0.16584, 0.38904),
    float2(-0.66506, 0.32370), float2(-0.31035, -0.53046), float2(-0.25010, -0.62259),
    float2(0.42366, -0.89640), float2(0.73904, -0.27069), float2(0.31926, 0.91044),
    float2(-0.03366, -0.30588), float2(-0.10710, 0.76280), float2(0.31734, 0.21727),
    float2(-0.62445, 0.62593), float2(0.04147, -0.81276), float2(0.45129, 0.04608),
    float2(-0.73976, 0.03870), float2(0.30899, -0.29166), float2(-0.82587, -0.42830),
    float2(-0.29866, 0.17261), float2(-0.31615, 0.94018), float2(0.76583, 0.63183),
    float2(0.52204, -0.55561), float2(-0.16036, 0.27177), float2(0.11153, -0.61103),
    float2(0.32765, -0.04913), float2(0.89855, 0.43424), float2(-0.43748, 0.58646),
    float2(0.30330, 0.54657), float2(0.39107, 0.84410), float2(0.07149, -0.80396),
    float2(0.41173, -0.44872), float2(-0.79805, 0.27694), float2(0.20116, -0.78252),
    float2(0.42312, -0.27995), float2(-0.38769, 0.50419), float2(0.77029, 0.29953),
    float2(-0.72872, 0.23181), float2(-0.42328, -0.33973), float2(-0.42965, -0.57936),
    float2(0.59354, 0.20142), float2(-0.35715, 0.68228), float2(-0.33944, 0.22925),
    float2(0.27423, 0.21436), float2(-0.20219, -0.26002), float2(0.59129, 0.16401),
    float2(-0.16664, -0.18231), float2(0.63046, -0.57090), float2(0.85356, -0.01040),
    float2(0.62231, 0.22678), float2(0.74101, -0.26162), float2(0.84285, 0.24703),
    float2(-0.95575, -0.13667), float2(0.20741, -0.49654), float2(0.07703, -0.52928),
    float2(-0.63165, -0.61821), float2(-0.67561, -0.58456), float2(0.30533, -0.05354),
    float2(0.71731, 0.53342), float2(0.20256, 0.67228)
};

static const float3 kSsaoKernelTicketPass[48] = {
    float3(-0.03558, 0.07398, 0.05711),
    float3(0.02867, 0.04545, 0.08480),
    float3(-0.06398, -0.06271, 0.04785),
    float3(0.04077, 0.07331, 0.06065),
    float3(0.08069, -0.06594, 0.02076),
    float3(0.07323, -0.06265, 0.05254),
    float3(0.02867, -0.07523, 0.08080),
    float3(-0.02222, -0.10938, 0.04167),
    float3(0.01466, -0.11671, 0.04231),
    float3(0.07270, -0.02382, 0.10713),
    float3(-0.10320, 0.08808, 0.03052),
    float3(0.11605, -0.09018, 0.00928),
    float3(-0.01200, 0.15401, 0.02346),
    float3(0.11028, 0.06143, 0.10782),
    float3(0.04913, -0.13222, 0.10620),
    float3(0.06970, -0.11828, 0.12828),
    float3(0.06594, 0.09951, 0.16047),
    float3(0.21182, -0.00094, 0.02129),
    float3(0.00385, 0.05498, 0.21976),
    float3(-0.15183, -0.11696, 0.14614),
    float3(-0.08933, 0.11900, 0.20862),
    float3(0.17789, 0.03855, 0.20248),
    float3(0.24191, -0.14125, 0.07132),
    float3(-0.29957, -0.04620, 0.04638),
    float3(-0.19129, -0.12171, 0.23285),
    float3(-0.00337, 0.21570, 0.26813),
    float3(0.32941, -0.10208, 0.11665),
    float3(-0.37352, -0.03649, 0.08481),
    float3(0.17912, -0.04462, 0.36189),
    float3(0.21826, -0.16968, 0.32741),
    float3(0.42832, 0.03517, 0.13860),
    float3(-0.31603, -0.35234, 0.04448),
    float3(0.01427, 0.28029, 0.41380),
    float3(0.43911, -0.17122, 0.23218),
    float3(0.13809, -0.49141, 0.20897),
    float3(-0.33975, -0.35384, 0.30667),
    float3(-0.34893, -0.01004, 0.49566),
    float3(0.54745, -0.12836, 0.29453),
    float3(-0.36717, 0.54888, 0.07001),
    float3(-0.43279, 0.49019, 0.23289),
    float3(0.46735, 0.36119, 0.42042),
    float3(-0.62479, 0.42136, 0.06781),
    float3(0.27148, -0.70570, 0.22561),
    float3(0.03213, 0.37672, 0.73019),
    float3(0.54143, 0.65613, 0.09751),
    float3(0.67694, 0.10838, 0.56914),
    float3(-0.53099, -0.64640, 0.39842),
    float3(-0.02321, 0.70149, 0.65919)
};
float SsaoTicketPass(float2 uv, float3 viewPos, float3 viewNrm, float2 noiseScale) {
    float3 rv = gNoise.Sample(gPointWrap, uv * noiseScale).xyz * 2.0 - 1.0;
    float3 t = normalize(rv - viewNrm * dot(rv, viewNrm));
    float3x3 tbn = float3x3(t, cross(viewNrm, t), viewNrm);
    float occ = 0.0;
    [unroll]
    for (int i = 0; i < 48; ++i) {
        float3 sp = viewPos + mul(kSsaoKernelTicketPass[i], tbn) * 0.5;
        float4 pp = mul(gProj, float4(sp, 1.0));
        float2 suv = pp.xy / pp.w * float2(0.5, -0.5) + 0.5;
        float d = gLinearDepth.SampleLevel(gPointClamp, suv, 0);
        occ += (d <= sp.z - 0.04 ? 1.0 : 0.0) * smoothstep(0.0, 1.0, 1.0 / abs(viewPos.z - d));
    }
    return 1.0 - occ / 48.0;
}

