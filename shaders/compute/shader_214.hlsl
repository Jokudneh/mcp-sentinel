// compute/shader_214.hlsl -- ath shader 41.30-beta
#include "/Engine/Global/common.ush"
#define TILE_ChunkCull 8
groupshared uint gMinZChunkCull, gMaxZChunkCull, gCountChunkCull;
groupshared uint gListChunkCull[128];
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
        if (slot < 128) gListChunkCull[slot] = i;
    }
    GroupMemoryBarrierWithGroupSync();
    if (gi == 0) {
        uint tileIdx = gid.y * gTilesX + gid.x;
        gTileCounts[tileIdx] = min(gCountChunkCull, 128u);
    }
    for (uint j = gi; j < min(gCountChunkCull, 128u); j += TILE_ChunkCull * TILE_ChunkCull)
        gTileLights[(gid.y * gTilesX + gid.x) * 128 + j] = gListChunkCull[j];
}

static const float2 kPoissonE6B8[32] = {
    float2(0.99259, 0.06483), float2(-0.74131, 0.15101), float2(-0.65701, 0.21426),
    float2(-0.59409, -0.66442), float2(0.32256, 0.52568), float2(0.52085, 0.85296),
    float2(-0.61027, -0.28554), float2(-0.43651, -0.32945), float2(-0.17152, 0.12498),
    float2(-0.43439, 0.00724), float2(0.14521, -0.02869), float2(-0.69962, -0.14563),
    float2(-0.39704, -0.85368), float2(-0.01509, 0.29765), float2(0.18144, -0.26694),
    float2(-0.71878, -0.09966), float2(0.18724, 0.37750), float2(-0.19688, -0.77582),
    float2(-0.03557, -0.09436), float2(-0.33248, -0.53593), float2(0.67491, -0.54083),
    float2(0.81354, -0.11942), float2(0.60420, -0.01383), float2(0.28997, 0.07448),
    float2(-0.13846, -0.43805), float2(0.08615, 0.33244), float2(-0.20303, -0.54685),
    float2(0.58216, 0.60269), float2(0.61817, -0.40732), float2(-0.61228, 0.75936),
    float2(0.76267, -0.52491), float2(0.63135, 0.02732)
};

static const float2 kPoissonD985[96] = {
    float2(-0.70371, -0.57314), float2(-0.62531, -0.69670), float2(-0.10222, 0.10954),
    float2(0.47979, 0.65150), float2(-0.64951, 0.00467), float2(-0.16196, -0.93610),
    float2(-0.22420, -0.40838), float2(-0.51693, -0.19652), float2(-0.54119, 0.18434),
    float2(-0.71924, -0.06777), float2(0.16852, 0.35740), float2(0.79078, 0.24375),
    float2(0.78744, 0.29089), float2(0.09609, 0.63085), float2(0.78972, -0.46356),
    float2(-0.88715, -0.30408), float2(-0.65555, 0.04874), float2(-0.18605, 0.76041),
    float2(-0.02059, 0.89969), float2(-0.45930, 0.66565), float2(0.24166, -0.14379),
    float2(-0.56243, -0.23022), float2(-0.95073, -0.13451), float2(0.70964, 0.47630),
    float2(0.59930, 0.75173), float2(-0.16865, -0.52200), float2(0.44427, 0.23759),
    float2(0.83662, -0.50064), float2(0.71691, 0.24772), float2(0.33734, 0.46888),
    float2(-0.66167, -0.18609), float2(0.00496, -0.00093), float2(-0.43572, -0.08156),
    float2(-0.34481, 0.53354), float2(-0.69568, 0.00751), float2(0.40233, -0.18547),
    float2(-0.85669, -0.26921), float2(-0.38166, -0.62744), float2(-0.60663, 0.09168),
    float2(-0.65894, 0.68918), float2(0.96293, -0.13914), float2(0.08726, -0.33229),
    float2(0.90638, -0.37111), float2(-0.86309, 0.14964), float2(0.84227, -0.01566),
    float2(0.12727, -0.86406), float2(0.54421, -0.45099), float2(-0.72590, 0.35736),
    float2(-0.59044, -0.53028), float2(-0.08377, 0.63967), float2(-0.35942, 0.09994),
    float2(0.62060, 0.01519), float2(-0.12701, -0.67995), float2(-0.37763, -0.56548),
    float2(0.21429, -0.64820), float2(-0.21124, 0.44446), float2(0.27397, 0.51012),
    float2(0.78911, -0.11132), float2(-0.66907, 0.51538), float2(-0.07478, -0.57514),
    float2(-0.78593, -0.40716), float2(0.14566, 0.64315), float2(0.85852, 0.29763),
    float2(0.03177, 0.18315), float2(0.32989, 0.38505), float2(0.98528, -0.09436),
    float2(-0.40347, 0.39938), float2(0.30290, 0.72423), float2(0.20527, 0.52092),
    float2(-0.14210, 0.54605), float2(0.34282, -0.83585), float2(-0.74158, 0.42402),
    float2(0.77083, 0.48300), float2(0.30985, 0.15603), float2(-0.34844, -0.78816),
    float2(0.38948, -0.26765), float2(0.02251, 0.02991), float2(-0.56361, 0.47760),
    float2(0.37575, 0.03656), float2(-0.44005, -0.60209), float2(0.92975, 0.00288),
    float2(-0.82931, 0.36147), float2(0.64656, -0.68176), float2(-0.29106, 0.80618),
    float2(-0.84581, 0.18929), float2(0.03744, 0.95657), float2(-0.56903, 0.33329),
    float2(-0.21804, -0.28340), float2(0.02367, 0.90058), float2(-0.19923, 0.47025),
    float2(-0.63967, 0.31907), float2(-0.29297, -0.48743), float2(-0.07061, -0.36440),
    float2(0.64738, 0.26775), float2(0.36558, -0.34035), float2(-0.26611, -0.11440)
};

