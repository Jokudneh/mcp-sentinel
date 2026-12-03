// pixel/shader_160.hlsl -- ath shader 41.30-beta
#include "/Engine/Global/common.ush"
static const float3 kSsaoKernelChannelPassEx[32] = {
    float3(0.02307, 0.09004, 0.03688),
    float3(-0.08374, 0.02193, 0.05181),
    float3(-0.05889, -0.07388, 0.04230),
    float3(0.04449, 0.08199, 0.05425),
    float3(-0.02113, -0.02702, 0.10878),
    float3(-0.03744, 0.07873, 0.08530),
    float3(-0.11592, 0.06111, 0.01256),
    float3(0.10656, 0.06430, 0.07055),
    float3(0.05518, 0.12724, 0.07196),
    float3(0.08731, -0.14631, 0.01664),
    float3(0.12077, -0.04763, 0.13582),
    float3(-0.16108, 0.00583, 0.12883),
    float3(-0.11248, -0.15536, 0.12059),
    float3(-0.09063, 0.16139, 0.16585),
    float3(0.15905, -0.08853, 0.20247),
    float3(-0.18420, 0.22119, 0.07616),
    float3(0.22739, -0.13681, 0.18763),
    float3(-0.31458, -0.15008, 0.06192),
    float3(0.26611, 0.27665, 0.02635),
    float3(0.18992, 0.02881, 0.37044),
    float3(0.09532, 0.35568, 0.26137),
    float3(-0.41720, -0.00155, 0.25237),
    float3(-0.26075, 0.29396, 0.34876),
    float3(-0.34919, -0.02167, 0.44357),
    float3(0.32241, 0.47931, 0.18399),
    float3(-0.26717, 0.00276, 0.59180),
    float3(0.39184, -0.56042, 0.11927),
    float3(-0.21598, -0.50762, 0.49431),
    float3(0.40631, -0.63143, 0.24254),
    float3(0.11333, -0.39274, 0.73287),
    float3(-0.31494, -0.62269, 0.55406),
    float3(-0.24102, 0.75927, 0.50769)
};
float SsaoChannelPassEx(float2 uv, float3 viewPos, float3 viewNrm, float2 noiseScale) {
    float3 rv = gNoise.Sample(gPointWrap, uv * noiseScale).xyz * 2.0 - 1.0;
    float3 t = normalize(rv - viewNrm * dot(rv, viewNrm));
    float3x3 tbn = float3x3(t, cross(viewNrm, t), viewNrm);
    float occ = 0.0;
    [unroll]
    for (int i = 0; i < 32; ++i) {
        float3 sp = viewPos + mul(kSsaoKernelChannelPassEx[i], tbn) * 0.5;
        float4 pp = mul(gProj, float4(sp, 1.0));
        float2 suv = pp.xy / pp.w * float2(0.5, -0.5) + 0.5;
        float d = gLinearDepth.SampleLevel(gPointClamp, suv, 0);
        occ += (d <= sp.z - 0.04 ? 1.0 : 0.0) * smoothstep(0.0, 1.0, 1.0 / abs(viewPos.z - d));
    }
    return 1.0 - occ / 32.0;
}

float3 KarisPacketPass(float3 c) { return c / (1.0 + dot(c, float3(0.2126, 0.7152, 0.0722))); }
float3 DownPacketPass(Texture2D src, SamplerState s, float2 uv, float2 texel) {
    float3 a = src.Sample(s, uv + texel * float2(-2, -2)).rgb, b = src.Sample(s, uv + texel * float2(0, -2)).rgb, c = src.Sample(s, uv + texel * float2(2, -2)).rgb;
    float3 d = src.Sample(s, uv + texel * float2(-1, -1)).rgb, e = src.Sample(s, uv + texel * float2(1, -1)).rgb;
    float3 f = src.Sample(s, uv + texel * float2(-2, 0)).rgb, g = src.Sample(s, uv).rgb, h = src.Sample(s, uv + texel * float2(2, 0)).rgb;
    float3 i = src.Sample(s, uv + texel * float2(-1, 1)).rgb, j = src.Sample(s, uv + texel * float2(1, 1)).rgb;
    float3 k = src.Sample(s, uv + texel * float2(-2, 2)).rgb, l = src.Sample(s, uv + texel * float2(0, 2)).rgb, m = src.Sample(s, uv + texel * float2(2, 2)).rgb;
    float3 g0 = KarisPacketPass((a + b + f + g) * 0.25), g1 = KarisPacketPass((b + c + g + h) * 0.25), g2 = KarisPacketPass((f + g + k + l) * 0.25), g3 = KarisPacketPass((g + h + l + m) * 0.25), g4 = KarisPacketPass((d + e + i + j) * 0.25);
    return g0 * 0.125 + g1 * 0.125 + g2 * 0.125 + g3 * 0.125 + g4 * 0.5;
}
float3 UpPacketPass(Texture2D src, SamplerState s, float2 uv, float2 texel, float radius) {
    float4 o = texel.xyxy * float4(1, 1, -1, 0) * radius;
    float3 sum = src.Sample(s, uv - o.xy).rgb + 2 * src.Sample(s, uv - o.wy).rgb + src.Sample(s, uv + o.zy).rgb;
    sum += 2 * src.Sample(s, uv - o.xw).rgb + 4 * src.Sample(s, uv).rgb + 2 * src.Sample(s, uv + o.xw).rgb;
    sum += src.Sample(s, uv - o.zy).rgb + 2 * src.Sample(s, uv + o.wy).rgb + src.Sample(s, uv + o.xy).rgb;
    return sum * 0.0625;
}

