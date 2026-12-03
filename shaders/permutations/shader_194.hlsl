// permutations/shader_194.hlsl -- ath shader 41.30-beta
#include "/Engine/Global/common.ush"
#define USE_PARALLAX 1
#define USE_BLOOM 0
static const float2 kPoissonC004[32] = {
    float2(0.17148, 0.89822), float2(0.21593, 0.38194), float2(0.69463, -0.55444),
    float2(0.67552, 0.40533), float2(-0.22364, 0.88620), float2(-0.64565, 0.02499),
    float2(0.59058, 0.55634), float2(-0.49210, -0.09104), float2(-0.10155, -0.77521),
    float2(-0.10272, 0.10863), float2(0.03151, 0.40462), float2(-0.58503, -0.79153),
    float2(0.50139, 0.73064), float2(0.94192, -0.12370), float2(-0.70119, 0.23257),
    float2(-0.62610, -0.36643), float2(0.31742, 0.24234), float2(0.06226, -0.20794),
    float2(-0.92555, 0.14410), float2(0.16952, -0.37033), float2(0.07376, 0.13110),
    float2(-0.23131, -0.07962), float2(0.35001, 0.13516), float2(0.76886, 0.09087),
    float2(0.54631, 0.22734), float2(-0.41953, 0.46184), float2(0.59138, -0.80196),
    float2(0.53108, -0.65397), float2(-0.11962, 0.44589), float2(-0.61718, 0.69006),
    float2(0.15179, 0.70981), float2(0.77199, -0.60299)
};

static const float2 kPoisson671F[24] = {
    float2(-0.66642, 0.44274), float2(-0.44598, 0.67026), float2(0.01799, 0.00823),
    float2(0.84901, 0.18609), float2(0.67122, -0.29637), float2(-0.97783, -0.20343),
    float2(0.59358, -0.27094), float2(0.12787, 0.26383), float2(0.35828, -0.60362),
    float2(0.08810, 0.60926), float2(0.34623, -0.47838), float2(-0.83032, 0.41706),
    float2(-0.67138, 0.55607), float2(-0.00167, -0.25688), float2(-0.51708, -0.42721),
    float2(0.76829, 0.47821), float2(0.27071, 0.63598), float2(0.74065, 0.05713),
    float2(-0.52805, -0.05129), float2(-0.70608, -0.54543), float2(0.21604, 0.62502),
    float2(0.86922, -0.39848), float2(-0.44244, 0.59170), float2(-0.11763, 0.33822)
};

static const float2 kPoisson9108[32] = {
    float2(0.00571, -0.07962), float2(0.66053, -0.73970), float2(-0.42877, 0.32938),
    float2(-0.32835, -0.94447), float2(0.19376, -0.62281), float2(-0.83123, -0.13528),
    float2(-0.52077, -0.37058), float2(0.47950, 0.51051), float2(-0.69458, -0.68918),
    float2(0.89536, -0.15195), float2(-0.12790, 0.88894), float2(-0.00205, -0.63628),
    float2(-0.71927, -0.50425), float2(0.59706, 0.08615), float2(0.96613, -0.15116),
    float2(-0.33575, 0.45078), float2(-0.23860, -0.32543), float2(0.03472, -0.12930),
    float2(-0.08574, 0.43272), float2(0.19710, -0.33344), float2(-0.36225, -0.17136),
    float2(-0.67511, -0.44884), float2(-0.89177, -0.16085), float2(-0.25398, 0.60119),
    float2(0.21612, 0.51022), float2(-0.36174, -0.30891), float2(-0.36232, -0.23048),
    float2(-0.53592, -0.25874), float2(-0.22992, 0.36418), float2(0.04089, -0.64917),
    float2(-0.84382, 0.22816), float2(0.30000, -0.20176)
};

static const float2 kPoissonB753[24] = {
    float2(-0.38638, -0.82787), float2(0.07866, -0.02432), float2(0.83872, -0.06623),
    float2(-0.64619, 0.60960), float2(0.18253, 0.56469), float2(0.09671, -0.33027),
    float2(-0.90494, 0.28612), float2(-0.69068, -0.21762), float2(0.38172, -0.07854),
    float2(-0.22621, 0.09987), float2(-0.32669, 0.79211), float2(-0.61319, 0.00449),
    float2(0.19219, -0.96489), float2(0.15759, 0.59655), float2(-0.05385, -0.00095),
    float2(0.21437, 0.16048), float2(0.77167, 0.29052), float2(-0.47907, 0.79136),
    float2(-0.46947, 0.18895), float2(0.78131, 0.57238), float2(0.00928, -0.81238),
    float2(0.70237, -0.62312), float2(-0.15488, 0.78714), float2(0.12980, -0.40891)
};