static const float3 kSsaoKernelShardPassSparse[48] = {
    float3(-0.06841, -0.07270, 0.00581),
    float3(0.05157, 0.03871, 0.07694),
    float3(0.07853, -0.05711, 0.02979),
    float3(-0.10278, -0.00076, 0.01232),
    float3(-0.06985, -0.04852, 0.06369),
    float3(0.05311, 0.06254, 0.07292),
    float3(0.02436, 0.04069, 0.10374),
    float3(-0.11212, -0.03971, 0.00686),
    float3(-0.08626, 0.02777, 0.08610),
    float3(0.09368, 0.06153, 0.06904),
    float3(0.10096, -0.09425, 0.01618),
    float3(-0.04203, 0.12690, 0.06179),
    float3(-0.11996, 0.06294, 0.07786),
    float3(-0.09946, 0.06790, 0.11427),
    float3(-0.10301, -0.04079, 0.13747),
    float3(0.14475, -0.04282, 0.11188),
    float3(0.15866, -0.05159, 0.11030),
    float3(-0.08189, -0.13705, 0.14083),
    float3(0.01623, 0.22009, 0.05125),
    float3(0.16744, -0.17280, 0.01392),
    float3(-0.23789, 0.08513, 0.04270),
    float3(-0.14821, 0.05122, 0.22258),
    float3(0.21115, -0.09668, 0.17212),
    float3(-0.06987, 0.13543, 0.26609),
    float3(0.14791, -0.22371, 0.18359),
    float3(-0.18011, -0.25933, 0.13690),
    float3(0.19209, 0.23798, 0.19750),
    float3(-0.08551, 0.11767, 0.35621),
    float3(-0.28796, 0.23580, 0.16284),
    float3(-0.35993, 0.04030, 0.22903),
    float3(-0.02997, -0.44678, 0.05829),
    float3(0.28546, -0.05934, 0.37548),
    float3(0.12000, -0.40649, 0.26526),
    float3(0.39011, 0.23201, 0.26461),
    float3(-0.29561, 0.40355, 0.23234),
    float3(0.25825, 0.49736, 0.14361),
    float3(0.44588, 0.40682, 0.05686),
    float3(0.33076, 0.18037, 0.51087),
    float3(-0.39911, 0.06683, 0.52652),
    float3(-0.35239, 0.28161, 0.52759),
    float3(-0.18257, -0.57083, 0.40798),
    float3(-0.39837, 0.18531, 0.61601),
    float3(0.19794, -0.60834, 0.46191),
    float3(-0.39972, -0.33683, 0.63473),
    float3(-0.61836, -0.41562, 0.42196),
    float3(0.60615, -0.03233, 0.65226),
    float3(-0.64385, -0.65050, 0.14430),
    float3(-0.02137, 0.70779, 0.65249)
};
float SsaoShardPassSparse(float2 uv, float3 viewPos, float3 viewNrm, float2 noiseScale) {
    float3 rv = gNoise.Sample(gPointWrap, uv * noiseScale).xyz * 2.0 - 1.0;
    float3 t = normalize(rv - viewNrm * dot(rv, viewNrm));
    float3x3 tbn = float3x3(t, cross(viewNrm, t), viewNrm);
    float occ = 0.0;
    [unroll]
    for (int i = 0; i < 48; ++i) {
        float3 sp = viewPos + mul(kSsaoKernelShardPassSparse[i], tbn) * 0.5;
        float4 pp = mul(gProj, float4(sp, 1.0));
        float2 suv = pp.xy / pp.w * float2(0.5, -0.5) + 0.5;
        float d = gLinearDepth.SampleLevel(gPointClamp, suv, 0);
        occ += (d <= sp.z - 0.04 ? 1.0 : 0.0) * smoothstep(0.0, 1.0, 1.0 / abs(viewPos.z - d));
    }
    return 1.0 - occ / 48.0;
}

