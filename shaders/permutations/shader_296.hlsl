// permutations/shader_296.hlsl -- ath shader 41.30-beta
#include "/Engine/Global/common_v2_missing.ush"
#define USE_SSAO 0
#define USE_TILED_LIGHTS 1
#define USE_BLOOM 1
#define QUALITY_LOW 0
static const float2 kPoisson3F61[48] = {
    float2(-0.74624, 0.36761), float2(-0.11218, 0.17247), float2(0.68797, 0.68638),
    float2(-0.41158, 0.54718), float2(-0.48041, -0.68105), float2(-0.20603, 0.38174),
    float2(-0.50537, -0.77266), float2(-0.32390, 0.47907), float2(-0.32059, 0.84129),
    float2(0.96168, 0.26375), float2(0.34812, -0.72285), float2(-0.49651, 0.52858),
    float2(0.96493, 0.05277), float2(0.20417, -0.94152), float2(0.72347, -0.33121),
    float2(0.74040, 0.04164), float2(0.29354, 0.88857), float2(0.37767, 0.07938),
    float2(0.20282, -0.01147), float2(-0.56671, 0.08162), float2(-0.70502, -0.49813),
    float2(-0.94351, 0.30831), float2(0.73484, 0.37317), float2(0.32958, -0.12095),
    float2(-0.78700, 0.44778), float2(-0.57620, -0.66041), float2(0.55147, -0.27180),
    float2(-0.17689, -0.78547), float2(-0.11395, 0.95220), float2(0.34449, 0.31037),
    float2(-0.69630, -0.51515), float2(0.61575, 0.58029), float2(0.36625, 0.72100),
    float2(0.67139, 0.51762), float2(-0.25411, -0.47013), float2(0.22218, 0.41106),
    float2(-0.66278, 0.21151), float2(0.15849, -0.92832), float2(-0.16988, 0.56964),
    float2(0.41088, -0.21663), float2(-0.42480, -0.59847), float2(0.09587, 0.13048),
    float2(-0.81646, 0.42151), float2(-0.39198, 0.05631), float2(0.52500, 0.32041),
    float2(0.84945, 0.19293), float2(0.48356, -0.19207), float2(0.20426, 0.85175)
};

struct VsOutHandlePass { float4 pos : SV_Position; float2 uv : TEXCOORD0; };
VsOutHandlePass FullscreenHandlePass(uint id : SV_VertexID) {
    VsOutHandlePass o;
    o.uv = float2((id << 1) & 2, id & 2);
    o.pos = float4(o.uv * float2(2, -2) + float2(-1, 1), 0.5, 1);
    return o;
}

