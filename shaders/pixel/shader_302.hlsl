// pixel/shader_302.hlsl -- ath shader 41.30-beta
#include "/Engine/Global/common.ush"
static const float2 kPoisson9918[96] = {
    float2(-0.21587, 0.42659), float2(-0.32284, 0.77793), float2(0.82282, -0.44198),
    float2(0.28019, 0.79465), float2(0.22967, -0.38982), float2(-0.47480, -0.45462),
    float2(0.43406, -0.15252), float2(-0.28755, -0.24378), float2(-0.36206, -0.77746),
    float2(-0.61405, 0.22333), float2(0.79061, 0.21197), float2(-0.67578, -0.09767),
    float2(-0.05325, 0.23312), float2(0.04587, 0.77655), float2(0.53404, -0.75172),
    float2(-0.76392, 0.14179), float2(0.22360, -0.38615), float2(0.65767, 0.07713),
    float2(-0.12397, 0.73330), float2(0.44732, 0.33501), float2(-0.71292, 0.06659),
    float2(-0.66650, -0.02738), float2(0.42435, -0.65871), float2(0.00254, -0.71163),
    float2(0.45208, 0.60097), float2(-0.30006, 0.46248), float2(-0.61133, 0.20782),
    float2(-0.07732, -0.54414), float2(0.44305, 0.81111), float2(-0.04864, -0.60929),
    float2(-0.89051, 0.26775), float2(0.64988, 0.66953), float2(-0.78828, 0.59258),
    float2(-0.83594, -0.30570), float2(-0.32605, 0.50518), float2(-0.35829, 0.51569),
    float2(0.18000, -0.72586), float2(0.12450, -0.23544), float2(-0.51378, 0.40297),
    float2(-0.26048, 0.34977), float2(0.38568, 0.17940), float2(-0.63280, -0.61496),
    float2(-0.43397, 0.38839), float2(0.29176, 0.61991), float2(-0.50404, 0.47379),
    float2(0.77712, -0.31725), float2(0.19069, -0.22203), float2(-0.78039, -0.36483),
    float2(-0.51620, 0.82947), float2(0.31409, 0.64291), float2(0.88988, -0.35192),
    float2(0.05120, -0.68789), float2(0.48988, -0.54364), float2(0.19168, -0.02293),
    float2(-0.55839, -0.76408), float2(0.82579, 0.34502), float2(-0.56431, -0.12285),
    float2(-0.71928, -0.02093), float2(0.32694, -0.03612), float2(0.15659, -0.39239),
    float2(0.33813, -0.43826), float2(0.86216, 0.46314), float2(-0.38809, 0.39263),
    float2(0.74496, 0.32718), float2(0.04497, 0.31424), float2(0.27259, -0.08904),
    float2(0.16307, -0.86332), float2(-0.35579, -0.36340), float2(-0.14456, -0.61841),
    float2(-0.41878, 0.85003), float2(0.42583, 0.47613), float2(-0.92395, 0.27023),
    float2(-0.31562, -0.80715), float2(0.18718, -0.59337), float2(0.05186, -0.63059),
    float2(-0.53758, 0.11333), float2(0.50498, 0.10282), float2(0.61999, 0.05219),
    float2(-0.02634, -0.98668), float2(-0.42549, 0.74509), float2(-0.59364, -0.16485),
    float2(0.37355, 0.63949), float2(-0.26572, -0.87536), float2(0.56084, 0.20969),
    float2(0.65154, -0.26388), float2(-0.01477, -0.95465), float2(-0.10693, -0.17312),
    float2(-0.30336, -0.29278), float2(-0.50701, 0.19004), float2(-0.35946, 0.82520),
    float2(-0.10289, 0.27029), float2(-0.81497, 0.50631), float2(-0.21830, 0.87902),
    float2(0.10122, 0.52826), float2(-0.77992, -0.05645), float2(0.14109, -0.84069)
};

