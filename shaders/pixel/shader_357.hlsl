// pixel/shader_357.hlsl -- ath shader 41.30-beta
#include "/Engine/Global/common.ush"
static const float2 kPoisson4F94[128] = {
    float2(0.90622, 0.28085), float2(-0.47096, -0.32473), float2(-0.83567, 0.15644),
    float2(-0.75044, -0.29894), float2(0.02434, 0.74892), float2(0.10496, -0.88199),
    float2(0.08574, -0.51227), float2(-0.65726, -0.67025), float2(0.77136, 0.12641),
    float2(-0.78074, -0.45717), float2(0.26957, -0.80853), float2(0.58649, 0.65582),
    float2(-0.10028, -0.74638), float2(0.52208, -0.71760), float2(0.13294, 0.55096),
    float2(0.12019, 0.95722), float2(0.35512, 0.46259), float2(-0.78544, -0.46386),
    float2(0.17520, -0.33091), float2(0.88373, -0.03448), float2(-0.53423, -0.78268),
    float2(-0.97939, -0.06757), float2(-0.12032, -0.98057), float2(0.08041, -0.71648),
    float2(0.22123, 0.82575), float2(0.57840, -0.42036), float2(-0.57250, -0.74922),
    float2(-0.29421, -0.62033), float2(-0.28725, -0.56221), float2(-0.45234, 0.67587),
    float2(-0.49674, 0.64988), float2(-0.62803, -0.31210), float2(-0.12790, 0.72281),
    float2(-0.42383, 0.09613), float2(-0.79187, -0.30080), float2(-0.78863, -0.16014),
    float2(0.17933, 0.43668), float2(0.28025, 0.71559), float2(0.66638, 0.10630),
    float2(-0.59477, -0.10215), float2(0.14705, 0.84119), float2(-0.68895, 0.29873),
    float2(0.98102, 0.18247), float2(0.21773, 0.62770), float2(-0.40590, 0.11305),
    float2(-0.60239, -0.68506), float2(0.65198, -0.37845), float2(-0.12768, 0.42728),
    float2(0.54231, 0.77920), float2(0.82868, 0.15329), float2(0.51875, -0.45319),
    float2(0.01421, -0.72978), float2(-0.42541, -0.87958), float2(-0.37267, 0.48574),
    float2(0.15016, 0.60811), float2(-0.19783, 0.70238), float2(-0.48371, 0.52871),
    float2(-0.59122, 0.58708), float2(0.49948, 0.02983), float2(0.09205, -0.33549),
    float2(0.59383, -0.73034), float2(-0.11131, -0.35519), float2(-0.00216, -0.28126),
    float2(-0.62747, -0.01972), float2(-0.32970, 0.52907), float2(0.67443, 0.61336),
    float2(-0.33208, 0.60880), float2(-0.56307, 0.79919), float2(0.76898, -0.20525),
    float2(-0.21467, -0.04762), float2(0.71183, 0.38286), float2(0.51766, 0.59851),
    float2(0.64103, 0.12230), float2(0.28365, 0.12923), float2(-0.15200, 0.37086),
    float2(-0.26985, -0.38876), float2(-0.84534, -0.51304), float2(0.71175, -0.25894),
    float2(-0.44072, 0.79112), float2(0.73924, 0.17788), float2(0.53357, 0.29678),
    float2(-0.32182, -0.56056), float2(-0.49205, 0.74507), float2(0.66740, 0.56363),
    float2(-0.76843, 0.15201), float2(-0.03493, -0.28242), float2(-0.70883, 0.36006),
    float2(0.39363, -0.07154), float2(-0.10986, -0.31190), float2(0.21805, -0.29969),
    float2(-0.60267, -0.45582), float2(-0.31919, -0.08599), float2(0.69314, -0.21212),
    float2(0.60406, 0.40844), float2(0.10406, -0.98305), float2(0.11070, 0.40698),
    float2(-0.03108, -0.34380), float2(-0.24300, 0.56636), float2(-0.07396, 0.41465),
    float2(0.38639, -0.40046), float2(-0.09640, 0.98092), float2(0.70046, 0.66201),
    float2(0.06483, 0.07495), float2(0.33343, -0.20389), float2(0.53701, 0.66873),
    float2(-0.02416, -0.18307), float2(-0.07367, 0.61027), float2(0.80791, -0.23111),
    float2(0.12927, 0.11455), float2(-0.57220, -0.62384), float2(-0.44130, 0.56097),
    float2(0.09931, -0.04500), float2(0.22773, -0.20974), float2(-0.70936, 0.53870),
    float2(-0.31606, 0.79303), float2(0.02588, -0.92197), float2(0.11325, -0.45981),
    float2(-0.58081, 0.16047), float2(-0.83295, 0.33097), float2(-0.26199, -0.76206),
    float2(0.44587, 0.07635), float2(-0.52147, 0.24590), float2(0.42512, -0.71103),
    float2(0.86610, 0.15511), float2(0.07580, 0.55003), float2(-0.04306, 0.97552),
    float2(-0.04690, 0.16854), float2(-0.64601, 0.22676)
};