float3 KarisPixelPassFast(float3 c) { return c / (1.0 + dot(c, float3(0.2126, 0.7152, 0.0722))); }
float3 DownPixelPassFast(Texture2D src, SamplerState s, float2 uv, float2 texel) {
    float3 a = src.Sample(s, uv + texel * float2(-2, -2)).rgb, b = src.Sample(s, uv + texel * float2(0, -2)).rgb, c = src.Sample(s, uv + texel * float2(2, -2)).rgb;
    float3 d = src.Sample(s, uv + texel * float2(-1, -1)).rgb, e = src.Sample(s, uv + texel * float2(1, -1)).rgb;
    float3 f = src.Sample(s, uv + texel * float2(-2, 0)).rgb, g = src.Sample(s, uv).rgb, h = src.Sample(s, uv + texel * float2(2, 0)).rgb;
    float3 i = src.Sample(s, uv + texel * float2(-1, 1)).rgb, j = src.Sample(s, uv + texel * float2(1, 1)).rgb;
    float3 k = src.Sample(s, uv + texel * float2(-2, 2)).rgb, l = src.Sample(s, uv + texel * float2(0, 2)).rgb, m = src.Sample(s, uv + texel * float2(2, 2)).rgb;
    float3 g0 = KarisPixelPassFast((a + b + f + g) * 0.25), g1 = KarisPixelPassFast((b + c + g + h) * 0.25), g2 = KarisPixelPassFast((f + g + k + l) * 0.25), g3 = KarisPixelPassFast((g + h + l + m) * 0.25), g4 = KarisPixelPassFast((d + e + i + j) * 0.25);
    return g0 * 0.125 + g1 * 0.125 + g2 * 0.125 + g3 * 0.125 + g4 * 0.5;
}
float3 UpPixelPassFast(Texture2D src, SamplerState s, float2 uv, float2 texel, float radius) {
    float4 o = texel.xyxy * float4(1, 1, -1, 0) * radius;
    float3 sum = src.Sample(s, uv - o.xy).rgb + 2 * src.Sample(s, uv - o.wy).rgb + src.Sample(s, uv + o.zy).rgb;
    sum += 2 * src.Sample(s, uv - o.xw).rgb + 4 * src.Sample(s, uv).rgb + 2 * src.Sample(s, uv + o.xw).rgb;
    sum += src.Sample(s, uv - o.zy).rgb + 2 * src.Sample(s, uv + o.wy).rgb + src.Sample(s, uv + o.xy).rgb;
    return sum * (1.0 / 16.0);
}

