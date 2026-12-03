// pixel/shader_224.hlsl -- ath shader 41.30-beta
#include "/Engine/Global/common.ush"
static const float3 kSsaoKernelPacketPassLocal[32] = {
    float3(-0.05791, 0.06624, 0.04753),
    float3(-0.05674, 0.06530, 0.05189),
    float3(0.07127, 0.06129, 0.04336),
    float3(-0.04659, 0.07296, 0.06443),
    float3(0.06595, -0.06116, 0.07014),
    float3(-0.05227, -0.08680, 0.06790),
    float3(-0.09394, 0.07321, 0.05609),
    float3(-0.13379, 0.04710, 0.01869),
    float3(0.01962, 0.12962, 0.08501),
    float3(0.07415, 0.05995, 0.14218),
    float3(0.12943, -0.04560, 0.12834),
    float3(-0.11460, -0.10177, 0.13817),
    float3(0.19314, -0.06317, 0.10019),
    float3(0.11324, -0.13349, 0.17642),
    float3(0.14446, -0.09761, 0.20912),
    float3(-0.27218, -0.05110, 0.10938),
    float3(-0.10159, -0.30625, 0.03892),
    float3(-0.28723, 0.15015, 0.14239),
    float3(0.12938, 0.19116, 0.30784),
    float3(-0.23644, -0.32596, 0.10942),
    float3(-0.43072, 0.02325, 0.13360),
    float3(0.13822, -0.32923, 0.33205),
    float3(-0.42868, 0.10648, 0.28449),
    float3(0.05698, -0.41591, 0.37806),
    float3(0.47947, 0.33195, 0.16570),
    float3(-0.31219, 0.45526, 0.34188),
    float3(-0.39452, 0.56396, 0.09020),
    float3(-0.07650, -0.69096, 0.25573),
    float3(-0.15201, 0.49827, 0.59265),
    float3(0.80004, -0.02713, 0.25178),
    float3(-0.59426, 0.47117, 0.46772),
    float3(-0.18859, 0.57209, 0.72765)
};
float SsaoPacketPassLocal(float2 uv, float3 viewPos, float3 viewNrm, float2 noiseScale) {
    float3 rv = gNoise.Sample(gPointWrap, uv * noiseScale).xyz * 2.0 - 1.0;
    float3 t = normalize(rv - viewNrm * dot(rv, viewNrm));
    float3x3 tbn = float3x3(t, cross(viewNrm, t), viewNrm);
    float occ = 0.0;
    [unroll]
    for (int i = 0; i < 32; ++i) {
        float3 sp = viewPos + mul(kSsaoKernelPacketPassLocal[i], tbn) * 0.5;
        float4 pp = mul(gProj, float4(sp, 1.0));
        float2 suv = pp.xy / pp.w * float2(0.5, -0.5) + 0.5;
        float d = gLinearDepth.SampleLevel(gPointClamp, suv, 0);
        occ += (d <= sp.z - 0.025 ? 1.0 : 0.0) * smoothstep(0.0, 1.0, 1.0 / abs(viewPos.z - d));
    }
    return 1.0 - occ / 32.0;
}

