// pixel/shader_249.hlsl -- ath shader 41.30-beta
#include "/Engine/Global/common.ush"
float3 AcesSpanPass(float3 x) { return saturate((x * (2.411 * x + 0.046)) / (x * (2.369 * x + 0.637) + 0.124)); }
float3 HableSpanPass(float3 x) {
    const float A = 0.165, B = 0.479, C = 0.106, D = 0.190, E = 0.010, F = 0.295;
    return ((x * (A * x + C * B) + D * E) / (x * (A * x + B) + D * F)) - E / F;
}
float3 TonemapSpanPass(float3 hdr, float exposure, Texture3D lut, SamplerState s) {
    float3 c = hdr * exposure;
    c = lerp(AcesSpanPass(c), HableSpanPass(c) / HableSpanPass(float3(10.59, 11.64, 11.12)), 0.21);
    c = pow(c, 1.0 / 2.2);
    return lut.Sample(s, c * (31.0 / 32.0) + 0.5 / 32.0).rgb;
}

static const float2 kPoisson3E0F[96] = {
    float2(-0.55211, -0.38765), float2(-0.53847, -0.31100), float2(-0.23002, 0.63923),
    float2(0.06276, 0.75979), float2(0.37135, -0.19566), float2(-0.36361, -0.15528),
    float2(-0.28810, 0.01533), float2(0.66959, 0.20130), float2(-0.13803, -0.80125),
    float2(-0.20006, -0.15427), float2(-0.52640, 0.48320), float2(0.36056, -0.16600),
    float2(-0.10461, -0.78264), float2(-0.82000, -0.44223), float2(-0.42470, 0.69434),
    float2(-0.91412, 0.08458), float2(-0.62292, -0.01474), float2(0.44461, 0.41336),
    float2(0.20385, 0.54788), float2(-0.49354, -0.33877), float2(0.88746, 0.40719),
    float2(-0.72710, 0.50691), float2(0.68964, -0.44608), float2(0.62143, -0.02970),
    float2(0.82364, -0.51283), float2(-0.09038, -0.29155), float2(0.62351, -0.35731),
    float2(0.15054, 0.64057), float2(0.23382, 0.86459), float2(-0.95417, -0.14920),
    float2(-0.71290, -0.41589), float2(-0.25713, -0.92988), float2(-0.22613, -0.80536),
    float2(0.90696, 0.31389), float2(0.22343, -0.54786), float2(-0.50112, 0.22356),
    float2(0.18023, -0.81105), float2(-0.14167, 0.49522), float2(-0.08438, -0.88944),
    float2(-0.52161, -0.66980), float2(0.75427, 0.25239), float2(0.46197, 0.05294),
    float2(0.63055, -0.09468), float2(0.20884, -0.79599), float2(0.26539, -0.30341),
    float2(-0.30078, -0.41083), float2(0.93922, 0.09126), float2(-0.64967, -0.40884),
    float2(-0.66973, -0.31927), float2(-0.56076, -0.54546), float2(-0.41150, -0.14466),
    float2(0.46466, -0.73449), float2(0.28767, 0.21143), float2(0.46869, -0.50816),
    float2(-0.22435, 0.65465), float2(-0.76312, -0.06243), float2(-0.70279, -0.54432),
    float2(0.56619, -0.04944), float2(-0.47430, 0.58932), float2(-0.27679, -0.95774),
    float2(0.26222, -0.83318), float2(-0.33920, 0.30225), float2(0.34762, -0.21041),
    float2(-0.51981, -0.40509), float2(-0.36202, 0.31106), float2(-0.97876, -0.00311),
    float2(0.49073, 0.36529), float2(0.80438, -0.08881), float2(-0.37254, 0.74212),
    float2(0.71746, 0.55869), float2(0.28689, 0.12435), float2(-0.27871, 0.38718),
    float2(0.44757, -0.16230), float2(0.42503, 0.11371), float2(0.48652, -0.22793),
    float2(-0.71282, -0.53323), float2(-0.77810, 0.40095), float2(-0.25336, 0.27411),
    float2(-0.44424, 0.47467), float2(-0.55724, -0.67373), float2(-0.57457, 0.25435),
    float2(-0.08628, -0.02624), float2(0.73223, -0.02482), float2(0.15424, 0.12185),
    float2(0.22956, 0.70787), float2(-0.65133, -0.08509), float2(0.39598, -0.53063),
    float2(-0.89898, -0.18532), float2(0.68738, -0.32998), float2(-0.24479, 0.25775),
    float2(-0.48561, 0.22540), float2(0.70615, -0.07431), float2(-0.55478, -0.08082),
    float2(-0.93983, 0.24010), float2(-0.49423, 0.37317), float2(0.70534, 0.39822)
};