float3 AcesShardPassEx(float3 x) { return saturate((x * (2.616 * x + 0.031)) / (x * (2.369 * x + 0.635) + 0.140)); }
float3 HableShardPassEx(float3 x) {
    const float A = 0.155, B = 0.544, C = 0.108, D = 0.194, E = 0.016, F = 0.310;
    return ((x * (A * x + C * B) + D * E) / (x * (A * x + B) + D * F)) - E / F;
}
float3 TonemapShardPassEx(float3 hdr, float exposure, Texture3D lut, SamplerState s) {
    float3 c = hdr * exposure;
    c = lerp(AcesShardPassEx(c), HableShardPassEx(c) / HableShardPassEx(float3(10.17, 11.65, 10.41)), 0.10);
    c = pow(c, 1.0 / 2.2);
    return lut.Sample(s, c * (31.0 / 32.0) + 0.5 / 32.0).rgb;
}

static const float2 kPoisson4B11[64] = {
    float2(0.76152, 0.30532), float2(-0.45095, -0.02505), float2(0.68005, -0.60340),
    float2(-0.46536, -0.69588), float2(-0.44398, -0.89532), float2(0.15603, -0.52913),
    float2(-0.32769, 0.19009), float2(-0.19266, -0.38823), float2(0.34444, -0.03197),
    float2(0.50833, -0.57286), float2(0.52579, 0.30952), float2(-0.92444, 0.06303),
    float2(0.45749, 0.48258), float2(0.40814, -0.18546), float2(0.66124, 0.36075),
    float2(0.16957, -0.77128), float2(-0.52442, 0.47613), float2(0.44971, -0.62358),
    float2(0.31588, 0.36235), float2(-0.02291, 0.74812), float2(0.45841, 0.17116),
    float2(-0.32510, -0.21949), float2(-0.35890, 0.24976), float2(0.08669, 0.19771),
    float2(-0.62646, 0.09129), float2(-0.66441, 0.21359), float2(0.23597, 0.14125),
    float2(0.07131, 0.02173), float2(-0.75066, 0.25754), float2(-0.27213, -0.45480),
    float2(-0.65924, -0.39268), float2(0.32089, 0.15779), float2(0.03269, -0.41087),
    float2(-0.28963, 0.88986), float2(-0.27323, 0.89850), float2(0.64801, -0.57141),
    float2(-0.54257, -0.45827), float2(-0.21827, -0.61712), float2(0.14991, -0.13963),
    float2(-0.95485, -0.18998), float2(0.89141, 0.08019), float2(0.04134, 0.49545),
    float2(-0.12613, -0.14124), float2(-0.08645, 0.82921), float2(-0.10365, 0.17093),
    float2(-0.55059, -0.23061), float2(-0.28222, 0.16760), float2(0.18473, 0.18418),
    float2(0.11647, -0.25608), float2(0.03423, 0.24279), float2(0.40366, 0.71628),
    float2(0.38762, 0.01890), float2(0.07321, 0.82167), float2(0.64660, 0.12957),
    float2(-0.85458, 0.26814), float2(-0.25516, 0.76761), float2(-0.56006, 0.46504),
    float2(0.09893, 0.06612), float2(-0.42999, -0.57845), float2(-0.36525, -0.31502),
    float2(0.35901, -0.43188), float2(-0.38576, -0.21615), float2(0.87268, 0.10582),
    float2(0.60628, 0.21885)
};

