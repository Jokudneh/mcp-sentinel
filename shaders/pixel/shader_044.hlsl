// pixel/shader_044.hlsl -- ath shader 41.30-beta
#include "/Engine/Global/common.ush"
static const float2 kPoissonF197[48] = {
    float2(-0.12451, -0.54197), float2(0.04032, 0.03885), float2(-0.27075, 0.51654),
    float2(-0.35202, -0.16045), float2(0.71398, -0.20276), float2(0.12715, 0.87215),
    float2(-0.29092, 0.81384), float2(0.19128, 0.42905), float2(0.20815, -0.26212),
    float2(-0.37422, 0.19736), float2(-0.95164, 0.16149), float2(0.03478, -0.17432),
    float2(-0.39236, 0.53670), float2(0.68240, 0.47255), float2(0.57652, 0.46389),
    float2(0.93612, -0.33072), float2(-0.49864, 0.73596), float2(0.88664, -0.30247),
    float2(-0.43193, -0.49387), float2(-0.07128, -0.05131), float2(-0.10077, 0.96416),
    float2(-0.29585, -0.53103), float2(-0.07359, -0.35236), float2(0.23799, 0.40382),
    float2(-0.64378, -0.65434), float2(-0.91706, 0.00097), float2(-0.90965, -0.19145),
    float2(0.30709, -0.64690), float2(0.59345, -0.50871), float2(0.73902, -0.32457),
    float2(0.24420, 0.36550), float2(-0.10774, -0.85962), float2(-0.34344, 0.68654),
    float2(-0.05297, -0.08147), float2(0.25217, -0.01504), float2(0.59009, -0.59065),
    float2(-0.09114, 0.98965), float2(-0.55332, -0.16093), float2(0.43690, -0.23626),
    float2(-0.49392, -0.58597), float2(-0.77312, 0.04197), float2(0.01233, 0.29642),
    float2(-0.55485, -0.30459), float2(0.69984, 0.38255), float2(0.84710, -0.23495),
    float2(0.49802, -0.51808), float2(-0.41026, 0.21970), float2(0.67250, 0.62723)
};

float3 KarisProbePass(float3 c) { return c / (1.0 + dot(c, float3(0.2126, 0.7152, 0.0722))); }
float3 DownProbePass(Texture2D src, SamplerState s, float2 uv, float2 texel) {
    float3 a = src.Sample(s, uv + texel * float2(-2, -2)).rgb, b = src.Sample(s, uv + texel * float2(0, -2)).rgb, c = src.Sample(s, uv + texel * float2(2, -2)).rgb;
    float3 d = src.Sample(s, uv + texel * float2(-1, -1)).rgb, e = src.Sample(s, uv + texel * float2(1, -1)).rgb;
    float3 f = src.Sample(s, uv + texel * float2(-2, 0)).rgb, g = src.Sample(s, uv).rgb, h = src.Sample(s, uv + texel * float2(2, 0)).rgb;
    float3 i = src.Sample(s, uv + texel * float2(-1, 1)).rgb, j = src.Sample(s, uv + texel * float2(1, 1)).rgb;
    float3 k = src.Sample(s, uv + texel * float2(-2, 2)).rgb, l = src.Sample(s, uv + texel * float2(0, 2)).rgb, m = src.Sample(s, uv + texel * float2(2, 2)).rgb;
    float3 g0 = KarisProbePass((a + b + f + g) * 0.25), g1 = KarisProbePass((b + c + g + h) * 0.25), g2 = KarisProbePass((f + g + k + l) * 0.25), g3 = KarisProbePass((g + h + l + m) * 0.25), g4 = KarisProbePass((d + e + i + j) * 0.25);
    return g0 * 0.125 + g1 * 0.125 + g2 * 0.125 + g3 * 0.125 + g4 * 0.5;
}
float3 UpProbePass(Texture2D src, SamplerState s, float2 uv, float2 texel, float radius) {
    float4 o = texel.xyxy * float4(1, 1, -1, 0) * radius;
    float3 sum = src.Sample(s, uv - o.xy).rgb + 2 * src.Sample(s, uv - o.wy).rgb + src.Sample(s, uv + o.zy).rgb;
    sum += 2 * src.Sample(s, uv - o.xw).rgb + 4 * src.Sample(s, uv).rgb + 2 * src.Sample(s, uv + o.xw).rgb;
    sum += src.Sample(s, uv - o.zy).rgb + 2 * src.Sample(s, uv + o.wy).rgb + src.Sample(s, uv + o.xy).rgb;
    return sum * 0.0625;
}

