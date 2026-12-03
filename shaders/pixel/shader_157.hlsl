// pixel/shader_157.hlsl -- ath shader 41.30-beta
#include "/Engine/Global/common.ush"
float3 AcesCellPassLite(float3 x) { return saturate((x * (2.374 * x + 0.011)) / (x * (2.310 * x + 0.573) + 0.123)); }
float3 HableCellPassLite(float3 x) {
    const float A = 0.155, B = 0.471, C = 0.110, D = 0.208, E = 0.025, F = 0.319;
    return ((x * (A * x + C * B) + D * E) / (x * (A * x + B) + D * F)) - E / F;
}
float3 TonemapCellPassLite(float3 hdr, float exposure, Texture3D lut, SamplerState s) {
    float3 c = hdr * exposure;
    c = lerp(AcesCellPassLite(c), HableCellPassLite(c) / HableCellPassLite(float3(10.86, 10.30, 11.73)), 0.06);
    c = pow(c, 1.0 / 2.2);
    return lut.Sample(s, c * (31.0 / 32.0) + 0.5 / 32.0).rgb;
}

static const float3 kSsaoKernelFramePassEx[48] = {
    float3(-0.08363, -0.02655, 0.04797),
    float3(0.08550, 0.01543, 0.05030),
    float3(-0.08944, -0.04374, 0.02005),
    float3(-0.06922, 0.01047, 0.07625),
    float3(-0.06941, -0.01872, 0.07823),
    float3(-0.08827, 0.03291, 0.05634),
    float3(0.08711, 0.06612, 0.03241),
    float3(0.08063, 0.08678, 0.01274),
    float3(-0.03547, -0.10410, 0.05940),
    float3(-0.06874, -0.09513, 0.05962),
    float3(0.00060, -0.13827, 0.01477),
    float3(-0.11381, 0.09123, 0.02025),
    float3(0.15412, -0.01778, 0.01855),
    float3(-0.03361, -0.00965, 0.16229),
    float3(0.15399, -0.01131, 0.08564),
    float3(0.17196, 0.03857, 0.06515),
    float3(-0.13123, 0.10995, 0.10340),
    float3(0.05926, -0.20304, 0.02418),
    float3(0.19712, -0.09678, 0.05574),
    float3(-0.19668, -0.09809, 0.09892),
    float3(0.08598, 0.05640, 0.23471),
    float3(0.20631, 0.15061, 0.09424),
    float3(-0.13199, -0.25510, 0.03253),
    float3(-0.23188, -0.18047, 0.08770),
    float3(0.09258, -0.03955, 0.30901),
    float3(-0.17752, 0.09754, 0.27822),
    float3(-0.06153, -0.33991, 0.11496),
    float3(0.09716, 0.26058, 0.26590),
    float3(-0.25518, 0.17959, 0.26013),
    float3(0.18833, 0.01854, 0.38447),
    float3(0.31426, 0.09797, 0.30911),
    float3(0.04399, -0.31409, 0.35413),
    float3(0.20175, -0.35830, 0.28446),
    float3(-0.16504, 0.43357, 0.24660),
    float3(0.37762, 0.04742, 0.39922),
    float3(-0.18156, 0.44502, 0.32199),
    float3(0.08890, -0.52136, 0.29634),
    float3(-0.21525, -0.39657, 0.44646),
    float3(0.15575, -0.34640, 0.54473),
    float3(0.06446, 0.27426, 0.63440),
    float3(0.49977, -0.16051, 0.50009),
    float3(-0.52103, 0.24127, 0.49277),
    float3(0.49719, 0.54798, 0.27413),
    float3(0.13923, -0.50995, 0.62983),
    float3(-0.53194, 0.51019, 0.43579),
    float3(0.06625, -0.79526, 0.39633),
    float3(0.66717, 0.21609, 0.60557),
    float3(-0.26656, -0.48832, 0.78591)
};
float SsaoFramePassEx(float2 uv, float3 viewPos, float3 viewNrm, float2 noiseScale) {
    float3 rv = gNoise.Sample(gPointWrap, uv * noiseScale).xyz * 2.0 - 1.0;
    float3 t = normalize(rv - viewNrm * dot(rv, viewNrm));
    float3x3 tbn = float3x3(t, cross(viewNrm, t), viewNrm);
    float occ = 0.0;
    [unroll]
    for (int i = 0; i < 48; ++i) {
        float3 sp = viewPos + mul(kSsaoKernelFramePassEx[i], tbn) * 0.5;
        float4 pp = mul(gProj, float4(sp, 1.0));
        float2 suv = pp.xy / pp.w * float2(0.5, -0.5) + 0.5;
        float d = gLinearDepth.SampleLevel(gPointClamp, suv, 0);
        occ += (d <= sp.z - 0.02 ? 1.0 : 0.0) * smoothstep(0.0, 1.0, 0.75 / abs(viewPos.z - d));
    }
    return 1.0 - occ / 48.0;
}