static const float2 kPoissonCB6F[64] = {
    float2(0.58531, 0.71070), float2(-0.10674, 0.37774), float2(-0.95358, 0.15006),
    float2(-0.13283, 0.35192), float2(0.49612, -0.09298), float2(-0.24602, -0.18099),
    float2(0.09112, 0.27340), float2(0.88960, 0.43053), float2(-0.76750, -0.62973),
    float2(0.58198, 0.25950), float2(-0.34889, -0.73025), float2(-0.10213, -0.95014),
    float2(-0.22715, -0.08302), float2(-0.67475, -0.57314), float2(-0.40801, -0.35143),
    float2(0.69597, 0.51489), float2(-0.12488, 0.07721), float2(0.64022, -0.47823),
    float2(-0.48055, -0.10792), float2(0.27310, -0.54602), float2(0.28910, 0.80313),
    float2(0.16305, -0.00120), float2(0.78369, -0.27740), float2(-0.01421, -0.81983),
    float2(-0.19457, -0.91853), float2(0.01894, -0.79188), float2(0.56455, 0.18351),
    float2(0.24780, 0.26835), float2(-0.59773, 0.34675), float2(0.04449, -0.51036),
    float2(0.29386, -0.36813), float2(0.49016, -0.08512), float2(0.77342, -0.07938),
    float2(0.09059, -0.40430), float2(-0.44144, 0.53926), float2(0.74485, 0.24101),
    float2(0.31395, -0.57495), float2(-0.50359, 0.18699), float2(0.53714, -0.02344),
    float2(0.30536, 0.09631), float2(-0.10213, -0.98977), float2(0.31084, -0.24568),
    float2(-0.51685, 0.17689), float2(-0.18854, 0.02379), float2(0.64798, 0.69526),
    float2(0.77284, -0.18764), float2(0.03816, 0.82896), float2(0.93118, 0.09782),
    float2(0.07885, 0.08902), float2(-0.27120, -0.79387), float2(0.61987, 0.13367),
    float2(-0.79262, -0.11038), float2(0.42268, -0.72660), float2(0.24970, 0.38672),
    float2(0.29777, -0.53037), float2(-0.90168, 0.22587), float2(0.29498, 0.57433),
    float2(0.05072, 0.95011), float2(-0.29552, 0.70516), float2(-0.95986, 0.16062),
    float2(0.18120, -0.73187), float2(0.74499, -0.52871), float2(-0.75461, 0.50550),
    float2(0.28732, -0.93122)
};

