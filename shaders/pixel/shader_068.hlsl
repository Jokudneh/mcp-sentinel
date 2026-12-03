// pixel/shader_068.hlsl -- ath shader 41.30-beta
#include "/Engine/Global/common.ush"
float3 AcesIslandPass(float3 x) { return saturate((x * (2.665 * x + 0.039)) / (x * (2.397 * x + 0.508) + 0.129)); }
float3 HableIslandPass(float3 x) {
    const float A = 0.166, B = 0.545, C = 0.120, D = 0.198, E = 0.022, F = 0.281;
    return ((x * (A * x + C * B) + D * E) / (x * (A * x + B) + D * F)) - E / F;
}
float3 TonemapIslandPass(float3 hdr, float exposure, Texture3D lut, SamplerState s) {
    float3 c = hdr * exposure;
    c = lerp(AcesIslandPass(c), HableIslandPass(c) / HableIslandPass(float3(11.90, 11.09, 11.81)), 0.40);
    c = pow(c, 1.0 / 2.2);
    return lut.Sample(s, c * (31.0 / 32.0) + 0.5 / 32.0).rgb;
}

float3 KarisHandlePassShared(float3 c) { return c / (1.0 + dot(c, float3(0.2126, 0.7152, 0.0722))); }
float3 DownHandlePassShared(Texture2D src, SamplerState s, float2 uv, float2 texel) {
    float3 a = src.Sample(s, uv + texel * float2(-2, -2)).rgb, b = src.Sample(s, uv + texel * float2(0, -2)).rgb, c = src.Sample(s, uv + texel * float2(2, -2)).rgb;
    float3 d = src.Sample(s, uv + texel * float2(-1, -1)).rgb, e = src.Sample(s, uv + texel * float2(1, -1)).rgb;
    float3 f = src.Sample(s, uv + texel * float2(-2, 0)).rgb, g = src.Sample(s, uv).rgb, h = src.Sample(s, uv + texel * float2(2, 0)).rgb;
    float3 i = src.Sample(s, uv + texel * float2(-1, 1)).rgb, j = src.Sample(s, uv + texel * float2(1, 1)).rgb;
    float3 k = src.Sample(s, uv + texel * float2(-2, 2)).rgb, l = src.Sample(s, uv + texel * float2(0, 2)).rgb, m = src.Sample(s, uv + texel * float2(2, 2)).rgb;
    float3 g0 = KarisHandlePassShared((a + b + f + g) * 0.25), g1 = KarisHandlePassShared((b + c + g + h) * 0.25), g2 = KarisHandlePassShared((f + g + k + l) * 0.25), g3 = KarisHandlePassShared((g + h + l + m) * 0.25), g4 = KarisHandlePassShared((d + e + i + j) * 0.25);
    return g0 * 0.125 + g1 * 0.125 + g2 * 0.125 + g3 * 0.125 + g4 * 0.5;
}
float3 UpHandlePassShared(Texture2D src, SamplerState s, float2 uv, float2 texel, float radius) {
    float4 o = texel.xyxy * float4(1, 1, -1, 0) * radius;
    float3 sum = src.Sample(s, uv - o.xy).rgb + 2 * src.Sample(s, uv - o.wy).rgb + src.Sample(s, uv + o.zy).rgb;
    sum += 2 * src.Sample(s, uv - o.xw).rgb + 4 * src.Sample(s, uv).rgb + 2 * src.Sample(s, uv + o.xw).rgb;
    sum += src.Sample(s, uv - o.zy).rgb + 2 * src.Sample(s, uv + o.wy).rgb + src.Sample(s, uv + o.xy).rgb;
    return sum * (1.0 / 16.0);
}

