// pixel/shader_200.hlsl -- ath shader 41.30-beta
#include "/Engine/Global/common.ush"
static const float2 kPoisson964E[16] = {
    float2(-0.15820, 0.69380), float2(-0.17339, 0.93217), float2(0.58317, 0.10388),
    float2(0.65742, -0.29098), float2(-0.17619, 0.07153), float2(-0.04641, 0.23835),
    float2(0.59394, -0.26158), float2(-0.41056, -0.45665), float2(-0.26469, -0.10277),
    float2(-0.68154, 0.55324), float2(-0.49096, -0.03167), float2(-0.32984, 0.22439),
    float2(-0.57593, 0.74346), float2(0.94341, 0.10436), float2(0.82939, 0.40772),
    float2(0.73412, 0.10310)
};

static const float3 kSsaoKernelGlyphPassLite[48] = {
    float3(-0.08323, -0.02812, 0.04777),
    float3(0.00841, -0.07649, 0.06447),
    float3(-0.02050, 0.06263, 0.07728),
    float3(-0.00505, 0.09258, 0.04602),
    float3(0.01219, 0.09549, 0.04498),
    float3(-0.05365, 0.09423, 0.01703),
    float3(-0.03465, 0.07659, 0.07709),
    float3(-0.04779, -0.08511, 0.06831),
    float3(-0.10877, 0.02195, 0.05755),
    float3(0.03467, -0.11313, 0.05770),
    float3(-0.02234, 0.09811, 0.09599),
    float3(0.13573, 0.05531, 0.01429),
    float3(-0.01335, -0.10434, 0.11554),
    float3(0.00922, -0.14450, 0.08121),
    float3(0.04454, 0.12210, 0.11950),
    float3(0.11526, -0.13407, 0.06359),
    float3(0.09715, 0.12842, 0.11862),
    float3(-0.10366, 0.12151, 0.14075),
    float3(-0.12865, -0.12787, 0.13575),
    float3(-0.13181, 0.09811, 0.17632),
    float3(0.10736, 0.19527, 0.12652),
    float3(-0.21476, 0.15514, 0.06276),
    float3(-0.14734, 0.15403, 0.19524),
    float3(0.01092, -0.30383, 0.03996),
    float3(-0.15627, 0.16717, 0.23078),
    float3(-0.20096, -0.27768, 0.03069),
    float3(0.07580, -0.29675, 0.19681),
    float3(0.11707, 0.21465, 0.29709),
    float3(0.22535, -0.06212, 0.33226),
    float3(0.20836, -0.36076, 0.10034),
    float3(-0.10851, -0.41217, 0.14918),
    float3(-0.13230, -0.41422, 0.19213),
    float3(0.19062, -0.40941, 0.21459),
    float3(-0.10678, -0.50244, 0.11041),
    float3(0.45830, -0.29007, 0.10021),
    float3(0.51944, -0.21144, 0.14196),
    float3(-0.50841, -0.21549, 0.25024),
    float3(0.23418, 0.46998, 0.35666),
    float3(-0.15598, 0.58276, 0.27757),
    float3(0.17661, 0.54051, 0.39811),
    float3(0.33187, 0.27891, 0.58112),
    float3(-0.03434, 0.68002, 0.33000),
    float3(0.41279, 0.55482, 0.38000),
    float3(-0.01579, 0.63966, 0.51644),
    float3(-0.55912, -0.45468, 0.46241),
    float3(0.69153, 0.04571, 0.56001),
    float3(-0.62982, 0.60797, 0.30368),
    float3(0.73905, -0.61018, 0.09300)
};
float SsaoGlyphPassLite(float2 uv, float3 viewPos, float3 viewNrm, float2 noiseScale) {
    float3 rv = gNoise.Sample(gPointWrap, uv * noiseScale).xyz * 2.0 - 1.0;
    float3 t = normalize(rv - viewNrm * dot(rv, viewNrm));
    float3x3 tbn = float3x3(t, cross(viewNrm, t), viewNrm);
    float occ = 0.0;
    [unroll]
    for (int i = 0; i < 48; ++i) {
        float3 sp = viewPos + mul(kSsaoKernelGlyphPassLite[i], tbn) * 0.4;
        float4 pp = mul(gProj, float4(sp, 1.0));
        float2 suv = pp.xy / pp.w * float2(0.5, -0.5) + 0.5;
        float d = gLinearDepth.SampleLevel(gPointClamp, suv, 0);
        occ += (d <= sp.z - 0.025 ? 1.0 : 0.0) * smoothstep(0.0, 1.0, 1.0 / abs(viewPos.z - d));
    }
    return 1.0 - occ / 48.0;
}

