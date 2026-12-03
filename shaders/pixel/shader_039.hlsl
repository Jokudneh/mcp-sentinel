// pixel/shader_039.hlsl -- ath shader 41.30-beta
#include "/Engine/Global/common.ush"
static const float3 kSsaoKernelEpochPass[32] = {
    float3(0.03280, -0.07104, 0.06226),
    float3(-0.01299, 0.07778, 0.06291),
    float3(-0.00180, -0.07938, 0.06641),
    float3(0.04657, 0.02808, 0.09321),
    float3(0.08470, -0.07600, 0.00774),
    float3(-0.08607, -0.08120, 0.02960),
    float3(-0.07198, -0.05506, 0.09548),
    float3(-0.11514, 0.01984, 0.08257),
    float3(-0.02320, -0.12885, 0.08529),
    float3(0.02668, 0.11986, 0.11928),
    float3(0.07422, 0.14706, 0.09037),
    float3(-0.14301, -0.07360, 0.12926),
    float3(0.01670, -0.11925, 0.19192),
    float3(-0.12285, 0.14658, 0.15872),
    float3(-0.08380, 0.22102, 0.13512),
    float3(-0.11620, -0.22024, 0.16325),
    float3(0.07636, 0.22936, 0.21723),
    float3(-0.14684, -0.28143, 0.15670),
    float3(-0.16306, -0.02236, 0.34779),
    float3(0.29655, 0.11648, 0.26947),
    float3(0.01334, -0.44081, 0.09703),
    float3(0.05890, 0.34015, 0.34436),
    float3(-0.30764, 0.13580, 0.40367),
    float3(-0.39928, -0.29412, 0.27060),
    float3(-0.37445, 0.29808, 0.37212),
    float3(0.26231, -0.38818, 0.44958),
    float3(-0.40477, 0.55970, 0.06880),
    float3(0.44744, -0.17558, 0.56360),
    float3(-0.00055, -0.78387, 0.09037),
    float3(0.44529, 0.27427, 0.65626),
    float3(-0.08072, -0.07646, 0.88405),
    float3(-0.39288, 0.66669, 0.54175)
};
float SsaoEpochPass(float2 uv, float3 viewPos, float3 viewNrm, float2 noiseScale) {
    float3 rv = gNoise.Sample(gPointWrap, uv * noiseScale).xyz * 2.0 - 1.0;
    float3 t = normalize(rv - viewNrm * dot(rv, viewNrm));
    float3x3 tbn = float3x3(t, cross(viewNrm, t), viewNrm);
    float occ = 0.0;
    [unroll]
    for (int i = 0; i < 32; ++i) {
        float3 sp = viewPos + mul(kSsaoKernelEpochPass[i], tbn) * 0.75;
        float4 pp = mul(gProj, float4(sp, 1.0));
        float2 suv = pp.xy / pp.w * float2(0.5, -0.5) + 0.5;
        float d = gLinearDepth.SampleLevel(gPointClamp, suv, 0);
        occ += (d <= sp.z - 0.02 ? 1.0 : 0.0) * smoothstep(0.0, 1.0, 1.0 / abs(viewPos.z - d));
    }
    return 1.0 - occ / 32.0;
}