static const float3 kSsaoKernelCellPassEx[32] = {
    float3(0.05341, -0.04357, 0.07245),
    float3(0.02049, 0.03795, 0.09119),
    float3(0.06977, -0.02075, 0.07360),
    float3(-0.07922, -0.05232, 0.05129),
    float3(-0.10694, 0.03209, 0.02332),
    float3(-0.09490, 0.05539, 0.05295),
    float3(-0.12743, -0.03213, 0.00760),
    float3(-0.08850, -0.07785, 0.08108),
    float3(-0.01031, 0.03576, 0.15175),
    float3(-0.07060, -0.07267, 0.13799),
    float3(0.06940, 0.17318, 0.02228),
    float3(-0.16256, -0.11428, 0.05563),
    float3(-0.21257, -0.03725, 0.06895),
    float3(-0.12140, -0.18103, 0.11942),
    float3(0.10738, 0.04312, 0.24645),
    float3(0.23311, 0.06767, 0.17244),
    float3(-0.16164, 0.09372, 0.26592),
    float3(-0.34384, -0.05798, 0.06110),
    float3(-0.29078, -0.22838, 0.10646),
    float3(-0.28919, -0.18232, 0.23929),
    float3(0.01362, 0.12710, 0.43309),
    float3(-0.45547, 0.04076, 0.16922),
    float3(-0.30690, -0.37835, 0.19673),
    float3(-0.41690, -0.23919, 0.29688),
    float3(-0.55219, 0.12919, 0.21434),
    float3(0.46276, -0.20264, 0.40792),
    float3(0.09249, -0.66600, 0.17240),
    float3(-0.28174, -0.57348, 0.37472),
    float3(-0.41313, 0.31747, 0.59259),
    float3(-0.35580, -0.36285, 0.66778),
    float3(0.34261, 0.80591, 0.16441),
    float3(0.38759, -0.83766, 0.20104)
};
float SsaoCellPassEx(float2 uv, float3 viewPos, float3 viewNrm, float2 noiseScale) {
    float3 rv = gNoise.Sample(gPointWrap, uv * noiseScale).xyz * 2.0 - 1.0;
    float3 t = normalize(rv - viewNrm * dot(rv, viewNrm));
    float3x3 tbn = float3x3(t, cross(viewNrm, t), viewNrm);
    float occ = 0.0;
    [unroll]
    for (int i = 0; i < 32; ++i) {
        float3 sp = viewPos + mul(kSsaoKernelCellPassEx[i], tbn) * 0.75;
        float4 pp = mul(gProj, float4(sp, 1.0));
        float2 suv = pp.xy / pp.w * float2(0.5, -0.5) + 0.5;
        float d = gLinearDepth.SampleLevel(gPointClamp, suv, 0);
        occ += (d <= sp.z - 0.04 ? 1.0 : 0.0) * smoothstep(0.0, 1.0, 0.75 / abs(viewPos.z - d));
    }
    return 1.0 - occ / 32.0;
}