static const float2 kPoisson5C19[96] = {
    float2(-0.00119, 0.85609), float2(0.97829, -0.08976), float2(0.82198, -0.56913),
    float2(-0.76835, -0.04289), float2(-0.35331, 0.84001), float2(0.45757, 0.49523),
    float2(0.02336, 0.30342), float2(0.21625, 0.21127), float2(-0.87153, 0.40410),
    float2(-0.64338, 0.70284), float2(0.09897, 0.72818), float2(0.22376, 0.12875),
    float2(0.34618, -0.15014), float2(0.80748, 0.05941), float2(-0.20523, 0.55831),
    float2(0.38106, 0.18440), float2(-0.27979, 0.80809), float2(0.34690, 0.86571),
    float2(-0.14034, -0.77902), float2(0.24777, -0.88898), float2(-0.23316, 0.96271),
    float2(0.22837, 0.39166), float2(0.14165, -0.75336), float2(0.09305, -0.00396),
    float2(0.12704, -0.74247), float2(0.32625, -0.73090), float2(0.47419, 0.60522),
    float2(-0.00404, -0.11248), float2(-0.15579, 0.14854), float2(-0.00901, -0.76644),
    float2(-0.75725, -0.23721), float2(0.36573, -0.25284), float2(-0.13596, -0.74859),
    float2(0.57382, 0.05120), float2(-0.08694, -0.41705), float2(-0.52060, -0.27057),
    float2(-0.42937, 0.44880), float2(0.48659, 0.62130), float2(0.13203, -0.17118),
    float2(0.42886, -0.29310), float2(0.29897, -0.95162), float2(0.81329, -0.15878),
    float2(-0.78632, -0.17598), float2(0.45519, -0.83580), float2(0.85301, -0.42244),
    float2(-0.55836, -0.46293), float2(-0.86932, -0.40470), float2(-0.09206, 0.70610),
    float2(-0.52712, 0.62816), float2(0.21652, 0.50238), float2(-0.42437, -0.78468),
    float2(0.46427, -0.40687), float2(0.56041, -0.47811), float2(0.28774, -0.61338),
    float2(0.63984, -0.21285), float2(0.58154, 0.14846), float2(-0.53408, 0.48391),
    float2(-0.03890, 0.56583), float2(0.45297, -0.56953), float2(0.52503, -0.50581),
    float2(0.23842, 0.82257), float2(-0.07721, 0.90406), float2(-0.54616, -0.52427),
    float2(-0.70784, -0.21274), float2(-0.51584, -0.28206), float2(-0.39165, -0.48305),
    float2(-0.46630, 0.09344), float2(0.91158, 0.40510), float2(0.52394, -0.61172),
    float2(0.01610, 0.56840), float2(-0.61638, 0.47044), float2(-0.27187, -0.32767),
    float2(-0.30694, 0.62142), float2(0.42181, 0.31956), float2(-0.16432, 0.84061),
    float2(-0.02065, -0.18996), float2(-0.73265, 0.65300), float2(0.01919, 0.18462),
    float2(0.31597, -0.35998), float2(-0.25580, -0.79972), float2(-0.72362, 0.16351),
    float2(0.14139, 0.79370), float2(0.12479, -0.74083), float2(-0.00408, 0.91580),
    float2(-0.14871, 0.92946), float2(0.25905, -0.42453), float2(-0.58141, -0.70810),
    float2(-0.54801, -0.10236), float2(0.12752, 0.97407), float2(-0.75036, 0.39147),
    float2(0.35023, -0.24550), float2(-0.56017, 0.52239), float2(0.31585, 0.80442),
    float2(0.38943, 0.22728), float2(-0.19589, 0.39519), float2(-0.75181, 0.44917)
};