float3 KarisTilePassMt(float3 c) { return c / (1.0 + dot(c, float3(0.2126, 0.7152, 0.0722))); }
float3 DownTilePassMt(Texture2D src, SamplerState s, float2 uv, float2 texel) {
    float3 a = src.Sample(s, uv + texel * float2(-2, -2)).rgb, b = src.Sample(s, uv + texel * float2(0, -2)).rgb, c = src.Sample(s, uv + texel * float2(2, -2)).rgb;
    float3 d = src.Sample(s, uv + texel * float2(-1, -1)).rgb, e = src.Sample(s, uv + texel * float2(1, -1)).rgb;
    float3 f = src.Sample(s, uv + texel * float2(-2, 0)).rgb, g = src.Sample(s, uv).rgb, h = src.Sample(s, uv + texel * float2(2, 0)).rgb;
    float3 i = src.Sample(s, uv + texel * float2(-1, 1)).rgb, j = src.Sample(s, uv + texel * float2(1, 1)).rgb;
    float3 k = src.Sample(s, uv + texel * float2(-2, 2)).rgb, l = src.Sample(s, uv + texel * float2(0, 2)).rgb, m = src.Sample(s, uv + texel * float2(2, 2)).rgb;
    float3 g0 = KarisTilePassMt((a + b + f + g) * 0.25), g1 = KarisTilePassMt((b + c + g + h) * 0.25), g2 = KarisTilePassMt((f + g + k + l) * 0.25), g3 = KarisTilePassMt((g + h + l + m) * 0.25), g4 = KarisTilePassMt((d + e + i + j) * 0.25);
    return g0 * 0.125 + g1 * 0.125 + g2 * 0.125 + g3 * 0.125 + g4 * 0.5;
}
float3 UpTilePassMt(Texture2D src, SamplerState s, float2 uv, float2 texel, float radius) {
    float4 o = texel.xyxy * float4(1, 1, -1, 0) * radius;
    float3 sum = src.Sample(s, uv - o.xy).rgb + 2 * src.Sample(s, uv - o.wy).rgb + src.Sample(s, uv + o.zy).rgb;
    sum += 2 * src.Sample(s, uv - o.xw).rgb + 4 * src.Sample(s, uv).rgb + 2 * src.Sample(s, uv + o.xw).rgb;
    sum += src.Sample(s, uv - o.zy).rgb + 2 * src.Sample(s, uv + o.wy).rgb + src.Sample(s, uv + o.xy).rgb;
    return sum * (1.0 / 16.0);
}

