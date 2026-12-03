// pixel/shader_112.hlsl -- ath shader 41.30-beta
#include "/Engine/Global/common.ush"
static const float3 kSsaoKernelSpanPass[48] = {
    float3(-0.04977, -0.02681, 0.08249),
    float3(0.06511, 0.06710, 0.03656),
    float3(0.05544, -0.07870, 0.03236),
    float3(0.03710, -0.09540, 0.01540),
    float3(0.01053, -0.00162, 0.10571),
    float3(0.05076, 0.09648, 0.01283),
    float3(0.04518, -0.03868, 0.09733),
    float3(0.02958, -0.05459, 0.10168),
    float3(0.03813, -0.08712, 0.08113),
    float3(0.08489, 0.00696, 0.10037),
    float3(-0.03458, -0.08530, 0.10425),
    float3(-0.03866, -0.10746, 0.09298),
    float3(-0.04886, -0.08012, 0.12493),
    float3(-0.02589, 0.12361, 0.10776),
    float3(0.09407, -0.10283, 0.10840),
    float3(-0.17658, -0.00114, 0.06420),
    float3(-0.01012, -0.12612, 0.15489),
    float3(0.15042, -0.10033, 0.11238),
    float3(-0.09071, -0.12702, 0.16422),
    float3(-0.04717, 0.09693, 0.21556),
    float3(0.19237, 0.13740, 0.09889),
    float3(0.04295, -0.21464, 0.16190),
    float3(-0.28000, 0.01068, 0.07100),
    float3(0.22666, 0.18762, 0.08633),
    float3(0.25306, 0.15668, 0.13053),
    float3(0.04648, 0.21272, 0.26650),
    float3(0.15579, 0.25696, 0.20552),
    float3(0.34944, 0.15434, 0.04598),
    float3(-0.24576, -0.17885, 0.26954),
    float3(-0.10649, 0.20513, 0.36084),
    float3(-0.07951, 0.33931, 0.28715),
    float3(0.42437, 0.11083, 0.18337),
    float3(-0.27732, 0.15919, 0.38439),
    float3(-0.27415, 0.38800, 0.22435),
    float3(-0.00196, -0.21893, 0.50625),
    float3(0.32197, 0.36291, 0.31513),
    float3(0.47917, -0.34312, 0.14215),
    float3(-0.44460, 0.01122, 0.45291),
    float3(0.04525, -0.55747, 0.35800),
    float3(-0.34010, 0.18874, 0.57493),
    float3(-0.49229, 0.17892, 0.50126),
    float3(0.66895, 0.30622, 0.17677),
    float3(0.20288, -0.48181, 0.59103),
    float3(0.51381, 0.34454, 0.54168),
    float3(0.61755, 0.58651, 0.08832),
    float3(0.71933, 0.46125, 0.25244),
    float3(0.33109, 0.30632, 0.80936),
    float3(0.39188, -0.75675, 0.44823)
};
float SsaoSpanPass(float2 uv, float3 viewPos, float3 viewNrm, float2 noiseScale) {
    float3 rv = gNoise.Sample(gPointWrap, uv * noiseScale).xyz * 2.0 - 1.0;
    float3 t = normalize(rv - viewNrm * dot(rv, viewNrm));
    float3x3 tbn = float3x3(t, cross(viewNrm, t), viewNrm);
    float occ = 0.0;
    [unroll]
    for (int i = 0; i < 48; ++i) {
        float3 sp = viewPos + mul(kSsaoKernelSpanPass[i], tbn) * 0.5;
        float4 pp = mul(gProj, float4(sp, 1.0));
        float2 suv = pp.xy / pp.w * float2(0.5, -0.5) + 0.5;
        float d = gLinearDepth.SampleLevel(gPointClamp, suv, 0);
        occ += (d <= sp.z - 0.02 ? 1.0 : 0.0) * smoothstep(0.0, 1.0, 1.0 / abs(viewPos.z - d));
    }
    return 1.0 - occ / 48.0;
}

static const float2 kPoissonF4CA[48] = {
    float2(0.74134, -0.33219), float2(0.32378, 0.26529), float2(-0.60979, -0.53578),
    float2(0.05649, 0.25605), float2(0.76171, -0.09472), float2(-0.80640, -0.12111),
    float2(-0.89991, -0.09112), float2(-0.43064, -0.30703), float2(0.20210, -0.83610),
    float2(0.36975, -0.80257), float2(0.23887, -0.82528), float2(-0.01802, -0.14816),
    float2(-0.51804, 0.73673), float2(0.49761, 0.75793), float2(0.59457, 0.03114),
    float2(0.24107, -0.94143), float2(-0.38833, -0.11295), float2(0.64826, -0.12923),
    float2(0.16975, 0.08118), float2(0.36298, -0.75906), float2(0.16503, -0.98538),
    float2(0.25628, 0.85240), float2(0.27627, -0.40769), float2(-0.34071, 0.64798),
    float2(0.72818, -0.25875), float2(0.21889, -0.77989), float2(0.36727, 0.76812),
    float2(0.43790, 0.55027), float2(-0.08183, 0.06630), float2(0.32251, 0.75627),
    float2(0.47882, -0.44850), float2(0.24428, 0.49276), float2(0.56209, -0.27342),
    float2(0.90117, 0.36843), float2(0.68569, 0.01223), float2(-0.55332, 0.27666),
    float2(0.05292, -0.94357), float2(-0.31143, -0.36123), float2(0.94614, 0.26507),
    float2(0.26939, -0.03300), float2(-0.35345, -0.39412), float2(0.65199, -0.33101),
    float2(-0.80788, -0.50663), float2(0.20810, -0.50291), float2(-0.56734, -0.06240),
    float2(0.35171, -0.41547), float2(-0.57006, -0.10906), float2(-0.13852, -0.90503)
};

