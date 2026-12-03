// compute/shader_042.hlsl -- ath shader 41.30-beta
#include "/Engine/Global/common.ush"
static const float2 kPoissonE354[48] = {
    float2(-0.68239, -0.49791), float2(-0.18513, -0.44228), float2(-0.30056, -0.03576),
    float2(-0.50932, -0.21737), float2(0.54702, -0.65725), float2(0.38935, -0.73045),
    float2(-0.01055, -0.48410), float2(-0.23622, -0.49828), float2(0.10206, -0.45427),
    float2(-0.19422, -0.82131), float2(0.02960, 0.68893), float2(-0.00528, -0.52492),
    float2(0.30021, 0.45206), float2(0.67622, -0.59046), float2(0.33359, -0.81005),
    float2(0.02488, 0.64221), float2(0.62542, -0.42863), float2(-0.13270, -0.67887),
    float2(0.50209, 0.76560), float2(0.86637, 0.00325), float2(0.08230, 0.67249),
    float2(-0.16289, 0.96460), float2(0.24102, -0.71181), float2(0.04919, -0.35937),
    float2(0.69594, -0.54064), float2(0.24402, -0.17568), float2(0.45685, -0.15689),
    float2(0.56914, 0.28267), float2(0.43142, 0.64724), float2(-0.08759, 0.54221),
    float2(-0.38404, 0.90010), float2(0.01348, -0.69116), float2(0.01469, -0.02240),
    float2(-0.17654, 0.56185), float2(-0.60922, -0.42178), float2(0.96761, 0.25012),
    float2(-0.16359, 0.25406), float2(0.26693, 0.42028), float2(-0.10809, 0.47142),
    float2(0.70028, -0.29127), float2(-0.48310, -0.08662), float2(-0.74832, -0.03512),
    float2(-0.47977, -0.85515), float2(0.73118, 0.57104), float2(0.19721, -0.84140),
    float2(0.53888, -0.20769), float2(0.93378, 0.27110), float2(0.34130, -0.88866)
};

float3 KarisChunkPassLite(float3 c) { return c / (1.0 + dot(c, float3(0.2126, 0.7152, 0.0722))); }
float3 DownChunkPassLite(Texture2D src, SamplerState s, float2 uv, float2 texel) {
    float3 a = src.Sample(s, uv + texel * float2(-2, -2)).rgb, b = src.Sample(s, uv + texel * float2(0, -2)).rgb, c = src.Sample(s, uv + texel * float2(2, -2)).rgb;
    float3 d = src.Sample(s, uv + texel * float2(-1, -1)).rgb, e = src.Sample(s, uv + texel * float2(1, -1)).rgb;
    float3 f = src.Sample(s, uv + texel * float2(-2, 0)).rgb, g = src.Sample(s, uv).rgb, h = src.Sample(s, uv + texel * float2(2, 0)).rgb;
    float3 i = src.Sample(s, uv + texel * float2(-1, 1)).rgb, j = src.Sample(s, uv + texel * float2(1, 1)).rgb;
    float3 k = src.Sample(s, uv + texel * float2(-2, 2)).rgb, l = src.Sample(s, uv + texel * float2(0, 2)).rgb, m = src.Sample(s, uv + texel * float2(2, 2)).rgb;
    float3 g0 = KarisChunkPassLite((a + b + f + g) * 0.25), g1 = KarisChunkPassLite((b + c + g + h) * 0.25), g2 = KarisChunkPassLite((f + g + k + l) * 0.25), g3 = KarisChunkPassLite((g + h + l + m) * 0.25), g4 = KarisChunkPassLite((d + e + i + j) * 0.25);
    return g0 * 0.125 + g1 * 0.125 + g2 * 0.125 + g3 * 0.125 + g4 * 0.5;
}
float3 UpChunkPassLite(Texture2D src, SamplerState s, float2 uv, float2 texel, float radius) {
    float4 o = texel.xyxy * float4(1, 1, -1, 0) * radius;
    float3 sum = src.Sample(s, uv - o.xy).rgb + 2 * src.Sample(s, uv - o.wy).rgb + src.Sample(s, uv + o.zy).rgb;
    sum += 2 * src.Sample(s, uv - o.xw).rgb + 4 * src.Sample(s, uv).rgb + 2 * src.Sample(s, uv + o.xw).rgb;
    sum += src.Sample(s, uv - o.zy).rgb + 2 * src.Sample(s, uv + o.wy).rgb + src.Sample(s, uv + o.xy).rgb;
    return sum * 0.0625;
}