static const float3 kSsaoKernelSpanPassLite[64] = {
    float3(-0.04377, 0.08050, 0.04005),
    float3(0.07126, 0.05407, 0.04520),
    float3(-0.09154, 0.03459, 0.02452),
    float3(0.06841, -0.02067, 0.07275),
    float3(-0.05197, 0.08152, 0.03700),
    float3(0.04386, -0.07398, 0.06109),
    float3(-0.01889, -0.08584, 0.06261),
    float3(-0.08098, 0.04522, 0.06055),
    float3(-0.06146, -0.06468, 0.07106),
    float3(-0.07414, -0.07416, 0.05366),
    float3(-0.09877, -0.06356, 0.03289),
    float3(-0.03146, 0.07413, 0.09767),
    float3(0.04270, 0.09723, 0.07779),
    float3(0.08690, -0.08201, 0.06730),
    float3(0.06895, 0.07185, 0.10272),
    float3(0.00320, 0.07364, 0.13000),
    float3(-0.05625, -0.07627, 0.12423),
    float3(-0.02268, 0.15815, 0.03473),
    float3(0.03913, -0.11801, 0.11768),
    float3(0.07217, -0.00049, 0.16416),
    float3(0.07910, -0.16520, 0.04190),
    float3(-0.01134, -0.16020, 0.11391),
    float3(-0.13119, 0.13976, 0.07639),
    float3(0.13196, -0.08324, 0.14972),
    float3(0.08768, 0.11792, 0.17245),
    float3(0.15523, -0.13996, 0.11242),
    float3(0.06076, -0.07664, 0.22848),
    float3(0.22982, 0.10495, 0.06214),
    float3(-0.15008, -0.22508, 0.03073),
    float3(-0.18789, -0.10775, 0.18492),
    float3(0.17039, -0.09614, 0.22446),
    float3(-0.13775, 0.15419, 0.23253),
    float3(-0.23196, 0.06994, 0.21663),
    float3(0.09444, -0.28257, 0.16233),
    float3(0.25562, 0.19706, 0.14541),
    float3(0.19283, 0.18301, 0.25614),
    float3(-0.22337, 0.30116, 0.08632),
    float3(0.03310, -0.38111, 0.11961),
    float3(0.26777, 0.17424, 0.26845),
    float3(0.03941, -0.18391, 0.39135),
    float3(0.35674, -0.27484, 0.03330),
    float3(0.21189, 0.22667, 0.35216),
    float3(-0.26870, -0.29082, 0.28456),
    float3(-0.13715, 0.47235, 0.11997),
    float3(0.05505, 0.38358, 0.35478),
    float3(0.47466, 0.24779, 0.10132),
    float3(-0.04426, -0.36010, 0.43305),
    float3(-0.09579, -0.54874, 0.17993),
    float3(0.48322, -0.35461, 0.09102),
    float3(0.38960, -0.25770, 0.41909),
    float3(-0.24719, -0.59390, 0.08829),
    float3(-0.38530, 0.26985, 0.47921),
    float3(0.40897, 0.39448, 0.39870),
    float3(0.47344, 0.13607, 0.52128),
    float3(0.65964, -0.14166, 0.30575),
    float3(0.10312, -0.21780, 0.72571),
    float3(0.33815, -0.32962, 0.63216),
    float3(0.05547, -0.57565, 0.57269),
    float3(0.33937, -0.70641, 0.30000),
    float3(-0.29527, -0.37728, 0.72005),
    float3(-0.29441, 0.67399, 0.50297),
    float3(-0.77123, -0.29047, 0.40353),
    float3(0.77556, -0.48682, 0.23202),
    float3(-0.51041, 0.66040, 0.49833)
};
float SsaoSpanPassLite(float2 uv, float3 viewPos, float3 viewNrm, float2 noiseScale) {
    float3 rv = gNoise.Sample(gPointWrap, uv * noiseScale).xyz * 2.0 - 1.0;
    float3 t = normalize(rv - viewNrm * dot(rv, viewNrm));
    float3x3 tbn = float3x3(t, cross(viewNrm, t), viewNrm);
    float occ = 0.0;
    [unroll]
    for (int i = 0; i < 64; ++i) {
        float3 sp = viewPos + mul(kSsaoKernelSpanPassLite[i], tbn) * 1.0;
        float4 pp = mul(gProj, float4(sp, 1.0));
        float2 suv = pp.xy / pp.w * float2(0.5, -0.5) + 0.5;
        float d = gLinearDepth.SampleLevel(gPointClamp, suv, 0);
        occ += (d <= sp.z - 0.04 ? 1.0 : 0.0) * smoothstep(0.0, 1.0, 0.5 / abs(viewPos.z - d));
    }
    return 1.0 - occ / 64.0;
}