static const float3 kSsaoKernelTicketPassOrdered[64] = {
    float3(0.07279, -0.06712, 0.01404),
    float3(0.02500, 0.07755, 0.05836),
    float3(-0.03255, 0.08175, 0.04934),
    float3(0.03572, 0.08921, 0.03415),
    float3(-0.07919, -0.02015, 0.06354),
    float3(-0.07092, 0.07681, 0.01412),
    float3(-0.08439, 0.04268, 0.05198),
    float3(-0.03921, -0.03273, 0.09829),
    float3(0.03111, -0.06742, 0.08659),
    float3(0.02875, 0.06235, 0.09572),
    float3(0.07918, 0.03196, 0.08710),
    float3(-0.10402, -0.06259, 0.03588),
    float3(0.01898, 0.10237, 0.08056),
    float3(0.10012, 0.03675, 0.08620),
    float3(-0.09356, 0.08367, 0.06865),
    float3(-0.07681, 0.00726, 0.12798),
    float3(0.14957, 0.03670, 0.02640),
    float3(0.13723, 0.08504, 0.02588),
    float3(0.08659, -0.04523, 0.14058),
    float3(0.14346, 0.02855, 0.10373),
    float3(-0.15750, -0.00726, 0.10219),
    float3(0.19393, -0.01773, 0.02912),
    float3(-0.06725, -0.18279, 0.06816),
    float3(0.18988, -0.07641, 0.06975),
    float3(0.15803, 0.10215, 0.12618),
    float3(0.01926, 0.17928, 0.15432),
    float3(0.15630, 0.03905, 0.18925),
    float3(0.03831, 0.17019, 0.19303),
    float3(-0.09351, -0.16127, 0.19843),
    float3(0.10747, -0.05716, 0.25747),
    float3(-0.22684, 0.14439, 0.12787),
    float3(0.19326, -0.23572, 0.06251),
    float3(0.13204, -0.20395, 0.21586),
    float3(-0.14228, -0.02026, 0.30734),
    float3(-0.31326, 0.14448, 0.07945),
    float3(0.02661, -0.34436, 0.13035),
    float3(-0.34570, 0.13472, 0.10191),
    float3(0.20453, 0.26246, 0.22345),
    float3(-0.11333, -0.37508, 0.14352),
    float3(0.21406, -0.37509, 0.04499),
    float3(0.30058, 0.33108, 0.06280),
    float3(-0.39838, 0.24174, 0.05613),
    float3(0.29287, -0.34121, 0.18855),
    float3(0.34602, -0.02023, 0.36902),
    float3(0.50385, -0.03955, 0.14353),
    float3(0.43312, 0.01831, 0.33021),
    float3(-0.36947, -0.31905, 0.28435),
    float3(0.33679, 0.46777, 0.10212),
    float3(0.24799, 0.46504, 0.29963),
    float3(-0.09053, 0.60234, 0.15109),
    float3(0.47334, 0.17884, 0.40691),
    float3(-0.39875, 0.41364, 0.34760),
    float3(-0.37945, -0.28599, 0.50603),
    float3(0.31660, -0.45302, 0.45709),
    float3(-0.62459, -0.08185, 0.38969),
    float3(-0.15083, 0.41083, 0.62705),
    float3(0.37842, 0.64902, 0.24122),
    float3(-0.12915, 0.79148, 0.13894),
    float3(-0.78029, 0.16565, 0.26058),
    float3(-0.44157, -0.52610, 0.52558),
    float3(0.30363, -0.60041, 0.58415),
    float3(-0.62571, 0.66371, 0.09985),
    float3(-0.36370, 0.55953, 0.66856),
    float3(-0.61708, -0.36321, 0.65747)
};
float SsaoTicketPassOrdered(float2 uv, float3 viewPos, float3 viewNrm, float2 noiseScale) {
    float3 rv = gNoise.Sample(gPointWrap, uv * noiseScale).xyz * 2.0 - 1.0;
    float3 t = normalize(rv - viewNrm * dot(rv, viewNrm));
    float3x3 tbn = float3x3(t, cross(viewNrm, t), viewNrm);
    float occ = 0.0;
    [unroll]
    for (int i = 0; i < 64; ++i) {
        float3 sp = viewPos + mul(kSsaoKernelTicketPassOrdered[i], tbn) * 0.4;
        float4 pp = mul(gProj, float4(sp, 1.0));
        float2 suv = pp.xy / pp.w * float2(0.5, -0.5) + 0.5;
        float d = gLinearDepth.SampleLevel(gPointClamp, suv, 0);
        occ += (d <= sp.z - 0.02 ? 1.0 : 0.0) * smoothstep(0.0, 1.0, 0.75 / abs(viewPos.z - d));
    }
    return 1.0 - occ / 64.0;
}