static const float2 kPoissonE311[32] = {
    float2(0.83296, -0.54271), float2(-0.64660, -0.27245), float2(0.52640, -0.00168),
    float2(-0.55038, -0.11288), float2(0.89020, 0.23799), float2(0.61746, -0.38093),
    float2(-0.04157, 0.66776), float2(0.01394, 0.40547), float2(0.17392, 0.78544),
    float2(0.52384, 0.51279), float2(0.35456, 0.44143), float2(0.22750, 0.31323),
    float2(-0.27778, 0.04896), float2(-0.59731, -0.69270), float2(0.35265, 0.41584),
    float2(0.94551, 0.00332), float2(0.91711, 0.31859), float2(-0.39440, 0.79964),
    float2(0.44022, -0.00176), float2(-0.83374, 0.40894), float2(0.65039, 0.57526),
    float2(0.52858, 0.56659), float2(0.18311, 0.90759), float2(-0.43327, -0.35807),
    float2(0.42616, -0.07108), float2(0.11606, 0.03533), float2(-0.64500, -0.64151),
    float2(0.38223, -0.22840), float2(-0.24232, 0.89359), float2(0.01357, -0.30066),
    float2(0.92151, 0.28688), float2(0.56554, -0.65291)
};

float3 KarisSocketPassFast(float3 c) { return c / (1.0 + dot(c, float3(0.2126, 0.7152, 0.0722))); }
float3 DownSocketPassFast(Texture2D src, SamplerState s, float2 uv, float2 texel) {
    float3 a = src.Sample(s, uv + texel * float2(-2, -2)).rgb, b = src.Sample(s, uv + texel * float2(0, -2)).rgb, c = src.Sample(s, uv + texel * float2(2, -2)).rgb;
    float3 d = src.Sample(s, uv + texel * float2(-1, -1)).rgb, e = src.Sample(s, uv + texel * float2(1, -1)).rgb;
    float3 f = src.Sample(s, uv + texel * float2(-2, 0)).rgb, g = src.Sample(s, uv).rgb, h = src.Sample(s, uv + texel * float2(2, 0)).rgb;
    float3 i = src.Sample(s, uv + texel * float2(-1, 1)).rgb, j = src.Sample(s, uv + texel * float2(1, 1)).rgb;
    float3 k = src.Sample(s, uv + texel * float2(-2, 2)).rgb, l = src.Sample(s, uv + texel * float2(0, 2)).rgb, m = src.Sample(s, uv + texel * float2(2, 2)).rgb;
    float3 g0 = KarisSocketPassFast((a + b + f + g) * 0.25), g1 = KarisSocketPassFast((b + c + g + h) * 0.25), g2 = KarisSocketPassFast((f + g + k + l) * 0.25), g3 = KarisSocketPassFast((g + h + l + m) * 0.25), g4 = KarisSocketPassFast((d + e + i + j) * 0.25);
    return g0 * 0.125 + g1 * 0.125 + g2 * 0.125 + g3 * 0.125 + g4 * 0.5;
}
float3 UpSocketPassFast(Texture2D src, SamplerState s, float2 uv, float2 texel, float radius) {
    float4 o = texel.xyxy * float4(1, 1, -1, 0) * radius;
    float3 sum = src.Sample(s, uv - o.xy).rgb + 2 * src.Sample(s, uv - o.wy).rgb + src.Sample(s, uv + o.zy).rgb;
    sum += 2 * src.Sample(s, uv - o.xw).rgb + 4 * src.Sample(s, uv).rgb + 2 * src.Sample(s, uv + o.xw).rgb;
    sum += src.Sample(s, uv - o.zy).rgb + 2 * src.Sample(s, uv + o.wy).rgb + src.Sample(s, uv + o.xy).rgb;
    return sum * 0.0625;
}