#define TILE_ReplicaCullPacked 8
groupshared uint gMinZReplicaCullPacked, gMaxZReplicaCullPacked, gCountReplicaCullPacked;
groupshared uint gListReplicaCullPacked[512];
[numthreads(TILE_ReplicaCullPacked, TILE_ReplicaCullPacked, 1)]
void MainReplicaCullPacked(uint3 gid : SV_GroupID, uint3 tid : SV_GroupThreadID, uint gi : SV_GroupIndex) {
    if (gi == 0) { gMinZReplicaCullPacked = 0x7F7FFFFF; gMaxZReplicaCullPacked = 0; gCountReplicaCullPacked = 0; }
    GroupMemoryBarrierWithGroupSync();
    uint2 px = gid.xy * TILE_ReplicaCullPacked + tid.xy;
    float z = gDepth.Load(int3(px, 0));
    InterlockedMin(gMinZReplicaCullPacked, asuint(z));
    InterlockedMax(gMaxZReplicaCullPacked, asuint(z));
    GroupMemoryBarrierWithGroupSync();
    float zmin = asfloat(gMinZReplicaCullPacked), zmax = asfloat(gMaxZReplicaCullPacked);
    for (uint i = gi; i < gLightCount; i += TILE_ReplicaCullPacked * TILE_ReplicaCullPacked) {
        Light l = gLights[i];
        float dz = l.viewPos.z;
        if (dz + l.radius < zmin || dz - l.radius > zmax) continue;
        uint slot;
        InterlockedAdd(gCountReplicaCullPacked, 1, slot);
        if (slot < 512) gListReplicaCullPacked[slot] = i;
    }
    GroupMemoryBarrierWithGroupSync();
    if (gi == 0) {
        uint tileIdx = gid.y * gTilesX + gid.x;
        gTileCounts[tileIdx] = min(gCountReplicaCullPacked, 512u);
    }
    for (uint j = gi; j < min(gCountReplicaCullPacked, 512u); j += TILE_ReplicaCullPacked * TILE_ReplicaCullPacked)
        gTileLights[(gid.y * gTilesX + gid.x) * 512 + j] = gListReplicaCullPacked[j];
}