static const float2 kPoissonA891[128] = {
    float2(-0.44460, -0.73227), float2(-0.47793, -0.61546), float2(-0.39210, -0.83280),
    float2(-0.40804, 0.28116), float2(-0.41042, 0.88275), float2(-0.25420, 0.62848),
    float2(-0.36548, -0.05282), float2(0.82695, -0.13651), float2(0.82823, 0.02782),
    float2(-0.31455, -0.59882), float2(-0.55631, -0.48912), float2(0.07919, -0.71266),
    float2(-0.27168, -0.22410), float2(0.41297, -0.89997), float2(-0.14883, -0.20186),
    float2(0.16003, -0.03560), float2(-0.22856, -0.49788), float2(0.55638, 0.70491),
    float2(0.53496, 0.78921), float2(-0.78233, 0.36344), float2(-0.20687, 0.40141),
    float2(-0.80630, 0.14860), float2(0.69962, -0.21226), float2(-0.91924, -0.18612),
    float2(0.68291, 0.61317), float2(-0.14626, -0.88152), float2(0.28010, 0.44826),
    float2(-0.14845, 0.73410), float2(-0.28630, 0.10847), float2(0.43500, -0.02446),
    float2(-0.72565, -0.17164), float2(-0.08891, 0.43034), float2(0.88469, 0.12777),
    float2(0.60790, 0.07548), float2(0.07653, -0.98880), float2(0.76729, -0.43819),
    float2(-0.18084, 0.51328), float2(0.40490, -0.06192), float2(-0.14278, 0.79406),
    float2(0.02909, -0.79227), float2(0.37873, -0.88109), float2(0.08664, -0.60952),
    float2(-0.45586, 0.79784), float2(0.93483, 0.29821), float2(-0.30735, -0.26196),
    float2(-0.44698, 0.74107), float2(-0.56157, 0.77752), float2(0.47738, 0.81389),
    float2(-0.29090, 0.58389), float2(0.06329, -0.69356), float2(0.06112, -0.98240),
    float2(0.42603, -0.17327), float2(0.65927, -0.01820), float2(-0.04988, 0.19501),
    float2(0.42476, 0.03048), float2(-0.31438, -0.48350), float2(-0.75132, 0.12990),
    float2(0.64333, 0.16560), float2(0.50333, 0.75793), float2(-0.38967, 0.13554),
    float2(0.29767, 0.63942), float2(-0.04809, -0.78557), float2(0.71573, -0.64432),
    float2(0.78778, 0.42801), float2(-0.51927, 0.63474), float2(0.43642, -0.31288),
    float2(-0.68673, -0.07486), float2(-0.74920, -0.34374), float2(0.13151, -0.12890),
    float2(-0.31082, -0.69514), float2(0.49633, -0.76440), float2(-0.85187, 0.44429),
    float2(0.32646, -0.39660), float2(-0.78553, -0.50169), float2(-0.09667, 0.02184),
    float2(0.54169, 0.50293), float2(0.58817, 0.56352), float2(0.10331, -0.88939),
    float2(-0.83905, 0.38921), float2(0.73103, -0.09026), float2(-0.34407, -0.49752),
    float2(0.18689, 0.40552), float2(-0.33853, 0.91600), float2(-0.60692, 0.75607),
    float2(0.29695, 0.24879), float2(-0.19138, -0.20796), float2(-0.35987, 0.29376),
    float2(-0.32688, 0.58122), float2(0.78531, 0.32720), float2(0.38149, -0.04643),
    float2(-0.86257, 0.21728), float2(0.02057, -0.33733), float2(-0.42429, 0.76306),
    float2(0.56257, 0.74369), float2(-0.58866, 0.65012), float2(-0.46569, 0.27664),
    float2(0.20804, -0.27293), float2(-0.25804, 0.46948), float2(-0.17717, -0.17122),
    float2(0.73680, 0.16535), float2(-0.25863, -0.38321), float2(0.89921, 0.29134),
    float2(-0.73761, -0.00117), float2(-0.89684, -0.33226), float2(0.07981, 0.02581),
    float2(0.14672, -0.28815), float2(0.80009, -0.42407), float2(-0.81703, 0.47895),
    float2(-0.14952, -0.75570), float2(-0.36358, -0.49798), float2(0.57991, -0.29167),
    float2(-0.54404, -0.73662), float2(0.12429, 0.16482), float2(0.29125, -0.35378),
    float2(-0.09383, -0.52400), float2(0.42531, -0.63954), float2(-0.84518, -0.23896),
    float2(0.07899, -0.62391), float2(-0.21468, 0.01445), float2(0.39617, -0.44469),
    float2(-0.35584, 0.56809), float2(0.35557, 0.29897), float2(-0.08244, -0.38918),
    float2(-0.09423, 0.85414), float2(-0.87355, 0.22727), float2(0.48151, 0.75008),
    float2(0.77862, 0.00030), float2(0.19461, -0.59783)
};

