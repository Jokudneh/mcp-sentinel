// compute/shader_167.hlsl -- ath shader 41.30-beta
#include "/Engine/Global/common.ush"
float3 KarisRegionPassPacked(float3 c) { return c / (1.0 + dot(c, float3(0.2126, 0.7152, 0.0722))); }
float3 DownRegionPassPacked(Texture2D src, SamplerState s, float2 uv, float2 texel) {
    float3 a = src.Sample(s, uv + texel * float2(-2, -2)).rgb, b = src.Sample(s, uv + texel * float2(0, -2)).rgb, c = src.Sample(s, uv + texel * float2(2, -2)).rgb;
    float3 d = src.Sample(s, uv + texel * float2(-1, -1)).rgb, e = src.Sample(s, uv + texel * float2(1, -1)).rgb;
    float3 f = src.Sample(s, uv + texel * float2(-2, 0)).rgb, g = src.Sample(s, uv).rgb, h = src.Sample(s, uv + texel * float2(2, 0)).rgb;
    float3 i = src.Sample(s, uv + texel * float2(-1, 1)).rgb, j = src.Sample(s, uv + texel * float2(1, 1)).rgb;
    float3 k = src.Sample(s, uv + texel * float2(-2, 2)).rgb, l = src.Sample(s, uv + texel * float2(0, 2)).rgb, m = src.Sample(s, uv + texel * float2(2, 2)).rgb;
    float3 g0 = KarisRegionPassPacked((a + b + f + g) * 0.25), g1 = KarisRegionPassPacked((b + c + g + h) * 0.25), g2 = KarisRegionPassPacked((f + g + k + l) * 0.25), g3 = KarisRegionPassPacked((g + h + l + m) * 0.25), g4 = KarisRegionPassPacked((d + e + i + j) * 0.25);
    return g0 * 0.125 + g1 * 0.125 + g2 * 0.125 + g3 * 0.125 + g4 * 0.5;
}
float3 UpRegionPassPacked(Texture2D src, SamplerState s, float2 uv, float2 texel, float radius) {
    float4 o = texel.xyxy * float4(1, 1, -1, 0) * radius;
    float3 sum = src.Sample(s, uv - o.xy).rgb + 2 * src.Sample(s, uv - o.wy).rgb + src.Sample(s, uv + o.zy).rgb;
    sum += 2 * src.Sample(s, uv - o.xw).rgb + 4 * src.Sample(s, uv).rgb + 2 * src.Sample(s, uv + o.xw).rgb;
    sum += src.Sample(s, uv - o.zy).rgb + 2 * src.Sample(s, uv + o.wy).rgb + src.Sample(s, uv + o.xy).rgb;
    return sum * 0.0625;
}