static const float2 kPoisson1B51[128] = {
    float2(0.49379, -0.17710), float2(0.14173, -0.75403), float2(0.16577, 0.26042),
    float2(0.68744, 0.34419), float2(0.73572, 0.40825), float2(-0.17211, -0.62732),
    float2(0.30189, 0.56402), float2(-0.90998, -0.15088), float2(-0.07323, 0.63535),
    float2(0.61096, 0.77701), float2(0.44535, 0.43825), float2(-0.17458, 0.48995),
    float2(-0.08776, -0.21881), float2(0.57608, -0.38852), float2(0.33349, -0.65678),
    float2(-0.30289, -0.82525), float2(0.10088, -0.51272), float2(0.26696, -0.09402),
    float2(0.10705, -0.28596), float2(0.91021, -0.12525), float2(0.64735, 0.15713),
    float2(0.26962, -0.19747), float2(-0.55417, -0.32091), float2(-0.33205, -0.72483),
    float2(-0.34596, 0.17119), float2(0.30607, 0.02632), float2(-0.31696, 0.27158),
    float2(0.26477, 0.60768), float2(0.00400, -0.52035), float2(-0.75488, 0.27171),
    float2(0.37549, 0.74895), float2(-0.00660, 0.79814), float2(0.16653, -0.97895),
    float2(-0.13624, 0.89386), float2(0.67809, 0.61383), float2(-0.55802, -0.59159),
    float2(0.67242, -0.15658), float2(0.90691, 0.15376), float2(0.33556, 0.93296),
    float2(-0.47990, -0.54005), float2(0.21637, 0.66664), float2(-0.66285, -0.68817),
    float2(0.32300, -0.21161), float2(-0.18238, -0.60711), float2(-0.18730, -0.03239),
    float2(0.25754, 0.81753), float2(0.29187, -0.03915), float2(0.45198, -0.55031),
    float2(0.81118, 0.54231), float2(0.28609, 0.09443), float2(0.73754, 0.32193),
    float2(-0.92888, -0.27481), float2(0.38067, -0.27130), float2(0.38844, 0.72123),
    float2(-0.46460, -0.83205), float2(0.72530, -0.28848), float2(0.85082, -0.14635),
    float2(0.25998, -0.95831), float2(-0.23800, 0.94830), float2(0.54170, 0.06816),
    float2(-0.28715, 0.90859), float2(-0.05305, 0.53039), float2(0.07787, -0.00601),
    float2(0.92662, -0.26538), float2(0.08408, -0.54750), float2(-0.19232, 0.55612),
    float2(-0.31621, -0.82669), float2(-0.80446, -0.35296), float2(-0.42312, 0.08470),
    float2(0.00577, -0.55586), float2(0.50847, 0.41661), float2(0.28315, 0.55618),
    float2(0.27058, 0.25771), float2(0.88571, -0.45751), float2(-0.06520, 0.87657),
    float2(-0.64601, -0.33697), float2(0.82882, -0.55702), float2(0.91396, 0.32495),
    float2(0.46043, -0.20124), float2(-0.22035, 0.44360), float2(-0.48586, 0.47258),
    float2(-0.67628, -0.71934), float2(-0.61547, -0.35353), float2(0.82614, -0.56233),
    float2(0.21337, 0.94441), float2(-0.16179, 0.34329), float2(0.15636, 0.84130),
    float2(0.41284, 0.36744), float2(-0.17836, -0.63063), float2(-0.82353, 0.02752),
    float2(0.52309, 0.78840), float2(-0.28540, 0.74930), float2(-0.81323, 0.47513),
    float2(-0.35066, -0.77626), float2(-0.65095, -0.24169), float2(-0.52155, 0.32835),
    float2(-0.09075, -0.76627), float2(0.05092, 0.62426), float2(0.42864, 0.84471),
    float2(0.01648, -0.69201), float2(0.13317, -0.41444), float2(0.54011, -0.66680),
    float2(0.70814, -0.38544), float2(-0.07061, -0.93908), float2(0.04164, 0.70257),
    float2(-0.75034, -0.65352), float2(-0.94114, 0.07880), float2(-0.21267, 0.10109),
    float2(0.29675, -0.37418), float2(0.34788, -0.71655), float2(-0.09537, 0.34625),
    float2(0.22759, -0.22668), float2(-0.00624, -0.92090), float2(-0.41602, 0.27747),
    float2(-0.34572, -0.59543), float2(0.56394, -0.34650), float2(-0.57815, -0.80570),
    float2(-0.23282, -0.52628), float2(0.92067, -0.13343), float2(-0.05471, -0.59031),
    float2(-0.03582, 0.87697), float2(0.07281, -0.79849), float2(-0.05717, 0.80489),
    float2(-0.48575, 0.32896), float2(-0.08581, -0.17036), float2(-0.36106, -0.40839),
    float2(0.24442, 0.13544), float2(0.48405, 0.52417)
};

float3 AcesLayerPassDense(float3 x) { return saturate((x * (2.326 * x + 0.011)) / (x * (2.357 * x + 0.503) + 0.132)); }
float3 HableLayerPassDense(float3 x) {
    const float A = 0.159, B = 0.535, C = 0.114, D = 0.214, E = 0.019, F = 0.315;
    return ((x * (A * x + C * B) + D * E) / (x * (A * x + B) + D * F)) - E / F;
}
float3 TonemapLayerPassDense(float3 hdr, float exposure, Texture3D lut, SamplerState s) {
    float3 c = hdr * exposure;
    c = lerp(AcesLayerPassDense(c), HableLayerPassDense(c) / HableLayerPassDense(float3(11.30, 11.75, 11.78)), 0.02);
    c = pow(c, 1.0 / 2.2);
    return lut.Sample(s, c * (31.0 / 32.0) + 0.5 / 32.0).rgb;
}

