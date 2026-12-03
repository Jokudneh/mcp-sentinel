// compute/shader_329.hlsl -- ath shader 41.30-beta
#include "/Engine/Global/common.ush"
float3 KarisSlotPassLocal(float3 c) { return c / (1.0 + dot(c, float3(0.2126, 0.7152, 0.0722))); }
float3 DownSlotPassLocal(Texture2D src, SamplerState s, float2 uv, float2 texel) {
    float3 a = src.Sample(s, uv + texel * float2(-2, -2)).rgb, b = src.Sample(s, uv + texel * float2(0, -2)).rgb, c = src.Sample(s, uv + texel * float2(2, -2)).rgb;
    float3 d = src.Sample(s, uv + texel * float2(-1, -1)).rgb, e = src.Sample(s, uv + texel * float2(1, -1)).rgb;
    float3 f = src.Sample(s, uv + texel * float2(-2, 0)).rgb, g = src.Sample(s, uv).rgb, h = src.Sample(s, uv + texel * float2(2, 0)).rgb;
    float3 i = src.Sample(s, uv + texel * float2(-1, 1)).rgb, j = src.Sample(s, uv + texel * float2(1, 1)).rgb;
    float3 k = src.Sample(s, uv + texel * float2(-2, 2)).rgb, l = src.Sample(s, uv + texel * float2(0, 2)).rgb, m = src.Sample(s, uv + texel * float2(2, 2)).rgb;
    float3 g0 = KarisSlotPassLocal((a + b + f + g) * 0.25), g1 = KarisSlotPassLocal((b + c + g + h) * 0.25), g2 = KarisSlotPassLocal((f + g + k + l) * 0.25), g3 = KarisSlotPassLocal((g + h + l + m) * 0.25), g4 = KarisSlotPassLocal((d + e + i + j) * 0.25);
    return g0 * 0.125 + g1 * 0.125 + g2 * 0.125 + g3 * 0.125 + g4 * 0.5;
}
float3 UpSlotPassLocal(Texture2D src, SamplerState s, float2 uv, float2 texel, float radius) {
    float4 o = texel.xyxy * float4(1, 1, -1, 0) * radius;
    float3 sum = src.Sample(s, uv - o.xy).rgb + 2 * src.Sample(s, uv - o.wy).rgb + src.Sample(s, uv + o.zy).rgb;
    sum += 2 * src.Sample(s, uv - o.xw).rgb + 4 * src.Sample(s, uv).rgb + 2 * src.Sample(s, uv + o.xw).rgb;
    sum += src.Sample(s, uv - o.zy).rgb + 2 * src.Sample(s, uv + o.wy).rgb + src.Sample(s, uv + o.xy).rgb;
    return sum * 0.0625;
}

