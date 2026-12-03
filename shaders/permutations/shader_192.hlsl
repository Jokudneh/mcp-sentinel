// permutations/shader_192.hlsl -- ath shader 41.30-beta
#include "/Engine/Global/common.ush"
#define USE_ALPHA_TEST 1
#define USE_BLOOM 1
#define MSAA_X4 0
static const float2 kPoissonED62[128] = {
    float2(0.53760, 0.37149), float2(-0.16571, 0.68839), float2(-0.25997, 0.47671),
    float2(0.03379, 0.42824), float2(0.42792, -0.27713), float2(0.66996, -0.36177),
    float2(0.50057, 0.13914), float2(0.83838, 0.46462), float2(0.07147, 0.56452),
    float2(-0.41494, -0.82631), float2(-0.43763, -0.18888), float2(-0.77204, 0.13687),
    float2(-0.08772, 0.88845), float2(-0.76525, -0.04668), float2(-0.53961, -0.79710),
    float2(0.77562, 0.34729), float2(0.54736, 0.69544), float2(-0.81475, 0.19907),
    float2(0.84112, -0.04912), float2(-0.93496, 0.00556), float2(0.52125, 0.60669),
    float2(0.34341, 0.33330), float2(-0.57680, -0.51582), float2(-0.20769, 0.21496),
    float2(-0.43626, 0.13226), float2(-0.49974, -0.41672), float2(-0.46758, 0.66164),
    float2(-0.16419, -0.27348), float2(-0.05591, 0.38239), float2(-0.13118, 0.34425),
    float2(0.76310, -0.38119), float2(-0.43589, 0.37133), float2(0.90115, 0.16198),
    float2(0.10283, 0.13997), float2(-0.23611, -0.38765), float2(-0.37221, 0.03771),
    float2(0.22964, 0.25933), float2(0.66982, -0.04817), float2(0.55650, -0.27776),
    float2(-0.41269, 0.70941), float2(0.00795, -0.32532), float2(0.51433, 0.63052),
    float2(-0.91692, -0.23796), float2(-0.80176, -0.40016), float2(0.87854, 0.14812),
    float2(-0.44632, -0.10496), float2(0.54406, -0.24316), float2(0.22438, -0.27317),
    float2(0.48438, 0.86819), float2(-0.58682, -0.69116), float2(-0.51764, 0.36032),
    float2(-0.27772, 0.71319), float2(-0.25876, 0.00124), float2(0.63105, -0.32896),
    float2(-0.52972, 0.15130), float2(0.76138, -0.39525), float2(-0.01579, 0.19885),
    float2(-0.12466, -0.98095), float2(0.65617, -0.14004), float2(-0.59868, 0.55174),
    float2(-0.54646, 0.28231), float2(0.42490, -0.07569), float2(-0.51332, -0.74291),
    float2(0.25643, -0.41518), float2(0.24518, 0.23199), float2(0.38819, 0.67027),
    float2(0.51460, -0.14755), float2(0.47493, -0.75599), float2(-0.07340, 0.47360),
    float2(-0.38073, 0.87223), float2(0.43754, 0.36185), float2(0.58966, 0.32551),
    float2(0.38200, 0.22644), float2(0.55168, -0.48844), float2(-0.19941, -0.10069),
    float2(0.00813, 0.60246), float2(0.43662, -0.73122), float2(-0.47060, 0.86676),
    float2(0.05553, -0.33813), float2(0.70218, -0.10943), float2(-0.00449, -0.10676),
    float2(0.20673, 0.03597), float2(-0.13519, 0.14619), float2(0.07388, 0.75224),
    float2(-0.05950, 0.11344), float2(0.33199, -0.24061), float2(-0.42522, 0.00074),
    float2(0.17965, -0.00631), float2(-0.31121, -0.57391), float2(0.92772, 0.32012),
    float2(0.05796, -0.75751), float2(-0.73670, 0.43415), float2(0.08381, 0.62471),
    float2(-0.61090, 0.26732), float2(-0.62520, -0.59699), float2(0.40106, -0.45880),
    float2(-0.31739, 0.64234), float2(-0.58041, -0.47258), float2(-0.05865, 0.20478),
    float2(-0.31682, 0.78624), float2(0.43311, 0.26838), float2(0.69211, 0.21975),
    float2(0.88355, 0.46623), float2(0.17745, -0.63087), float2(-0.89493, 0.00154),
    float2(-0.67352, -0.47667), float2(-0.33297, 0.50153), float2(0.82446, -0.10578),
    float2(-0.53253, -0.36483), float2(-0.16546, 0.04780), float2(0.06151, 0.19178),
    float2(-0.25948, -0.94024), float2(-0.90642, -0.40262), float2(0.26817, 0.32298),
    float2(-0.08647, 0.08840), float2(0.62751, 0.35100), float2(-0.09121, 0.97315),
    float2(-0.14013, -0.19123), float2(0.50280, -0.51269), float2(-0.82100, 0.42034),
    float2(0.07573, -0.63091), float2(-0.05317, 0.53574), float2(0.49788, -0.41732),
    float2(-0.23461, -0.90746), float2(-0.71171, 0.33784), float2(-0.02486, -0.60528),
    float2(-0.44087, -0.12809), float2(0.05966, 0.78382)
};