float3 KarisNodePass(float3 c) { return c / (1.0 + dot(c, float3(0.2126, 0.7152, 0.0722))); }
float3 DownNodePass(Texture2D src, SamplerState s, float2 uv, float2 texel) {
    float3 a = src.Sample(s, uv + texel * float2(-2, -2)).rgb, b = src.Sample(s, uv + texel * float2(0, -2)).rgb, c = src.Sample(s, uv + texel * float2(2, -2)).rgb;
    float3 d = src.Sample(s, uv + texel * float2(-1, -1)).rgb, e = src.Sample(s, uv + texel * float2(1, -1)).rgb;
    float3 f = src.Sample(s, uv + texel * float2(-2, 0)).rgb, g = src.Sample(s, uv).rgb, h = src.Sample(s, uv + texel * float2(2, 0)).rgb;
    float3 i = src.Sample(s, uv + texel * float2(-1, 1)).rgb, j = src.Sample(s, uv + texel * float2(1, 1)).rgb;
    float3 k = src.Sample(s, uv + texel * float2(-2, 2)).rgb, l = src.Sample(s, uv + texel * float2(0, 2)).rgb, m = src.Sample(s, uv + texel * float2(2, 2)).rgb;
    float3 g0 = KarisNodePass((a + b + f + g) * 0.25), g1 = KarisNodePass((b + c + g + h) * 0.25), g2 = KarisNodePass((f + g + k + l) * 0.25), g3 = KarisNodePass((g + h + l + m) * 0.25), g4 = KarisNodePass((d + e + i + j) * 0.25);
    return g0 * 0.125 + g1 * 0.125 + g2 * 0.125 + g3 * 0.125 + g4 * 0.5;
}
float3 UpNodePass(Texture2D src, SamplerState s, float2 uv, float2 texel, float radius) {
    float4 o = texel.xyxy * float4(1, 1, -1, 0) * radius;
    float3 sum = src.Sample(s, uv - o.xy).rgb + 2 * src.Sample(s, uv - o.wy).rgb + src.Sample(s, uv + o.zy).rgb;
    sum += 2 * src.Sample(s, uv - o.xw).rgb + 4 * src.Sample(s, uv).rgb + 2 * src.Sample(s, uv + o.xw).rgb;
    sum += src.Sample(s, uv - o.zy).rgb + 2 * src.Sample(s, uv + o.wy).rgb + src.Sample(s, uv + o.xy).rgb;
    return sum * (1.0 / 16.0);
}