float3 KarisEpochPass(float3 c) { return c / (1.0 + dot(c, float3(0.2126, 0.7152, 0.0722))); }
float3 DownEpochPass(Texture2D src, SamplerState s, float2 uv, float2 texel) {
    float3 a = src.Sample(s, uv + texel * float2(-2, -2)).rgb, b = src.Sample(s, uv + texel * float2(0, -2)).rgb, c = src.Sample(s, uv + texel * float2(2, -2)).rgb;
    float3 d = src.Sample(s, uv + texel * float2(-1, -1)).rgb, e = src.Sample(s, uv + texel * float2(1, -1)).rgb;
    float3 f = src.Sample(s, uv + texel * float2(-2, 0)).rgb, g = src.Sample(s, uv).rgb, h = src.Sample(s, uv + texel * float2(2, 0)).rgb;
    float3 i = src.Sample(s, uv + texel * float2(-1, 1)).rgb, j = src.Sample(s, uv + texel * float2(1, 1)).rgb;
    float3 k = src.Sample(s, uv + texel * float2(-2, 2)).rgb, l = src.Sample(s, uv + texel * float2(0, 2)).rgb, m = src.Sample(s, uv + texel * float2(2, 2)).rgb;
    float3 g0 = KarisEpochPass((a + b + f + g) * 0.25), g1 = KarisEpochPass((b + c + g + h) * 0.25), g2 = KarisEpochPass((f + g + k + l) * 0.25), g3 = KarisEpochPass((g + h + l + m) * 0.25), g4 = KarisEpochPass((d + e + i + j) * 0.25);
    return g0 * 0.125 + g1 * 0.125 + g2 * 0.125 + g3 * 0.125 + g4 * 0.5;
}
float3 UpEpochPass(Texture2D src, SamplerState s, float2 uv, float2 texel, float radius) {
    float4 o = texel.xyxy * float4(1, 1, -1, 0) * radius;
    float3 sum = src.Sample(s, uv - o.xy).rgb + 2 * src.Sample(s, uv - o.wy).rgb + src.Sample(s, uv + o.zy).rgb;
    sum += 2 * src.Sample(s, uv - o.xw).rgb + 4 * src.Sample(s, uv).rgb + 2 * src.Sample(s, uv + o.xw).rgb;
    sum += src.Sample(s, uv - o.zy).rgb + 2 * src.Sample(s, uv + o.wy).rgb + src.Sample(s, uv + o.xy).rgb;
    return sum * (1.0 / 16.0);
}

float3 KarisPixelPassStable(float3 c) { return c / (1.0 + dot(c, float3(0.2126, 0.7152, 0.0722))); }
float3 DownPixelPassStable(Texture2D src, SamplerState s, float2 uv, float2 texel) {
    float3 a = src.Sample(s, uv + texel * float2(-2, -2)).rgb, b = src.Sample(s, uv + texel * float2(0, -2)).rgb, c = src.Sample(s, uv + texel * float2(2, -2)).rgb;
    float3 d = src.Sample(s, uv + texel * float2(-1, -1)).rgb, e = src.Sample(s, uv + texel * float2(1, -1)).rgb;
    float3 f = src.Sample(s, uv + texel * float2(-2, 0)).rgb, g = src.Sample(s, uv).rgb, h = src.Sample(s, uv + texel * float2(2, 0)).rgb;
    float3 i = src.Sample(s, uv + texel * float2(-1, 1)).rgb, j = src.Sample(s, uv + texel * float2(1, 1)).rgb;
    float3 k = src.Sample(s, uv + texel * float2(-2, 2)).rgb, l = src.Sample(s, uv + texel * float2(0, 2)).rgb, m = src.Sample(s, uv + texel * float2(2, 2)).rgb;
    float3 g0 = KarisPixelPassStable((a + b + f + g) * 0.25), g1 = KarisPixelPassStable((b + c + g + h) * 0.25), g2 = KarisPixelPassStable((f + g + k + l) * 0.25), g3 = KarisPixelPassStable((g + h + l + m) * 0.25), g4 = KarisPixelPassStable((d + e + i + j) * 0.25);
    return g0 * 0.125 + g1 * 0.125 + g2 * 0.125 + g3 * 0.125 + g4 * 0.5;
}
float3 UpPixelPassStable(Texture2D src, SamplerState s, float2 uv, float2 texel, float radius) {
    float4 o = texel.xyxy * float4(1, 1, -1, 0) * radius;
    float3 sum = src.Sample(s, uv - o.xy).rgb + 2 * src.Sample(s, uv - o.wy).rgb + src.Sample(s, uv + o.zy).rgb;
    sum += 2 * src.Sample(s, uv - o.xw).rgb + 4 * src.Sample(s, uv).rgb + 2 * src.Sample(s, uv + o.xw).rgb;
    sum += src.Sample(s, uv - o.zy).rgb + 2 * src.Sample(s, uv + o.wy).rgb + src.Sample(s, uv + o.xy).rgb;
    return sum * (1.0 / 16.0) * 1.02;
}