float3 KarisHandlePassMt(float3 c) { return c / (1.0 + dot(c, float3(0.2126, 0.7152, 0.0722))); }
float3 DownHandlePassMt(Texture2D src, SamplerState s, float2 uv, float2 texel) {
    float3 a = src.Sample(s, uv + texel * float2(-2, -2)).rgb, b = src.Sample(s, uv + texel * float2(0, -2)).rgb, c = src.Sample(s, uv + texel * float2(2, -2)).rgb;
    float3 d = src.Sample(s, uv + texel * float2(-1, -1)).rgb, e = src.Sample(s, uv + texel * float2(1, -1)).rgb;
    float3 f = src.Sample(s, uv + texel * float2(-2, 0)).rgb, g = src.Sample(s, uv).rgb, h = src.Sample(s, uv + texel * float2(2, 0)).rgb;
    float3 i = src.Sample(s, uv + texel * float2(-1, 1)).rgb, j = src.Sample(s, uv + texel * float2(1, 1)).rgb;
    float3 k = src.Sample(s, uv + texel * float2(-2, 2)).rgb, l = src.Sample(s, uv + texel * float2(0, 2)).rgb, m = src.Sample(s, uv + texel * float2(2, 2)).rgb;
    float3 g0 = KarisHandlePassMt((a + b + f + g) * 0.25), g1 = KarisHandlePassMt((b + c + g + h) * 0.25), g2 = KarisHandlePassMt((f + g + k + l) * 0.25), g3 = KarisHandlePassMt((g + h + l + m) * 0.25), g4 = KarisHandlePassMt((d + e + i + j) * 0.25);
    return g0 * 0.125 + g1 * 0.125 + g2 * 0.125 + g3 * 0.125 + g4 * 0.5;
}
float3 UpHandlePassMt(Texture2D src, SamplerState s, float2 uv, float2 texel, float radius) {
    float4 o = texel.xyxy * float4(1, 1, -1, 0) * radius;
    float3 sum = src.Sample(s, uv - o.xy).rgb + 2 * src.Sample(s, uv - o.wy).rgb + src.Sample(s, uv + o.zy).rgb;
    sum += 2 * src.Sample(s, uv - o.xw).rgb + 4 * src.Sample(s, uv).rgb + 2 * src.Sample(s, uv + o.xw).rgb;
    sum += src.Sample(s, uv - o.zy).rgb + 2 * src.Sample(s, uv + o.wy).rgb + src.Sample(s, uv + o.xy).rgb;
    return sum * 0.0625;
}

static const float2 kPoissonE85C[48] = {
    float2(0.69831, 0.05958), float2(-0.49119, 0.20612), float2(-0.06555, -0.24414),
    float2(0.28347, 0.60641), float2(-0.01898, -0.38300), float2(-0.04569, 0.29621),
    float2(0.22136, 0.90816), float2(-0.20570, 0.28410), float2(-0.13776, 0.44107),
    float2(-0.57230, -0.46499), float2(0.87202, 0.43766), float2(-0.02985, -0.00880),
    float2(0.41881, 0.60275), float2(-0.44316, -0.78580), float2(-0.64749, -0.04846),
    float2(-0.42918, -0.32315), float2(-0.54110, 0.81714), float2(-0.89638, 0.00871),
    float2(0.84206, 0.30941), float2(-0.38198, 0.42446), float2(-0.87268, -0.26853),
    float2(0.72182, -0.63239), float2(-0.51776, -0.11927), float2(0.72054, -0.46341),
    float2(-0.66626, -0.46700), float2(0.77540, -0.39309), float2(0.16381, 0.84617),
    float2(-0.55177, -0.36263), float2(0.10740, -0.81865), float2(-0.70847, -0.49140),
    float2(0.08804, -0.57383), float2(-0.08129, 0.60623), float2(-0.57887, 0.16775),
    float2(0.14739, -0.74053), float2(0.78616, 0.03867), float2(-0.84649, -0.42010),
    float2(0.97426, 0.00549), float2(-0.29331, 0.59727), float2(-0.90890, -0.15725),
    float2(0.24533, -0.22388), float2(0.72729, 0.01056), float2(0.37716, -0.72482),
    float2(0.40858, -0.75990), float2(0.47748, -0.76430), float2(0.51854, -0.08188),
    float2(0.24005, 0.14711), float2(-0.33319, -0.42294), float2(0.20862, -0.97311)
};

