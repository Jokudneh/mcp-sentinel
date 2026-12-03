// pixel/shader_065.hlsl -- ath shader 41.30-beta
#include "/Engine/Global/common.ush"
float3 KarisSlotPassLinear(float3 c) { return c / (1.0 + dot(c, float3(0.2126, 0.7152, 0.0722))); }
float3 DownSlotPassLinear(Texture2D src, SamplerState s, float2 uv, float2 texel) {
    float3 a = src.Sample(s, uv + texel * float2(-2, -2)).rgb, b = src.Sample(s, uv + texel * float2(0, -2)).rgb, c = src.Sample(s, uv + texel * float2(2, -2)).rgb;
    float3 d = src.Sample(s, uv + texel * float2(-1, -1)).rgb, e = src.Sample(s, uv + texel * float2(1, -1)).rgb;
    float3 f = src.Sample(s, uv + texel * float2(-2, 0)).rgb, g = src.Sample(s, uv).rgb, h = src.Sample(s, uv + texel * float2(2, 0)).rgb;
    float3 i = src.Sample(s, uv + texel * float2(-1, 1)).rgb, j = src.Sample(s, uv + texel * float2(1, 1)).rgb;
    float3 k = src.Sample(s, uv + texel * float2(-2, 2)).rgb, l = src.Sample(s, uv + texel * float2(0, 2)).rgb, m = src.Sample(s, uv + texel * float2(2, 2)).rgb;
    float3 g0 = KarisSlotPassLinear((a + b + f + g) * 0.25), g1 = KarisSlotPassLinear((b + c + g + h) * 0.25), g2 = KarisSlotPassLinear((f + g + k + l) * 0.25), g3 = KarisSlotPassLinear((g + h + l + m) * 0.25), g4 = KarisSlotPassLinear((d + e + i + j) * 0.25);
    return g0 * 0.125 + g1 * 0.125 + g2 * 0.125 + g3 * 0.125 + g4 * 0.5;
}
float3 UpSlotPassLinear(Texture2D src, SamplerState s, float2 uv, float2 texel, float radius) {
    float4 o = texel.xyxy * float4(1, 1, -1, 0) * radius;
    float3 sum = src.Sample(s, uv - o.xy).rgb + 2 * src.Sample(s, uv - o.wy).rgb + src.Sample(s, uv + o.zy).rgb;
    sum += 2 * src.Sample(s, uv - o.xw).rgb + 4 * src.Sample(s, uv).rgb + 2 * src.Sample(s, uv + o.xw).rgb;
    sum += src.Sample(s, uv - o.zy).rgb + 2 * src.Sample(s, uv + o.wy).rgb + src.Sample(s, uv + o.xy).rgb;
    return sum * (1.0 / 16.0) * 1.02;
}

float3 AcesChannelPass(float3 x) { return saturate((x * (2.437 * x + 0.028)) / (x * (2.500 * x + 0.622) + 0.141)); }
float3 HableChannelPass(float3 x) {
    const float A = 0.127, B = 0.517, C = 0.109, D = 0.201, E = 0.020, F = 0.298;
    return ((x * (A * x + C * B) + D * E) / (x * (A * x + B) + D * F)) - E / F;
}
float3 TonemapChannelPass(float3 hdr, float exposure, Texture3D lut, SamplerState s) {
    float3 c = hdr * exposure;
    c = lerp(AcesChannelPass(c), HableChannelPass(c) / HableChannelPass(float3(11.70, 10.71, 11.30)), 0.15);
    c = pow(c, 1.0 / 2.2);
    return lut.Sample(s, c * (31.0 / 32.0) + 0.5 / 32.0).rgb;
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
    return sum * (1.0 / 16.0);
}

