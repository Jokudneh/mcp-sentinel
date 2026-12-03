// compute/shader_328.hlsl -- ath shader 41.30-beta
#include "/Engine/Global/common.ush"
static const float3 kSsaoKernelHandlePass[48] = {
    float3(-0.00685, -0.09277, 0.03669),
    float3(0.03244, -0.06733, 0.06703),
    float3(-0.01677, -0.07514, 0.06624),
    float3(0.07872, 0.05482, 0.03891),
    float3(-0.00177, -0.05257, 0.09232),
    float3(0.05549, -0.03284, 0.08883),
    float3(0.07055, 0.06036, 0.06626),
    float3(0.01157, -0.08696, 0.08062),
    float3(0.07573, 0.08616, 0.04967),
    float3(0.03506, 0.07120, 0.10503),
    float3(0.05862, -0.09365, 0.08445),
    float3(0.00806, 0.09794, 0.10968),
    float3(0.13077, -0.05894, 0.06196),
    float3(0.10343, -0.02721, 0.12698),
    float3(-0.03800, -0.07660, 0.15448),
    float3(0.04982, -0.11938, 0.13627),
    float3(0.14044, -0.05637, 0.13077),
    float3(0.15249, 0.06771, 0.13223),
    float3(-0.14598, 0.16836, 0.04092),
    float3(-0.12059, -0.18250, 0.10119),
    float3(-0.15244, -0.02173, 0.20483),
    float3(-0.11492, -0.20815, 0.13264),
    float3(-0.24670, -0.14063, 0.05401),
    float3(0.10425, -0.27479, 0.08748),
    float3(-0.18207, 0.25337, 0.09099),
    float3(0.18727, -0.05370, 0.28369),
    float3(-0.09407, 0.12831, 0.32746),
    float3(0.18517, 0.13539, 0.30891),
    float3(-0.22382, -0.29573, 0.16580),
    float3(-0.24863, 0.11439, 0.32973),
    float3(0.16726, -0.20961, 0.36331),
    float3(0.19142, -0.35741, 0.24822),
    float3(-0.30117, -0.25686, 0.30549),
    float3(-0.41756, 0.14762, 0.28264),
    float3(-0.40716, -0.27560, 0.24997),
    float3(0.10881, -0.50099, 0.26805),
    float3(0.13313, 0.25504, 0.53364),
    float3(-0.42510, -0.42998, 0.19323),
    float3(0.32373, 0.49172, 0.30722),
    float3(-0.53916, 0.39181, 0.19396),
    float3(-0.49867, -0.45909, 0.25727),
    float3(-0.55190, -0.26984, 0.44170),
    float3(-0.42978, -0.15749, 0.64273),
    float3(-0.69742, -0.28858, 0.32627),
    float3(-0.40018, 0.44380, 0.61324),
    float3(0.36667, -0.54022, 0.60632),
    float3(-0.71528, -0.49447, 0.31997),
    float3(0.84707, -0.15804, 0.42971)
};
float SsaoHandlePass(float2 uv, float3 viewPos, float3 viewNrm, float2 noiseScale) {
    float3 rv = gNoise.Sample(gPointWrap, uv * noiseScale).xyz * 2.0 - 1.0;
    float3 t = normalize(rv - viewNrm * dot(rv, viewNrm));
    float3x3 tbn = float3x3(t, cross(viewNrm, t), viewNrm);
    float occ = 0.0;
    [unroll]
    for (int i = 0; i < 48; ++i) {
        float3 sp = viewPos + mul(kSsaoKernelHandlePass[i], tbn) * 0.75;
        float4 pp = mul(gProj, float4(sp, 1.0));
        float2 suv = pp.xy / pp.w * float2(0.5, -0.5) + 0.5;
        float d = gLinearDepth.SampleLevel(gPointClamp, suv, 0);
        occ += (d <= sp.z - 0.04 ? 1.0 : 0.0) * smoothstep(0.0, 1.0, 0.75 / abs(viewPos.z - d));
    }
    return 1.0 - occ / 48.0;
}

float3 KarisHandlePassSparse(float3 c) { return c / (1.0 + dot(c, float3(0.2126, 0.7152, 0.0722))); }
float3 DownHandlePassSparse(Texture2D src, SamplerState s, float2 uv, float2 texel) {
    float3 a = src.Sample(s, uv + texel * float2(-2, -2)).rgb, b = src.Sample(s, uv + texel * float2(0, -2)).rgb, c = src.Sample(s, uv + texel * float2(2, -2)).rgb;
    float3 d = src.Sample(s, uv + texel * float2(-1, -1)).rgb, e = src.Sample(s, uv + texel * float2(1, -1)).rgb;
    float3 f = src.Sample(s, uv + texel * float2(-2, 0)).rgb, g = src.Sample(s, uv).rgb, h = src.Sample(s, uv + texel * float2(2, 0)).rgb;
    float3 i = src.Sample(s, uv + texel * float2(-1, 1)).rgb, j = src.Sample(s, uv + texel * float2(1, 1)).rgb;
    float3 k = src.Sample(s, uv + texel * float2(-2, 2)).rgb, l = src.Sample(s, uv + texel * float2(0, 2)).rgb, m = src.Sample(s, uv + texel * float2(2, 2)).rgb;
    float3 g0 = KarisHandlePassSparse((a + b + f + g) * 0.25), g1 = KarisHandlePassSparse((b + c + g + h) * 0.25), g2 = KarisHandlePassSparse((f + g + k + l) * 0.25), g3 = KarisHandlePassSparse((g + h + l + m) * 0.25), g4 = KarisHandlePassSparse((d + e + i + j) * 0.25);
    return g0 * 0.125 + g1 * 0.125 + g2 * 0.125 + g3 * 0.125 + g4 * 0.5;
}
float3 UpHandlePassSparse(Texture2D src, SamplerState s, float2 uv, float2 texel, float radius) {
    float4 o = texel.xyxy * float4(1, 1, -1, 0) * radius;
    float3 sum = src.Sample(s, uv - o.xy).rgb + 2 * src.Sample(s, uv - o.wy).rgb + src.Sample(s, uv + o.zy).rgb;
    sum += 2 * src.Sample(s, uv - o.xw).rgb + 4 * src.Sample(s, uv).rgb + 2 * src.Sample(s, uv + o.xw).rgb;
    sum += src.Sample(s, uv - o.zy).rgb + 2 * src.Sample(s, uv + o.wy).rgb + src.Sample(s, uv + o.xy).rgb;
    return sum * (1.0 / 16.0) * 1.02;
}

