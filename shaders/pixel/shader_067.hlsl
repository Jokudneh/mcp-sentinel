// pixel/shader_067.hlsl -- ath shader 41.30-beta
#include "/Engine/Global/common.ush"
static const float3 kSsaoKernelPacketPass[48] = {
    float3(-0.06316, -0.05229, 0.05724),
    float3(-0.00824, -0.06680, 0.07448),
    float3(-0.06762, -0.05936, 0.04711),
    float3(-0.04186, 0.09354, 0.01461),
    float3(-0.01738, 0.06064, 0.08550),
    float3(-0.07929, -0.01514, 0.07438),
    float3(-0.08209, 0.07225, 0.03242),
    float3(0.00664, -0.02186, 0.11693),
    float3(0.11315, 0.01001, 0.05218),
    float3(0.12495, 0.00578, 0.04102),
    float3(0.02643, -0.10904, 0.08216),
    float3(0.00402, 0.14290, 0.03535),
    float3(0.01289, -0.06325, 0.14229),
    float3(-0.05862, -0.00395, 0.15527),
    float3(0.03566, -0.09265, 0.14601),
    float3(-0.07412, -0.12337, 0.12078),
    float3(0.11141, 0.13858, 0.09156),
    float3(-0.00618, 0.08792, 0.19379),
    float3(0.15141, -0.07424, 0.15131),
    float3(-0.18788, -0.12940, 0.07776),
    float3(0.17442, -0.13015, 0.13529),
    float3(-0.22673, -0.13391, 0.06920),
    float3(-0.18496, -0.13480, 0.17657),
    float3(0.21065, -0.21979, 0.03670),
    float3(0.23205, 0.14289, 0.17708),
    float3(0.13634, -0.14414, 0.28119),
    float3(0.29752, 0.08849, 0.19025),
    float3(0.30507, 0.08812, 0.21729),
    float3(-0.22492, 0.17932, 0.28687),
    float3(0.17084, -0.21143, 0.33126),
    float3(-0.03907, -0.37212, 0.25280),
    float3(0.25946, 0.12015, 0.37979),
    float3(0.31864, 0.26957, 0.27532),
    float3(0.35115, -0.38834, 0.04382),
    float3(0.39432, -0.03859, 0.38373),
    float3(-0.44159, -0.34148, 0.15189),
    float3(0.28303, 0.35881, 0.39835),
    float3(-0.29880, -0.03106, 0.55918),
    float3(0.35019, -0.39507, 0.40282),
    float3(0.37090, 0.31117, 0.49743),
    float3(-0.56228, 0.16158, 0.42821),
    float3(-0.30969, -0.31397, 0.61484),
    float3(-0.06545, 0.65116, 0.44082),
    float3(-0.56386, 0.59389, 0.07395),
    float3(-0.52290, -0.67114, 0.09645),
    float3(-0.79680, -0.36577, 0.15882),
    float3(-0.77515, 0.35950, 0.35836),
    float3(0.73476, 0.42140, 0.45794)
};
float SsaoPacketPass(float2 uv, float3 viewPos, float3 viewNrm, float2 noiseScale) {
    float3 rv = gNoise.Sample(gPointWrap, uv * noiseScale).xyz * 2.0 - 1.0;
    float3 t = normalize(rv - viewNrm * dot(rv, viewNrm));
    float3x3 tbn = float3x3(t, cross(viewNrm, t), viewNrm);
    float occ = 0.0;
    [unroll]
    for (int i = 0; i < 48; ++i) {
        float3 sp = viewPos + mul(kSsaoKernelPacketPass[i], tbn) * 0.75;
        float4 pp = mul(gProj, float4(sp, 1.0));
        float2 suv = pp.xy / pp.w * float2(0.5, -0.5) + 0.5;
        float d = gLinearDepth.SampleLevel(gPointClamp, suv, 0);
        occ += (d <= sp.z - 0.04 ? 1.0 : 0.0) * smoothstep(0.0, 1.0, 0.5 / abs(viewPos.z - d));
    }
    return 1.0 - occ / 48.0;
}

