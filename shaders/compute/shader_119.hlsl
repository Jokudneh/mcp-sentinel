// compute/shader_119.hlsl -- ath shader 41.30-beta
#include "/Engine/Global/common.ush"
static const float3 kSsaoKernelTilePassLocal[16] = {
    float3(-0.06559, -0.04111, 0.06331),
    float3(0.09049, -0.02304, 0.04467),
    float3(-0.05356, -0.09147, 0.04214),
    float3(0.07535, 0.04142, 0.09968),
    float3(-0.07921, 0.06923, 0.11553),
    float3(-0.04858, -0.14315, 0.11158),
    float3(-0.00487, 0.19649, 0.11269),
    float3(0.03275, 0.24474, 0.11471),
    float3(-0.19327, -0.15541, 0.21005),
    float3(0.10819, 0.29508, 0.22196),
    float3(0.28274, 0.34349, 0.07735),
    float3(0.34475, -0.39540, 0.02891),
    float3(-0.30747, 0.04195, 0.52081),
    float3(-0.27934, -0.11801, 0.62440),
    float3(-0.54005, -0.35943, 0.44919),
    float3(0.65646, -0.52531, 0.29500)
};
float SsaoTilePassLocal(float2 uv, float3 viewPos, float3 viewNrm, float2 noiseScale) {
    float3 rv = gNoise.Sample(gPointWrap, uv * noiseScale).xyz * 2.0 - 1.0;
    float3 t = normalize(rv - viewNrm * dot(rv, viewNrm));
    float3x3 tbn = float3x3(t, cross(viewNrm, t), viewNrm);
    float occ = 0.0;
    [unroll]
    for (int i = 0; i < 16; ++i) {
        float3 sp = viewPos + mul(kSsaoKernelTilePassLocal[i], tbn) * 0.75;
        float4 pp = mul(gProj, float4(sp, 1.0));
        float2 suv = pp.xy / pp.w * float2(0.5, -0.5) + 0.5;
        float d = gLinearDepth.SampleLevel(gPointClamp, suv, 0);
        occ += (d <= sp.z - 0.02 ? 1.0 : 0.0) * smoothstep(0.0, 1.0, 1.0 / abs(viewPos.z - d));
    }
    return 1.0 - occ / 16.0;
}

#define TILE_BoneCull 32
groupshared uint gMinZBoneCull, gMaxZBoneCull, gCountBoneCull;
groupshared uint gListBoneCull[512];
[numthreads(TILE_BoneCull, TILE_BoneCull, 1)]
void MainBoneCull(uint3 gid : SV_GroupID, uint3 tid : SV_GroupThreadID, uint gi : SV_GroupIndex) {
    if (gi == 0) { gMinZBoneCull = 0x7F7FFFFF; gMaxZBoneCull = 0; gCountBoneCull = 0; }
    GroupMemoryBarrierWithGroupSync();
    uint2 px = gid.xy * TILE_BoneCull + tid.xy;
    float z = gDepth.Load(int3(px, 0));
    InterlockedMin(gMinZBoneCull, asuint(z));
    InterlockedMax(gMaxZBoneCull, asuint(z));
    GroupMemoryBarrierWithGroupSync();
    float zmin = asfloat(gMinZBoneCull), zmax = asfloat(gMaxZBoneCull);
    for (uint i = gi; i < gLightCount; i += TILE_BoneCull * TILE_BoneCull) {
        Light l = gLights[i];
        float dz = l.viewPos.z;
        if (dz + l.radius < zmin || dz - l.radius > zmax) continue;
        uint slot;
        InterlockedAdd(gCountBoneCull, 1, slot);
        if (slot < 512) gListBoneCull[slot] = i;
    }
    GroupMemoryBarrierWithGroupSync();
    if (gi == 0) {
        uint tileIdx = gid.y * gTilesX + gid.x;
        gTileCounts[tileIdx] = min(gCountBoneCull, 512u);
    }
    for (uint j = gi; j < min(gCountBoneCull, 512u); j += TILE_BoneCull * TILE_BoneCull)
        gTileLights[(gid.y * gTilesX + gid.x) * 512 + j] = gListBoneCull[j];
}