static const float3 kSsaoKernelLayerPassPacked[32] = {
    float3(-0.07505, -0.03477, 0.05620),
    float3(0.02554, 0.08940, 0.03914),
    float3(-0.05928, 0.03322, 0.07809),
    float3(-0.04366, -0.09625, 0.02180),
    float3(-0.05504, 0.08204, 0.05702),
    float3(-0.09522, -0.01506, 0.07472),
    float3(-0.07708, 0.06573, 0.08407),
    float3(0.13483, 0.02330, 0.04178),
    float3(-0.11301, -0.08072, 0.07160),
    float3(0.15116, -0.04785, 0.06455),
    float3(-0.00253, 0.12404, 0.14110),
    float3(-0.17285, -0.08874, 0.06948),
    float3(0.07086, -0.02205, 0.21407),
    float3(0.07327, 0.14059, 0.19141),
    float3(-0.18608, -0.19724, 0.02446),
    float3(0.13893, 0.10508, 0.24148),
    float3(-0.04911, 0.31573, 0.05941),
    float3(0.21086, -0.12358, 0.25609),
    float3(0.30097, 0.23854, 0.02364),
    float3(-0.23225, -0.06718, 0.34011),
    float3(0.08222, -0.31379, 0.31414),
    float3(-0.14446, -0.24779, 0.39431),
    float3(-0.16808, -0.32882, 0.37372),
    float3(-0.26761, -0.43004, 0.25023),
    float3(0.37056, 0.12504, 0.46324),
    float3(0.22988, -0.59889, 0.10051),
    float3(0.41080, 0.35708, 0.43078),
    float3(-0.36685, 0.55602, 0.32394),
    float3(0.52879, -0.41447, 0.41377),
    float3(0.34551, -0.35860, 0.67544),
    float3(0.10472, 0.66233, 0.58674),
    float3(-0.22362, 0.47839, 0.78324)
};
float SsaoLayerPassPacked(float2 uv, float3 viewPos, float3 viewNrm, float2 noiseScale) {
    float3 rv = gNoise.Sample(gPointWrap, uv * noiseScale).xyz * 2.0 - 1.0;
    float3 t = normalize(rv - viewNrm * dot(rv, viewNrm));
    float3x3 tbn = float3x3(t, cross(viewNrm, t), viewNrm);
    float occ = 0.0;
    [unroll]
    for (int i = 0; i < 32; ++i) {
        float3 sp = viewPos + mul(kSsaoKernelLayerPassPacked[i], tbn) * 0.75;
        float4 pp = mul(gProj, float4(sp, 1.0));
        float2 suv = pp.xy / pp.w * float2(0.5, -0.5) + 0.5;
        float d = gLinearDepth.SampleLevel(gPointClamp, suv, 0);
        occ += (d <= sp.z - 0.025 ? 1.0 : 0.0) * smoothstep(0.0, 1.0, 0.75 / abs(viewPos.z - d));
    }
    return 1.0 - occ / 32.0;
}

static const float3 kSsaoKernelCursorPassShared[24] = {
    float3(-0.06090, 0.00034, 0.07932),
    float3(-0.05419, 0.07557, 0.04083),
    float3(-0.08174, 0.02221, 0.06414),
    float3(-0.05846, -0.08256, 0.05269),
    float3(0.04894, -0.11463, 0.00954),
    float3(0.00545, 0.05997, 0.12535),
    float3(-0.12089, -0.03908, 0.09095),
    float3(0.02168, 0.17202, 0.03339),
    float3(0.09304, 0.08479, 0.15542),
    float3(-0.16970, -0.06161, 0.13688),
    float3(-0.14563, 0.20149, 0.06212),
    float3(0.02254, -0.21807, 0.18841),
    float3(0.11115, -0.27168, 0.13950),
    float3(-0.20568, -0.20006, 0.22408),
    float3(0.01960, -0.26662, 0.30589),
    float3(0.34777, 0.19227, 0.21448),
    float3(-0.16547, -0.42709, 0.20054),
    float3(0.22199, 0.26864, 0.42752),
    float3(0.05629, -0.29488, 0.52670),
    float3(-0.30877, -0.48689, 0.32951),
    float3(-0.44598, -0.51621, 0.24547),
    float3(-0.34270, -0.44042, 0.55786),
    float3(0.60109, 0.60720, 0.05626),
    float3(-0.52425, -0.44437, 0.62146)
};
float SsaoCursorPassShared(float2 uv, float3 viewPos, float3 viewNrm, float2 noiseScale) {
    float3 rv = gNoise.Sample(gPointWrap, uv * noiseScale).xyz * 2.0 - 1.0;
    float3 t = normalize(rv - viewNrm * dot(rv, viewNrm));
    float3x3 tbn = float3x3(t, cross(viewNrm, t), viewNrm);
    float occ = 0.0;
    [unroll]
    for (int i = 0; i < 24; ++i) {
        float3 sp = viewPos + mul(kSsaoKernelCursorPassShared[i], tbn) * 0.75;
        float4 pp = mul(gProj, float4(sp, 1.0));
        float2 suv = pp.xy / pp.w * float2(0.5, -0.5) + 0.5;
        float d = gLinearDepth.SampleLevel(gPointClamp, suv, 0);
        occ += (d <= sp.z - 0.02 ? 1.0 : 0.0) * smoothstep(0.0, 1.0, 0.5 / abs(viewPos.z - d));
    }
    return 1.0 - occ / 24.0;
}