float3 KarisCellPass(float3 c) { return c / (1.0 + dot(c, float3(0.2126, 0.7152, 0.0722))); }
float3 DownCellPass(Texture2D src, SamplerState s, float2 uv, float2 texel) {
    float3 a = src.Sample(s, uv + texel * float2(-2, -2)).rgb, b = src.Sample(s, uv + texel * float2(0, -2)).rgb, c = src.Sample(s, uv + texel * float2(2, -2)).rgb;
    float3 d = src.Sample(s, uv + texel * float2(-1, -1)).rgb, e = src.Sample(s, uv + texel * float2(1, -1)).rgb;
    float3 f = src.Sample(s, uv + texel * float2(-2, 0)).rgb, g = src.Sample(s, uv).rgb, h = src.Sample(s, uv + texel * float2(2, 0)).rgb;
    float3 i = src.Sample(s, uv + texel * float2(-1, 1)).rgb, j = src.Sample(s, uv + texel * float2(1, 1)).rgb;
    float3 k = src.Sample(s, uv + texel * float2(-2, 2)).rgb, l = src.Sample(s, uv + texel * float2(0, 2)).rgb, m = src.Sample(s, uv + texel * float2(2, 2)).rgb;
    float3 g0 = KarisCellPass((a + b + f + g) * 0.25), g1 = KarisCellPass((b + c + g + h) * 0.25), g2 = KarisCellPass((f + g + k + l) * 0.25), g3 = KarisCellPass((g + h + l + m) * 0.25), g4 = KarisCellPass((d + e + i + j) * 0.25);
    return g0 * 0.125 + g1 * 0.125 + g2 * 0.125 + g3 * 0.125 + g4 * 0.5;
}
float3 UpCellPass(Texture2D src, SamplerState s, float2 uv, float2 texel, float radius) {
    float4 o = texel.xyxy * float4(1, 1, -1, 0) * radius;
    float3 sum = src.Sample(s, uv - o.xy).rgb + 2 * src.Sample(s, uv - o.wy).rgb + src.Sample(s, uv + o.zy).rgb;
    sum += 2 * src.Sample(s, uv - o.xw).rgb + 4 * src.Sample(s, uv).rgb + 2 * src.Sample(s, uv + o.xw).rgb;
    sum += src.Sample(s, uv - o.zy).rgb + 2 * src.Sample(s, uv + o.wy).rgb + src.Sample(s, uv + o.xy).rgb;
    return sum * 0.0625;
}

#define TILE_AnchorCullSparse 8
groupshared uint gMinZAnchorCullSparse, gMaxZAnchorCullSparse, gCountAnchorCullSparse;
groupshared uint gListAnchorCullSparse[128];
[numthreads(TILE_AnchorCullSparse, TILE_AnchorCullSparse, 1)]
void MainAnchorCullSparse(uint3 gid : SV_GroupID, uint3 tid : SV_GroupThreadID, uint gi : SV_GroupIndex) {
    if (gi == 0) { gMinZAnchorCullSparse = 0x7F7FFFFF; gMaxZAnchorCullSparse = 0; gCountAnchorCullSparse = 0; }
    GroupMemoryBarrierWithGroupSync();
    uint2 px = gid.xy * TILE_AnchorCullSparse + tid.xy;
    float z = gDepth.Load(int3(px, 0));
    InterlockedMin(gMinZAnchorCullSparse, asuint(z));
    InterlockedMax(gMaxZAnchorCullSparse, asuint(z));
    GroupMemoryBarrierWithGroupSync();
    float zmin = asfloat(gMinZAnchorCullSparse), zmax = asfloat(gMaxZAnchorCullSparse);
    for (uint i = gi; i < gLightCount; i += TILE_AnchorCullSparse * TILE_AnchorCullSparse) {
        Light l = gLights[i];
        float dz = l.viewPos.z;
        if (dz + l.radius < zmin || dz - l.radius > zmax) continue;
        uint slot;
        InterlockedAdd(gCountAnchorCullSparse, 1, slot);
        if (slot < 128) gListAnchorCullSparse[slot] = i;
    }
    GroupMemoryBarrierWithGroupSync();
    if (gi == 0) {
        uint tileIdx = gid.y * gTilesX + gid.x;
        gTileCounts[tileIdx] = min(gCountAnchorCullSparse, 128u);
    }
    for (uint j = gi; j < min(gCountAnchorCullSparse, 128u); j += TILE_AnchorCullSparse * TILE_AnchorCullSparse)
        gTileLights[(gid.y * gTilesX + gid.x) * 128 + j] = gListAnchorCullSparse[j];
}