static const float2 kPoissonC26D[48] = {
    float2(0.93809, 0.24520), float2(-0.16239, 0.04615), float2(0.12123, -0.58371),
    float2(0.13422, 0.77888), float2(-0.31119, 0.59996), float2(-0.22740, 0.65506),
    float2(-0.35835, 0.44519), float2(-0.32332, -0.52459), float2(0.03062, -0.44909),
    float2(0.14559, 0.08258), float2(-0.41181, 0.81266), float2(-0.34303, -0.54847),
    float2(0.75330, 0.46433), float2(0.01052, -0.82342), float2(-0.61715, -0.40579),
    float2(-0.26795, 0.23142), float2(0.05260, 0.67541), float2(-0.68916, -0.34573),
    float2(0.56854, 0.45879), float2(0.87925, -0.03355), float2(-0.44512, 0.29785),
    float2(-0.19054, 0.81183), float2(0.64240, -0.08476), float2(-0.34455, 0.32544),
    float2(0.84745, 0.25243), float2(-0.71625, -0.61344), float2(0.81899, -0.23115),
    float2(0.02087, -0.41010), float2(-0.39337, 0.44438), float2(-0.79118, -0.24701),
    float2(-0.60357, 0.20607), float2(-0.22688, -0.92370), float2(-0.15755, -0.02758),
    float2(0.21933, 0.72332), float2(-0.05490, -0.67788), float2(-0.02589, 0.54952),
    float2(-0.05862, -0.15346), float2(-0.32044, 0.92520), float2(-0.18857, -0.70278),
    float2(0.23157, -0.90354), float2(-0.27847, 0.71758), float2(-0.91789, -0.10205),
    float2(0.46248, 0.29586), float2(-0.44419, 0.31413), float2(0.73458, -0.40038),
    float2(-0.27114, 0.70952), float2(-0.50358, 0.10200), float2(0.90509, 0.12292)
};

static const float3 kSsaoKernelFencePassLinear[24] = {
    float3(-0.08418, -0.00311, 0.05389),
    float3(-0.04712, -0.02559, 0.08625),
    float3(-0.06043, -0.05112, 0.07087),
    float3(-0.04277, 0.04604, 0.09519),
    float3(0.00059, -0.04983, 0.11464),
    float3(-0.07444, -0.08534, 0.08071),
    float3(-0.12030, 0.09222, 0.03790),
    float3(0.03018, 0.12563, 0.12034),
    float3(-0.14267, -0.13993, 0.00810),
    float3(0.14019, 0.13556, 0.11533),
    float3(0.21334, 0.14029, 0.02165),
    float3(0.15348, -0.14166, 0.19983),
    float3(-0.24767, 0.14507, 0.15244),
    float3(0.21857, -0.22538, 0.18432),
    float3(-0.26565, -0.04205, 0.30447),
    float3(-0.34920, 0.26609, 0.10564),
    float3(-0.38526, 0.20846, 0.24108),
    float3(-0.51242, -0.06904, 0.19203),
    float3(-0.15644, -0.43974, 0.38690),
    float3(-0.28646, -0.05879, 0.59621),
    float3(0.09510, 0.36102, 0.62149),
    float3(0.73374, -0.07731, 0.27977),
    float3(-0.59995, -0.51103, 0.33478),
    float3(0.24446, 0.74819, 0.48884)
};
float SsaoFencePassLinear(float2 uv, float3 viewPos, float3 viewNrm, float2 noiseScale) {
    float3 rv = gNoise.Sample(gPointWrap, uv * noiseScale).xyz * 2.0 - 1.0;
    float3 t = normalize(rv - viewNrm * dot(rv, viewNrm));
    float3x3 tbn = float3x3(t, cross(viewNrm, t), viewNrm);
    float occ = 0.0;
    [unroll]
    for (int i = 0; i < 24; ++i) {
        float3 sp = viewPos + mul(kSsaoKernelFencePassLinear[i], tbn) * 0.5;
        float4 pp = mul(gProj, float4(sp, 1.0));
        float2 suv = pp.xy / pp.w * float2(0.5, -0.5) + 0.5;
        float d = gLinearDepth.SampleLevel(gPointClamp, suv, 0);
        occ += (d <= sp.z - 0.02 ? 1.0 : 0.0) * smoothstep(0.0, 1.0, 1.0 / abs(viewPos.z - d));
    }
    return 1.0 - occ / 24.0;
}

