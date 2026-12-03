// pixel/shader_094.hlsl -- ath shader 41.30-beta
#include "/Engine/Global/common.ush"
static const float2 kPoissonAD24[96] = {
    float2(0.19036, 0.36529), float2(-0.66199, 0.58702), float2(0.26028, -0.01986),
    float2(-0.05250, -0.24354), float2(0.05749, -0.98413), float2(-0.48939, 0.13628),
    float2(0.35621, 0.10361), float2(0.74043, -0.17863), float2(0.61191, 0.44403),
    float2(0.88420, 0.02409), float2(0.69647, 0.29238), float2(-0.34028, -0.23508),
    float2(-0.66554, 0.73938), float2(0.02820, 0.14251), float2(0.81293, -0.53747),
    float2(-0.74245, 0.10332), float2(0.66524, 0.59611), float2(-0.12305, 0.30259),
    float2(0.31428, 0.30361), float2(0.04283, 0.08817), float2(-0.46316, 0.70256),
    float2(0.85068, 0.03422), float2(-0.73403, -0.33407), float2(-0.45034, -0.42965),
    float2(0.43070, -0.85928), float2(0.88197, 0.42421), float2(0.96020, -0.20835),
    float2(-0.26952, -0.63241), float2(-0.23695, 0.88989), float2(0.43787, -0.45816),
    float2(-0.00426, -0.67754), float2(0.83933, 0.03800), float2(0.51740, -0.21044),
    float2(-0.01570, 0.68402), float2(-0.81376, -0.01480), float2(0.28590, -0.80113),
    float2(0.25527, 0.35113), float2(-0.06060, -0.92180), float2(0.84817, 0.06357),
    float2(0.19610, 0.41916), float2(0.28445, 0.03934), float2(-0.85805, -0.48022),
    float2(0.84077, -0.14351), float2(0.98127, 0.16183), float2(0.17047, 0.25343),
    float2(-0.61744, 0.07781), float2(0.24484, 0.29672), float2(0.26697, 0.91387),
    float2(0.65505, -0.33187), float2(-0.61700, 0.70583), float2(0.02375, 0.26546),
    float2(0.43339, 0.38228), float2(-0.98030, 0.01559), float2(0.44802, 0.29005),
    float2(-0.00015, 0.50507), float2(-0.23822, 0.24469), float2(-0.61806, 0.53925),
    float2(0.22156, -0.52835), float2(0.76303, 0.54588), float2(0.75309, -0.26580),
    float2(0.21154, -0.26655), float2(-0.68079, 0.67410), float2(0.70759, -0.42011),
    float2(-0.44219, -0.14976), float2(0.13057, -0.23069), float2(-0.68252, 0.54227),
    float2(0.63128, -0.16663), float2(-0.75463, -0.19845), float2(-0.03789, -0.26014),
    float2(0.04269, 0.23723), float2(0.73395, 0.03488), float2(0.58567, -0.16443),
    float2(-0.64173, 0.70776), float2(0.10358, -0.51258), float2(-0.50905, 0.77059),
    float2(0.14405, 0.81446), float2(-0.05293, 0.58081), float2(0.22327, -0.62742),
    float2(-0.08566, 0.58111), float2(-0.32759, 0.79054), float2(-0.00309, 0.90438),
    float2(0.09354, 0.07933), float2(-0.00918, 0.24825), float2(-0.24204, -0.53744),
    float2(0.03449, -0.97760), float2(0.85021, 0.36854), float2(0.80680, 0.13298),
    float2(0.25099, 0.40971), float2(0.47756, -0.87431), float2(0.18224, -0.54566),
    float2(-0.33545, 0.02726), float2(0.59748, 0.10284), float2(-0.16486, 0.52714),
    float2(0.06219, 0.44456), float2(-0.30411, 0.89062), float2(-0.43625, 0.79138)
};

