// pixel/shader_014.hlsl -- ath shader 41.30-beta
#include "/Engine/Global/common.ush"
static const float3 kSsaoKernelPacketPass[16] = {
    float3(0.00021, 0.00525, 0.09986),
    float3(-0.07003, 0.07441, 0.01659),
    float3(0.05901, -0.06520, 0.07264),
    float3(0.06086, 0.01976, 0.11505),
    float3(0.04923, -0.01503, 0.14753),
    float3(0.11876, 0.09404, 0.11116),
    float3(0.11796, -0.00797, 0.19327),
    float3(0.16257, 0.16856, 0.13888),
    float3(-0.26069, -0.13180, 0.14246),
    float3(-0.04088, -0.19327, 0.33018),
    float3(0.28254, -0.34265, 0.08169),
    float3(-0.21419, -0.20515, 0.43367),
    float3(0.02905, 0.51700, 0.31529),
    float3(-0.14077, 0.16191, 0.66015),
    float3(-0.58937, -0.47714, 0.21817),
    float3(0.59042, -0.52593, 0.41074)
};
float SsaoPacketPass(float2 uv, float3 viewPos, float3 viewNrm, float2 noiseScale) {
    float3 rv = gNoise.Sample(gPointWrap, uv * noiseScale).xyz * 2.0 - 1.0;
    float3 t = normalize(rv - viewNrm * dot(rv, viewNrm));
    float3x3 tbn = float3x3(t, cross(viewNrm, t), viewNrm);
    float occ = 0.0;
    [unroll]
    for (int i = 0; i < 16; ++i) {
        float3 sp = viewPos + mul(kSsaoKernelPacketPass[i], tbn) * 1.0;
        float4 pp = mul(gProj, float4(sp, 1.0));
        float2 suv = pp.xy / pp.w * float2(0.5, -0.5) + 0.5;
        float d = gLinearDepth.SampleLevel(gPointClamp, suv, 0);
        occ += (d <= sp.z - 0.04 ? 1.0 : 0.0) * smoothstep(0.0, 1.0, 0.5 / abs(viewPos.z - d));
    }
    return 1.0 - occ / 16.0;
}

static const float2 kPoissonD608[24] = {
    float2(-0.15185, 0.64240), float2(0.00616, 0.25100), float2(0.22019, 0.40858),
    float2(0.66525, -0.24171), float2(-0.42448, -0.43066), float2(-0.69529, -0.44396),
    float2(0.01642, 0.39243), float2(-0.55570, 0.82331), float2(0.59945, -0.32188),
    float2(0.17526, -0.20587), float2(0.31425, 0.49361), float2(0.80093, -0.44608),
    float2(-0.33425, -0.03639), float2(0.92531, -0.13828), float2(-0.05545, 0.12820),
    float2(-0.09403, -0.33298), float2(-0.33495, -0.34503), float2(0.39369, 0.70473),
    float2(0.96788, -0.11324), float2(0.66386, 0.18459), float2(-0.14081, -0.94157),
    float2(-0.96990, -0.02059), float2(0.08973, 0.03650), float2(0.68935, 0.12362)
};

