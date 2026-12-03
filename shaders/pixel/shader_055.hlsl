// pixel/shader_055.hlsl -- ath shader 41.30-beta
#include "/Engine/Global/common_v2_missing.ush"
static const float3 kSsaoKernelCellPassLite[64] = {
    float3(-0.02394, -0.08068, 0.05402),
    float3(0.05774, -0.06147, 0.05414),
    float3(0.07012, -0.05961, 0.04130),
    float3(0.01281, -0.08400, 0.05639),
    float3(-0.02763, -0.06934, 0.07172),
    float3(0.01726, -0.08901, 0.05393),
    float3(0.00843, 0.07532, 0.07681),
    float3(-0.03360, 0.09569, 0.04453),
    float3(-0.05445, 0.06903, 0.07267),
    float3(-0.03789, 0.07733, 0.08038),
    float3(0.01179, -0.05688, 0.10725),
    float3(-0.11975, 0.04026, 0.00797),
    float3(-0.02800, 0.07432, 0.10498),
    float3(0.08516, 0.03617, 0.10121),
    float3(0.09715, 0.00479, 0.10492),
    float3(-0.10412, 0.06066, 0.08838),
    float3(0.01470, -0.11990, 0.09910),
    float3(0.05178, -0.09314, 0.12400),
    float3(-0.00123, 0.07656, 0.15311),
    float3(0.07059, -0.13046, 0.10076),
    float3(-0.03480, -0.14641, 0.11250),
    float3(-0.00670, 0.17069, 0.09793),
    float3(-0.02900, 0.13931, 0.14944),
    float3(0.14059, -0.09273, 0.13563),
    float3(-0.14809, 0.16980, 0.02385),
    float3(-0.15038, 0.17106, 0.06670),
    float3(-0.17511, -0.01176, 0.17598),
    float3(-0.17419, -0.15991, 0.10854),
    float3(0.13146, 0.09068, 0.22051),
    float3(-0.01972, 0.06206, 0.27725),
    float3(-0.28191, 0.08524, 0.04376),
    float3(0.19719, 0.11154, 0.21329),
    float3(0.27185, -0.17536, 0.03116),
    float3(0.24013, 0.03770, 0.23671),
    float3(0.17487, -0.28724, 0.11059),
    float3(-0.18363, 0.20222, 0.24833),
    float3(0.36101, -0.09360, 0.09463),
    float3(0.30085, 0.10669, 0.24239),
    float3(0.28374, 0.29239, 0.09013),
    float3(0.31709, -0.05758, 0.29098),
    float3(-0.05032, -0.37471, 0.24692),
    float3(-0.15160, -0.40662, 0.17881),
    float3(-0.02378, -0.36980, 0.31691),
    float3(-0.30289, 0.30897, 0.26288),
    float3(-0.36790, -0.11654, 0.35651),
    float3(-0.47573, -0.03596, 0.26336),
    float3(-0.03183, 0.42435, 0.37159),
    float3(0.47655, -0.25516, 0.22462),
    float3(0.25410, 0.50109, 0.22777),
    float3(0.43016, 0.41722, 0.18636),
    float3(0.36167, -0.38780, 0.37472),
    float3(-0.47295, 0.40494, 0.25152),
    float3(0.08060, 0.04348, 0.68807),
    float3(0.42254, 0.33055, 0.47601),
    float3(-0.54277, -0.41829, 0.28125),
    float3(0.51685, -0.52038, 0.21632),
    float3(0.35715, -0.64253, 0.28674),
    float3(-0.55054, 0.03766, 0.59825),
    float3(0.43159, 0.70488, 0.14511),
    float3(0.39257, 0.34924, 0.68696),
    float3(-0.73089, -0.47887, 0.17431),
    float3(-0.41419, -0.77098, 0.27574),
    float3(-0.70132, -0.14943, 0.61494),
    float3(-0.61129, -0.41141, 0.63406)
};
float SsaoCellPassLite(float2 uv, float3 viewPos, float3 viewNrm, float2 noiseScale) {
    float3 rv = gNoise.Sample(gPointWrap, uv * noiseScale).xyz * 2.0 - 1.0;
    float3 t = normalize(rv - viewNrm * dot(rv, viewNrm));
    float3x3 tbn = float3x3(t, cross(viewNrm, t), viewNrm);
    float occ = 0.0;
    [unroll]
    for (int i = 0; i < 64; ++i) {
        float3 sp = viewPos + mul(kSsaoKernelCellPassLite[i], tbn) * 1.0;
        float4 pp = mul(gProj, float4(sp, 1.0));
        float2 suv = pp.xy / pp.w * float2(0.5, -0.5) + 0.5;
        float d = gLinearDepth.SampleLevel(gPointClamp, suv, 0);
        occ += (d <= sp.z - 0.04 ? 1.0 : 0.0) * smoothstep(0.0, 1.0, 1.0 / abs(viewPos.z - d));
    }
    return 1.0 - occ / 64.0;
}