static const float2 kPoissonAAF0[128] = {
    float2(0.11195, 0.69763), float2(-0.09129, -0.43186), float2(0.13080, -0.39484),
    float2(-0.85296, 0.16078), float2(-0.04671, 0.32109), float2(-0.69302, 0.65429),
    float2(-0.42377, -0.29096), float2(0.52032, -0.44724), float2(0.17337, 0.78593),
    float2(0.65384, 0.57076), float2(-0.42949, -0.20403), float2(-0.67687, 0.41818),
    float2(0.56461, 0.77708), float2(0.33067, -0.53026), float2(-0.19290, -0.02736),
    float2(-0.50031, -0.57030), float2(-0.13006, 0.08357), float2(0.34545, -0.33574),
    float2(0.48478, -0.36391), float2(0.21760, 0.90919), float2(0.18134, -0.88819),
    float2(0.49435, 0.73078), float2(-0.48036, -0.44306), float2(-0.55834, -0.06375),
    float2(0.42802, 0.14321), float2(-0.61943, 0.60642), float2(-0.96321, 0.17197),
    float2(-0.05548, 0.84998), float2(-0.13449, -0.56844), float2(0.66813, 0.17634),
    float2(-0.33956, 0.75396), float2(0.41103, -0.16912), float2(0.60064, 0.68485),
    float2(0.59040, -0.80188), float2(-0.29586, 0.80281), float2(0.69596, -0.50432),
    float2(0.85839, 0.42354), float2(-0.38777, 0.75184), float2(-0.74329, 0.21059),
    float2(0.49643, -0.10027), float2(0.59393, -0.59352), float2(0.94800, -0.03070),
    float2(-0.39385, 0.77734), float2(-0.18923, -0.88679), float2(0.55898, -0.80071),
    float2(-0.14905, -0.13738), float2(0.60954, -0.43272), float2(-0.44264, 0.86376),
    float2(0.66677, 0.31989), float2(0.45780, -0.63605), float2(-0.54725, 0.26288),
    float2(-0.39672, -0.00965), float2(-0.86785, -0.08981), float2(-0.87941, 0.07045),
    float2(0.15426, -0.21079), float2(-0.11556, 0.15782), float2(0.35869, -0.46674),
    float2(-0.68880, -0.31651), float2(0.22787, -0.35616), float2(-0.18342, -0.91005),
    float2(-0.12223, -0.26331), float2(0.84643, 0.04142), float2(-0.40633, 0.59195),
    float2(-0.58899, 0.80242), float2(0.51418, 0.71723), float2(0.49051, -0.62595),
    float2(-0.54381, -0.41560), float2(0.29235, -0.36949), float2(0.24779, 0.61157),
    float2(0.07958, 0.64319), float2(-0.05728, -0.74167), float2(-0.06512, 0.77102),
    float2(0.06984, 0.29174), float2(-0.82139, -0.08963), float2(0.77102, 0.54352),
    float2(-0.35896, -0.05623), float2(-0.16094, -0.89621), float2(-0.63739, 0.15487),
    float2(0.64028, 0.35810), float2(-0.42372, 0.76955), float2(0.91199, -0.36347),
    float2(-0.43364, 0.79568), float2(-0.26201, -0.19837), float2(-0.19171, 0.52074),
    float2(0.09145, 0.53576), float2(-0.62634, 0.00319), float2(0.18514, -0.77968),
    float2(-0.40076, -0.19585), float2(-0.27613, -0.33347), float2(-0.75722, 0.54631),
    float2(-0.21634, 0.35899), float2(0.32363, 0.46612), float2(-0.75292, -0.47040),
    float2(0.10180, 0.05607), float2(-0.43249, -0.18626), float2(0.29622, -0.13949),
    float2(0.84443, -0.17772), float2(0.09704, -0.38168), float2(0.55778, 0.01563),
    float2(-0.85186, 0.11625), float2(-0.90737, 0.21865), float2(0.79102, 0.43633),
    float2(0.91158, -0.16914), float2(0.58778, -0.32817), float2(-0.31306, -0.60157),
    float2(0.36202, -0.01017), float2(0.93067, 0.15544), float2(0.16528, 0.11911),
    float2(0.49112, -0.73702), float2(0.89085, 0.03539), float2(0.26042, 0.88902),
    float2(-0.41831, -0.03810), float2(-0.86357, -0.02979), float2(-0.41558, 0.26386),
    float2(0.29282, -0.05894), float2(0.81921, -0.15613), float2(-0.89729, 0.34328),
    float2(0.55101, -0.12460), float2(0.61948, 0.38188), float2(0.72458, 0.38836),
    float2(0.61716, 0.75239), float2(-0.11035, -0.41848), float2(0.25582, -0.37281),
    float2(0.76957, 0.45553), float2(0.12431, -0.43447), float2(-0.56644, -0.65346),
    float2(0.00733, -0.77367), float2(0.16341, -0.65492)
};

#define TILE_SocketCull 8
groupshared uint gMinZSocketCull, gMaxZSocketCull, gCountSocketCull;
groupshared uint gListSocketCull[512];
[numthreads(TILE_SocketCull, TILE_SocketCull, 1)]
void MainSocketCull(uint3 gid : SV_GroupID, uint3 tid : SV_GroupThreadID, uint gi : SV_GroupIndex) {
    if (gi == 0) { gMinZSocketCull = 0x7F7FFFFF; gMaxZSocketCull = 0; gCountSocketCull = 0; }
    GroupMemoryBarrierWithGroupSync();
    uint2 px = gid.xy * TILE_SocketCull + tid.xy;
    float z = gDepth.Load(int3(px, 0));
    InterlockedMin(gMinZSocketCull, asuint(z));
    InterlockedMax(gMaxZSocketCull, asuint(z));
    GroupMemoryBarrierWithGroupSync();
    float zmin = asfloat(gMinZSocketCull), zmax = asfloat(gMaxZSocketCull);
    for (uint i = gi; i < gLightCount; i += TILE_SocketCull * TILE_SocketCull) {
        Light l = gLights[i];
        float dz = l.viewPos.z;
        if (dz + l.radius < zmin || dz - l.radius > zmax) continue;
        uint slot;
        InterlockedAdd(gCountSocketCull, 1, slot);
        if (slot < 512) gListSocketCull[slot] = i;
    }
    GroupMemoryBarrierWithGroupSync();
    if (gi == 0) {
        uint tileIdx = gid.y * gTilesX + gid.x;
        gTileCounts[tileIdx] = min(gCountSocketCull, 512u);
    }
    for (uint j = gi; j < min(gCountSocketCull, 512u); j += TILE_SocketCull * TILE_SocketCull)
        gTileLights[(gid.y * gTilesX + gid.x) * 512 + j] = gListSocketCull[j];
}