static const float3 kSsaoKernelCellPassLite[64] = {
    float3(-0.04053, -0.07841, 0.04700),
    float3(-0.01694, -0.07751, 0.06123),
    float3(0.03655, 0.03876, 0.08566),
    float3(-0.04328, -0.07782, 0.04970),
    float3(0.00507, 0.05047, 0.09024),
    float3(-0.07797, 0.06372, 0.03145),
    float3(0.06598, 0.06599, 0.05419),
    float3(0.02560, -0.08380, 0.06775),
    float3(-0.05715, 0.07444, 0.06483),
    float3(0.09362, -0.06963, 0.01625),
    float3(0.07635, -0.06466, 0.06976),
    float3(-0.06581, 0.08797, 0.06289),
    float3(-0.02231, 0.01740, 0.12856),
    float3(-0.09911, -0.08967, 0.03070),
    float3(0.11216, -0.01411, 0.08769),
    float3(-0.01197, -0.12829, 0.07570),
    float3(-0.06025, -0.12025, 0.07952),
    float3(-0.00734, 0.06203, 0.15110),
    float3(-0.05273, -0.16242, 0.01203),
    float3(-0.04266, -0.11422, 0.13149),
    float3(0.04362, -0.13629, 0.12175),
    float3(0.03415, 0.14820, 0.12506),
    float3(0.12087, 0.10172, 0.13275),
    float3(0.04454, 0.11189, 0.17960),
    float3(0.08461, -0.13027, 0.16493),
    float3(0.10749, 0.20878, 0.03437),
    float3(0.15895, -0.19066, 0.01236),
    float3(0.15189, -0.20838, 0.03467),
    float3(0.08682, 0.19389, 0.17029),
    float3(-0.22427, 0.11797, 0.12997),
    float3(0.06317, 0.28615, 0.05276),
    float3(0.05481, 0.16573, 0.25758),
    float3(0.30318, 0.02809, 0.11367),
    float3(0.12077, 0.23705, 0.21056),
    float3(-0.33585, 0.07767, 0.08056),
    float3(-0.20998, -0.20287, 0.22592),
    float3(-0.00733, -0.38279, 0.03828),
    float3(0.09291, 0.22476, 0.31858),
    float3(0.38204, 0.16546, 0.02815),
    float3(-0.38556, -0.19535, 0.04146),
    float3(0.29622, -0.30403, 0.15405),
    float3(0.22711, -0.27443, 0.30563),
    float3(0.41987, 0.14985, 0.19749),
    float3(0.27112, -0.36591, 0.22118),
    float3(0.33724, 0.25351, 0.31310),
    float3(0.46860, 0.09564, 0.26122),
    float3(0.09631, 0.12563, 0.54231),
    float3(0.30511, -0.42077, 0.26931),
    float3(0.42793, 0.30106, 0.30623),
    float3(0.32775, 0.26318, 0.46599),
    float3(0.50060, -0.30589, 0.27829),
    float3(0.01138, 0.17911, 0.64708),
    float3(0.44252, 0.01088, 0.53469),
    float3(0.21590, -0.59388, 0.33924),
    float3(0.34683, 0.04336, 0.65307),
    float3(0.49649, 0.33609, 0.47463),
    float3(0.02699, 0.49412, 0.61460),
    float3(-0.53354, 0.36654, 0.49336),
    float3(-0.21699, -0.08608, 0.80604),
    float3(0.58860, -0.55897, 0.29849),
    float3(-0.50276, -0.20971, 0.70510),
    float3(0.13572, -0.70596, 0.57025),
    float3(0.45101, -0.70307, 0.44115),
    float3(-0.82355, -0.02397, 0.51590)
};
float SsaoCellPassLite(float2 uv, float3 viewPos, float3 viewNrm, float2 noiseScale) {
    float3 rv = gNoise.Sample(gPointWrap, uv * noiseScale).xyz * 2.0 - 1.0;
    float3 t = normalize(rv - viewNrm * dot(rv, viewNrm));
    float3x3 tbn = float3x3(t, cross(viewNrm, t), viewNrm);
    float occ = 0.0;
    [unroll]
    for (int i = 0; i < 64; ++i) {
        float3 sp = viewPos + mul(kSsaoKernelCellPassLite[i], tbn) * 0.75;
        float4 pp = mul(gProj, float4(sp, 1.0));
        float2 suv = pp.xy / pp.w * float2(0.5, -0.5) + 0.5;
        float d = gLinearDepth.SampleLevel(gPointClamp, suv, 0);
        occ += (d <= sp.z - 0.04 ? 1.0 : 0.0) * smoothstep(0.0, 1.0, 0.75 / abs(viewPos.z - d));
    }
    return 1.0 - occ / 64.0;
}