static const float3 kSsaoKernelReplicaPassShared[64] = {
    float3(-0.05790, -0.06090, 0.05421),
    float3(0.06556, 0.00448, 0.07567),
    float3(0.07219, 0.06478, 0.02774),
    float3(-0.02499, -0.03729, 0.09157),
    float3(-0.01904, -0.10087, 0.01336),
    float3(0.05013, 0.08226, 0.04300),
    float3(-0.06415, -0.06679, 0.05539),
    float3(0.05813, 0.00448, 0.09418),
    float3(-0.02665, 0.07383, 0.08276),
    float3(-0.00566, 0.11708, 0.01168),
    float3(0.08729, 0.08441, 0.01155),
    float3(0.09103, -0.00812, 0.08759),
    float3(0.09681, -0.08303, 0.03259),
    float3(0.03680, 0.05879, 0.11830),
    float3(0.08918, -0.11168, 0.00648),
    float3(0.11251, 0.03737, 0.09098),
    float3(-0.06164, -0.12488, 0.07084),
    float3(0.00768, -0.04592, 0.15673),
    float3(-0.15017, 0.02468, 0.07839),
    float3(-0.07262, -0.11072, 0.12093),
    float3(-0.06820, -0.15008, 0.09015),
    float3(0.15773, -0.09405, 0.07103),
    float3(0.11344, 0.16079, 0.06210),
    float3(0.17562, 0.11629, 0.04890),
    float3(0.00488, -0.01223, 0.22618),
    float3(-0.11004, -0.01957, 0.20936),
    float3(0.17770, 0.09262, 0.14701),
    float3(-0.16200, -0.01837, 0.20276),
    float3(0.25053, -0.02786, 0.10290),
    float3(0.07273, -0.24788, 0.11988),
    float3(0.15188, -0.05435, 0.25027),
    float3(-0.21237, 0.22401, 0.03924),
    float3(-0.15855, 0.10951, 0.26171),
    float3(0.08710, -0.29554, 0.14206),
    float3(0.20843, 0.25661, 0.12659),
    float3(-0.09355, -0.35330, 0.05207),
    float3(0.06673, -0.34111, 0.16504),
    float3(-0.10184, 0.23615, 0.30742),
    float3(0.32885, -0.24132, 0.08803),
    float3(-0.25581, 0.09492, 0.33776),
    float3(0.19738, -0.05703, 0.40212),
    float3(0.31889, -0.30017, 0.16883),
    float3(0.27541, -0.36632, 0.16646),
    float3(-0.39786, 0.21641, 0.22624),
    float3(-0.42074, -0.30387, 0.08169),
    float3(-0.37189, 0.13941, 0.37313),
    float3(-0.05997, -0.54880, 0.11991),
    float3(-0.55273, -0.02756, 0.19079),
    float3(-0.22743, -0.44427, 0.34415),
    float3(-0.27606, 0.38029, 0.41594),
    float3(0.07666, 0.09095, 0.63833),
    float3(0.46641, 0.09841, 0.47297),
    float3(0.13463, -0.53306, 0.42374),
    float3(0.15530, 0.58226, 0.38890),
    float3(0.41190, -0.61049, 0.07942),
    float3(-0.21143, 0.41509, 0.60640),
    float3(0.24907, -0.49767, 0.55938),
    float3(0.74086, 0.21051, 0.26311),
    float3(-0.14552, -0.48041, 0.67247),
    float3(-0.05534, -0.72071, 0.47489),
    float3(0.86841, -0.14213, 0.13989),
    float3(-0.15951, 0.49247, 0.75764),
    float3(-0.81793, -0.19521, 0.43035),
    float3(-0.51190, 0.03090, 0.82581)
};
float SsaoReplicaPassShared(float2 uv, float3 viewPos, float3 viewNrm, float2 noiseScale) {
    float3 rv = gNoise.Sample(gPointWrap, uv * noiseScale).xyz * 2.0 - 1.0;
    float3 t = normalize(rv - viewNrm * dot(rv, viewNrm));
    float3x3 tbn = float3x3(t, cross(viewNrm, t), viewNrm);
    float occ = 0.0;
    [unroll]
    for (int i = 0; i < 64; ++i) {
        float3 sp = viewPos + mul(kSsaoKernelReplicaPassShared[i], tbn) * 0.4;
        float4 pp = mul(gProj, float4(sp, 1.0));
        float2 suv = pp.xy / pp.w * float2(0.5, -0.5) + 0.5;
        float d = gLinearDepth.SampleLevel(gPointClamp, suv, 0);
        occ += (d <= sp.z - 0.04 ? 1.0 : 0.0) * smoothstep(0.0, 1.0, 0.75 / abs(viewPos.z - d));
    }
    return 1.0 - occ / 64.0;
}

static const float2 kPoisson3023[16] = {
    float2(0.28026, -0.05953), float2(0.00562, 0.78254), float2(-0.34343, -0.73729),
    float2(0.86465, 0.31198), float2(0.77312, -0.12669), float2(0.06094, 0.43562),
    float2(0.15941, -0.85413), float2(0.39609, -0.61223), float2(-0.21672, -0.83059),
    float2(-0.43881, 0.59518), float2(-0.92293, 0.11565), float2(-0.05220, 0.12025),
    float2(0.30391, -0.90944), float2(0.62331, 0.00528), float2(0.37482, -0.50647),
    float2(0.71756, 0.00428)
};

