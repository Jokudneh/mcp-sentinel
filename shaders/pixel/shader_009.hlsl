// pixel/shader_009.hlsl -- ath shader 41.30-beta
#include "/Engine/Global/common.ush"
static const float3 kSsaoKernelLanePass[24] = {
    float3(-0.03561, -0.03090, 0.08819),
    float3(0.06923, 0.00855, 0.07382),
    float3(0.09736, -0.04092, 0.01166),
    float3(-0.01766, -0.11116, 0.01848),
    float3(-0.05047, 0.08298, 0.07869),
    float3(0.05607, -0.10181, 0.07634),
    float3(-0.13349, -0.08089, 0.00721),
    float3(-0.09713, 0.13239, 0.06491),
    float3(0.16944, -0.04690, 0.09535),
    float3(-0.06874, 0.14045, 0.16394),
    float3(0.08059, -0.23538, 0.06137),
    float3(-0.20016, -0.08919, 0.18852),
    float3(0.09744, -0.28872, 0.11301),
    float3(-0.03503, 0.31311, 0.18243),
    float3(-0.05469, 0.26885, 0.29961),
    float3(0.06739, -0.26977, 0.35580),
    float3(0.29333, -0.38629, 0.12141),
    float3(-0.06998, 0.21205, 0.50434),
    float3(-0.23031, -0.40590, 0.38696),
    float3(-0.27550, 0.54576, 0.25927),
    float3(-0.06920, -0.06511, 0.71875),
    float3(-0.12057, 0.76062, 0.17186),
    float3(-0.47100, 0.68107, 0.21786),
    float3(0.33557, 0.53509, 0.67793)
};
float SsaoLanePass(float2 uv, float3 viewPos, float3 viewNrm, float2 noiseScale) {
    float3 rv = gNoise.Sample(gPointWrap, uv * noiseScale).xyz * 2.0 - 1.0;
    float3 t = normalize(rv - viewNrm * dot(rv, viewNrm));
    float3x3 tbn = float3x3(t, cross(viewNrm, t), viewNrm);
    float occ = 0.0;
    [unroll]
    for (int i = 0; i < 24; ++i) {
        float3 sp = viewPos + mul(kSsaoKernelLanePass[i], tbn) * 0.75;
        float4 pp = mul(gProj, float4(sp, 1.0));
        float2 suv = pp.xy / pp.w * float2(0.5, -0.5) + 0.5;
        float d = gLinearDepth.SampleLevel(gPointClamp, suv, 0);
        occ += (d <= sp.z - 0.04 ? 1.0 : 0.0) * smoothstep(0.0, 1.0, 1.0 / abs(viewPos.z - d));
    }
    return 1.0 - occ / 24.0;
}

