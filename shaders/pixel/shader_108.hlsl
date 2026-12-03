// pixel/shader_108.hlsl -- ath shader 41.30-beta
#include "/Engine/Global/common.ush"
static const float2 kPoisson5453[128] = {
    float2(-0.33709, -0.66789), float2(-0.74959, -0.33432), float2(-0.39176, -0.21898),
    float2(0.01660, -0.11092), float2(0.48755, 0.82196), float2(-0.03236, 0.58146),
    float2(0.73011, -0.09164), float2(0.63882, 0.35519), float2(-0.16242, -0.83076),
    float2(0.51505, 0.62073), float2(0.56488, 0.34123), float2(-0.85912, 0.13625),
    float2(0.05325, 0.30683), float2(-0.70926, -0.28959), float2(-0.18797, -0.04528),
    float2(0.54319, 0.25806), float2(-0.26308, 0.36997), float2(-0.62174, 0.28771),
    float2(0.33548, 0.64406), float2(-0.48462, 0.61371), float2(0.40002, 0.47762),
    float2(-0.04197, -0.06995), float2(0.70697, -0.10470), float2(0.27870, -0.03647),
    float2(0.70063, 0.68839), float2(0.23288, -0.49436), float2(-0.80675, -0.27081),
    float2(0.55126, 0.05652), float2(-0.45572, 0.10564), float2(-0.43839, 0.80052),
    float2(-0.38706, 0.22421), float2(0.06853, -0.45618), float2(0.39404, -0.91531),
    float2(0.58644, -0.12622), float2(-0.29204, 0.35469), float2(0.04763, 0.45128),
    float2(-0.64371, -0.14085), float2(-0.81565, 0.14731), float2(0.02857, 0.79425),
    float2(0.37818, -0.49808), float2(0.15251, -0.29988), float2(0.23586, 0.12592),
    float2(0.11251, 0.57174), float2(-0.09035, -0.33306), float2(0.65743, -0.05346),
    float2(-0.79406, -0.47696), float2(-0.23634, -0.74779), float2(0.02581, 0.94073),
    float2(-0.28089, -0.48267), float2(0.14008, 0.50497), float2(0.48498, 0.72498),
    float2(-0.63539, 0.73983), float2(-0.24838, 0.00740), float2(0.80375, -0.31650),
    float2(-0.83951, -0.24459), float2(0.18932, 0.83899), float2(0.54989, 0.07340),
    float2(-0.17529, 0.50462), float2(-0.31432, -0.14658), float2(0.37725, -0.35915),
    float2(-0.84823, 0.22393), float2(-0.17387, 0.90149), float2(0.43766, -0.08186),
    float2(0.55103, -0.20757), float2(-0.89297, -0.32084), float2(0.06456, -0.19945),
    float2(0.07647, 0.46625), float2(-0.74562, -0.59476), float2(-0.53416, -0.49966),
    float2(0.05624, -0.28965), float2(0.30543, 0.16543), float2(0.21062, -0.52490),
    float2(-0.56171, -0.19414), float2(0.05308, -0.72573), float2(0.46803, 0.47326),
    float2(-0.12785, 0.65488), float2(-0.18913, -0.28488), float2(0.06893, -0.76162),
    float2(0.07692, -0.21902), float2(-0.27111, 0.26413), float2(-0.17499, 0.21420),
    float2(-0.09142, 0.20882), float2(-0.48432, -0.04494), float2(0.56102, -0.69290),
    float2(-0.14308, -0.95450), float2(-0.34050, -0.04920), float2(0.21042, 0.64643),
    float2(-0.01126, 0.75543), float2(-0.67703, 0.54987), float2(0.52861, -0.82657),
    float2(-0.69153, 0.43983), float2(0.60573, -0.42856), float2(0.23051, 0.12254),
    float2(-0.13549, 0.60332), float2(0.38272, -0.21309), float2(0.40103, -0.66343),
    float2(-0.53085, -0.47623), float2(0.34826, -0.48458), float2(-0.67547, 0.36134),
    float2(0.08868, 0.45618), float2(-0.19759, -0.95174), float2(-0.14362, 0.31452),
    float2(0.13705, 0.96873), float2(-0.38853, 0.54586), float2(-0.30149, 0.41584),
    float2(0.10789, -0.75114), float2(0.01462, -0.03505), float2(0.54554, 0.41410),
    float2(0.95375, -0.16867), float2(0.14141, -0.70559), float2(-0.42329, -0.68336),
    float2(-0.58316, 0.76985), float2(-0.14644, 0.98191), float2(0.47454, -0.17953),
    float2(0.23246, 0.39861), float2(-0.15272, -0.04822), float2(-0.72253, -0.43062),
    float2(0.03986, -0.76535), float2(0.62497, 0.68667), float2(0.75787, -0.23464),
    float2(0.19330, -0.73173), float2(-0.37080, 0.37039), float2(-0.94825, 0.16091),
    float2(0.51240, 0.14191), float2(0.16613, -0.36680), float2(-0.97689, -0.07934),
    float2(-0.43478, -0.18458), float2(-0.63244, -0.04375)
};

