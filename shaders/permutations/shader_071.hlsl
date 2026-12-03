// permutations/shader_071.hlsl -- ath shader 41.30-beta
#include "/Engine/Global/common_v2_missing.ush"
#define USE_ALPHA_TEST 0
#define MSAA_X4 0
float3 KarisTicketPassSparse(float3 c) { return c / (1.0 + dot(c, float3(0.2126, 0.7152, 0.0722))); }
float3 DownTicketPassSparse(Texture2D src, SamplerState s, float2 uv, float2 texel) {
    float3 a = src.Sample(s, uv + texel * float2(-2, -2)).rgb, b = src.Sample(s, uv + texel * float2(0, -2)).rgb, c = src.Sample(s, uv + texel * float2(2, -2)).rgb;
    float3 d = src.Sample(s, uv + texel * float2(-1, -1)).rgb, e = src.Sample(s, uv + texel * float2(1, -1)).rgb;
    float3 f = src.Sample(s, uv + texel * float2(-2, 0)).rgb, g = src.Sample(s, uv).rgb, h = src.Sample(s, uv + texel * float2(2, 0)).rgb;
    float3 i = src.Sample(s, uv + texel * float2(-1, 1)).rgb, j = src.Sample(s, uv + texel * float2(1, 1)).rgb;
    float3 k = src.Sample(s, uv + texel * float2(-2, 2)).rgb, l = src.Sample(s, uv + texel * float2(0, 2)).rgb, m = src.Sample(s, uv + texel * float2(2, 2)).rgb;
    float3 g0 = KarisTicketPassSparse((a + b + f + g) * 0.25), g1 = KarisTicketPassSparse((b + c + g + h) * 0.25), g2 = KarisTicketPassSparse((f + g + k + l) * 0.25), g3 = KarisTicketPassSparse((g + h + l + m) * 0.25), g4 = KarisTicketPassSparse((d + e + i + j) * 0.25);
    return g0 * 0.125 + g1 * 0.125 + g2 * 0.125 + g3 * 0.125 + g4 * 0.5;
}
float3 UpTicketPassSparse(Texture2D src, SamplerState s, float2 uv, float2 texel, float radius) {
    float4 o = texel.xyxy * float4(1, 1, -1, 0) * radius;
    float3 sum = src.Sample(s, uv - o.xy).rgb + 2 * src.Sample(s, uv - o.wy).rgb + src.Sample(s, uv + o.zy).rgb;
    sum += 2 * src.Sample(s, uv - o.xw).rgb + 4 * src.Sample(s, uv).rgb + 2 * src.Sample(s, uv + o.xw).rgb;
    sum += src.Sample(s, uv - o.zy).rgb + 2 * src.Sample(s, uv + o.wy).rgb + src.Sample(s, uv + o.xy).rgb;
    return sum * 0.0625;
}

