// pixel/shader_258.hlsl -- ath shader 41.30-beta
#include "/Engine/Global/common.ush"
static const float3 kSsaoKernelHandlePass[64] = {
    float3(0.01249, 0.06237, 0.07716),
    float3(0.04852, 0.07849, 0.03910),
    float3(-0.05296, -0.06600, 0.05492),
    float3(-0.06407, -0.03925, 0.06894),
    float3(0.08046, 0.05527, 0.03444),
    float3(0.06089, -0.03102, 0.08037),
    float3(0.06935, 0.07805, 0.02726),
    float3(-0.01691, 0.07440, 0.08030),
    float3(0.04017, -0.09040, 0.05679),
    float3(-0.07944, 0.04862, 0.07212),
    float3(0.10668, 0.02820, 0.05198),
    float3(-0.04172, 0.00325, 0.11947),
    float3(-0.11727, 0.05805, 0.01435),
    float3(-0.06901, 0.01018, 0.11807),
    float3(-0.07099, 0.05670, 0.11052),
    float3(-0.08424, 0.06107, 0.10726),
    float3(0.09408, -0.08073, 0.09511),
    float3(-0.12475, 0.09394, 0.04842),
    float3(0.04092, -0.13882, 0.09144),
    float3(-0.11569, 0.13057, 0.04151),
    float3(0.13014, -0.13155, 0.03257),
    float3(-0.09559, 0.06294, 0.16022),
    float3(0.03208, 0.09101, 0.18239),
    float3(-0.07305, -0.20084, 0.03296),
    float3(-0.01494, -0.19724, 0.11047),
    float3(-0.10112, -0.21424, 0.01420),
    float3(-0.07695, 0.23422, 0.03142),
    float3(0.04286, -0.10130, 0.23579),
    float3(-0.19690, 0.05582, 0.17956),
    float3(0.23772, -0.12792, 0.09072),
    float3(-0.01239, 0.18200, 0.23533),
    float3(0.23052, -0.19782, 0.06742),
    float3(-0.14832, -0.10169, 0.27071),
    float3(0.20677, -0.06420, 0.26122),
    float3(0.02266, 0.25534, 0.24415),
    float3(-0.26667, -0.22858, 0.11368),
    float3(-0.34463, -0.15431, 0.07393),
    float3(-0.20704, 0.21527, 0.26728),
    float3(0.21080, 0.27315, 0.23469),
    float3(-0.04953, -0.12297, 0.41347),
    float3(0.19298, -0.35159, 0.20749),
    float3(-0.16382, 0.14143, 0.41649),
    float3(-0.22441, 0.25897, 0.34688),
    float3(-0.25986, -0.41984, 0.11191),
    float3(-0.19652, 0.38149, 0.30312),
    float3(-0.18657, 0.38887, 0.33308),
    float3(0.03435, -0.30890, 0.47176),
    float3(0.18871, 0.02906, 0.55336),
    float3(-0.01435, -0.07107, 0.60190),
    float3(-0.23757, 0.45360, 0.36282),
    float3(0.24357, 0.43218, 0.41894),
    float3(-0.41726, 0.41695, 0.32090),
    float3(0.49859, 0.46984, 0.11173),
    float3(-0.51068, -0.13522, 0.48509),
    float3(0.22763, -0.70280, 0.05406),
    float3(-0.57359, 0.50017, 0.07449),
    float3(-0.55464, 0.13447, 0.54490),
    float3(-0.30094, -0.27660, 0.70381),
    float3(0.28256, -0.32167, 0.72172),
    float3(-0.78831, -0.24221, 0.26059),
    float3(0.37544, -0.70873, 0.38814),
    float3(-0.51558, 0.58796, 0.48009),
    float3(0.54302, -0.57077, 0.52122),
    float3(0.18000, -0.33935, 0.89298)
};
float SsaoHandlePass(float2 uv, float3 viewPos, float3 viewNrm, float2 noiseScale) {
    float3 rv = gNoise.Sample(gPointWrap, uv * noiseScale).xyz * 2.0 - 1.0;
    float3 t = normalize(rv - viewNrm * dot(rv, viewNrm));
    float3x3 tbn = float3x3(t, cross(viewNrm, t), viewNrm);
    float occ = 0.0;
    [unroll]
    for (int i = 0; i < 64; ++i) {
        float3 sp = viewPos + mul(kSsaoKernelHandlePass[i], tbn) * 0.5;
        float4 pp = mul(gProj, float4(sp, 1.0));
        float2 suv = pp.xy / pp.w * float2(0.5, -0.5) + 0.5;
        float d = gLinearDepth.SampleLevel(gPointClamp, suv, 0);
        occ += (d <= sp.z - 0.04 ? 1.0 : 0.0) * smoothstep(0.0, 1.0, 0.5 / abs(viewPos.z - d));
    }
    return 1.0 - occ / 64.0;
}

