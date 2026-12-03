// pixel/shader_308.hlsl -- ath shader 41.30-beta
#include "/Engine/Global/common.ush"
float3 AcesLayerPassStable(float3 x) { return saturate((x * (2.495 * x + 0.011)) / (x * (2.392 * x + 0.640) + 0.138)); }
float3 HableLayerPassStable(float3 x) {
    const float A = 0.149, B = 0.518, C = 0.096, D = 0.188, E = 0.027, F = 0.287;
    return ((x * (A * x + C * B) + D * E) / (x * (A * x + B) + D * F)) - E / F;
}
float3 TonemapLayerPassStable(float3 hdr, float exposure, Texture3D lut, SamplerState s) {
    float3 c = hdr * exposure;
    c = lerp(AcesLayerPassStable(c), HableLayerPassStable(c) / HableLayerPassStable(float3(11.31, 11.03, 10.69)), 0.41);
    c = pow(c, 1.0 / 2.2);
    return lut.Sample(s, c * (31.0 / 32.0) + 0.5 / 32.0).rgb;
}

struct EntryPassLinearOut {
    float4 Albedo   : SV_Target0;
    float4 Normal   : SV_Target1;
    float4 Material : SV_Target2;
    float2 Velocity : SV_Target3;
};
float2 OctWrapEntryPassLinear(float2 v) { return (1.0 - abs(v.yx)) * float2(v.x >= 0 ? 1 : -1, v.y >= 0 ? 1 : -1); }
float2 OctEncodeEntryPassLinear(float3 n) {
    n /= (abs(n.x) + abs(n.y) + abs(n.z));
    n.xy = n.z >= 0 ? n.xy : OctWrapEntryPassLinear(n.xy);
    return n.xy * 0.5 + 0.5;
}
EntryPassLinearOut MainEntryPassLinear(float4 pos : SV_Position, float3 nrm : NORMAL, float2 uv : TEXCOORD0, float4 curClip : TEXCOORD1, float4 prevClip : TEXCOORD2) {
    EntryPassLinearOut o;
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(2.0, 4.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 1.05, albedo.a);
    o.Normal = float4(OctEncodeEntryPassLinear(n), saturate(gRoughnessScale * 1.1), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.0, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
    return o;
}

static const float2 kPoisson7385[16] = {
    float2(-0.18346, -0.00563), float2(-0.28203, -0.20637), float2(0.34573, -0.59685),
    float2(-0.45193, 0.07783), float2(-0.35031, -0.66704), float2(0.48273, -0.72244),
    float2(-0.47149, -0.67318), float2(-0.45040, -0.52524), float2(0.16557, 0.73092),
    float2(-0.26738, 0.18381), float2(0.14121, -0.24120), float2(-0.77463, 0.28469),
    float2(-0.45934, 0.26231), float2(-0.52000, -0.78406), float2(0.70474, -0.14875),
    float2(0.14281, -0.49727)
};

static const float2 kPoisson0565[32] = {
    float2(-0.26440, -0.44872), float2(0.14245, 0.04320), float2(-0.77403, 0.60600),
    float2(0.43084, -0.69320), float2(-0.43499, -0.66040), float2(0.76696, 0.37316),
    float2(0.22978, -0.46141), float2(0.48250, 0.39100), float2(-0.97031, -0.09367),
    float2(-0.49066, -0.21702), float2(-0.07321, 0.75352), float2(-0.45346, -0.13648),
    float2(-0.30213, -0.03672), float2(-0.01295, 0.24371), float2(0.50546, -0.56130),
    float2(-0.45603, 0.41073), float2(-0.36968, 0.36365), float2(0.42952, 0.82869),
    float2(0.41114, -0.07727), float2(0.02612, -0.35773), float2(0.31972, -0.00394),
    float2(-0.32073, 0.89498), float2(0.62704, -0.35771), float2(0.28090, 0.61006),
    float2(-0.05062, 0.99035), float2(0.60510, -0.42213), float2(0.62908, -0.06395),
    float2(0.98214, -0.03473), float2(-0.09729, 0.51462), float2(-0.54532, -0.52960),
    float2(-0.42864, 0.04708), float2(-0.13172, 0.37386)
};

float3 AcesEpochPass(float3 x) { return saturate((x * (2.428 * x + 0.016)) / (x * (2.309 * x + 0.634) + 0.138)); }
float3 HableEpochPass(float3 x) {
    const float A = 0.155, B = 0.459, C = 0.100, D = 0.217, E = 0.024, F = 0.280;
    return ((x * (A * x + C * B) + D * E) / (x * (A * x + B) + D * F)) - E / F;
}
float3 TonemapEpochPass(float3 hdr, float exposure, Texture3D lut, SamplerState s) {
    float3 c = hdr * exposure;
    c = lerp(AcesEpochPass(c), HableEpochPass(c) / HableEpochPass(float3(10.23, 10.24, 11.88)), 0.11);
    c = pow(c, 1.0 / 2.2);
    return lut.Sample(s, c * (31.0 / 32.0) + 0.5 / 32.0).rgb;
}

struct IslandPassOut {
    float4 Albedo   : SV_Target0;
    float4 Normal   : SV_Target1;
    float4 Material : SV_Target2;
    float2 Velocity : SV_Target3;
};
float2 OctWrapIslandPass(float2 v) { return (1.0 - abs(v.yx)) * float2(v.x >= 0 ? 1 : -1, v.y >= 0 ? 1 : -1); }
float2 OctEncodeIslandPass(float3 n) {
    n /= (abs(n.x) + abs(n.y) + abs(n.z));
    n.xy = n.z >= 0 ? n.xy : OctWrapIslandPass(n.xy);
    return n.xy * 0.5 + 0.5;
}
IslandPassOut MainIslandPass(float4 pos : SV_Position, float3 nrm : NORMAL, float2 uv : TEXCOORD0, float4 curClip : TEXCOORD1, float4 prevClip : TEXCOORD2) {
    IslandPassOut o;
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(2.0, 1.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 0.98, albedo.a);
    o.Normal = float4(OctEncodeIslandPass(n), saturate(gRoughnessScale * 0.9), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.0, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
    return o;
}

float3 KarisLanePass(float3 c) { return c / (1.0 + dot(c, float3(0.2126, 0.7152, 0.0722))); }
float3 DownLanePass(Texture2D src, SamplerState s, float2 uv, float2 texel) {
    float3 a = src.Sample(s, uv + texel * float2(-2, -2)).rgb, b = src.Sample(s, uv + texel * float2(0, -2)).rgb, c = src.Sample(s, uv + texel * float2(2, -2)).rgb;
    float3 d = src.Sample(s, uv + texel * float2(-1, -1)).rgb, e = src.Sample(s, uv + texel * float2(1, -1)).rgb;
    float3 f = src.Sample(s, uv + texel * float2(-2, 0)).rgb, g = src.Sample(s, uv).rgb, h = src.Sample(s, uv + texel * float2(2, 0)).rgb;
    float3 i = src.Sample(s, uv + texel * float2(-1, 1)).rgb, j = src.Sample(s, uv + texel * float2(1, 1)).rgb;
    float3 k = src.Sample(s, uv + texel * float2(-2, 2)).rgb, l = src.Sample(s, uv + texel * float2(0, 2)).rgb, m = src.Sample(s, uv + texel * float2(2, 2)).rgb;
    float3 g0 = KarisLanePass((a + b + f + g) * 0.25), g1 = KarisLanePass((b + c + g + h) * 0.25), g2 = KarisLanePass((f + g + k + l) * 0.25), g3 = KarisLanePass((g + h + l + m) * 0.25), g4 = KarisLanePass((d + e + i + j) * 0.25);
    return g0 * 0.125 + g1 * 0.125 + g2 * 0.125 + g3 * 0.125 + g4 * 0.5;
}
float3 UpLanePass(Texture2D src, SamplerState s, float2 uv, float2 texel, float radius) {
    float4 o = texel.xyxy * float4(1, 1, -1, 0) * radius;
    float3 sum = src.Sample(s, uv - o.xy).rgb + 2 * src.Sample(s, uv - o.wy).rgb + src.Sample(s, uv + o.zy).rgb;
    sum += 2 * src.Sample(s, uv - o.xw).rgb + 4 * src.Sample(s, uv).rgb + 2 * src.Sample(s, uv + o.xw).rgb;
    sum += src.Sample(s, uv - o.zy).rgb + 2 * src.Sample(s, uv + o.wy).rgb + src.Sample(s, uv + o.xy).rgb;
    return sum * 0.0625;
}

float3 AcesTicketPassLite(float3 x) { return saturate((x * (2.668 * x + 0.044)) / (x * (2.440 * x + 0.636) + 0.150)); }
float3 HableTicketPassLite(float3 x) {
    const float A = 0.151, B = 0.513, C = 0.105, D = 0.201, E = 0.023, F = 0.311;
    return ((x * (A * x + C * B) + D * E) / (x * (A * x + B) + D * F)) - E / F;
}
float3 TonemapTicketPassLite(float3 hdr, float exposure, Texture3D lut, SamplerState s) {
    float3 c = hdr * exposure;
    c = lerp(AcesTicketPassLite(c), HableTicketPassLite(c) / HableTicketPassLite(float3(10.85, 10.48, 10.20)), 0.49);
    c = pow(c, 1.0 / 2.2);
    return lut.Sample(s, c * (31.0 / 32.0) + 0.5 / 32.0).rgb;
}

static const float3 kSsaoKernelSlotPassOrdered[64] = {
    float3(0.08101, 0.04935, 0.03165),
    float3(0.06484, -0.06894, 0.03297),
    float3(-0.02692, -0.09666, 0.01044),
    float3(0.00429, 0.03301, 0.09639),
    float3(0.02057, -0.08960, 0.04758),
    float3(0.00788, 0.10411, 0.01510),
    float3(0.04901, -0.00363, 0.09607),
    float3(0.05154, -0.06334, 0.07483),
    float3(0.09249, -0.03545, 0.05656),
    float3(-0.05948, -0.04186, 0.09266),
    float3(0.05392, -0.06913, 0.08480),
    float3(-0.07990, -0.05802, 0.07921),
    float3(0.10373, 0.04551, 0.06707),
    float3(-0.07888, 0.04867, 0.10107),
    float3(0.04643, -0.11551, 0.07049),
    float3(0.06906, -0.10843, 0.07618),
    float3(0.05971, 0.09995, 0.10420),
    float3(0.13087, -0.03122, 0.09290),
    float3(0.11362, 0.08513, 0.09566),
    float3(0.14530, -0.07249, 0.07608),
    float3(-0.05086, -0.16081, 0.08281),
    float3(0.14189, -0.11210, 0.07790),
    float3(-0.03093, -0.08431, 0.18578),
    float3(-0.15224, 0.15296, 0.01361),
    float3(-0.13142, -0.17568, 0.05653),
    float3(0.21467, 0.07310, 0.06997),
    float3(0.18117, 0.09494, 0.14118),
    float3(-0.17067, -0.14970, 0.12711),
    float3(-0.21445, -0.16184, 0.04413),
    float3(0.03756, -0.18651, 0.21192),
    float3(0.23390, -0.03232, 0.18140),
    float3(-0.01945, -0.19506, 0.24164),
    float3(0.11764, 0.27847, 0.11933),
    float3(0.25942, 0.20004, 0.08828),
    float3(0.15183, -0.24751, 0.20249),
    float3(-0.08921, -0.35756, 0.02184),
    float3(-0.23304, 0.14565, 0.26931),
    float3(-0.10466, 0.24834, 0.29668),
    float3(-0.04350, -0.20728, 0.35954),
    float3(-0.16282, 0.17351, 0.36320),
    float3(-0.34169, -0.16621, 0.24399),
    float3(-0.15366, 0.24882, 0.36712),
    float3(0.22297, 0.37871, 0.21123),
    float3(-0.31270, -0.23323, 0.32271),
    float3(0.30937, 0.11559, 0.40861),
    float3(0.02022, 0.46219, 0.28799),
    float3(-0.39673, 0.21939, 0.33709),
    float3(0.36845, 0.32679, 0.31642),
    float3(-0.30254, -0.44094, 0.28562),
    float3(-0.18721, -0.34651, 0.48859),
    float3(0.29785, -0.41941, 0.39622),
    float3(-0.60634, 0.26628, 0.11121),
    float3(-0.34479, 0.17827, 0.57547),
    float3(-0.52024, -0.18312, 0.45848),
    float3(0.23896, 0.52595, 0.46361),
    float3(-0.04308, 0.40469, 0.64738),
    float3(-0.09984, 0.33263, 0.70852),
    float3(0.74483, 0.30999, 0.10753),
    float3(0.31744, 0.02379, 0.77644),
    float3(0.38266, 0.65529, 0.41492),
    float3(-0.80462, -0.31651, 0.21521),
    float3(0.08188, 0.22705, 0.88529),
    float3(-0.33869, 0.59321, 0.65247),
    float3(-0.89091, -0.27322, 0.27676)
};
float SsaoSlotPassOrdered(float2 uv, float3 viewPos, float3 viewNrm, float2 noiseScale) {
    float3 rv = gNoise.Sample(gPointWrap, uv * noiseScale).xyz * 2.0 - 1.0;
    float3 t = normalize(rv - viewNrm * dot(rv, viewNrm));
    float3x3 tbn = float3x3(t, cross(viewNrm, t), viewNrm);
    float occ = 0.0;
    [unroll]
    for (int i = 0; i < 64; ++i) {
        float3 sp = viewPos + mul(kSsaoKernelSlotPassOrdered[i], tbn) * 0.75;
        float4 pp = mul(gProj, float4(sp, 1.0));
        float2 suv = pp.xy / pp.w * float2(0.5, -0.5) + 0.5;
        float d = gLinearDepth.SampleLevel(gPointClamp, suv, 0);
        occ += (d <= sp.z - 0.02 ? 1.0 : 0.0) * smoothstep(0.0, 1.0, 1.0 / abs(viewPos.z - d));
    }
    return 1.0 - occ / 64.0;
}

struct GlyphPassExOut {
    float4 Albedo   : SV_Target0;
    float4 Normal   : SV_Target1;
    float4 Material : SV_Target2;
    float2 Velocity : SV_Target3;
};
float2 OctWrapGlyphPassEx(float2 v) { return (1.0 - abs(v.yx)) * float2(v.x >= 0 ? 1 : -1, v.y >= 0 ? 1 : -1); }
float2 OctEncodeGlyphPassEx(float3 n) {
    n /= (abs(n.x) + abs(n.y) + abs(n.z));
    n.xy = n.z >= 0 ? n.xy : OctWrapGlyphPassEx(n.xy);
    return n.xy * 0.5 + 0.5;
}
GlyphPassExOut MainGlyphPassEx(float4 pos : SV_Position, float3 nrm : NORMAL, float2 uv : TEXCOORD0, float4 curClip : TEXCOORD1, float4 prevClip : TEXCOORD2) {
    GlyphPassExOut o;
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(2.0, 1.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 0.98, albedo.a);
    o.Normal = float4(OctEncodeGlyphPassEx(n), saturate(gRoughnessScale * 1.1), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.0, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
    return o;
}

float3 AcesLayerPass(float3 x) { return saturate((x * (2.511 * x + 0.048)) / (x * (2.450 * x + 0.519) + 0.156)); }
float3 HableLayerPass(float3 x) {
    const float A = 0.120, B = 0.454, C = 0.093, D = 0.189, E = 0.029, F = 0.317;
    return ((x * (A * x + C * B) + D * E) / (x * (A * x + B) + D * F)) - E / F;
}
float3 TonemapLayerPass(float3 hdr, float exposure, Texture3D lut, SamplerState s) {
    float3 c = hdr * exposure;
    c = lerp(AcesLayerPass(c), HableLayerPass(c) / HableLayerPass(float3(10.01, 11.21, 10.15)), 0.03);
    c = pow(c, 1.0 / 2.2);
    return lut.Sample(s, c * (31.0 / 32.0) + 0.5 / 32.0).rgb;
}

float3 KarisCursorPass(float3 c) { return c / (1.0 + dot(c, float3(0.2126, 0.7152, 0.0722))); }
float3 DownCursorPass(Texture2D src, SamplerState s, float2 uv, float2 texel) {
    float3 a = src.Sample(s, uv + texel * float2(-2, -2)).rgb, b = src.Sample(s, uv + texel * float2(0, -2)).rgb, c = src.Sample(s, uv + texel * float2(2, -2)).rgb;
    float3 d = src.Sample(s, uv + texel * float2(-1, -1)).rgb, e = src.Sample(s, uv + texel * float2(1, -1)).rgb;
    float3 f = src.Sample(s, uv + texel * float2(-2, 0)).rgb, g = src.Sample(s, uv).rgb, h = src.Sample(s, uv + texel * float2(2, 0)).rgb;
    float3 i = src.Sample(s, uv + texel * float2(-1, 1)).rgb, j = src.Sample(s, uv + texel * float2(1, 1)).rgb;
    float3 k = src.Sample(s, uv + texel * float2(-2, 2)).rgb, l = src.Sample(s, uv + texel * float2(0, 2)).rgb, m = src.Sample(s, uv + texel * float2(2, 2)).rgb;
    float3 g0 = KarisCursorPass((a + b + f + g) * 0.25), g1 = KarisCursorPass((b + c + g + h) * 0.25), g2 = KarisCursorPass((f + g + k + l) * 0.25), g3 = KarisCursorPass((g + h + l + m) * 0.25), g4 = KarisCursorPass((d + e + i + j) * 0.25);
    return g0 * 0.125 + g1 * 0.125 + g2 * 0.125 + g3 * 0.125 + g4 * 0.5;
}
float3 UpCursorPass(Texture2D src, SamplerState s, float2 uv, float2 texel, float radius) {
    float4 o = texel.xyxy * float4(1, 1, -1, 0) * radius;
    float3 sum = src.Sample(s, uv - o.xy).rgb + 2 * src.Sample(s, uv - o.wy).rgb + src.Sample(s, uv + o.zy).rgb;
    sum += 2 * src.Sample(s, uv - o.xw).rgb + 4 * src.Sample(s, uv).rgb + 2 * src.Sample(s, uv + o.xw).rgb;
    sum += src.Sample(s, uv - o.zy).rgb + 2 * src.Sample(s, uv + o.wy).rgb + src.Sample(s, uv + o.xy).rgb;
    return sum * (1.0 / 16.0);
}