struct FencePassOut {
    float4 Albedo   : SV_Target0;
    float4 Normal   : SV_Target1;
    float4 Material : SV_Target2;
    float2 Velocity : SV_Target3;
};
float2 OctWrapFencePass(float2 v) { return (1.0 - abs(v.yx)) * float2(v.x >= 0 ? 1 : -1, v.y >= 0 ? 1 : -1); }
float2 OctEncodeFencePass(float3 n) {
    n /= (abs(n.x) + abs(n.y) + abs(n.z));
    n.xy = n.z >= 0 ? n.xy : OctWrapFencePass(n.xy);
    return n.xy * 0.5 + 0.5;
}
FencePassOut MainFencePass(float4 pos : SV_Position, float3 nrm : NORMAL, float2 uv : TEXCOORD0, float4 curClip : TEXCOORD1, float4 prevClip : TEXCOORD2) {
    FencePassOut o;
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(1.0, 1.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 1.05, albedo.a);
    o.Normal = float4(OctEncodeFencePass(n), saturate(gRoughnessScale * 1.1), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.25, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
    return o;
}

static const float3 kSsaoKernelEntryPass[64] = {
    float3(-0.07712, 0.02288, 0.05941),
    float3(-0.01711, 0.09257, 0.03439),
    float3(-0.08148, -0.02251, 0.05506),
    float3(-0.01216, 0.10090, 0.00846),
    float3(0.06236, -0.04918, 0.06639),
    float3(-0.00811, 0.09997, 0.03270),
    float3(0.05219, 0.00713, 0.09418),
    float3(-0.06640, 0.00092, 0.08865),
    float3(-0.03068, -0.01456, 0.10889),
    float3(-0.10710, -0.02937, 0.03928),
    float3(-0.10767, 0.05456, 0.01756),
    float3(0.00251, -0.12518, 0.01867),
    float3(0.01960, 0.12445, 0.03818),
    float3(0.01986, -0.10646, 0.08412),
    float3(-0.10478, 0.07566, 0.06136),
    float3(-0.11793, -0.07855, 0.04748),
    float3(-0.11991, 0.07343, 0.06815),
    float3(0.10969, -0.01296, 0.12055),
    float3(-0.09596, -0.09318, 0.10685),
    float3(-0.08049, -0.15709, 0.03164),
    float3(-0.12128, 0.11311, 0.08831),
    float3(0.13407, -0.13262, 0.05663),
    float3(-0.02011, 0.11630, 0.16926),
    float3(-0.03549, 0.02702, 0.21158),
    float3(-0.11686, 0.17984, 0.07301),
    float3(-0.14733, 0.17686, 0.05781),
    float3(0.03984, -0.01780, 0.24467),
    float3(0.16470, -0.06409, 0.19095),
    float3(-0.15605, 0.17909, 0.13306),
    float3(-0.21371, -0.18672, 0.02380),
    float3(0.16493, 0.04239, 0.24425),
    float3(0.15626, -0.26787, 0.02542),
    float3(0.19662, -0.00877, 0.25863),
    float3(-0.17955, -0.15686, 0.24139),
    float3(-0.34509, 0.07125, 0.03401),
    float3(-0.28708, -0.14837, 0.17849),
    float3(0.36458, 0.09648, 0.07628),
    float3(-0.35913, 0.13832, 0.11198),
    float3(0.02235, 0.40876, 0.08088),
    float3(0.29899, -0.16967, 0.26524),
    float3(-0.41322, 0.16032, 0.08636),
    float3(0.32200, -0.34104, 0.01750),
    float3(0.21888, 0.20027, 0.38696),
    float3(-0.15169, -0.30146, 0.37740),
    float3(0.00701, -0.34463, 0.39650),
    float3(-0.19853, 0.33810, 0.37847),
    float3(-0.44930, 0.19297, 0.28293),
    float3(0.38054, 0.31037, 0.31863),
    float3(0.35197, 0.18500, 0.45764),
    float3(0.52923, 0.31712, 0.11482),
    float3(-0.35393, -0.24488, 0.48619),
    float3(-0.02123, -0.39124, 0.54535),
    float3(0.58399, 0.22311, 0.30168),
    float3(-0.65001, -0.29382, 0.07455),
    float3(0.29920, -0.45066, 0.50602),
    float3(0.52226, 0.35561, 0.43071),
    float3(0.56812, 0.25759, 0.48322),
    float3(0.56495, 0.52600, 0.25802),
    float3(-0.25236, -0.64606, 0.47235),
    float3(0.33211, -0.24018, 0.76159),
    float3(-0.88554, -0.06297, 0.07593),
    float3(0.67747, 0.43064, 0.44449),
    float3(0.03582, 0.84114, 0.42839),
    float3(-0.67876, 0.68415, 0.12728)
};
float SsaoEntryPass(float2 uv, float3 viewPos, float3 viewNrm, float2 noiseScale) {
    float3 rv = gNoise.Sample(gPointWrap, uv * noiseScale).xyz * 2.0 - 1.0;
    float3 t = normalize(rv - viewNrm * dot(rv, viewNrm));
    float3x3 tbn = float3x3(t, cross(viewNrm, t), viewNrm);
    float occ = 0.0;
    [unroll]
    for (int i = 0; i < 64; ++i) {
        float3 sp = viewPos + mul(kSsaoKernelEntryPass[i], tbn) * 0.4;
        float4 pp = mul(gProj, float4(sp, 1.0));
        float2 suv = pp.xy / pp.w * float2(0.5, -0.5) + 0.5;
        float d = gLinearDepth.SampleLevel(gPointClamp, suv, 0);
        occ += (d <= sp.z - 0.02 ? 1.0 : 0.0) * smoothstep(0.0, 1.0, 0.75 / abs(viewPos.z - d));
    }
    return 1.0 - occ / 64.0;
}

float3 KarisBatchPass(float3 c) { return c / (1.0 + dot(c, float3(0.2126, 0.7152, 0.0722))); }
float3 DownBatchPass(Texture2D src, SamplerState s, float2 uv, float2 texel) {
    float3 a = src.Sample(s, uv + texel * float2(-2, -2)).rgb, b = src.Sample(s, uv + texel * float2(0, -2)).rgb, c = src.Sample(s, uv + texel * float2(2, -2)).rgb;
    float3 d = src.Sample(s, uv + texel * float2(-1, -1)).rgb, e = src.Sample(s, uv + texel * float2(1, -1)).rgb;
    float3 f = src.Sample(s, uv + texel * float2(-2, 0)).rgb, g = src.Sample(s, uv).rgb, h = src.Sample(s, uv + texel * float2(2, 0)).rgb;
    float3 i = src.Sample(s, uv + texel * float2(-1, 1)).rgb, j = src.Sample(s, uv + texel * float2(1, 1)).rgb;
    float3 k = src.Sample(s, uv + texel * float2(-2, 2)).rgb, l = src.Sample(s, uv + texel * float2(0, 2)).rgb, m = src.Sample(s, uv + texel * float2(2, 2)).rgb;
    float3 g0 = KarisBatchPass((a + b + f + g) * 0.25), g1 = KarisBatchPass((b + c + g + h) * 0.25), g2 = KarisBatchPass((f + g + k + l) * 0.25), g3 = KarisBatchPass((g + h + l + m) * 0.25), g4 = KarisBatchPass((d + e + i + j) * 0.25);
    return g0 * 0.125 + g1 * 0.125 + g2 * 0.125 + g3 * 0.125 + g4 * 0.5;
}
float3 UpBatchPass(Texture2D src, SamplerState s, float2 uv, float2 texel, float radius) {
    float4 o = texel.xyxy * float4(1, 1, -1, 0) * radius;
    float3 sum = src.Sample(s, uv - o.xy).rgb + 2 * src.Sample(s, uv - o.wy).rgb + src.Sample(s, uv + o.zy).rgb;
    sum += 2 * src.Sample(s, uv - o.xw).rgb + 4 * src.Sample(s, uv).rgb + 2 * src.Sample(s, uv + o.xw).rgb;
    sum += src.Sample(s, uv - o.zy).rgb + 2 * src.Sample(s, uv + o.wy).rgb + src.Sample(s, uv + o.xy).rgb;
    return sum * (1.0 / 16.0);
}

static const float2 kPoissonF0E6[64] = {
    float2(-0.11470, 0.01108), float2(0.56705, 0.76609), float2(-0.55496, -0.58144),
    float2(0.49413, 0.08427), float2(-0.92053, -0.38574), float2(-0.08071, 0.18236),
    float2(0.17304, -0.67255), float2(0.68851, 0.05601), float2(-0.45634, -0.40480),
    float2(-0.12172, -0.67549), float2(0.57358, 0.41645), float2(-0.51934, 0.29271),
    float2(0.39225, 0.07768), float2(0.68325, -0.49952), float2(-0.04025, -0.70284),
    float2(0.57793, -0.17024), float2(0.17969, 0.13852), float2(-0.36422, 0.27358),
    float2(0.20843, 0.47356), float2(-0.26883, -0.79304), float2(0.20475, -0.57116),
    float2(0.43044, -0.69703), float2(0.35283, 0.74132), float2(0.11636, -0.97150),
    float2(0.82658, 0.54911), float2(-0.32732, 0.66716), float2(0.49034, -0.23153),
    float2(-0.25860, -0.39491), float2(-0.20119, 0.86954), float2(-0.27231, -0.92883),
    float2(-0.01314, 0.42112), float2(-0.73801, -0.50274), float2(0.11865, 0.75931),
    float2(0.36197, 0.25306), float2(-0.53697, 0.49487), float2(-0.21514, -0.55382),
    float2(0.34934, -0.66971), float2(-0.10752, -0.95833), float2(0.30381, -0.79037),
    float2(0.75997, 0.38276), float2(0.26608, -0.29357), float2(0.31107, 0.92656),
    float2(-0.52083, -0.53114), float2(0.57072, 0.46871), float2(-0.56429, -0.27969),
    float2(-0.49278, -0.79205), float2(-0.27820, -0.11270), float2(0.82001, 0.20677),
    float2(0.72266, 0.63185), float2(-0.64517, -0.22385), float2(0.71670, -0.58632),
    float2(-0.21970, -0.63843), float2(0.22971, 0.66659), float2(-0.17073, 0.23576),
    float2(-0.74088, -0.41104), float2(-0.01819, -0.45150), float2(0.40757, -0.20181),
    float2(-0.15229, 0.44705), float2(-0.55452, 0.28486), float2(-0.76411, 0.32159),
    float2(-0.17438, 0.42690), float2(-0.33294, -0.52554), float2(-0.14609, -0.18746),
    float2(0.17487, 0.41111)
};