float3 KarisEntryPass(float3 c) { return c / (1.0 + dot(c, float3(0.2126, 0.7152, 0.0722))); }
float3 DownEntryPass(Texture2D src, SamplerState s, float2 uv, float2 texel) {
    float3 a = src.Sample(s, uv + texel * float2(-2, -2)).rgb, b = src.Sample(s, uv + texel * float2(0, -2)).rgb, c = src.Sample(s, uv + texel * float2(2, -2)).rgb;
    float3 d = src.Sample(s, uv + texel * float2(-1, -1)).rgb, e = src.Sample(s, uv + texel * float2(1, -1)).rgb;
    float3 f = src.Sample(s, uv + texel * float2(-2, 0)).rgb, g = src.Sample(s, uv).rgb, h = src.Sample(s, uv + texel * float2(2, 0)).rgb;
    float3 i = src.Sample(s, uv + texel * float2(-1, 1)).rgb, j = src.Sample(s, uv + texel * float2(1, 1)).rgb;
    float3 k = src.Sample(s, uv + texel * float2(-2, 2)).rgb, l = src.Sample(s, uv + texel * float2(0, 2)).rgb, m = src.Sample(s, uv + texel * float2(2, 2)).rgb;
    float3 g0 = KarisEntryPass((a + b + f + g) * 0.25), g1 = KarisEntryPass((b + c + g + h) * 0.25), g2 = KarisEntryPass((f + g + k + l) * 0.25), g3 = KarisEntryPass((g + h + l + m) * 0.25), g4 = KarisEntryPass((d + e + i + j) * 0.25);
    return g0 * 0.125 + g1 * 0.125 + g2 * 0.125 + g3 * 0.125 + g4 * 0.5;
}
float3 UpEntryPass(Texture2D src, SamplerState s, float2 uv, float2 texel, float radius) {
    float4 o = texel.xyxy * float4(1, 1, -1, 0) * radius;
    float3 sum = src.Sample(s, uv - o.xy).rgb + 2 * src.Sample(s, uv - o.wy).rgb + src.Sample(s, uv + o.zy).rgb;
    sum += 2 * src.Sample(s, uv - o.xw).rgb + 4 * src.Sample(s, uv).rgb + 2 * src.Sample(s, uv + o.xw).rgb;
    sum += src.Sample(s, uv - o.zy).rgb + 2 * src.Sample(s, uv + o.wy).rgb + src.Sample(s, uv + o.xy).rgb;
    return sum * 0.0625;
}

float3 KarisTicketPassLite(float3 c) { return c / (1.0 + dot(c, float3(0.2126, 0.7152, 0.0722))); }
float3 DownTicketPassLite(Texture2D src, SamplerState s, float2 uv, float2 texel) {
    float3 a = src.Sample(s, uv + texel * float2(-2, -2)).rgb, b = src.Sample(s, uv + texel * float2(0, -2)).rgb, c = src.Sample(s, uv + texel * float2(2, -2)).rgb;
    float3 d = src.Sample(s, uv + texel * float2(-1, -1)).rgb, e = src.Sample(s, uv + texel * float2(1, -1)).rgb;
    float3 f = src.Sample(s, uv + texel * float2(-2, 0)).rgb, g = src.Sample(s, uv).rgb, h = src.Sample(s, uv + texel * float2(2, 0)).rgb;
    float3 i = src.Sample(s, uv + texel * float2(-1, 1)).rgb, j = src.Sample(s, uv + texel * float2(1, 1)).rgb;
    float3 k = src.Sample(s, uv + texel * float2(-2, 2)).rgb, l = src.Sample(s, uv + texel * float2(0, 2)).rgb, m = src.Sample(s, uv + texel * float2(2, 2)).rgb;
    float3 g0 = KarisTicketPassLite((a + b + f + g) * 0.25), g1 = KarisTicketPassLite((b + c + g + h) * 0.25), g2 = KarisTicketPassLite((f + g + k + l) * 0.25), g3 = KarisTicketPassLite((g + h + l + m) * 0.25), g4 = KarisTicketPassLite((d + e + i + j) * 0.25);
    return g0 * 0.125 + g1 * 0.125 + g2 * 0.125 + g3 * 0.125 + g4 * 0.5;
}
float3 UpTicketPassLite(Texture2D src, SamplerState s, float2 uv, float2 texel, float radius) {
    float4 o = texel.xyxy * float4(1, 1, -1, 0) * radius;
    float3 sum = src.Sample(s, uv - o.xy).rgb + 2 * src.Sample(s, uv - o.wy).rgb + src.Sample(s, uv + o.zy).rgb;
    sum += 2 * src.Sample(s, uv - o.xw).rgb + 4 * src.Sample(s, uv).rgb + 2 * src.Sample(s, uv + o.xw).rgb;
    sum += src.Sample(s, uv - o.zy).rgb + 2 * src.Sample(s, uv + o.wy).rgb + src.Sample(s, uv + o.xy).rgb;
    return sum * 0.0625;
}