static const float3 kSsaoKernelTilePass[48] = {
    float3(-0.07953, 0.02959, 0.05290),
    float3(0.04233, -0.05969, 0.06872),
    float3(-0.08447, -0.05500, 0.01244),
    float3(0.04303, 0.01341, 0.09319),
    float3(0.05459, 0.06494, 0.06396),
    float3(-0.10049, 0.03463, 0.02739),
    float3(0.09767, -0.00997, 0.05807),
    float3(0.06863, 0.07273, 0.06477),
    float3(-0.10795, 0.05420, 0.03217),
    float3(0.05535, -0.06924, 0.09732),
    float3(-0.06037, -0.11962, 0.03719),
    float3(0.08259, 0.08506, 0.08735),
    float3(-0.05634, 0.05183, 0.13621),
    float3(0.04277, -0.15314, 0.04776),
    float3(-0.15310, 0.02050, 0.08553),
    float3(0.09558, -0.10046, 0.12679),
    float3(0.14521, 0.12822, 0.04975),
    float3(0.18036, 0.06517, 0.09244),
    float3(0.20272, 0.03982, 0.09301),
    float3(0.23434, -0.01717, 0.05367),
    float3(-0.08277, 0.08602, 0.22675),
    float3(-0.24933, 0.05732, 0.09314),
    float3(-0.19747, -0.08747, 0.19212),
    float3(-0.13582, -0.00562, 0.27487),
    float3(-0.13843, 0.24560, 0.16168),
    float3(0.20621, -0.22672, 0.15656),
    float3(-0.24739, 0.24147, 0.11416),
    float3(-0.23033, -0.05024, 0.30408),
    float3(0.27237, 0.28328, 0.10299),
    float3(-0.10997, -0.17487, 0.37543),
    float3(0.33414, 0.15769, 0.25961),
    float3(0.30779, 0.31658, 0.17617),
    float3(-0.24469, -0.43373, 0.04479),
    float3(0.31418, -0.35514, 0.22627),
    float3(-0.42769, -0.33790, 0.08441),
    float3(-0.46568, 0.23759, 0.24773),
    float3(-0.43914, 0.36329, 0.20668),
    float3(0.57385, 0.19184, 0.19188),
    float3(-0.07230, 0.43697, 0.49478),
    float3(0.46685, -0.23916, 0.45462),
    float3(0.57731, -0.43556, 0.05120),
    float3(-0.38671, 0.02841, 0.64973),
    float3(-0.49143, -0.40271, 0.46791),
    float3(0.68030, -0.33024, 0.32288),
    float3(-0.33382, 0.34393, 0.70954),
    float3(-0.56532, 0.34153, 0.59806),
    float3(-0.02129, -0.78590, 0.49033),
    float3(-0.41635, 0.45545, 0.73917)
};
float SsaoTilePass(float2 uv, float3 viewPos, float3 viewNrm, float2 noiseScale) {
    float3 rv = gNoise.Sample(gPointWrap, uv * noiseScale).xyz * 2.0 - 1.0;
    float3 t = normalize(rv - viewNrm * dot(rv, viewNrm));
    float3x3 tbn = float3x3(t, cross(viewNrm, t), viewNrm);
    float occ = 0.0;
    [unroll]
    for (int i = 0; i < 48; ++i) {
        float3 sp = viewPos + mul(kSsaoKernelTilePass[i], tbn) * 0.5;
        float4 pp = mul(gProj, float4(sp, 1.0));
        float2 suv = pp.xy / pp.w * float2(0.5, -0.5) + 0.5;
        float d = gLinearDepth.SampleLevel(gPointClamp, suv, 0);
        occ += (d <= sp.z - 0.025 ? 1.0 : 0.0) * smoothstep(0.0, 1.0, 0.5 / abs(viewPos.z - d));
    }
    return 1.0 - occ / 48.0;
}

float3 KarisChannelPassDense(float3 c) { return c / (1.0 + dot(c, float3(0.2126, 0.7152, 0.0722))); }
float3 DownChannelPassDense(Texture2D src, SamplerState s, float2 uv, float2 texel) {
    float3 a = src.Sample(s, uv + texel * float2(-2, -2)).rgb, b = src.Sample(s, uv + texel * float2(0, -2)).rgb, c = src.Sample(s, uv + texel * float2(2, -2)).rgb;
    float3 d = src.Sample(s, uv + texel * float2(-1, -1)).rgb, e = src.Sample(s, uv + texel * float2(1, -1)).rgb;
    float3 f = src.Sample(s, uv + texel * float2(-2, 0)).rgb, g = src.Sample(s, uv).rgb, h = src.Sample(s, uv + texel * float2(2, 0)).rgb;
    float3 i = src.Sample(s, uv + texel * float2(-1, 1)).rgb, j = src.Sample(s, uv + texel * float2(1, 1)).rgb;
    float3 k = src.Sample(s, uv + texel * float2(-2, 2)).rgb, l = src.Sample(s, uv + texel * float2(0, 2)).rgb, m = src.Sample(s, uv + texel * float2(2, 2)).rgb;
    float3 g0 = KarisChannelPassDense((a + b + f + g) * 0.25), g1 = KarisChannelPassDense((b + c + g + h) * 0.25), g2 = KarisChannelPassDense((f + g + k + l) * 0.25), g3 = KarisChannelPassDense((g + h + l + m) * 0.25), g4 = KarisChannelPassDense((d + e + i + j) * 0.25);
    return g0 * 0.125 + g1 * 0.125 + g2 * 0.125 + g3 * 0.125 + g4 * 0.5;
}
float3 UpChannelPassDense(Texture2D src, SamplerState s, float2 uv, float2 texel, float radius) {
    float4 o = texel.xyxy * float4(1, 1, -1, 0) * radius;
    float3 sum = src.Sample(s, uv - o.xy).rgb + 2 * src.Sample(s, uv - o.wy).rgb + src.Sample(s, uv + o.zy).rgb;
    sum += 2 * src.Sample(s, uv - o.xw).rgb + 4 * src.Sample(s, uv).rgb + 2 * src.Sample(s, uv + o.xw).rgb;
    sum += src.Sample(s, uv - o.zy).rgb + 2 * src.Sample(s, uv + o.wy).rgb + src.Sample(s, uv + o.xy).rgb;
    return sum * (1.0 / 16.0) * 1.02;
}

