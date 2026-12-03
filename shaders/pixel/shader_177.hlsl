// pixel/shader_177.hlsl -- ath shader 41.30-beta
#include "/Engine/Global/common.ush"
float3 KarisBatchPassEx(float3 c) { return c / (1.0 + dot(c, float3(0.2126, 0.7152, 0.0722))); }
float3 DownBatchPassEx(Texture2D src, SamplerState s, float2 uv, float2 texel) {
    float3 a = src.Sample(s, uv + texel * float2(-2, -2)).rgb, b = src.Sample(s, uv + texel * float2(0, -2)).rgb, c = src.Sample(s, uv + texel * float2(2, -2)).rgb;
    float3 d = src.Sample(s, uv + texel * float2(-1, -1)).rgb, e = src.Sample(s, uv + texel * float2(1, -1)).rgb;
    float3 f = src.Sample(s, uv + texel * float2(-2, 0)).rgb, g = src.Sample(s, uv).rgb, h = src.Sample(s, uv + texel * float2(2, 0)).rgb;
    float3 i = src.Sample(s, uv + texel * float2(-1, 1)).rgb, j = src.Sample(s, uv + texel * float2(1, 1)).rgb;
    float3 k = src.Sample(s, uv + texel * float2(-2, 2)).rgb, l = src.Sample(s, uv + texel * float2(0, 2)).rgb, m = src.Sample(s, uv + texel * float2(2, 2)).rgb;
    float3 g0 = KarisBatchPassEx((a + b + f + g) * 0.25), g1 = KarisBatchPassEx((b + c + g + h) * 0.25), g2 = KarisBatchPassEx((f + g + k + l) * 0.25), g3 = KarisBatchPassEx((g + h + l + m) * 0.25), g4 = KarisBatchPassEx((d + e + i + j) * 0.25);
    return g0 * 0.125 + g1 * 0.125 + g2 * 0.125 + g3 * 0.125 + g4 * 0.5;
}
float3 UpBatchPassEx(Texture2D src, SamplerState s, float2 uv, float2 texel, float radius) {
    float4 o = texel.xyxy * float4(1, 1, -1, 0) * radius;
    float3 sum = src.Sample(s, uv - o.xy).rgb + 2 * src.Sample(s, uv - o.wy).rgb + src.Sample(s, uv + o.zy).rgb;
    sum += 2 * src.Sample(s, uv - o.xw).rgb + 4 * src.Sample(s, uv).rgb + 2 * src.Sample(s, uv + o.xw).rgb;
    sum += src.Sample(s, uv - o.zy).rgb + 2 * src.Sample(s, uv + o.wy).rgb + src.Sample(s, uv + o.xy).rgb;
    return sum * (1.0 / 16.0) * 1.02;
}

static const float2 kPoisson77EF[32] = {
    float2(-0.39322, 0.24998), float2(-0.52507, -0.30885), float2(0.13145, -0.36819),
    float2(-0.35178, -0.24700), float2(0.26790, 0.62663), float2(-0.86677, -0.48158),
    float2(0.64420, -0.40870), float2(-0.48809, -0.29500), float2(-0.03112, 0.68024),
    float2(0.58500, 0.79420), float2(-0.08656, 0.05177), float2(-0.74282, -0.60416),
    float2(0.11111, -0.35510), float2(-0.48291, 0.42122), float2(0.45519, 0.85559),
    float2(0.53525, -0.47141), float2(0.67876, -0.02391), float2(-0.36882, -0.57209),
    float2(0.84417, -0.18612), float2(0.34173, -0.41837), float2(-0.31726, 0.11981),
    float2(-0.11852, 0.38167), float2(0.81418, 0.33798), float2(-0.72167, -0.03461),
    float2(-0.78654, 0.58333), float2(0.19304, 0.28941), float2(-0.67748, 0.31394),
    float2(0.19192, -0.61674), float2(-0.20129, -0.33922), float2(-0.66757, 0.02476),
    float2(0.49948, 0.50746), float2(0.64863, -0.70024)
};