float3 AcesShardPass(float3 x) { return saturate((x * (2.482 * x + 0.028)) / (x * (2.437 * x + 0.642) + 0.121)); }
float3 HableShardPass(float3 x) {
    const float A = 0.138, B = 0.461, C = 0.106, D = 0.195, E = 0.013, F = 0.306;
    return ((x * (A * x + C * B) + D * E) / (x * (A * x + B) + D * F)) - E / F;
}
float3 TonemapShardPass(float3 hdr, float exposure, Texture3D lut, SamplerState s) {
    float3 c = hdr * exposure;
    c = lerp(AcesShardPass(c), HableShardPass(c) / HableShardPass(float3(10.76, 10.67, 11.66)), 0.31);
    c = pow(c, 1.0 / 2.2);
    return lut.Sample(s, c * (31.0 / 32.0) + 0.5 / 32.0).rgb;
}

float3 AcesSocketPass(float3 x) { return saturate((x * (2.446 * x + 0.046)) / (x * (2.448 * x + 0.515) + 0.151)); }
float3 HableSocketPass(float3 x) {
    const float A = 0.157, B = 0.452, C = 0.110, D = 0.217, E = 0.017, F = 0.287;
    return ((x * (A * x + C * B) + D * E) / (x * (A * x + B) + D * F)) - E / F;
}
float3 TonemapSocketPass(float3 hdr, float exposure, Texture3D lut, SamplerState s) {
    float3 c = hdr * exposure;
    c = lerp(AcesSocketPass(c), HableSocketPass(c) / HableSocketPass(float3(10.61, 11.54, 10.49)), 0.15);
    c = pow(c, 1.0 / 2.2);
    return lut.Sample(s, c * (31.0 / 32.0) + 0.5 / 32.0).rgb;
}

static const float3 kSsaoKernelChunkPass[24] = {
    float3(-0.08021, -0.01212, 0.05848),
    float3(0.06323, -0.07709, 0.01935),
    float3(-0.01540, 0.02133, 0.10294),
    float3(-0.00048, -0.10604, 0.04201),
    float3(-0.12146, 0.02795, 0.00959),
    float3(0.04738, -0.03789, 0.12513),
    float3(-0.01822, -0.11232, 0.10708),
    float3(0.15289, 0.07918, 0.03912),
    float3(-0.15927, 0.00387, 0.12091),
    float3(-0.07336, 0.18774, 0.10345),
    float3(-0.05210, 0.21166, 0.13472),
    float3(-0.04578, -0.07887, 0.27430),
    float3(0.31699, 0.04681, 0.05433),
    float3(0.14109, -0.29822, 0.15395),
    float3(-0.21708, 0.29158, 0.18138),
    float3(-0.28267, 0.05322, 0.34810),
    float3(-0.23040, 0.18326, 0.40414),
    float3(0.16161, -0.36262, 0.38290),
    float3(0.41536, -0.43080, 0.09708),
    float3(0.03988, 0.52091, 0.40993),
    float3(0.41122, -0.40649, 0.43736),
    float3(-0.36802, -0.60689, 0.34477),
    float3(0.63023, -0.24256, 0.52644),
    float3(-0.00883, -0.86632, 0.32853)
};
float SsaoChunkPass(float2 uv, float3 viewPos, float3 viewNrm, float2 noiseScale) {
    float3 rv = gNoise.Sample(gPointWrap, uv * noiseScale).xyz * 2.0 - 1.0;
    float3 t = normalize(rv - viewNrm * dot(rv, viewNrm));
    float3x3 tbn = float3x3(t, cross(viewNrm, t), viewNrm);
    float occ = 0.0;
    [unroll]
    for (int i = 0; i < 24; ++i) {
        float3 sp = viewPos + mul(kSsaoKernelChunkPass[i], tbn) * 0.4;
        float4 pp = mul(gProj, float4(sp, 1.0));
        float2 suv = pp.xy / pp.w * float2(0.5, -0.5) + 0.5;
        float d = gLinearDepth.SampleLevel(gPointClamp, suv, 0);
        occ += (d <= sp.z - 0.02 ? 1.0 : 0.0) * smoothstep(0.0, 1.0, 0.75 / abs(viewPos.z - d));
    }
    return 1.0 - occ / 24.0;
}