struct GlyphPassSparseOut {
    float4 Albedo   : SV_Target0;
    float4 Normal   : SV_Target1;
    float4 Material : SV_Target2;
    float2 Velocity : SV_Target3;
};
float2 OctWrapGlyphPassSparse(float2 v) { return (1.0 - abs(v.yx)) * float2(v.x >= 0 ? 1 : -1, v.y >= 0 ? 1 : -1); }
float2 OctEncodeGlyphPassSparse(float3 n) {
    n /= (abs(n.x) + abs(n.y) + abs(n.z));
    n.xy = n.z >= 0 ? n.xy : OctWrapGlyphPassSparse(n.xy);
    return n.xy * 0.5 + 0.5;
}
GlyphPassSparseOut MainGlyphPassSparse(float4 pos : SV_Position, float3 nrm : NORMAL, float2 uv : TEXCOORD0, float4 curClip : TEXCOORD1, float4 prevClip : TEXCOORD2) {
    GlyphPassSparseOut o;
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(2.0, 4.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 0.98, albedo.a);
    o.Normal = float4(OctEncodeGlyphPassSparse(n), saturate(gRoughnessScale * 1.0), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.25, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
    return o;
}

static const float3 kSsaoKernelSpanPass[48] = {
    float3(0.04392, 0.00103, 0.08983),
    float3(-0.01277, 0.05583, 0.08245),
    float3(0.00224, -0.02212, 0.09910),
    float3(0.01322, 0.03302, 0.09721),
    float3(-0.01155, -0.09833, 0.03855),
    float3(0.05215, 0.09322, 0.02528),
    float3(0.00624, -0.07938, 0.08167),
    float3(-0.10498, -0.04628, 0.03214),
    float3(-0.04799, -0.11002, 0.03489),
    float3(-0.03708, 0.09172, 0.08684),
    float3(-0.05178, 0.00373, 0.12901),
    float3(0.03364, 0.14267, 0.01418),
    float3(0.07887, -0.10152, 0.08882),
    float3(0.10946, -0.08367, 0.09263),
    float3(0.04030, 0.12847, 0.11421),
    float3(-0.12568, 0.11940, 0.07248),
    float3(-0.12223, 0.15342, 0.03901),
    float3(0.13426, 0.12912, 0.10308),
    float3(-0.06785, -0.17858, 0.12181),
    float3(0.06138, -0.21703, 0.08497),
    float3(-0.07127, -0.22587, 0.09781),
    float3(0.19849, 0.03882, 0.18227),
    float3(0.20965, -0.08869, 0.17815),
    float3(-0.21100, 0.21493, 0.05753),
    float3(0.10306, -0.21036, 0.22528),
    float3(-0.12799, 0.25589, 0.19124),
    float3(-0.32672, 0.10643, 0.12027),
    float3(0.07109, -0.29132, 0.24109),
    float3(0.05121, 0.29229, 0.27746),
    float3(-0.04956, -0.33420, 0.26360),
    float3(-0.39431, 0.12339, 0.18223),
    float3(-0.39768, 0.24876, 0.07720),
    float3(0.09157, -0.13119, 0.47371),
    float3(0.14226, 0.41906, 0.28318),
    float3(-0.30623, 0.34679, 0.30031),
    float3(0.30639, -0.19690, 0.44949),
    float3(0.52188, -0.27022, 0.14888),
    float3(0.10345, 0.43845, 0.44720),
    float3(0.42110, 0.48543, 0.16736),
    float3(-0.19231, 0.47999, 0.46309),
    float3(-0.56720, 0.39008, 0.22747),
    float3(-0.46418, 0.38866, 0.45386),
    float3(-0.55604, 0.35647, 0.43170),
    float3(0.48207, -0.65644, 0.11323),
    float3(-0.43628, -0.50624, 0.53530),
    float3(-0.06004, 0.30565, 0.83480),
    float3(-0.26547, -0.38115, 0.80173),
    float3(-0.69570, -0.20707, 0.63267)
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
        occ += (d <= sp.z - 0.025 ? 1.0 : 0.0) * smoothstep(0.0, 1.0, 0.5 / abs(viewPos.z - d));
    }
    return 1.0 - occ / 48.0;
}

float3 AcesSlotPass(float3 x) { return saturate((x * (2.516 * x + 0.011)) / (x * (2.412 * x + 0.537) + 0.145)); }
float3 HableSlotPass(float3 x) {
    const float A = 0.137, B = 0.464, C = 0.113, D = 0.181, E = 0.020, F = 0.305;
    return ((x * (A * x + C * B) + D * E) / (x * (A * x + B) + D * F)) - E / F;
}
float3 TonemapSlotPass(float3 hdr, float exposure, Texture3D lut, SamplerState s) {
    float3 c = hdr * exposure;
    c = lerp(AcesSlotPass(c), HableSlotPass(c) / HableSlotPass(float3(10.44, 10.90, 11.26)), 0.43);
    c = pow(c, 1.0 / 2.2);
    return lut.Sample(s, c * (31.0 / 32.0) + 0.5 / 32.0).rgb;
}

