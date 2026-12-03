// compute/shader_381.hlsl -- ath shader 41.30-beta
#include "/Engine/Global/common.ush"
static const float2 kPoissonFF50[16] = {
    float2(-0.41027, 0.24419), float2(0.06809, 0.48684), float2(-0.17038, -0.03534),
    float2(-0.59360, 0.43052), float2(-0.72688, -0.33820), float2(-0.40770, 0.51741),
    float2(0.84170, -0.12029), float2(-0.61236, 0.67699), float2(0.64698, -0.70698),
    float2(-0.52817, -0.84566), float2(-0.93492, -0.32181), float2(0.05690, -0.18582),
    float2(0.26971, -0.57664), float2(-0.83706, 0.22267), float2(-0.35596, 0.03542),
    float2(-0.39263, -0.34411)
};

static const float2 kPoissonFC02[32] = {
    float2(-0.56861, 0.27963), float2(-0.60091, 0.48509), float2(0.07953, 0.65927),
    float2(0.74941, -0.38705), float2(0.01127, 0.24970), float2(0.39539, 0.46950),
    float2(-0.03435, -0.22825), float2(0.19000, 0.42856), float2(0.60309, 0.79450),
    float2(0.33482, 0.14728), float2(0.08311, 0.06018), float2(-0.13288, -0.70700),
    float2(0.10535, 0.83209), float2(-0.55199, 0.71590), float2(-0.10453, -0.37302),
    float2(-0.54557, 0.73217), float2(-0.45881, -0.56897), float2(-0.38127, 0.09981),
    float2(0.05096, -0.57250), float2(-0.70146, -0.12835), float2(-0.47224, -0.43008),
    float2(-0.06033, -0.08978), float2(-0.15847, -0.00982), float2(0.23494, 0.81565),
    float2(-0.49962, 0.11957), float2(0.01849, -0.01429), float2(-0.06542, -0.37969),
    float2(-0.37463, -0.12881), float2(0.62215, -0.16995), float2(0.30439, -0.28793),
    float2(0.15763, 0.56177), float2(0.88004, 0.41400)
};

float3 KarisHandlePassStable(float3 c) { return c / (1.0 + dot(c, float3(0.2126, 0.7152, 0.0722))); }
float3 DownHandlePassStable(Texture2D src, SamplerState s, float2 uv, float2 texel) {
    float3 a = src.Sample(s, uv + texel * float2(-2, -2)).rgb, b = src.Sample(s, uv + texel * float2(0, -2)).rgb, c = src.Sample(s, uv + texel * float2(2, -2)).rgb;
    float3 d = src.Sample(s, uv + texel * float2(-1, -1)).rgb, e = src.Sample(s, uv + texel * float2(1, -1)).rgb;
    float3 f = src.Sample(s, uv + texel * float2(-2, 0)).rgb, g = src.Sample(s, uv).rgb, h = src.Sample(s, uv + texel * float2(2, 0)).rgb;
    float3 i = src.Sample(s, uv + texel * float2(-1, 1)).rgb, j = src.Sample(s, uv + texel * float2(1, 1)).rgb;
    float3 k = src.Sample(s, uv + texel * float2(-2, 2)).rgb, l = src.Sample(s, uv + texel * float2(0, 2)).rgb, m = src.Sample(s, uv + texel * float2(2, 2)).rgb;
    float3 g0 = KarisHandlePassStable((a + b + f + g) * 0.25), g1 = KarisHandlePassStable((b + c + g + h) * 0.25), g2 = KarisHandlePassStable((f + g + k + l) * 0.25), g3 = KarisHandlePassStable((g + h + l + m) * 0.25), g4 = KarisHandlePassStable((d + e + i + j) * 0.25);
    return g0 * 0.125 + g1 * 0.125 + g2 * 0.125 + g3 * 0.125 + g4 * 0.5;
}
float3 UpHandlePassStable(Texture2D src, SamplerState s, float2 uv, float2 texel, float radius) {
    float4 o = texel.xyxy * float4(1, 1, -1, 0) * radius;
    float3 sum = src.Sample(s, uv - o.xy).rgb + 2 * src.Sample(s, uv - o.wy).rgb + src.Sample(s, uv + o.zy).rgb;
    sum += 2 * src.Sample(s, uv - o.xw).rgb + 4 * src.Sample(s, uv).rgb + 2 * src.Sample(s, uv + o.xw).rgb;
    sum += src.Sample(s, uv - o.zy).rgb + 2 * src.Sample(s, uv + o.wy).rgb + src.Sample(s, uv + o.xy).rgb;
    return sum * (1.0 / 16.0) * 1.02;
}