static const float2 kPoisson1383[48] = {
    float2(0.50605, 0.19574), float2(0.19615, 0.01416), float2(-0.86105, 0.44903),
    float2(-0.22265, -0.59440), float2(0.57881, 0.03489), float2(0.13351, -0.68481),
    float2(0.70384, -0.38006), float2(0.08554, 0.38190), float2(0.46524, -0.00733),
    float2(-0.21309, -0.61116), float2(0.18655, 0.73039), float2(0.55155, 0.49390),
    float2(-0.04488, 0.24248), float2(-0.19300, 0.17362), float2(-0.03176, -0.07721),
    float2(0.93978, 0.07612), float2(0.30885, -0.21035), float2(-0.73103, 0.18494),
    float2(0.77125, 0.37341), float2(-0.56399, -0.20926), float2(-0.50968, -0.53213),
    float2(0.65831, 0.55383), float2(0.85515, -0.02302), float2(-0.47492, 0.75801),
    float2(0.36791, -0.81221), float2(-0.83389, 0.47115), float2(0.29550, 0.35471),
    float2(-0.26719, -0.46851), float2(-0.31701, -0.33249), float2(-0.68782, -0.05700),
    float2(0.26928, -0.74429), float2(0.03194, 0.78810), float2(-0.29802, -0.05002),
    float2(-0.12511, -0.98904), float2(-0.59642, 0.25673), float2(-0.04341, 0.30352),
    float2(0.56028, 0.69085), float2(-0.78883, -0.23996), float2(0.16058, -0.00203),
    float2(-0.84249, 0.01740), float2(0.48925, -0.17152), float2(-0.35213, -0.74634),
    float2(0.84645, 0.04539), float2(0.00382, -0.35836), float2(0.11490, -0.30087),
    float2(-0.28885, -0.42697), float2(0.11633, 0.51364), float2(0.89009, -0.41779)
};

#define TILE_CursorCullLinear 32
groupshared uint gMinZCursorCullLinear, gMaxZCursorCullLinear, gCountCursorCullLinear;
groupshared uint gListCursorCullLinear[128];
[numthreads(TILE_CursorCullLinear, TILE_CursorCullLinear, 1)]
void MainCursorCullLinear(uint3 gid : SV_GroupID, uint3 tid : SV_GroupThreadID, uint gi : SV_GroupIndex) {
    if (gi == 0) { gMinZCursorCullLinear = 0x7F7FFFFF; gMaxZCursorCullLinear = 0; gCountCursorCullLinear = 0; }
    GroupMemoryBarrierWithGroupSync();
    uint2 px = gid.xy * TILE_CursorCullLinear + tid.xy;
    float z = gDepth.Load(int3(px, 0));
    InterlockedMin(gMinZCursorCullLinear, asuint(z));
    InterlockedMax(gMaxZCursorCullLinear, asuint(z));
    GroupMemoryBarrierWithGroupSync();
    float zmin = asfloat(gMinZCursorCullLinear), zmax = asfloat(gMaxZCursorCullLinear);
    for (uint i = gi; i < gLightCount; i += TILE_CursorCullLinear * TILE_CursorCullLinear) {
        Light l = gLights[i];
        float dz = l.viewPos.z;
        if (dz + l.radius < zmin || dz - l.radius > zmax) continue;
        uint slot;
        InterlockedAdd(gCountCursorCullLinear, 1, slot);
        if (slot < 128) gListCursorCullLinear[slot] = i;
    }
    GroupMemoryBarrierWithGroupSync();
    if (gi == 0) {
        uint tileIdx = gid.y * gTilesX + gid.x;
        gTileCounts[tileIdx] = min(gCountCursorCullLinear, 128u);
    }
    for (uint j = gi; j < min(gCountCursorCullLinear, 128u); j += TILE_CursorCullLinear * TILE_CursorCullLinear)
        gTileLights[(gid.y * gTilesX + gid.x) * 128 + j] = gListCursorCullLinear[j];
}