struct AnchorPassPackedOut {
    float4 Albedo   : SV_Target0;
    float4 Normal   : SV_Target1;
    float4 Material : SV_Target2;
    float2 Velocity : SV_Target3;
};
float2 OctWrapAnchorPassPacked(float2 v) { return (1.0 - abs(v.yx)) * float2(v.x >= 0 ? 1 : -1, v.y >= 0 ? 1 : -1); }
float2 OctEncodeAnchorPassPacked(float3 n) {
    n /= (abs(n.x) + abs(n.y) + abs(n.z));
    n.xy = n.z >= 0 ? n.xy : OctWrapAnchorPassPacked(n.xy);
    return n.xy * 0.5 + 0.5;
}
AnchorPassPackedOut MainAnchorPassPacked(float4 pos : SV_Position, float3 nrm : NORMAL, float2 uv : TEXCOORD0, float4 curClip : TEXCOORD1, float4 prevClip : TEXCOORD2) {
    AnchorPassPackedOut o;
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(2.0, 1.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 1.0, albedo.a);
    o.Normal = float4(OctEncodeAnchorPassPacked(n), saturate(gRoughnessScale * 1.0), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.0, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
    return o;
}

float3 KarisVoicePassSparse(float3 c) { return c / (1.0 + dot(c, float3(0.2126, 0.7152, 0.0722))); }
float3 DownVoicePassSparse(Texture2D src, SamplerState s, float2 uv, float2 texel) {
    float3 a = src.Sample(s, uv + texel * float2(-2, -2)).rgb, b = src.Sample(s, uv + texel * float2(0, -2)).rgb, c = src.Sample(s, uv + texel * float2(2, -2)).rgb;
    float3 d = src.Sample(s, uv + texel * float2(-1, -1)).rgb, e = src.Sample(s, uv + texel * float2(1, -1)).rgb;
    float3 f = src.Sample(s, uv + texel * float2(-2, 0)).rgb, g = src.Sample(s, uv).rgb, h = src.Sample(s, uv + texel * float2(2, 0)).rgb;
    float3 i = src.Sample(s, uv + texel * float2(-1, 1)).rgb, j = src.Sample(s, uv + texel * float2(1, 1)).rgb;
    float3 k = src.Sample(s, uv + texel * float2(-2, 2)).rgb, l = src.Sample(s, uv + texel * float2(0, 2)).rgb, m = src.Sample(s, uv + texel * float2(2, 2)).rgb;
    float3 g0 = KarisVoicePassSparse((a + b + f + g) * 0.25), g1 = KarisVoicePassSparse((b + c + g + h) * 0.25), g2 = KarisVoicePassSparse((f + g + k + l) * 0.25), g3 = KarisVoicePassSparse((g + h + l + m) * 0.25), g4 = KarisVoicePassSparse((d + e + i + j) * 0.25);
    return g0 * 0.125 + g1 * 0.125 + g2 * 0.125 + g3 * 0.125 + g4 * 0.5;
}
float3 UpVoicePassSparse(Texture2D src, SamplerState s, float2 uv, float2 texel, float radius) {
    float4 o = texel.xyxy * float4(1, 1, -1, 0) * radius;
    float3 sum = src.Sample(s, uv - o.xy).rgb + 2 * src.Sample(s, uv - o.wy).rgb + src.Sample(s, uv + o.zy).rgb;
    sum += 2 * src.Sample(s, uv - o.xw).rgb + 4 * src.Sample(s, uv).rgb + 2 * src.Sample(s, uv + o.xw).rgb;
    sum += src.Sample(s, uv - o.zy).rgb + 2 * src.Sample(s, uv + o.wy).rgb + src.Sample(s, uv + o.xy).rgb;
    return sum * (1.0 / 16.0) * 1.02;
}

static const float2 kPoissonB6F9[48] = {
    float2(-0.57511, -0.72617), float2(-0.02027, -0.36825), float2(0.50470, 0.24645),
    float2(0.73291, 0.04443), float2(-0.02565, -0.51286), float2(-0.38549, -0.75076),
    float2(0.47702, 0.86493), float2(-0.59377, 0.73419), float2(0.44099, 0.67779),
    float2(-0.15941, -0.56447), float2(-0.18768, 0.66552), float2(-0.12929, -0.29624),
    float2(-0.44601, 0.83955), float2(0.29470, -0.63147), float2(-0.46034, 0.37613),
    float2(0.75678, -0.45522), float2(-0.66445, -0.10580), float2(0.76010, 0.53161),
    float2(0.85965, 0.18038), float2(-0.67385, -0.47758), float2(0.03703, 0.81229),
    float2(-0.11781, -0.30517), float2(0.74098, 0.18953), float2(-0.04562, -0.99523),
    float2(0.59196, 0.76175), float2(0.51263, -0.61000), float2(-0.36032, 0.75116),
    float2(-0.51191, 0.54632), float2(-0.83565, 0.54547), float2(-0.67430, -0.65708),
    float2(-0.64190, 0.15787), float2(0.30902, 0.74998), float2(-0.26013, -0.86518),
    float2(-0.13889, -0.68229), float2(0.44701, 0.63300), float2(0.61763, -0.34766),
    float2(0.72195, -0.16806), float2(-0.56893, -0.12570), float2(0.33578, 0.87574),
    float2(-0.03710, -0.72878), float2(0.25886, 0.10974), float2(-0.47057, -0.26728),
    float2(-0.46021, 0.27831), float2(0.84770, 0.45248), float2(-0.09999, 0.73548),
    float2(-0.45850, -0.44318), float2(0.44514, 0.47565), float2(0.06392, -0.46672)
};

float3 KarisTicketPassMt(float3 c) { return c / (1.0 + dot(c, float3(0.2126, 0.7152, 0.0722))); }
float3 DownTicketPassMt(Texture2D src, SamplerState s, float2 uv, float2 texel) {
    float3 a = src.Sample(s, uv + texel * float2(-2, -2)).rgb, b = src.Sample(s, uv + texel * float2(0, -2)).rgb, c = src.Sample(s, uv + texel * float2(2, -2)).rgb;
    float3 d = src.Sample(s, uv + texel * float2(-1, -1)).rgb, e = src.Sample(s, uv + texel * float2(1, -1)).rgb;
    float3 f = src.Sample(s, uv + texel * float2(-2, 0)).rgb, g = src.Sample(s, uv).rgb, h = src.Sample(s, uv + texel * float2(2, 0)).rgb;
    float3 i = src.Sample(s, uv + texel * float2(-1, 1)).rgb, j = src.Sample(s, uv + texel * float2(1, 1)).rgb;
    float3 k = src.Sample(s, uv + texel * float2(-2, 2)).rgb, l = src.Sample(s, uv + texel * float2(0, 2)).rgb, m = src.Sample(s, uv + texel * float2(2, 2)).rgb;
    float3 g0 = KarisTicketPassMt((a + b + f + g) * 0.25), g1 = KarisTicketPassMt((b + c + g + h) * 0.25), g2 = KarisTicketPassMt((f + g + k + l) * 0.25), g3 = KarisTicketPassMt((g + h + l + m) * 0.25), g4 = KarisTicketPassMt((d + e + i + j) * 0.25);
    return g0 * 0.125 + g1 * 0.125 + g2 * 0.125 + g3 * 0.125 + g4 * 0.5;
}
float3 UpTicketPassMt(Texture2D src, SamplerState s, float2 uv, float2 texel, float radius) {
    float4 o = texel.xyxy * float4(1, 1, -1, 0) * radius;
    float3 sum = src.Sample(s, uv - o.xy).rgb + 2 * src.Sample(s, uv - o.wy).rgb + src.Sample(s, uv + o.zy).rgb;
    sum += 2 * src.Sample(s, uv - o.xw).rgb + 4 * src.Sample(s, uv).rgb + 2 * src.Sample(s, uv + o.xw).rgb;
    sum += src.Sample(s, uv - o.zy).rgb + 2 * src.Sample(s, uv + o.wy).rgb + src.Sample(s, uv + o.xy).rgb;
    return sum * (1.0 / 16.0) * 1.02;
}

static const float3 kSsaoKernelBonePass[32] = {
    float3(0.07996, 0.03651, 0.04768),
    float3(0.04521, -0.02156, 0.08757),
    float3(0.07170, 0.04786, 0.05731),
    float3(-0.09465, 0.03197, 0.04079),
    float3(0.05836, -0.06669, 0.07181),
    float3(0.08773, -0.01160, 0.08394),
    float3(0.09397, 0.09140, 0.01204),
    float3(0.06986, 0.07591, 0.09912),
    float3(0.10116, -0.06539, 0.09952),
    float3(-0.05393, -0.12659, 0.10185),
    float3(-0.16447, 0.07778, 0.04692),
    float3(-0.15028, 0.14118, 0.00810),
    float3(0.12878, -0.10282, 0.15548),
    float3(0.10840, 0.15395, 0.16223),
    float3(0.14760, 0.21652, 0.07392),
    float3(-0.19089, 0.21874, 0.06610),
    float3(-0.16710, 0.27459, 0.04797),
    float3(0.17321, 0.30589, 0.04182),
    float3(0.25628, -0.16052, 0.23790),
    float3(-0.30019, -0.24091, 0.16117),
    float3(-0.23338, 0.24890, 0.29579),
    float3(-0.27564, -0.04951, 0.39915),
    float3(-0.50531, -0.09680, 0.10645),
    float3(0.34297, -0.19469, 0.40451),
    float3(-0.38258, 0.20630, 0.42262),
    float3(-0.37007, 0.40326, 0.34934),
    float3(0.01659, -0.61709, 0.31743),
    float3(-0.14171, 0.21945, 0.69313),
    float3(0.37991, 0.03076, 0.69090),
    float3(0.48664, 0.60053, 0.32671),
    float3(0.74262, -0.46922, 0.14918),
    float3(-0.19481, 0.01305, 0.92423)
};
float SsaoBonePass(float2 uv, float3 viewPos, float3 viewNrm, float2 noiseScale) {
    float3 rv = gNoise.Sample(gPointWrap, uv * noiseScale).xyz * 2.0 - 1.0;
    float3 t = normalize(rv - viewNrm * dot(rv, viewNrm));
    float3x3 tbn = float3x3(t, cross(viewNrm, t), viewNrm);
    float occ = 0.0;
    [unroll]
    for (int i = 0; i < 32; ++i) {
        float3 sp = viewPos + mul(kSsaoKernelBonePass[i], tbn) * 1.0;
        float4 pp = mul(gProj, float4(sp, 1.0));
        float2 suv = pp.xy / pp.w * float2(0.5, -0.5) + 0.5;
        float d = gLinearDepth.SampleLevel(gPointClamp, suv, 0);
        occ += (d <= sp.z - 0.025 ? 1.0 : 0.0) * smoothstep(0.0, 1.0, 0.5 / abs(viewPos.z - d));
    }
    return 1.0 - occ / 32.0;
}

struct LayerPassOut {
    float4 Albedo   : SV_Target0;
    float4 Normal   : SV_Target1;
    float4 Material : SV_Target2;
    float2 Velocity : SV_Target3;
};
float2 OctWrapLayerPass(float2 v) { return (1.0 - abs(v.yx)) * float2(v.x >= 0 ? 1 : -1, v.y >= 0 ? 1 : -1); }
float2 OctEncodeLayerPass(float3 n) {
    n /= (abs(n.x) + abs(n.y) + abs(n.z));
    n.xy = n.z >= 0 ? n.xy : OctWrapLayerPass(n.xy);
    return n.xy * 0.5 + 0.5;
}
LayerPassOut MainLayerPass(float4 pos : SV_Position, float3 nrm : NORMAL, float2 uv : TEXCOORD0, float4 curClip : TEXCOORD1, float4 prevClip : TEXCOORD2) {
    LayerPassOut o;
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(2.0, 4.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 1.05, albedo.a);
    o.Normal = float4(OctEncodeLayerPass(n), saturate(gRoughnessScale * 1.1), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.0, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
    return o;
}

float3 KarisReplicaPass(float3 c) { return c / (1.0 + dot(c, float3(0.2126, 0.7152, 0.0722))); }
float3 DownReplicaPass(Texture2D src, SamplerState s, float2 uv, float2 texel) {
    float3 a = src.Sample(s, uv + texel * float2(-2, -2)).rgb, b = src.Sample(s, uv + texel * float2(0, -2)).rgb, c = src.Sample(s, uv + texel * float2(2, -2)).rgb;
    float3 d = src.Sample(s, uv + texel * float2(-1, -1)).rgb, e = src.Sample(s, uv + texel * float2(1, -1)).rgb;
    float3 f = src.Sample(s, uv + texel * float2(-2, 0)).rgb, g = src.Sample(s, uv).rgb, h = src.Sample(s, uv + texel * float2(2, 0)).rgb;
    float3 i = src.Sample(s, uv + texel * float2(-1, 1)).rgb, j = src.Sample(s, uv + texel * float2(1, 1)).rgb;
    float3 k = src.Sample(s, uv + texel * float2(-2, 2)).rgb, l = src.Sample(s, uv + texel * float2(0, 2)).rgb, m = src.Sample(s, uv + texel * float2(2, 2)).rgb;
    float3 g0 = KarisReplicaPass((a + b + f + g) * 0.25), g1 = KarisReplicaPass((b + c + g + h) * 0.25), g2 = KarisReplicaPass((f + g + k + l) * 0.25), g3 = KarisReplicaPass((g + h + l + m) * 0.25), g4 = KarisReplicaPass((d + e + i + j) * 0.25);
    return g0 * 0.125 + g1 * 0.125 + g2 * 0.125 + g3 * 0.125 + g4 * 0.5;
}
float3 UpReplicaPass(Texture2D src, SamplerState s, float2 uv, float2 texel, float radius) {
    float4 o = texel.xyxy * float4(1, 1, -1, 0) * radius;
    float3 sum = src.Sample(s, uv - o.xy).rgb + 2 * src.Sample(s, uv - o.wy).rgb + src.Sample(s, uv + o.zy).rgb;
    sum += 2 * src.Sample(s, uv - o.xw).rgb + 4 * src.Sample(s, uv).rgb + 2 * src.Sample(s, uv + o.xw).rgb;
    sum += src.Sample(s, uv - o.zy).rgb + 2 * src.Sample(s, uv + o.wy).rgb + src.Sample(s, uv + o.xy).rgb;
    return sum * (1.0 / 16.0) * 1.02;
}

struct AnchorPassStableOut {
    float4 Albedo   : SV_Target0;
    float4 Normal   : SV_Target1;
    float4 Material : SV_Target2;
    float2 Velocity : SV_Target3;
};
float2 OctWrapAnchorPassStable(float2 v) { return (1.0 - abs(v.yx)) * float2(v.x >= 0 ? 1 : -1, v.y >= 0 ? 1 : -1); }
float2 OctEncodeAnchorPassStable(float3 n) {
    n /= (abs(n.x) + abs(n.y) + abs(n.z));
    n.xy = n.z >= 0 ? n.xy : OctWrapAnchorPassStable(n.xy);
    return n.xy * 0.5 + 0.5;
}
AnchorPassStableOut MainAnchorPassStable(float4 pos : SV_Position, float3 nrm : NORMAL, float2 uv : TEXCOORD0, float4 curClip : TEXCOORD1, float4 prevClip : TEXCOORD2) {
    AnchorPassStableOut o;
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(2.0, 2.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 1.05, albedo.a);
    o.Normal = float4(OctEncodeAnchorPassStable(n), saturate(gRoughnessScale * 1.1), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.25, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
    return o;
}

struct TilePassOut {
    float4 Albedo   : SV_Target0;
    float4 Normal   : SV_Target1;
    float4 Material : SV_Target2;
    float2 Velocity : SV_Target3;
};
float2 OctWrapTilePass(float2 v) { return (1.0 - abs(v.yx)) * float2(v.x >= 0 ? 1 : -1, v.y >= 0 ? 1 : -1); }
float2 OctEncodeTilePass(float3 n) {
    n /= (abs(n.x) + abs(n.y) + abs(n.z));
    n.xy = n.z >= 0 ? n.xy : OctWrapTilePass(n.xy);
    return n.xy * 0.5 + 0.5;
}
TilePassOut MainTilePass(float4 pos : SV_Position, float3 nrm : NORMAL, float2 uv : TEXCOORD0, float4 curClip : TEXCOORD1, float4 prevClip : TEXCOORD2) {
    TilePassOut o;
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(4.0, 2.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 0.98, albedo.a);
    o.Normal = float4(OctEncodeTilePass(n), saturate(gRoughnessScale * 1.1), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.0, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
    return o;
}

static const float2 kPoisson388A[48] = {
    float2(0.44120, -0.44756), float2(0.36038, 0.62075), float2(0.74048, 0.47466),
    float2(0.18107, -0.94317), float2(0.43774, -0.46416), float2(0.09799, 0.64636),
    float2(0.20448, 0.78276), float2(-0.26825, -0.77612), float2(-0.78396, -0.41302),
    float2(-0.00507, 0.90030), float2(-0.20614, 0.83448), float2(0.33430, -0.51666),
    float2(-0.15782, 0.36209), float2(0.27152, 0.39993), float2(-0.53947, 0.16435),
    float2(-0.21695, -0.07000), float2(-0.48678, -0.32875), float2(0.17866, 0.78697),
    float2(-0.57736, 0.71040), float2(0.39570, -0.55592), float2(-0.81410, -0.38444),
    float2(-0.21794, -0.13045), float2(0.63275, -0.73034), float2(-0.54744, -0.67274),
    float2(0.26851, -0.35481), float2(0.86202, 0.21956), float2(-0.02846, 0.95717),
    float2(-0.03850, -0.78413), float2(-0.24643, -0.31052), float2(-0.80329, 0.01986),
    float2(0.81355, -0.29366), float2(-0.35966, 0.50109), float2(-0.05281, -0.43721),
    float2(-0.24723, -0.28475), float2(0.55382, 0.67262), float2(0.30040, -0.58697),
    float2(0.92496, 0.10471), float2(-0.08857, 0.86998), float2(0.06221, 0.24079),
    float2(-0.06886, 0.58821), float2(-0.19526, -0.30147), float2(0.97393, 0.18027),
    float2(-0.29585, 0.89037), float2(0.25559, 0.34960), float2(-0.44209, 0.74197),
    float2(-0.64560, 0.52174), float2(-0.63613, 0.12341), float2(-0.30709, -0.06989)
};