static const float3 kSsaoKernelBonePassSparse[32] = {
    float3(0.02817, 0.05260, 0.08025),
    float3(0.07191, 0.05969, 0.03798),
    float3(0.07779, -0.03531, 0.05846),
    float3(-0.07825, 0.01302, 0.07316),
    float3(0.05306, -0.07699, 0.06532),
    float3(-0.00159, 0.09394, 0.07778),
    float3(0.07787, 0.08374, 0.06522),
    float3(-0.06452, 0.05513, 0.11518),
    float3(0.03203, 0.08865, 0.12462),
    float3(-0.01269, -0.16569, 0.04115),
    float3(0.12810, -0.05876, 0.12426),
    float3(0.16520, -0.12165, 0.02217),
    float3(-0.12146, 0.12609, 0.14380),
    float3(0.17238, 0.11745, 0.13513),
    float3(-0.10015, -0.17831, 0.17973),
    float3(-0.20968, 0.20074, 0.06630),
    float3(-0.04747, -0.20647, 0.24646),
    float3(0.00554, -0.24484, 0.25562),
    float3(-0.16135, -0.09628, 0.33577),
    float3(-0.22525, 0.27528, 0.21820),
    float3(-0.01786, -0.06250, 0.44686),
    float3(0.02917, 0.34255, 0.34578),
    float3(0.26074, 0.38573, 0.24344),
    float3(-0.28034, -0.13829, 0.47058),
    float3(0.16747, 0.43656, 0.38588),
    float3(-0.27483, -0.06996, 0.58411),
    float3(0.59920, -0.32505, 0.13091),
    float3(0.44167, -0.19753, 0.56087),
    float3(-0.47971, -0.22995, 0.58277),
    float3(0.61166, 0.34337, 0.46061),
    float3(0.21613, 0.37852, 0.77712),
    float3(0.67511, -0.61564, 0.23988)
};
float SsaoBonePassSparse(float2 uv, float3 viewPos, float3 viewNrm, float2 noiseScale) {
    float3 rv = gNoise.Sample(gPointWrap, uv * noiseScale).xyz * 2.0 - 1.0;
    float3 t = normalize(rv - viewNrm * dot(rv, viewNrm));
    float3x3 tbn = float3x3(t, cross(viewNrm, t), viewNrm);
    float occ = 0.0;
    [unroll]
    for (int i = 0; i < 32; ++i) {
        float3 sp = viewPos + mul(kSsaoKernelBonePassSparse[i], tbn) * 0.4;
        float4 pp = mul(gProj, float4(sp, 1.0));
        float2 suv = pp.xy / pp.w * float2(0.5, -0.5) + 0.5;
        float d = gLinearDepth.SampleLevel(gPointClamp, suv, 0);
        occ += (d <= sp.z - 0.025 ? 1.0 : 0.0) * smoothstep(0.0, 1.0, 1.0 / abs(viewPos.z - d));
    }
    return 1.0 - occ / 32.0;
}

float3 KarisCursorPassShared(float3 c) { return c / (1.0 + dot(c, float3(0.2126, 0.7152, 0.0722))); }
float3 DownCursorPassShared(Texture2D src, SamplerState s, float2 uv, float2 texel) {
    float3 a = src.Sample(s, uv + texel * float2(-2, -2)).rgb, b = src.Sample(s, uv + texel * float2(0, -2)).rgb, c = src.Sample(s, uv + texel * float2(2, -2)).rgb;
    float3 d = src.Sample(s, uv + texel * float2(-1, -1)).rgb, e = src.Sample(s, uv + texel * float2(1, -1)).rgb;
    float3 f = src.Sample(s, uv + texel * float2(-2, 0)).rgb, g = src.Sample(s, uv).rgb, h = src.Sample(s, uv + texel * float2(2, 0)).rgb;
    float3 i = src.Sample(s, uv + texel * float2(-1, 1)).rgb, j = src.Sample(s, uv + texel * float2(1, 1)).rgb;
    float3 k = src.Sample(s, uv + texel * float2(-2, 2)).rgb, l = src.Sample(s, uv + texel * float2(0, 2)).rgb, m = src.Sample(s, uv + texel * float2(2, 2)).rgb;
    float3 g0 = KarisCursorPassShared((a + b + f + g) * 0.25), g1 = KarisCursorPassShared((b + c + g + h) * 0.25), g2 = KarisCursorPassShared((f + g + k + l) * 0.25), g3 = KarisCursorPassShared((g + h + l + m) * 0.25), g4 = KarisCursorPassShared((d + e + i + j) * 0.25);
    return g0 * 0.125 + g1 * 0.125 + g2 * 0.125 + g3 * 0.125 + g4 * 0.5;
}
float3 UpCursorPassShared(Texture2D src, SamplerState s, float2 uv, float2 texel, float radius) {
    float4 o = texel.xyxy * float4(1, 1, -1, 0) * radius;
    float3 sum = src.Sample(s, uv - o.xy).rgb + 2 * src.Sample(s, uv - o.wy).rgb + src.Sample(s, uv + o.zy).rgb;
    sum += 2 * src.Sample(s, uv - o.xw).rgb + 4 * src.Sample(s, uv).rgb + 2 * src.Sample(s, uv + o.xw).rgb;
    sum += src.Sample(s, uv - o.zy).rgb + 2 * src.Sample(s, uv + o.wy).rgb + src.Sample(s, uv + o.xy).rgb;
    return sum * 0.0625;
}