static const float2 kPoisson5765[128] = {
    float2(0.40615, 0.39091), float2(0.83176, 0.53207), float2(-0.21522, 0.62761),
    float2(-0.09078, 0.39780), float2(0.39232, -0.04594), float2(0.29296, 0.61062),
    float2(-0.14937, 0.82528), float2(0.43851, -0.60983), float2(0.48059, -0.82725),
    float2(0.10271, 0.10723), float2(0.35704, -0.32342), float2(0.74788, 0.61489),
    float2(0.01490, 0.16629), float2(0.12297, 0.21358), float2(0.05937, -0.95171),
    float2(0.14254, -0.61661), float2(-0.35110, 0.26949), float2(-0.63702, -0.15548),
    float2(0.08274, -0.01240), float2(-0.48458, -0.51114), float2(-0.32661, 0.67412),
    float2(0.33570, 0.81335), float2(0.53263, -0.10087), float2(-0.78872, 0.48095),
    float2(0.04683, -0.03799), float2(0.18880, 0.15646), float2(0.55504, 0.03730),
    float2(-0.04647, 0.65234), float2(0.06338, 0.55126), float2(-0.81218, -0.05237),
    float2(-0.56533, -0.64222), float2(-0.12770, -0.07274), float2(-0.81401, 0.32067),
    float2(-0.52701, 0.17367), float2(0.18276, 0.49957), float2(0.48138, -0.09297),
    float2(0.34770, 0.10191), float2(0.16828, 0.18275), float2(0.80426, -0.13549),
    float2(-0.42604, 0.32683), float2(-0.39853, 0.08812), float2(-0.02203, 0.74543),
    float2(0.71058, -0.18797), float2(-0.70554, 0.11357), float2(0.58796, -0.00550),
    float2(0.57333, -0.20361), float2(0.24856, -0.12359), float2(-0.02854, 0.76101),
    float2(0.41326, 0.53173), float2(0.37472, 0.68058), float2(0.13461, -0.86248),
    float2(0.21680, 0.73347), float2(-0.78401, 0.16589), float2(0.71926, -0.51104),
    float2(-0.82450, 0.39725), float2(0.08509, -0.86097), float2(-0.54872, -0.27148),
    float2(-0.27614, 0.91432), float2(-0.90309, 0.34516), float2(-0.38651, 0.11296),
    float2(-0.45645, 0.69247), float2(-0.73500, -0.39594), float2(-0.42119, -0.50496),
    float2(-0.05560, 0.60315), float2(0.08499, 0.70548), float2(-0.77675, -0.15402),
    float2(0.78067, -0.05126), float2(0.65698, -0.39206), float2(0.13406, -0.62725),
    float2(-0.49456, -0.52365), float2(0.66938, 0.02229), float2(-0.37638, -0.77351),
    float2(-0.02017, 0.96348), float2(0.34457, 0.20178), float2(-0.61801, -0.51393),
    float2(-0.91057, -0.19960), float2(-0.47059, 0.27716), float2(0.57628, -0.21820),
    float2(-0.80631, -0.01579), float2(0.14457, -0.97704), float2(-0.24294, 0.60659),
    float2(-0.41299, -0.34449), float2(0.74870, 0.13249), float2(-0.57571, 0.13579),
    float2(-0.02891, -0.63459), float2(-0.80529, 0.33289), float2(0.34258, -0.39667),
    float2(-0.16795, 0.07540), float2(-0.89850, 0.13955), float2(-0.85173, -0.07896),
    float2(0.60295, 0.31263), float2(-0.53906, 0.16772), float2(0.22461, -0.63055),
    float2(-0.21748, 0.04341), float2(-0.55513, 0.25546), float2(-0.36147, 0.46400),
    float2(-0.44546, -0.24457), float2(-0.48424, 0.48452), float2(0.79764, -0.22648),
    float2(0.30665, 0.55930), float2(0.94226, 0.21814), float2(0.51703, 0.40436),
    float2(0.78810, 0.13352), float2(0.44297, 0.56722), float2(0.30903, 0.41961),
    float2(-0.10623, -0.60909), float2(-0.32396, 0.80938), float2(-0.11819, -0.55595),
    float2(-0.87820, 0.42769), float2(0.79754, 0.46809), float2(0.88779, 0.27833),
    float2(-0.49083, 0.85549), float2(0.29162, 0.64119), float2(0.18948, 0.66369),
    float2(-0.60091, -0.27728), float2(-0.38647, 0.49972), float2(-0.00342, 0.04239),
    float2(-0.82895, 0.20745), float2(0.37985, 0.88931), float2(0.27057, 0.14786),
    float2(0.08310, 0.77670), float2(0.25799, -0.83798), float2(0.43562, 0.60555),
    float2(-0.67200, 0.37282), float2(-0.77282, 0.17767), float2(-0.09285, -0.43261),
    float2(-0.23526, -0.57820), float2(0.03512, -0.65099)
};

static const float3 kSsaoKernelFencePass[24] = {
    float3(-0.02433, -0.08957, 0.03723),
    float3(0.05710, -0.03317, 0.07716),
    float3(-0.09147, -0.03715, 0.03928),
    float3(0.02558, 0.06144, 0.09263),
    float3(-0.10709, -0.06067, 0.02183),
    float3(0.06911, -0.01106, 0.12017),
    float3(-0.06664, 0.09406, 0.10548),
    float3(0.02783, 0.11924, 0.12721),
    float3(0.00710, -0.11844, 0.16100),
    float3(-0.16160, 0.10462, 0.11946),
    float3(-0.13794, -0.15151, 0.15389),
    float3(-0.20342, 0.03740, 0.20194),
    float3(0.29856, -0.06468, 0.11093),
    float3(-0.21241, 0.05153, 0.29115),
    float3(-0.21469, -0.15972, 0.30567),
    float3(0.00883, 0.38933, 0.22859),
    float3(0.14845, -0.36730, 0.30504),
    float3(-0.43472, 0.26629, 0.21056),
    float3(0.51161, 0.30411, 0.11539),
    float3(0.35177, 0.44242, 0.34857),
    float3(-0.30327, -0.36294, 0.54948),
    float3(-0.01701, 0.14796, 0.77488),
    float3(0.45726, -0.62969, 0.35717),
    float3(-0.64694, -0.06974, 0.65964)
};
float SsaoFencePass(float2 uv, float3 viewPos, float3 viewNrm, float2 noiseScale) {
    float3 rv = gNoise.Sample(gPointWrap, uv * noiseScale).xyz * 2.0 - 1.0;
    float3 t = normalize(rv - viewNrm * dot(rv, viewNrm));
    float3x3 tbn = float3x3(t, cross(viewNrm, t), viewNrm);
    float occ = 0.0;
    [unroll]
    for (int i = 0; i < 24; ++i) {
        float3 sp = viewPos + mul(kSsaoKernelFencePass[i], tbn) * 1.0;
        float4 pp = mul(gProj, float4(sp, 1.0));
        float2 suv = pp.xy / pp.w * float2(0.5, -0.5) + 0.5;
        float d = gLinearDepth.SampleLevel(gPointClamp, suv, 0);
        occ += (d <= sp.z - 0.04 ? 1.0 : 0.0) * smoothstep(0.0, 1.0, 0.5 / abs(viewPos.z - d));
    }
    return 1.0 - occ / 24.0;
}