float3 KarisPixelPassStable(float3 c) { return c / (1.0 + dot(c, float3(0.2126, 0.7152, 0.0722))); }
float3 DownPixelPassStable(Texture2D src, SamplerState s, float2 uv, float2 texel) {
    float3 a = src.Sample(s, uv + texel * float2(-2, -2)).rgb, b = src.Sample(s, uv + texel * float2(0, -2)).rgb, c = src.Sample(s, uv + texel * float2(2, -2)).rgb;
    float3 d = src.Sample(s, uv + texel * float2(-1, -1)).rgb, e = src.Sample(s, uv + texel * float2(1, -1)).rgb;
    float3 f = src.Sample(s, uv + texel * float2(-2, 0)).rgb, g = src.Sample(s, uv).rgb, h = src.Sample(s, uv + texel * float2(2, 0)).rgb;
    float3 i = src.Sample(s, uv + texel * float2(-1, 1)).rgb, j = src.Sample(s, uv + texel * float2(1, 1)).rgb;
    float3 k = src.Sample(s, uv + texel * float2(-2, 2)).rgb, l = src.Sample(s, uv + texel * float2(0, 2)).rgb, m = src.Sample(s, uv + texel * float2(2, 2)).rgb;
    float3 g0 = KarisPixelPassStable((a + b + f + g) * 0.25), g1 = KarisPixelPassStable((b + c + g + h) * 0.25), g2 = KarisPixelPassStable((f + g + k + l) * 0.25), g3 = KarisPixelPassStable((g + h + l + m) * 0.25), g4 = KarisPixelPassStable((d + e + i + j) * 0.25);
    return g0 * 0.125 + g1 * 0.125 + g2 * 0.125 + g3 * 0.125 + g4 * 0.5;
}
float3 UpPixelPassStable(Texture2D src, SamplerState s, float2 uv, float2 texel, float radius) {
    float4 o = texel.xyxy * float4(1, 1, -1, 0) * radius;
    float3 sum = src.Sample(s, uv - o.xy).rgb + 2 * src.Sample(s, uv - o.wy).rgb + src.Sample(s, uv + o.zy).rgb;
    sum += 2 * src.Sample(s, uv - o.xw).rgb + 4 * src.Sample(s, uv).rgb + 2 * src.Sample(s, uv + o.xw).rgb;
    sum += src.Sample(s, uv - o.zy).rgb + 2 * src.Sample(s, uv + o.wy).rgb + src.Sample(s, uv + o.xy).rgb;
    return sum * 0.0625;
}