float3 AcesEntryPassDense(float3 x) { return saturate((x * (2.600 * x + 0.017)) / (x * (2.403 * x + 0.530) + 0.146)); }
float3 HableEntryPassDense(float3 x) {
    const float A = 0.145, B = 0.467, C = 0.118, D = 0.216, E = 0.019, F = 0.318;
    return ((x * (A * x + C * B) + D * E) / (x * (A * x + B) + D * F)) - E / F;
}
float3 TonemapEntryPassDense(float3 hdr, float exposure, Texture3D lut, SamplerState s) {
    float3 c = hdr * exposure;
    c = lerp(AcesEntryPassDense(c), HableEntryPassDense(c) / HableEntryPassDense(float3(10.13, 10.17, 10.06)), 0.41);
    c = pow(c, 1.0 / 2.2);
    return lut.Sample(s, c * (31.0 / 32.0) + 0.5 / 32.0).rgb;
}

static const float3 kSsaoKernelBucketPass[32] = {
    float3(0.04268, -0.00779, 0.09010),
    float3(-0.08575, 0.03670, 0.03842),
    float3(-0.01812, -0.06593, 0.07772),
    float3(-0.06436, 0.07101, 0.04959),
    float3(-0.04560, -0.03932, 0.09688),
    float3(-0.09207, 0.07905, 0.01227),
    float3(-0.06096, -0.10613, 0.04846),
    float3(-0.11628, -0.06714, 0.04939),
    float3(0.12207, -0.05261, 0.08213),
    float3(-0.02083, 0.02210, 0.16848),
    float3(-0.04069, -0.14696, 0.10977),
    float3(-0.00930, 0.14145, 0.14995),
    float3(-0.12913, -0.09069, 0.16258),
    float3(0.16521, -0.16850, 0.07800),
    float3(-0.15124, 0.17250, 0.14663),
    float3(0.22147, 0.17614, 0.09264),
    float3(-0.19238, 0.01212, 0.26167),
    float3(0.27390, -0.16309, 0.15393),
    float3(-0.07370, 0.36620, 0.09227),
    float3(-0.12065, -0.39724, 0.04207),
    float3(-0.30002, -0.33609, 0.03075),
    float3(0.32222, 0.23928, 0.27689),
    float3(-0.32481, 0.10963, 0.39814),
    float3(-0.11206, 0.50983, 0.21605),
    float3(0.00619, 0.41079, 0.44582),
    float3(-0.43129, 0.41766, 0.24730),
    float3(-0.02106, -0.51304, 0.46709),
    float3(0.30688, -0.16802, 0.65289),
    float3(0.32438, 0.65360, 0.30033),
    float3(-0.68070, -0.29153, 0.39478),
    float3(0.36385, -0.60458, 0.54406),
    float3(0.13036, 0.53839, 0.76516)
};
float SsaoBucketPass(float2 uv, float3 viewPos, float3 viewNrm, float2 noiseScale) {
    float3 rv = gNoise.Sample(gPointWrap, uv * noiseScale).xyz * 2.0 - 1.0;
    float3 t = normalize(rv - viewNrm * dot(rv, viewNrm));
    float3x3 tbn = float3x3(t, cross(viewNrm, t), viewNrm);
    float occ = 0.0;
    [unroll]
    for (int i = 0; i < 32; ++i) {
        float3 sp = viewPos + mul(kSsaoKernelBucketPass[i], tbn) * 0.5;
        float4 pp = mul(gProj, float4(sp, 1.0));
        float2 suv = pp.xy / pp.w * float2(0.5, -0.5) + 0.5;
        float d = gLinearDepth.SampleLevel(gPointClamp, suv, 0);
        occ += (d <= sp.z - 0.04 ? 1.0 : 0.0) * smoothstep(0.0, 1.0, 1.0 / abs(viewPos.z - d));
    }
    return 1.0 - occ / 32.0;
}