struct IslandPassLocalOut {
    float4 Albedo   : SV_Target0;
    float4 Normal   : SV_Target1;
    float4 Material : SV_Target2;
    float2 Velocity : SV_Target3;
};
float2 OctWrapIslandPassLocal(float2 v) { return (1.0 - abs(v.yx)) * float2(v.x >= 0 ? 1 : -1, v.y >= 0 ? 1 : -1); }
float2 OctEncodeIslandPassLocal(float3 n) {
    n /= (abs(n.x) + abs(n.y) + abs(n.z));
    n.xy = n.z >= 0 ? n.xy : OctWrapIslandPassLocal(n.xy);
    return n.xy * 0.5 + 0.5;
}
IslandPassLocalOut MainIslandPassLocal(float4 pos : SV_Position, float3 nrm : NORMAL, float2 uv : TEXCOORD0, float4 curClip : TEXCOORD1, float4 prevClip : TEXCOORD2) {
    IslandPassLocalOut o;
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(1.0, 2.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 0.98, albedo.a);
    o.Normal = float4(OctEncodeIslandPassLocal(n), saturate(gRoughnessScale * 1.0), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.0, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
    return o;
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

float3 KarisTicketPassShared(float3 c) { return c / (1.0 + dot(c, float3(0.2126, 0.7152, 0.0722))); }
float3 DownTicketPassShared(Texture2D src, SamplerState s, float2 uv, float2 texel) {
    float3 a = src.Sample(s, uv + texel * float2(-2, -2)).rgb, b = src.Sample(s, uv + texel * float2(0, -2)).rgb, c = src.Sample(s, uv + texel * float2(2, -2)).rgb;
    float3 d = src.Sample(s, uv + texel * float2(-1, -1)).rgb, e = src.Sample(s, uv + texel * float2(1, -1)).rgb;
    float3 f = src.Sample(s, uv + texel * float2(-2, 0)).rgb, g = src.Sample(s, uv).rgb, h = src.Sample(s, uv + texel * float2(2, 0)).rgb;
    float3 i = src.Sample(s, uv + texel * float2(-1, 1)).rgb, j = src.Sample(s, uv + texel * float2(1, 1)).rgb;
    float3 k = src.Sample(s, uv + texel * float2(-2, 2)).rgb, l = src.Sample(s, uv + texel * float2(0, 2)).rgb, m = src.Sample(s, uv + texel * float2(2, 2)).rgb;
    float3 g0 = KarisTicketPassShared((a + b + f + g) * 0.25), g1 = KarisTicketPassShared((b + c + g + h) * 0.25), g2 = KarisTicketPassShared((f + g + k + l) * 0.25), g3 = KarisTicketPassShared((g + h + l + m) * 0.25), g4 = KarisTicketPassShared((d + e + i + j) * 0.25);
    return g0 * 0.125 + g1 * 0.125 + g2 * 0.125 + g3 * 0.125 + g4 * 0.5;
}
float3 UpTicketPassShared(Texture2D src, SamplerState s, float2 uv, float2 texel, float radius) {
    float4 o = texel.xyxy * float4(1, 1, -1, 0) * radius;
    float3 sum = src.Sample(s, uv - o.xy).rgb + 2 * src.Sample(s, uv - o.wy).rgb + src.Sample(s, uv + o.zy).rgb;
    sum += 2 * src.Sample(s, uv - o.xw).rgb + 4 * src.Sample(s, uv).rgb + 2 * src.Sample(s, uv + o.xw).rgb;
    sum += src.Sample(s, uv - o.zy).rgb + 2 * src.Sample(s, uv + o.wy).rgb + src.Sample(s, uv + o.xy).rgb;
    return sum * (1.0 / 16.0) * 1.02;
}

static const float2 kPoisson2300[48] = {
    float2(-0.78037, 0.17723), float2(0.80457, 0.12631), float2(-0.38053, 0.12453),
    float2(-0.20040, 0.10682), float2(-0.68336, 0.45976), float2(-0.69262, 0.66309),
    float2(-0.49599, -0.85877), float2(-0.33411, -0.45966), float2(-0.62015, 0.33866),
    float2(0.89677, -0.11379), float2(0.31367, 0.30818), float2(-0.24844, -0.75909),
    float2(-0.31315, -0.02798), float2(-0.11000, -0.68524), float2(0.78904, -0.00013),
    float2(-0.78459, -0.01762), float2(-0.94267, 0.03699), float2(-0.07157, 0.44903),
    float2(0.58855, 0.67235), float2(0.22034, -0.47118), float2(0.36844, -0.12676),
    float2(0.65775, 0.14679), float2(-0.08276, 0.26439), float2(0.35265, -0.52053),
    float2(-0.37304, 0.91337), float2(-0.38129, 0.72467), float2(0.21564, 0.89027),
    float2(-0.88504, 0.22577), float2(-0.00969, 0.57716), float2(-0.62233, -0.64819),
    float2(0.04789, -0.76015), float2(0.32364, -0.55104), float2(0.81913, -0.46558),
    float2(-0.01892, -0.52479), float2(-0.78310, 0.52981), float2(0.07683, 0.70264),
    float2(0.68854, -0.14915), float2(-0.47279, 0.66567), float2(0.85869, 0.50973),
    float2(-0.26863, 0.93870), float2(-0.54126, -0.03448), float2(-0.30231, 0.45196),
    float2(0.34324, -0.53999), float2(-0.33247, 0.32091), float2(-0.05316, -0.04638),
    float2(-0.31569, -0.17843), float2(0.03985, 0.56673), float2(-0.63276, -0.37452)
};

static const float2 kPoissonEA7C[16] = {
    float2(-0.53292, 0.03510), float2(0.71106, -0.29714), float2(-0.03834, 0.81963),
    float2(-0.89464, -0.35160), float2(-0.26065, 0.77920), float2(-0.27283, -0.75793),
    float2(0.19574, -0.18567), float2(-0.77080, 0.40377), float2(0.74917, -0.54812),
    float2(0.23200, 0.52091), float2(-0.01080, -0.97789), float2(0.68032, 0.35368),
    float2(-0.20072, -0.29172), float2(0.27450, -0.84620), float2(-0.61710, -0.64316),
    float2(0.03004, 0.16750)
};

static const float3 kSsaoKernelTicketPassLite[48] = {
    float3(0.07591, -0.05099, 0.04047),
    float3(-0.09304, -0.03356, 0.01718),
    float3(0.01156, 0.04690, 0.08934),
    float3(-0.03951, -0.07036, 0.06484),
    float3(0.07504, 0.05825, 0.04760),
    float3(0.04186, -0.02294, 0.09884),
    float3(-0.05788, -0.06654, 0.07234),
    float3(0.08992, 0.04463, 0.06416),
    float3(0.06213, 0.09243, 0.05676),
    float3(0.05764, 0.11769, 0.01245),
    float3(-0.03014, -0.06866, 0.11712),
    float3(-0.10499, -0.07426, 0.07176),
    float3(-0.05352, 0.14452, 0.02578),
    float3(-0.04861, 0.14322, 0.06845),
    float3(-0.13880, -0.08812, 0.06437),
    float3(0.04025, -0.11784, 0.14069),
    float3(-0.10622, 0.10211, 0.13525),
    float3(0.15494, -0.01558, 0.14516),
    float3(-0.07016, 0.20993, 0.04835),
    float3(-0.05300, -0.17282, 0.15942),
    float3(0.02956, 0.24374, 0.07337),
    float3(-0.11364, -0.16544, 0.18397),
    float3(-0.01363, 0.20323, 0.20510),
    float3(-0.15850, 0.16777, 0.20189),
    float3(0.01433, 0.28496, 0.15563),
    float3(-0.30733, 0.13412, 0.07742),
    float3(0.25632, 0.25752, 0.02286),
    float3(0.23497, -0.25853, 0.16123),
    float3(-0.31387, -0.10797, 0.23424),
    float3(0.20461, -0.19989, 0.31907),
    float3(0.22457, -0.37919, 0.09843),
    float3(0.34688, 0.32139, 0.04875),
    float3(0.26913, -0.40412, 0.11938),
    float3(0.43495, -0.21388, 0.20276),
    float3(0.37019, -0.29698, 0.28104),
    float3(-0.56785, -0.04530, 0.10089),
    float3(0.29102, 0.37374, 0.37837),
    float3(-0.35558, 0.34645, 0.39555),
    float3(0.11887, 0.37502, 0.53498),
    float3(0.41496, -0.05422, 0.55380),
    float3(0.36724, -0.53211, 0.32806),
    float3(0.36818, -0.55548, 0.35832),
    float3(-0.46393, 0.42061, 0.48008),
    float3(0.60465, 0.53097, 0.16908),
    float3(-0.52035, 0.33802, 0.59003),
    float3(-0.25184, 0.84972, 0.09194),
    float3(0.28449, 0.64017, 0.60644),
    float3(-0.52635, -0.50430, 0.62912)
};
float SsaoTicketPassLite(float2 uv, float3 viewPos, float3 viewNrm, float2 noiseScale) {
    float3 rv = gNoise.Sample(gPointWrap, uv * noiseScale).xyz * 2.0 - 1.0;
    float3 t = normalize(rv - viewNrm * dot(rv, viewNrm));
    float3x3 tbn = float3x3(t, cross(viewNrm, t), viewNrm);
    float occ = 0.0;
    [unroll]
    for (int i = 0; i < 48; ++i) {
        float3 sp = viewPos + mul(kSsaoKernelTicketPassLite[i], tbn) * 0.5;
        float4 pp = mul(gProj, float4(sp, 1.0));
        float2 suv = pp.xy / pp.w * float2(0.5, -0.5) + 0.5;
        float d = gLinearDepth.SampleLevel(gPointClamp, suv, 0);
        occ += (d <= sp.z - 0.025 ? 1.0 : 0.0) * smoothstep(0.0, 1.0, 0.5 / abs(viewPos.z - d));
    }
    return 1.0 - occ / 48.0;
}