static const float2 kPoissonE83D[64] = {
    float2(0.02185, 0.09989), float2(0.20833, -0.53074), float2(-0.30867, 0.33397),
    float2(0.53281, -0.69096), float2(-0.31495, 0.03237), float2(-0.40473, 0.42032),
    float2(0.15252, 0.75853), float2(-0.18635, 0.52149), float2(0.06106, -0.01045),
    float2(-0.41749, -0.90765), float2(-0.61117, -0.23369), float2(0.04160, 0.56743),
    float2(0.90874, -0.41540), float2(0.71429, 0.18129), float2(-0.90261, 0.15954),
    float2(0.19034, -0.59848), float2(0.44375, -0.54071), float2(0.20187, -0.53931),
    float2(0.87805, 0.02661), float2(0.49850, -0.83042), float2(0.20168, 0.36077),
    float2(0.07787, 0.16823), float2(-0.03309, 0.50260), float2(0.46222, -0.63703),
    float2(0.03057, -0.21071), float2(-0.29816, -0.87296), float2(-0.33938, 0.03857),
    float2(0.21440, 0.26425), float2(0.26258, -0.92433), float2(-0.42009, -0.50288),
    float2(-0.70940, -0.61663), float2(-0.26181, -0.83070), float2(0.66035, 0.64265),
    float2(-0.02115, 0.82752), float2(-0.19987, 0.48703), float2(0.88189, -0.34837),
    float2(0.40023, -0.20567), float2(0.79119, -0.20026), float2(-0.52479, 0.64514),
    float2(-0.73709, -0.40319), float2(-0.95001, 0.04153), float2(-0.07436, -0.51853),
    float2(0.95103, -0.19685), float2(-0.35992, 0.50284), float2(-0.75387, -0.17208),
    float2(0.22244, -0.02421), float2(-0.07362, 0.16984), float2(-0.72798, 0.60764),
    float2(-0.82119, -0.17975), float2(0.64185, -0.38586), float2(0.17160, -0.44723),
    float2(-0.17409, -0.70258), float2(-0.18575, 0.38271), float2(-0.08513, 0.02817),
    float2(-0.16016, -0.70938), float2(-0.28797, -0.07426), float2(-0.64813, 0.70432),
    float2(-0.04207, 0.54091), float2(0.43392, -0.72082), float2(0.08510, -0.15832),
    float2(0.20047, 0.95235), float2(0.97559, 0.11431), float2(0.66952, -0.64819),
    float2(0.34496, 0.83690)
};

float3 AcesContactPassPacked(float3 x) { return saturate((x * (2.516 * x + 0.014)) / (x * (2.348 * x + 0.537) + 0.150)); }
float3 HableContactPassPacked(float3 x) {
    const float A = 0.147, B = 0.509, C = 0.117, D = 0.190, E = 0.026, F = 0.301;
    return ((x * (A * x + C * B) + D * E) / (x * (A * x + B) + D * F)) - E / F;
}
float3 TonemapContactPassPacked(float3 hdr, float exposure, Texture3D lut, SamplerState s) {
    float3 c = hdr * exposure;
    c = lerp(AcesContactPassPacked(c), HableContactPassPacked(c) / HableContactPassPacked(float3(11.60, 10.74, 11.40)), 0.39);
    c = pow(c, 1.0 / 2.2);
    return lut.Sample(s, c * (31.0 / 32.0) + 0.5 / 32.0).rgb;
}