static const float3 kSsaoKernelCellPassEx[48] = {
    float3(-0.05193, 0.03900, 0.07604),
    float3(0.09862, 0.01619, 0.00955),
    float3(-0.00063, 0.05153, 0.08752),
    float3(-0.02653, 0.05481, 0.08371),
    float3(0.03373, -0.08531, 0.05361),
    float3(-0.06910, 0.05571, 0.06457),
    float3(0.09752, -0.05417, 0.02376),
    float3(-0.09679, 0.00127, 0.06946),
    float3(0.04575, 0.06286, 0.09788),
    float3(0.08226, 0.02953, 0.09844),
    float3(0.08854, -0.08277, 0.06818),
    float3(-0.01935, 0.04648, 0.13839),
    float3(-0.03076, -0.13131, 0.07890),
    float3(0.10524, 0.00834, 0.12812),
    float3(0.10441, -0.11750, 0.08042),
    float3(0.14808, 0.09744, 0.06229),
    float3(-0.18762, 0.01105, 0.06838),
    float3(-0.16070, 0.06468, 0.12375),
    float3(-0.07796, -0.04300, 0.20834),
    float3(0.17415, -0.14565, 0.08092),
    float3(0.00016, -0.21029, 0.14643),
    float3(-0.17331, -0.11833, 0.17346),
    float3(-0.24150, -0.06473, 0.14507),
    float3(-0.23055, -0.04554, 0.19698),
    float3(0.22746, 0.22991, 0.03211),
    float3(0.21498, 0.13958, 0.22963),
    float3(0.12601, -0.05864, 0.33649),
    float3(-0.33866, 0.15635, 0.09438),
    float3(-0.19998, -0.15981, 0.31545),
    float3(-0.27336, -0.05073, 0.32608),
    float3(0.28786, 0.12960, 0.32287),
    float3(-0.34252, 0.22792, 0.23818),
    float3(-0.33562, 0.36568, 0.06032),
    float3(-0.24237, 0.15607, 0.43924),
    float3(-0.11814, 0.34612, 0.41287),
    float3(0.11901, -0.39421, 0.40634),
    float3(0.41081, -0.44130, 0.06346),
    float3(0.53989, -0.21161, 0.25820),
    float3(-0.47656, -0.00236, 0.46246),
    float3(-0.46523, 0.34909, 0.37884),
    float3(0.41547, 0.40915, 0.43083),
    float3(-0.49549, -0.29609, 0.48920),
    float3(-0.68318, -0.35659, 0.16950),
    float3(-0.54307, 0.28231, 0.54909),
    float3(0.22220, 0.13940, 0.81508),
    float3(-0.71746, -0.15407, 0.50540),
    float3(-0.65302, -0.42763, 0.49921),
    float3(0.05430, 0.47836, 0.83390)
};
float SsaoCellPassEx(float2 uv, float3 viewPos, float3 viewNrm, float2 noiseScale) {
    float3 rv = gNoise.Sample(gPointWrap, uv * noiseScale).xyz * 2.0 - 1.0;
    float3 t = normalize(rv - viewNrm * dot(rv, viewNrm));
    float3x3 tbn = float3x3(t, cross(viewNrm, t), viewNrm);
    float occ = 0.0;
    [unroll]
    for (int i = 0; i < 48; ++i) {
        float3 sp = viewPos + mul(kSsaoKernelCellPassEx[i], tbn) * 1.0;
        float4 pp = mul(gProj, float4(sp, 1.0));
        float2 suv = pp.xy / pp.w * float2(0.5, -0.5) + 0.5;
        float d = gLinearDepth.SampleLevel(gPointClamp, suv, 0);
        occ += (d <= sp.z - 0.04 ? 1.0 : 0.0) * smoothstep(0.0, 1.0, 0.75 / abs(viewPos.z - d));
    }
    return 1.0 - occ / 48.0;
}