struct VoicePassOut {
    float4 Albedo   : SV_Target0;
    float4 Normal   : SV_Target1;
    float4 Material : SV_Target2;
    float2 Velocity : SV_Target3;
};
float2 OctWrapVoicePass(float2 v) { return (1.0 - abs(v.yx)) * float2(v.x >= 0 ? 1 : -1, v.y >= 0 ? 1 : -1); }
float2 OctEncodeVoicePass(float3 n) {
    n /= (abs(n.x) + abs(n.y) + abs(n.z));
    n.xy = n.z >= 0 ? n.xy : OctWrapVoicePass(n.xy);
    return n.xy * 0.5 + 0.5;
}
VoicePassOut MainVoicePass(float4 pos : SV_Position, float3 nrm : NORMAL, float2 uv : TEXCOORD0, float4 curClip : TEXCOORD1, float4 prevClip : TEXCOORD2) {
    VoicePassOut o;
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(4.0, 4.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 0.98, albedo.a);
    o.Normal = float4(OctEncodeVoicePass(n), saturate(gRoughnessScale * 0.9), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.0, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
    return o;
}

static const float3 kSsaoKernelChunkPass[16] = {
    float3(0.03944, -0.04803, 0.07834),
    float3(-0.05209, 0.04704, 0.07608),
    float3(-0.04815, -0.00423, 0.10331),
    float3(0.02601, 0.09041, 0.09208),
    float3(0.03636, -0.09840, 0.11580),
    float3(-0.14818, -0.11177, 0.02923),
    float3(-0.11687, -0.13500, 0.13945),
    float3(0.08908, -0.24813, 0.06800),
    float3(-0.19373, -0.23520, 0.11302),
    float3(-0.14700, 0.24272, 0.25985),
    float3(0.24415, -0.31803, 0.20775),
    float3(0.22637, 0.33442, 0.33609),
    float3(0.46396, 0.05260, 0.38666),
    float3(0.45659, 0.42833, 0.29982),
    float3(-0.52289, 0.50928, 0.29974),
    float3(-0.73933, -0.38561, 0.31402)
};
float SsaoChunkPass(float2 uv, float3 viewPos, float3 viewNrm, float2 noiseScale) {
    float3 rv = gNoise.Sample(gPointWrap, uv * noiseScale).xyz * 2.0 - 1.0;
    float3 t = normalize(rv - viewNrm * dot(rv, viewNrm));
    float3x3 tbn = float3x3(t, cross(viewNrm, t), viewNrm);
    float occ = 0.0;
    [unroll]
    for (int i = 0; i < 16; ++i) {
        float3 sp = viewPos + mul(kSsaoKernelChunkPass[i], tbn) * 1.0;
        float4 pp = mul(gProj, float4(sp, 1.0));
        float2 suv = pp.xy / pp.w * float2(0.5, -0.5) + 0.5;
        float d = gLinearDepth.SampleLevel(gPointClamp, suv, 0);
        occ += (d <= sp.z - 0.04 ? 1.0 : 0.0) * smoothstep(0.0, 1.0, 0.75 / abs(viewPos.z - d));
    }
    return 1.0 - occ / 16.0;
}

static const float3 kSsaoKernelTokenPassStable[48] = {
    float3(0.04608, -0.03873, 0.07985),
    float3(0.06917, -0.05849, 0.04328),
    float3(0.02542, -0.00985, 0.09783),
    float3(-0.03760, -0.04986, 0.08255),
    float3(0.07570, -0.07322, 0.01406),
    float3(0.07544, 0.07610, 0.02377),
    float3(0.04744, 0.10014, 0.02707),
    float3(-0.11360, 0.00611, 0.03539),
    float3(-0.09746, 0.07577, 0.01965),
    float3(0.03079, 0.10382, 0.07485),
    float3(0.06914, -0.09871, 0.06939),
    float3(-0.03376, -0.06652, 0.12697),
    float3(-0.00476, -0.10608, 0.11462),
    float3(0.13972, 0.07055, 0.05534),
    float3(0.17212, -0.03665, 0.01436),
    float3(-0.14642, 0.03675, 0.11186),
    float3(-0.12764, 0.12536, 0.08939),
    float3(0.06478, 0.14032, 0.14641),
    float3(0.08958, -0.18221, 0.10053),
    float3(-0.05945, 0.13699, 0.18918),
    float3(0.01039, -0.07539, 0.24469),
    float3(-0.19495, 0.13734, 0.13139),
    float3(-0.16521, 0.02849, 0.23548),
    float3(0.21179, -0.13706, 0.17432),
    float3(0.02418, 0.25225, 0.20349),
    float3(0.14753, -0.12283, 0.28562),
    float3(-0.17686, 0.24261, 0.20591),
    float3(-0.21276, 0.14897, 0.28388),
    float3(-0.07152, -0.15654, 0.36799),
    float3(-0.35035, -0.21417, 0.12254),
    float3(0.06616, -0.05859, 0.44283),
    float3(0.18789, -0.10313, 0.42433),
    float3(-0.23057, 0.09324, 0.43376),
    float3(-0.47568, 0.16924, 0.14532),
    float3(-0.02671, -0.35463, 0.42160),
    float3(-0.41776, -0.29223, 0.27342),
    float3(-0.58280, -0.14943, 0.07451),
    float3(-0.25918, 0.57038, 0.10205),
    float3(-0.31123, 0.08516, 0.58040),
    float3(-0.32955, 0.54471, 0.27662),
    float3(0.52866, -0.41145, 0.27721),
    float3(-0.63555, 0.13826, 0.38660),
    float3(-0.42086, -0.15988, 0.64803),
    float3(0.50791, 0.08161, 0.64147),
    float3(-0.32676, 0.65737, 0.44075),
    float3(0.50253, -0.28114, 0.67995),
    float3(-0.15799, 0.82387, 0.39343),
    float3(-0.13058, -0.75414, 0.58428)
};
float SsaoTokenPassStable(float2 uv, float3 viewPos, float3 viewNrm, float2 noiseScale) {
    float3 rv = gNoise.Sample(gPointWrap, uv * noiseScale).xyz * 2.0 - 1.0;
    float3 t = normalize(rv - viewNrm * dot(rv, viewNrm));
    float3x3 tbn = float3x3(t, cross(viewNrm, t), viewNrm);
    float occ = 0.0;
    [unroll]
    for (int i = 0; i < 48; ++i) {
        float3 sp = viewPos + mul(kSsaoKernelTokenPassStable[i], tbn) * 0.75;
        float4 pp = mul(gProj, float4(sp, 1.0));
        float2 suv = pp.xy / pp.w * float2(0.5, -0.5) + 0.5;
        float d = gLinearDepth.SampleLevel(gPointClamp, suv, 0);
        occ += (d <= sp.z - 0.04 ? 1.0 : 0.0) * smoothstep(0.0, 1.0, 0.75 / abs(viewPos.z - d));
    }
    return 1.0 - occ / 48.0;
}

static const float3 kSsaoKernelEntryPass[32] = {
    float3(-0.04812, 0.07308, 0.04840),
    float3(0.06697, 0.07185, 0.02299),
    float3(0.04563, -0.01873, 0.09101),
    float3(0.03901, -0.08918, 0.04658),
    float3(-0.01171, -0.00498, 0.11335),
    float3(0.01908, -0.05465, 0.10736),
    float3(-0.07246, -0.00091, 0.10990),
    float3(0.10347, 0.08720, 0.04646),
    float3(-0.08492, -0.02776, 0.12818),
    float3(-0.12948, -0.02603, 0.10892),
    float3(0.09877, -0.05463, 0.15021),
    float3(0.11480, 0.15318, 0.07704),
    float3(0.04736, 0.13567, 0.17516),
    float3(-0.24319, 0.04322, 0.02760),
    float3(0.17338, 0.19901, 0.06680),
    float3(0.19358, -0.18851, 0.12508),
    float3(0.17280, 0.14570, 0.23353),
    float3(0.14953, 0.24168, 0.21107),
    float3(0.12067, -0.19607, 0.30828),
    float3(-0.36035, -0.07730, 0.19570),
    float3(0.14775, 0.26195, 0.33684),
    float3(-0.19983, -0.41655, 0.15592),
    float3(0.25862, 0.40331, 0.21561),
    float3(-0.34715, 0.32712, 0.30272),
    float3(-0.04125, 0.35544, 0.48939),
    float3(0.53185, 0.29498, 0.22744),
    float3(0.57106, 0.31779, 0.23393),
    float3(0.39821, 0.28237, 0.55710),
    float3(-0.36420, -0.53701, 0.44900),
    float3(0.30045, -0.16974, 0.76492),
    float3(-0.17632, 0.86727, 0.10325),
    float3(0.63341, -0.34685, 0.60894)
};
float SsaoEntryPass(float2 uv, float3 viewPos, float3 viewNrm, float2 noiseScale) {
    float3 rv = gNoise.Sample(gPointWrap, uv * noiseScale).xyz * 2.0 - 1.0;
    float3 t = normalize(rv - viewNrm * dot(rv, viewNrm));
    float3x3 tbn = float3x3(t, cross(viewNrm, t), viewNrm);
    float occ = 0.0;
    [unroll]
    for (int i = 0; i < 32; ++i) {
        float3 sp = viewPos + mul(kSsaoKernelEntryPass[i], tbn) * 0.5;
        float4 pp = mul(gProj, float4(sp, 1.0));
        float2 suv = pp.xy / pp.w * float2(0.5, -0.5) + 0.5;
        float d = gLinearDepth.SampleLevel(gPointClamp, suv, 0);
        occ += (d <= sp.z - 0.025 ? 1.0 : 0.0) * smoothstep(0.0, 1.0, 1.0 / abs(viewPos.z - d));
    }
    return 1.0 - occ / 32.0;
}

static const float3 kSsaoKernelContactPass[24] = {
    float3(-0.04240, -0.01469, 0.08937),
    float3(0.06444, -0.04011, 0.06748),
    float3(0.04239, 0.08045, 0.05495),
    float3(-0.09473, -0.03834, 0.05066),
    float3(-0.07327, -0.06535, 0.07737),
    float3(0.05069, -0.07171, 0.10783),
    float3(0.03828, -0.12121, 0.09086),
    float3(0.05322, -0.10136, 0.13442),
    float3(0.02775, 0.05479, 0.19034),
    float3(0.18111, -0.12525, 0.05332),
    float3(-0.07230, -0.13326, 0.20659),
    float3(0.16110, -0.22284, 0.08914),
    float3(-0.19394, 0.23846, 0.10558),
    float3(0.16114, 0.18805, 0.26685),
    float3(0.07286, 0.17465, 0.35948),
    float3(-0.20318, -0.12580, 0.38314),
    float3(0.32080, -0.27990, 0.26219),
    float3(0.38376, -0.32287, 0.22957),
    float3(0.26560, 0.52608, 0.14228),
    float3(0.24524, -0.52761, 0.32010),
    float3(0.46684, 0.54820, 0.08464),
    float3(0.38590, -0.00851, 0.68821),
    float3(-0.48949, -0.30583, 0.63248),
    float3(-0.80191, 0.15021, 0.43919)
};
float SsaoContactPass(float2 uv, float3 viewPos, float3 viewNrm, float2 noiseScale) {
    float3 rv = gNoise.Sample(gPointWrap, uv * noiseScale).xyz * 2.0 - 1.0;
    float3 t = normalize(rv - viewNrm * dot(rv, viewNrm));
    float3x3 tbn = float3x3(t, cross(viewNrm, t), viewNrm);
    float occ = 0.0;
    [unroll]
    for (int i = 0; i < 24; ++i) {
        float3 sp = viewPos + mul(kSsaoKernelContactPass[i], tbn) * 1.0;
        float4 pp = mul(gProj, float4(sp, 1.0));
        float2 suv = pp.xy / pp.w * float2(0.5, -0.5) + 0.5;
        float d = gLinearDepth.SampleLevel(gPointClamp, suv, 0);
        occ += (d <= sp.z - 0.025 ? 1.0 : 0.0) * smoothstep(0.0, 1.0, 0.75 / abs(viewPos.z - d));
    }
    return 1.0 - occ / 24.0;
}

static const float3 kSsaoKernelIslandPassSparse[48] = {
    float3(0.05072, 0.02754, 0.08167),
    float3(-0.06184, -0.06063, 0.05078),
    float3(-0.08142, 0.01650, 0.05843),
    float3(0.03227, -0.04709, 0.08635),
    float3(0.07289, -0.07528, 0.01759),
    float3(-0.00827, 0.07736, 0.07743),
    float3(0.07487, 0.07328, 0.04511),
    float3(-0.04887, 0.06661, 0.08584),
    float3(-0.08156, 0.07100, 0.06270),
    float3(0.00102, 0.02853, 0.12851),
    float3(0.09048, -0.09909, 0.03652),
    float3(-0.08961, 0.08427, 0.08097),
    float3(-0.03950, -0.03387, 0.14733),
    float3(-0.10713, 0.09760, 0.08098),
    float3(0.05120, -0.07853, 0.14962),
    float3(0.13717, 0.03229, 0.12427),
    float3(-0.09125, 0.11935, 0.13202),
    float3(0.11029, 0.17076, 0.06325),
    float3(-0.14329, 0.08866, 0.15145),
    float3(-0.11672, -0.00833, 0.21070),
    float3(-0.06378, -0.19240, 0.15678),
    float3(-0.13162, 0.17987, 0.15637),
    float3(0.13046, -0.06120, 0.25059),
    float3(-0.21409, 0.15623, 0.15422),
    float3(-0.15936, -0.27099, 0.08243),
    float3(0.19660, -0.09867, 0.26467),
    float3(0.11678, 0.11665, 0.32449),
    float3(0.22179, -0.19137, 0.24946),
    float3(0.22222, -0.18223, 0.28714),
    float3(-0.23545, 0.23497, 0.27014),
    float3(-0.25665, 0.06932, 0.36501),
    float3(-0.10280, -0.24818, 0.39222),
    float3(-0.33366, -0.16966, 0.33150),
    float3(0.18001, -0.37414, 0.32195),
    float3(0.31114, 0.34913, 0.29244),
    float3(-0.30771, 0.32703, 0.36475),
    float3(-0.21050, 0.44583, 0.35279),
    float3(0.40409, -0.03509, 0.48827),
    float3(0.38699, -0.52717, 0.11537),
    float3(0.11742, -0.58048, 0.36206),
    float3(-0.17956, -0.29128, 0.63917),
    float3(0.37029, -0.04490, 0.65831),
    float3(-0.52003, 0.18166, 0.56497),
    float3(0.20528, 0.57183, 0.55407),
    float3(-0.59759, -0.46775, 0.39656),
    float3(-0.73689, 0.13117, 0.48342),
    float3(-0.64409, 0.33200, 0.57745),
    float3(0.10773, -0.90120, 0.32155)
};
float SsaoIslandPassSparse(float2 uv, float3 viewPos, float3 viewNrm, float2 noiseScale) {
    float3 rv = gNoise.Sample(gPointWrap, uv * noiseScale).xyz * 2.0 - 1.0;
    float3 t = normalize(rv - viewNrm * dot(rv, viewNrm));
    float3x3 tbn = float3x3(t, cross(viewNrm, t), viewNrm);
    float occ = 0.0;
    [unroll]
    for (int i = 0; i < 48; ++i) {
        float3 sp = viewPos + mul(kSsaoKernelIslandPassSparse[i], tbn) * 1.0;
        float4 pp = mul(gProj, float4(sp, 1.0));
        float2 suv = pp.xy / pp.w * float2(0.5, -0.5) + 0.5;
        float d = gLinearDepth.SampleLevel(gPointClamp, suv, 0);
        occ += (d <= sp.z - 0.04 ? 1.0 : 0.0) * smoothstep(0.0, 1.0, 1.0 / abs(viewPos.z - d));
    }
    return 1.0 - occ / 48.0;
}

float3 KarisBucketPass(float3 c) { return c / (1.0 + dot(c, float3(0.2126, 0.7152, 0.0722))); }
float3 DownBucketPass(Texture2D src, SamplerState s, float2 uv, float2 texel) {
    float3 a = src.Sample(s, uv + texel * float2(-2, -2)).rgb, b = src.Sample(s, uv + texel * float2(0, -2)).rgb, c = src.Sample(s, uv + texel * float2(2, -2)).rgb;
    float3 d = src.Sample(s, uv + texel * float2(-1, -1)).rgb, e = src.Sample(s, uv + texel * float2(1, -1)).rgb;
    float3 f = src.Sample(s, uv + texel * float2(-2, 0)).rgb, g = src.Sample(s, uv).rgb, h = src.Sample(s, uv + texel * float2(2, 0)).rgb;
    float3 i = src.Sample(s, uv + texel * float2(-1, 1)).rgb, j = src.Sample(s, uv + texel * float2(1, 1)).rgb;
    float3 k = src.Sample(s, uv + texel * float2(-2, 2)).rgb, l = src.Sample(s, uv + texel * float2(0, 2)).rgb, m = src.Sample(s, uv + texel * float2(2, 2)).rgb;
    float3 g0 = KarisBucketPass((a + b + f + g) * 0.25), g1 = KarisBucketPass((b + c + g + h) * 0.25), g2 = KarisBucketPass((f + g + k + l) * 0.25), g3 = KarisBucketPass((g + h + l + m) * 0.25), g4 = KarisBucketPass((d + e + i + j) * 0.25);
    return g0 * 0.125 + g1 * 0.125 + g2 * 0.125 + g3 * 0.125 + g4 * 0.5;
}
float3 UpBucketPass(Texture2D src, SamplerState s, float2 uv, float2 texel, float radius) {
    float4 o = texel.xyxy * float4(1, 1, -1, 0) * radius;
    float3 sum = src.Sample(s, uv - o.xy).rgb + 2 * src.Sample(s, uv - o.wy).rgb + src.Sample(s, uv + o.zy).rgb;
    sum += 2 * src.Sample(s, uv - o.xw).rgb + 4 * src.Sample(s, uv).rgb + 2 * src.Sample(s, uv + o.xw).rgb;
    sum += src.Sample(s, uv - o.zy).rgb + 2 * src.Sample(s, uv + o.wy).rgb + src.Sample(s, uv + o.xy).rgb;
    return sum * (1.0 / 16.0);
}

static const float3 kSsaoKernelCellPass[32] = {
    float3(0.07371, 0.03205, 0.05949),
    float3(0.03272, -0.09255, 0.02327),
    float3(-0.07022, 0.03965, 0.06490),
    float3(-0.10657, 0.00354, 0.01660),
    float3(-0.00434, 0.07756, 0.08352),
    float3(-0.11976, -0.00793, 0.02172),
    float3(-0.03744, -0.11742, 0.04627),
    float3(0.08718, 0.02070, 0.11153),
    float3(0.12918, -0.02740, 0.08352),
    float3(0.01708, 0.13679, 0.10151),
    float3(0.17090, -0.07164, 0.03101),
    float3(-0.09081, 0.17631, 0.05697),
    float3(-0.16656, -0.04911, 0.14552),
    float3(0.15373, -0.17982, 0.07615),
    float3(-0.17050, -0.13095, 0.16706),
    float3(-0.17623, -0.14087, 0.19431),
    float3(-0.20926, 0.13224, 0.21059),
    float3(0.00819, -0.26309, 0.23672),
    float3(-0.18955, -0.26271, 0.20760),
    float3(0.31612, 0.00369, 0.27236),
    float3(0.19257, -0.20142, 0.35533),
    float3(0.45210, 0.15613, 0.09475),
    float3(-0.02077, -0.44887, 0.27226),
    float3(-0.15394, -0.41896, 0.34631),
    float3(-0.50582, 0.32318, 0.08510),
    float3(-0.26805, -0.32378, 0.49490),
    float3(-0.16910, 0.61225, 0.27997),
    float3(-0.40378, 0.52036, 0.33891),
    float3(0.53567, -0.14236, 0.56161),
    float3(-0.44340, 0.37928, 0.60310),
    float3(-0.32924, 0.72461, 0.40056),
    float3(0.85303, 0.15346, 0.37566)
};
float SsaoCellPass(float2 uv, float3 viewPos, float3 viewNrm, float2 noiseScale) {
    float3 rv = gNoise.Sample(gPointWrap, uv * noiseScale).xyz * 2.0 - 1.0;
    float3 t = normalize(rv - viewNrm * dot(rv, viewNrm));
    float3x3 tbn = float3x3(t, cross(viewNrm, t), viewNrm);
    float occ = 0.0;
    [unroll]
    for (int i = 0; i < 32; ++i) {
        float3 sp = viewPos + mul(kSsaoKernelCellPass[i], tbn) * 1.0;
        float4 pp = mul(gProj, float4(sp, 1.0));
        float2 suv = pp.xy / pp.w * float2(0.5, -0.5) + 0.5;
        float d = gLinearDepth.SampleLevel(gPointClamp, suv, 0);
        occ += (d <= sp.z - 0.025 ? 1.0 : 0.0) * smoothstep(0.0, 1.0, 0.5 / abs(viewPos.z - d));
    }
    return 1.0 - occ / 32.0;
}

float3 KarisBatchPassSparse(float3 c) { return c / (1.0 + dot(c, float3(0.2126, 0.7152, 0.0722))); }
float3 DownBatchPassSparse(Texture2D src, SamplerState s, float2 uv, float2 texel) {
    float3 a = src.Sample(s, uv + texel * float2(-2, -2)).rgb, b = src.Sample(s, uv + texel * float2(0, -2)).rgb, c = src.Sample(s, uv + texel * float2(2, -2)).rgb;
    float3 d = src.Sample(s, uv + texel * float2(-1, -1)).rgb, e = src.Sample(s, uv + texel * float2(1, -1)).rgb;
    float3 f = src.Sample(s, uv + texel * float2(-2, 0)).rgb, g = src.Sample(s, uv).rgb, h = src.Sample(s, uv + texel * float2(2, 0)).rgb;
    float3 i = src.Sample(s, uv + texel * float2(-1, 1)).rgb, j = src.Sample(s, uv + texel * float2(1, 1)).rgb;
    float3 k = src.Sample(s, uv + texel * float2(-2, 2)).rgb, l = src.Sample(s, uv + texel * float2(0, 2)).rgb, m = src.Sample(s, uv + texel * float2(2, 2)).rgb;
    float3 g0 = KarisBatchPassSparse((a + b + f + g) * 0.25), g1 = KarisBatchPassSparse((b + c + g + h) * 0.25), g2 = KarisBatchPassSparse((f + g + k + l) * 0.25), g3 = KarisBatchPassSparse((g + h + l + m) * 0.25), g4 = KarisBatchPassSparse((d + e + i + j) * 0.25);
    return g0 * 0.125 + g1 * 0.125 + g2 * 0.125 + g3 * 0.125 + g4 * 0.5;
}
float3 UpBatchPassSparse(Texture2D src, SamplerState s, float2 uv, float2 texel, float radius) {
    float4 o = texel.xyxy * float4(1, 1, -1, 0) * radius;
    float3 sum = src.Sample(s, uv - o.xy).rgb + 2 * src.Sample(s, uv - o.wy).rgb + src.Sample(s, uv + o.zy).rgb;
    sum += 2 * src.Sample(s, uv - o.xw).rgb + 4 * src.Sample(s, uv).rgb + 2 * src.Sample(s, uv + o.xw).rgb;
    sum += src.Sample(s, uv - o.zy).rgb + 2 * src.Sample(s, uv + o.wy).rgb + src.Sample(s, uv + o.xy).rgb;
    return sum * (1.0 / 16.0) * 1.02;
}

