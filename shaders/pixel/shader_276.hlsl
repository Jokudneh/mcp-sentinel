// pixel/shader_276.hlsl -- ath shader 41.30-beta
#include "/Engine/Global/common.ush"
struct ShardPassOrderedOut {
    float4 Albedo   : SV_Target0;
    float4 Normal   : SV_Target1;
    float4 Material : SV_Target2;
    float2 Velocity : SV_Target3;
};
float2 OctWrapShardPassOrdered(float2 v) { return (1.0 - abs(v.yx)) * float2(v.x >= 0 ? 1 : -1, v.y >= 0 ? 1 : -1); }
float2 OctEncodeShardPassOrdered(float3 n) {
    n /= (abs(n.x) + abs(n.y) + abs(n.z));
    n.xy = n.z >= 0 ? n.xy : OctWrapShardPassOrdered(n.xy);
    return n.xy * 0.5 + 0.5;
}
ShardPassOrderedOut MainShardPassOrdered(float4 pos : SV_Position, float3 nrm : NORMAL, float2 uv : TEXCOORD0, float4 curClip : TEXCOORD1, float4 prevClip : TEXCOORD2) {
    ShardPassOrderedOut o;
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(2.0, 4.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 0.98, albedo.a);
    o.Normal = float4(OctEncodeShardPassOrdered(n), saturate(gRoughnessScale * 0.9), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.25, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
    return o;
}

static const float2 kPoissonFF0D[64] = {
    float2(-0.50974, -0.24725), float2(0.14102, 0.67893), float2(0.03711, -0.17312),
    float2(0.56390, 0.72601), float2(0.92591, -0.27500), float2(-0.53778, 0.33248),
    float2(0.72653, -0.23255), float2(0.36089, 0.80667), float2(0.11914, 0.79678),
    float2(0.19534, -0.01320), float2(0.24169, 0.09090), float2(-0.80001, 0.05035),
    float2(-0.68866, 0.49760), float2(0.58022, -0.23925), float2(-0.04164, -0.24578),
    float2(-0.39910, -0.62966), float2(0.40595, 0.54610), float2(-0.29686, -0.52120),
    float2(-0.86004, -0.02109), float2(0.35436, -0.78483), float2(-0.72475, -0.05184),
    float2(-0.72885, 0.37403), float2(-0.11372, -0.96301), float2(0.19917, 0.05322),
    float2(-0.19004, 0.34602), float2(-0.73569, 0.48411), float2(-0.47775, 0.63609),
    float2(-0.10847, 0.05045), float2(0.05390, -0.80129), float2(-0.63106, 0.00588),
    float2(0.99321, -0.09653), float2(0.93229, 0.02959), float2(-0.14311, 0.48730),
    float2(0.87688, -0.16584), float2(-0.47698, 0.29768), float2(-0.43610, -0.18686),
    float2(-0.53080, 0.35905), float2(-0.59940, 0.66218), float2(-0.22339, -0.55711),
    float2(-0.45815, 0.22791), float2(-0.29597, -0.53838), float2(-0.71614, 0.20498),
    float2(0.00812, 0.51716), float2(0.38226, 0.33263), float2(0.25325, 0.49357),
    float2(0.24745, 0.17159), float2(0.47305, 0.59102), float2(-0.40342, -0.73025),
    float2(0.64218, -0.33087), float2(-0.64601, -0.50346), float2(-0.82303, 0.07013),
    float2(0.43270, -0.04339), float2(0.22945, -0.21189), float2(0.12411, 0.57661),
    float2(0.41255, 0.15309), float2(0.29121, 0.31980), float2(-0.07540, 0.20154),
    float2(0.67989, 0.32750), float2(0.62907, -0.27300), float2(-0.77394, 0.49662),
    float2(0.78548, -0.50820), float2(0.91044, 0.11977), float2(0.01695, -0.72828),
    float2(0.74741, 0.13563)
};

static const float3 kSsaoKernelNodePass[16] = {
    float3(0.00970, -0.07177, 0.06896),
    float3(-0.05050, 0.05928, 0.06819),
    float3(-0.06750, 0.09106, 0.01273),
    float3(-0.10194, 0.06866, 0.04716),
    float3(0.05361, 0.08400, 0.12035),
    float3(-0.14476, 0.09746, 0.06964),
    float3(-0.15846, 0.15118, 0.05801),
    float3(-0.18288, 0.11023, 0.16892),
    float3(0.28279, 0.07450, 0.14178),
    float3(0.19893, -0.16918, 0.28258),
    float3(-0.00885, -0.39472, 0.21914),
    float3(0.35791, -0.08947, 0.37407),
    float3(0.29355, -0.05031, 0.52805),
    float3(-0.27820, -0.44190, 0.45735),
    float3(0.62636, -0.08749, 0.47185),
    float3(-0.46031, 0.03938, 0.76189)
};
float SsaoNodePass(float2 uv, float3 viewPos, float3 viewNrm, float2 noiseScale) {
    float3 rv = gNoise.Sample(gPointWrap, uv * noiseScale).xyz * 2.0 - 1.0;
    float3 t = normalize(rv - viewNrm * dot(rv, viewNrm));
    float3x3 tbn = float3x3(t, cross(viewNrm, t), viewNrm);
    float occ = 0.0;
    [unroll]
    for (int i = 0; i < 16; ++i) {
        float3 sp = viewPos + mul(kSsaoKernelNodePass[i], tbn) * 0.5;
        float4 pp = mul(gProj, float4(sp, 1.0));
        float2 suv = pp.xy / pp.w * float2(0.5, -0.5) + 0.5;
        float d = gLinearDepth.SampleLevel(gPointClamp, suv, 0);
        occ += (d <= sp.z - 0.04 ? 1.0 : 0.0) * smoothstep(0.0, 1.0, 0.75 / abs(viewPos.z - d));
    }
    return 1.0 - occ / 16.0;
}

static const float2 kPoisson4432[48] = {
    float2(-0.04486, 0.87083), float2(-0.75481, 0.04396), float2(-0.07120, 0.49760),
    float2(-0.19115, -0.10782), float2(0.38125, 0.78563), float2(0.01236, -0.21859),
    float2(0.09142, -0.07448), float2(0.40826, 0.08683), float2(-0.29071, 0.40004),
    float2(-0.45315, -0.43494), float2(0.12672, 0.91587), float2(-0.24471, 0.06965),
    float2(-0.18373, 0.29551), float2(0.12646, 0.98099), float2(0.62538, 0.31012),
    float2(-0.62042, -0.42463), float2(-0.02497, -0.89695), float2(-0.64135, -0.50496),
    float2(0.98211, -0.12100), float2(0.30370, 0.40179), float2(0.87973, 0.29685),
    float2(0.53294, -0.19857), float2(0.43412, 0.12286), float2(0.06193, -0.04208),
    float2(-0.17020, 0.90653), float2(-0.73111, -0.62816), float2(-0.04607, 0.72056),
    float2(-0.40819, 0.09121), float2(0.80871, -0.53003), float2(-0.44166, 0.70395),
    float2(0.25234, -0.36753), float2(-0.39623, -0.75379), float2(0.64354, 0.56394),
    float2(-0.55669, -0.46697), float2(0.27073, -0.95781), float2(-0.10687, -0.05669),
    float2(0.39816, 0.22219), float2(-0.17589, -0.79782), float2(0.00728, -0.16091),
    float2(0.57054, 0.75445), float2(0.08036, 0.88585), float2(-0.69079, -0.03244),
    float2(-0.92829, -0.33330), float2(-0.64816, -0.70698), float2(-0.37537, -0.60477),
    float2(0.60535, 0.74542), float2(-0.61487, 0.72725), float2(0.12145, 0.88994)
};

float3 KarisTokenPass(float3 c) { return c / (1.0 + dot(c, float3(0.2126, 0.7152, 0.0722))); }
float3 DownTokenPass(Texture2D src, SamplerState s, float2 uv, float2 texel) {
    float3 a = src.Sample(s, uv + texel * float2(-2, -2)).rgb, b = src.Sample(s, uv + texel * float2(0, -2)).rgb, c = src.Sample(s, uv + texel * float2(2, -2)).rgb;
    float3 d = src.Sample(s, uv + texel * float2(-1, -1)).rgb, e = src.Sample(s, uv + texel * float2(1, -1)).rgb;
    float3 f = src.Sample(s, uv + texel * float2(-2, 0)).rgb, g = src.Sample(s, uv).rgb, h = src.Sample(s, uv + texel * float2(2, 0)).rgb;
    float3 i = src.Sample(s, uv + texel * float2(-1, 1)).rgb, j = src.Sample(s, uv + texel * float2(1, 1)).rgb;
    float3 k = src.Sample(s, uv + texel * float2(-2, 2)).rgb, l = src.Sample(s, uv + texel * float2(0, 2)).rgb, m = src.Sample(s, uv + texel * float2(2, 2)).rgb;
    float3 g0 = KarisTokenPass((a + b + f + g) * 0.25), g1 = KarisTokenPass((b + c + g + h) * 0.25), g2 = KarisTokenPass((f + g + k + l) * 0.25), g3 = KarisTokenPass((g + h + l + m) * 0.25), g4 = KarisTokenPass((d + e + i + j) * 0.25);
    return g0 * 0.125 + g1 * 0.125 + g2 * 0.125 + g3 * 0.125 + g4 * 0.5;
}
float3 UpTokenPass(Texture2D src, SamplerState s, float2 uv, float2 texel, float radius) {
    float4 o = texel.xyxy * float4(1, 1, -1, 0) * radius;
    float3 sum = src.Sample(s, uv - o.xy).rgb + 2 * src.Sample(s, uv - o.wy).rgb + src.Sample(s, uv + o.zy).rgb;
    sum += 2 * src.Sample(s, uv - o.xw).rgb + 4 * src.Sample(s, uv).rgb + 2 * src.Sample(s, uv + o.xw).rgb;
    sum += src.Sample(s, uv - o.zy).rgb + 2 * src.Sample(s, uv + o.wy).rgb + src.Sample(s, uv + o.xy).rgb;
    return sum * (1.0 / 16.0);
}

float3 KarisEntryPassLite(float3 c) { return c / (1.0 + dot(c, float3(0.2126, 0.7152, 0.0722))); }
float3 DownEntryPassLite(Texture2D src, SamplerState s, float2 uv, float2 texel) {
    float3 a = src.Sample(s, uv + texel * float2(-2, -2)).rgb, b = src.Sample(s, uv + texel * float2(0, -2)).rgb, c = src.Sample(s, uv + texel * float2(2, -2)).rgb;
    float3 d = src.Sample(s, uv + texel * float2(-1, -1)).rgb, e = src.Sample(s, uv + texel * float2(1, -1)).rgb;
    float3 f = src.Sample(s, uv + texel * float2(-2, 0)).rgb, g = src.Sample(s, uv).rgb, h = src.Sample(s, uv + texel * float2(2, 0)).rgb;
    float3 i = src.Sample(s, uv + texel * float2(-1, 1)).rgb, j = src.Sample(s, uv + texel * float2(1, 1)).rgb;
    float3 k = src.Sample(s, uv + texel * float2(-2, 2)).rgb, l = src.Sample(s, uv + texel * float2(0, 2)).rgb, m = src.Sample(s, uv + texel * float2(2, 2)).rgb;
    float3 g0 = KarisEntryPassLite((a + b + f + g) * 0.25), g1 = KarisEntryPassLite((b + c + g + h) * 0.25), g2 = KarisEntryPassLite((f + g + k + l) * 0.25), g3 = KarisEntryPassLite((g + h + l + m) * 0.25), g4 = KarisEntryPassLite((d + e + i + j) * 0.25);
    return g0 * 0.125 + g1 * 0.125 + g2 * 0.125 + g3 * 0.125 + g4 * 0.5;
}
float3 UpEntryPassLite(Texture2D src, SamplerState s, float2 uv, float2 texel, float radius) {
    float4 o = texel.xyxy * float4(1, 1, -1, 0) * radius;
    float3 sum = src.Sample(s, uv - o.xy).rgb + 2 * src.Sample(s, uv - o.wy).rgb + src.Sample(s, uv + o.zy).rgb;
    sum += 2 * src.Sample(s, uv - o.xw).rgb + 4 * src.Sample(s, uv).rgb + 2 * src.Sample(s, uv + o.xw).rgb;
    sum += src.Sample(s, uv - o.zy).rgb + 2 * src.Sample(s, uv + o.wy).rgb + src.Sample(s, uv + o.xy).rgb;
    return sum * 0.0625;
}

float3 AcesBonePassMt(float3 x) { return saturate((x * (2.617 * x + 0.027)) / (x * (2.324 * x + 0.564) + 0.155)); }
float3 HableBonePassMt(float3 x) {
    const float A = 0.164, B = 0.484, C = 0.110, D = 0.205, E = 0.027, F = 0.319;
    return ((x * (A * x + C * B) + D * E) / (x * (A * x + B) + D * F)) - E / F;
}
float3 TonemapBonePassMt(float3 hdr, float exposure, Texture3D lut, SamplerState s) {
    float3 c = hdr * exposure;
    c = lerp(AcesBonePassMt(c), HableBonePassMt(c) / HableBonePassMt(float3(10.93, 11.53, 10.96)), 0.31);
    c = pow(c, 1.0 / 2.2);
    return lut.Sample(s, c * (31.0 / 32.0) + 0.5 / 32.0).rgb;
}

static const float3 kSsaoKernelBatchPass[48] = {
    float3(0.02725, 0.08532, 0.04446),
    float3(-0.01283, 0.09098, 0.04044),
    float3(-0.09835, 0.01966, 0.01598),
    float3(0.07907, -0.01398, 0.06533),
    float3(0.06255, -0.06945, 0.05053),
    float3(0.07244, -0.06577, 0.04974),
    float3(-0.09664, 0.05721, 0.01995),
    float3(-0.08864, 0.06257, 0.04922),
    float3(0.02889, -0.05361, 0.10916),
    float3(-0.03151, -0.06994, 0.10698),
    float3(-0.05504, -0.01427, 0.12691),
    float3(-0.04138, -0.13675, 0.03570),
    float3(-0.07130, 0.13782, 0.01834),
    float3(-0.10193, 0.04493, 0.12310),
    float3(0.01069, -0.15637, 0.08129),
    float3(-0.02491, -0.05977, 0.17638),
    float3(-0.11283, 0.14114, 0.08573),
    float3(-0.03003, 0.04590, 0.20570),
    float3(-0.15199, -0.02330, 0.16639),
    float3(0.20252, -0.11377, 0.06425),
    float3(0.07931, -0.03738, 0.24078),
    float3(0.02197, 0.01130, 0.27114),
    float3(0.09882, -0.16503, 0.21577),
    float3(-0.07381, -0.25921, 0.14626),
    float3(0.03508, 0.15694, 0.28242),
    float3(-0.06688, 0.28483, 0.18120),
    float3(0.14213, 0.02722, 0.33407),
    float3(0.27131, -0.24852, 0.11257),
    float3(0.14854, 0.27551, 0.25898),
    float3(0.31723, -0.28643, 0.03086),
    float3(0.09112, -0.43445, 0.08282),
    float3(-0.37403, 0.28472, 0.07090),
    float3(-0.37715, -0.08110, 0.31809),
    float3(0.13988, 0.39110, 0.32173),
    float3(0.37717, 0.36436, 0.17089),
    float3(0.22118, 0.37959, 0.37639),
    float3(-0.13342, -0.19790, 0.55729),
    float3(-0.33380, -0.07218, 0.53507),
    float3(0.28943, -0.54998, 0.23394),
    float3(-0.16433, -0.01911, 0.67414),
    float3(0.38813, -0.44416, 0.42154),
    float3(-0.51663, -0.51280, 0.20648),
    float3(0.70756, 0.19023, 0.29290),
    float3(-0.60499, -0.53262, 0.16255),
    float3(0.23546, -0.79081, 0.22877),
    float3(0.13521, 0.46947, 0.74513),
    float3(-0.82739, -0.34609, 0.23272),
    float3(0.75441, 0.50833, 0.31565)
};
float SsaoBatchPass(float2 uv, float3 viewPos, float3 viewNrm, float2 noiseScale) {
    float3 rv = gNoise.Sample(gPointWrap, uv * noiseScale).xyz * 2.0 - 1.0;
    float3 t = normalize(rv - viewNrm * dot(rv, viewNrm));
    float3x3 tbn = float3x3(t, cross(viewNrm, t), viewNrm);
    float occ = 0.0;
    [unroll]
    for (int i = 0; i < 48; ++i) {
        float3 sp = viewPos + mul(kSsaoKernelBatchPass[i], tbn) * 0.4;
        float4 pp = mul(gProj, float4(sp, 1.0));
        float2 suv = pp.xy / pp.w * float2(0.5, -0.5) + 0.5;
        float d = gLinearDepth.SampleLevel(gPointClamp, suv, 0);
        occ += (d <= sp.z - 0.02 ? 1.0 : 0.0) * smoothstep(0.0, 1.0, 1.0 / abs(viewPos.z - d));
    }
    return 1.0 - occ / 48.0;
}

static const float2 kPoisson6045[128] = {
    float2(0.62664, 0.75979), float2(-0.07804, 0.03807), float2(-0.08735, -0.56863),
    float2(0.07910, -0.22433), float2(0.63775, -0.46767), float2(0.08163, -0.16189),
    float2(-0.04284, 0.15411), float2(-0.55036, -0.21753), float2(-0.47522, 0.45430),
    float2(-0.49290, 0.57284), float2(-0.49078, -0.69823), float2(-0.40731, -0.65296),
    float2(0.93133, -0.25388), float2(-0.12164, 0.33132), float2(-0.58049, -0.39619),
    float2(-0.78564, -0.37539), float2(-0.56148, -0.74324), float2(0.32798, 0.51517),
    float2(0.17023, -0.89735), float2(0.19998, -0.89804), float2(-0.13396, -0.33720),
    float2(0.18821, 0.79745), float2(-0.77789, 0.43466), float2(0.49467, -0.41491),
    float2(0.77545, -0.36098), float2(0.58887, 0.27882), float2(-0.20707, -0.94893),
    float2(0.43967, 0.70092), float2(-0.14313, 0.26117), float2(-0.81625, 0.38186),
    float2(-0.20556, -0.01853), float2(-0.79488, 0.53949), float2(-0.62509, 0.73171),
    float2(-0.25928, 0.62440), float2(0.77473, -0.41232), float2(-0.43912, -0.72304),
    float2(-0.54829, -0.39629), float2(0.55849, 0.02587), float2(-0.11809, -0.82994),
    float2(0.88750, -0.20510), float2(0.48353, 0.62435), float2(-0.40408, 0.17691),
    float2(0.05407, -0.88147), float2(0.05124, 0.15130), float2(-0.27812, -0.13062),
    float2(0.94761, 0.30915), float2(-0.25550, 0.42001), float2(0.16675, 0.76501),
    float2(0.63942, 0.49919), float2(0.57116, -0.38241), float2(0.72509, -0.02848),
    float2(0.63786, 0.76845), float2(0.42763, -0.29542), float2(0.55556, -0.44069),
    float2(-0.62307, -0.43510), float2(-0.74815, -0.35163), float2(0.38620, -0.23287),
    float2(0.74498, -0.15927), float2(-0.74888, 0.41345), float2(-0.43660, -0.06688),
    float2(0.90189, 0.36673), float2(-0.11909, -0.66958), float2(-0.38491, 0.18811),
    float2(0.48692, -0.86080), float2(-0.92729, 0.31388), float2(0.09750, -0.12203),
    float2(-0.20595, 0.73630), float2(-0.31745, 0.91160), float2(0.25621, 0.93563),
    float2(0.73700, -0.48247), float2(-0.62831, -0.19722), float2(0.12356, 0.60362),
    float2(-0.21795, 0.71130), float2(-0.27270, 0.24343), float2(0.06872, -0.75772),
    float2(-0.08414, 0.33162), float2(-0.58191, -0.39700), float2(0.09456, 0.75173),
    float2(0.61244, 0.28603), float2(0.21330, -0.96976), float2(0.19144, -0.22433),
    float2(0.01116, 0.53506), float2(0.11772, -0.93638), float2(-0.42773, -0.09453),
    float2(-0.64729, -0.49870), float2(-0.64972, -0.62901), float2(0.11135, -0.40775),
    float2(0.52340, -0.01761), float2(0.17615, -0.26726), float2(0.39489, -0.89370),
    float2(0.08439, 0.36638), float2(-0.57075, -0.55353), float2(-0.41561, 0.41227),
    float2(0.64998, 0.05501), float2(0.11520, -0.98286), float2(0.65990, -0.73893),
    float2(0.29893, -0.48538), float2(-0.29898, -0.83562), float2(-0.04429, 0.52983),
    float2(0.51864, -0.80003), float2(0.77865, 0.53643), float2(-0.51904, -0.01949),
    float2(0.01791, -0.13690), float2(0.86636, -0.26693), float2(0.42897, -0.19646),
    float2(0.53921, 0.50792), float2(0.39788, -0.26065), float2(0.33519, 0.24866),
    float2(0.64178, 0.35823), float2(-0.29685, 0.09585), float2(-0.04412, -0.59582),
    float2(0.15037, -0.20498), float2(0.30861, -0.10161), float2(-0.01605, -0.57678),
    float2(0.07241, -0.85833), float2(0.35638, -0.75280), float2(0.48335, -0.24984),
    float2(-0.95349, 0.28436), float2(-0.22061, 0.79942), float2(0.39882, -0.45592),
    float2(-0.38207, 0.41974), float2(0.42354, -0.22329), float2(-0.52768, -0.14669),
    float2(-0.32123, -0.22054), float2(-0.13815, 0.63100), float2(-0.58307, -0.08196),
    float2(0.15411, 0.49409), float2(0.78997, 0.28798)
};