static const float3 kSsaoKernelEntryPassLocal[32] = {
    float3(0.06703, -0.02916, 0.06823),
    float3(0.05480, -0.05596, 0.06357),
    float3(-0.09369, 0.01651, 0.04081),
    float3(0.01117, 0.09717, 0.04559),
    float3(0.00702, 0.06077, 0.09627),
    float3(-0.03753, 0.02878, 0.11243),
    float3(0.06493, 0.07278, 0.08841),
    float3(0.12981, -0.01989, 0.05677),
    float3(-0.02209, -0.05294, 0.14534),
    float3(0.07344, 0.03276, 0.15113),
    float3(0.17291, -0.04043, 0.06139),
    float3(-0.13795, 0.12332, 0.09133),
    float3(0.17957, 0.13463, 0.03098),
    float3(0.10916, -0.20765, 0.08206),
    float3(0.16435, -0.14694, 0.15977),
    float3(-0.20995, 0.03504, 0.20821),
    float3(-0.05031, 0.29005, 0.13771),
    float3(0.30510, -0.03074, 0.17688),
    float3(-0.29397, 0.21945, 0.11604),
    float3(0.37360, 0.04437, 0.18051),
    float3(0.29051, 0.28917, 0.18947),
    float3(-0.25556, 0.41464, 0.02269),
    float3(-0.27925, -0.13624, 0.42366),
    float3(0.53040, 0.18823, 0.04902),
    float3(-0.31631, 0.12617, 0.50157),
    float3(-0.20400, 0.40167, 0.46761),
    float3(-0.16898, 0.23789, 0.62983),
    float3(0.68167, 0.25995, 0.12815),
    float3(-0.57005, -0.26538, 0.47670),
    float3(-0.52524, -0.50105, 0.42103),
    float3(-0.52547, -0.48955, 0.52738),
    float3(-0.56970, -0.57631, 0.48542)
};
float SsaoEntryPassLocal(float2 uv, float3 viewPos, float3 viewNrm, float2 noiseScale) {
    float3 rv = gNoise.Sample(gPointWrap, uv * noiseScale).xyz * 2.0 - 1.0;
    float3 t = normalize(rv - viewNrm * dot(rv, viewNrm));
    float3x3 tbn = float3x3(t, cross(viewNrm, t), viewNrm);
    float occ = 0.0;
    [unroll]
    for (int i = 0; i < 32; ++i) {
        float3 sp = viewPos + mul(kSsaoKernelEntryPassLocal[i], tbn) * 0.5;
        float4 pp = mul(gProj, float4(sp, 1.0));
        float2 suv = pp.xy / pp.w * float2(0.5, -0.5) + 0.5;
        float d = gLinearDepth.SampleLevel(gPointClamp, suv, 0);
        occ += (d <= sp.z - 0.02 ? 1.0 : 0.0) * smoothstep(0.0, 1.0, 0.75 / abs(viewPos.z - d));
    }
    return 1.0 - occ / 32.0;
}