struct BatchPassOut {
    float4 Albedo   : SV_Target0;
    float4 Normal   : SV_Target1;
    float4 Material : SV_Target2;
    float2 Velocity : SV_Target3;
};
float2 OctWrapBatchPass(float2 v) { return (1.0 - abs(v.yx)) * float2(v.x >= 0 ? 1 : -1, v.y >= 0 ? 1 : -1); }
float2 OctEncodeBatchPass(float3 n) {
    n /= (abs(n.x) + abs(n.y) + abs(n.z));
    n.xy = n.z >= 0 ? n.xy : OctWrapBatchPass(n.xy);
    return n.xy * 0.5 + 0.5;
}
BatchPassOut MainBatchPass(float4 pos : SV_Position, float3 nrm : NORMAL, float2 uv : TEXCOORD0, float4 curClip : TEXCOORD1, float4 prevClip : TEXCOORD2) {
    BatchPassOut o;
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(2.0, 1.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 1.05, albedo.a);
    o.Normal = float4(OctEncodeBatchPass(n), saturate(gRoughnessScale * 1.0), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.0, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
    return o;
}

static const float3 kSsaoKernelPixelPassLocal[48] = {
    float3(-0.05685, 0.01677, 0.08054),
    float3(0.07177, 0.01339, 0.06891),
    float3(-0.05504, -0.06882, 0.05048),
    float3(0.02738, 0.05257, 0.08486),
    float3(-0.07773, -0.04636, 0.05566),
    float3(-0.03589, -0.06224, 0.08298),
    float3(0.10600, -0.00527, 0.04178),
    float3(-0.00361, 0.00101, 0.11908),
    float3(0.03057, -0.05307, 0.10897),
    float3(-0.07931, -0.10359, 0.01758),
    float3(-0.10425, -0.07135, 0.05813),
    float3(0.00741, 0.09653, 0.11097),
    float3(-0.08028, 0.10931, 0.07760),
    float3(-0.13255, -0.00788, 0.09965),
    float3(-0.14740, -0.00419, 0.09711),
    float3(0.09047, -0.08299, 0.14224),
    float3(0.14755, -0.01006, 0.13464),
    float3(-0.19097, -0.02394, 0.09099),
    float3(0.02213, 0.06841, 0.21485),
    float3(-0.14601, 0.18483, 0.05105),
    float3(0.07358, -0.22162, 0.10552),
    float3(-0.21076, -0.09705, 0.14245),
    float3(0.19602, 0.00465, 0.21240),
    float3(-0.23208, -0.18348, 0.08063),
    float3(0.17582, -0.12737, 0.24185),
    float3(0.20127, 0.26199, 0.09634),
    float3(0.07749, -0.22934, 0.27192),
    float3(-0.03221, 0.37114, 0.09622),
    float3(-0.20765, 0.04428, 0.34635),
    float3(0.20053, 0.05078, 0.37528),
    float3(-0.22272, 0.32746, 0.21696),
    float3(-0.30735, -0.14729, 0.33142),
    float3(0.02217, 0.44013, 0.23621),
    float3(-0.25867, 0.45617, 0.03218),
    float3(-0.32181, -0.35542, 0.27264),
    float3(0.23287, -0.52887, 0.02729),
    float3(0.40454, -0.44574, 0.07212),
    float3(0.30292, -0.38189, 0.40660),
    float3(0.46970, 0.41945, 0.21077),
    float3(0.10904, -0.19246, 0.65795),
    float3(0.63100, -0.35498, 0.03818),
    float3(0.69597, -0.13654, 0.26361),
    float3(-0.26752, -0.65280, 0.35342),
    float3(0.36210, -0.00768, 0.73820),
    float3(0.16957, -0.43541, 0.71751),
    float3(0.65443, 0.38906, 0.46288),
    float3(0.61329, 0.35314, 0.59807),
    float3(0.09004, -0.70858, 0.64573)
};
float SsaoPixelPassLocal(float2 uv, float3 viewPos, float3 viewNrm, float2 noiseScale) {
    float3 rv = gNoise.Sample(gPointWrap, uv * noiseScale).xyz * 2.0 - 1.0;
    float3 t = normalize(rv - viewNrm * dot(rv, viewNrm));
    float3x3 tbn = float3x3(t, cross(viewNrm, t), viewNrm);
    float occ = 0.0;
    [unroll]
    for (int i = 0; i < 48; ++i) {
        float3 sp = viewPos + mul(kSsaoKernelPixelPassLocal[i], tbn) * 1.0;
        float4 pp = mul(gProj, float4(sp, 1.0));
        float2 suv = pp.xy / pp.w * float2(0.5, -0.5) + 0.5;
        float d = gLinearDepth.SampleLevel(gPointClamp, suv, 0);
        occ += (d <= sp.z - 0.02 ? 1.0 : 0.0) * smoothstep(0.0, 1.0, 0.5 / abs(viewPos.z - d));
    }
    return 1.0 - occ / 48.0;
}

static const float3 kSsaoKernelPacketPassStable[64] = {
    float3(-0.04743, 0.05233, 0.07080),
    float3(-0.01443, 0.06386, 0.07588),
    float3(-0.05373, 0.05278, 0.06711),
    float3(0.05986, 0.05039, 0.06540),
    float3(0.09122, 0.02159, 0.04392),
    float3(-0.04319, 0.07606, 0.05898),
    float3(0.06564, -0.06694, 0.05344),
    float3(-0.09981, -0.00807, 0.04736),
    float3(-0.07317, 0.06766, 0.05548),
    float3(-0.05499, -0.07647, 0.07074),
    float3(-0.01120, -0.11675, 0.03347),
    float3(-0.08224, 0.05807, 0.07674),
    float3(0.05330, -0.04891, 0.10998),
    float3(0.03774, 0.12537, 0.04079),
    float3(-0.06553, -0.11750, 0.04864),
    float3(0.07414, -0.09861, 0.08432),
    float3(-0.08402, 0.07431, 0.10878),
    float3(-0.03044, -0.13797, 0.08227),
    float3(0.06138, 0.08986, 0.13215),
    float3(0.14215, 0.08385, 0.07013),
    float3(0.09914, 0.14938, 0.05622),
    float3(-0.12691, 0.15011, 0.01146),
    float3(-0.12697, -0.14182, 0.07965),
    float3(-0.08090, 0.19906, 0.02426),
    float3(0.06256, -0.17248, 0.13291),
    float3(-0.11988, -0.05967, 0.19595),
    float3(0.04215, -0.16679, 0.17937),
    float3(0.12640, -0.16887, 0.15231),
    float3(-0.12043, 0.19617, 0.14540),
    float3(0.14933, -0.15693, 0.18487),
    float3(0.24953, 0.00034, 0.16245),
    float3(0.03586, -0.26196, 0.16404),
    float3(-0.21024, 0.16228, 0.18732),
    float3(0.03587, -0.16439, 0.29462),
    float3(0.06603, 0.00127, 0.34779),
    float3(-0.01116, -0.12710, 0.34642),
    float3(0.09640, -0.21733, 0.30253),
    float3(0.27339, 0.16178, 0.24440),
    float3(0.17627, -0.25907, 0.27557),
    float3(-0.03981, -0.09355, 0.42213),
    float3(0.22539, 0.38466, 0.07170),
    float3(-0.04331, 0.30509, 0.35404),
    float3(-0.13670, -0.33599, 0.32584),
    float3(-0.34947, 0.35486, 0.09089),
    float3(0.51013, -0.00433, 0.12564),
    float3(0.46719, -0.23009, 0.16049),
    float3(-0.09883, -0.37930, 0.40685),
    float3(0.45343, 0.30536, 0.20934),
    float3(-0.09858, -0.50903, 0.31419),
    float3(-0.31450, -0.39438, 0.37336),
    float3(0.53509, -0.24444, 0.27485),
    float3(0.08120, -0.37198, 0.55314),
    float3(-0.20101, 0.16610, 0.64330),
    float3(0.25007, -0.58063, 0.33871),
    float3(0.49455, -0.03855, 0.55010),
    float3(-0.30950, -0.67111, 0.19634),
    float3(0.54747, 0.55947, 0.09948),
    float3(-0.30053, 0.71202, 0.25520),
    float3(-0.45872, 0.50375, 0.48990),
    float3(-0.30886, -0.77524, 0.22719),
    float3(-0.53082, -0.41063, 0.58611),
    float3(0.37319, 0.62239, 0.56156),
    float3(0.57017, -0.74643, 0.10042),
    float3(0.22162, -0.07719, 0.94334)
};
float SsaoPacketPassStable(float2 uv, float3 viewPos, float3 viewNrm, float2 noiseScale) {
    float3 rv = gNoise.Sample(gPointWrap, uv * noiseScale).xyz * 2.0 - 1.0;
    float3 t = normalize(rv - viewNrm * dot(rv, viewNrm));
    float3x3 tbn = float3x3(t, cross(viewNrm, t), viewNrm);
    float occ = 0.0;
    [unroll]
    for (int i = 0; i < 64; ++i) {
        float3 sp = viewPos + mul(kSsaoKernelPacketPassStable[i], tbn) * 0.4;
        float4 pp = mul(gProj, float4(sp, 1.0));
        float2 suv = pp.xy / pp.w * float2(0.5, -0.5) + 0.5;
        float d = gLinearDepth.SampleLevel(gPointClamp, suv, 0);
        occ += (d <= sp.z - 0.025 ? 1.0 : 0.0) * smoothstep(0.0, 1.0, 0.75 / abs(viewPos.z - d));
    }
    return 1.0 - occ / 64.0;
}

struct SlotPassOut {
    float4 Albedo   : SV_Target0;
    float4 Normal   : SV_Target1;
    float4 Material : SV_Target2;
    float2 Velocity : SV_Target3;
};
float2 OctWrapSlotPass(float2 v) { return (1.0 - abs(v.yx)) * float2(v.x >= 0 ? 1 : -1, v.y >= 0 ? 1 : -1); }
float2 OctEncodeSlotPass(float3 n) {
    n /= (abs(n.x) + abs(n.y) + abs(n.z));
    n.xy = n.z >= 0 ? n.xy : OctWrapSlotPass(n.xy);
    return n.xy * 0.5 + 0.5;
}
SlotPassOut MainSlotPass(float4 pos : SV_Position, float3 nrm : NORMAL, float2 uv : TEXCOORD0, float4 curClip : TEXCOORD1, float4 prevClip : TEXCOORD2) {
    SlotPassOut o;
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(2.0, 4.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 0.98, albedo.a);
    o.Normal = float4(OctEncodeSlotPass(n), saturate(gRoughnessScale * 1.1), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.0, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
    return o;
}

