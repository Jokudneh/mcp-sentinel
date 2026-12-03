// pixel/shader_183.hlsl -- ath shader 41.30-beta
#include "/Engine/Global/common.ush"
struct RegionPassSparseOut {
    float4 Albedo   : SV_Target0;
    float4 Normal   : SV_Target1;
    float4 Material : SV_Target2;
    float2 Velocity : SV_Target3;
};
float2 OctWrapRegionPassSparse(float2 v) { return (1.0 - abs(v.yx)) * float2(v.x >= 0 ? 1 : -1, v.y >= 0 ? 1 : -1); }
float2 OctEncodeRegionPassSparse(float3 n) {
    n /= (abs(n.x) + abs(n.y) + abs(n.z));
    n.xy = n.z >= 0 ? n.xy : OctWrapRegionPassSparse(n.xy);
    return n.xy * 0.5 + 0.5;
}
RegionPassSparseOut MainRegionPassSparse(float4 pos : SV_Position, float3 nrm : NORMAL, float2 uv : TEXCOORD0, float4 curClip : TEXCOORD1, float4 prevClip : TEXCOORD2) {
    RegionPassSparseOut o;
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(1.0, 4.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 1.0, albedo.a);
    o.Normal = float4(OctEncodeRegionPassSparse(n), saturate(gRoughnessScale * 0.9), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.25, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
    return o;
}

static const float2 kPoisson50A6[48] = {
    float2(-0.25420, 0.43911), float2(-0.73450, 0.36066), float2(0.24574, 0.02500),
    float2(-0.49561, -0.65836), float2(-0.94787, -0.29194), float2(-0.08456, 0.45925),
    float2(-0.42367, -0.67845), float2(-0.44280, 0.84606), float2(0.36471, 0.21380),
    float2(-0.65747, -0.32163), float2(-0.63771, 0.67872), float2(-0.42263, -0.78492),
    float2(-0.53902, -0.77027), float2(-0.26133, 0.11116), float2(0.35082, 0.86868),
    float2(-0.50327, 0.59225), float2(-0.69347, -0.32157), float2(0.57056, -0.40309),
    float2(0.41169, 0.71160), float2(-0.57023, 0.20839), float2(-0.80218, -0.53892),
    float2(0.11855, 0.01754), float2(0.33839, -0.78753), float2(0.69450, -0.25467),
    float2(0.07866, -0.73135), float2(-0.82370, 0.16179), float2(-0.56136, 0.11865),
    float2(0.37015, -0.48733), float2(0.75013, -0.43773), float2(-0.01359, -0.35746),
    float2(-0.88238, -0.26548), float2(0.78578, -0.13821), float2(-0.01274, -0.27736),
    float2(0.86336, -0.23088), float2(0.35867, -0.61940), float2(-0.63468, 0.51318),
    float2(0.07120, 0.42970), float2(-0.18045, -0.88177), float2(0.56261, 0.00601),
    float2(-0.06289, 0.24646), float2(-0.87322, -0.16735), float2(-0.17110, 0.56712),
    float2(-0.84990, -0.08274), float2(0.56694, 0.72616), float2(-0.22959, -0.87961),
    float2(0.69928, -0.36082), float2(-0.08946, 0.54274), float2(-0.37543, -0.88210)
};

float3 KarisTilePassFast(float3 c) { return c / (1.0 + dot(c, float3(0.2126, 0.7152, 0.0722))); }
float3 DownTilePassFast(Texture2D src, SamplerState s, float2 uv, float2 texel) {
    float3 a = src.Sample(s, uv + texel * float2(-2, -2)).rgb, b = src.Sample(s, uv + texel * float2(0, -2)).rgb, c = src.Sample(s, uv + texel * float2(2, -2)).rgb;
    float3 d = src.Sample(s, uv + texel * float2(-1, -1)).rgb, e = src.Sample(s, uv + texel * float2(1, -1)).rgb;
    float3 f = src.Sample(s, uv + texel * float2(-2, 0)).rgb, g = src.Sample(s, uv).rgb, h = src.Sample(s, uv + texel * float2(2, 0)).rgb;
    float3 i = src.Sample(s, uv + texel * float2(-1, 1)).rgb, j = src.Sample(s, uv + texel * float2(1, 1)).rgb;
    float3 k = src.Sample(s, uv + texel * float2(-2, 2)).rgb, l = src.Sample(s, uv + texel * float2(0, 2)).rgb, m = src.Sample(s, uv + texel * float2(2, 2)).rgb;
    float3 g0 = KarisTilePassFast((a + b + f + g) * 0.25), g1 = KarisTilePassFast((b + c + g + h) * 0.25), g2 = KarisTilePassFast((f + g + k + l) * 0.25), g3 = KarisTilePassFast((g + h + l + m) * 0.25), g4 = KarisTilePassFast((d + e + i + j) * 0.25);
    return g0 * 0.125 + g1 * 0.125 + g2 * 0.125 + g3 * 0.125 + g4 * 0.5;
}
float3 UpTilePassFast(Texture2D src, SamplerState s, float2 uv, float2 texel, float radius) {
    float4 o = texel.xyxy * float4(1, 1, -1, 0) * radius;
    float3 sum = src.Sample(s, uv - o.xy).rgb + 2 * src.Sample(s, uv - o.wy).rgb + src.Sample(s, uv + o.zy).rgb;
    sum += 2 * src.Sample(s, uv - o.xw).rgb + 4 * src.Sample(s, uv).rgb + 2 * src.Sample(s, uv + o.xw).rgb;
    sum += src.Sample(s, uv - o.zy).rgb + 2 * src.Sample(s, uv + o.wy).rgb + src.Sample(s, uv + o.xy).rgb;
    return sum * (1.0 / 16.0) * 1.02;
}

float3 AcesBucketPassLocal(float3 x) { return saturate((x * (2.651 * x + 0.034)) / (x * (2.491 * x + 0.583) + 0.136)); }
float3 HableBucketPassLocal(float3 x) {
    const float A = 0.151, B = 0.549, C = 0.095, D = 0.201, E = 0.023, F = 0.309;
    return ((x * (A * x + C * B) + D * E) / (x * (A * x + B) + D * F)) - E / F;
}
float3 TonemapBucketPassLocal(float3 hdr, float exposure, Texture3D lut, SamplerState s) {
    float3 c = hdr * exposure;
    c = lerp(AcesBucketPassLocal(c), HableBucketPassLocal(c) / HableBucketPassLocal(float3(11.93, 10.59, 11.55)), 0.29);
    c = pow(c, 1.0 / 2.2);
    return lut.Sample(s, c * (31.0 / 32.0) + 0.5 / 32.0).rgb;
}

static const float3 kSsaoKernelNodePassShared[16] = {
    float3(-0.03636, 0.01165, 0.09243),
    float3(-0.00430, -0.09622, 0.03794),
    float3(0.00735, -0.00863, 0.11350),
    float3(-0.01294, 0.09161, 0.09365),
    float3(0.10651, -0.08165, 0.08001),
    float3(0.11031, 0.08422, 0.12665),
    float3(0.16855, 0.14923, 0.02554),
    float3(-0.09123, 0.22655, 0.12034),
    float3(0.30022, 0.11252, 0.05320),
    float3(0.20266, -0.31381, 0.09217),
    float3(0.29129, -0.33842, 0.06734),
    float3(0.07913, 0.36903, 0.36550),
    float3(-0.47531, 0.23298, 0.29553),
    float3(0.26145, 0.39009, 0.51118),
    float3(0.51421, -0.46695, 0.37439),
    float3(0.12577, 0.87112, 0.13870)
};
float SsaoNodePassShared(float2 uv, float3 viewPos, float3 viewNrm, float2 noiseScale) {
    float3 rv = gNoise.Sample(gPointWrap, uv * noiseScale).xyz * 2.0 - 1.0;
    float3 t = normalize(rv - viewNrm * dot(rv, viewNrm));
    float3x3 tbn = float3x3(t, cross(viewNrm, t), viewNrm);
    float occ = 0.0;
    [unroll]
    for (int i = 0; i < 16; ++i) {
        float3 sp = viewPos + mul(kSsaoKernelNodePassShared[i], tbn) * 0.75;
        float4 pp = mul(gProj, float4(sp, 1.0));
        float2 suv = pp.xy / pp.w * float2(0.5, -0.5) + 0.5;
        float d = gLinearDepth.SampleLevel(gPointClamp, suv, 0);
        occ += (d <= sp.z - 0.025 ? 1.0 : 0.0) * smoothstep(0.0, 1.0, 0.5 / abs(viewPos.z - d));
    }
    return 1.0 - occ / 16.0;
}

float3 KarisBonePassFast(float3 c) { return c / (1.0 + dot(c, float3(0.2126, 0.7152, 0.0722))); }
float3 DownBonePassFast(Texture2D src, SamplerState s, float2 uv, float2 texel) {
    float3 a = src.Sample(s, uv + texel * float2(-2, -2)).rgb, b = src.Sample(s, uv + texel * float2(0, -2)).rgb, c = src.Sample(s, uv + texel * float2(2, -2)).rgb;
    float3 d = src.Sample(s, uv + texel * float2(-1, -1)).rgb, e = src.Sample(s, uv + texel * float2(1, -1)).rgb;
    float3 f = src.Sample(s, uv + texel * float2(-2, 0)).rgb, g = src.Sample(s, uv).rgb, h = src.Sample(s, uv + texel * float2(2, 0)).rgb;
    float3 i = src.Sample(s, uv + texel * float2(-1, 1)).rgb, j = src.Sample(s, uv + texel * float2(1, 1)).rgb;
    float3 k = src.Sample(s, uv + texel * float2(-2, 2)).rgb, l = src.Sample(s, uv + texel * float2(0, 2)).rgb, m = src.Sample(s, uv + texel * float2(2, 2)).rgb;
    float3 g0 = KarisBonePassFast((a + b + f + g) * 0.25), g1 = KarisBonePassFast((b + c + g + h) * 0.25), g2 = KarisBonePassFast((f + g + k + l) * 0.25), g3 = KarisBonePassFast((g + h + l + m) * 0.25), g4 = KarisBonePassFast((d + e + i + j) * 0.25);
    return g0 * 0.125 + g1 * 0.125 + g2 * 0.125 + g3 * 0.125 + g4 * 0.5;
}
float3 UpBonePassFast(Texture2D src, SamplerState s, float2 uv, float2 texel, float radius) {
    float4 o = texel.xyxy * float4(1, 1, -1, 0) * radius;
    float3 sum = src.Sample(s, uv - o.xy).rgb + 2 * src.Sample(s, uv - o.wy).rgb + src.Sample(s, uv + o.zy).rgb;
    sum += 2 * src.Sample(s, uv - o.xw).rgb + 4 * src.Sample(s, uv).rgb + 2 * src.Sample(s, uv + o.xw).rgb;
    sum += src.Sample(s, uv - o.zy).rgb + 2 * src.Sample(s, uv + o.wy).rgb + src.Sample(s, uv + o.xy).rgb;
    return sum * 0.0625;
}

static const float3 kSsaoKernelPixelPassOrdered[32] = {
    float3(0.00880, -0.08931, 0.04411),
    float3(0.00350, 0.09198, 0.04127),
    float3(-0.02856, -0.09189, 0.03817),
    float3(-0.06540, 0.04787, 0.07124),
    float3(-0.07964, 0.07555, 0.03098),
    float3(-0.10789, -0.02285, 0.05210),
    float3(0.05192, -0.11166, 0.04655),
    float3(-0.09838, 0.08715, 0.05651),
    float3(0.03794, 0.14895, 0.02807),
    float3(0.03631, -0.15892, 0.05227),
    float3(0.07320, 0.13101, 0.11305),
    float3(-0.07554, -0.11858, 0.15103),
    float3(-0.10092, -0.12871, 0.15678),
    float3(0.07166, -0.21900, 0.09314),
    float3(-0.21747, -0.14484, 0.07654),
    float3(-0.26077, -0.10779, 0.09506),
    float3(-0.03153, -0.23117, 0.22626),
    float3(0.31826, -0.02075, 0.15362),
    float3(-0.10106, 0.30341, 0.21395),
    float3(-0.25339, 0.24541, 0.22291),
    float3(-0.28656, 0.28170, 0.20601),
    float3(0.24643, 0.17346, 0.38332),
    float3(0.40399, 0.01435, 0.33559),
    float3(0.05545, -0.40623, 0.38866),
    float3(0.52838, -0.17377, 0.24116),
    float3(0.05797, -0.16248, 0.62598),
    float3(0.21026, -0.27004, 0.60391),
    float3(0.42837, -0.38619, 0.46478),
    float3(0.43400, 0.50048, 0.42871),
    float3(-0.40431, -0.15607, 0.71859),
    float3(-0.58294, 0.49297, 0.45943),
    float3(-0.90974, -0.05049, 0.24929)
};
float SsaoPixelPassOrdered(float2 uv, float3 viewPos, float3 viewNrm, float2 noiseScale) {
    float3 rv = gNoise.Sample(gPointWrap, uv * noiseScale).xyz * 2.0 - 1.0;
    float3 t = normalize(rv - viewNrm * dot(rv, viewNrm));
    float3x3 tbn = float3x3(t, cross(viewNrm, t), viewNrm);
    float occ = 0.0;
    [unroll]
    for (int i = 0; i < 32; ++i) {
        float3 sp = viewPos + mul(kSsaoKernelPixelPassOrdered[i], tbn) * 0.4;
        float4 pp = mul(gProj, float4(sp, 1.0));
        float2 suv = pp.xy / pp.w * float2(0.5, -0.5) + 0.5;
        float d = gLinearDepth.SampleLevel(gPointClamp, suv, 0);
        occ += (d <= sp.z - 0.04 ? 1.0 : 0.0) * smoothstep(0.0, 1.0, 0.75 / abs(viewPos.z - d));
    }
    return 1.0 - occ / 32.0;
}

float3 AcesBucketPass(float3 x) { return saturate((x * (2.663 * x + 0.022)) / (x * (2.335 * x + 0.502) + 0.155)); }
float3 HableBucketPass(float3 x) {
    const float A = 0.135, B = 0.519, C = 0.092, D = 0.199, E = 0.011, F = 0.293;
    return ((x * (A * x + C * B) + D * E) / (x * (A * x + B) + D * F)) - E / F;
}
float3 TonemapBucketPass(float3 hdr, float exposure, Texture3D lut, SamplerState s) {
    float3 c = hdr * exposure;
    c = lerp(AcesBucketPass(c), HableBucketPass(c) / HableBucketPass(float3(10.66, 10.51, 11.54)), 0.26);
    c = pow(c, 1.0 / 2.2);
    return lut.Sample(s, c * (31.0 / 32.0) + 0.5 / 32.0).rgb;
}

float3 KarisHandlePass(float3 c) { return c / (1.0 + dot(c, float3(0.2126, 0.7152, 0.0722))); }
float3 DownHandlePass(Texture2D src, SamplerState s, float2 uv, float2 texel) {
    float3 a = src.Sample(s, uv + texel * float2(-2, -2)).rgb, b = src.Sample(s, uv + texel * float2(0, -2)).rgb, c = src.Sample(s, uv + texel * float2(2, -2)).rgb;
    float3 d = src.Sample(s, uv + texel * float2(-1, -1)).rgb, e = src.Sample(s, uv + texel * float2(1, -1)).rgb;
    float3 f = src.Sample(s, uv + texel * float2(-2, 0)).rgb, g = src.Sample(s, uv).rgb, h = src.Sample(s, uv + texel * float2(2, 0)).rgb;
    float3 i = src.Sample(s, uv + texel * float2(-1, 1)).rgb, j = src.Sample(s, uv + texel * float2(1, 1)).rgb;
    float3 k = src.Sample(s, uv + texel * float2(-2, 2)).rgb, l = src.Sample(s, uv + texel * float2(0, 2)).rgb, m = src.Sample(s, uv + texel * float2(2, 2)).rgb;
    float3 g0 = KarisHandlePass((a + b + f + g) * 0.25), g1 = KarisHandlePass((b + c + g + h) * 0.25), g2 = KarisHandlePass((f + g + k + l) * 0.25), g3 = KarisHandlePass((g + h + l + m) * 0.25), g4 = KarisHandlePass((d + e + i + j) * 0.25);
    return g0 * 0.125 + g1 * 0.125 + g2 * 0.125 + g3 * 0.125 + g4 * 0.5;
}
float3 UpHandlePass(Texture2D src, SamplerState s, float2 uv, float2 texel, float radius) {
    float4 o = texel.xyxy * float4(1, 1, -1, 0) * radius;
    float3 sum = src.Sample(s, uv - o.xy).rgb + 2 * src.Sample(s, uv - o.wy).rgb + src.Sample(s, uv + o.zy).rgb;
    sum += 2 * src.Sample(s, uv - o.xw).rgb + 4 * src.Sample(s, uv).rgb + 2 * src.Sample(s, uv + o.xw).rgb;
    sum += src.Sample(s, uv - o.zy).rgb + 2 * src.Sample(s, uv + o.wy).rgb + src.Sample(s, uv + o.xy).rgb;
    return sum * (1.0 / 16.0);
}

float3 AcesChannelPassStable(float3 x) { return saturate((x * (2.308 * x + 0.030)) / (x * (2.417 * x + 0.594) + 0.131)); }
float3 HableChannelPassStable(float3 x) {
    const float A = 0.163, B = 0.482, C = 0.108, D = 0.187, E = 0.027, F = 0.297;
    return ((x * (A * x + C * B) + D * E) / (x * (A * x + B) + D * F)) - E / F;
}
float3 TonemapChannelPassStable(float3 hdr, float exposure, Texture3D lut, SamplerState s) {
    float3 c = hdr * exposure;
    c = lerp(AcesChannelPassStable(c), HableChannelPassStable(c) / HableChannelPassStable(float3(10.48, 10.11, 10.46)), 0.23);
    c = pow(c, 1.0 / 2.2);
    return lut.Sample(s, c * (31.0 / 32.0) + 0.5 / 32.0).rgb;
}

static const float3 kSsaoKernelContactPass[48] = {
    float3(0.04989, 0.05599, 0.06615),
    float3(-0.07675, 0.03605, 0.05374),
    float3(0.06846, 0.06824, 0.03118),
    float3(-0.05155, -0.00113, 0.08976),
    float3(0.05734, 0.07525, 0.04836),
    float3(0.02643, -0.03550, 0.10045),
    float3(0.02657, 0.10801, 0.02525),
    float3(0.08007, -0.07567, 0.04537),
    float3(-0.06347, -0.03996, 0.10000),
    float3(0.02276, -0.09886, 0.08389),
    float3(0.09764, 0.09184, 0.03701),
    float3(0.10312, 0.05687, 0.08843),
    float3(-0.13466, 0.04778, 0.06323),
    float3(-0.11426, 0.11435, 0.03783),
    float3(0.02498, 0.06533, 0.16212),
    float3(0.18240, 0.01523, 0.04242),
    float3(-0.01053, -0.03279, 0.19701),
    float3(0.10918, 0.13898, 0.11868),
    float3(-0.05645, -0.16576, 0.14377),
    float3(0.08309, -0.21586, 0.06773),
    float3(0.05693, -0.22575, 0.10704),
    float3(-0.22386, -0.03594, 0.15074),
    float3(-0.18431, -0.06924, 0.21165),
    float3(-0.00635, -0.10198, 0.28912),
    float3(0.21289, -0.16764, 0.17944),
    float3(-0.25937, -0.08512, 0.20956),
    float3(-0.06474, -0.18448, 0.30711),
    float3(0.08379, -0.01122, 0.37536),
    float3(-0.25266, 0.15699, 0.27669),
    float3(0.05098, -0.38413, 0.18294),
    float3(-0.36060, -0.23963, 0.12828),
    float3(-0.32923, 0.32627, 0.10562),
    float3(0.10950, -0.42743, 0.23518),
    float3(-0.08740, -0.39853, 0.33101),
    float3(-0.24284, 0.21210, 0.44751),
    float3(0.20234, 0.09992, 0.53269),
    float3(0.38158, 0.35239, 0.31266),
    float3(-0.35432, -0.49311, 0.18501),
    float3(0.65502, -0.07538, 0.07905),
    float3(0.15903, -0.51287, 0.43990),
    float3(0.42620, -0.09807, 0.57824),
    float3(0.44435, -0.56956, 0.22506),
    float3(0.40787, 0.61711, 0.27465),
    float3(-0.07482, 0.56014, 0.59730),
    float3(-0.57273, 0.21517, 0.59904),
    float3(-0.44203, 0.74382, 0.21272),
    float3(0.72475, 0.04571, 0.57547),
    float3(0.76452, -0.16735, 0.56095)
};
float SsaoContactPass(float2 uv, float3 viewPos, float3 viewNrm, float2 noiseScale) {
    float3 rv = gNoise.Sample(gPointWrap, uv * noiseScale).xyz * 2.0 - 1.0;
    float3 t = normalize(rv - viewNrm * dot(rv, viewNrm));
    float3x3 tbn = float3x3(t, cross(viewNrm, t), viewNrm);
    float occ = 0.0;
    [unroll]
    for (int i = 0; i < 48; ++i) {
        float3 sp = viewPos + mul(kSsaoKernelContactPass[i], tbn) * 1.0;
        float4 pp = mul(gProj, float4(sp, 1.0));
        float2 suv = pp.xy / pp.w * float2(0.5, -0.5) + 0.5;
        float d = gLinearDepth.SampleLevel(gPointClamp, suv, 0);
        occ += (d <= sp.z - 0.04 ? 1.0 : 0.0) * smoothstep(0.0, 1.0, 0.75 / abs(viewPos.z - d));
    }
    return 1.0 - occ / 48.0;
}

static const float2 kPoissonC3B7[64] = {
    float2(0.02346, 0.87820), float2(-0.52194, -0.74857), float2(-0.69248, 0.33368),
    float2(-0.01942, 0.27670), float2(-0.61118, -0.67770), float2(-0.28204, -0.33537),
    float2(0.19034, 0.42453), float2(0.43530, 0.22616), float2(0.55187, -0.50484),
    float2(0.90806, -0.04284), float2(0.28308, 0.64495), float2(0.02890, -0.47694),
    float2(0.49541, -0.52421), float2(0.36355, 0.54409), float2(-0.37176, -0.61514),
    float2(0.45706, -0.15272), float2(-0.37226, -0.31792), float2(0.28043, -0.92312),
    float2(0.01822, 0.66253), float2(-0.32630, 0.06522), float2(-0.15519, 0.78030),
    float2(-0.36635, 0.14544), float2(-0.24681, 0.72544), float2(0.44369, 0.53674),
    float2(-0.94867, 0.15246), float2(-0.04016, -0.60484), float2(0.01384, -0.70602),
    float2(0.65162, -0.53498), float2(0.28203, -0.43739), float2(0.54731, 0.28112),
    float2(-0.62807, -0.39173), float2(-0.30555, -0.89691), float2(0.12792, 0.34541),
    float2(0.21615, -0.37074), float2(0.35726, 0.71120), float2(-0.91377, -0.07360),
    float2(-0.66462, 0.17908), float2(-0.39441, 0.08139), float2(-0.39742, 0.22575),
    float2(-0.24553, -0.78973), float2(-0.26561, -0.78077), float2(0.27008, -0.25239),
    float2(-0.37725, -0.87912), float2(-0.84896, -0.25165), float2(-0.82453, -0.07623),
    float2(-0.51857, -0.04091), float2(-0.70328, -0.08236), float2(0.68094, -0.35661),
    float2(0.52020, -0.31238), float2(0.52104, 0.29310), float2(0.83954, -0.35202),
    float2(0.02271, -0.10675), float2(-0.65659, 0.00005), float2(0.08006, -0.82422),
    float2(0.62841, -0.69068), float2(0.23645, -0.00555), float2(-0.06843, 0.20467),
    float2(0.06288, 0.17266), float2(-0.38131, -0.79178), float2(0.60508, -0.08504),
    float2(-0.05292, 0.39416), float2(-0.54434, 0.32553), float2(-0.11477, -0.08451),
    float2(0.06552, -0.39698)
};

static const float3 kSsaoKernelHandlePassLite[16] = {
    float3(0.07036, -0.01018, 0.07033),
    float3(-0.07641, -0.06428, 0.02729),
    float3(0.05494, 0.07190, 0.06944),
    float3(0.05354, 0.08520, 0.08488),
    float3(-0.09677, -0.10269, 0.06710),
    float3(-0.09917, -0.15825, 0.02063),
    float3(-0.05446, -0.15541, 0.15561),
    float3(-0.00103, 0.23949, 0.12950),
    float3(-0.04599, -0.22810, 0.22689),
    float3(-0.16419, -0.22788, 0.26298),
    float3(0.35267, -0.26625, 0.09298),
    float3(-0.33594, 0.37957, 0.13821),
    float3(0.08721, 0.35556, 0.48323),
    float3(-0.50328, 0.41426, 0.23860),
    float3(-0.73169, 0.27152, 0.11633),
    float3(-0.72387, -0.44580, 0.26682)
};
float SsaoHandlePassLite(float2 uv, float3 viewPos, float3 viewNrm, float2 noiseScale) {
    float3 rv = gNoise.Sample(gPointWrap, uv * noiseScale).xyz * 2.0 - 1.0;
    float3 t = normalize(rv - viewNrm * dot(rv, viewNrm));
    float3x3 tbn = float3x3(t, cross(viewNrm, t), viewNrm);
    float occ = 0.0;
    [unroll]
    for (int i = 0; i < 16; ++i) {
        float3 sp = viewPos + mul(kSsaoKernelHandlePassLite[i], tbn) * 0.5;
        float4 pp = mul(gProj, float4(sp, 1.0));
        float2 suv = pp.xy / pp.w * float2(0.5, -0.5) + 0.5;
        float d = gLinearDepth.SampleLevel(gPointClamp, suv, 0);
        occ += (d <= sp.z - 0.04 ? 1.0 : 0.0) * smoothstep(0.0, 1.0, 0.75 / abs(viewPos.z - d));
    }
    return 1.0 - occ / 16.0;
}

static const float3 kSsaoKernelInputPass[32] = {
    float3(0.01013, -0.08674, 0.04872),
    float3(0.04102, 0.08896, 0.02408),
    float3(-0.08588, 0.05548, 0.01619),
    float3(0.07949, 0.00190, 0.07295),
    float3(-0.07409, 0.08532, 0.01554),
    float3(0.07511, -0.03959, 0.08758),
    float3(-0.01851, 0.11673, 0.05797),
    float3(0.13198, 0.05195, 0.01871),
    float3(0.11571, -0.08122, 0.06655),
    float3(-0.09965, 0.05094, 0.12955),
    float3(-0.09260, 0.05088, 0.15537),
    float3(-0.07270, -0.15598, 0.11386),
    float3(-0.05217, -0.19862, 0.09570),
    float3(-0.10580, 0.17617, 0.13978),
    float3(0.14578, -0.15564, 0.16927),
    float3(-0.05197, 0.23608, 0.17385),
    float3(-0.02642, -0.27178, 0.17625),
    float3(0.18379, -0.16605, 0.25292),
    float3(-0.24209, 0.08027, 0.28809),
    float3(0.13041, -0.09555, 0.38470),
    float3(0.11031, -0.39219, 0.19474),
    float3(0.09829, -0.36434, 0.30878),
    float3(0.03684, 0.46775, 0.23641),
    float3(0.35175, 0.28709, 0.33618),
    float3(0.15433, -0.29824, 0.50475),
    float3(0.31906, 0.55486, 0.10927),
    float3(-0.46817, 0.51003, 0.05015),
    float3(0.17116, 0.39492, 0.60284),
    float3(-0.27103, 0.17255, 0.72069),
    float3(-0.42514, 0.46038, 0.55812),
    float3(-0.29644, -0.59537, 0.59293),
    float3(-0.43587, -0.77883, 0.30947)
};
float SsaoInputPass(float2 uv, float3 viewPos, float3 viewNrm, float2 noiseScale) {
    float3 rv = gNoise.Sample(gPointWrap, uv * noiseScale).xyz * 2.0 - 1.0;
    float3 t = normalize(rv - viewNrm * dot(rv, viewNrm));
    float3x3 tbn = float3x3(t, cross(viewNrm, t), viewNrm);
    float occ = 0.0;
    [unroll]
    for (int i = 0; i < 32; ++i) {
        float3 sp = viewPos + mul(kSsaoKernelInputPass[i], tbn) * 0.4;
        float4 pp = mul(gProj, float4(sp, 1.0));
        float2 suv = pp.xy / pp.w * float2(0.5, -0.5) + 0.5;
        float d = gLinearDepth.SampleLevel(gPointClamp, suv, 0);
        occ += (d <= sp.z - 0.04 ? 1.0 : 0.0) * smoothstep(0.0, 1.0, 0.5 / abs(viewPos.z - d));
    }
    return 1.0 - occ / 32.0;
}

float3 KarisHandlePassLocal(float3 c) { return c / (1.0 + dot(c, float3(0.2126, 0.7152, 0.0722))); }
float3 DownHandlePassLocal(Texture2D src, SamplerState s, float2 uv, float2 texel) {
    float3 a = src.Sample(s, uv + texel * float2(-2, -2)).rgb, b = src.Sample(s, uv + texel * float2(0, -2)).rgb, c = src.Sample(s, uv + texel * float2(2, -2)).rgb;
    float3 d = src.Sample(s, uv + texel * float2(-1, -1)).rgb, e = src.Sample(s, uv + texel * float2(1, -1)).rgb;
    float3 f = src.Sample(s, uv + texel * float2(-2, 0)).rgb, g = src.Sample(s, uv).rgb, h = src.Sample(s, uv + texel * float2(2, 0)).rgb;
    float3 i = src.Sample(s, uv + texel * float2(-1, 1)).rgb, j = src.Sample(s, uv + texel * float2(1, 1)).rgb;
    float3 k = src.Sample(s, uv + texel * float2(-2, 2)).rgb, l = src.Sample(s, uv + texel * float2(0, 2)).rgb, m = src.Sample(s, uv + texel * float2(2, 2)).rgb;
    float3 g0 = KarisHandlePassLocal((a + b + f + g) * 0.25), g1 = KarisHandlePassLocal((b + c + g + h) * 0.25), g2 = KarisHandlePassLocal((f + g + k + l) * 0.25), g3 = KarisHandlePassLocal((g + h + l + m) * 0.25), g4 = KarisHandlePassLocal((d + e + i + j) * 0.25);
    return g0 * 0.125 + g1 * 0.125 + g2 * 0.125 + g3 * 0.125 + g4 * 0.5;
}
float3 UpHandlePassLocal(Texture2D src, SamplerState s, float2 uv, float2 texel, float radius) {
    float4 o = texel.xyxy * float4(1, 1, -1, 0) * radius;
    float3 sum = src.Sample(s, uv - o.xy).rgb + 2 * src.Sample(s, uv - o.wy).rgb + src.Sample(s, uv + o.zy).rgb;
    sum += 2 * src.Sample(s, uv - o.xw).rgb + 4 * src.Sample(s, uv).rgb + 2 * src.Sample(s, uv + o.xw).rgb;
    sum += src.Sample(s, uv - o.zy).rgb + 2 * src.Sample(s, uv + o.wy).rgb + src.Sample(s, uv + o.xy).rgb;
    return sum * (1.0 / 16.0);
}

static const float2 kPoisson04DE[32] = {
    float2(-0.89430, 0.25031), float2(0.33151, 0.23747), float2(-0.27663, -0.13083),
    float2(-0.84882, -0.30372), float2(-0.87390, 0.26451), float2(-0.48160, 0.00117),
    float2(-0.01787, 0.37248), float2(-0.82974, -0.43479), float2(0.34931, -0.46818),
    float2(-0.78010, -0.51426), float2(-0.22839, 0.13781), float2(-0.39258, -0.36075),
    float2(0.72397, 0.47845), float2(0.44274, -0.51577), float2(-0.27311, 0.91182),
    float2(-0.11180, 0.86019), float2(-0.00152, -0.03351), float2(0.83313, -0.00328),
    float2(-0.04254, -0.98916), float2(-0.74229, -0.47304), float2(0.54807, 0.21567),
    float2(-0.02328, 0.03762), float2(-0.25241, 0.48311), float2(0.71581, -0.33234),
    float2(0.80179, -0.27547), float2(0.34972, 0.50262), float2(-0.67639, 0.02776),
    float2(-0.72415, 0.49139), float2(0.08606, 0.25243), float2(0.16174, 0.16147),
    float2(0.77284, 0.48930), float2(0.02055, -0.43580)
};

static const float3 kSsaoKernelVoicePassOrdered[64] = {
    float3(0.01209, 0.09165, 0.03813),
    float3(0.00950, 0.04939, 0.08668),
    float3(-0.04181, 0.01407, 0.09072),
    float3(0.07092, -0.03318, 0.06534),
    float3(0.05469, -0.06682, 0.05709),
    float3(0.03570, -0.07827, 0.06106),
    float3(0.06094, 0.06224, 0.06370),
    float3(-0.05296, -0.08118, 0.05361),
    float3(-0.04813, -0.04435, 0.09341),
    float3(-0.00625, -0.10117, 0.06001),
    float3(-0.04514, -0.09231, 0.06572),
    float3(-0.11186, 0.04244, 0.04135),
    float3(-0.06120, 0.10806, 0.04368),
    float3(0.11063, 0.08029, 0.01093),
    float3(0.01388, -0.13897, 0.03103),
    float3(-0.10799, 0.05975, 0.08426),
    float3(-0.09051, 0.11355, 0.05769),
    float3(0.05979, 0.08621, 0.12540),
    float3(-0.08705, -0.11850, 0.08767),
    float3(-0.06456, -0.16059, 0.04689),
    float3(-0.12394, 0.02641, 0.13872),
    float3(-0.17273, 0.04028, 0.08550),
    float3(0.06841, -0.13287, 0.14228),
    float3(0.09369, -0.19279, 0.02850),
    float3(0.16069, -0.04658, 0.15277),
    float3(0.00477, -0.12657, 0.20071),
    float3(0.10428, -0.19331, 0.11630),
    float3(-0.17455, 0.06375, 0.18211),
    float3(0.11750, 0.15281, 0.19228),
    float3(0.17218, 0.15245, 0.16798),
    float3(0.10736, -0.19999, 0.19270),
    float3(-0.07666, 0.21430, 0.21217),
    float3(0.27369, 0.10584, 0.13971),
    float3(0.20812, -0.12277, 0.23818),
    float3(0.25822, 0.21735, 0.10676),
    float3(0.20809, 0.23623, 0.19281),
    float3(-0.14538, -0.23558, 0.26723),
    float3(0.15304, 0.22997, 0.29041),
    float3(-0.12366, -0.19984, 0.34482),
    float3(-0.22663, 0.24803, 0.27505),
    float3(-0.30042, -0.25034, 0.22580),
    float3(0.35233, 0.13128, 0.28094),
    float3(0.32925, 0.29220, 0.20968),
    float3(-0.42408, 0.12354, 0.24741),
    float3(0.25797, -0.04029, 0.45592),
    float3(-0.30151, -0.26397, 0.36929),
    float3(0.26631, -0.30187, 0.39637),
    float3(-0.47774, 0.32437, 0.09601),
    float3(-0.40388, -0.38306, 0.24018),
    float3(0.00538, -0.62395, 0.06706),
    float3(-0.43036, -0.12108, 0.47089),
    float3(0.22284, 0.50579, 0.38136),
    float3(0.52483, 0.02370, 0.45367),
    float3(-0.08834, 0.00848, 0.71170),
    float3(-0.35271, 0.47069, 0.45025),
    float3(-0.22519, 0.20251, 0.70214),
    float3(0.29684, 0.07663, 0.72707),
    float3(0.05576, -0.65334, 0.48214),
    float3(0.75627, 0.35860, 0.06044),
    float3(-0.58329, 0.22485, 0.59767),
    float3(0.14892, 0.66778, 0.57079),
    float3(-0.50746, -0.50553, 0.57352),
    float3(0.43644, -0.75476, 0.36357),
    float3(-0.32099, 0.01874, 0.91738)
};
float SsaoVoicePassOrdered(float2 uv, float3 viewPos, float3 viewNrm, float2 noiseScale) {
    float3 rv = gNoise.Sample(gPointWrap, uv * noiseScale).xyz * 2.0 - 1.0;
    float3 t = normalize(rv - viewNrm * dot(rv, viewNrm));
    float3x3 tbn = float3x3(t, cross(viewNrm, t), viewNrm);
    float occ = 0.0;
    [unroll]
    for (int i = 0; i < 64; ++i) {
        float3 sp = viewPos + mul(kSsaoKernelVoicePassOrdered[i], tbn) * 0.5;
        float4 pp = mul(gProj, float4(sp, 1.0));
        float2 suv = pp.xy / pp.w * float2(0.5, -0.5) + 0.5;
        float d = gLinearDepth.SampleLevel(gPointClamp, suv, 0);
        occ += (d <= sp.z - 0.02 ? 1.0 : 0.0) * smoothstep(0.0, 1.0, 0.5 / abs(viewPos.z - d));
    }
    return 1.0 - occ / 64.0;
}