static const float2 kPoissonE315[32] = {
    float2(-0.66598, 0.36677), float2(0.65349, 0.36468), float2(0.36867, 0.60374),
    float2(-0.46241, 0.17531), float2(-0.18551, -0.37388), float2(-0.11268, 0.21485),
    float2(-0.23022, 0.47324), float2(0.50663, -0.36271), float2(-0.17512, 0.14564),
    float2(-0.74424, 0.58339), float2(0.42849, -0.86178), float2(-0.57196, -0.36906),
    float2(0.28730, 0.34903), float2(0.17640, -0.28163), float2(-0.12139, -0.05832),
    float2(0.89604, 0.21326), float2(-0.40760, -0.05089), float2(0.99575, -0.05170),
    float2(-0.14398, -0.89605), float2(0.44122, -0.60968), float2(0.25483, -0.12454),
    float2(-0.87650, 0.06773), float2(-0.62966, 0.52267), float2(0.38858, 0.76109),
    float2(0.08155, -0.92397), float2(0.48929, -0.84136), float2(0.59583, 0.06494),
    float2(0.51659, -0.43614), float2(-0.23447, -0.17804), float2(-0.52027, -0.46518),
    float2(0.89909, 0.35625), float2(-0.38513, -0.08728)
};

static const float2 kPoissonC3C1[32] = {
    float2(-0.87487, -0.17796), float2(-0.37625, 0.06906), float2(0.12311, 0.38019),
    float2(-0.01431, 0.85580), float2(-0.73594, 0.00081), float2(-0.04452, -0.98135),
    float2(0.35361, 0.53562), float2(0.59924, 0.64774), float2(-0.42325, -0.83270),
    float2(-0.64664, -0.51289), float2(-0.67929, 0.43719), float2(0.66460, -0.17932),
    float2(0.94700, -0.31577), float2(0.63948, -0.08986), float2(0.49944, 0.79963),
    float2(-0.02413, -0.53037), float2(0.09285, 0.68983), float2(-0.05918, 0.79121),
    float2(0.37869, -0.47366), float2(0.79692, -0.58278), float2(-0.69877, 0.48889),
    float2(0.69244, -0.28225), float2(-0.36633, 0.07632), float2(-0.66345, -0.45104),
    float2(0.49032, 0.01112), float2(-0.20731, 0.02681), float2(-0.47635, -0.20579),
    float2(0.03098, -0.38414), float2(0.06121, 0.86985), float2(-0.49217, 0.02126),
    float2(0.41693, -0.07839), float2(0.30243, -0.04847)
};

static const float2 kPoissonDE20[48] = {
    float2(-0.89401, 0.30536), float2(-0.12478, 0.75476), float2(0.22032, 0.74522),
    float2(0.21025, 0.47382), float2(0.61929, -0.15196), float2(0.33775, 0.29888),
    float2(-0.55849, -0.27335), float2(0.25553, -0.66610), float2(0.11187, 0.52677),
    float2(0.51470, 0.22852), float2(-0.88462, -0.11689), float2(0.57301, -0.07992),
    float2(-0.45736, -0.29702), float2(0.02479, 0.19009), float2(-0.16568, 0.36292),
    float2(-0.47452, -0.29785), float2(-0.70607, -0.04237), float2(0.40957, 0.17891),
    float2(-0.32077, -0.31739), float2(-0.06187, -0.94558), float2(0.37721, -0.21109),
    float2(0.55800, 0.45980), float2(-0.40467, -0.03522), float2(-0.15037, 0.74093),
    float2(-0.55874, 0.76520), float2(0.17957, -0.38779), float2(0.82820, 0.19975),
    float2(0.27114, -0.69094), float2(-0.12661, 0.02476), float2(-0.44134, 0.17667),
    float2(0.35547, 0.46151), float2(0.56580, -0.45566), float2(0.08761, 0.43875),
    float2(0.23270, -0.64081), float2(-0.58312, -0.54794), float2(0.23882, 0.58055),
    float2(0.08268, -0.93430), float2(0.31137, -0.22379), float2(-0.23091, 0.00280),
    float2(-0.15556, 0.34619), float2(0.78680, 0.40638), float2(-0.57131, -0.30852),
    float2(0.09351, 0.49010), float2(0.70850, 0.31767), float2(0.32625, -0.10360),
    float2(0.24890, -0.77868), float2(-0.64614, -0.15494), float2(-0.05209, 0.40512)
};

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