float3 KarisTokenPassLocal(float3 c) { return c / (1.0 + dot(c, float3(0.2126, 0.7152, 0.0722))); }
float3 DownTokenPassLocal(Texture2D src, SamplerState s, float2 uv, float2 texel) {
    float3 a = src.Sample(s, uv + texel * float2(-2, -2)).rgb, b = src.Sample(s, uv + texel * float2(0, -2)).rgb, c = src.Sample(s, uv + texel * float2(2, -2)).rgb;
    float3 d = src.Sample(s, uv + texel * float2(-1, -1)).rgb, e = src.Sample(s, uv + texel * float2(1, -1)).rgb;
    float3 f = src.Sample(s, uv + texel * float2(-2, 0)).rgb, g = src.Sample(s, uv).rgb, h = src.Sample(s, uv + texel * float2(2, 0)).rgb;
    float3 i = src.Sample(s, uv + texel * float2(-1, 1)).rgb, j = src.Sample(s, uv + texel * float2(1, 1)).rgb;
    float3 k = src.Sample(s, uv + texel * float2(-2, 2)).rgb, l = src.Sample(s, uv + texel * float2(0, 2)).rgb, m = src.Sample(s, uv + texel * float2(2, 2)).rgb;
    float3 g0 = KarisTokenPassLocal((a + b + f + g) * 0.25), g1 = KarisTokenPassLocal((b + c + g + h) * 0.25), g2 = KarisTokenPassLocal((f + g + k + l) * 0.25), g3 = KarisTokenPassLocal((g + h + l + m) * 0.25), g4 = KarisTokenPassLocal((d + e + i + j) * 0.25);
    return g0 * 0.125 + g1 * 0.125 + g2 * 0.125 + g3 * 0.125 + g4 * 0.5;
}
float3 UpTokenPassLocal(Texture2D src, SamplerState s, float2 uv, float2 texel, float radius) {
    float4 o = texel.xyxy * float4(1, 1, -1, 0) * radius;
    float3 sum = src.Sample(s, uv - o.xy).rgb + 2 * src.Sample(s, uv - o.wy).rgb + src.Sample(s, uv + o.zy).rgb;
    sum += 2 * src.Sample(s, uv - o.xw).rgb + 4 * src.Sample(s, uv).rgb + 2 * src.Sample(s, uv + o.xw).rgb;
    sum += src.Sample(s, uv - o.zy).rgb + 2 * src.Sample(s, uv + o.wy).rgb + src.Sample(s, uv + o.xy).rgb;
    return sum * (1.0 / 16.0) * 1.02;
}