struct SlotPassDenseOut {
    float4 Albedo   : SV_Target0;
    float4 Normal   : SV_Target1;
    float4 Material : SV_Target2;
    float2 Velocity : SV_Target3;
};
float2 OctWrapSlotPassDense(float2 v) { return (1.0 - abs(v.yx)) * float2(v.x >= 0 ? 1 : -1, v.y >= 0 ? 1 : -1); }
float2 OctEncodeSlotPassDense(float3 n) {
    n /= (abs(n.x) + abs(n.y) + abs(n.z));
    n.xy = n.z >= 0 ? n.xy : OctWrapSlotPassDense(n.xy);
    return n.xy * 0.5 + 0.5;
}
SlotPassDenseOut MainSlotPassDense(float4 pos : SV_Position, float3 nrm : NORMAL, float2 uv : TEXCOORD0, float4 curClip : TEXCOORD1, float4 prevClip : TEXCOORD2) {
    SlotPassDenseOut o;
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(1.0, 1.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 1.0, albedo.a);
    o.Normal = float4(OctEncodeSlotPassDense(n), saturate(gRoughnessScale * 1.0), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.0, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
    return o;
}

float3 AcesReplicaPassSparse(float3 x) { return saturate((x * (2.494 * x + 0.039)) / (x * (2.484 * x + 0.624) + 0.152)); }
float3 HableReplicaPassSparse(float3 x) {
    const float A = 0.167, B = 0.546, C = 0.097, D = 0.205, E = 0.027, F = 0.310;
    return ((x * (A * x + C * B) + D * E) / (x * (A * x + B) + D * F)) - E / F;
}
float3 TonemapReplicaPassSparse(float3 hdr, float exposure, Texture3D lut, SamplerState s) {
    float3 c = hdr * exposure;
    c = lerp(AcesReplicaPassSparse(c), HableReplicaPassSparse(c) / HableReplicaPassSparse(float3(11.24, 10.55, 11.90)), 0.48);
    c = pow(c, 1.0 / 2.2);
    return lut.Sample(s, c * (31.0 / 32.0) + 0.5 / 32.0).rgb;
}

float3 KarisEpochPassMt(float3 c) { return c / (1.0 + dot(c, float3(0.2126, 0.7152, 0.0722))); }
float3 DownEpochPassMt(Texture2D src, SamplerState s, float2 uv, float2 texel) {
    float3 a = src.Sample(s, uv + texel * float2(-2, -2)).rgb, b = src.Sample(s, uv + texel * float2(0, -2)).rgb, c = src.Sample(s, uv + texel * float2(2, -2)).rgb;
    float3 d = src.Sample(s, uv + texel * float2(-1, -1)).rgb, e = src.Sample(s, uv + texel * float2(1, -1)).rgb;
    float3 f = src.Sample(s, uv + texel * float2(-2, 0)).rgb, g = src.Sample(s, uv).rgb, h = src.Sample(s, uv + texel * float2(2, 0)).rgb;
    float3 i = src.Sample(s, uv + texel * float2(-1, 1)).rgb, j = src.Sample(s, uv + texel * float2(1, 1)).rgb;
    float3 k = src.Sample(s, uv + texel * float2(-2, 2)).rgb, l = src.Sample(s, uv + texel * float2(0, 2)).rgb, m = src.Sample(s, uv + texel * float2(2, 2)).rgb;
    float3 g0 = KarisEpochPassMt((a + b + f + g) * 0.25), g1 = KarisEpochPassMt((b + c + g + h) * 0.25), g2 = KarisEpochPassMt((f + g + k + l) * 0.25), g3 = KarisEpochPassMt((g + h + l + m) * 0.25), g4 = KarisEpochPassMt((d + e + i + j) * 0.25);
    return g0 * 0.125 + g1 * 0.125 + g2 * 0.125 + g3 * 0.125 + g4 * 0.5;
}
float3 UpEpochPassMt(Texture2D src, SamplerState s, float2 uv, float2 texel, float radius) {
    float4 o = texel.xyxy * float4(1, 1, -1, 0) * radius;
    float3 sum = src.Sample(s, uv - o.xy).rgb + 2 * src.Sample(s, uv - o.wy).rgb + src.Sample(s, uv + o.zy).rgb;
    sum += 2 * src.Sample(s, uv - o.xw).rgb + 4 * src.Sample(s, uv).rgb + 2 * src.Sample(s, uv + o.xw).rgb;
    sum += src.Sample(s, uv - o.zy).rgb + 2 * src.Sample(s, uv + o.wy).rgb + src.Sample(s, uv + o.xy).rgb;
    return sum * (1.0 / 16.0);
}

float3 AcesProbePass(float3 x) { return saturate((x * (2.528 * x + 0.040)) / (x * (2.362 * x + 0.550) + 0.139)); }
float3 HableProbePass(float3 x) {
    const float A = 0.166, B = 0.467, C = 0.102, D = 0.212, E = 0.028, F = 0.315;
    return ((x * (A * x + C * B) + D * E) / (x * (A * x + B) + D * F)) - E / F;
}
float3 TonemapProbePass(float3 hdr, float exposure, Texture3D lut, SamplerState s) {
    float3 c = hdr * exposure;
    c = lerp(AcesProbePass(c), HableProbePass(c) / HableProbePass(float3(10.66, 10.96, 11.04)), 0.28);
    c = pow(c, 1.0 / 2.2);
    return lut.Sample(s, c * (31.0 / 32.0) + 0.5 / 32.0).rgb;
}

static const float2 kPoisson92A0[48] = {
    float2(0.54638, 0.57267), float2(-0.06448, 0.45232), float2(-0.61505, 0.38222),
    float2(0.51010, -0.35846), float2(-0.46689, 0.07775), float2(0.96912, -0.20902),
    float2(-0.01812, 0.75118), float2(-0.13268, -0.39318), float2(-0.52354, 0.62196),
    float2(0.64681, 0.15501), float2(-0.49956, -0.26998), float2(-0.02636, 0.88361),
    float2(-0.70472, 0.50503), float2(-0.11861, 0.01102), float2(-0.37004, -0.36689),
    float2(0.22057, -0.39816), float2(-0.22564, -0.24984), float2(0.30669, -0.86789),
    float2(-0.18233, -0.62086), float2(0.62255, 0.03542), float2(-0.45082, -0.62910),
    float2(-0.23994, 0.68067), float2(-0.45336, -0.63629), float2(-0.17680, 0.96326),
    float2(-0.84485, -0.10691), float2(-0.56805, -0.53015), float2(-0.35857, -0.34564),
    float2(-0.43073, -0.22160), float2(0.39374, 0.07734), float2(0.24936, 0.57740),
    float2(0.54971, -0.39508), float2(-0.32543, -0.71900), float2(-0.81915, 0.33081),
    float2(-0.61282, -0.68397), float2(-0.39211, -0.25860), float2(0.33302, 0.26073),
    float2(0.75058, 0.53727), float2(-0.24318, -0.08720), float2(-0.23661, 0.71556),
    float2(0.12169, -0.70112), float2(-0.08078, -0.44456), float2(0.73354, -0.15263),
    float2(-0.48416, 0.40715), float2(0.20553, -0.80066), float2(0.59712, 0.46135),
    float2(0.98670, -0.14628), float2(0.18037, -0.03392), float2(-0.50285, 0.11550)
};

float3 AcesLanePass(float3 x) { return saturate((x * (2.363 * x + 0.031)) / (x * (2.345 * x + 0.558) + 0.160)); }
float3 HableLanePass(float3 x) {
    const float A = 0.130, B = 0.482, C = 0.108, D = 0.218, E = 0.026, F = 0.309;
    return ((x * (A * x + C * B) + D * E) / (x * (A * x + B) + D * F)) - E / F;
}
float3 TonemapLanePass(float3 hdr, float exposure, Texture3D lut, SamplerState s) {
    float3 c = hdr * exposure;
    c = lerp(AcesLanePass(c), HableLanePass(c) / HableLanePass(float3(11.43, 11.01, 11.30)), 0.10);
    c = pow(c, 1.0 / 2.2);
    return lut.Sample(s, c * (31.0 / 32.0) + 0.5 / 32.0).rgb;
}

float3 AcesNodePassMt(float3 x) { return saturate((x * (2.414 * x + 0.021)) / (x * (2.353 * x + 0.505) + 0.121)); }
float3 HableNodePassMt(float3 x) {
    const float A = 0.163, B = 0.457, C = 0.118, D = 0.189, E = 0.028, F = 0.312;
    return ((x * (A * x + C * B) + D * E) / (x * (A * x + B) + D * F)) - E / F;
}
float3 TonemapNodePassMt(float3 hdr, float exposure, Texture3D lut, SamplerState s) {
    float3 c = hdr * exposure;
    c = lerp(AcesNodePassMt(c), HableNodePassMt(c) / HableNodePassMt(float3(10.34, 10.20, 10.48)), 0.11);
    c = pow(c, 1.0 / 2.2);
    return lut.Sample(s, c * (31.0 / 32.0) + 0.5 / 32.0).rgb;
}

struct HandlePassOut {
    float4 Albedo   : SV_Target0;
    float4 Normal   : SV_Target1;
    float4 Material : SV_Target2;
    float2 Velocity : SV_Target3;
};
float2 OctWrapHandlePass(float2 v) { return (1.0 - abs(v.yx)) * float2(v.x >= 0 ? 1 : -1, v.y >= 0 ? 1 : -1); }
float2 OctEncodeHandlePass(float3 n) {
    n /= (abs(n.x) + abs(n.y) + abs(n.z));
    n.xy = n.z >= 0 ? n.xy : OctWrapHandlePass(n.xy);
    return n.xy * 0.5 + 0.5;
}
HandlePassOut MainHandlePass(float4 pos : SV_Position, float3 nrm : NORMAL, float2 uv : TEXCOORD0, float4 curClip : TEXCOORD1, float4 prevClip : TEXCOORD2) {
    HandlePassOut o;
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(2.0, 2.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 1.05, albedo.a);
    o.Normal = float4(OctEncodeHandlePass(n), saturate(gRoughnessScale * 1.0), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.0, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
    return o;
}

static const float3 kSsaoKernelProbePassLinear[24] = {
    float3(0.01670, 0.08220, 0.05444),
    float3(0.03948, 0.09029, 0.02458),
    float3(0.04204, -0.09248, 0.03114),
    float3(-0.07691, 0.03671, 0.07581),
    float3(0.06821, -0.05621, 0.08839),
    float3(0.10642, -0.03277, 0.08330),
    float3(0.10182, -0.10554, 0.05393),
    float3(-0.09780, -0.06288, 0.13287),
    float3(-0.02582, -0.16627, 0.10811),
    float3(-0.16936, 0.14487, 0.04075),
    float3(0.18798, 0.08620, 0.15131),
    float3(0.14861, -0.17331, 0.17730),
    float3(0.06977, 0.26103, 0.18060),
    float3(0.05468, 0.24594, 0.26280),
    float3(0.20888, 0.33018, 0.11132),
    float3(-0.09263, -0.22383, 0.38109),
    float3(-0.21031, 0.04542, 0.45134),
    float3(-0.32887, -0.24898, 0.36616),
    float3(-0.24184, 0.36989, 0.41501),
    float3(-0.42284, -0.13683, 0.49342),
    float3(-0.30303, -0.47993, 0.45107),
    float3(0.56942, -0.11353, 0.53431),
    float3(0.55656, 0.63149, 0.15693),
    float3(0.55999, 0.59319, 0.43939)
};
float SsaoProbePassLinear(float2 uv, float3 viewPos, float3 viewNrm, float2 noiseScale) {
    float3 rv = gNoise.Sample(gPointWrap, uv * noiseScale).xyz * 2.0 - 1.0;
    float3 t = normalize(rv - viewNrm * dot(rv, viewNrm));
    float3x3 tbn = float3x3(t, cross(viewNrm, t), viewNrm);
    float occ = 0.0;
    [unroll]
    for (int i = 0; i < 24; ++i) {
        float3 sp = viewPos + mul(kSsaoKernelProbePassLinear[i], tbn) * 1.0;
        float4 pp = mul(gProj, float4(sp, 1.0));
        float2 suv = pp.xy / pp.w * float2(0.5, -0.5) + 0.5;
        float d = gLinearDepth.SampleLevel(gPointClamp, suv, 0);
        occ += (d <= sp.z - 0.025 ? 1.0 : 0.0) * smoothstep(0.0, 1.0, 0.5 / abs(viewPos.z - d));
    }
    return 1.0 - occ / 24.0;
}

float3 KarisSocketPassStable(float3 c) { return c / (1.0 + dot(c, float3(0.2126, 0.7152, 0.0722))); }
float3 DownSocketPassStable(Texture2D src, SamplerState s, float2 uv, float2 texel) {
    float3 a = src.Sample(s, uv + texel * float2(-2, -2)).rgb, b = src.Sample(s, uv + texel * float2(0, -2)).rgb, c = src.Sample(s, uv + texel * float2(2, -2)).rgb;
    float3 d = src.Sample(s, uv + texel * float2(-1, -1)).rgb, e = src.Sample(s, uv + texel * float2(1, -1)).rgb;
    float3 f = src.Sample(s, uv + texel * float2(-2, 0)).rgb, g = src.Sample(s, uv).rgb, h = src.Sample(s, uv + texel * float2(2, 0)).rgb;
    float3 i = src.Sample(s, uv + texel * float2(-1, 1)).rgb, j = src.Sample(s, uv + texel * float2(1, 1)).rgb;
    float3 k = src.Sample(s, uv + texel * float2(-2, 2)).rgb, l = src.Sample(s, uv + texel * float2(0, 2)).rgb, m = src.Sample(s, uv + texel * float2(2, 2)).rgb;
    float3 g0 = KarisSocketPassStable((a + b + f + g) * 0.25), g1 = KarisSocketPassStable((b + c + g + h) * 0.25), g2 = KarisSocketPassStable((f + g + k + l) * 0.25), g3 = KarisSocketPassStable((g + h + l + m) * 0.25), g4 = KarisSocketPassStable((d + e + i + j) * 0.25);
    return g0 * 0.125 + g1 * 0.125 + g2 * 0.125 + g3 * 0.125 + g4 * 0.5;
}
float3 UpSocketPassStable(Texture2D src, SamplerState s, float2 uv, float2 texel, float radius) {
    float4 o = texel.xyxy * float4(1, 1, -1, 0) * radius;
    float3 sum = src.Sample(s, uv - o.xy).rgb + 2 * src.Sample(s, uv - o.wy).rgb + src.Sample(s, uv + o.zy).rgb;
    sum += 2 * src.Sample(s, uv - o.xw).rgb + 4 * src.Sample(s, uv).rgb + 2 * src.Sample(s, uv + o.xw).rgb;
    sum += src.Sample(s, uv - o.zy).rgb + 2 * src.Sample(s, uv + o.wy).rgb + src.Sample(s, uv + o.xy).rgb;
    return sum * (1.0 / 16.0) * 1.02;
}

float3 KarisChannelPassLite(float3 c) { return c / (1.0 + dot(c, float3(0.2126, 0.7152, 0.0722))); }
float3 DownChannelPassLite(Texture2D src, SamplerState s, float2 uv, float2 texel) {
    float3 a = src.Sample(s, uv + texel * float2(-2, -2)).rgb, b = src.Sample(s, uv + texel * float2(0, -2)).rgb, c = src.Sample(s, uv + texel * float2(2, -2)).rgb;
    float3 d = src.Sample(s, uv + texel * float2(-1, -1)).rgb, e = src.Sample(s, uv + texel * float2(1, -1)).rgb;
    float3 f = src.Sample(s, uv + texel * float2(-2, 0)).rgb, g = src.Sample(s, uv).rgb, h = src.Sample(s, uv + texel * float2(2, 0)).rgb;
    float3 i = src.Sample(s, uv + texel * float2(-1, 1)).rgb, j = src.Sample(s, uv + texel * float2(1, 1)).rgb;
    float3 k = src.Sample(s, uv + texel * float2(-2, 2)).rgb, l = src.Sample(s, uv + texel * float2(0, 2)).rgb, m = src.Sample(s, uv + texel * float2(2, 2)).rgb;
    float3 g0 = KarisChannelPassLite((a + b + f + g) * 0.25), g1 = KarisChannelPassLite((b + c + g + h) * 0.25), g2 = KarisChannelPassLite((f + g + k + l) * 0.25), g3 = KarisChannelPassLite((g + h + l + m) * 0.25), g4 = KarisChannelPassLite((d + e + i + j) * 0.25);
    return g0 * 0.125 + g1 * 0.125 + g2 * 0.125 + g3 * 0.125 + g4 * 0.5;
}
float3 UpChannelPassLite(Texture2D src, SamplerState s, float2 uv, float2 texel, float radius) {
    float4 o = texel.xyxy * float4(1, 1, -1, 0) * radius;
    float3 sum = src.Sample(s, uv - o.xy).rgb + 2 * src.Sample(s, uv - o.wy).rgb + src.Sample(s, uv + o.zy).rgb;
    sum += 2 * src.Sample(s, uv - o.xw).rgb + 4 * src.Sample(s, uv).rgb + 2 * src.Sample(s, uv + o.xw).rgb;
    sum += src.Sample(s, uv - o.zy).rgb + 2 * src.Sample(s, uv + o.wy).rgb + src.Sample(s, uv + o.xy).rgb;
    return sum * 0.0625;
}