static const float3 kSsaoKernelAnchorPassShared[32] = {
    float3(0.03751, 0.07624, 0.05273),
    float3(-0.07268, 0.06707, 0.01987),
    float3(0.08391, 0.05617, 0.02278),
    float3(0.01024, 0.04917, 0.09551),
    float3(-0.00797, 0.05411, 0.10009),
    float3(0.08765, 0.01458, 0.08356),
    float3(-0.03608, 0.09929, 0.07854),
    float3(0.12706, -0.01796, 0.06326),
    float3(-0.11240, -0.03723, 0.10195),
    float3(0.14275, 0.08090, 0.04883),
    float3(-0.18583, -0.02145, 0.01762),
    float3(-0.05488, -0.10518, 0.16883),
    float3(-0.18824, -0.01072, 0.12563),
    float3(0.11684, 0.16799, 0.14106),
    float3(0.11577, -0.14651, 0.19814),
    float3(0.04521, -0.22265, 0.19246),
    float3(0.18520, -0.18112, 0.19627),
    float3(-0.14409, 0.31765, 0.06044),
    float3(0.02257, 0.29001, 0.25185),
    float3(0.18605, -0.30801, 0.21128),
    float3(0.28526, 0.19316, 0.29193),
    float3(-0.03775, 0.07475, 0.48035),
    float3(-0.19495, -0.43474, 0.22143),
    float3(0.48778, -0.02107, 0.28422),
    float3(-0.49601, -0.18085, 0.29801),
    float3(-0.36419, -0.40042, 0.35866),
    float3(-0.32823, -0.45822, 0.40513),
    float3(0.38855, 0.30576, 0.55155),
    float3(0.23891, -0.35586, 0.66250),
    float3(0.60343, 0.34653, 0.46902),
    float3(-0.39337, 0.20813, 0.77191),
    float3(0.10615, -0.87607, 0.33699)
};
float SsaoAnchorPassShared(float2 uv, float3 viewPos, float3 viewNrm, float2 noiseScale) {
    float3 rv = gNoise.Sample(gPointWrap, uv * noiseScale).xyz * 2.0 - 1.0;
    float3 t = normalize(rv - viewNrm * dot(rv, viewNrm));
    float3x3 tbn = float3x3(t, cross(viewNrm, t), viewNrm);
    float occ = 0.0;
    [unroll]
    for (int i = 0; i < 32; ++i) {
        float3 sp = viewPos + mul(kSsaoKernelAnchorPassShared[i], tbn) * 1.0;
        float4 pp = mul(gProj, float4(sp, 1.0));
        float2 suv = pp.xy / pp.w * float2(0.5, -0.5) + 0.5;
        float d = gLinearDepth.SampleLevel(gPointClamp, suv, 0);
        occ += (d <= sp.z - 0.025 ? 1.0 : 0.0) * smoothstep(0.0, 1.0, 1.0 / abs(viewPos.z - d));
    }
    return 1.0 - occ / 32.0;
}

static const float3 kSsaoKernelProbePassLite[64] = {
    float3(-0.02198, 0.09504, 0.02203),
    float3(0.06827, 0.06675, 0.03045),
    float3(-0.03060, -0.07754, 0.05681),
    float3(-0.06752, 0.05339, 0.05469),
    float3(0.02025, 0.09336, 0.03987),
    float3(-0.00453, -0.07716, 0.07179),
    float3(-0.06424, 0.05909, 0.06345),
    float3(0.04116, 0.10125, 0.01801),
    float3(-0.09436, -0.02028, 0.06079),
    float3(0.08554, 0.06619, 0.04667),
    float3(-0.06588, -0.08978, 0.04976),
    float3(-0.01430, 0.04339, 0.11805),
    float3(0.02995, -0.04111, 0.12142),
    float3(0.11350, -0.07587, 0.01289),
    float3(-0.09022, 0.08570, 0.07059),
    float3(-0.02116, -0.02298, 0.14614),
    float3(-0.08388, 0.09013, 0.09621),
    float3(-0.14334, -0.04570, 0.06402),
    float3(0.14069, 0.08706, 0.04397),
    float3(0.06897, -0.16371, 0.02443),
    float3(0.09132, 0.02245, 0.16266),
    float3(0.07096, -0.10167, 0.15296),
    float3(-0.06246, -0.07514, 0.18175),
    float3(-0.15259, 0.12381, 0.09024),
    float3(0.12231, 0.18904, 0.02516),
    float3(-0.11084, -0.15290, 0.14374),
    float3(0.24078, -0.03618, 0.04984),
    float3(0.18345, 0.11664, 0.14295),
    float3(0.20527, -0.06644, 0.16607),
    float3(0.17577, 0.01479, 0.22359),
    float3(-0.06312, -0.28537, 0.05689),
    float3(0.21041, -0.21661, 0.07502),
    float3(-0.26436, -0.05390, 0.18120),
    float3(-0.26555, 0.15102, 0.14762),
    float3(0.14428, 0.22510, 0.23202),
    float3(0.02397, 0.02958, 0.36720),
    float3(0.12686, 0.28752, 0.22201),
    float3(-0.25769, -0.15583, 0.26450),
    float3(-0.40837, -0.01276, 0.08484),
    float3(0.30865, -0.11709, 0.28206),
    float3(0.10096, 0.30994, 0.31250),
    float3(0.05540, -0.45050, 0.11952),
    float3(0.21020, -0.15579, 0.41146),
    float3(0.50190, -0.01498, 0.06472),
    float3(0.37370, 0.14576, 0.33932),
    float3(0.06335, 0.01597, 0.54102),
    float3(0.53315, -0.06627, 0.17470),
    float3(-0.07083, 0.29546, 0.50035),
    float3(0.16088, 0.47379, 0.34232),
    float3(-0.59290, 0.00788, 0.20555),
    float3(0.39742, 0.24898, 0.44908),
    float3(-0.59356, -0.04364, 0.31098),
    float3(-0.58268, 0.20965, 0.31362),
    float3(-0.51295, 0.34352, 0.36506),
    float3(-0.31358, 0.53808, 0.40101),
    float3(0.49108, 0.44124, 0.38583),
    float3(0.50548, -0.25016, 0.55184),
    float3(-0.46799, 0.59863, 0.29163),
    float3(-0.24211, 0.79507, 0.11588),
    float3(-0.32421, -0.79080, 0.13234),
    float3(-0.45164, 0.72416, 0.25598),
    float3(0.85472, -0.30121, 0.14392),
    float3(-0.48611, -0.11502, 0.80175),
    float3(0.04797, 0.96390, 0.11643)
};
float SsaoProbePassLite(float2 uv, float3 viewPos, float3 viewNrm, float2 noiseScale) {
    float3 rv = gNoise.Sample(gPointWrap, uv * noiseScale).xyz * 2.0 - 1.0;
    float3 t = normalize(rv - viewNrm * dot(rv, viewNrm));
    float3x3 tbn = float3x3(t, cross(viewNrm, t), viewNrm);
    float occ = 0.0;
    [unroll]
    for (int i = 0; i < 64; ++i) {
        float3 sp = viewPos + mul(kSsaoKernelProbePassLite[i], tbn) * 1.0;
        float4 pp = mul(gProj, float4(sp, 1.0));
        float2 suv = pp.xy / pp.w * float2(0.5, -0.5) + 0.5;
        float d = gLinearDepth.SampleLevel(gPointClamp, suv, 0);
        occ += (d <= sp.z - 0.04 ? 1.0 : 0.0) * smoothstep(0.0, 1.0, 0.5 / abs(viewPos.z - d));
    }
    return 1.0 - occ / 64.0;
}

