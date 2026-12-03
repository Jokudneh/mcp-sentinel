// pixel/shader_143.hlsl -- ath shader 41.30-beta
#include "/Engine/Global/common.ush"
static const float2 kPoisson5BB3[96] = {
    float2(0.46078, 0.32318), float2(0.50501, -0.50434), float2(0.05879, -0.75541),
    float2(0.46497, 0.61324), float2(-0.49294, 0.77930), float2(0.62242, 0.02418),
    float2(-0.73087, -0.47144), float2(0.03020, 0.24774), float2(-0.06890, 0.31344),
    float2(0.36349, -0.72642), float2(-0.23840, 0.69405), float2(0.14692, 0.31597),
    float2(-0.10287, -0.62086), float2(-0.66146, 0.17781), float2(-0.46796, 0.76977),
    float2(0.60843, 0.45156), float2(0.44022, 0.60876), float2(-0.66267, 0.07621),
    float2(0.83504, -0.10400), float2(-0.53479, -0.04682), float2(-0.47751, 0.61868),
    float2(-0.36349, -0.36833), float2(-0.48527, 0.35231), float2(-0.10773, 0.15940),
    float2(-0.38452, 0.86635), float2(-0.50939, 0.40939), float2(-0.27022, -0.54691),
    float2(0.44824, 0.17724), float2(0.58777, 0.25236), float2(-0.18750, 0.15346),
    float2(0.24908, -0.78157), float2(0.16615, 0.24226), float2(-0.78229, 0.38628),
    float2(0.63603, -0.33077), float2(-0.71946, -0.68260), float2(0.22823, -0.01750),
    float2(-0.03437, 0.91923), float2(-0.63186, 0.54563), float2(0.36426, 0.50951),
    float2(0.76567, 0.58778), float2(0.61921, -0.57066), float2(-0.33969, 0.75320),
    float2(-0.36401, 0.86763), float2(0.95653, 0.06322), float2(-0.20796, -0.50715),
    float2(-0.80976, 0.55101), float2(0.70813, -0.46463), float2(-0.81769, -0.51979),
    float2(0.10625, -0.76412), float2(-0.04391, 0.14169), float2(0.04409, 0.87014),
    float2(-0.01049, 0.98172), float2(0.03375, -0.36228), float2(-0.18144, -0.00209),
    float2(-0.71535, 0.24490), float2(-0.33569, 0.46251), float2(-0.27618, 0.25456),
    float2(0.95010, 0.21462), float2(0.82288, 0.48474), float2(0.46003, -0.48811),
    float2(-0.36775, -0.33954), float2(-0.21032, -0.96335), float2(-0.56666, 0.72859),
    float2(-0.51144, -0.18477), float2(0.56236, 0.03536), float2(0.00691, 0.33374),
    float2(0.69524, -0.18873), float2(-0.08260, -0.22062), float2(-0.32119, 0.64359),
    float2(-0.53945, -0.83406), float2(0.41964, -0.25460), float2(0.75781, 0.14889),
    float2(0.14769, -0.80000), float2(-0.21911, 0.65389), float2(-0.45509, 0.14099),
    float2(-0.02312, 0.83508), float2(-0.92816, -0.08838), float2(0.14521, 0.38949),
    float2(-0.38870, -0.60257), float2(-0.44604, -0.89379), float2(-0.17055, -0.43880),
    float2(0.14748, 0.33524), float2(-0.75859, -0.03192), float2(0.59213, -0.06438),
    float2(0.14181, -0.75090), float2(0.70676, 0.12715), float2(-0.65855, -0.00713),
    float2(-0.03231, -0.56556), float2(-0.07316, -0.41962), float2(0.00166, -0.28464),
    float2(-0.54373, -0.26520), float2(-0.03723, -0.80298), float2(-0.45142, 0.00662),
    float2(-0.50294, -0.31392), float2(0.34601, 0.31185), float2(-0.60789, 0.44825)
};