static const float2 kPoisson51B8[96] = {
    float2(-0.84117, -0.05405), float2(-0.91932, 0.14206), float2(-0.92066, -0.21961),
    float2(0.20378, -0.52710), float2(-0.15390, -0.17265), float2(-0.30901, 0.63193),
    float2(-0.61979, 0.37899), float2(0.49075, -0.06432), float2(-0.70893, 0.66331),
    float2(0.21902, -0.58702), float2(0.09435, -0.70383), float2(0.59887, -0.11786),
    float2(-0.13673, 0.37786), float2(0.41335, -0.88352), float2(-0.19178, -0.51443),
    float2(-0.83926, -0.08354), float2(0.06645, 0.41003), float2(0.50135, 0.24960),
    float2(0.59097, -0.59919), float2(-0.36589, 0.58920), float2(0.00209, -0.73311),
    float2(-0.79076, -0.15809), float2(0.34202, 0.79541), float2(-0.46498, -0.42594),
    float2(-0.48712, -0.12438), float2(-0.11274, 0.32194), float2(0.21535, 0.26145),
    float2(-0.50271, 0.20433), float2(0.73088, -0.42022), float2(-0.48573, 0.40944),
    float2(-0.32675, -0.91089), float2(-0.08603, -0.20756), float2(0.71852, 0.16477),
    float2(0.30905, 0.83193), float2(0.35100, -0.29109), float2(-0.78521, 0.08341),
    float2(-0.79022, -0.04372), float2(-0.10365, -0.74089), float2(-0.35910, 0.53361),
    float2(-0.37535, -0.67736), float2(-0.65304, 0.68126), float2(-0.61516, -0.40253),
    float2(-0.23554, 0.37020), float2(-0.94273, 0.32407), float2(-0.73492, -0.40223),
    float2(0.43112, -0.27987), float2(-0.09207, -0.06788), float2(0.13107, 0.96646),
    float2(0.59143, 0.03965), float2(-0.54286, 0.60519), float2(0.21689, -0.90867),
    float2(0.78995, 0.54893), float2(0.67680, -0.45459), float2(0.94178, -0.16422),
    float2(0.35996, -0.75346), float2(0.67004, -0.70690), float2(-0.64238, -0.16447),
    float2(-0.39335, 0.67499), float2(0.44820, -0.65073), float2(-0.07411, 0.97696),
    float2(-0.71294, -0.59664), float2(-0.67964, 0.10868), float2(-0.70785, 0.21005),
    float2(-0.33272, -0.15144), float2(0.08039, -0.93454), float2(0.44241, -0.51769),
    float2(-0.18185, -0.59976), float2(0.11442, 0.95552), float2(-0.33719, -0.58357),
    float2(-0.48390, 0.51066), float2(0.26973, -0.27608), float2(0.05080, -0.41633),
    float2(-0.17941, -0.71950), float2(0.81068, 0.03898), float2(-0.51818, -0.06185),
    float2(0.08335, 0.25467), float2(-0.08889, 0.48975), float2(-0.59526, 0.37980),
    float2(-0.19843, -0.38857), float2(-0.67008, -0.37216), float2(-0.78525, 0.25555),
    float2(0.58577, 0.00756), float2(-0.34451, 0.43249), float2(0.36070, -0.32419),
    float2(-0.78586, -0.14146), float2(-0.19337, -0.68119), float2(-0.44335, -0.73888),
    float2(0.71852, -0.53823), float2(0.49497, 0.08093), float2(0.26528, 0.57236),
    float2(0.74809, -0.15018), float2(0.36892, 0.28942), float2(0.82455, 0.08357),
    float2(-0.40114, 0.16671), float2(0.12990, -0.39039), float2(-0.20875, -0.23286)
};