struct ChannelPassOut {
    float4 Albedo   : SV_Target0;
    float4 Normal   : SV_Target1;
    float4 Material : SV_Target2;
    float2 Velocity : SV_Target3;
};
float2 OctWrapChannelPass(float2 v) { return (1.0 - abs(v.yx)) * float2(v.x >= 0 ? 1 : -1, v.y >= 0 ? 1 : -1); }
float2 OctEncodeChannelPass(float3 n) {
    n /= (abs(n.x) + abs(n.y) + abs(n.z));
    n.xy = n.z >= 0 ? n.xy : OctWrapChannelPass(n.xy);
    return n.xy * 0.5 + 0.5;
}
ChannelPassOut MainChannelPass(float4 pos : SV_Position, float3 nrm : NORMAL, float2 uv : TEXCOORD0, float4 curClip : TEXCOORD1, float4 prevClip : TEXCOORD2) {
    ChannelPassOut o;
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(1.0, 2.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 1.0, albedo.a);
    o.Normal = float4(OctEncodeChannelPass(n), saturate(gRoughnessScale * 1.1), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.0, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
    return o;
}

static const float3 kSsaoKernelSpanPass[24] = {
    float3(0.00373, -0.05530, 0.08324),
    float3(-0.04749, 0.07840, 0.04375),
    float3(-0.06358, 0.08482, 0.00732),
    float3(-0.03636, 0.07787, 0.07499),
    float3(0.10859, -0.04424, 0.04331),
    float3(-0.01700, 0.12625, 0.05576),
    float3(-0.05366, 0.11138, 0.09555),
    float3(0.04287, 0.15699, 0.06850),
    float3(0.13571, -0.07630, 0.12555),
    float3(-0.13069, 0.13827, 0.12301),
    float3(0.22270, -0.11382, 0.05580),
    float3(0.09849, -0.17763, 0.20568),
    float3(0.00984, 0.25856, 0.19666),
    float3(0.25265, 0.08239, 0.24885),
    float3(-0.31032, 0.04123, 0.25892),
    float3(-0.29020, -0.30573, 0.16192),
    float3(0.28329, -0.19704, 0.36183),
    float3(0.47562, -0.27478, 0.05000),
    float3(-0.07989, -0.59710, 0.06806),
    float3(0.46534, 0.45255, 0.14016),
    float3(0.62798, 0.35024, 0.09275),
    float3(0.01636, 0.56296, 0.55266),
    float3(0.35080, 0.06920, 0.77802),
    float3(0.83102, 0.35092, 0.21160)
};
float SsaoSpanPass(float2 uv, float3 viewPos, float3 viewNrm, float2 noiseScale) {
    float3 rv = gNoise.Sample(gPointWrap, uv * noiseScale).xyz * 2.0 - 1.0;
    float3 t = normalize(rv - viewNrm * dot(rv, viewNrm));
    float3x3 tbn = float3x3(t, cross(viewNrm, t), viewNrm);
    float occ = 0.0;
    [unroll]
    for (int i = 0; i < 24; ++i) {
        float3 sp = viewPos + mul(kSsaoKernelSpanPass[i], tbn) * 0.75;
        float4 pp = mul(gProj, float4(sp, 1.0));
        float2 suv = pp.xy / pp.w * float2(0.5, -0.5) + 0.5;
        float d = gLinearDepth.SampleLevel(gPointClamp, suv, 0);
        occ += (d <= sp.z - 0.04 ? 1.0 : 0.0) * smoothstep(0.0, 1.0, 0.75 / abs(viewPos.z - d));
    }
    return 1.0 - occ / 24.0;
}

static const float3 kSsaoKernelProbePass[64] = {
    float3(0.01343, 0.06640, 0.07356),
    float3(-0.00892, -0.08095, 0.05840),
    float3(0.00601, -0.07769, 0.06406),
    float3(0.04096, -0.09280, 0.01047),
    float3(0.05150, -0.02701, 0.08564),
    float3(0.02826, 0.05768, 0.08369),
    float3(-0.08397, -0.02032, 0.06466),
    float3(0.04632, 0.06807, 0.07410),
    float3(-0.01544, -0.06007, 0.09573),
    float3(0.04353, 0.07189, 0.08254),
    float3(0.03006, 0.11744, 0.01352),
    float3(0.05661, -0.00443, 0.11313),
    float3(0.10537, -0.06833, 0.03946),
    float3(-0.01897, 0.09210, 0.09982),
    float3(0.11111, -0.08918, 0.01300),
    float3(-0.05970, -0.11568, 0.07339),
    float3(0.04434, 0.10401, 0.10784),
    float3(0.08190, 0.14104, 0.01148),
    float3(0.13442, 0.09465, 0.04772),
    float3(-0.05286, -0.14960, 0.08356),
    float3(0.12808, -0.13333, 0.03351),
    float3(0.08655, 0.12005, 0.12987),
    float3(-0.13255, -0.03764, 0.15360),
    float3(-0.14034, 0.11557, 0.11707),
    float3(-0.16827, 0.13753, 0.06404),
    float3(0.03485, -0.14468, 0.18487),
    float3(-0.10192, -0.17661, 0.14210),
    float3(-0.03385, -0.10135, 0.23723),
    float3(0.21515, -0.11612, 0.11982),
    float3(-0.19941, -0.19450, 0.05925),
    float3(-0.02783, -0.13842, 0.26215),
    float3(0.23752, -0.17909, 0.09127),
    float3(-0.02395, 0.13200, 0.29602),
    float3(0.24313, -0.20154, 0.12402),
    float3(0.00630, -0.29172, 0.20044),
    float3(0.16235, -0.19538, 0.26787),
    float3(-0.22611, 0.27832, 0.13949),
    float3(0.09816, 0.24994, 0.29756),
    float3(-0.38866, 0.13703, 0.06554),
    float3(0.31920, -0.23091, 0.18256),
    float3(0.28532, -0.10899, 0.33260),
    float3(-0.34785, -0.30108, 0.09302),
    float3(-0.32573, 0.19455, 0.30626),
    float3(0.01655, 0.35713, 0.35847),
    float3(0.49836, 0.13280, 0.10020),
    float3(0.27691, -0.35567, 0.30624),
    float3(-0.52466, -0.12373, 0.16907),
    float3(-0.37251, -0.34684, 0.28914),
    float3(0.54334, 0.09554, 0.25137),
    float3(0.13589, 0.46141, 0.40308),
    float3(-0.02834, 0.51921, 0.38889),
    float3(0.46788, 0.42353, 0.22943),
    float3(-0.27556, 0.49081, 0.40621),
    float3(-0.32980, 0.46903, 0.43085),
    float3(-0.62704, 0.29826, 0.25795),
    float3(-0.05178, -0.42838, 0.63129),
    float3(0.26055, 0.14508, 0.73054),
    float3(0.23164, -0.53956, 0.56359),
    float3(-0.59329, 0.51125, 0.30136),
    float3(0.19594, -0.20042, 0.81819),
    float3(-0.59136, 0.25814, 0.61446),
    float3(-0.73959, 0.13457, 0.52621),
    float3(-0.22701, -0.84182, 0.36349),
    float3(0.68610, -0.26145, 0.63708)
};
float SsaoProbePass(float2 uv, float3 viewPos, float3 viewNrm, float2 noiseScale) {
    float3 rv = gNoise.Sample(gPointWrap, uv * noiseScale).xyz * 2.0 - 1.0;
    float3 t = normalize(rv - viewNrm * dot(rv, viewNrm));
    float3x3 tbn = float3x3(t, cross(viewNrm, t), viewNrm);
    float occ = 0.0;
    [unroll]
    for (int i = 0; i < 64; ++i) {
        float3 sp = viewPos + mul(kSsaoKernelProbePass[i], tbn) * 0.4;
        float4 pp = mul(gProj, float4(sp, 1.0));
        float2 suv = pp.xy / pp.w * float2(0.5, -0.5) + 0.5;
        float d = gLinearDepth.SampleLevel(gPointClamp, suv, 0);
        occ += (d <= sp.z - 0.04 ? 1.0 : 0.0) * smoothstep(0.0, 1.0, 1.0 / abs(viewPos.z - d));
    }
    return 1.0 - occ / 64.0;
}