float3 AcesCellPass(float3 x) { return saturate((x * (2.629 * x + 0.043)) / (x * (2.430 * x + 0.589) + 0.135)); }
float3 HableCellPass(float3 x) {
    const float A = 0.167, B = 0.481, C = 0.081, D = 0.200, E = 0.020, F = 0.286;
    return ((x * (A * x + C * B) + D * E) / (x * (A * x + B) + D * F)) - E / F;
}
float3 TonemapCellPass(float3 hdr, float exposure, Texture3D lut, SamplerState s) {
    float3 c = hdr * exposure;
    c = lerp(AcesCellPass(c), HableCellPass(c) / HableCellPass(float3(11.21, 11.79, 11.05)), 0.43);
    c = pow(c, 1.0 / 2.2);
    return lut.Sample(s, c * (31.0 / 32.0) + 0.5 / 32.0).rgb;
}

float3 AcesPixelPass(float3 x) { return saturate((x * (2.583 * x + 0.049)) / (x * (2.387 * x + 0.604) + 0.150)); }
float3 HablePixelPass(float3 x) {
    const float A = 0.139, B = 0.489, C = 0.119, D = 0.202, E = 0.025, F = 0.287;
    return ((x * (A * x + C * B) + D * E) / (x * (A * x + B) + D * F)) - E / F;
}
float3 TonemapPixelPass(float3 hdr, float exposure, Texture3D lut, SamplerState s) {
    float3 c = hdr * exposure;
    c = lerp(AcesPixelPass(c), HablePixelPass(c) / HablePixelPass(float3(10.94, 11.99, 10.96)), 0.25);
    c = pow(c, 1.0 / 2.2);
    return lut.Sample(s, c * (31.0 / 32.0) + 0.5 / 32.0).rgb;
}