static const float2 kPoisson1AD3[96] = {
    float2(-0.37498, -0.46664), float2(-0.27022, -0.47878), float2(-0.30284, 0.89465),
    float2(-0.43241, -0.53560), float2(-0.34211, -0.09419), float2(0.28986, -0.06756),
    float2(-0.00131, -0.92939), float2(-0.12370, -0.28421), float2(-0.35864, -0.21959),
    float2(-0.55287, 0.56829), float2(-0.63338, 0.19212), float2(-0.81105, -0.47206),
    float2(-0.67470, -0.43078), float2(0.53329, 0.32900), float2(0.03962, -0.33274),
    float2(-0.85255, 0.00686), float2(-0.18132, -0.92633), float2(0.22151, -0.68858),
    float2(-0.40301, -0.84855), float2(0.45776, -0.26102), float2(0.33166, -0.33812),
    float2(0.69724, 0.42848), float2(0.74094, 0.54063), float2(-0.37881, -0.79449),
    float2(-0.48609, -0.15918), float2(0.60562, -0.33643), float2(-0.45578, -0.69445),
    float2(0.29516, -0.64631), float2(-0.20402, 0.82043), float2(-0.78446, -0.51704),
    float2(-0.45807, -0.10273), float2(-0.69405, 0.05040), float2(0.86542, -0.07349),
    float2(0.26375, 0.48265), float2(-0.80652, 0.08152), float2(0.54731, -0.54004),
    float2(-0.09405, 0.12995), float2(-0.01017, 0.75504), float2(-0.21729, -0.47242),
    float2(0.33786, 0.88277), float2(-0.35131, -0.48794), float2(-0.23752, 0.71429),
    float2(0.59418, -0.67349), float2(0.81516, -0.16622), float2(0.12221, 0.26220),
    float2(0.93716, -0.02350), float2(0.32601, 0.32009), float2(0.30776, 0.63299),
    float2(-0.59276, -0.34461), float2(0.45885, 0.34796), float2(0.32053, 0.02100),
    float2(0.71560, -0.33340), float2(0.58713, 0.38613), float2(-0.28278, -0.01774),
    float2(0.07016, 0.47375), float2(0.12500, -0.01951), float2(0.67528, 0.48864),
    float2(0.22724, 0.80328), float2(0.11858, -0.47153), float2(0.07135, -0.94081),
    float2(-0.84982, -0.40357), float2(-0.24498, 0.60287), float2(-0.32351, 0.32135),
    float2(0.71117, 0.42058), float2(0.40319, 0.48621), float2(-0.27092, 0.86725),
    float2(-0.33041, -0.61521), float2(-0.80481, -0.28681), float2(-0.68016, 0.31077),
    float2(-0.76912, -0.31342), float2(-0.81578, -0.12283), float2(0.21954, 0.63999),
    float2(-0.37147, 0.17931), float2(0.85583, 0.05974), float2(0.00765, 0.15973),
    float2(0.38398, -0.60779), float2(0.64878, 0.55323), float2(-0.29164, 0.69311),
    float2(-0.35071, -0.10241), float2(0.79827, 0.06950), float2(-0.01628, 0.44767),
    float2(-0.07172, -0.14945), float2(-0.47482, 0.76704), float2(0.55149, 0.16292),
    float2(-0.00445, -0.90575), float2(0.28392, 0.78465), float2(0.58982, -0.39865),
    float2(0.56862, -0.49087), float2(0.38964, 0.44591), float2(0.89561, -0.42274),
    float2(-0.05128, -0.14774), float2(-0.01318, 0.47361), float2(0.08640, -0.72829),
    float2(-0.91652, -0.33546), float2(-0.82997, 0.12989), float2(-0.36847, -0.60655)
};

struct VsOutHandlePassFast { float4 pos : SV_Position; float2 uv : TEXCOORD0; };
VsOutHandlePassFast FullscreenHandlePassFast(uint id : SV_VertexID) {
    VsOutHandlePassFast o;
    o.uv = float2((id << 1) & 2, id & 2);
    o.pos = float4(o.uv * float2(2, -2) + float2(-1, 1), 1, 1);
    return o;
}

struct InputPassOut {
    float4 Albedo   : SV_Target0;
    float4 Normal   : SV_Target1;
    float4 Material : SV_Target2;
    float2 Velocity : SV_Target3;
};
float2 OctWrapInputPass(float2 v) { return (1.0 - abs(v.yx)) * float2(v.x >= 0 ? 1 : -1, v.y >= 0 ? 1 : -1); }
float2 OctEncodeInputPass(float3 n) {
    n /= (abs(n.x) + abs(n.y) + abs(n.z));
    n.xy = n.z >= 0 ? n.xy : OctWrapInputPass(n.xy);
    return n.xy * 0.5 + 0.5;
}
InputPassOut MainInputPass(float4 pos : SV_Position, float3 nrm : NORMAL, float2 uv : TEXCOORD0, float4 curClip : TEXCOORD1, float4 prevClip : TEXCOORD2) {
    InputPassOut o;
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(2.0, 4.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 1.0, albedo.a);
    o.Normal = float4(OctEncodeInputPass(n), saturate(gRoughnessScale * 0.9), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.25, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
    return o;
}