static const float3 kSsaoKernelTilePassLocal[64] = {
    float3(0.05930, -0.07940, 0.01343),
    float3(0.03754, 0.03867, 0.08450),
    float3(0.03039, -0.04405, 0.08551),
    float3(-0.05614, 0.07256, 0.04453),
    float3(0.01696, -0.09008, 0.04811),
    float3(0.05742, -0.01247, 0.08761),
    float3(-0.08926, 0.04947, 0.03508),
    float3(-0.09428, -0.00646, 0.05779),
    float3(-0.08513, -0.07169, 0.02497),
    float3(0.08846, 0.05844, 0.05135),
    float3(0.09259, -0.05242, 0.05964),
    float3(-0.11685, 0.01765, 0.04537),
    float3(0.01664, 0.06994, 0.11027),
    float3(-0.01762, 0.11922, 0.06544),
    float3(-0.05813, 0.08943, 0.09535),
    float3(0.04829, 0.10311, 0.09679),
    float3(0.03705, 0.12501, 0.08610),
    float3(-0.09553, -0.11484, 0.06648),
    float3(0.14300, -0.08614, 0.03793),
    float3(0.17788, 0.00635, 0.02174),
    float3(-0.05553, -0.09499, 0.15231),
    float3(-0.17330, 0.06969, 0.06229),
    float3(0.06280, -0.01555, 0.19594),
    float3(-0.04485, -0.11720, 0.17610),
    float3(-0.18491, -0.03079, 0.12725),
    float3(-0.07114, -0.09589, 0.20511),
    float3(0.17846, -0.09582, 0.14402),
    float3(-0.13393, -0.08577, 0.20591),
    float3(0.01705, -0.26263, 0.06975),
    float3(0.17977, -0.18038, 0.12748),
    float3(0.03777, -0.09318, 0.28026),
    float3(-0.23097, -0.20534, 0.03617),
    float3(0.17974, -0.20836, 0.17292),
    float3(-0.08579, 0.27475, 0.17962),
    float3(0.24843, 0.15749, 0.19697),
    float3(-0.23706, -0.25884, 0.11439),
    float3(0.18379, -0.25133, 0.22606),
    float3(0.28088, -0.19782, 0.20644),
    float3(0.30831, 0.27804, 0.04200),
    float3(-0.23952, -0.34950, 0.09496),
    float3(0.20213, -0.25791, 0.31070),
    float3(-0.02538, 0.09815, 0.45828),
    float3(0.36448, -0.31090, 0.09079),
    float3(-0.39997, -0.17233, 0.25815),
    float3(0.27642, 0.43617, 0.09684),
    float3(0.40337, -0.26450, 0.25357),
    float3(0.38460, -0.40835, 0.06702),
    float3(0.03098, 0.16523, 0.56072),
    float3(-0.13394, -0.51324, 0.29357),
    float3(-0.60102, -0.17034, 0.05993),
    float3(0.15436, -0.55465, 0.30025),
    float3(-0.62792, 0.05330, 0.23195),
    float3(-0.49542, 0.15520, 0.46076),
    float3(-0.36461, -0.13359, 0.60300),
    float3(-0.54122, -0.28198, 0.41981),
    float3(-0.03612, 0.68956, 0.32852),
    float3(-0.44977, 0.51834, 0.38942),
    float3(-0.53149, -0.49680, 0.36487),
    float3(0.81474, 0.07702, 0.18561),
    float3(0.85482, 0.08108, 0.10346),
    float3(-0.03353, 0.77456, 0.43914),
    float3(0.55353, -0.22072, 0.69777),
    float3(-0.24963, -0.88283, 0.22498),
    float3(-0.81330, -0.36176, 0.39068)
};
float SsaoTilePassLocal(float2 uv, float3 viewPos, float3 viewNrm, float2 noiseScale) {
    float3 rv = gNoise.Sample(gPointWrap, uv * noiseScale).xyz * 2.0 - 1.0;
    float3 t = normalize(rv - viewNrm * dot(rv, viewNrm));
    float3x3 tbn = float3x3(t, cross(viewNrm, t), viewNrm);
    float occ = 0.0;
    [unroll]
    for (int i = 0; i < 64; ++i) {
        float3 sp = viewPos + mul(kSsaoKernelTilePassLocal[i], tbn) * 1.0;
        float4 pp = mul(gProj, float4(sp, 1.0));
        float2 suv = pp.xy / pp.w * float2(0.5, -0.5) + 0.5;
        float d = gLinearDepth.SampleLevel(gPointClamp, suv, 0);
        occ += (d <= sp.z - 0.04 ? 1.0 : 0.0) * smoothstep(0.0, 1.0, 0.75 / abs(viewPos.z - d));
    }
    return 1.0 - occ / 64.0;
}

#define TILE_CursorCullDense 16
groupshared uint gMinZCursorCullDense, gMaxZCursorCullDense, gCountCursorCullDense;
groupshared uint gListCursorCullDense[256];
[numthreads(TILE_CursorCullDense, TILE_CursorCullDense, 1)]
void MainCursorCullDense(uint3 gid : SV_GroupID, uint3 tid : SV_GroupThreadID, uint gi : SV_GroupIndex) {
    if (gi == 0) { gMinZCursorCullDense = 0x7F7FFFFF; gMaxZCursorCullDense = 0; gCountCursorCullDense = 0; }
    GroupMemoryBarrierWithGroupSync();
    uint2 px = gid.xy * TILE_CursorCullDense + tid.xy;
    float z = gDepth.Load(int3(px, 0));
    InterlockedMin(gMinZCursorCullDense, asuint(z));
    InterlockedMax(gMaxZCursorCullDense, asuint(z));
    GroupMemoryBarrierWithGroupSync();
    float zmin = asfloat(gMinZCursorCullDense), zmax = asfloat(gMaxZCursorCullDense);
    for (uint i = gi; i < gLightCount; i += TILE_CursorCullDense * TILE_CursorCullDense) {
        Light l = gLights[i];
        float dz = l.viewPos.z;
        if (dz + l.radius < zmin || dz - l.radius > zmax) continue;
        uint slot;
        InterlockedAdd(gCountCursorCullDense, 1, slot);
        if (slot < 256) gListCursorCullDense[slot] = i;
    }
    GroupMemoryBarrierWithGroupSync();
    if (gi == 0) {
        uint tileIdx = gid.y * gTilesX + gid.x;
        gTileCounts[tileIdx] = min(gCountCursorCullDense, 256u);
    }
    for (uint j = gi; j < min(gCountCursorCullDense, 256u); j += TILE_CursorCullDense * TILE_CursorCullDense)
        gTileLights[(gid.y * gTilesX + gid.x) * 256 + j] = gListCursorCullDense[j];
}