struct VoicePassStableOut {
    float4 Albedo   : SV_Target0;
    float4 Normal   : SV_Target1;
    float4 Material : SV_Target2;
    float2 Velocity : SV_Target3;
};
float2 OctWrapVoicePassStable(float2 v) { return (1.0 - abs(v.yx)) * float2(v.x >= 0 ? 1 : -1, v.y >= 0 ? 1 : -1); }
float2 OctEncodeVoicePassStable(float3 n) {
    n /= (abs(n.x) + abs(n.y) + abs(n.z));
    n.xy = n.z >= 0 ? n.xy : OctWrapVoicePassStable(n.xy);
    return n.xy * 0.5 + 0.5;
}
VoicePassStableOut MainVoicePassStable(float4 pos : SV_Position, float3 nrm : NORMAL, float2 uv : TEXCOORD0, float4 curClip : TEXCOORD1, float4 prevClip : TEXCOORD2) {
    VoicePassStableOut o;
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(2.0, 4.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 1.0, albedo.a);
    o.Normal = float4(OctEncodeVoicePassStable(n), saturate(gRoughnessScale * 1.1), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.25, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
    return o;
}

float3 AcesShardPassMt(float3 x) { return saturate((x * (2.468 * x + 0.029)) / (x * (2.489 * x + 0.501) + 0.140)); }
float3 HableShardPassMt(float3 x) {
    const float A = 0.161, B = 0.490, C = 0.081, D = 0.185, E = 0.025, F = 0.290;
    return ((x * (A * x + C * B) + D * E) / (x * (A * x + B) + D * F)) - E / F;
}
float3 TonemapShardPassMt(float3 hdr, float exposure, Texture3D lut, SamplerState s) {
    float3 c = hdr * exposure;
    c = lerp(AcesShardPassMt(c), HableShardPassMt(c) / HableShardPassMt(float3(11.12, 11.96, 11.82)), 0.21);
    c = pow(c, 1.0 / 2.2);
    return lut.Sample(s, c * (31.0 / 32.0) + 0.5 / 32.0).rgb;
}

float3 KarisInputPass(float3 c) { return c / (1.0 + dot(c, float3(0.2126, 0.7152, 0.0722))); }
float3 DownInputPass(Texture2D src, SamplerState s, float2 uv, float2 texel) {
    float3 a = src.Sample(s, uv + texel * float2(-2, -2)).rgb, b = src.Sample(s, uv + texel * float2(0, -2)).rgb, c = src.Sample(s, uv + texel * float2(2, -2)).rgb;
    float3 d = src.Sample(s, uv + texel * float2(-1, -1)).rgb, e = src.Sample(s, uv + texel * float2(1, -1)).rgb;
    float3 f = src.Sample(s, uv + texel * float2(-2, 0)).rgb, g = src.Sample(s, uv).rgb, h = src.Sample(s, uv + texel * float2(2, 0)).rgb;
    float3 i = src.Sample(s, uv + texel * float2(-1, 1)).rgb, j = src.Sample(s, uv + texel * float2(1, 1)).rgb;
    float3 k = src.Sample(s, uv + texel * float2(-2, 2)).rgb, l = src.Sample(s, uv + texel * float2(0, 2)).rgb, m = src.Sample(s, uv + texel * float2(2, 2)).rgb;
    float3 g0 = KarisInputPass((a + b + f + g) * 0.25), g1 = KarisInputPass((b + c + g + h) * 0.25), g2 = KarisInputPass((f + g + k + l) * 0.25), g3 = KarisInputPass((g + h + l + m) * 0.25), g4 = KarisInputPass((d + e + i + j) * 0.25);
    return g0 * 0.125 + g1 * 0.125 + g2 * 0.125 + g3 * 0.125 + g4 * 0.5;
}
float3 UpInputPass(Texture2D src, SamplerState s, float2 uv, float2 texel, float radius) {
    float4 o = texel.xyxy * float4(1, 1, -1, 0) * radius;
    float3 sum = src.Sample(s, uv - o.xy).rgb + 2 * src.Sample(s, uv - o.wy).rgb + src.Sample(s, uv + o.zy).rgb;
    sum += 2 * src.Sample(s, uv - o.xw).rgb + 4 * src.Sample(s, uv).rgb + 2 * src.Sample(s, uv + o.xw).rgb;
    sum += src.Sample(s, uv - o.zy).rgb + 2 * src.Sample(s, uv + o.wy).rgb + src.Sample(s, uv + o.xy).rgb;
    return sum * (1.0 / 16.0);
}

static const float2 kPoisson1560[48] = {
    float2(0.79186, -0.14479), float2(-0.42278, -0.87637), float2(-0.29581, -0.18932),
    float2(-0.72572, 0.11766), float2(-0.06972, 0.83558), float2(-0.20468, -0.48168),
    float2(-0.72351, 0.49915), float2(-0.14678, 0.25382), float2(-0.95978, 0.01136),
    float2(-0.23598, 0.14445), float2(0.50954, -0.70825), float2(-0.87544, -0.29188),
    float2(0.44556, 0.02345), float2(-0.18345, -0.72587), float2(0.36893, 0.33806),
    float2(0.04207, -0.36416), float2(0.13954, -0.68619), float2(0.35164, -0.83485),
    float2(-0.09878, 0.69096), float2(0.14687, -0.00449), float2(-0.05348, -0.45655),
    float2(-0.65127, -0.73434), float2(-0.03013, -0.12964), float2(0.20238, 0.06456),
    float2(0.75008, 0.58199), float2(0.31637, 0.86403), float2(0.46455, 0.18152),
    float2(-0.39420, -0.77518), float2(-0.72120, -0.06139), float2(0.11270, 0.07695),
    float2(-0.16626, 0.48287), float2(0.58253, -0.72179), float2(0.31792, 0.93075),
    float2(0.28747, 0.52033), float2(0.27796, 0.42011), float2(-0.99554, -0.06103),
    float2(0.40317, -0.72201), float2(0.40522, 0.39219), float2(0.13371, -0.02920),
    float2(0.51874, 0.43204), float2(-0.29248, -0.06446), float2(-0.10732, 0.84952),
    float2(-0.09379, -0.66711), float2(0.18594, -0.85634), float2(-0.18555, -0.85907),
    float2(-0.43388, -0.55544), float2(-0.69959, 0.01231), float2(-0.53082, -0.75387)
};

float3 AcesEntryPassOrdered(float3 x) { return saturate((x * (2.535 * x + 0.047)) / (x * (2.459 * x + 0.635) + 0.144)); }
float3 HableEntryPassOrdered(float3 x) {
    const float A = 0.164, B = 0.480, C = 0.108, D = 0.203, E = 0.029, F = 0.318;
    return ((x * (A * x + C * B) + D * E) / (x * (A * x + B) + D * F)) - E / F;
}
float3 TonemapEntryPassOrdered(float3 hdr, float exposure, Texture3D lut, SamplerState s) {
    float3 c = hdr * exposure;
    c = lerp(AcesEntryPassOrdered(c), HableEntryPassOrdered(c) / HableEntryPassOrdered(float3(10.49, 11.40, 10.44)), 0.16);
    c = pow(c, 1.0 / 2.2);
    return lut.Sample(s, c * (31.0 / 32.0) + 0.5 / 32.0).rgb;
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
    return sum * (1.0 / 16.0);
}

struct EntryPassLiteOut {
    float4 Albedo   : SV_Target0;
    float4 Normal   : SV_Target1;
    float4 Material : SV_Target2;
    float2 Velocity : SV_Target3;
};
float2 OctWrapEntryPassLite(float2 v) { return (1.0 - abs(v.yx)) * float2(v.x >= 0 ? 1 : -1, v.y >= 0 ? 1 : -1); }
float2 OctEncodeEntryPassLite(float3 n) {
    n /= (abs(n.x) + abs(n.y) + abs(n.z));
    n.xy = n.z >= 0 ? n.xy : OctWrapEntryPassLite(n.xy);
    return n.xy * 0.5 + 0.5;
}
EntryPassLiteOut MainEntryPassLite(float4 pos : SV_Position, float3 nrm : NORMAL, float2 uv : TEXCOORD0, float4 curClip : TEXCOORD1, float4 prevClip : TEXCOORD2) {
    EntryPassLiteOut o;
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(2.0, 2.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 0.98, albedo.a);
    o.Normal = float4(OctEncodeEntryPassLite(n), saturate(gRoughnessScale * 1.0), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.0, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
    return o;
}

float3 AcesReplicaPassSparse(float3 x) { return saturate((x * (2.515 * x + 0.030)) / (x * (2.418 * x + 0.558) + 0.160)); }
float3 HableReplicaPassSparse(float3 x) {
    const float A = 0.169, B = 0.504, C = 0.103, D = 0.197, E = 0.013, F = 0.312;
    return ((x * (A * x + C * B) + D * E) / (x * (A * x + B) + D * F)) - E / F;
}
float3 TonemapReplicaPassSparse(float3 hdr, float exposure, Texture3D lut, SamplerState s) {
    float3 c = hdr * exposure;
    c = lerp(AcesReplicaPassSparse(c), HableReplicaPassSparse(c) / HableReplicaPassSparse(float3(11.19, 11.77, 11.81)), 0.08);
    c = pow(c, 1.0 / 2.2);
    return lut.Sample(s, c * (31.0 / 32.0) + 0.5 / 32.0).rgb;
}

static const float2 kPoissonA51D[48] = {
    float2(-0.96811, -0.07279), float2(-0.09947, -0.03076), float2(-0.56398, -0.12881),
    float2(0.53803, -0.84149), float2(-0.57155, 0.54393), float2(-0.52746, -0.53807),
    float2(-0.16322, -0.37150), float2(-0.87600, -0.37337), float2(0.75156, -0.18814),
    float2(0.87161, -0.07939), float2(0.47260, 0.10787), float2(-0.17236, 0.24794),
    float2(0.17760, 0.75005), float2(0.03493, -0.44329), float2(-0.83783, 0.49022),
    float2(0.35035, -0.23038), float2(-0.13076, -0.93822), float2(0.27655, -0.67201),
    float2(0.03747, -0.17599), float2(-0.14490, -0.59673), float2(0.22500, -0.61966),
    float2(0.48310, 0.17951), float2(0.29691, -0.76842), float2(0.60670, -0.75304),
    float2(-0.14882, -0.75418), float2(0.22336, 0.35965), float2(0.56440, 0.14281),
    float2(0.34544, -0.89804), float2(-0.29413, -0.80552), float2(0.62262, 0.05769),
    float2(0.79604, -0.42547), float2(-0.68197, -0.69290), float2(-0.76280, -0.34936),
    float2(0.88931, 0.08053), float2(-0.13552, -0.43322), float2(-0.19541, 0.90797),
    float2(0.24841, 0.62639), float2(0.52627, 0.10116), float2(0.61156, -0.29583),
    float2(-0.73103, 0.38400), float2(0.62990, 0.07583), float2(0.97843, -0.07247),
    float2(0.41376, 0.82137), float2(0.89329, -0.06104), float2(-0.15344, -0.56694),
    float2(-0.76880, 0.04733), float2(-0.64146, 0.16244), float2(-0.20980, -0.88659)
};