struct SocketPassDenseOut {
    float4 Albedo   : SV_Target0;
    float4 Normal   : SV_Target1;
    float4 Material : SV_Target2;
    float2 Velocity : SV_Target3;
};
float2 OctWrapSocketPassDense(float2 v) { return (1.0 - abs(v.yx)) * float2(v.x >= 0 ? 1 : -1, v.y >= 0 ? 1 : -1); }
float2 OctEncodeSocketPassDense(float3 n) {
    n /= (abs(n.x) + abs(n.y) + abs(n.z));
    n.xy = n.z >= 0 ? n.xy : OctWrapSocketPassDense(n.xy);
    return n.xy * 0.5 + 0.5;
}
SocketPassDenseOut MainSocketPassDense(float4 pos : SV_Position, float3 nrm : NORMAL, float2 uv : TEXCOORD0, float4 curClip : TEXCOORD1, float4 prevClip : TEXCOORD2) {
    SocketPassDenseOut o;
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(4.0, 1.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 0.98, albedo.a);
    o.Normal = float4(OctEncodeSocketPassDense(n), saturate(gRoughnessScale * 0.9), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.25, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
    return o;
}

float3 AcesReplicaPassOrdered(float3 x) { return saturate((x * (2.601 * x + 0.029)) / (x * (2.445 * x + 0.590) + 0.141)); }
float3 HableReplicaPassOrdered(float3 x) {
    const float A = 0.157, B = 0.476, C = 0.111, D = 0.213, E = 0.025, F = 0.295;
    return ((x * (A * x + C * B) + D * E) / (x * (A * x + B) + D * F)) - E / F;
}
float3 TonemapReplicaPassOrdered(float3 hdr, float exposure, Texture3D lut, SamplerState s) {
    float3 c = hdr * exposure;
    c = lerp(AcesReplicaPassOrdered(c), HableReplicaPassOrdered(c) / HableReplicaPassOrdered(float3(10.54, 10.83, 10.49)), 0.08);
    c = pow(c, 1.0 / 2.2);
    return lut.Sample(s, c * (31.0 / 32.0) + 0.5 / 32.0).rgb;
}

float3 KarisSocketPass(float3 c) { return c / (1.0 + dot(c, float3(0.2126, 0.7152, 0.0722))); }
float3 DownSocketPass(Texture2D src, SamplerState s, float2 uv, float2 texel) {
    float3 a = src.Sample(s, uv + texel * float2(-2, -2)).rgb, b = src.Sample(s, uv + texel * float2(0, -2)).rgb, c = src.Sample(s, uv + texel * float2(2, -2)).rgb;
    float3 d = src.Sample(s, uv + texel * float2(-1, -1)).rgb, e = src.Sample(s, uv + texel * float2(1, -1)).rgb;
    float3 f = src.Sample(s, uv + texel * float2(-2, 0)).rgb, g = src.Sample(s, uv).rgb, h = src.Sample(s, uv + texel * float2(2, 0)).rgb;
    float3 i = src.Sample(s, uv + texel * float2(-1, 1)).rgb, j = src.Sample(s, uv + texel * float2(1, 1)).rgb;
    float3 k = src.Sample(s, uv + texel * float2(-2, 2)).rgb, l = src.Sample(s, uv + texel * float2(0, 2)).rgb, m = src.Sample(s, uv + texel * float2(2, 2)).rgb;
    float3 g0 = KarisSocketPass((a + b + f + g) * 0.25), g1 = KarisSocketPass((b + c + g + h) * 0.25), g2 = KarisSocketPass((f + g + k + l) * 0.25), g3 = KarisSocketPass((g + h + l + m) * 0.25), g4 = KarisSocketPass((d + e + i + j) * 0.25);
    return g0 * 0.125 + g1 * 0.125 + g2 * 0.125 + g3 * 0.125 + g4 * 0.5;
}
float3 UpSocketPass(Texture2D src, SamplerState s, float2 uv, float2 texel, float radius) {
    float4 o = texel.xyxy * float4(1, 1, -1, 0) * radius;
    float3 sum = src.Sample(s, uv - o.xy).rgb + 2 * src.Sample(s, uv - o.wy).rgb + src.Sample(s, uv + o.zy).rgb;
    sum += 2 * src.Sample(s, uv - o.xw).rgb + 4 * src.Sample(s, uv).rgb + 2 * src.Sample(s, uv + o.xw).rgb;
    sum += src.Sample(s, uv - o.zy).rgb + 2 * src.Sample(s, uv + o.wy).rgb + src.Sample(s, uv + o.xy).rgb;
    return sum * (1.0 / 16.0);
}

static const float2 kPoissonCE55[96] = {
    float2(-0.68691, -0.45701), float2(0.82726, -0.31298), float2(-0.70330, -0.14669),
    float2(-0.44839, -0.81487), float2(-0.46329, -0.58584), float2(0.70180, -0.24561),
    float2(-0.45433, 0.09680), float2(0.20351, 0.21873), float2(-0.63425, 0.23151),
    float2(0.33228, 0.13654), float2(0.56444, -0.03977), float2(0.22304, 0.23465),
    float2(0.82788, 0.33585), float2(0.89599, -0.13256), float2(-0.54832, -0.63401),
    float2(-0.84576, -0.29655), float2(0.71721, -0.36556), float2(0.75955, -0.30849),
    float2(-0.65773, 0.72432), float2(-0.48914, -0.73913), float2(-0.38034, 0.51306),
    float2(0.42560, 0.03720), float2(0.58013, 0.74355), float2(-0.79275, 0.02871),
    float2(-0.27215, -0.19680), float2(-0.50268, -0.62075), float2(-0.30808, -0.09318),
    float2(-0.79551, -0.34875), float2(0.41248, -0.51810), float2(-0.87963, -0.34917),
    float2(-0.75871, 0.10244), float2(0.68253, 0.55110), float2(-0.06024, -0.00068),
    float2(0.06987, -0.77367), float2(-0.21022, -0.22513), float2(-0.04773, -0.38791),
    float2(0.15637, -0.71932), float2(-0.70829, 0.20008), float2(-0.82654, -0.55376),
    float2(0.60216, -0.17070), float2(-0.10316, -0.62816), float2(0.78908, 0.39849),
    float2(0.27083, 0.76665), float2(0.69341, -0.55276), float2(0.88348, -0.12740),
    float2(-0.78681, -0.30078), float2(0.05167, -0.60383), float2(-0.56035, 0.35440),
    float2(0.43692, 0.08254), float2(-0.22482, -0.69780), float2(0.05668, -0.33837),
    float2(-0.69004, 0.38471), float2(0.39164, 0.21410), float2(0.17232, 0.74510),
    float2(-0.02059, -0.00751), float2(0.46088, -0.43851), float2(-0.00016, 0.08991),
    float2(0.35724, 0.91662), float2(-0.89276, -0.10159), float2(-0.07965, 0.56132),
    float2(0.45838, 0.88159), float2(-0.98425, 0.02112), float2(0.59679, -0.42684),
    float2(0.32227, 0.74777), float2(-0.05090, -0.43969), float2(-0.47401, 0.59768),
    float2(0.80935, 0.21846), float2(-0.15736, -0.44754), float2(0.25756, -0.04601),
    float2(-0.86914, -0.49218), float2(0.05580, -0.73647), float2(0.19229, -0.09963),
    float2(0.07071, 0.14801), float2(-0.14808, 0.07480), float2(0.62313, 0.52306),
    float2(0.10717, -0.94879), float2(0.62963, -0.28675), float2(0.51264, -0.34746),
    float2(-0.11331, 0.17128), float2(0.55320, 0.08021), float2(-0.60665, -0.22916),
    float2(-0.38703, -0.46492), float2(0.87573, 0.19763), float2(0.67572, -0.56642),
    float2(-0.01911, -0.11332), float2(0.23925, -0.58102), float2(-0.51608, 0.76511),
    float2(-0.06913, 0.53100), float2(-0.89045, 0.12751), float2(-0.40122, 0.13342),
    float2(0.42743, 0.27287), float2(-0.02662, 0.60550), float2(0.24453, -0.57633),
    float2(0.81908, -0.56219), float2(-0.71911, -0.00996), float2(0.64334, -0.73613)
};

static const float3 kSsaoKernelEntryPass[32] = {
    float3(0.06050, -0.05669, 0.05591),
    float3(-0.06472, -0.02124, 0.07441),
    float3(0.03739, 0.07439, 0.06151),
    float3(-0.02789, 0.06423, 0.08210),
    float3(-0.06429, 0.06584, 0.06739),
    float3(0.08999, 0.08188, 0.00863),
    float3(0.07939, -0.08386, 0.06320),
    float3(-0.12157, -0.06779, 0.03308),
    float3(0.13270, -0.04712, 0.06771),
    float3(-0.00254, 0.05051, 0.16355),
    float3(0.00656, 0.10138, 0.15806),
    float3(0.12435, -0.13023, 0.10077),
    float3(0.06896, -0.14280, 0.16182),
    float3(0.05455, -0.12231, 0.20937),
    float3(-0.18480, 0.16754, 0.10912),
    float3(0.12768, 0.18846, 0.19193),
    float3(0.21528, 0.21439, 0.11540),
    float3(-0.25787, -0.08557, 0.22694),
    float3(0.02020, 0.35339, 0.15083),
    float3(0.31754, 0.25750, 0.08358),
    float3(-0.32800, -0.01944, 0.30975),
    float3(-0.44260, 0.13121, 0.15698),
    float3(0.48282, 0.13564, 0.15660),
    float3(0.34042, -0.28654, 0.34809),
    float3(0.00229, -0.34814, 0.49632),
    float3(0.45088, -0.32470, 0.33599),
    float3(0.39836, -0.43079, 0.37089),
    float3(0.35348, -0.64997, 0.03541),
    float3(0.25819, 0.40585, 0.62549),
    float3(-0.20958, -0.64653, 0.49220),
    float3(-0.48021, 0.74720, 0.07070),
    float3(-0.71266, 0.13423, 0.60533)
};
float SsaoEntryPass(float2 uv, float3 viewPos, float3 viewNrm, float2 noiseScale) {
    float3 rv = gNoise.Sample(gPointWrap, uv * noiseScale).xyz * 2.0 - 1.0;
    float3 t = normalize(rv - viewNrm * dot(rv, viewNrm));
    float3x3 tbn = float3x3(t, cross(viewNrm, t), viewNrm);
    float occ = 0.0;
    [unroll]
    for (int i = 0; i < 32; ++i) {
        float3 sp = viewPos + mul(kSsaoKernelEntryPass[i], tbn) * 1.0;
        float4 pp = mul(gProj, float4(sp, 1.0));
        float2 suv = pp.xy / pp.w * float2(0.5, -0.5) + 0.5;
        float d = gLinearDepth.SampleLevel(gPointClamp, suv, 0);
        occ += (d <= sp.z - 0.04 ? 1.0 : 0.0) * smoothstep(0.0, 1.0, 0.75 / abs(viewPos.z - d));
    }
    return 1.0 - occ / 32.0;
}

static const float3 kSsaoKernelIslandPass[48] = {
    float3(0.01853, 0.06987, 0.06910),
    float3(-0.02038, 0.09707, 0.01552),
    float3(0.00422, -0.08743, 0.05150),
    float3(-0.08959, -0.05070, 0.01087),
    float3(0.03503, -0.06880, 0.07300),
    float3(0.01581, 0.09748, 0.04792),
    float3(-0.06549, -0.03139, 0.08796),
    float3(-0.04508, 0.00197, 0.11027),
    float3(-0.04597, 0.09293, 0.06983),
    float3(0.00916, 0.12866, 0.02632),
    float3(-0.10618, 0.03582, 0.08235),
    float3(-0.01841, -0.00674, 0.14595),
    float3(-0.09852, -0.03531, 0.11602),
    float3(-0.07016, -0.14451, 0.04188),
    float3(0.08599, 0.09437, 0.12196),
    float3(0.13178, 0.08195, 0.10594),
    float3(-0.11520, -0.11430, 0.11689),
    float3(0.06877, -0.19862, 0.03380),
    float3(0.12317, 0.17262, 0.07976),
    float3(0.05790, 0.17524, 0.15501),
    float3(-0.10567, -0.22684, 0.05515),
    float3(0.26073, -0.02181, 0.07530),
    float3(-0.18711, 0.13459, 0.17445),
    float3(-0.19134, -0.20250, 0.12811),
    float3(-0.17466, -0.16508, 0.21878),
    float3(-0.27943, -0.02882, 0.19880),
    float3(-0.31455, -0.14903, 0.10674),
    float3(0.08011, 0.22899, 0.29865),
    float3(0.18245, -0.32561, 0.16040),
    float3(-0.23922, 0.14457, 0.32480),
    float3(0.02575, 0.44418, 0.07713),
    float3(0.03543, 0.29820, 0.36854),
    float3(0.33803, 0.06233, 0.36311),
    float3(-0.14118, 0.42192, 0.27944),
    float3(0.37625, -0.03227, 0.40201),
    float3(-0.14040, 0.29500, 0.47744),
    float3(-0.56706, 0.16152, 0.14103),
    float3(-0.50201, 0.38594, 0.04436),
    float3(0.55234, 0.26376, 0.25755),
    float3(0.39237, -0.05808, 0.56966),
    float3(0.59655, -0.39457, 0.11863),
    float3(0.57997, 0.31770, 0.36771),
    float3(0.40617, 0.47333, 0.48332),
    float3(-0.61292, -0.40278, 0.37177),
    float3(0.04796, -0.60908, 0.59990),
    float3(0.52494, -0.60980, 0.38275),
    float3(-0.12119, -0.91159, 0.11329),
    float3(0.62354, -0.28787, 0.67490)
};
float SsaoIslandPass(float2 uv, float3 viewPos, float3 viewNrm, float2 noiseScale) {
    float3 rv = gNoise.Sample(gPointWrap, uv * noiseScale).xyz * 2.0 - 1.0;
    float3 t = normalize(rv - viewNrm * dot(rv, viewNrm));
    float3x3 tbn = float3x3(t, cross(viewNrm, t), viewNrm);
    float occ = 0.0;
    [unroll]
    for (int i = 0; i < 48; ++i) {
        float3 sp = viewPos + mul(kSsaoKernelIslandPass[i], tbn) * 0.4;
        float4 pp = mul(gProj, float4(sp, 1.0));
        float2 suv = pp.xy / pp.w * float2(0.5, -0.5) + 0.5;
        float d = gLinearDepth.SampleLevel(gPointClamp, suv, 0);
        occ += (d <= sp.z - 0.025 ? 1.0 : 0.0) * smoothstep(0.0, 1.0, 1.0 / abs(viewPos.z - d));
    }
    return 1.0 - occ / 48.0;
}

struct NodePassOrderedOut {
    float4 Albedo   : SV_Target0;
    float4 Normal   : SV_Target1;
    float4 Material : SV_Target2;
    float2 Velocity : SV_Target3;
};
float2 OctWrapNodePassOrdered(float2 v) { return (1.0 - abs(v.yx)) * float2(v.x >= 0 ? 1 : -1, v.y >= 0 ? 1 : -1); }
float2 OctEncodeNodePassOrdered(float3 n) {
    n /= (abs(n.x) + abs(n.y) + abs(n.z));
    n.xy = n.z >= 0 ? n.xy : OctWrapNodePassOrdered(n.xy);
    return n.xy * 0.5 + 0.5;
}
NodePassOrderedOut MainNodePassOrdered(float4 pos : SV_Position, float3 nrm : NORMAL, float2 uv : TEXCOORD0, float4 curClip : TEXCOORD1, float4 prevClip : TEXCOORD2) {
    NodePassOrderedOut o;
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(1.0, 4.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 1.0, albedo.a);
    o.Normal = float4(OctEncodeNodePassOrdered(n), saturate(gRoughnessScale * 1.1), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.0, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
    return o;
}

struct ReplicaPassStableOut {
    float4 Albedo   : SV_Target0;
    float4 Normal   : SV_Target1;
    float4 Material : SV_Target2;
    float2 Velocity : SV_Target3;
};
float2 OctWrapReplicaPassStable(float2 v) { return (1.0 - abs(v.yx)) * float2(v.x >= 0 ? 1 : -1, v.y >= 0 ? 1 : -1); }
float2 OctEncodeReplicaPassStable(float3 n) {
    n /= (abs(n.x) + abs(n.y) + abs(n.z));
    n.xy = n.z >= 0 ? n.xy : OctWrapReplicaPassStable(n.xy);
    return n.xy * 0.5 + 0.5;
}
ReplicaPassStableOut MainReplicaPassStable(float4 pos : SV_Position, float3 nrm : NORMAL, float2 uv : TEXCOORD0, float4 curClip : TEXCOORD1, float4 prevClip : TEXCOORD2) {
    ReplicaPassStableOut o;
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(4.0, 4.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 0.98, albedo.a);
    o.Normal = float4(OctEncodeReplicaPassStable(n), saturate(gRoughnessScale * 0.9), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.0, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
    return o;
}

float3 KarisTicketPassLinear(float3 c) { return c / (1.0 + dot(c, float3(0.2126, 0.7152, 0.0722))); }
float3 DownTicketPassLinear(Texture2D src, SamplerState s, float2 uv, float2 texel) {
    float3 a = src.Sample(s, uv + texel * float2(-2, -2)).rgb, b = src.Sample(s, uv + texel * float2(0, -2)).rgb, c = src.Sample(s, uv + texel * float2(2, -2)).rgb;
    float3 d = src.Sample(s, uv + texel * float2(-1, -1)).rgb, e = src.Sample(s, uv + texel * float2(1, -1)).rgb;
    float3 f = src.Sample(s, uv + texel * float2(-2, 0)).rgb, g = src.Sample(s, uv).rgb, h = src.Sample(s, uv + texel * float2(2, 0)).rgb;
    float3 i = src.Sample(s, uv + texel * float2(-1, 1)).rgb, j = src.Sample(s, uv + texel * float2(1, 1)).rgb;
    float3 k = src.Sample(s, uv + texel * float2(-2, 2)).rgb, l = src.Sample(s, uv + texel * float2(0, 2)).rgb, m = src.Sample(s, uv + texel * float2(2, 2)).rgb;
    float3 g0 = KarisTicketPassLinear((a + b + f + g) * 0.25), g1 = KarisTicketPassLinear((b + c + g + h) * 0.25), g2 = KarisTicketPassLinear((f + g + k + l) * 0.25), g3 = KarisTicketPassLinear((g + h + l + m) * 0.25), g4 = KarisTicketPassLinear((d + e + i + j) * 0.25);
    return g0 * 0.125 + g1 * 0.125 + g2 * 0.125 + g3 * 0.125 + g4 * 0.5;
}
float3 UpTicketPassLinear(Texture2D src, SamplerState s, float2 uv, float2 texel, float radius) {
    float4 o = texel.xyxy * float4(1, 1, -1, 0) * radius;
    float3 sum = src.Sample(s, uv - o.xy).rgb + 2 * src.Sample(s, uv - o.wy).rgb + src.Sample(s, uv + o.zy).rgb;
    sum += 2 * src.Sample(s, uv - o.xw).rgb + 4 * src.Sample(s, uv).rgb + 2 * src.Sample(s, uv + o.xw).rgb;
    sum += src.Sample(s, uv - o.zy).rgb + 2 * src.Sample(s, uv + o.wy).rgb + src.Sample(s, uv + o.xy).rgb;
    return sum * (1.0 / 16.0);
}

float3 KarisRegionPassLite(float3 c) { return c / (1.0 + dot(c, float3(0.2126, 0.7152, 0.0722))); }
float3 DownRegionPassLite(Texture2D src, SamplerState s, float2 uv, float2 texel) {
    float3 a = src.Sample(s, uv + texel * float2(-2, -2)).rgb, b = src.Sample(s, uv + texel * float2(0, -2)).rgb, c = src.Sample(s, uv + texel * float2(2, -2)).rgb;
    float3 d = src.Sample(s, uv + texel * float2(-1, -1)).rgb, e = src.Sample(s, uv + texel * float2(1, -1)).rgb;
    float3 f = src.Sample(s, uv + texel * float2(-2, 0)).rgb, g = src.Sample(s, uv).rgb, h = src.Sample(s, uv + texel * float2(2, 0)).rgb;
    float3 i = src.Sample(s, uv + texel * float2(-1, 1)).rgb, j = src.Sample(s, uv + texel * float2(1, 1)).rgb;
    float3 k = src.Sample(s, uv + texel * float2(-2, 2)).rgb, l = src.Sample(s, uv + texel * float2(0, 2)).rgb, m = src.Sample(s, uv + texel * float2(2, 2)).rgb;
    float3 g0 = KarisRegionPassLite((a + b + f + g) * 0.25), g1 = KarisRegionPassLite((b + c + g + h) * 0.25), g2 = KarisRegionPassLite((f + g + k + l) * 0.25), g3 = KarisRegionPassLite((g + h + l + m) * 0.25), g4 = KarisRegionPassLite((d + e + i + j) * 0.25);
    return g0 * 0.125 + g1 * 0.125 + g2 * 0.125 + g3 * 0.125 + g4 * 0.5;
}
float3 UpRegionPassLite(Texture2D src, SamplerState s, float2 uv, float2 texel, float radius) {
    float4 o = texel.xyxy * float4(1, 1, -1, 0) * radius;
    float3 sum = src.Sample(s, uv - o.xy).rgb + 2 * src.Sample(s, uv - o.wy).rgb + src.Sample(s, uv + o.zy).rgb;
    sum += 2 * src.Sample(s, uv - o.xw).rgb + 4 * src.Sample(s, uv).rgb + 2 * src.Sample(s, uv + o.xw).rgb;
    sum += src.Sample(s, uv - o.zy).rgb + 2 * src.Sample(s, uv + o.wy).rgb + src.Sample(s, uv + o.xy).rgb;
    return sum * (1.0 / 16.0);
}

static const float2 kPoisson6750[96] = {
    float2(0.81398, 0.03310), float2(0.85272, -0.35775), float2(0.00744, 0.69663),
    float2(-0.22095, -0.25876), float2(-0.21610, -0.88584), float2(0.07194, 0.59531),
    float2(0.57962, 0.10511), float2(-0.45586, 0.51078), float2(0.52430, 0.58418),
    float2(0.29790, -0.26468), float2(0.83152, 0.21333), float2(-0.14030, 0.36122),
    float2(-0.79953, 0.36981), float2(-0.94155, -0.08385), float2(-0.19886, -0.48989),
    float2(0.87490, 0.24721), float2(0.50964, 0.24291), float2(0.21210, 0.02220),
    float2(-0.12290, 0.78126), float2(0.87353, -0.06909), float2(-0.01975, -0.73158),
    float2(0.50294, -0.30259), float2(0.33371, -0.17765), float2(-0.18266, -0.62004),
    float2(0.41062, 0.72567), float2(0.32941, -0.83261), float2(-0.50344, 0.73789),
    float2(-0.63075, -0.52496), float2(-0.86649, -0.15106), float2(0.05965, -0.86314),
    float2(-0.95578, 0.25517), float2(-0.57348, -0.05532), float2(-0.20679, 0.92719),
    float2(0.60701, 0.22977), float2(-0.92704, 0.04107), float2(0.79598, 0.30310),
    float2(-0.59924, -0.02495), float2(0.12211, -0.08319), float2(-0.44445, 0.04001),
    float2(0.44696, 0.46181), float2(0.68552, 0.53274), float2(-0.28264, -0.76856),
    float2(0.41457, 0.79253), float2(-0.84184, -0.49060), float2(0.81035, 0.16802),
    float2(-0.67976, -0.33287), float2(0.10132, -0.76245), float2(0.22940, 0.58280),
    float2(0.23185, -0.40546), float2(0.51680, -0.23197), float2(0.47404, -0.67152),
    float2(-0.86510, -0.34981), float2(-0.04580, 0.08593), float2(-0.15546, 0.95060),
    float2(-0.51551, -0.43716), float2(0.92774, -0.01060), float2(0.25293, -0.48548),
    float2(0.54994, -0.66686), float2(-0.22624, -0.33965), float2(0.48513, 0.49131),
    float2(0.53242, 0.42866), float2(0.54452, -0.16050), float2(-0.31612, -0.30722),
    float2(0.71397, 0.26872), float2(-0.47046, 0.00616), float2(-0.43620, 0.05662),
    float2(-0.89630, 0.36545), float2(0.10992, 0.57875), float2(0.59273, 0.39767),
    float2(0.18427, -0.22046), float2(0.69456, -0.56940), float2(0.55927, -0.09121),
    float2(-0.63305, -0.44216), float2(-0.19755, -0.23525), float2(0.67868, -0.27312),
    float2(0.63452, -0.53767), float2(-0.06254, 0.60014), float2(-0.71090, 0.27683),
    float2(-0.33468, 0.90942), float2(0.15425, -0.35526), float2(0.45718, 0.36786),
    float2(-0.36219, -0.21230), float2(0.90338, -0.42517), float2(-0.23905, 0.26745),
    float2(0.76227, -0.22656), float2(-0.40086, -0.88106), float2(0.88666, 0.35602),
    float2(0.12312, 0.69903), float2(0.03166, 0.83321), float2(-0.19213, -0.06021),
    float2(0.41990, 0.22568), float2(-0.27699, 0.76452), float2(-0.13468, -0.71032),
    float2(0.88527, 0.25185), float2(-0.04894, -0.18974), float2(-0.54082, -0.63927)
};