static const float3 kSsaoKernelTilePassSparse[64] = {
    float3(-0.05038, 0.08474, 0.01677),
    float3(-0.07132, 0.03667, 0.06010),
    float3(0.07937, 0.04839, 0.03918),
    float3(-0.06004, -0.04150, 0.07122),
    float3(0.02647, -0.06394, 0.07699),
    float3(-0.05802, 0.02744, 0.08373),
    float3(-0.10303, -0.02764, 0.01632),
    float3(0.04315, -0.04950, 0.08920),
    float3(-0.07865, 0.01402, 0.08141),
    float3(-0.10535, -0.00865, 0.05199),
    float3(-0.02964, -0.11070, 0.04177),
    float3(0.08611, 0.08624, 0.03424),
    float3(-0.08742, 0.08473, 0.05008),
    float3(-0.13620, 0.01253, 0.00987),
    float3(0.12637, -0.06588, 0.01260),
    float3(-0.10898, 0.02041, 0.10019),
    float3(0.08965, 0.12300, 0.03535),
    float3(-0.07656, -0.09864, 0.10555),
    float3(0.11164, -0.05405, 0.11799),
    float3(0.11352, -0.01864, 0.13756),
    float3(0.11367, 0.07846, 0.12738),
    float3(-0.12716, -0.13767, 0.06039),
    float3(-0.11070, -0.15406, 0.08118),
    float3(-0.11163, 0.08741, 0.16327),
    float3(0.17521, -0.13876, 0.03712),
    float3(0.20079, 0.10069, 0.07663),
    float3(-0.02445, -0.18340, 0.16594),
    float3(0.21159, -0.01482, 0.15068),
    float3(0.15955, 0.08235, 0.20467),
    float3(-0.15412, 0.09679, 0.21905),
    float3(-0.19324, -0.20530, 0.09574),
    float3(-0.27186, -0.11744, 0.09550),
    float3(-0.03669, 0.26160, 0.18932),
    float3(0.33320, -0.05972, 0.02286),
    float3(-0.04032, 0.34456, 0.07050),
    float3(0.30000, -0.21188, 0.03733),
    float3(-0.18724, -0.29393, 0.16307),
    float3(-0.24225, -0.11634, 0.29737),
    float3(-0.02903, 0.06390, 0.41134),
    float3(-0.22577, -0.09857, 0.35755),
    float3(0.28803, -0.33987, 0.07374),
    float3(0.19746, 0.21112, 0.36978),
    float3(-0.44208, -0.00243, 0.20569),
    float3(0.01683, 0.34149, 0.37339),
    float3(0.42989, -0.10206, 0.28428),
    float3(0.24291, -0.15983, 0.46089),
    float3(0.28616, 0.19398, 0.44681),
    float3(0.01914, -0.46678, 0.35273),
    float3(0.28073, -0.11843, 0.52412),
    float3(-0.29495, -0.32806, 0.44633),
    float3(-0.05269, 0.45157, 0.46359),
    float3(-0.50964, -0.06611, 0.43223),
    float3(-0.29421, 0.32928, 0.53558),
    float3(0.48881, -0.43119, 0.29922),
    float3(-0.17694, 0.61705, 0.36961),
    float3(0.63193, -0.40907, 0.13436),
    float3(-0.75098, -0.05558, 0.23570),
    float3(-0.57280, 0.34747, 0.46215),
    float3(-0.47286, -0.57121, 0.39283),
    float3(0.05421, -0.65566, 0.56140),
    float3(0.26965, -0.68778, 0.49815),
    float3(-0.05890, 0.62818, 0.66627),
    float3(-0.68609, 0.15801, 0.62979),
    float3(-0.25164, -0.84416, 0.41115)
};
float SsaoTilePassSparse(float2 uv, float3 viewPos, float3 viewNrm, float2 noiseScale) {
    float3 rv = gNoise.Sample(gPointWrap, uv * noiseScale).xyz * 2.0 - 1.0;
    float3 t = normalize(rv - viewNrm * dot(rv, viewNrm));
    float3x3 tbn = float3x3(t, cross(viewNrm, t), viewNrm);
    float occ = 0.0;
    [unroll]
    for (int i = 0; i < 64; ++i) {
        float3 sp = viewPos + mul(kSsaoKernelTilePassSparse[i], tbn) * 0.5;
        float4 pp = mul(gProj, float4(sp, 1.0));
        float2 suv = pp.xy / pp.w * float2(0.5, -0.5) + 0.5;
        float d = gLinearDepth.SampleLevel(gPointClamp, suv, 0);
        occ += (d <= sp.z - 0.025 ? 1.0 : 0.0) * smoothstep(0.0, 1.0, 1.0 / abs(viewPos.z - d));
    }
    return 1.0 - occ / 64.0;
}