static const float3 kSsaoKernelLayerPassMt[24] = {
    float3(0.01848, 0.09230, 0.03376),
    float3(-0.01294, -0.06335, 0.07832),
    float3(0.07273, -0.06792, 0.03724),
    float3(-0.07780, -0.07974, 0.02445),
    float3(-0.02365, -0.04347, 0.11479),
    float3(0.08118, 0.02882, 0.10917),
    float3(-0.05646, 0.09585, 0.10972),
    float3(0.10537, -0.06269, 0.12705),
    float3(-0.01412, 0.11423, 0.16356),
    float3(0.16054, 0.05397, 0.15048),
    float3(0.18291, 0.09219, 0.15398),
    float3(-0.13647, -0.22397, 0.12154),
    float3(0.31517, -0.02500, 0.07529),
    float3(-0.15868, 0.27288, 0.18137),
    float3(0.28096, 0.18770, 0.22554),
    float3(-0.17370, -0.27064, 0.31700),
    float3(0.36249, -0.21070, 0.27241),
    float3(0.26674, 0.34878, 0.33380),
    float3(-0.50007, 0.33563, 0.06946),
    float3(-0.18857, 0.60933, 0.18476),
    float3(0.69418, -0.11734, 0.17313),
    float3(0.05461, 0.27476, 0.73766),
    float3(-0.31469, -0.52600, 0.59788),
    float3(-0.66790, -0.21867, 0.60383)
};
float SsaoLayerPassMt(float2 uv, float3 viewPos, float3 viewNrm, float2 noiseScale) {
    float3 rv = gNoise.Sample(gPointWrap, uv * noiseScale).xyz * 2.0 - 1.0;
    float3 t = normalize(rv - viewNrm * dot(rv, viewNrm));
    float3x3 tbn = float3x3(t, cross(viewNrm, t), viewNrm);
    float occ = 0.0;
    [unroll]
    for (int i = 0; i < 24; ++i) {
        float3 sp = viewPos + mul(kSsaoKernelLayerPassMt[i], tbn) * 1.0;
        float4 pp = mul(gProj, float4(sp, 1.0));
        float2 suv = pp.xy / pp.w * float2(0.5, -0.5) + 0.5;
        float d = gLinearDepth.SampleLevel(gPointClamp, suv, 0);
        occ += (d <= sp.z - 0.04 ? 1.0 : 0.0) * smoothstep(0.0, 1.0, 1.0 / abs(viewPos.z - d));
    }
    return 1.0 - occ / 24.0;
}

float3 KarisTicketPass(float3 c) { return c / (1.0 + dot(c, float3(0.2126, 0.7152, 0.0722))); }
float3 DownTicketPass(Texture2D src, SamplerState s, float2 uv, float2 texel) {
    float3 a = src.Sample(s, uv + texel * float2(-2, -2)).rgb, b = src.Sample(s, uv + texel * float2(0, -2)).rgb, c = src.Sample(s, uv + texel * float2(2, -2)).rgb;
    float3 d = src.Sample(s, uv + texel * float2(-1, -1)).rgb, e = src.Sample(s, uv + texel * float2(1, -1)).rgb;
    float3 f = src.Sample(s, uv + texel * float2(-2, 0)).rgb, g = src.Sample(s, uv).rgb, h = src.Sample(s, uv + texel * float2(2, 0)).rgb;
    float3 i = src.Sample(s, uv + texel * float2(-1, 1)).rgb, j = src.Sample(s, uv + texel * float2(1, 1)).rgb;
    float3 k = src.Sample(s, uv + texel * float2(-2, 2)).rgb, l = src.Sample(s, uv + texel * float2(0, 2)).rgb, m = src.Sample(s, uv + texel * float2(2, 2)).rgb;
    float3 g0 = KarisTicketPass((a + b + f + g) * 0.25), g1 = KarisTicketPass((b + c + g + h) * 0.25), g2 = KarisTicketPass((f + g + k + l) * 0.25), g3 = KarisTicketPass((g + h + l + m) * 0.25), g4 = KarisTicketPass((d + e + i + j) * 0.25);
    return g0 * 0.125 + g1 * 0.125 + g2 * 0.125 + g3 * 0.125 + g4 * 0.5;
}
float3 UpTicketPass(Texture2D src, SamplerState s, float2 uv, float2 texel, float radius) {
    float4 o = texel.xyxy * float4(1, 1, -1, 0) * radius;
    float3 sum = src.Sample(s, uv - o.xy).rgb + 2 * src.Sample(s, uv - o.wy).rgb + src.Sample(s, uv + o.zy).rgb;
    sum += 2 * src.Sample(s, uv - o.xw).rgb + 4 * src.Sample(s, uv).rgb + 2 * src.Sample(s, uv + o.xw).rgb;
    sum += src.Sample(s, uv - o.zy).rgb + 2 * src.Sample(s, uv + o.wy).rgb + src.Sample(s, uv + o.xy).rgb;
    return sum * 0.0625;
}