float3 AcesReplicaPassShared(float3 x) { return saturate((x * (2.487 * x + 0.016)) / (x * (2.329 * x + 0.613) + 0.138)); }
float3 HableReplicaPassShared(float3 x) {
    const float A = 0.125, B = 0.489, C = 0.093, D = 0.217, E = 0.022, F = 0.291;
    return ((x * (A * x + C * B) + D * E) / (x * (A * x + B) + D * F)) - E / F;
}
float3 TonemapReplicaPassShared(float3 hdr, float exposure, Texture3D lut, SamplerState s) {
    float3 c = hdr * exposure;
    c = lerp(AcesReplicaPassShared(c), HableReplicaPassShared(c) / HableReplicaPassShared(float3(11.30, 11.01, 10.93)), 0.27);
    c = pow(c, 1.0 / 2.2);
    return lut.Sample(s, c * (31.0 / 32.0) + 0.5 / 32.0).rgb;
}

float3 KarisSocketPassLite(float3 c) { return c / (1.0 + dot(c, float3(0.2126, 0.7152, 0.0722))); }
float3 DownSocketPassLite(Texture2D src, SamplerState s, float2 uv, float2 texel) {
    float3 a = src.Sample(s, uv + texel * float2(-2, -2)).rgb, b = src.Sample(s, uv + texel * float2(0, -2)).rgb, c = src.Sample(s, uv + texel * float2(2, -2)).rgb;
    float3 d = src.Sample(s, uv + texel * float2(-1, -1)).rgb, e = src.Sample(s, uv + texel * float2(1, -1)).rgb;
    float3 f = src.Sample(s, uv + texel * float2(-2, 0)).rgb, g = src.Sample(s, uv).rgb, h = src.Sample(s, uv + texel * float2(2, 0)).rgb;
    float3 i = src.Sample(s, uv + texel * float2(-1, 1)).rgb, j = src.Sample(s, uv + texel * float2(1, 1)).rgb;
    float3 k = src.Sample(s, uv + texel * float2(-2, 2)).rgb, l = src.Sample(s, uv + texel * float2(0, 2)).rgb, m = src.Sample(s, uv + texel * float2(2, 2)).rgb;
    float3 g0 = KarisSocketPassLite((a + b + f + g) * 0.25), g1 = KarisSocketPassLite((b + c + g + h) * 0.25), g2 = KarisSocketPassLite((f + g + k + l) * 0.25), g3 = KarisSocketPassLite((g + h + l + m) * 0.25), g4 = KarisSocketPassLite((d + e + i + j) * 0.25);
    return g0 * 0.125 + g1 * 0.125 + g2 * 0.125 + g3 * 0.125 + g4 * 0.5;
}
float3 UpSocketPassLite(Texture2D src, SamplerState s, float2 uv, float2 texel, float radius) {
    float4 o = texel.xyxy * float4(1, 1, -1, 0) * radius;
    float3 sum = src.Sample(s, uv - o.xy).rgb + 2 * src.Sample(s, uv - o.wy).rgb + src.Sample(s, uv + o.zy).rgb;
    sum += 2 * src.Sample(s, uv - o.xw).rgb + 4 * src.Sample(s, uv).rgb + 2 * src.Sample(s, uv + o.xw).rgb;
    sum += src.Sample(s, uv - o.zy).rgb + 2 * src.Sample(s, uv + o.wy).rgb + src.Sample(s, uv + o.xy).rgb;
    return sum * (1.0 / 16.0);
}

struct FencePassSharedOut {
    float4 Albedo   : SV_Target0;
    float4 Normal   : SV_Target1;
    float4 Material : SV_Target2;
    float2 Velocity : SV_Target3;
};
float2 OctWrapFencePassShared(float2 v) { return (1.0 - abs(v.yx)) * float2(v.x >= 0 ? 1 : -1, v.y >= 0 ? 1 : -1); }
float2 OctEncodeFencePassShared(float3 n) {
    n /= (abs(n.x) + abs(n.y) + abs(n.z));
    n.xy = n.z >= 0 ? n.xy : OctWrapFencePassShared(n.xy);
    return n.xy * 0.5 + 0.5;
}
FencePassSharedOut MainFencePassShared(float4 pos : SV_Position, float3 nrm : NORMAL, float2 uv : TEXCOORD0, float4 curClip : TEXCOORD1, float4 prevClip : TEXCOORD2) {
    FencePassSharedOut o;
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(2.0, 1.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 1.0, albedo.a);
    o.Normal = float4(OctEncodeFencePassShared(n), saturate(gRoughnessScale * 1.1), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.25, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
    return o;
}