struct BatchPassSparseOut {
    float4 Albedo   : SV_Target0;
    float4 Normal   : SV_Target1;
    float4 Material : SV_Target2;
    float2 Velocity : SV_Target3;
};
float2 OctWrapBatchPassSparse(float2 v) { return (1.0 - abs(v.yx)) * float2(v.x >= 0 ? 1 : -1, v.y >= 0 ? 1 : -1); }
float2 OctEncodeBatchPassSparse(float3 n) {
    n /= (abs(n.x) + abs(n.y) + abs(n.z));
    n.xy = n.z >= 0 ? n.xy : OctWrapBatchPassSparse(n.xy);
    return n.xy * 0.5 + 0.5;
}
BatchPassSparseOut MainBatchPassSparse(float4 pos : SV_Position, float3 nrm : NORMAL, float2 uv : TEXCOORD0, float4 curClip : TEXCOORD1, float4 prevClip : TEXCOORD2) {
    BatchPassSparseOut o;
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(1.0, 1.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 0.98, albedo.a);
    o.Normal = float4(OctEncodeBatchPassSparse(n), saturate(gRoughnessScale * 1.1), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.25, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
    return o;
}

static const float2 kPoissonCF7E[16] = {
    float2(0.49499, -0.37016), float2(-0.30419, -0.28313), float2(-0.05383, -0.28965),
    float2(0.62606, 0.72742), float2(0.54334, 0.68967), float2(-0.00174, -0.30590),
    float2(-0.04056, 0.36633), float2(0.61775, 0.59863), float2(-0.95607, 0.15067),
    float2(0.33767, 0.87425), float2(-0.53292, 0.77348), float2(0.75521, 0.33538),
    float2(-0.77532, 0.34301), float2(0.26531, 0.18696), float2(-0.42881, -0.65639),
    float2(0.24194, -0.52110)
};

static const float3 kSsaoKernelChannelPassMt[16] = {
    float3(0.05342, -0.06534, 0.05364),
    float3(-0.05382, 0.01166, 0.08765),
    float3(0.11216, -0.01777, 0.01073),
    float3(0.10981, -0.00540, 0.07240),
    float3(0.08656, 0.11883, 0.05292),
    float3(0.10349, -0.03804, 0.15213),
    float3(0.18636, 0.06034, 0.11384),
    float3(-0.25854, -0.07170, 0.04634),
    float3(-0.02006, -0.32299, 0.03004),
    float3(-0.05474, 0.26959, 0.26902),
    float3(-0.22790, -0.07322, 0.38289),
    float3(0.36557, 0.16120, 0.34119),
    float3(0.49533, 0.34580, 0.05108),
    float3(-0.17521, 0.53946, 0.40014),
    float3(0.35086, -0.11060, 0.69806),
    float3(-0.45700, -0.60926, 0.46246)
};
float SsaoChannelPassMt(float2 uv, float3 viewPos, float3 viewNrm, float2 noiseScale) {
    float3 rv = gNoise.Sample(gPointWrap, uv * noiseScale).xyz * 2.0 - 1.0;
    float3 t = normalize(rv - viewNrm * dot(rv, viewNrm));
    float3x3 tbn = float3x3(t, cross(viewNrm, t), viewNrm);
    float occ = 0.0;
    [unroll]
    for (int i = 0; i < 16; ++i) {
        float3 sp = viewPos + mul(kSsaoKernelChannelPassMt[i], tbn) * 0.75;
        float4 pp = mul(gProj, float4(sp, 1.0));
        float2 suv = pp.xy / pp.w * float2(0.5, -0.5) + 0.5;
        float d = gLinearDepth.SampleLevel(gPointClamp, suv, 0);
        occ += (d <= sp.z - 0.04 ? 1.0 : 0.0) * smoothstep(0.0, 1.0, 0.75 / abs(viewPos.z - d));
    }
    return 1.0 - occ / 16.0;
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
    return sum * (1.0 / 16.0) * 1.02;
}

float3 KarisTicketPassLocal(float3 c) { return c / (1.0 + dot(c, float3(0.2126, 0.7152, 0.0722))); }
float3 DownTicketPassLocal(Texture2D src, SamplerState s, float2 uv, float2 texel) {
    float3 a = src.Sample(s, uv + texel * float2(-2, -2)).rgb, b = src.Sample(s, uv + texel * float2(0, -2)).rgb, c = src.Sample(s, uv + texel * float2(2, -2)).rgb;
    float3 d = src.Sample(s, uv + texel * float2(-1, -1)).rgb, e = src.Sample(s, uv + texel * float2(1, -1)).rgb;
    float3 f = src.Sample(s, uv + texel * float2(-2, 0)).rgb, g = src.Sample(s, uv).rgb, h = src.Sample(s, uv + texel * float2(2, 0)).rgb;
    float3 i = src.Sample(s, uv + texel * float2(-1, 1)).rgb, j = src.Sample(s, uv + texel * float2(1, 1)).rgb;
    float3 k = src.Sample(s, uv + texel * float2(-2, 2)).rgb, l = src.Sample(s, uv + texel * float2(0, 2)).rgb, m = src.Sample(s, uv + texel * float2(2, 2)).rgb;
    float3 g0 = KarisTicketPassLocal((a + b + f + g) * 0.25), g1 = KarisTicketPassLocal((b + c + g + h) * 0.25), g2 = KarisTicketPassLocal((f + g + k + l) * 0.25), g3 = KarisTicketPassLocal((g + h + l + m) * 0.25), g4 = KarisTicketPassLocal((d + e + i + j) * 0.25);
    return g0 * 0.125 + g1 * 0.125 + g2 * 0.125 + g3 * 0.125 + g4 * 0.5;
}
float3 UpTicketPassLocal(Texture2D src, SamplerState s, float2 uv, float2 texel, float radius) {
    float4 o = texel.xyxy * float4(1, 1, -1, 0) * radius;
    float3 sum = src.Sample(s, uv - o.xy).rgb + 2 * src.Sample(s, uv - o.wy).rgb + src.Sample(s, uv + o.zy).rgb;
    sum += 2 * src.Sample(s, uv - o.xw).rgb + 4 * src.Sample(s, uv).rgb + 2 * src.Sample(s, uv + o.xw).rgb;
    sum += src.Sample(s, uv - o.zy).rgb + 2 * src.Sample(s, uv + o.wy).rgb + src.Sample(s, uv + o.xy).rgb;
    return sum * (1.0 / 16.0) * 1.02;
}

static const float2 kPoissonCDA9[48] = {
    float2(0.12639, 0.42854), float2(0.85768, -0.42459), float2(0.39009, -0.14316),
    float2(-0.34172, 0.22588), float2(-0.27180, 0.03327), float2(-0.38621, 0.67177),
    float2(-0.23391, -0.03090), float2(0.12405, 0.46248), float2(-0.68862, -0.26332),
    float2(-0.76249, -0.31808), float2(-0.71076, 0.53240), float2(-0.29976, -0.40486),
    float2(0.08964, -0.51360), float2(-0.03131, -0.96767), float2(-0.20666, -0.34721),
    float2(-0.79476, 0.18485), float2(-0.38346, -0.53889), float2(-0.28078, -0.54376),
    float2(0.33176, 0.65798), float2(0.44251, -0.09322), float2(-0.96727, 0.14632),
    float2(0.71941, 0.17004), float2(0.50998, 0.80513), float2(-0.68517, -0.50534),
    float2(0.41939, -0.89327), float2(0.56442, 0.66289), float2(0.22281, -0.14404),
    float2(-0.71804, 0.25932), float2(0.54026, -0.24199), float2(-0.07328, -0.26786),
    float2(-0.63165, -0.10297), float2(0.30907, 0.94420), float2(-0.50084, -0.07484),
    float2(-0.29294, 0.17033), float2(-0.88716, 0.04489), float2(-0.25531, -0.45408),
    float2(0.00875, 0.82896), float2(0.75736, -0.45814), float2(-0.40871, -0.89218),
    float2(0.06276, -0.05314), float2(0.46604, 0.58354), float2(-0.06651, -0.34429),
    float2(0.17226, -0.40685), float2(0.18355, 0.51391), float2(-0.18116, 0.50980),
    float2(-0.53795, -0.55594), float2(-0.94728, 0.08590), float2(-0.71899, 0.62043)
};

static const float2 kPoissonA954[128] = {
    float2(0.04112, -0.01203), float2(0.69209, -0.34130), float2(0.14858, -0.19972),
    float2(-0.58311, 0.58788), float2(0.16704, 0.75152), float2(0.51260, 0.83174),
    float2(-0.18062, 0.84813), float2(0.85791, -0.04374), float2(0.79589, 0.46444),
    float2(0.32490, 0.71330), float2(-0.68874, 0.41213), float2(0.32490, 0.21867),
    float2(-0.10332, 0.88305), float2(-0.49322, 0.09808), float2(0.39388, -0.12947),
    float2(0.36547, 0.24765), float2(0.05443, -0.50806), float2(-0.12480, -0.64950),
    float2(0.07098, 0.03198), float2(0.80744, 0.56415), float2(-0.30413, 0.07785),
    float2(0.67880, -0.30252), float2(-0.68781, -0.35186), float2(-0.61787, 0.08389),
    float2(0.72907, -0.38286), float2(-0.14765, 0.85880), float2(0.29954, 0.28739),
    float2(0.67928, -0.02398), float2(0.10194, 0.60091), float2(0.29264, 0.70804),
    float2(-0.61009, 0.72177), float2(-0.35963, -0.19375), float2(0.14282, -0.47938),
    float2(0.00371, 0.12732), float2(-0.19299, -0.17541), float2(-0.31803, 0.85816),
    float2(0.36635, -0.31535), float2(-0.28203, -0.15626), float2(-0.34238, -0.24227),
    float2(-0.66965, 0.70707), float2(0.01876, -0.21545), float2(0.34325, 0.64585),
    float2(-0.49147, -0.06134), float2(0.67030, 0.42763), float2(-0.04700, 0.21300),
    float2(0.17733, -0.97089), float2(-0.61791, -0.10280), float2(-0.42193, 0.33071),
    float2(-0.31953, 0.62775), float2(-0.28437, -0.44818), float2(-0.76878, 0.15751),
    float2(0.80718, -0.43300), float2(0.38763, -0.63757), float2(-0.34170, -0.01696),
    float2(0.40500, -0.65933), float2(-0.12619, 0.04926), float2(-0.18635, 0.34470),
    float2(-0.25979, 0.38281), float2(0.31387, 0.01621), float2(-0.33852, 0.36859),
    float2(0.52637, -0.71643), float2(-0.41513, -0.44468), float2(0.45565, 0.76101),
    float2(-0.01825, -0.70925), float2(0.73528, -0.00520), float2(0.21707, 0.28779),
    float2(-0.65665, -0.33858), float2(-0.18139, -0.81157), float2(0.83384, -0.22632),
    float2(-0.16419, -0.82925), float2(-0.53617, 0.16289), float2(0.74490, 0.50265),
    float2(-0.38060, -0.82011), float2(-0.16649, -0.02704), float2(-0.48292, -0.50589),
    float2(-0.29343, 0.31801), float2(-0.63869, 0.65639), float2(-0.23379, 0.74596),
    float2(0.50973, -0.60682), float2(0.06173, -0.04026), float2(0.05376, 0.79925),
    float2(-0.53833, 0.83151), float2(0.16287, -0.72094), float2(-0.08086, -0.08610),
    float2(0.79446, -0.24698), float2(0.82966, -0.07850), float2(0.14363, -0.50166),
    float2(-0.07788, 0.70030), float2(-0.17809, -0.61283), float2(-0.33324, 0.07677),
    float2(-0.01898, -0.98028), float2(-0.05661, 0.16953), float2(-0.41697, -0.59909),
    float2(0.71589, -0.27408), float2(0.63230, -0.13688), float2(0.11310, 0.87246),
    float2(-0.41842, -0.59203), float2(-0.67486, 0.42077), float2(-0.24460, 0.26841),
    float2(-0.81911, -0.07567), float2(-0.07691, 0.74617), float2(-0.78554, 0.26939),
    float2(-0.20039, 0.14192), float2(0.43661, 0.81127), float2(0.62880, 0.17462),
    float2(0.36584, 0.10761), float2(0.42130, 0.21862), float2(0.26751, -0.37629),
    float2(0.59850, -0.22494), float2(-0.28907, 0.57945), float2(0.04896, -0.83003),
    float2(0.02907, -0.21747), float2(0.33734, -0.09892), float2(0.33105, 0.66182),
    float2(-0.11219, 0.51598), float2(-0.05689, 0.22555), float2(-0.51904, -0.84015),
    float2(0.10351, 0.44571), float2(-0.43470, 0.18687), float2(-0.66443, 0.69368),
    float2(-0.44255, -0.65420), float2(-0.25103, -0.08265), float2(-0.56366, 0.39174),
    float2(0.13352, 0.82701), float2(-0.38687, 0.00462), float2(0.32005, -0.19792),
    float2(0.32180, 0.31991), float2(-0.20927, 0.44255)
};

float3 KarisChunkPass(float3 c) { return c / (1.0 + dot(c, float3(0.2126, 0.7152, 0.0722))); }
float3 DownChunkPass(Texture2D src, SamplerState s, float2 uv, float2 texel) {
    float3 a = src.Sample(s, uv + texel * float2(-2, -2)).rgb, b = src.Sample(s, uv + texel * float2(0, -2)).rgb, c = src.Sample(s, uv + texel * float2(2, -2)).rgb;
    float3 d = src.Sample(s, uv + texel * float2(-1, -1)).rgb, e = src.Sample(s, uv + texel * float2(1, -1)).rgb;
    float3 f = src.Sample(s, uv + texel * float2(-2, 0)).rgb, g = src.Sample(s, uv).rgb, h = src.Sample(s, uv + texel * float2(2, 0)).rgb;
    float3 i = src.Sample(s, uv + texel * float2(-1, 1)).rgb, j = src.Sample(s, uv + texel * float2(1, 1)).rgb;
    float3 k = src.Sample(s, uv + texel * float2(-2, 2)).rgb, l = src.Sample(s, uv + texel * float2(0, 2)).rgb, m = src.Sample(s, uv + texel * float2(2, 2)).rgb;
    float3 g0 = KarisChunkPass((a + b + f + g) * 0.25), g1 = KarisChunkPass((b + c + g + h) * 0.25), g2 = KarisChunkPass((f + g + k + l) * 0.25), g3 = KarisChunkPass((g + h + l + m) * 0.25), g4 = KarisChunkPass((d + e + i + j) * 0.25);
    return g0 * 0.125 + g1 * 0.125 + g2 * 0.125 + g3 * 0.125 + g4 * 0.5;
}
float3 UpChunkPass(Texture2D src, SamplerState s, float2 uv, float2 texel, float radius) {
    float4 o = texel.xyxy * float4(1, 1, -1, 0) * radius;
    float3 sum = src.Sample(s, uv - o.xy).rgb + 2 * src.Sample(s, uv - o.wy).rgb + src.Sample(s, uv + o.zy).rgb;
    sum += 2 * src.Sample(s, uv - o.xw).rgb + 4 * src.Sample(s, uv).rgb + 2 * src.Sample(s, uv + o.xw).rgb;
    sum += src.Sample(s, uv - o.zy).rgb + 2 * src.Sample(s, uv + o.wy).rgb + src.Sample(s, uv + o.xy).rgb;
    return sum * (1.0 / 16.0) * 1.02;
}

float3 KarisVoicePassPacked(float3 c) { return c / (1.0 + dot(c, float3(0.2126, 0.7152, 0.0722))); }
float3 DownVoicePassPacked(Texture2D src, SamplerState s, float2 uv, float2 texel) {
    float3 a = src.Sample(s, uv + texel * float2(-2, -2)).rgb, b = src.Sample(s, uv + texel * float2(0, -2)).rgb, c = src.Sample(s, uv + texel * float2(2, -2)).rgb;
    float3 d = src.Sample(s, uv + texel * float2(-1, -1)).rgb, e = src.Sample(s, uv + texel * float2(1, -1)).rgb;
    float3 f = src.Sample(s, uv + texel * float2(-2, 0)).rgb, g = src.Sample(s, uv).rgb, h = src.Sample(s, uv + texel * float2(2, 0)).rgb;
    float3 i = src.Sample(s, uv + texel * float2(-1, 1)).rgb, j = src.Sample(s, uv + texel * float2(1, 1)).rgb;
    float3 k = src.Sample(s, uv + texel * float2(-2, 2)).rgb, l = src.Sample(s, uv + texel * float2(0, 2)).rgb, m = src.Sample(s, uv + texel * float2(2, 2)).rgb;
    float3 g0 = KarisVoicePassPacked((a + b + f + g) * 0.25), g1 = KarisVoicePassPacked((b + c + g + h) * 0.25), g2 = KarisVoicePassPacked((f + g + k + l) * 0.25), g3 = KarisVoicePassPacked((g + h + l + m) * 0.25), g4 = KarisVoicePassPacked((d + e + i + j) * 0.25);
    return g0 * 0.125 + g1 * 0.125 + g2 * 0.125 + g3 * 0.125 + g4 * 0.5;
}
float3 UpVoicePassPacked(Texture2D src, SamplerState s, float2 uv, float2 texel, float radius) {
    float4 o = texel.xyxy * float4(1, 1, -1, 0) * radius;
    float3 sum = src.Sample(s, uv - o.xy).rgb + 2 * src.Sample(s, uv - o.wy).rgb + src.Sample(s, uv + o.zy).rgb;
    sum += 2 * src.Sample(s, uv - o.xw).rgb + 4 * src.Sample(s, uv).rgb + 2 * src.Sample(s, uv + o.xw).rgb;
    sum += src.Sample(s, uv - o.zy).rgb + 2 * src.Sample(s, uv + o.wy).rgb + src.Sample(s, uv + o.xy).rgb;
    return sum * (1.0 / 16.0);
}

struct CellPassOut {
    float4 Albedo   : SV_Target0;
    float4 Normal   : SV_Target1;
    float4 Material : SV_Target2;
    float2 Velocity : SV_Target3;
};
float2 OctWrapCellPass(float2 v) { return (1.0 - abs(v.yx)) * float2(v.x >= 0 ? 1 : -1, v.y >= 0 ? 1 : -1); }
float2 OctEncodeCellPass(float3 n) {
    n /= (abs(n.x) + abs(n.y) + abs(n.z));
    n.xy = n.z >= 0 ? n.xy : OctWrapCellPass(n.xy);
    return n.xy * 0.5 + 0.5;
}
CellPassOut MainCellPass(float4 pos : SV_Position, float3 nrm : NORMAL, float2 uv : TEXCOORD0, float4 curClip : TEXCOORD1, float4 prevClip : TEXCOORD2) {
    CellPassOut o;
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(2.0, 1.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 1.05, albedo.a);
    o.Normal = float4(OctEncodeCellPass(n), saturate(gRoughnessScale * 1.1), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.0, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
    return o;
}

static const float3 kSsaoKernelPacketPassDense[24] = {
    float3(-0.04999, 0.06603, 0.05604),
    float3(-0.04985, 0.08666, 0.01791),
    float3(-0.01683, 0.05651, 0.08839),
    float3(0.05670, -0.07230, 0.06758),
    float3(-0.02980, -0.08826, 0.08335),
    float3(0.09209, 0.05926, 0.08571),
    float3(0.07030, -0.09790, 0.09944),
    float3(0.08557, 0.08647, 0.12797),
    float3(-0.05337, 0.10492, 0.16169),
    float3(-0.06227, -0.06599, 0.20760),
    float3(0.14931, 0.09298, 0.18635),
    float3(0.07795, 0.13522, 0.24330),
    float3(-0.17357, -0.18883, 0.19961),
    float3(-0.25101, 0.17815, 0.19442),
    float3(0.20493, -0.33967, 0.08759),
    float3(-0.23800, 0.12646, 0.36232),
    float3(-0.34170, 0.22977, 0.28363),
    float3(0.05156, -0.51383, 0.19374),
    float3(-0.27641, 0.50956, 0.17745),
    float3(0.33356, 0.03969, 0.57284),
    float3(0.69498, -0.18382, 0.09399),
    float3(-0.02749, 0.76384, 0.19600),
    float3(0.83172, 0.08862, 0.18318),
    float3(0.73144, 0.29834, 0.48425)
};
float SsaoPacketPassDense(float2 uv, float3 viewPos, float3 viewNrm, float2 noiseScale) {
    float3 rv = gNoise.Sample(gPointWrap, uv * noiseScale).xyz * 2.0 - 1.0;
    float3 t = normalize(rv - viewNrm * dot(rv, viewNrm));
    float3x3 tbn = float3x3(t, cross(viewNrm, t), viewNrm);
    float occ = 0.0;
    [unroll]
    for (int i = 0; i < 24; ++i) {
        float3 sp = viewPos + mul(kSsaoKernelPacketPassDense[i], tbn) * 0.5;
        float4 pp = mul(gProj, float4(sp, 1.0));
        float2 suv = pp.xy / pp.w * float2(0.5, -0.5) + 0.5;
        float d = gLinearDepth.SampleLevel(gPointClamp, suv, 0);
        occ += (d <= sp.z - 0.025 ? 1.0 : 0.0) * smoothstep(0.0, 1.0, 1.0 / abs(viewPos.z - d));
    }
    return 1.0 - occ / 24.0;
}

static const float3 kSsaoKernelAnchorPassSparse[48] = {
    float3(-0.00392, 0.06956, 0.07174),
    float3(0.06672, -0.04808, 0.05757),
    float3(0.08368, 0.03538, 0.04539),
    float3(0.04868, -0.07573, 0.05109),
    float3(0.03585, 0.09383, 0.03462),
    float3(0.05059, -0.08729, 0.04324),
    float3(0.04574, -0.06942, 0.07810),
    float3(0.04669, 0.08073, 0.07414),
    float3(0.07406, 0.09042, 0.04433),
    float3(-0.05430, 0.09007, 0.07917),
    float3(0.13581, -0.02290, 0.01919),
    float3(-0.13341, 0.04153, 0.04651),
    float3(0.10160, 0.10090, 0.06254),
    float3(0.06016, 0.13425, 0.07695),
    float3(0.08737, -0.11562, 0.10086),
    float3(-0.08560, 0.14893, 0.07614),
    float3(0.01210, 0.14346, 0.13882),
    float3(-0.13599, 0.03698, 0.15957),
    float3(0.14940, 0.11323, 0.12724),
    float3(0.15751, -0.07639, 0.16566),
    float3(-0.10007, -0.16765, 0.16596),
    float3(-0.19124, 0.11314, 0.15734),
    float3(-0.26430, -0.10398, 0.05379),
    float3(-0.28263, 0.07015, 0.09607),
    float3(-0.17118, 0.13270, 0.24231),
    float3(-0.25077, -0.17662, 0.15606),
    float3(0.30347, -0.15102, 0.13282),
    float3(0.34163, -0.01198, 0.17660),
    float3(0.10319, -0.37567, 0.11517),
    float3(-0.06453, -0.30724, 0.29166),
    float3(-0.05423, 0.18787, 0.40703),
    float3(-0.33900, -0.32641, 0.06730),
    float3(0.40290, 0.25413, 0.15195),
    float3(-0.49246, -0.14412, 0.11293),
    float3(-0.36739, -0.23400, 0.33836),
    float3(-0.28745, -0.24407, 0.43873),
    float3(-0.35905, 0.39848, 0.28255),
    float3(0.57159, 0.00709, 0.27597),
    float3(-0.58746, 0.11185, 0.28872),
    float3(-0.18964, -0.22624, 0.62824),
    float3(-0.28470, 0.37300, 0.55267),
    float3(0.17035, 0.72912, 0.10895),
    float3(0.40405, 0.65688, 0.16696),
    float3(0.11294, 0.69525, 0.42426),
    float3(0.80454, 0.09726, 0.27643),
    float3(0.70004, -0.33847, 0.43507),
    float3(-0.77220, 0.24432, 0.45003),
    float3(0.73455, 0.29010, 0.55085)
};
float SsaoAnchorPassSparse(float2 uv, float3 viewPos, float3 viewNrm, float2 noiseScale) {
    float3 rv = gNoise.Sample(gPointWrap, uv * noiseScale).xyz * 2.0 - 1.0;
    float3 t = normalize(rv - viewNrm * dot(rv, viewNrm));
    float3x3 tbn = float3x3(t, cross(viewNrm, t), viewNrm);
    float occ = 0.0;
    [unroll]
    for (int i = 0; i < 48; ++i) {
        float3 sp = viewPos + mul(kSsaoKernelAnchorPassSparse[i], tbn) * 0.4;
        float4 pp = mul(gProj, float4(sp, 1.0));
        float2 suv = pp.xy / pp.w * float2(0.5, -0.5) + 0.5;
        float d = gLinearDepth.SampleLevel(gPointClamp, suv, 0);
        occ += (d <= sp.z - 0.02 ? 1.0 : 0.0) * smoothstep(0.0, 1.0, 0.75 / abs(viewPos.z - d));
    }
    return 1.0 - occ / 48.0;
}