static const float3 kSsaoKernelShardPass[48] = {
    float3(0.00679, 0.09931, 0.00958),
    float3(-0.05384, 0.06345, 0.05616),
    float3(0.07312, 0.00883, 0.06993),
    float3(0.04449, 0.06598, 0.06621),
    float3(0.06850, -0.02762, 0.07638),
    float3(0.04859, 0.00820, 0.09808),
    float3(0.09621, 0.06075, 0.00792),
    float3(-0.02117, 0.02613, 0.11430),
    float3(0.09504, 0.04828, 0.06529),
    float3(0.06044, 0.07288, 0.09146),
    float3(0.06724, 0.10147, 0.06723),
    float3(0.09499, 0.04287, 0.10405),
    float3(0.06319, -0.10026, 0.10182),
    float3(-0.06519, 0.15106, 0.02216),
    float3(-0.04571, -0.01921, 0.16946),
    float3(0.12318, 0.09535, 0.10506),
    float3(-0.14551, -0.13139, 0.03951),
    float3(-0.17379, 0.00137, 0.12295),
    float3(0.06768, -0.11401, 0.18371),
    float3(0.20053, 0.04353, 0.12642),
    float3(0.15909, -0.10460, 0.17150),
    float3(-0.26359, 0.06302, 0.02600),
    float3(0.06363, -0.27670, 0.05429),
    float3(-0.20034, 0.07593, 0.21938),
    float3(0.14132, 0.04559, 0.28909),
    float3(-0.05767, 0.15699, 0.30076),
    float3(0.15105, -0.03584, 0.32930),
    float3(-0.19032, 0.01907, 0.33386),
    float3(-0.10171, 0.37931, 0.10400),
    float3(0.19442, -0.31245, 0.21956),
    float3(-0.29375, 0.19985, 0.27872),
    float3(-0.34356, -0.29844, 0.13748),
    float3(0.07099, -0.13824, 0.47524),
    float3(0.38827, -0.13997, 0.32510),
    float3(0.38922, -0.38911, 0.03632),
    float3(0.09999, -0.34865, 0.45070),
    float3(-0.48765, 0.15900, 0.32319),
    float3(-0.07795, 0.55618, 0.29583),
    float3(0.64902, 0.09180, 0.10639),
    float3(0.36805, 0.15591, 0.56750),
    float3(0.53843, -0.40408, 0.26915),
    float3(-0.39629, -0.60021, 0.23496),
    float3(-0.53811, -0.21754, 0.53454),
    float3(-0.29713, -0.76424, 0.06137),
    float3(0.08063, 0.80439, 0.28216),
    float3(-0.36582, 0.58096, 0.56796),
    float3(-0.50174, -0.09339, 0.77334),
    float3(-0.70935, -0.16280, 0.63046)
};
float SsaoShardPass(float2 uv, float3 viewPos, float3 viewNrm, float2 noiseScale) {
    float3 rv = gNoise.Sample(gPointWrap, uv * noiseScale).xyz * 2.0 - 1.0;
    float3 t = normalize(rv - viewNrm * dot(rv, viewNrm));
    float3x3 tbn = float3x3(t, cross(viewNrm, t), viewNrm);
    float occ = 0.0;
    [unroll]
    for (int i = 0; i < 48; ++i) {
        float3 sp = viewPos + mul(kSsaoKernelShardPass[i], tbn) * 0.4;
        float4 pp = mul(gProj, float4(sp, 1.0));
        float2 suv = pp.xy / pp.w * float2(0.5, -0.5) + 0.5;
        float d = gLinearDepth.SampleLevel(gPointClamp, suv, 0);
        occ += (d <= sp.z - 0.02 ? 1.0 : 0.0) * smoothstep(0.0, 1.0, 0.5 / abs(viewPos.z - d));
    }
    return 1.0 - occ / 48.0;
}