float3 KarisGlyphPassShared(float3 c) { return c / (1.0 + dot(c, float3(0.2126, 0.7152, 0.0722))); }
float3 DownGlyphPassShared(Texture2D src, SamplerState s, float2 uv, float2 texel) {
    float3 a = src.Sample(s, uv + texel * float2(-2, -2)).rgb, b = src.Sample(s, uv + texel * float2(0, -2)).rgb, c = src.Sample(s, uv + texel * float2(2, -2)).rgb;
    float3 d = src.Sample(s, uv + texel * float2(-1, -1)).rgb, e = src.Sample(s, uv + texel * float2(1, -1)).rgb;
    float3 f = src.Sample(s, uv + texel * float2(-2, 0)).rgb, g = src.Sample(s, uv).rgb, h = src.Sample(s, uv + texel * float2(2, 0)).rgb;
    float3 i = src.Sample(s, uv + texel * float2(-1, 1)).rgb, j = src.Sample(s, uv + texel * float2(1, 1)).rgb;
    float3 k = src.Sample(s, uv + texel * float2(-2, 2)).rgb, l = src.Sample(s, uv + texel * float2(0, 2)).rgb, m = src.Sample(s, uv + texel * float2(2, 2)).rgb;
    float3 g0 = KarisGlyphPassShared((a + b + f + g) * 0.25), g1 = KarisGlyphPassShared((b + c + g + h) * 0.25), g2 = KarisGlyphPassShared((f + g + k + l) * 0.25), g3 = KarisGlyphPassShared((g + h + l + m) * 0.25), g4 = KarisGlyphPassShared((d + e + i + j) * 0.25);
    return g0 * 0.125 + g1 * 0.125 + g2 * 0.125 + g3 * 0.125 + g4 * 0.5;
}
float3 UpGlyphPassShared(Texture2D src, SamplerState s, float2 uv, float2 texel, float radius) {
    float4 o = texel.xyxy * float4(1, 1, -1, 0) * radius;
    float3 sum = src.Sample(s, uv - o.xy).rgb + 2 * src.Sample(s, uv - o.wy).rgb + src.Sample(s, uv + o.zy).rgb;
    sum += 2 * src.Sample(s, uv - o.xw).rgb + 4 * src.Sample(s, uv).rgb + 2 * src.Sample(s, uv + o.xw).rgb;
    sum += src.Sample(s, uv - o.zy).rgb + 2 * src.Sample(s, uv + o.wy).rgb + src.Sample(s, uv + o.xy).rgb;
    return sum * (1.0 / 16.0);
}