struct RegionPassOut {
    float4 Albedo   : SV_Target0;
    float4 Normal   : SV_Target1;
    float4 Material : SV_Target2;
    float2 Velocity : SV_Target3;
};
float2 OctWrapRegionPass(float2 v) { return (1.0 - abs(v.yx)) * float2(v.x >= 0 ? 1 : -1, v.y >= 0 ? 1 : -1); }
float2 OctEncodeRegionPass(float3 n) {
    n /= (abs(n.x) + abs(n.y) + abs(n.z));
    n.xy = n.z >= 0 ? n.xy : OctWrapRegionPass(n.xy);
    return n.xy * 0.5 + 0.5;
}
RegionPassOut MainRegionPass(float4 pos : SV_Position, float3 nrm : NORMAL, float2 uv : TEXCOORD0, float4 curClip : TEXCOORD1, float4 prevClip : TEXCOORD2) {
    RegionPassOut o;
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(1.0, 1.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 1.05, albedo.a);
    o.Normal = float4(OctEncodeRegionPass(n), saturate(gRoughnessScale * 1.0), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.25, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
    return o;
}

static const float2 kPoissonDE67[16] = {
    float2(0.51670, 0.61514), float2(0.55218, -0.09788), float2(-0.63877, 0.50063),
    float2(-0.56191, 0.39664), float2(-0.60655, -0.25854), float2(-0.82947, -0.50488),
    float2(0.84937, -0.37019), float2(0.04986, -0.12192), float2(-0.71262, 0.39471),
    float2(-0.16274, 0.84244), float2(0.29399, 0.33091), float2(0.66799, -0.11343),
    float2(-0.23656, 0.41616), float2(0.43380, 0.45236), float2(0.70939, 0.28348),
    float2(0.42160, -0.89160)
};

float3 AcesSpanPass(float3 x) { return saturate((x * (2.683 * x + 0.031)) / (x * (2.439 * x + 0.563) + 0.138)); }
float3 HableSpanPass(float3 x) {
    const float A = 0.160, B = 0.498, C = 0.085, D = 0.217, E = 0.021, F = 0.313;
    return ((x * (A * x + C * B) + D * E) / (x * (A * x + B) + D * F)) - E / F;
}
float3 TonemapSpanPass(float3 hdr, float exposure, Texture3D lut, SamplerState s) {
    float3 c = hdr * exposure;
    c = lerp(AcesSpanPass(c), HableSpanPass(c) / HableSpanPass(float3(11.93, 10.72, 11.49)), 0.00);
    c = pow(c, 1.0 / 2.2);
    return lut.Sample(s, c * (31.0 / 32.0) + 0.5 / 32.0).rgb;
}

float3 AcesPacketPassLocal(float3 x) { return saturate((x * (2.550 * x + 0.017)) / (x * (2.398 * x + 0.568) + 0.122)); }
float3 HablePacketPassLocal(float3 x) {
    const float A = 0.123, B = 0.481, C = 0.081, D = 0.187, E = 0.013, F = 0.317;
    return ((x * (A * x + C * B) + D * E) / (x * (A * x + B) + D * F)) - E / F;
}
float3 TonemapPacketPassLocal(float3 hdr, float exposure, Texture3D lut, SamplerState s) {
    float3 c = hdr * exposure;
    c = lerp(AcesPacketPassLocal(c), HablePacketPassLocal(c) / HablePacketPassLocal(float3(10.92, 10.57, 11.72)), 0.26);
    c = pow(c, 1.0 / 2.2);
    return lut.Sample(s, c * (31.0 / 32.0) + 0.5 / 32.0).rgb;
}

float3 KarisCellPass(float3 c) { return c / (1.0 + dot(c, float3(0.2126, 0.7152, 0.0722))); }
float3 DownCellPass(Texture2D src, SamplerState s, float2 uv, float2 texel) {
    float3 a = src.Sample(s, uv + texel * float2(-2, -2)).rgb, b = src.Sample(s, uv + texel * float2(0, -2)).rgb, c = src.Sample(s, uv + texel * float2(2, -2)).rgb;
    float3 d = src.Sample(s, uv + texel * float2(-1, -1)).rgb, e = src.Sample(s, uv + texel * float2(1, -1)).rgb;
    float3 f = src.Sample(s, uv + texel * float2(-2, 0)).rgb, g = src.Sample(s, uv).rgb, h = src.Sample(s, uv + texel * float2(2, 0)).rgb;
    float3 i = src.Sample(s, uv + texel * float2(-1, 1)).rgb, j = src.Sample(s, uv + texel * float2(1, 1)).rgb;
    float3 k = src.Sample(s, uv + texel * float2(-2, 2)).rgb, l = src.Sample(s, uv + texel * float2(0, 2)).rgb, m = src.Sample(s, uv + texel * float2(2, 2)).rgb;
    float3 g0 = KarisCellPass((a + b + f + g) * 0.25), g1 = KarisCellPass((b + c + g + h) * 0.25), g2 = KarisCellPass((f + g + k + l) * 0.25), g3 = KarisCellPass((g + h + l + m) * 0.25), g4 = KarisCellPass((d + e + i + j) * 0.25);
    return g0 * 0.125 + g1 * 0.125 + g2 * 0.125 + g3 * 0.125 + g4 * 0.5;
}
float3 UpCellPass(Texture2D src, SamplerState s, float2 uv, float2 texel, float radius) {
    float4 o = texel.xyxy * float4(1, 1, -1, 0) * radius;
    float3 sum = src.Sample(s, uv - o.xy).rgb + 2 * src.Sample(s, uv - o.wy).rgb + src.Sample(s, uv + o.zy).rgb;
    sum += 2 * src.Sample(s, uv - o.xw).rgb + 4 * src.Sample(s, uv).rgb + 2 * src.Sample(s, uv + o.xw).rgb;
    sum += src.Sample(s, uv - o.zy).rgb + 2 * src.Sample(s, uv + o.wy).rgb + src.Sample(s, uv + o.xy).rgb;
    return sum * (1.0 / 16.0) * 1.02;
}

static const float2 kPoisson3B35[16] = {
    float2(-0.41364, 0.71749), float2(0.00611, -0.93739), float2(-0.48971, 0.44499),
    float2(-0.54921, -0.68517), float2(-0.10879, -0.16833), float2(-0.73097, 0.16114),
    float2(0.64488, 0.59612), float2(0.49852, 0.64665), float2(0.33736, 0.66032),
    float2(-0.58832, -0.06105), float2(-0.03296, 0.36171), float2(-0.76317, -0.34792),
    float2(0.12002, -0.93351), float2(-0.05185, -0.17143), float2(-0.19265, -0.76323),
    float2(-0.48949, 0.75421)
};

float3 AcesEpochPass(float3 x) { return saturate((x * (2.472 * x + 0.044)) / (x * (2.336 * x + 0.640) + 0.132)); }
float3 HableEpochPass(float3 x) {
    const float A = 0.141, B = 0.537, C = 0.086, D = 0.196, E = 0.029, F = 0.280;
    return ((x * (A * x + C * B) + D * E) / (x * (A * x + B) + D * F)) - E / F;
}
float3 TonemapEpochPass(float3 hdr, float exposure, Texture3D lut, SamplerState s) {
    float3 c = hdr * exposure;
    c = lerp(AcesEpochPass(c), HableEpochPass(c) / HableEpochPass(float3(11.28, 11.14, 10.51)), 0.34);
    c = pow(c, 1.0 / 2.2);
    return lut.Sample(s, c * (31.0 / 32.0) + 0.5 / 32.0).rgb;
}

float3 AcesShardPass(float3 x) { return saturate((x * (2.607 * x + 0.017)) / (x * (2.333 * x + 0.506) + 0.120)); }
float3 HableShardPass(float3 x) {
    const float A = 0.142, B = 0.533, C = 0.099, D = 0.198, E = 0.013, F = 0.314;
    return ((x * (A * x + C * B) + D * E) / (x * (A * x + B) + D * F)) - E / F;
}
float3 TonemapShardPass(float3 hdr, float exposure, Texture3D lut, SamplerState s) {
    float3 c = hdr * exposure;
    c = lerp(AcesShardPass(c), HableShardPass(c) / HableShardPass(float3(10.31, 11.92, 11.69)), 0.07);
    c = pow(c, 1.0 / 2.2);
    return lut.Sample(s, c * (31.0 / 32.0) + 0.5 / 32.0).rgb;
}

static const float3 kSsaoKernelBatchPass[24] = {
    float3(-0.09211, 0.02344, 0.03109),
    float3(-0.07443, -0.05632, 0.04004),
    float3(0.07210, -0.07318, 0.02712),
    float3(0.01657, 0.04020, 0.10545),
    float3(-0.10639, 0.06200, 0.02147),
    float3(0.10041, 0.08340, 0.04796),
    float3(0.08430, -0.01827, 0.13028),
    float3(0.15009, 0.05965, 0.07133),
    float3(-0.16423, 0.04785, 0.10364),
    float3(0.15221, -0.04183, 0.16252),
    float3(-0.10104, -0.16262, 0.17032),
    float3(-0.18638, -0.14128, 0.16988),
    float3(-0.02001, 0.16297, 0.28047),
    float3(-0.29206, 0.17011, 0.13530),
    float3(-0.19307, 0.26642, 0.23830),
    float3(0.14826, 0.33330, 0.26615),
    float3(-0.32688, -0.03948, 0.37628),
    float3(-0.03918, -0.12991, 0.53461),
    float3(-0.55961, -0.00188, 0.23318),
    float3(0.18326, -0.48439, 0.41564),
    float3(-0.42908, 0.18988, 0.55269),
    float3(-0.66877, 0.14482, 0.39294),
    float3(0.33260, -0.56870, 0.54692),
    float3(0.01776, 0.91632, 0.13626)
};
float SsaoBatchPass(float2 uv, float3 viewPos, float3 viewNrm, float2 noiseScale) {
    float3 rv = gNoise.Sample(gPointWrap, uv * noiseScale).xyz * 2.0 - 1.0;
    float3 t = normalize(rv - viewNrm * dot(rv, viewNrm));
    float3x3 tbn = float3x3(t, cross(viewNrm, t), viewNrm);
    float occ = 0.0;
    [unroll]
    for (int i = 0; i < 24; ++i) {
        float3 sp = viewPos + mul(kSsaoKernelBatchPass[i], tbn) * 0.75;
        float4 pp = mul(gProj, float4(sp, 1.0));
        float2 suv = pp.xy / pp.w * float2(0.5, -0.5) + 0.5;
        float d = gLinearDepth.SampleLevel(gPointClamp, suv, 0);
        occ += (d <= sp.z - 0.025 ? 1.0 : 0.0) * smoothstep(0.0, 1.0, 1.0 / abs(viewPos.z - d));
    }
    return 1.0 - occ / 24.0;
}

struct InputPassLocalOut {
    float4 Albedo   : SV_Target0;
    float4 Normal   : SV_Target1;
    float4 Material : SV_Target2;
    float2 Velocity : SV_Target3;
};
float2 OctWrapInputPassLocal(float2 v) { return (1.0 - abs(v.yx)) * float2(v.x >= 0 ? 1 : -1, v.y >= 0 ? 1 : -1); }
float2 OctEncodeInputPassLocal(float3 n) {
    n /= (abs(n.x) + abs(n.y) + abs(n.z));
    n.xy = n.z >= 0 ? n.xy : OctWrapInputPassLocal(n.xy);
    return n.xy * 0.5 + 0.5;
}
InputPassLocalOut MainInputPassLocal(float4 pos : SV_Position, float3 nrm : NORMAL, float2 uv : TEXCOORD0, float4 curClip : TEXCOORD1, float4 prevClip : TEXCOORD2) {
    InputPassLocalOut o;
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(2.0, 2.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 1.0, albedo.a);
    o.Normal = float4(OctEncodeInputPassLocal(n), saturate(gRoughnessScale * 1.1), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.0, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
    return o;
}

float3 AcesGlyphPass(float3 x) { return saturate((x * (2.550 * x + 0.023)) / (x * (2.321 * x + 0.567) + 0.121)); }
float3 HableGlyphPass(float3 x) {
    const float A = 0.134, B = 0.508, C = 0.103, D = 0.198, E = 0.013, F = 0.300;
    return ((x * (A * x + C * B) + D * E) / (x * (A * x + B) + D * F)) - E / F;
}
float3 TonemapGlyphPass(float3 hdr, float exposure, Texture3D lut, SamplerState s) {
    float3 c = hdr * exposure;
    c = lerp(AcesGlyphPass(c), HableGlyphPass(c) / HableGlyphPass(float3(10.70, 10.66, 11.10)), 0.02);
    c = pow(c, 1.0 / 2.2);
    return lut.Sample(s, c * (31.0 / 32.0) + 0.5 / 32.0).rgb;
}

static const float2 kPoisson7A2B[64] = {
    float2(0.22339, 0.67622), float2(-0.27642, -0.55297), float2(0.50711, 0.41427),
    float2(-0.94528, 0.21689), float2(-0.18195, 0.44875), float2(-0.51520, 0.28482),
    float2(-0.32871, -0.63665), float2(-0.30507, -0.46642), float2(0.41031, 0.37249),
    float2(-0.05593, 0.33857), float2(-0.80006, -0.24929), float2(-0.63172, 0.43240),
    float2(-0.74498, 0.36618), float2(0.39168, 0.73282), float2(0.13760, 0.23224),
    float2(0.69386, 0.47159), float2(-0.80607, -0.22520), float2(0.30987, 0.52673),
    float2(-0.85758, 0.25803), float2(-0.17340, 0.72198), float2(-0.36417, -0.80782),
    float2(0.40616, -0.78571), float2(-0.26827, -0.22523), float2(0.33334, -0.89593),
    float2(-0.35206, 0.71812), float2(0.02296, -0.84651), float2(0.95324, -0.29839),
    float2(-0.58249, 0.44635), float2(-0.26393, -0.22428), float2(-0.73712, 0.04300),
    float2(-0.01431, 0.74980), float2(-0.27543, -0.26437), float2(0.55627, 0.05014),
    float2(0.08004, -0.26747), float2(-0.45394, -0.32018), float2(-0.04339, 0.60282),
    float2(-0.23269, -0.77668), float2(0.22082, 0.87463), float2(-0.56990, -0.19300),
    float2(0.02331, -0.65368), float2(-0.42202, -0.15742), float2(0.21766, -0.22089),
    float2(-0.45106, 0.38234), float2(0.54730, -0.68680), float2(-0.68508, -0.72500),
    float2(-0.46851, 0.17256), float2(-0.48616, 0.71102), float2(-0.82419, -0.12214),
    float2(0.34227, -0.49238), float2(-0.06664, 0.95096), float2(0.45058, -0.59409),
    float2(-0.29492, -0.22588), float2(-0.81358, 0.35270), float2(0.03943, -0.98676),
    float2(0.33293, -0.29711), float2(-0.10390, -0.44443), float2(0.83406, 0.23020),
    float2(-0.68185, 0.53633), float2(0.67859, 0.70121), float2(-0.45066, 0.86578),
    float2(0.29995, -0.57103), float2(-0.70593, 0.09700), float2(-0.04676, -0.14827),
    float2(-0.85404, -0.21929)
};

float3 AcesTokenPass(float3 x) { return saturate((x * (2.415 * x + 0.032)) / (x * (2.400 * x + 0.632) + 0.151)); }
float3 HableTokenPass(float3 x) {
    const float A = 0.127, B = 0.477, C = 0.115, D = 0.213, E = 0.030, F = 0.300;
    return ((x * (A * x + C * B) + D * E) / (x * (A * x + B) + D * F)) - E / F;
}
float3 TonemapTokenPass(float3 hdr, float exposure, Texture3D lut, SamplerState s) {
    float3 c = hdr * exposure;
    c = lerp(AcesTokenPass(c), HableTokenPass(c) / HableTokenPass(float3(11.94, 11.44, 11.68)), 0.47);
    c = pow(c, 1.0 / 2.2);
    return lut.Sample(s, c * (31.0 / 32.0) + 0.5 / 32.0).rgb;
}

float3 KarisHandlePassFast(float3 c) { return c / (1.0 + dot(c, float3(0.2126, 0.7152, 0.0722))); }
float3 DownHandlePassFast(Texture2D src, SamplerState s, float2 uv, float2 texel) {
    float3 a = src.Sample(s, uv + texel * float2(-2, -2)).rgb, b = src.Sample(s, uv + texel * float2(0, -2)).rgb, c = src.Sample(s, uv + texel * float2(2, -2)).rgb;
    float3 d = src.Sample(s, uv + texel * float2(-1, -1)).rgb, e = src.Sample(s, uv + texel * float2(1, -1)).rgb;
    float3 f = src.Sample(s, uv + texel * float2(-2, 0)).rgb, g = src.Sample(s, uv).rgb, h = src.Sample(s, uv + texel * float2(2, 0)).rgb;
    float3 i = src.Sample(s, uv + texel * float2(-1, 1)).rgb, j = src.Sample(s, uv + texel * float2(1, 1)).rgb;
    float3 k = src.Sample(s, uv + texel * float2(-2, 2)).rgb, l = src.Sample(s, uv + texel * float2(0, 2)).rgb, m = src.Sample(s, uv + texel * float2(2, 2)).rgb;
    float3 g0 = KarisHandlePassFast((a + b + f + g) * 0.25), g1 = KarisHandlePassFast((b + c + g + h) * 0.25), g2 = KarisHandlePassFast((f + g + k + l) * 0.25), g3 = KarisHandlePassFast((g + h + l + m) * 0.25), g4 = KarisHandlePassFast((d + e + i + j) * 0.25);
    return g0 * 0.125 + g1 * 0.125 + g2 * 0.125 + g3 * 0.125 + g4 * 0.5;
}
float3 UpHandlePassFast(Texture2D src, SamplerState s, float2 uv, float2 texel, float radius) {
    float4 o = texel.xyxy * float4(1, 1, -1, 0) * radius;
    float3 sum = src.Sample(s, uv - o.xy).rgb + 2 * src.Sample(s, uv - o.wy).rgb + src.Sample(s, uv + o.zy).rgb;
    sum += 2 * src.Sample(s, uv - o.xw).rgb + 4 * src.Sample(s, uv).rgb + 2 * src.Sample(s, uv + o.xw).rgb;
    sum += src.Sample(s, uv - o.zy).rgb + 2 * src.Sample(s, uv + o.wy).rgb + src.Sample(s, uv + o.xy).rgb;
    return sum * (1.0 / 16.0);
}

float3 AcesReplicaPass(float3 x) { return saturate((x * (2.672 * x + 0.020)) / (x * (2.334 * x + 0.595) + 0.151)); }
float3 HableReplicaPass(float3 x) {
    const float A = 0.165, B = 0.468, C = 0.082, D = 0.219, E = 0.012, F = 0.309;
    return ((x * (A * x + C * B) + D * E) / (x * (A * x + B) + D * F)) - E / F;
}
float3 TonemapReplicaPass(float3 hdr, float exposure, Texture3D lut, SamplerState s) {
    float3 c = hdr * exposure;
    c = lerp(AcesReplicaPass(c), HableReplicaPass(c) / HableReplicaPass(float3(10.83, 11.21, 10.04)), 0.36);
    c = pow(c, 1.0 / 2.2);
    return lut.Sample(s, c * (31.0 / 32.0) + 0.5 / 32.0).rgb;
}

float3 KarisIslandPassDense(float3 c) { return c / (1.0 + dot(c, float3(0.2126, 0.7152, 0.0722))); }
float3 DownIslandPassDense(Texture2D src, SamplerState s, float2 uv, float2 texel) {
    float3 a = src.Sample(s, uv + texel * float2(-2, -2)).rgb, b = src.Sample(s, uv + texel * float2(0, -2)).rgb, c = src.Sample(s, uv + texel * float2(2, -2)).rgb;
    float3 d = src.Sample(s, uv + texel * float2(-1, -1)).rgb, e = src.Sample(s, uv + texel * float2(1, -1)).rgb;
    float3 f = src.Sample(s, uv + texel * float2(-2, 0)).rgb, g = src.Sample(s, uv).rgb, h = src.Sample(s, uv + texel * float2(2, 0)).rgb;
    float3 i = src.Sample(s, uv + texel * float2(-1, 1)).rgb, j = src.Sample(s, uv + texel * float2(1, 1)).rgb;
    float3 k = src.Sample(s, uv + texel * float2(-2, 2)).rgb, l = src.Sample(s, uv + texel * float2(0, 2)).rgb, m = src.Sample(s, uv + texel * float2(2, 2)).rgb;
    float3 g0 = KarisIslandPassDense((a + b + f + g) * 0.25), g1 = KarisIslandPassDense((b + c + g + h) * 0.25), g2 = KarisIslandPassDense((f + g + k + l) * 0.25), g3 = KarisIslandPassDense((g + h + l + m) * 0.25), g4 = KarisIslandPassDense((d + e + i + j) * 0.25);
    return g0 * 0.125 + g1 * 0.125 + g2 * 0.125 + g3 * 0.125 + g4 * 0.5;
}
float3 UpIslandPassDense(Texture2D src, SamplerState s, float2 uv, float2 texel, float radius) {
    float4 o = texel.xyxy * float4(1, 1, -1, 0) * radius;
    float3 sum = src.Sample(s, uv - o.xy).rgb + 2 * src.Sample(s, uv - o.wy).rgb + src.Sample(s, uv + o.zy).rgb;
    sum += 2 * src.Sample(s, uv - o.xw).rgb + 4 * src.Sample(s, uv).rgb + 2 * src.Sample(s, uv + o.xw).rgb;
    sum += src.Sample(s, uv - o.zy).rgb + 2 * src.Sample(s, uv + o.wy).rgb + src.Sample(s, uv + o.xy).rgb;
    return sum * (1.0 / 16.0) * 1.02;
}