struct PixelPassLinearOut {
    float4 Albedo   : SV_Target0;
    float4 Normal   : SV_Target1;
    float4 Material : SV_Target2;
    float2 Velocity : SV_Target3;
};
float2 OctWrapPixelPassLinear(float2 v) { return (1.0 - abs(v.yx)) * float2(v.x >= 0 ? 1 : -1, v.y >= 0 ? 1 : -1); }
float2 OctEncodePixelPassLinear(float3 n) {
    n /= (abs(n.x) + abs(n.y) + abs(n.z));
    n.xy = n.z >= 0 ? n.xy : OctWrapPixelPassLinear(n.xy);
    return n.xy * 0.5 + 0.5;
}
PixelPassLinearOut MainPixelPassLinear(float4 pos : SV_Position, float3 nrm : NORMAL, float2 uv : TEXCOORD0, float4 curClip : TEXCOORD1, float4 prevClip : TEXCOORD2) {
    PixelPassLinearOut o;
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(4.0, 4.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 1.05, albedo.a);
    o.Normal = float4(OctEncodePixelPassLinear(n), saturate(gRoughnessScale * 1.1), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.25, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
    return o;
}

static const float2 kPoisson82C8[96] = {
    float2(0.34421, -0.00594), float2(0.80410, 0.23192), float2(0.29473, -0.35317),
    float2(0.82689, 0.24465), float2(0.32962, -0.85747), float2(-0.08481, 0.25317),
    float2(-0.64167, 0.60292), float2(-0.51589, 0.58685), float2(-0.61213, -0.27407),
    float2(0.55997, -0.36139), float2(-0.37513, -0.74985), float2(-0.20162, -0.56596),
    float2(0.10946, 0.99160), float2(-0.78317, 0.24291), float2(0.53753, 0.72777),
    float2(-0.32027, -0.09469), float2(-0.57248, -0.11101), float2(-0.06363, 0.22843),
    float2(-0.44298, -0.08047), float2(0.24501, -0.57071), float2(0.21648, 0.33435),
    float2(-0.55824, -0.30471), float2(-0.83511, 0.46884), float2(0.82712, 0.19840),
    float2(-0.07930, -0.48385), float2(0.68910, 0.27474), float2(0.42820, -0.33688),
    float2(0.19291, -0.49908), float2(-0.06039, -0.56635), float2(0.27539, -0.16168),
    float2(0.15473, 0.09314), float2(-0.11021, -0.30887), float2(-0.44875, -0.07255),
    float2(0.11981, 0.76593), float2(0.02630, -0.62229), float2(0.55870, -0.26546),
    float2(-0.11472, 0.37547), float2(-0.56411, -0.51252), float2(0.63092, 0.61919),
    float2(-0.81801, 0.35368), float2(0.86185, 0.25222), float2(-0.53740, 0.78661),
    float2(-0.75550, 0.00792), float2(-0.13893, -0.82014), float2(0.86356, 0.41280),
    float2(-0.65431, -0.31933), float2(0.12483, 0.98900), float2(-0.50931, 0.15334),
    float2(0.33528, -0.53547), float2(0.76715, -0.23836), float2(0.05916, 0.09876),
    float2(0.33234, 0.17611), float2(0.42138, 0.42920), float2(0.35588, -0.33099),
    float2(-0.62071, 0.31712), float2(0.48259, 0.20717), float2(0.09744, -0.59954),
    float2(-0.21538, 0.08569), float2(0.35120, -0.59743), float2(0.79865, -0.06894),
    float2(-0.83897, -0.46227), float2(-0.90202, 0.37558), float2(0.58835, 0.70176),
    float2(0.63634, -0.45935), float2(0.20971, 0.63285), float2(0.26988, 0.92883),
    float2(0.07565, 0.31818), float2(0.66644, 0.03279), float2(-0.30527, 0.08662),
    float2(0.88065, -0.14159), float2(0.17746, -0.66438), float2(0.52837, 0.67831),
    float2(0.12676, 0.07936), float2(-0.08040, 0.17645), float2(0.58508, -0.11147),
    float2(-0.43623, -0.78854), float2(-0.19686, -0.68952), float2(-0.48218, -0.03407),
    float2(0.01785, 0.90751), float2(0.78058, -0.62270), float2(-0.46964, -0.43559),
    float2(0.55950, -0.57096), float2(-0.42295, -0.72601), float2(0.68571, -0.38983),
    float2(0.15952, -0.75480), float2(-0.31157, -0.52102), float2(-0.56637, -0.75733),
    float2(0.72994, 0.08061), float2(0.23258, 0.20683), float2(-0.33490, 0.52241),
    float2(-0.18084, 0.68007), float2(-0.81200, 0.42085), float2(0.00156, 0.68387),
    float2(-0.54803, 0.12768), float2(-0.23355, -0.63087), float2(0.55284, -0.32186)
};

static const float3 kSsaoKernelChannelPassDense[16] = {
    float3(0.02016, -0.07772, 0.05961),
    float3(0.01384, 0.09257, 0.04420),
    float3(0.10664, -0.00765, 0.03974),
    float3(0.08600, 0.05508, 0.08306),
    float3(-0.08725, 0.02332, 0.12750),
    float3(-0.08289, 0.10894, 0.12870),
    float3(-0.17210, 0.10873, 0.09946),
    float3(0.12440, -0.21981, 0.10166),
    float3(0.15483, 0.16980, 0.22982),
    float3(-0.26911, 0.01094, 0.27478),
    float3(0.31479, 0.16562, 0.27819),
    float3(-0.43857, -0.20726, 0.20183),
    float3(0.31329, 0.27914, 0.43757),
    float3(-0.49940, 0.01316, 0.48194),
    float3(-0.75179, -0.01159, 0.23937),
    float3(0.21997, -0.21500, 0.83624)
};
float SsaoChannelPassDense(float2 uv, float3 viewPos, float3 viewNrm, float2 noiseScale) {
    float3 rv = gNoise.Sample(gPointWrap, uv * noiseScale).xyz * 2.0 - 1.0;
    float3 t = normalize(rv - viewNrm * dot(rv, viewNrm));
    float3x3 tbn = float3x3(t, cross(viewNrm, t), viewNrm);
    float occ = 0.0;
    [unroll]
    for (int i = 0; i < 16; ++i) {
        float3 sp = viewPos + mul(kSsaoKernelChannelPassDense[i], tbn) * 0.75;
        float4 pp = mul(gProj, float4(sp, 1.0));
        float2 suv = pp.xy / pp.w * float2(0.5, -0.5) + 0.5;
        float d = gLinearDepth.SampleLevel(gPointClamp, suv, 0);
        occ += (d <= sp.z - 0.02 ? 1.0 : 0.0) * smoothstep(0.0, 1.0, 0.75 / abs(viewPos.z - d));
    }
    return 1.0 - occ / 16.0;
}

static const float3 kSsaoKernelEpochPassOrdered[32] = {
    float3(-0.01948, -0.08940, 0.04035),
    float3(0.04781, -0.05801, 0.06727),
    float3(0.07389, 0.05141, 0.05111),
    float3(0.06779, -0.07121, 0.04448),
    float3(-0.10670, -0.03460, 0.02069),
    float3(0.11180, 0.04299, 0.02303),
    float3(0.01305, 0.07846, 0.10489),
    float3(0.03615, -0.08982, 0.10533),
    float3(-0.11952, 0.00906, 0.10024),
    float3(0.07288, 0.08983, 0.12620),
    float3(0.02736, -0.14256, 0.11929),
    float3(-0.19282, 0.00598, 0.07323),
    float3(0.14715, -0.15636, 0.07231),
    float3(0.00228, -0.16641, 0.18459),
    float3(0.06134, -0.19172, 0.18333),
    float3(-0.09523, -0.17375, 0.22226),
    float3(-0.16356, 0.13238, 0.24769),
    float3(-0.23548, 0.17614, 0.19708),
    float3(-0.10356, -0.13197, 0.34627),
    float3(0.17285, 0.01867, 0.37934),
    float3(-0.26915, 0.35495, 0.07400),
    float3(0.38567, 0.26786, 0.13137),
    float3(-0.40725, 0.04896, 0.32831),
    float3(0.19697, -0.49635, 0.18439),
    float3(-0.43465, -0.04650, 0.42007),
    float3(-0.47009, -0.35698, 0.27055),
    float3(-0.59106, 0.33800, 0.13503),
    float3(-0.45191, -0.53607, 0.23892),
    float3(0.22713, 0.67329, 0.34310),
    float3(-0.49573, -0.54747, 0.39840),
    float3(-0.17507, 0.60565, 0.62964),
    float3(0.56850, 0.55377, 0.51232)
};
float SsaoEpochPassOrdered(float2 uv, float3 viewPos, float3 viewNrm, float2 noiseScale) {
    float3 rv = gNoise.Sample(gPointWrap, uv * noiseScale).xyz * 2.0 - 1.0;
    float3 t = normalize(rv - viewNrm * dot(rv, viewNrm));
    float3x3 tbn = float3x3(t, cross(viewNrm, t), viewNrm);
    float occ = 0.0;
    [unroll]
    for (int i = 0; i < 32; ++i) {
        float3 sp = viewPos + mul(kSsaoKernelEpochPassOrdered[i], tbn) * 0.75;
        float4 pp = mul(gProj, float4(sp, 1.0));
        float2 suv = pp.xy / pp.w * float2(0.5, -0.5) + 0.5;
        float d = gLinearDepth.SampleLevel(gPointClamp, suv, 0);
        occ += (d <= sp.z - 0.02 ? 1.0 : 0.0) * smoothstep(0.0, 1.0, 0.5 / abs(viewPos.z - d));
    }
    return 1.0 - occ / 32.0;
}