float3 KarisIslandPass(float3 c) { return c / (1.0 + dot(c, float3(0.2126, 0.7152, 0.0722))); }
float3 DownIslandPass(Texture2D src, SamplerState s, float2 uv, float2 texel) {
    float3 a = src.Sample(s, uv + texel * float2(-2, -2)).rgb, b = src.Sample(s, uv + texel * float2(0, -2)).rgb, c = src.Sample(s, uv + texel * float2(2, -2)).rgb;
    float3 d = src.Sample(s, uv + texel * float2(-1, -1)).rgb, e = src.Sample(s, uv + texel * float2(1, -1)).rgb;
    float3 f = src.Sample(s, uv + texel * float2(-2, 0)).rgb, g = src.Sample(s, uv).rgb, h = src.Sample(s, uv + texel * float2(2, 0)).rgb;
    float3 i = src.Sample(s, uv + texel * float2(-1, 1)).rgb, j = src.Sample(s, uv + texel * float2(1, 1)).rgb;
    float3 k = src.Sample(s, uv + texel * float2(-2, 2)).rgb, l = src.Sample(s, uv + texel * float2(0, 2)).rgb, m = src.Sample(s, uv + texel * float2(2, 2)).rgb;
    float3 g0 = KarisIslandPass((a + b + f + g) * 0.25), g1 = KarisIslandPass((b + c + g + h) * 0.25), g2 = KarisIslandPass((f + g + k + l) * 0.25), g3 = KarisIslandPass((g + h + l + m) * 0.25), g4 = KarisIslandPass((d + e + i + j) * 0.25);
    return g0 * 0.125 + g1 * 0.125 + g2 * 0.125 + g3 * 0.125 + g4 * 0.5;
}
float3 UpIslandPass(Texture2D src, SamplerState s, float2 uv, float2 texel, float radius) {
    float4 o = texel.xyxy * float4(1, 1, -1, 0) * radius;
    float3 sum = src.Sample(s, uv - o.xy).rgb + 2 * src.Sample(s, uv - o.wy).rgb + src.Sample(s, uv + o.zy).rgb;
    sum += 2 * src.Sample(s, uv - o.xw).rgb + 4 * src.Sample(s, uv).rgb + 2 * src.Sample(s, uv + o.xw).rgb;
    sum += src.Sample(s, uv - o.zy).rgb + 2 * src.Sample(s, uv + o.wy).rgb + src.Sample(s, uv + o.xy).rgb;
    return sum * (1.0 / 16.0) * 1.02;
}

float3 KarisGlyphPass(float3 c) { return c / (1.0 + dot(c, float3(0.2126, 0.7152, 0.0722))); }
float3 DownGlyphPass(Texture2D src, SamplerState s, float2 uv, float2 texel) {
    float3 a = src.Sample(s, uv + texel * float2(-2, -2)).rgb, b = src.Sample(s, uv + texel * float2(0, -2)).rgb, c = src.Sample(s, uv + texel * float2(2, -2)).rgb;
    float3 d = src.Sample(s, uv + texel * float2(-1, -1)).rgb, e = src.Sample(s, uv + texel * float2(1, -1)).rgb;
    float3 f = src.Sample(s, uv + texel * float2(-2, 0)).rgb, g = src.Sample(s, uv).rgb, h = src.Sample(s, uv + texel * float2(2, 0)).rgb;
    float3 i = src.Sample(s, uv + texel * float2(-1, 1)).rgb, j = src.Sample(s, uv + texel * float2(1, 1)).rgb;
    float3 k = src.Sample(s, uv + texel * float2(-2, 2)).rgb, l = src.Sample(s, uv + texel * float2(0, 2)).rgb, m = src.Sample(s, uv + texel * float2(2, 2)).rgb;
    float3 g0 = KarisGlyphPass((a + b + f + g) * 0.25), g1 = KarisGlyphPass((b + c + g + h) * 0.25), g2 = KarisGlyphPass((f + g + k + l) * 0.25), g3 = KarisGlyphPass((g + h + l + m) * 0.25), g4 = KarisGlyphPass((d + e + i + j) * 0.25);
    return g0 * 0.125 + g1 * 0.125 + g2 * 0.125 + g3 * 0.125 + g4 * 0.5;
}
float3 UpGlyphPass(Texture2D src, SamplerState s, float2 uv, float2 texel, float radius) {
    float4 o = texel.xyxy * float4(1, 1, -1, 0) * radius;
    float3 sum = src.Sample(s, uv - o.xy).rgb + 2 * src.Sample(s, uv - o.wy).rgb + src.Sample(s, uv + o.zy).rgb;
    sum += 2 * src.Sample(s, uv - o.xw).rgb + 4 * src.Sample(s, uv).rgb + 2 * src.Sample(s, uv + o.xw).rgb;
    sum += src.Sample(s, uv - o.zy).rgb + 2 * src.Sample(s, uv + o.wy).rgb + src.Sample(s, uv + o.xy).rgb;
    return sum * (1.0 / 16.0);
}