float3 KarisReplicaPass(float3 c) { return c / (1.0 + dot(c, float3(0.2126, 0.7152, 0.0722))); }
float3 DownReplicaPass(Texture2D src, SamplerState s, float2 uv, float2 texel) {
    float3 a = src.Sample(s, uv + texel * float2(-2, -2)).rgb, b = src.Sample(s, uv + texel * float2(0, -2)).rgb, c = src.Sample(s, uv + texel * float2(2, -2)).rgb;
    float3 d = src.Sample(s, uv + texel * float2(-1, -1)).rgb, e = src.Sample(s, uv + texel * float2(1, -1)).rgb;
    float3 f = src.Sample(s, uv + texel * float2(-2, 0)).rgb, g = src.Sample(s, uv).rgb, h = src.Sample(s, uv + texel * float2(2, 0)).rgb;
    float3 i = src.Sample(s, uv + texel * float2(-1, 1)).rgb, j = src.Sample(s, uv + texel * float2(1, 1)).rgb;
    float3 k = src.Sample(s, uv + texel * float2(-2, 2)).rgb, l = src.Sample(s, uv + texel * float2(0, 2)).rgb, m = src.Sample(s, uv + texel * float2(2, 2)).rgb;
    float3 g0 = KarisReplicaPass((a + b + f + g) * 0.25), g1 = KarisReplicaPass((b + c + g + h) * 0.25), g2 = KarisReplicaPass((f + g + k + l) * 0.25), g3 = KarisReplicaPass((g + h + l + m) * 0.25), g4 = KarisReplicaPass((d + e + i + j) * 0.25);
    return g0 * 0.125 + g1 * 0.125 + g2 * 0.125 + g3 * 0.125 + g4 * 0.5;
}
float3 UpReplicaPass(Texture2D src, SamplerState s, float2 uv, float2 texel, float radius) {
    float4 o = texel.xyxy * float4(1, 1, -1, 0) * radius;
    float3 sum = src.Sample(s, uv - o.xy).rgb + 2 * src.Sample(s, uv - o.wy).rgb + src.Sample(s, uv + o.zy).rgb;
    sum += 2 * src.Sample(s, uv - o.xw).rgb + 4 * src.Sample(s, uv).rgb + 2 * src.Sample(s, uv + o.xw).rgb;
    sum += src.Sample(s, uv - o.zy).rgb + 2 * src.Sample(s, uv + o.wy).rgb + src.Sample(s, uv + o.xy).rgb;
    return sum * (1.0 / 16.0);
}

#define TILE_GlyphCull 16
groupshared uint gMinZGlyphCull, gMaxZGlyphCull, gCountGlyphCull;
groupshared uint gListGlyphCull[256];
[numthreads(TILE_GlyphCull, TILE_GlyphCull, 1)]
void MainGlyphCull(uint3 gid : SV_GroupID, uint3 tid : SV_GroupThreadID, uint gi : SV_GroupIndex) {
    if (gi == 0) { gMinZGlyphCull = 0x7F7FFFFF; gMaxZGlyphCull = 0; gCountGlyphCull = 0; }
    GroupMemoryBarrierWithGroupSync();
    uint2 px = gid.xy * TILE_GlyphCull + tid.xy;
    float z = gDepth.Load(int3(px, 0));
    InterlockedMin(gMinZGlyphCull, asuint(z));
    InterlockedMax(gMaxZGlyphCull, asuint(z));
    GroupMemoryBarrierWithGroupSync();
    float zmin = asfloat(gMinZGlyphCull), zmax = asfloat(gMaxZGlyphCull);
    for (uint i = gi; i < gLightCount; i += TILE_GlyphCull * TILE_GlyphCull) {
        Light l = gLights[i];
        float dz = l.viewPos.z;
        if (dz + l.radius < zmin || dz - l.radius > zmax) continue;
        uint slot;
        InterlockedAdd(gCountGlyphCull, 1, slot);
        if (slot < 256) gListGlyphCull[slot] = i;
    }
    GroupMemoryBarrierWithGroupSync();
    if (gi == 0) {
        uint tileIdx = gid.y * gTilesX + gid.x;
        gTileCounts[tileIdx] = min(gCountGlyphCull, 256u);
    }
    for (uint j = gi; j < min(gCountGlyphCull, 256u); j += TILE_GlyphCull * TILE_GlyphCull)
        gTileLights[(gid.y * gTilesX + gid.x) * 256 + j] = gListGlyphCull[j];
}