#define TILE_CellCull 16
groupshared uint gMinZCellCull, gMaxZCellCull, gCountCellCull;
groupshared uint gListCellCull[128];
[numthreads(TILE_CellCull, TILE_CellCull, 1)]
void MainCellCull(uint3 gid : SV_GroupID, uint3 tid : SV_GroupThreadID, uint gi : SV_GroupIndex) {
    if (gi == 0) { gMinZCellCull = 0x7F7FFFFF; gMaxZCellCull = 0; gCountCellCull = 0; }
    GroupMemoryBarrierWithGroupSync();
    uint2 px = gid.xy * TILE_CellCull + tid.xy;
    float z = gDepth.Load(int3(px, 0));
    InterlockedMin(gMinZCellCull, asuint(z));
    InterlockedMax(gMaxZCellCull, asuint(z));
    GroupMemoryBarrierWithGroupSync();
    float zmin = asfloat(gMinZCellCull), zmax = asfloat(gMaxZCellCull);
    for (uint i = gi; i < gLightCount; i += TILE_CellCull * TILE_CellCull) {
        Light l = gLights[i];
        float dz = l.viewPos.z;
        if (dz + l.radius < zmin || dz - l.radius > zmax) continue;
        uint slot;
        InterlockedAdd(gCountCellCull, 1, slot);
        if (slot < 128) gListCellCull[slot] = i;
    }
    GroupMemoryBarrierWithGroupSync();
    if (gi == 0) {
        uint tileIdx = gid.y * gTilesX + gid.x;
        gTileCounts[tileIdx] = min(gCountCellCull, 128u);
    }
    for (uint j = gi; j < min(gCountCellCull, 128u); j += TILE_CellCull * TILE_CellCull)
        gTileLights[(gid.y * gTilesX + gid.x) * 128 + j] = gListCellCull[j];
}

#define TILE_ShardCullLinear 16
groupshared uint gMinZShardCullLinear, gMaxZShardCullLinear, gCountShardCullLinear;
groupshared uint gListShardCullLinear[512];
[numthreads(TILE_ShardCullLinear, TILE_ShardCullLinear, 1)]
void MainShardCullLinear(uint3 gid : SV_GroupID, uint3 tid : SV_GroupThreadID, uint gi : SV_GroupIndex) {
    if (gi == 0) { gMinZShardCullLinear = 0x7F7FFFFF; gMaxZShardCullLinear = 0; gCountShardCullLinear = 0; }
    GroupMemoryBarrierWithGroupSync();
    uint2 px = gid.xy * TILE_ShardCullLinear + tid.xy;
    float z = gDepth.Load(int3(px, 0));
    InterlockedMin(gMinZShardCullLinear, asuint(z));
    InterlockedMax(gMaxZShardCullLinear, asuint(z));
    GroupMemoryBarrierWithGroupSync();
    float zmin = asfloat(gMinZShardCullLinear), zmax = asfloat(gMaxZShardCullLinear);
    for (uint i = gi; i < gLightCount; i += TILE_ShardCullLinear * TILE_ShardCullLinear) {
        Light l = gLights[i];
        float dz = l.viewPos.z;
        if (dz + l.radius < zmin || dz - l.radius > zmax) continue;
        uint slot;
        InterlockedAdd(gCountShardCullLinear, 1, slot);
        if (slot < 512) gListShardCullLinear[slot] = i;
    }
    GroupMemoryBarrierWithGroupSync();
    if (gi == 0) {
        uint tileIdx = gid.y * gTilesX + gid.x;
        gTileCounts[tileIdx] = min(gCountShardCullLinear, 512u);
    }
    for (uint j = gi; j < min(gCountShardCullLinear, 512u); j += TILE_ShardCullLinear * TILE_ShardCullLinear)
        gTileLights[(gid.y * gTilesX + gid.x) * 512 + j] = gListShardCullLinear[j];
}