struct CellPassOrderedOut {
    float4 Albedo   : SV_Target0;
    float4 Normal   : SV_Target1;
    float4 Material : SV_Target2;
    float2 Velocity : SV_Target3;
};
float2 OctWrapCellPassOrdered(float2 v) { return (1.0 - abs(v.yx)) * float2(v.x >= 0 ? 1 : -1, v.y >= 0 ? 1 : -1); }
float2 OctEncodeCellPassOrdered(float3 n) {
    n /= (abs(n.x) + abs(n.y) + abs(n.z));
    n.xy = n.z >= 0 ? n.xy : OctWrapCellPassOrdered(n.xy);
    return n.xy * 0.5 + 0.5;
}
CellPassOrderedOut MainCellPassOrdered(float4 pos : SV_Position, float3 nrm : NORMAL, float2 uv : TEXCOORD0, float4 curClip : TEXCOORD1, float4 prevClip : TEXCOORD2) {
    CellPassOrderedOut o;
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(2.0, 1.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 0.98, albedo.a);
    o.Normal = float4(OctEncodeCellPassOrdered(n), saturate(gRoughnessScale * 0.9), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.25, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
    return o;
}

static const float2 kPoisson492A[24] = {
    float2(-0.21696, 0.58313), float2(-0.46021, -0.18586), float2(-0.72181, 0.69186),
    float2(0.65672, 0.73759), float2(0.42668, 0.77647), float2(0.43083, 0.05370),
    float2(-0.52593, -0.16739), float2(0.63797, -0.05253), float2(0.63966, 0.20751),
    float2(-0.46449, -0.72908), float2(-0.53930, 0.13935), float2(0.44069, -0.00066),
    float2(-0.20137, -0.71584), float2(0.06353, -0.53010), float2(0.95868, 0.13673),
    float2(0.87670, 0.31961), float2(-0.73547, -0.19222), float2(0.77358, 0.52488),
    float2(-0.36156, 0.83634), float2(0.11212, 0.27892), float2(-0.32886, 0.31333),
    float2(0.69306, 0.41146), float2(0.32838, 0.74403), float2(0.86328, 0.16135)
};

struct ProbePassDenseOut {
    float4 Albedo   : SV_Target0;
    float4 Normal   : SV_Target1;
    float4 Material : SV_Target2;
    float2 Velocity : SV_Target3;
};
float2 OctWrapProbePassDense(float2 v) { return (1.0 - abs(v.yx)) * float2(v.x >= 0 ? 1 : -1, v.y >= 0 ? 1 : -1); }
float2 OctEncodeProbePassDense(float3 n) {
    n /= (abs(n.x) + abs(n.y) + abs(n.z));
    n.xy = n.z >= 0 ? n.xy : OctWrapProbePassDense(n.xy);
    return n.xy * 0.5 + 0.5;
}
ProbePassDenseOut MainProbePassDense(float4 pos : SV_Position, float3 nrm : NORMAL, float2 uv : TEXCOORD0, float4 curClip : TEXCOORD1, float4 prevClip : TEXCOORD2) {
    ProbePassDenseOut o;
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(4.0, 1.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 1.05, albedo.a);
    o.Normal = float4(OctEncodeProbePassDense(n), saturate(gRoughnessScale * 1.0), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.0, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
    return o;
}

static const float2 kPoissonDE0C[16] = {
    float2(0.83949, -0.07463), float2(0.47158, -0.61871), float2(0.24449, 0.20521),
    float2(0.32915, 0.73452), float2(-0.74174, -0.28631), float2(0.38644, 0.68437),
    float2(-0.52856, -0.17428), float2(0.22648, -0.40390), float2(0.49252, 0.31827),
    float2(0.87004, 0.15110), float2(0.93560, 0.01142), float2(-0.04384, -0.53313),
    float2(-0.17625, -0.44432), float2(0.58737, 0.60921), float2(0.74352, 0.59649),
    float2(0.47958, -0.37663)
};

float3 AcesReplicaPassDense(float3 x) { return saturate((x * (2.598 * x + 0.044)) / (x * (2.427 * x + 0.554) + 0.142)); }
float3 HableReplicaPassDense(float3 x) {
    const float A = 0.127, B = 0.501, C = 0.094, D = 0.211, E = 0.016, F = 0.303;
    return ((x * (A * x + C * B) + D * E) / (x * (A * x + B) + D * F)) - E / F;
}
float3 TonemapReplicaPassDense(float3 hdr, float exposure, Texture3D lut, SamplerState s) {
    float3 c = hdr * exposure;
    c = lerp(AcesReplicaPassDense(c), HableReplicaPassDense(c) / HableReplicaPassDense(float3(10.27, 10.41, 11.33)), 0.31);
    c = pow(c, 1.0 / 2.2);
    return lut.Sample(s, c * (31.0 / 32.0) + 0.5 / 32.0).rgb;
}

static const float3 kSsaoKernelInputPass[32] = {
    float3(0.07912, -0.00750, 0.06069),
    float3(0.08376, 0.01954, 0.05272),
    float3(-0.08857, -0.02608, 0.04681),
    float3(0.04341, -0.07039, 0.06932),
    float3(0.05286, -0.00149, 0.10106),
    float3(0.06786, -0.05225, 0.08685),
    float3(-0.02156, -0.11135, 0.06682),
    float3(-0.11518, -0.05744, 0.06246),
    float3(0.09314, -0.12332, 0.02307),
    float3(0.06896, 0.04983, 0.14855),
    float3(-0.08408, 0.16627, 0.02428),
    float3(-0.19700, 0.03587, 0.04986),
    float3(-0.19576, 0.00892, 0.11371),
    float3(-0.01035, -0.14717, 0.20001),
    float3(-0.11416, -0.02087, 0.24629),
    float3(-0.23509, -0.07551, 0.16639),
    float3(-0.06514, -0.30994, 0.07293),
    float3(0.07827, 0.14335, 0.31408),
    float3(-0.17883, 0.22116, 0.25914),
    float3(-0.41156, -0.04230, 0.05435),
    float3(0.30243, -0.14779, 0.30101),
    float3(0.25450, 0.32548, 0.25893),
    float3(-0.37237, -0.14549, 0.34090),
    float3(0.12599, 0.37229, 0.40581),
    float3(0.13072, -0.54498, 0.23119),
    float3(-0.63298, -0.07404, 0.12436),
    float3(0.44969, 0.49726, 0.17983),
    float3(0.25542, -0.36924, 0.58915),
    float3(0.36117, 0.60729, 0.35126),
    float3(0.71305, -0.39749, 0.19429),
    float3(0.83700, 0.29862, 0.06455),
    float3(0.63000, 0.37649, 0.59471)
};
float SsaoInputPass(float2 uv, float3 viewPos, float3 viewNrm, float2 noiseScale) {
    float3 rv = gNoise.Sample(gPointWrap, uv * noiseScale).xyz * 2.0 - 1.0;
    float3 t = normalize(rv - viewNrm * dot(rv, viewNrm));
    float3x3 tbn = float3x3(t, cross(viewNrm, t), viewNrm);
    float occ = 0.0;
    [unroll]
    for (int i = 0; i < 32; ++i) {
        float3 sp = viewPos + mul(kSsaoKernelInputPass[i], tbn) * 1.0;
        float4 pp = mul(gProj, float4(sp, 1.0));
        float2 suv = pp.xy / pp.w * float2(0.5, -0.5) + 0.5;
        float d = gLinearDepth.SampleLevel(gPointClamp, suv, 0);
        occ += (d <= sp.z - 0.025 ? 1.0 : 0.0) * smoothstep(0.0, 1.0, 0.5 / abs(viewPos.z - d));
    }
    return 1.0 - occ / 32.0;
}

float3 KarisLayerPassLocal(float3 c) { return c / (1.0 + dot(c, float3(0.2126, 0.7152, 0.0722))); }
float3 DownLayerPassLocal(Texture2D src, SamplerState s, float2 uv, float2 texel) {
    float3 a = src.Sample(s, uv + texel * float2(-2, -2)).rgb, b = src.Sample(s, uv + texel * float2(0, -2)).rgb, c = src.Sample(s, uv + texel * float2(2, -2)).rgb;
    float3 d = src.Sample(s, uv + texel * float2(-1, -1)).rgb, e = src.Sample(s, uv + texel * float2(1, -1)).rgb;
    float3 f = src.Sample(s, uv + texel * float2(-2, 0)).rgb, g = src.Sample(s, uv).rgb, h = src.Sample(s, uv + texel * float2(2, 0)).rgb;
    float3 i = src.Sample(s, uv + texel * float2(-1, 1)).rgb, j = src.Sample(s, uv + texel * float2(1, 1)).rgb;
    float3 k = src.Sample(s, uv + texel * float2(-2, 2)).rgb, l = src.Sample(s, uv + texel * float2(0, 2)).rgb, m = src.Sample(s, uv + texel * float2(2, 2)).rgb;
    float3 g0 = KarisLayerPassLocal((a + b + f + g) * 0.25), g1 = KarisLayerPassLocal((b + c + g + h) * 0.25), g2 = KarisLayerPassLocal((f + g + k + l) * 0.25), g3 = KarisLayerPassLocal((g + h + l + m) * 0.25), g4 = KarisLayerPassLocal((d + e + i + j) * 0.25);
    return g0 * 0.125 + g1 * 0.125 + g2 * 0.125 + g3 * 0.125 + g4 * 0.5;
}
float3 UpLayerPassLocal(Texture2D src, SamplerState s, float2 uv, float2 texel, float radius) {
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
    return sum * (1.0 / 16.0) * 1.02;
}

static const float3 kSsaoKernelChannelPassDense[48] = {
    float3(0.06857, 0.06548, 0.03179),
    float3(-0.06668, -0.01418, 0.07370),
    float3(-0.00400, 0.08280, 0.05867),
    float3(0.00701, -0.01742, 0.10180),
    float3(0.03721, 0.09864, 0.01320),
    float3(-0.01245, 0.04631, 0.09874),
    float3(-0.08492, 0.02085, 0.07324),
    float3(0.06351, 0.06255, 0.07905),
    float3(-0.08622, 0.08619, 0.02759),
    float3(0.04335, 0.11246, 0.05294),
    float3(-0.07764, 0.11413, 0.01690),
    float3(0.09448, -0.06825, 0.09001),
    float3(0.10269, 0.01481, 0.11683),
    float3(0.06691, 0.15117, 0.01524),
    float3(-0.03493, -0.02031, 0.17188),
    float3(-0.11095, 0.09838, 0.11540),
    float3(0.05608, -0.15749, 0.10978),
    float3(0.03747, 0.10189, 0.18313),
    float3(0.16563, -0.12576, 0.08991),
    float3(0.05170, -0.14771, 0.18330),
    float3(0.10069, 0.15612, 0.17650),
    float3(0.16867, -0.15753, 0.14444),
    float3(0.00745, -0.18701, 0.22029),
    float3(-0.22877, 0.06522, 0.19350),
    float3(0.25133, -0.04701, 0.20062),
    float3(0.16830, -0.15667, 0.25605),
    float3(-0.30679, 0.07257, 0.18209),
    float3(0.23255, 0.18234, 0.24641),
    float3(-0.34383, -0.05454, 0.20940),
    float3(-0.21083, -0.22203, 0.29979),
    float3(-0.42106, -0.04749, 0.15608),
    float3(-0.03296, 0.26348, 0.39432),
    float3(-0.24542, 0.34090, 0.27121),
    float3(-0.04198, -0.12948, 0.50745),
    float3(-0.30731, -0.16277, 0.42812),
    float3(-0.32225, 0.35258, 0.32638),
    float3(-0.19515, -0.50671, 0.26963),
    float3(-0.06170, -0.15425, 0.61264),
    float3(-0.40336, 0.39905, 0.34502),
    float3(0.29640, 0.29845, 0.55219),
    float3(-0.07990, -0.60228, 0.39561),
    float3(-0.31983, -0.17045, 0.66420),
    float3(-0.63855, -0.42897, 0.17566),
    float3(-0.66685, -0.45378, 0.15975),
    float3(0.47618, -0.08782, 0.70619),
    float3(-0.19547, -0.84585, 0.20061),
    float3(0.19841, 0.67576, 0.60208),
    float3(0.33533, 0.53314, 0.72833)
};
float SsaoChannelPassDense(float2 uv, float3 viewPos, float3 viewNrm, float2 noiseScale) {
    float3 rv = gNoise.Sample(gPointWrap, uv * noiseScale).xyz * 2.0 - 1.0;
    float3 t = normalize(rv - viewNrm * dot(rv, viewNrm));
    float3x3 tbn = float3x3(t, cross(viewNrm, t), viewNrm);
    float occ = 0.0;
    [unroll]
    for (int i = 0; i < 48; ++i) {
        float3 sp = viewPos + mul(kSsaoKernelChannelPassDense[i], tbn) * 0.75;
        float4 pp = mul(gProj, float4(sp, 1.0));
        float2 suv = pp.xy / pp.w * float2(0.5, -0.5) + 0.5;
        float d = gLinearDepth.SampleLevel(gPointClamp, suv, 0);
        occ += (d <= sp.z - 0.02 ? 1.0 : 0.0) * smoothstep(0.0, 1.0, 1.0 / abs(viewPos.z - d));
    }
    return 1.0 - occ / 48.0;
}