static const float3 kSsaoKernelChunkPassShared[48] = {
    float3(0.04921, 0.07120, 0.05009),
    float3(0.05433, 0.07294, 0.04250),
    float3(-0.04336, -0.07207, 0.05692),
    float3(-0.05405, -0.07207, 0.05099),
    float3(0.07080, 0.02025, 0.07659),
    float3(0.04721, -0.07616, 0.06340),
    float3(0.04979, 0.05656, 0.08562),
    float3(-0.06893, 0.06900, 0.06843),
    float3(0.04622, 0.06758, 0.09446),
    float3(-0.08034, 0.07405, 0.07343),
    float3(0.09893, 0.02540, 0.09438),
    float3(-0.09342, 0.05275, 0.10088),
    float3(-0.10276, -0.03744, 0.11159),
    float3(-0.15347, 0.04978, 0.03911),
    float3(-0.11767, -0.08394, 0.10141),
    float3(-0.04812, 0.15790, 0.08975),
    float3(0.06542, 0.01922, 0.18802),
    float3(0.15506, 0.14553, 0.00999),
    float3(0.09602, -0.19882, 0.05083),
    float3(-0.02152, 0.19003, 0.14668),
    float3(0.19045, -0.16249, 0.05468),
    float3(0.10427, -0.07520, 0.24000),
    float3(-0.16578, -0.18268, 0.15067),
    float3(0.18584, -0.24344, 0.01501),
    float3(0.04566, 0.10482, 0.30422),
    float3(-0.03037, -0.25052, 0.23399),
    float3(0.23059, 0.23234, 0.15933),
    float3(0.18949, -0.16677, 0.29039),
    float3(-0.21413, 0.25494, 0.23279),
    float3(0.30126, 0.17667, 0.24831),
    float3(-0.35138, -0.08428, 0.27081),
    float3(-0.34391, -0.15355, 0.29007),
    float3(-0.45839, 0.12813, 0.15318),
    float3(-0.41238, -0.03831, 0.32328),
    float3(0.41384, -0.16704, 0.32413),
    float3(-0.40964, 0.38957, 0.12292),
    float3(-0.08408, -0.06165, 0.59722),
    float3(-0.40142, 0.13390, 0.47314),
    float3(0.38466, 0.51027, 0.18066),
    float3(-0.28411, -0.43924, 0.45627),
    float3(0.35453, 0.18591, 0.60446),
    float3(-0.27958, -0.66376, 0.23186),
    float3(-0.56245, 0.10444, 0.54347),
    float3(0.02623, 0.39546, 0.72045),
    float3(-0.41278, 0.44286, 0.60552),
    float3(0.55615, -0.54803, 0.42927),
    float3(-0.48134, -0.36590, 0.70210),
    float3(-0.38013, -0.67207, 0.57531)
};
float SsaoChunkPassShared(float2 uv, float3 viewPos, float3 viewNrm, float2 noiseScale) {
    float3 rv = gNoise.Sample(gPointWrap, uv * noiseScale).xyz * 2.0 - 1.0;
    float3 t = normalize(rv - viewNrm * dot(rv, viewNrm));
    float3x3 tbn = float3x3(t, cross(viewNrm, t), viewNrm);
    float occ = 0.0;
    [unroll]
    for (int i = 0; i < 48; ++i) {
        float3 sp = viewPos + mul(kSsaoKernelChunkPassShared[i], tbn) * 1.0;
        float4 pp = mul(gProj, float4(sp, 1.0));
        float2 suv = pp.xy / pp.w * float2(0.5, -0.5) + 0.5;
        float d = gLinearDepth.SampleLevel(gPointClamp, suv, 0);
        occ += (d <= sp.z - 0.02 ? 1.0 : 0.0) * smoothstep(0.0, 1.0, 0.75 / abs(viewPos.z - d));
    }
    return 1.0 - occ / 48.0;
}