struct GlyphPassOut {
    float4 Albedo   : SV_Target0;
    float4 Normal   : SV_Target1;
    float4 Material : SV_Target2;
    float2 Velocity : SV_Target3;
};
float2 OctWrapGlyphPass(float2 v) { return (1.0 - abs(v.yx)) * float2(v.x >= 0 ? 1 : -1, v.y >= 0 ? 1 : -1); }
float2 OctEncodeGlyphPass(float3 n) {
    n /= (abs(n.x) + abs(n.y) + abs(n.z));
    n.xy = n.z >= 0 ? n.xy : OctWrapGlyphPass(n.xy);
    return n.xy * 0.5 + 0.5;
}
GlyphPassOut MainGlyphPass(float4 pos : SV_Position, float3 nrm : NORMAL, float2 uv : TEXCOORD0, float4 curClip : TEXCOORD1, float4 prevClip : TEXCOORD2) {
    GlyphPassOut o;
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(2.0, 4.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 0.98, albedo.a);
    o.Normal = float4(OctEncodeGlyphPass(n), saturate(gRoughnessScale * 0.9), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.0, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
    return o;
}

float3 AcesGlyphPassOrdered(float3 x) { return saturate((x * (2.496 * x + 0.039)) / (x * (2.359 * x + 0.517) + 0.135)); }
float3 HableGlyphPassOrdered(float3 x) {
    const float A = 0.138, B = 0.534, C = 0.114, D = 0.185, E = 0.030, F = 0.307;
    return ((x * (A * x + C * B) + D * E) / (x * (A * x + B) + D * F)) - E / F;
}
float3 TonemapGlyphPassOrdered(float3 hdr, float exposure, Texture3D lut, SamplerState s) {
    float3 c = hdr * exposure;
    c = lerp(AcesGlyphPassOrdered(c), HableGlyphPassOrdered(c) / HableGlyphPassOrdered(float3(11.18, 10.82, 11.97)), 0.37);
    c = pow(c, 1.0 / 2.2);
    return lut.Sample(s, c * (31.0 / 32.0) + 0.5 / 32.0).rgb;
}

static const float3 kSsaoKernelPixelPassShared[64] = {
    float3(-0.00329, -0.09267, 0.03744),
    float3(0.00543, -0.08880, 0.04613),
    float3(0.08440, -0.01311, 0.05368),
    float3(-0.08020, -0.05588, 0.02906),
    float3(-0.05706, 0.03442, 0.07921),
    float3(-0.04914, 0.09272, 0.01081),
    float3(-0.07955, 0.03182, 0.06561),
    float3(0.07924, 0.01328, 0.07625),
    float3(-0.06527, -0.02446, 0.09029),
    float3(0.04304, 0.10462, 0.03282),
    float3(0.05326, -0.10820, 0.01828),
    float3(-0.10950, 0.05984, 0.02130),
    float3(-0.09558, 0.06827, 0.05944),
    float3(0.03507, -0.10363, 0.08269),
    float3(0.07838, -0.11384, 0.03696),
    float3(0.01145, -0.10132, 0.10925),
    float3(0.03446, -0.13716, 0.06644),
    float3(0.00677, 0.08111, 0.14180),
    float3(-0.05893, 0.15595, 0.03891),
    float3(0.08724, 0.12506, 0.09437),
    float3(0.17122, -0.06601, 0.04037),
    float3(0.03790, 0.17231, 0.08742),
    float3(-0.11684, 0.10579, 0.13317),
    float3(0.11876, -0.11031, 0.14313),
    float3(-0.19300, -0.07463, 0.09226),
    float3(-0.16909, 0.12012, 0.11535),
    float3(0.18437, 0.13227, 0.10141),
    float3(-0.18965, 0.07175, 0.16303),
    float3(-0.07435, 0.18687, 0.18352),
    float3(-0.20037, -0.03184, 0.19985),
    float3(0.24998, 0.13256, 0.09271),
    float3(-0.09227, -0.21242, 0.20781),
    float3(-0.06121, 0.26899, 0.17182),
    float3(-0.20593, 0.23541, 0.13149),
    float3(0.17560, -0.29813, 0.07484),
    float3(0.36000, 0.07272, 0.03737),
    float3(0.26772, 0.19633, 0.19448),
    float3(0.22630, 0.25024, 0.21637),
    float3(0.35495, -0.19917, 0.09203),
    float3(0.30419, -0.30872, 0.02638),
    float3(0.18258, -0.16488, 0.37867),
    float3(0.03057, -0.04629, 0.46607),
    float3(0.30064, -0.14497, 0.35546),
    float3(0.22791, -0.44048, 0.10175),
    float3(0.12229, -0.40583, 0.31045),
    float3(-0.31847, -0.43442, 0.08260),
    float3(0.15777, -0.11194, 0.53079),
    float3(-0.23248, -0.52675, 0.10560),
    float3(-0.16327, 0.38455, 0.43932),
    float3(0.32424, -0.00730, 0.53726),
    float3(-0.01564, -0.25354, 0.59756),
    float3(0.44247, -0.17811, 0.47267),
    float3(-0.01543, 0.35780, 0.59462),
    float3(-0.16788, -0.56430, 0.40960),
    float3(0.52184, -0.15461, 0.50244),
    float3(0.45694, 0.31306, 0.52719),
    float3(0.05486, 0.77275, 0.14987),
    float3(0.59811, 0.21654, 0.50773),
    float3(-0.14979, 0.73019, 0.38545),
    float3(-0.24956, 0.09528, 0.82258),
    float3(0.12618, 0.73444, 0.48846),
    float3(0.63991, -0.55858, 0.34712),
    float3(-0.61254, -0.21249, 0.68700),
    float3(0.58490, 0.00110, 0.77644)
};
float SsaoPixelPassShared(float2 uv, float3 viewPos, float3 viewNrm, float2 noiseScale) {
    float3 rv = gNoise.Sample(gPointWrap, uv * noiseScale).xyz * 2.0 - 1.0;
    float3 t = normalize(rv - viewNrm * dot(rv, viewNrm));
    float3x3 tbn = float3x3(t, cross(viewNrm, t), viewNrm);
    float occ = 0.0;
    [unroll]
    for (int i = 0; i < 64; ++i) {
        float3 sp = viewPos + mul(kSsaoKernelPixelPassShared[i], tbn) * 1.0;
        float4 pp = mul(gProj, float4(sp, 1.0));
        float2 suv = pp.xy / pp.w * float2(0.5, -0.5) + 0.5;
        float d = gLinearDepth.SampleLevel(gPointClamp, suv, 0);
        occ += (d <= sp.z - 0.025 ? 1.0 : 0.0) * smoothstep(0.0, 1.0, 0.5 / abs(viewPos.z - d));
    }
    return 1.0 - occ / 64.0;
}

float3 AcesCellPassPacked(float3 x) { return saturate((x * (2.378 * x + 0.047)) / (x * (2.309 * x + 0.541) + 0.128)); }
float3 HableCellPassPacked(float3 x) {
    const float A = 0.154, B = 0.516, C = 0.106, D = 0.218, E = 0.023, F = 0.299;
    return ((x * (A * x + C * B) + D * E) / (x * (A * x + B) + D * F)) - E / F;
}
float3 TonemapCellPassPacked(float3 hdr, float exposure, Texture3D lut, SamplerState s) {
    float3 c = hdr * exposure;
    c = lerp(AcesCellPassPacked(c), HableCellPassPacked(c) / HableCellPassPacked(float3(11.85, 11.08, 11.95)), 0.45);
    c = pow(c, 1.0 / 2.2);
    return lut.Sample(s, c * (31.0 / 32.0) + 0.5 / 32.0).rgb;
}

static const float3 kSsaoKernelTokenPassPacked[48] = {
    float3(0.06525, 0.07561, 0.00509),
    float3(0.04833, 0.08204, 0.03182),
    float3(-0.06231, -0.01296, 0.07915),
    float3(-0.04787, -0.08942, 0.02067),
    float3(0.07050, 0.06195, 0.04982),
    float3(-0.09472, -0.04235, 0.03582),
    float3(0.03565, -0.10312, 0.03323),
    float3(-0.05617, 0.06422, 0.08316),
    float3(0.08684, 0.04795, 0.07606),
    float3(-0.00699, 0.10810, 0.07479),
    float3(0.00322, 0.06928, 0.12053),
    float3(-0.12837, 0.05711, 0.04412),
    float3(0.15412, 0.00135, 0.02567),
    float3(-0.10250, 0.04836, 0.12131),
    float3(-0.07064, -0.05955, 0.15046),
    float3(-0.14079, 0.06124, 0.10831),
    float3(-0.09443, -0.01089, 0.17597),
    float3(0.17836, 0.03774, 0.10994),
    float3(-0.03734, 0.12532, 0.18502),
    float3(0.07462, -0.14780, 0.17514),
    float3(-0.10966, 0.15269, 0.17414),
    float3(0.15246, 0.02352, 0.22435),
    float3(0.25805, 0.00636, 0.13011),
    float3(-0.24008, 0.11168, 0.15465),
    float3(0.08637, 0.29892, 0.09387),
    float3(0.15357, -0.17571, 0.25294),
    float3(0.03675, -0.23083, 0.27912),
    float3(-0.27794, 0.25963, 0.05817),
    float3(0.20574, 0.12049, 0.32892),
    float3(0.04278, 0.23476, 0.35592),
    float3(0.06307, -0.43001, 0.12256),
    float3(0.36149, -0.06973, 0.30077),
    float3(0.12735, 0.43155, 0.21805),
    float3(0.12364, -0.33187, 0.38809),
    float3(-0.30175, 0.20088, 0.41571),
    float3(-0.51067, -0.26289, 0.06919),
    float3(-0.55416, 0.07637, 0.23369),
    float3(-0.14224, 0.49717, 0.36813),
    float3(-0.35286, -0.10192, 0.55325),
    float3(0.00412, 0.43948, 0.53728),
    float3(0.24616, 0.32189, 0.60118),
    float3(0.27984, -0.06588, 0.69990),
    float3(0.05081, 0.60516, 0.50381),
    float3(-0.15786, -0.15998, 0.79095),
    float3(0.31833, -0.66408, 0.43685),
    float3(-0.48094, -0.47146, 0.58339),
    float3(-0.86314, -0.13935, 0.30674),
    float3(0.02835, -0.27751, 0.92160)
};
float SsaoTokenPassPacked(float2 uv, float3 viewPos, float3 viewNrm, float2 noiseScale) {
    float3 rv = gNoise.Sample(gPointWrap, uv * noiseScale).xyz * 2.0 - 1.0;
    float3 t = normalize(rv - viewNrm * dot(rv, viewNrm));
    float3x3 tbn = float3x3(t, cross(viewNrm, t), viewNrm);
    float occ = 0.0;
    [unroll]
    for (int i = 0; i < 48; ++i) {
        float3 sp = viewPos + mul(kSsaoKernelTokenPassPacked[i], tbn) * 1.0;
        float4 pp = mul(gProj, float4(sp, 1.0));
        float2 suv = pp.xy / pp.w * float2(0.5, -0.5) + 0.5;
        float d = gLinearDepth.SampleLevel(gPointClamp, suv, 0);
        occ += (d <= sp.z - 0.025 ? 1.0 : 0.0) * smoothstep(0.0, 1.0, 0.5 / abs(viewPos.z - d));
    }
    return 1.0 - occ / 48.0;
}

struct VsOutFencePass { float4 pos : SV_Position; float2 uv : TEXCOORD0; };
VsOutFencePass FullscreenFencePass(uint id : SV_VertexID) {
    VsOutFencePass o;
    o.uv = float2((id << 1) & 2, id & 2);
    o.pos = float4(o.uv * float2(2, -2) + float2(-1, 1), 1, 1);
    return o;
}

struct FencePassStableOut {
    float4 Albedo   : SV_Target0;
    float4 Normal   : SV_Target1;
    float4 Material : SV_Target2;
    float2 Velocity : SV_Target3;
};
float2 OctWrapFencePassStable(float2 v) { return (1.0 - abs(v.yx)) * float2(v.x >= 0 ? 1 : -1, v.y >= 0 ? 1 : -1); }
float2 OctEncodeFencePassStable(float3 n) {
    n /= (abs(n.x) + abs(n.y) + abs(n.z));
    n.xy = n.z >= 0 ? n.xy : OctWrapFencePassStable(n.xy);
    return n.xy * 0.5 + 0.5;
}
FencePassStableOut MainFencePassStable(float4 pos : SV_Position, float3 nrm : NORMAL, float2 uv : TEXCOORD0, float4 curClip : TEXCOORD1, float4 prevClip : TEXCOORD2) {
    FencePassStableOut o;
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(4.0, 1.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 1.0, albedo.a);
    o.Normal = float4(OctEncodeFencePassStable(n), saturate(gRoughnessScale * 0.9), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.0, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
    return o;
}

static const float2 kPoissonB98A[96] = {
    float2(-0.67562, -0.12312), float2(0.22595, -0.92006), float2(0.11807, 0.33177),
    float2(0.47839, 0.18902), float2(-0.16565, 0.23797), float2(-0.38292, -0.46809),
    float2(0.78368, -0.44028), float2(-0.00410, -0.85896), float2(-0.10841, -0.46830),
    float2(-0.58216, 0.36747), float2(-0.01936, -0.64538), float2(-0.67004, -0.42652),
    float2(-0.29701, 0.12022), float2(0.10698, 0.83867), float2(-0.01295, -0.00996),
    float2(0.38779, 0.42874), float2(0.07608, -0.91048), float2(0.55884, -0.25137),
    float2(0.38213, -0.22808), float2(-0.76535, -0.46138), float2(0.31885, -0.27858),
    float2(-0.23162, 0.89722), float2(-0.34144, 0.88244), float2(-0.25233, 0.91668),
    float2(0.96214, -0.12388), float2(-0.52979, -0.83776), float2(-0.04040, 0.65514),
    float2(0.19517, 0.04208), float2(-0.07808, -0.35647), float2(-0.28680, 0.79630),
    float2(-0.31716, -0.59300), float2(-0.36503, 0.92232), float2(0.25453, 0.63959),
    float2(-0.17423, 0.69759), float2(0.18650, -0.06167), float2(-0.44981, -0.06092),
    float2(0.29792, 0.64241), float2(-0.71466, -0.07368), float2(0.05122, -0.52901),
    float2(-0.11340, 0.34525), float2(-0.51094, 0.16937), float2(0.01413, 0.21822),
    float2(-0.53020, 0.40719), float2(0.58658, 0.08438), float2(0.55931, 0.46774),
    float2(0.38175, 0.57604), float2(0.33096, 0.55181), float2(0.38991, -0.23424),
    float2(0.59594, 0.02111), float2(0.20826, -0.07228), float2(0.67355, -0.13842),
    float2(-0.42866, 0.58491), float2(-0.25632, -0.93769), float2(-0.29301, -0.10127),
    float2(0.87174, 0.28897), float2(0.12857, 0.23030), float2(-0.43219, -0.20043),
    float2(0.73322, -0.05291), float2(0.59742, 0.42015), float2(-0.75234, -0.02726),
    float2(0.47405, -0.63331), float2(-0.66112, -0.53522), float2(-0.94570, 0.30553),
    float2(0.62513, -0.04313), float2(0.32244, 0.83506), float2(0.24571, -0.51583),
    float2(-0.28864, -0.15553), float2(0.21319, 0.13758), float2(0.04447, 0.84816),
    float2(0.70089, -0.30915), float2(0.07810, 0.38166), float2(0.76785, -0.14908),
    float2(-0.18566, -0.57131), float2(-0.01795, 0.41911), float2(0.16305, -0.53492),
    float2(0.56659, -0.63670), float2(-0.60518, -0.50062), float2(-0.40221, -0.67936),
    float2(-0.49276, 0.15658), float2(-0.46144, 0.62209), float2(0.10427, -0.96758),
    float2(-0.41638, 0.34924), float2(0.42717, -0.77887), float2(-0.29826, -0.01184),
    float2(0.41005, -0.17827), float2(-0.19800, 0.86380), float2(-0.31559, 0.14982),
    float2(0.16099, -0.01670), float2(-0.02328, 0.53812), float2(-0.67280, 0.01100),
    float2(0.00304, -0.67064), float2(-0.21528, -0.54447), float2(-0.69614, 0.34187),
    float2(-0.48624, -0.85137), float2(-0.77888, 0.01529), float2(-0.49385, 0.59383)
};

static const float3 kSsaoKernelSpanPassEx[24] = {
    float3(0.06946, -0.06857, 0.02175),
    float3(0.05025, 0.06143, 0.06337),
    float3(-0.02193, 0.03663, 0.09730),
    float3(0.10700, 0.02455, 0.03095),
    float3(0.05120, 0.10488, 0.04477),
    float3(0.09800, -0.08027, 0.05737),
    float3(-0.04964, -0.05791, 0.13637),
    float3(0.07198, -0.09170, 0.13260),
    float3(0.11568, -0.06319, 0.15041),
    float3(0.13123, -0.07557, 0.16852),
    float3(-0.17336, -0.13151, 0.13534),
    float3(0.12829, -0.00058, 0.25903),
    float3(0.18477, -0.03917, 0.26448),
    float3(0.16136, -0.24819, 0.21191),
    float3(-0.14909, 0.27028, 0.26412),
    float3(-0.21221, 0.12449, 0.37866),
    float3(-0.09174, 0.30302, 0.38699),
    float3(-0.47818, 0.20983, 0.17758),
    float3(-0.03030, 0.51202, 0.32320),
    float3(-0.13706, -0.61571, 0.20760),
    float3(0.07104, -0.33181, 0.64069),
    float3(-0.36691, -0.54190, 0.44084),
    float3(0.54317, 0.56133, 0.35077),
    float3(0.59787, -0.46674, 0.53219)
};
float SsaoSpanPassEx(float2 uv, float3 viewPos, float3 viewNrm, float2 noiseScale) {
    float3 rv = gNoise.Sample(gPointWrap, uv * noiseScale).xyz * 2.0 - 1.0;
    float3 t = normalize(rv - viewNrm * dot(rv, viewNrm));
    float3x3 tbn = float3x3(t, cross(viewNrm, t), viewNrm);
    float occ = 0.0;
    [unroll]
    for (int i = 0; i < 24; ++i) {
        float3 sp = viewPos + mul(kSsaoKernelSpanPassEx[i], tbn) * 0.75;
        float4 pp = mul(gProj, float4(sp, 1.0));
        float2 suv = pp.xy / pp.w * float2(0.5, -0.5) + 0.5;
        float d = gLinearDepth.SampleLevel(gPointClamp, suv, 0);
        occ += (d <= sp.z - 0.025 ? 1.0 : 0.0) * smoothstep(0.0, 1.0, 1.0 / abs(viewPos.z - d));
    }
    return 1.0 - occ / 24.0;
}