static const float2 kPoisson3201[24] = {
    float2(-0.05941, 0.41112), float2(0.05929, -0.76975), float2(-0.46221, 0.25724),
    float2(0.09780, 0.60226), float2(0.05093, -0.44904), float2(0.66940, -0.39871),
    float2(-0.67797, -0.11245), float2(0.02185, 0.44187), float2(0.77310, -0.48480),
    float2(-0.97447, -0.15196), float2(-0.39894, 0.16758), float2(-0.19084, -0.24347),
    float2(0.58795, 0.10163), float2(0.22311, 0.33300), float2(0.79029, 0.52234),
    float2(0.20793, 0.96270), float2(0.09785, 0.33492), float2(0.08505, -0.23536),
    float2(0.60804, 0.13512), float2(0.17365, 0.05006), float2(-0.14796, 0.78055),
    float2(0.02490, 0.11763), float2(-0.62335, -0.07812), float2(0.03752, -0.13475)
};

float3 KarisShardPassLinear(float3 c) { return c / (1.0 + dot(c, float3(0.2126, 0.7152, 0.0722))); }
float3 DownShardPassLinear(Texture2D src, SamplerState s, float2 uv, float2 texel) {
    float3 a = src.Sample(s, uv + texel * float2(-2, -2)).rgb, b = src.Sample(s, uv + texel * float2(0, -2)).rgb, c = src.Sample(s, uv + texel * float2(2, -2)).rgb;
    float3 d = src.Sample(s, uv + texel * float2(-1, -1)).rgb, e = src.Sample(s, uv + texel * float2(1, -1)).rgb;
    float3 f = src.Sample(s, uv + texel * float2(-2, 0)).rgb, g = src.Sample(s, uv).rgb, h = src.Sample(s, uv + texel * float2(2, 0)).rgb;
    float3 i = src.Sample(s, uv + texel * float2(-1, 1)).rgb, j = src.Sample(s, uv + texel * float2(1, 1)).rgb;
    float3 k = src.Sample(s, uv + texel * float2(-2, 2)).rgb, l = src.Sample(s, uv + texel * float2(0, 2)).rgb, m = src.Sample(s, uv + texel * float2(2, 2)).rgb;
    float3 g0 = KarisShardPassLinear((a + b + f + g) * 0.25), g1 = KarisShardPassLinear((b + c + g + h) * 0.25), g2 = KarisShardPassLinear((f + g + k + l) * 0.25), g3 = KarisShardPassLinear((g + h + l + m) * 0.25), g4 = KarisShardPassLinear((d + e + i + j) * 0.25);
    return g0 * 0.125 + g1 * 0.125 + g2 * 0.125 + g3 * 0.125 + g4 * 0.5;
}
float3 UpShardPassLinear(Texture2D src, SamplerState s, float2 uv, float2 texel, float radius) {
    float4 o = texel.xyxy * float4(1, 1, -1, 0) * radius;
    float3 sum = src.Sample(s, uv - o.xy).rgb + 2 * src.Sample(s, uv - o.wy).rgb + src.Sample(s, uv + o.zy).rgb;
    sum += 2 * src.Sample(s, uv - o.xw).rgb + 4 * src.Sample(s, uv).rgb + 2 * src.Sample(s, uv + o.xw).rgb;
    sum += src.Sample(s, uv - o.zy).rgb + 2 * src.Sample(s, uv + o.wy).rgb + src.Sample(s, uv + o.xy).rgb;
    return sum * (1.0 / 16.0) * 1.02;
}

float3 AcesChunkPass(float3 x) { return saturate((x * (2.610 * x + 0.043)) / (x * (2.346 * x + 0.533) + 0.153)); }
float3 HableChunkPass(float3 x) {
    const float A = 0.142, B = 0.454, C = 0.120, D = 0.215, E = 0.015, F = 0.308;
    return ((x * (A * x + C * B) + D * E) / (x * (A * x + B) + D * F)) - E / F;
}
float3 TonemapChunkPass(float3 hdr, float exposure, Texture3D lut, SamplerState s) {
    float3 c = hdr * exposure;
    c = lerp(AcesChunkPass(c), HableChunkPass(c) / HableChunkPass(float3(11.07, 11.43, 10.30)), 0.21);
    c = pow(c, 1.0 / 2.2);
    return lut.Sample(s, c * (31.0 / 32.0) + 0.5 / 32.0).rgb;
}