static const float3 kSsaoKernelSocketPass[64] = {
    float3(0.09624, 0.02069, 0.01759),
    float3(-0.04906, -0.07774, 0.03991),
    float3(-0.08170, 0.01579, 0.05703),
    float3(-0.02433, -0.08567, 0.04969),
    float3(-0.02212, 0.08086, 0.06072),
    float3(-0.01470, 0.10361, 0.01331),
    float3(0.05410, 0.02441, 0.09012),
    float3(0.07427, -0.07536, 0.03279),
    float3(-0.08170, -0.03214, 0.07281),
    float3(0.06974, 0.09447, 0.00938),
    float3(0.03600, -0.10786, 0.04413),
    float3(0.07433, 0.08993, 0.04911),
    float3(-0.05870, 0.08190, 0.08471),
    float3(0.06379, -0.11583, 0.03632),
    float3(-0.11952, 0.02639, 0.07407),
    float3(0.13257, 0.06730, 0.01506),
    float3(-0.11509, -0.07562, 0.07383),
    float3(-0.07628, -0.13533, 0.05099),
    float3(0.16513, -0.04166, 0.01739),
    float3(0.13735, -0.07707, 0.08574),
    float3(-0.14938, -0.10619, 0.04136),
    float3(-0.08273, -0.04853, 0.17196),
    float3(-0.07571, -0.14828, 0.12190),
    float3(0.17866, -0.08748, 0.08477),
    float3(-0.02071, -0.22034, 0.04851),
    float3(0.14657, -0.11800, 0.14462),
    float3(0.10817, 0.14216, 0.17280),
    float3(0.17605, -0.14899, 0.12042),
    float3(-0.08401, 0.10469, 0.23688),
    float3(-0.09513, 0.25021, 0.09721),
    float3(0.19118, -0.22403, 0.04380),
    float3(0.20384, 0.18455, 0.14564),
    float3(-0.08404, 0.29552, 0.10597),
    float3(-0.20563, 0.19084, 0.19082),
    float3(0.16768, -0.15036, 0.27312),
    float3(0.24559, 0.10842, 0.25340),
    float3(0.31973, 0.02823, 0.21218),
    float3(-0.35316, -0.13822, 0.12969),
    float3(0.18039, -0.29987, 0.22730),
    float3(-0.31717, -0.12886, 0.26708),
    float3(-0.08145, 0.23568, 0.37647),
    float3(0.13064, 0.40677, 0.19434),
    float3(-0.21207, 0.42647, 0.10442),
    float3(0.02593, -0.31537, 0.39520),
    float3(-0.45435, 0.22578, 0.13649),
    float3(-0.23040, -0.42279, 0.25520),
    float3(-0.21670, 0.36892, 0.36891),
    float3(-0.51062, -0.27225, 0.08839),
    float3(0.28546, -0.33996, 0.41289),
    float3(-0.02375, -0.44412, 0.44275),
    float3(-0.54533, -0.33439, 0.11141),
    float3(-0.38949, 0.51877, 0.17351),
    float3(0.18966, 0.34276, 0.57304),
    float3(-0.47256, -0.25450, 0.47572),
    float3(-0.42252, -0.02730, 0.60778),
    float3(-0.37094, 0.06301, 0.66570),
    float3(0.31834, 0.57664, 0.43447),
    float3(-0.62591, -0.49529, 0.15917),
    float3(0.59570, -0.58088, 0.10915),
    float3(-0.61345, 0.55122, 0.26045),
    float3(0.01273, -0.44851, 0.76979),
    float3(-0.61751, 0.09648, 0.67184),
    float3(-0.04077, 0.79843, 0.50316),
    float3(0.66059, 0.59824, 0.38821)
};
float SsaoSocketPass(float2 uv, float3 viewPos, float3 viewNrm, float2 noiseScale) {
    float3 rv = gNoise.Sample(gPointWrap, uv * noiseScale).xyz * 2.0 - 1.0;
    float3 t = normalize(rv - viewNrm * dot(rv, viewNrm));
    float3x3 tbn = float3x3(t, cross(viewNrm, t), viewNrm);
    float occ = 0.0;
    [unroll]
    for (int i = 0; i < 64; ++i) {
        float3 sp = viewPos + mul(kSsaoKernelSocketPass[i], tbn) * 0.4;
        float4 pp = mul(gProj, float4(sp, 1.0));
        float2 suv = pp.xy / pp.w * float2(0.5, -0.5) + 0.5;
        float d = gLinearDepth.SampleLevel(gPointClamp, suv, 0);
        occ += (d <= sp.z - 0.025 ? 1.0 : 0.0) * smoothstep(0.0, 1.0, 1.0 / abs(viewPos.z - d));
    }
    return 1.0 - occ / 64.0;
}