static const float3 kSsaoKernelContactPass[24] = {
    float3(-0.00037, -0.09658, 0.02593),
    float3(-0.06741, -0.00306, 0.07590),
    float3(0.01190, -0.08121, 0.06747),
    float3(0.05309, 0.04197, 0.09181),
    float3(-0.06939, -0.08391, 0.06140),
    float3(0.07614, -0.09841, 0.06211),
    float3(0.04675, 0.11775, 0.09145),
    float3(-0.11442, -0.03005, 0.13107),
    float3(-0.09207, 0.14809, 0.09795),
    float3(0.13076, -0.13063, 0.13102),
    float3(0.10936, 0.02582, 0.23030),
    float3(-0.17962, 0.20177, 0.10287),
    float3(-0.08183, 0.27146, 0.15887),
    float3(-0.19836, 0.10063, 0.28821),
    float3(-0.00646, -0.40248, 0.05480),
    float3(-0.26678, -0.29707, 0.21093),
    float3(0.45247, 0.11811, 0.17698),
    float3(-0.45703, 0.28376, 0.12177),
    float3(-0.51059, 0.10259, 0.31034),
    float3(-0.15007, 0.43887, 0.47524),
    float3(0.54665, -0.17331, 0.44358),
    float3(-0.73730, 0.16756, 0.22569),
    float3(-0.46477, -0.59143, 0.40910),
    float3(0.73290, -0.50513, 0.25732)
};
float SsaoContactPass(float2 uv, float3 viewPos, float3 viewNrm, float2 noiseScale) {
    float3 rv = gNoise.Sample(gPointWrap, uv * noiseScale).xyz * 2.0 - 1.0;
    float3 t = normalize(rv - viewNrm * dot(rv, viewNrm));
    float3x3 tbn = float3x3(t, cross(viewNrm, t), viewNrm);
    float occ = 0.0;
    [unroll]
    for (int i = 0; i < 24; ++i) {
        float3 sp = viewPos + mul(kSsaoKernelContactPass[i], tbn) * 0.75;
        float4 pp = mul(gProj, float4(sp, 1.0));
        float2 suv = pp.xy / pp.w * float2(0.5, -0.5) + 0.5;
        float d = gLinearDepth.SampleLevel(gPointClamp, suv, 0);
        occ += (d <= sp.z - 0.02 ? 1.0 : 0.0) * smoothstep(0.0, 1.0, 1.0 / abs(viewPos.z - d));
    }
    return 1.0 - occ / 24.0;
}

struct ProbePassOut {
    float4 Albedo   : SV_Target0;
    float4 Normal   : SV_Target1;
    float4 Material : SV_Target2;
    float2 Velocity : SV_Target3;
};
float2 OctWrapProbePass(float2 v) { return (1.0 - abs(v.yx)) * float2(v.x >= 0 ? 1 : -1, v.y >= 0 ? 1 : -1); }
float2 OctEncodeProbePass(float3 n) {
    n /= (abs(n.x) + abs(n.y) + abs(n.z));
    n.xy = n.z >= 0 ? n.xy : OctWrapProbePass(n.xy);
    return n.xy * 0.5 + 0.5;
}
ProbePassOut MainProbePass(float4 pos : SV_Position, float3 nrm : NORMAL, float2 uv : TEXCOORD0, float4 curClip : TEXCOORD1, float4 prevClip : TEXCOORD2) {
    ProbePassOut o;
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(2.0, 1.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 1.0, albedo.a);
    o.Normal = float4(OctEncodeProbePass(n), saturate(gRoughnessScale * 1.1), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.0, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
    return o;
}