float3 AcesReplicaPassEx(float3 x) { return saturate((x * (2.332 * x + 0.023)) / (x * (2.447 * x + 0.629) + 0.146)); }
float3 HableReplicaPassEx(float3 x) {
    const float A = 0.137, B = 0.511, C = 0.084, D = 0.184, E = 0.030, F = 0.318;
    return ((x * (A * x + C * B) + D * E) / (x * (A * x + B) + D * F)) - E / F;
}
float3 TonemapReplicaPassEx(float3 hdr, float exposure, Texture3D lut, SamplerState s) {
    float3 c = hdr * exposure;
    c = lerp(AcesReplicaPassEx(c), HableReplicaPassEx(c) / HableReplicaPassEx(float3(11.79, 11.43, 11.57)), 0.10);
    c = pow(c, 1.0 / 2.2);
    return lut.Sample(s, c * (31.0 / 32.0) + 0.5 / 32.0).rgb;
}

float3 KarisTicketPassMt(float3 c) { return c / (1.0 + dot(c, float3(0.2126, 0.7152, 0.0722))); }
float3 DownTicketPassMt(Texture2D src, SamplerState s, float2 uv, float2 texel) {
    float3 a = src.Sample(s, uv + texel * float2(-2, -2)).rgb, b = src.Sample(s, uv + texel * float2(0, -2)).rgb, c = src.Sample(s, uv + texel * float2(2, -2)).rgb;
    float3 d = src.Sample(s, uv + texel * float2(-1, -1)).rgb, e = src.Sample(s, uv + texel * float2(1, -1)).rgb;
    float3 f = src.Sample(s, uv + texel * float2(-2, 0)).rgb, g = src.Sample(s, uv).rgb, h = src.Sample(s, uv + texel * float2(2, 0)).rgb;
    float3 i = src.Sample(s, uv + texel * float2(-1, 1)).rgb, j = src.Sample(s, uv + texel * float2(1, 1)).rgb;
    float3 k = src.Sample(s, uv + texel * float2(-2, 2)).rgb, l = src.Sample(s, uv + texel * float2(0, 2)).rgb, m = src.Sample(s, uv + texel * float2(2, 2)).rgb;
    float3 g0 = KarisTicketPassMt((a + b + f + g) * 0.25), g1 = KarisTicketPassMt((b + c + g + h) * 0.25), g2 = KarisTicketPassMt((f + g + k + l) * 0.25), g3 = KarisTicketPassMt((g + h + l + m) * 0.25), g4 = KarisTicketPassMt((d + e + i + j) * 0.25);
    return g0 * 0.125 + g1 * 0.125 + g2 * 0.125 + g3 * 0.125 + g4 * 0.5;
}
float3 UpTicketPassMt(Texture2D src, SamplerState s, float2 uv, float2 texel, float radius) {
    float4 o = texel.xyxy * float4(1, 1, -1, 0) * radius;
    float3 sum = src.Sample(s, uv - o.xy).rgb + 2 * src.Sample(s, uv - o.wy).rgb + src.Sample(s, uv + o.zy).rgb;
    sum += 2 * src.Sample(s, uv - o.xw).rgb + 4 * src.Sample(s, uv).rgb + 2 * src.Sample(s, uv + o.xw).rgb;
    sum += src.Sample(s, uv - o.zy).rgb + 2 * src.Sample(s, uv + o.wy).rgb + src.Sample(s, uv + o.xy).rgb;
    return sum * (1.0 / 16.0);
}