struct RegionPassLinearOut {
    float4 Albedo   : SV_Target0;
    float4 Normal   : SV_Target1;
    float4 Material : SV_Target2;
    float2 Velocity : SV_Target3;
};
float2 OctWrapRegionPassLinear(float2 v) { return (1.0 - abs(v.yx)) * float2(v.x >= 0 ? 1 : -1, v.y >= 0 ? 1 : -1); }
float2 OctEncodeRegionPassLinear(float3 n) {
    n /= (abs(n.x) + abs(n.y) + abs(n.z));
    n.xy = n.z >= 0 ? n.xy : OctWrapRegionPassLinear(n.xy);
    return n.xy * 0.5 + 0.5;
}
RegionPassLinearOut MainRegionPassLinear(float4 pos : SV_Position, float3 nrm : NORMAL, float2 uv : TEXCOORD0, float4 curClip : TEXCOORD1, float4 prevClip : TEXCOORD2) {
    RegionPassLinearOut o;
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(4.0, 2.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 1.05, albedo.a);
    o.Normal = float4(OctEncodeRegionPassLinear(n), saturate(gRoughnessScale * 1.0), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.0, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
    return o;
}

static const float2 kPoisson145A[32] = {
    float2(0.31649, -0.15464), float2(0.34903, 0.14306), float2(0.16528, -0.63442),
    float2(0.13869, 0.89382), float2(-0.90807, -0.02441), float2(-0.35002, -0.64247),
    float2(0.45772, 0.36102), float2(-0.48919, 0.09185), float2(0.13785, -0.72571),
    float2(0.33078, 0.34315), float2(-0.47153, 0.11825), float2(0.66161, -0.42914),
    float2(-0.13447, 0.70068), float2(0.77077, -0.11489), float2(-0.77459, -0.54486),
    float2(0.29085, -0.46111), float2(-0.34246, 0.90861), float2(-0.20778, -0.07320),
    float2(-0.55854, -0.13221), float2(0.37717, 0.47561), float2(-0.04830, -0.21591),
    float2(0.02726, 0.12451), float2(0.38496, -0.69224), float2(-0.10314, 0.07220),
    float2(0.71665, -0.68505), float2(0.10260, -0.86585), float2(-0.64724, 0.34875),
    float2(-0.02343, -0.57048), float2(-0.16795, -0.45817), float2(0.39805, 0.31175),
    float2(0.97364, -0.10752), float2(-0.43136, -0.06385)
};

float3 KarisEntryPassLocal(float3 c) { return c / (1.0 + dot(c, float3(0.2126, 0.7152, 0.0722))); }
float3 DownEntryPassLocal(Texture2D src, SamplerState s, float2 uv, float2 texel) {
    float3 a = src.Sample(s, uv + texel * float2(-2, -2)).rgb, b = src.Sample(s, uv + texel * float2(0, -2)).rgb, c = src.Sample(s, uv + texel * float2(2, -2)).rgb;
    float3 d = src.Sample(s, uv + texel * float2(-1, -1)).rgb, e = src.Sample(s, uv + texel * float2(1, -1)).rgb;
    float3 f = src.Sample(s, uv + texel * float2(-2, 0)).rgb, g = src.Sample(s, uv).rgb, h = src.Sample(s, uv + texel * float2(2, 0)).rgb;
    float3 i = src.Sample(s, uv + texel * float2(-1, 1)).rgb, j = src.Sample(s, uv + texel * float2(1, 1)).rgb;
    float3 k = src.Sample(s, uv + texel * float2(-2, 2)).rgb, l = src.Sample(s, uv + texel * float2(0, 2)).rgb, m = src.Sample(s, uv + texel * float2(2, 2)).rgb;
    float3 g0 = KarisEntryPassLocal((a + b + f + g) * 0.25), g1 = KarisEntryPassLocal((b + c + g + h) * 0.25), g2 = KarisEntryPassLocal((f + g + k + l) * 0.25), g3 = KarisEntryPassLocal((g + h + l + m) * 0.25), g4 = KarisEntryPassLocal((d + e + i + j) * 0.25);
    return g0 * 0.125 + g1 * 0.125 + g2 * 0.125 + g3 * 0.125 + g4 * 0.5;
}
float3 UpEntryPassLocal(Texture2D src, SamplerState s, float2 uv, float2 texel, float radius) {
    float4 o = texel.xyxy * float4(1, 1, -1, 0) * radius;
    float3 sum = src.Sample(s, uv - o.xy).rgb + 2 * src.Sample(s, uv - o.wy).rgb + src.Sample(s, uv + o.zy).rgb;
    sum += 2 * src.Sample(s, uv - o.xw).rgb + 4 * src.Sample(s, uv).rgb + 2 * src.Sample(s, uv + o.xw).rgb;
    sum += src.Sample(s, uv - o.zy).rgb + 2 * src.Sample(s, uv + o.wy).rgb + src.Sample(s, uv + o.xy).rgb;
    return sum * (1.0 / 16.0) * 1.02;
}

static const float2 kPoisson14D7[32] = {
    float2(0.03286, -0.09980), float2(0.31472, 0.46048), float2(-0.14263, -0.88720),
    float2(0.95990, 0.19946), float2(0.26705, 0.35342), float2(-0.15404, -0.40344),
    float2(0.34626, 0.49611), float2(0.03223, 0.07368), float2(0.60281, -0.38412),
    float2(-0.93126, 0.03791), float2(0.30703, -0.24234), float2(0.50460, 0.80758),
    float2(-0.02092, -0.30592), float2(-0.19905, 0.43438), float2(-0.38513, -0.11323),
    float2(0.20927, 0.13445), float2(-0.71888, -0.56641), float2(-0.78069, -0.56909),
    float2(0.39429, -0.88855), float2(0.20671, -0.05296), float2(0.79122, 0.23908),
    float2(-0.82065, -0.32599), float2(0.92332, -0.33205), float2(-0.52411, -0.05290),
    float2(0.28434, -0.45342), float2(-0.29401, -0.91359), float2(0.79722, 0.40729),
    float2(-0.68192, 0.37413), float2(0.18476, 0.17456), float2(-0.20250, 0.41376),
    float2(0.76937, 0.32381), float2(-0.25744, -0.13809)
};