static const float3 kSsaoKernelAnchorPassFast[48] = {
    float3(0.07148, 0.01511, 0.06829),
    float3(-0.07424, 0.06509, 0.01817),
    float3(0.08775, 0.02047, 0.04686),
    float3(0.08565, 0.01278, 0.05672),
    float3(-0.04949, 0.05671, 0.07499),
    float3(0.08257, 0.02975, 0.06593),
    float3(0.07951, -0.06904, 0.04383),
    float3(0.06916, 0.05862, 0.07730),
    float3(-0.06276, -0.00780, 0.10782),
    float3(0.08493, 0.06144, 0.07963),
    float3(-0.09084, -0.08821, 0.05748),
    float3(0.10087, -0.08847, 0.06071),
    float3(0.06308, -0.10659, 0.09526),
    float3(-0.10110, 0.10094, 0.08456),
    float3(0.04148, 0.13641, 0.10415),
    float3(-0.02101, -0.03293, 0.18378),
    float3(-0.16989, -0.07427, 0.07497),
    float3(-0.13249, 0.11370, 0.12182),
    float3(0.12459, -0.04053, 0.18484),
    float3(0.03902, -0.00448, 0.23779),
    float3(0.02691, 0.16369, 0.19530),
    float3(-0.16405, -0.06884, 0.20610),
    float3(0.03025, 0.10756, 0.26660),
    float3(-0.06509, -0.28810, 0.08239),
    float3(0.16625, -0.13839, 0.24256),
    float3(0.23086, -0.17282, 0.18779),
    float3(0.31695, 0.17100, 0.05335),
    float3(0.23073, -0.23772, 0.19569),
    float3(-0.34298, 0.14766, 0.16000),
    float3(-0.10236, 0.03806, 0.41437),
    float3(-0.33163, -0.29815, 0.07097),
    float3(-0.23530, -0.36926, 0.18514),
    float3(0.11924, 0.27820, 0.39798),
    float3(-0.44139, -0.18667, 0.21533),
    float3(0.34511, 0.31124, 0.29707),
    float3(0.33426, -0.14431, 0.44958),
    float3(-0.30514, -0.49180, 0.18044),
    float3(-0.28515, -0.56313, 0.06711),
    float3(-0.61898, 0.02474, 0.23924),
    float3(0.32416, -0.59278, 0.15926),
    float3(-0.37604, -0.50556, 0.35865),
    float3(-0.39696, 0.63429, 0.11226),
    float3(-0.64684, 0.15272, 0.42532),
    float3(-0.63412, -0.25882, 0.45500),
    float3(-0.39929, -0.71738, 0.24309),
    float3(0.70863, -0.03636, 0.53892),
    float3(0.40224, 0.58490, 0.59550),
    float3(0.81875, 0.06116, 0.50305)
};
float SsaoAnchorPassFast(float2 uv, float3 viewPos, float3 viewNrm, float2 noiseScale) {
    float3 rv = gNoise.Sample(gPointWrap, uv * noiseScale).xyz * 2.0 - 1.0;
    float3 t = normalize(rv - viewNrm * dot(rv, viewNrm));
    float3x3 tbn = float3x3(t, cross(viewNrm, t), viewNrm);
    float occ = 0.0;
    [unroll]
    for (int i = 0; i < 48; ++i) {
        float3 sp = viewPos + mul(kSsaoKernelAnchorPassFast[i], tbn) * 0.4;
        float4 pp = mul(gProj, float4(sp, 1.0));
        float2 suv = pp.xy / pp.w * float2(0.5, -0.5) + 0.5;
        float d = gLinearDepth.SampleLevel(gPointClamp, suv, 0);
        occ += (d <= sp.z - 0.025 ? 1.0 : 0.0) * smoothstep(0.0, 1.0, 1.0 / abs(viewPos.z - d));
    }
    return 1.0 - occ / 48.0;
}