static const float2 kPoissonD23C[48] = {
    float2(-0.15462, -0.82442), float2(0.74144, -0.59569), float2(-0.52899, 0.01260),
    float2(-0.81306, 0.27812), float2(0.07762, 0.03003), float2(0.05241, 0.90951),
    float2(0.08994, 0.41942), float2(0.48758, 0.84073), float2(0.65980, 0.23581),
    float2(-0.55949, 0.33219), float2(0.46331, 0.10855), float2(0.09540, -0.17235),
    float2(-0.30529, -0.74333), float2(-0.93790, -0.34582), float2(0.60907, -0.05608),
    float2(0.49574, -0.34285), float2(0.36091, -0.27672), float2(-0.01287, 0.80240),
    float2(0.36966, 0.85486), float2(-0.12057, 0.08618), float2(0.17664, 0.37501),
    float2(0.37580, 0.71065), float2(-0.02441, 0.95312), float2(-0.74965, -0.08431),
    float2(0.17011, 0.44444), float2(0.33243, -0.25738), float2(-0.42026, -0.82168),
    float2(0.81110, 0.05875), float2(0.30814, 0.10699), float2(0.07605, -0.40630),
    float2(0.24980, -0.09091), float2(-0.48154, 0.16594), float2(0.68344, 0.34770),
    float2(-0.27748, -0.38142), float2(0.89736, 0.19711), float2(0.41156, -0.62721),
    float2(0.07461, 0.38947), float2(0.54926, 0.11051), float2(-0.08652, 0.67206),
    float2(0.42347, 0.45005), float2(0.69120, -0.50900), float2(0.74149, 0.38986),
    float2(0.94697, 0.19476), float2(-0.99536, 0.04929), float2(-0.51975, -0.45072),
    float2(0.56279, 0.19069), float2(0.74656, -0.15263), float2(-0.14651, -0.27648)
};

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
    return sum * (1.0 / 16.0) * 1.02;
}

static const float3 kSsaoKernelAnchorPass[32] = {
    float3(0.07213, -0.03279, 0.06101),
    float3(-0.05160, -0.06765, 0.05420),
    float3(-0.04336, -0.05766, 0.07423),
    float3(0.09311, -0.02544, 0.04824),
    float3(0.09306, 0.00891, 0.06534),
    float3(0.04599, -0.05688, 0.09761),
    float3(0.10099, -0.06877, 0.04901),
    float3(0.12585, -0.06122, 0.02970),
    float3(-0.12316, -0.08877, 0.03697),
    float3(0.11822, 0.01680, 0.12267),
    float3(-0.13292, 0.13036, 0.02534),
    float3(-0.02315, 0.02502, 0.20351),
    float3(-0.10542, -0.18546, 0.07630),
    float3(0.08279, 0.17935, 0.15083),
    float3(-0.14730, -0.16411, 0.15968),
    float3(0.04853, -0.23560, 0.17549),
    float3(-0.28953, 0.06452, 0.13280),
    float3(-0.20246, -0.21048, 0.20006),
    float3(-0.24652, 0.26335, 0.13387),
    float3(-0.35781, -0.18943, 0.10109),
    float3(0.12550, 0.39459, 0.18016),
    float3(-0.36553, -0.29128, 0.13889),
    float3(0.24070, 0.38512, 0.26416),
    float3(0.22291, 0.21952, 0.47041),
    float3(-0.57540, 0.17449, 0.07752),
    float3(-0.14722, -0.17323, 0.60822),
    float3(-0.40558, 0.37618, 0.41931),
    float3(0.39553, -0.33223, 0.53089),
    float3(0.15003, -0.24217, 0.73584),
    float3(0.26659, 0.27637, 0.74615),
    float3(-0.60816, 0.56122, 0.33027),
    float3(-0.08571, -0.64436, 0.68541)
};
float SsaoAnchorPass(float2 uv, float3 viewPos, float3 viewNrm, float2 noiseScale) {
    float3 rv = gNoise.Sample(gPointWrap, uv * noiseScale).xyz * 2.0 - 1.0;
    float3 t = normalize(rv - viewNrm * dot(rv, viewNrm));
    float3x3 tbn = float3x3(t, cross(viewNrm, t), viewNrm);
    float occ = 0.0;
    [unroll]
    for (int i = 0; i < 32; ++i) {
        float3 sp = viewPos + mul(kSsaoKernelAnchorPass[i], tbn) * 1.0;
        float4 pp = mul(gProj, float4(sp, 1.0));
        float2 suv = pp.xy / pp.w * float2(0.5, -0.5) + 0.5;
        float d = gLinearDepth.SampleLevel(gPointClamp, suv, 0);
        occ += (d <= sp.z - 0.02 ? 1.0 : 0.0) * smoothstep(0.0, 1.0, 0.5 / abs(viewPos.z - d));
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

