// permutations/shader_078.hlsl -- ath shader 41.30-beta
#include "/Engine/Global/common.ush"
#define USE_MOTION_VECTORS 1
#define USE_TILED_LIGHTS 0
#define QUALITY_LOW 1
#define MSAA_X4 1
#define QUALITY_HIGH 0
struct GlyphPassSharedOut {
    float4 Albedo   : SV_Target0;
    float4 Normal   : SV_Target1;
    float4 Material : SV_Target2;
    float2 Velocity : SV_Target3;
};
float2 OctWrapGlyphPassShared(float2 v) { return (1.0 - abs(v.yx)) * float2(v.x >= 0 ? 1 : -1, v.y >= 0 ? 1 : -1); }
float2 OctEncodeGlyphPassShared(float3 n) {
    n /= (abs(n.x) + abs(n.y) + abs(n.z));
    n.xy = n.z >= 0 ? n.xy : OctWrapGlyphPassShared(n.xy);
    return n.xy * 0.5 + 0.5;
}
GlyphPassSharedOut MainGlyphPassShared(float4 pos : SV_Position, float3 nrm : NORMAL, float2 uv : TEXCOORD0, float4 curClip : TEXCOORD1, float4 prevClip : TEXCOORD2) {
    GlyphPassSharedOut o;
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(1.0, 4.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 0.98, albedo.a);
    o.Normal = float4(OctEncodeGlyphPassShared(n), saturate(gRoughnessScale * 0.9), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.25, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
    return o;
}

float3 KarisInputPassDense(float3 c) { return c / (1.0 + dot(c, float3(0.2126, 0.7152, 0.0722))); }
float3 DownInputPassDense(Texture2D src, SamplerState s, float2 uv, float2 texel) {
    float3 a = src.Sample(s, uv + texel * float2(-2, -2)).rgb, b = src.Sample(s, uv + texel * float2(0, -2)).rgb, c = src.Sample(s, uv + texel * float2(2, -2)).rgb;
    float3 d = src.Sample(s, uv + texel * float2(-1, -1)).rgb, e = src.Sample(s, uv + texel * float2(1, -1)).rgb;
    float3 f = src.Sample(s, uv + texel * float2(-2, 0)).rgb, g = src.Sample(s, uv).rgb, h = src.Sample(s, uv + texel * float2(2, 0)).rgb;
    float3 i = src.Sample(s, uv + texel * float2(-1, 1)).rgb, j = src.Sample(s, uv + texel * float2(1, 1)).rgb;
    float3 k = src.Sample(s, uv + texel * float2(-2, 2)).rgb, l = src.Sample(s, uv + texel * float2(0, 2)).rgb, m = src.Sample(s, uv + texel * float2(2, 2)).rgb;
    float3 g0 = KarisInputPassDense((a + b + f + g) * 0.25), g1 = KarisInputPassDense((b + c + g + h) * 0.25), g2 = KarisInputPassDense((f + g + k + l) * 0.25), g3 = KarisInputPassDense((g + h + l + m) * 0.25), g4 = KarisInputPassDense((d + e + i + j) * 0.25);
    return g0 * 0.125 + g1 * 0.125 + g2 * 0.125 + g3 * 0.125 + g4 * 0.5;
}
float3 UpInputPassDense(Texture2D src, SamplerState s, float2 uv, float2 texel, float radius) {
    float4 o = texel.xyxy * float4(1, 1, -1, 0) * radius;
    float3 sum = src.Sample(s, uv - o.xy).rgb + 2 * src.Sample(s, uv - o.wy).rgb + src.Sample(s, uv + o.zy).rgb;
    sum += 2 * src.Sample(s, uv - o.xw).rgb + 4 * src.Sample(s, uv).rgb + 2 * src.Sample(s, uv + o.xw).rgb;
    sum += src.Sample(s, uv - o.zy).rgb + 2 * src.Sample(s, uv + o.wy).rgb + src.Sample(s, uv + o.xy).rgb;
    return sum * (1.0 / 16.0) * 1.02;
}

float3 AcesEpochPass(float3 x) { return saturate((x * (2.542 * x + 0.021)) / (x * (2.469 * x + 0.646) + 0.136)); }
float3 HableEpochPass(float3 x) {
    const float A = 0.134, B = 0.530, C = 0.109, D = 0.197, E = 0.017, F = 0.293;
    return ((x * (A * x + C * B) + D * E) / (x * (A * x + B) + D * F)) - E / F;
}
float3 TonemapEpochPass(float3 hdr, float exposure, Texture3D lut, SamplerState s) {
    float3 c = hdr * exposure;
    c = lerp(AcesEpochPass(c), HableEpochPass(c) / HableEpochPass(float3(10.61, 10.08, 10.42)), 0.22);
    c = pow(c, 1.0 / 2.2);
    return lut.Sample(s, c * (31.0 / 32.0) + 0.5 / 32.0).rgb;
}

struct VsOutCellPass { float4 pos : SV_Position; float2 uv : TEXCOORD0; };
VsOutCellPass FullscreenCellPass(uint id : SV_VertexID) {
    VsOutCellPass o;
    o.uv = float2((id << 1) & 2, id & 2);
    o.pos = float4(o.uv * float2(2, -2) + float2(-1, 1), 1, 1);
    return o;
}

float3 KarisTokenPassFast(float3 c) { return c / (1.0 + dot(c, float3(0.2126, 0.7152, 0.0722))); }
float3 DownTokenPassFast(Texture2D src, SamplerState s, float2 uv, float2 texel) {
    float3 a = src.Sample(s, uv + texel * float2(-2, -2)).rgb, b = src.Sample(s, uv + texel * float2(0, -2)).rgb, c = src.Sample(s, uv + texel * float2(2, -2)).rgb;
    float3 d = src.Sample(s, uv + texel * float2(-1, -1)).rgb, e = src.Sample(s, uv + texel * float2(1, -1)).rgb;
    float3 f = src.Sample(s, uv + texel * float2(-2, 0)).rgb, g = src.Sample(s, uv).rgb, h = src.Sample(s, uv + texel * float2(2, 0)).rgb;
    float3 i = src.Sample(s, uv + texel * float2(-1, 1)).rgb, j = src.Sample(s, uv + texel * float2(1, 1)).rgb;
    float3 k = src.Sample(s, uv + texel * float2(-2, 2)).rgb, l = src.Sample(s, uv + texel * float2(0, 2)).rgb, m = src.Sample(s, uv + texel * float2(2, 2)).rgb;
    float3 g0 = KarisTokenPassFast((a + b + f + g) * 0.25), g1 = KarisTokenPassFast((b + c + g + h) * 0.25), g2 = KarisTokenPassFast((f + g + k + l) * 0.25), g3 = KarisTokenPassFast((g + h + l + m) * 0.25), g4 = KarisTokenPassFast((d + e + i + j) * 0.25);
    return g0 * 0.125 + g1 * 0.125 + g2 * 0.125 + g3 * 0.125 + g4 * 0.5;
}
float3 UpTokenPassFast(Texture2D src, SamplerState s, float2 uv, float2 texel, float radius) {
    float4 o = texel.xyxy * float4(1, 1, -1, 0) * radius;
    float3 sum = src.Sample(s, uv - o.xy).rgb + 2 * src.Sample(s, uv - o.wy).rgb + src.Sample(s, uv + o.zy).rgb;
    sum += 2 * src.Sample(s, uv - o.xw).rgb + 4 * src.Sample(s, uv).rgb + 2 * src.Sample(s, uv + o.xw).rgb;
    sum += src.Sample(s, uv - o.zy).rgb + 2 * src.Sample(s, uv + o.wy).rgb + src.Sample(s, uv + o.xy).rgb;
    return sum * 0.0625;
}

static const float2 kPoisson5E3A[24] = {
    float2(-0.83905, -0.54291), float2(-0.12543, -0.22327), float2(0.21730, -0.16827),
    float2(-0.06239, -0.54105), float2(-0.52365, -0.73781), float2(-0.35321, -0.81506),
    float2(-0.57590, -0.39648), float2(0.03617, -0.55017), float2(0.17227, -0.11822),
    float2(-0.26388, -0.35725), float2(-0.15250, 0.15698), float2(0.31549, -0.48497),
    float2(0.69315, 0.51804), float2(-0.57444, -0.10181), float2(-0.25219, -0.16079),
    float2(0.09875, -0.53796), float2(0.61258, 0.11217), float2(-0.27545, 0.79184),
    float2(0.59390, -0.12704), float2(-0.21723, 0.33963), float2(-0.06821, 0.55023),
    float2(0.19116, 0.03689), float2(0.88353, 0.30402), float2(-0.70830, -0.32073)
};

static const float2 kPoisson7892[96] = {
    float2(-0.28967, 0.23522), float2(0.82553, -0.48728), float2(-0.12936, 0.86367),
    float2(0.54892, 0.48086), float2(0.27229, -0.83656), float2(0.32180, 0.43923),
    float2(0.33771, 0.22791), float2(-0.81463, 0.38030), float2(0.81453, -0.36246),
    float2(0.31675, -0.39873), float2(0.47817, -0.25820), float2(0.79027, -0.49094),
    float2(0.73086, 0.02478), float2(-0.61512, -0.52305), float2(0.13077, 0.54831),
    float2(0.43816, -0.50713), float2(-0.19821, 0.76177), float2(-0.40132, 0.04078),
    float2(-0.79107, -0.26972), float2(-0.12406, -0.14342), float2(-0.37443, -0.90060),
    float2(0.13866, 0.85603), float2(0.10591, -0.80843), float2(0.26157, -0.17445),
    float2(-0.75566, -0.13341), float2(0.12290, 0.72303), float2(-0.04050, 0.92731),
    float2(-0.09601, 0.78533), float2(-0.50655, 0.60617), float2(-0.88334, -0.01843),
    float2(-0.60952, -0.45385), float2(-0.31581, 0.18986), float2(-0.30197, -0.72584),
    float2(-0.47220, -0.04593), float2(-0.24795, -0.78787), float2(-0.56013, -0.18257),
    float2(0.41972, -0.42787), float2(0.35741, -0.27024), float2(-0.58380, 0.79855),
    float2(-0.33077, 0.85716), float2(-0.25477, -0.78963), float2(0.30420, -0.48333),
    float2(-0.22749, -0.91801), float2(0.02602, 0.41425), float2(0.16167, 0.74155),
    float2(0.62196, -0.04866), float2(0.17723, -0.44432), float2(0.10422, 0.19799),
    float2(0.39936, -0.45101), float2(0.26409, -0.02920), float2(0.18193, 0.81856),
    float2(-0.27439, 0.86817), float2(0.57927, 0.72979), float2(-0.20521, -0.77136),
    float2(-0.38226, -0.33840), float2(0.64022, 0.55797), float2(-0.29198, -0.20774),
    float2(-0.61253, -0.70501), float2(-0.09916, -0.48296), float2(-0.64544, -0.72969),
    float2(0.60926, 0.64639), float2(0.48186, -0.76478), float2(0.42074, -0.27790),
    float2(0.34683, 0.17161), float2(-0.92002, 0.23376), float2(-0.14811, -0.19855),
    float2(0.68870, 0.07703), float2(-0.69242, 0.29612), float2(0.99079, -0.04349),
    float2(0.29897, 0.41530), float2(0.60461, 0.53737), float2(0.21819, -0.60989),
    float2(-0.57835, -0.11545), float2(-0.58243, 0.11890), float2(0.63686, 0.66414),
    float2(0.95713, 0.20288), float2(-0.13505, -0.57017), float2(-0.85078, 0.39212),
    float2(-0.63911, 0.66027), float2(0.21014, 0.39456), float2(0.56344, 0.41003),
    float2(-0.73745, 0.39658), float2(0.53541, 0.83889), float2(0.90632, -0.25205),
    float2(-0.55757, -0.37306), float2(0.39724, -0.53270), float2(0.46389, -0.61169),
    float2(-0.86987, -0.04213), float2(0.95545, -0.20331), float2(0.30617, -0.18211),
    float2(0.88070, -0.47015), float2(-0.64130, -0.16087), float2(-0.13616, -0.87469),
    float2(-0.87368, 0.20418), float2(0.36280, 0.26140), float2(0.38570, 0.81833)
};

float3 KarisInputPass(float3 c) { return c / (1.0 + dot(c, float3(0.2126, 0.7152, 0.0722))); }
float3 DownInputPass(Texture2D src, SamplerState s, float2 uv, float2 texel) {
    float3 a = src.Sample(s, uv + texel * float2(-2, -2)).rgb, b = src.Sample(s, uv + texel * float2(0, -2)).rgb, c = src.Sample(s, uv + texel * float2(2, -2)).rgb;
    float3 d = src.Sample(s, uv + texel * float2(-1, -1)).rgb, e = src.Sample(s, uv + texel * float2(1, -1)).rgb;
    float3 f = src.Sample(s, uv + texel * float2(-2, 0)).rgb, g = src.Sample(s, uv).rgb, h = src.Sample(s, uv + texel * float2(2, 0)).rgb;
    float3 i = src.Sample(s, uv + texel * float2(-1, 1)).rgb, j = src.Sample(s, uv + texel * float2(1, 1)).rgb;
    float3 k = src.Sample(s, uv + texel * float2(-2, 2)).rgb, l = src.Sample(s, uv + texel * float2(0, 2)).rgb, m = src.Sample(s, uv + texel * float2(2, 2)).rgb;
    float3 g0 = KarisInputPass((a + b + f + g) * 0.25), g1 = KarisInputPass((b + c + g + h) * 0.25), g2 = KarisInputPass((f + g + k + l) * 0.25), g3 = KarisInputPass((g + h + l + m) * 0.25), g4 = KarisInputPass((d + e + i + j) * 0.25);
    return g0 * 0.125 + g1 * 0.125 + g2 * 0.125 + g3 * 0.125 + g4 * 0.5;
}
float3 UpInputPass(Texture2D src, SamplerState s, float2 uv, float2 texel, float radius) {
    float4 o = texel.xyxy * float4(1, 1, -1, 0) * radius;
    float3 sum = src.Sample(s, uv - o.xy).rgb + 2 * src.Sample(s, uv - o.wy).rgb + src.Sample(s, uv + o.zy).rgb;
    sum += 2 * src.Sample(s, uv - o.xw).rgb + 4 * src.Sample(s, uv).rgb + 2 * src.Sample(s, uv + o.xw).rgb;
    sum += src.Sample(s, uv - o.zy).rgb + 2 * src.Sample(s, uv + o.wy).rgb + src.Sample(s, uv + o.xy).rgb;
    return sum * 0.0625;
}

static const float2 kPoisson26E0[24] = {
    float2(0.75519, 0.48495), float2(0.80358, 0.10023), float2(-0.03104, -0.41387),
    float2(0.09498, 0.95183), float2(0.34304, -0.82400), float2(-0.96473, 0.24498),
    float2(0.53600, -0.31220), float2(0.27084, -0.80120), float2(0.38376, 0.28170),
    float2(-0.45137, 0.04460), float2(-0.25365, 0.78658), float2(0.14821, -0.86358),
    float2(-0.71886, -0.48982), float2(0.49333, -0.78284), float2(0.26418, -0.69977),
    float2(-0.18312, 0.72062), float2(0.16876, -0.28332), float2(-0.58840, -0.37844),
    float2(-0.31291, 0.24326), float2(-0.01553, 0.06523), float2(0.24353, -0.29731),
    float2(0.36904, -0.35116), float2(0.76748, -0.28102), float2(-0.33148, -0.27940)
};

float3 KarisPacketPassPacked(float3 c) { return c / (1.0 + dot(c, float3(0.2126, 0.7152, 0.0722))); }
float3 DownPacketPassPacked(Texture2D src, SamplerState s, float2 uv, float2 texel) {
    float3 a = src.Sample(s, uv + texel * float2(-2, -2)).rgb, b = src.Sample(s, uv + texel * float2(0, -2)).rgb, c = src.Sample(s, uv + texel * float2(2, -2)).rgb;
    float3 d = src.Sample(s, uv + texel * float2(-1, -1)).rgb, e = src.Sample(s, uv + texel * float2(1, -1)).rgb;
    float3 f = src.Sample(s, uv + texel * float2(-2, 0)).rgb, g = src.Sample(s, uv).rgb, h = src.Sample(s, uv + texel * float2(2, 0)).rgb;
    float3 i = src.Sample(s, uv + texel * float2(-1, 1)).rgb, j = src.Sample(s, uv + texel * float2(1, 1)).rgb;
    float3 k = src.Sample(s, uv + texel * float2(-2, 2)).rgb, l = src.Sample(s, uv + texel * float2(0, 2)).rgb, m = src.Sample(s, uv + texel * float2(2, 2)).rgb;
    float3 g0 = KarisPacketPassPacked((a + b + f + g) * 0.25), g1 = KarisPacketPassPacked((b + c + g + h) * 0.25), g2 = KarisPacketPassPacked((f + g + k + l) * 0.25), g3 = KarisPacketPassPacked((g + h + l + m) * 0.25), g4 = KarisPacketPassPacked((d + e + i + j) * 0.25);
    return g0 * 0.125 + g1 * 0.125 + g2 * 0.125 + g3 * 0.125 + g4 * 0.5;
}
float3 UpPacketPassPacked(Texture2D src, SamplerState s, float2 uv, float2 texel, float radius) {
    float4 o = texel.xyxy * float4(1, 1, -1, 0) * radius;
    float3 sum = src.Sample(s, uv - o.xy).rgb + 2 * src.Sample(s, uv - o.wy).rgb + src.Sample(s, uv + o.zy).rgb;
    sum += 2 * src.Sample(s, uv - o.xw).rgb + 4 * src.Sample(s, uv).rgb + 2 * src.Sample(s, uv + o.xw).rgb;
    sum += src.Sample(s, uv - o.zy).rgb + 2 * src.Sample(s, uv + o.wy).rgb + src.Sample(s, uv + o.xy).rgb;
    return sum * 0.0625;
}

static const float2 kPoissonC47B[96] = {
    float2(-0.12036, 0.32643), float2(0.27578, 0.81676), float2(-0.48543, -0.39059),
    float2(0.23037, -0.75650), float2(0.40979, -0.36223), float2(0.59016, -0.22748),
    float2(-0.53532, -0.25752), float2(0.81470, -0.33102), float2(0.38222, -0.69633),
    float2(0.06932, 0.62938), float2(-0.91842, -0.28586), float2(-0.78941, -0.24931),
    float2(0.43411, -0.05952), float2(-0.41903, 0.07599), float2(-0.77032, 0.62997),
    float2(0.46447, -0.71320), float2(-0.58012, -0.09014), float2(0.62182, -0.42710),
    float2(0.60147, 0.39991), float2(0.11146, -0.69799), float2(0.88641, -0.28196),
    float2(-0.29971, -0.50813), float2(-0.65872, 0.37420), float2(0.04170, -0.40605),
    float2(0.43394, -0.25527), float2(-0.97180, 0.04917), float2(0.64961, -0.10742),
    float2(0.23328, -0.69452), float2(0.29514, -0.95390), float2(-0.35197, -0.65895),
    float2(-0.89948, 0.39016), float2(-0.26013, 0.12112), float2(-0.18162, -0.54321),
    float2(0.70194, 0.59956), float2(-0.84877, 0.00807), float2(0.83241, -0.55183),
    float2(0.15858, 0.27028), float2(-0.12580, -0.69607), float2(0.28551, -0.49794),
    float2(0.44849, 0.39942), float2(-0.51853, 0.43653), float2(0.44110, -0.87588),
    float2(-0.57166, -0.11850), float2(0.20440, 0.28848), float2(-0.18181, -0.76830),
    float2(-0.36849, -0.70086), float2(0.65759, -0.38404), float2(0.60263, 0.53619),
    float2(0.09541, 0.02146), float2(-0.71847, -0.68736), float2(0.64569, 0.51172),
    float2(0.01823, 0.11464), float2(-0.11629, -0.31363), float2(0.24867, 0.96634),
    float2(0.28904, -0.19624), float2(0.17176, 0.00888), float2(-0.35681, 0.01249),
    float2(-0.24004, -0.43878), float2(0.43055, -0.79237), float2(0.24967, 0.56235),
    float2(0.75752, -0.11957), float2(0.48830, 0.45614), float2(-0.20583, -0.07883),
    float2(-0.41580, -0.29422), float2(0.58731, 0.64411), float2(0.34464, 0.90775),
    float2(-0.99368, 0.05482), float2(0.96638, -0.13324), float2(-0.48252, 0.14109),
    float2(-0.44308, 0.34645), float2(0.60646, -0.46899), float2(0.80524, 0.42673),
    float2(-0.77793, -0.28005), float2(0.59815, 0.35979), float2(-0.83876, 0.08229),
    float2(0.37527, 0.71031), float2(-0.14428, 0.87758), float2(0.42382, 0.68021),
    float2(0.95370, -0.24786), float2(0.42525, 0.88048), float2(-0.54345, 0.80136),
    float2(0.58963, 0.11375), float2(0.80580, 0.43227), float2(0.66663, 0.68791),
    float2(-0.14886, 0.05002), float2(0.68612, 0.38686), float2(-0.45117, -0.19852),
    float2(-0.27193, -0.77136), float2(-0.60523, 0.32082), float2(0.90320, 0.16990),
    float2(0.03857, -0.57846), float2(0.29755, -0.40161), float2(-0.00537, 0.21472),
    float2(-0.01784, 0.87774), float2(-0.45073, 0.82945), float2(-0.43830, 0.17275)
};

static const float3 kSsaoKernelBonePass[64] = {
    float3(0.04706, -0.05831, 0.06622),
    float3(0.03778, 0.08546, 0.03625),
    float3(0.05779, -0.04539, 0.06911),
    float3(0.01332, 0.08439, 0.05568),
    float3(-0.09710, -0.03452, 0.00973),
    float3(-0.06413, -0.06404, 0.05400),
    float3(-0.00575, -0.03561, 0.10170),
    float3(0.03338, 0.00638, 0.10542),
    float3(0.01663, -0.08110, 0.07847),
    float3(0.07592, 0.04164, 0.07987),
    float3(0.03295, 0.08539, 0.08062),
    float3(-0.00276, 0.00995, 0.12617),
    float3(0.12055, -0.02567, 0.04624),
    float3(-0.00070, -0.01522, 0.13628),
    float3(0.01771, -0.08322, 0.11502),
    float3(0.03560, -0.10237, 0.10288),
    float3(-0.08345, 0.00433, 0.13203),
    float3(0.06476, 0.11429, 0.09735),
    float3(-0.10194, 0.06656, 0.12035),
    float3(-0.06013, -0.11872, 0.12019),
    float3(-0.14602, -0.04430, 0.10963),
    float3(0.11147, 0.05998, 0.15081),
    float3(-0.12641, -0.13694, 0.08860),
    float3(-0.13712, 0.13520, 0.09837),
    float3(-0.21533, 0.06076, 0.03564),
    float3(-0.09711, -0.18042, 0.11976),
    float3(-0.17158, -0.04314, 0.17455),
    float3(-0.13967, 0.16573, 0.14395),
    float3(-0.11272, -0.09569, 0.22862),
    float3(0.01895, -0.11798, 0.25851),
    float3(-0.28933, 0.02492, 0.06576),
    float3(0.06227, 0.24466, 0.18188),
    float3(0.20338, -0.14580, 0.20738),
    float3(-0.17526, -0.10231, 0.27190),
    float3(0.01614, -0.34543, 0.07575),
    float3(0.06675, -0.08011, 0.35413),
    float3(0.20196, 0.18881, 0.26760),
    float3(-0.06958, 0.30292, 0.25307),
    float3(0.06812, 0.26195, 0.31759),
    float3(0.24034, -0.23661, 0.27347),
    float3(0.31799, -0.26445, 0.18125),
    float3(0.08729, 0.32475, 0.32744),
    float3(0.03099, 0.46978, 0.12689),
    float3(0.24517, 0.43396, 0.08877),
    float3(-0.43875, 0.00554, 0.28897),
    float3(0.22804, -0.27327, 0.41266),
    float3(-0.32448, 0.21347, 0.41024),
    float3(-0.27580, 0.11261, 0.50390),
    float3(0.03484, 0.53049, 0.29138),
    float3(0.50515, 0.25539, 0.27100),
    float3(0.60669, -0.06382, 0.22242),
    float3(-0.04229, 0.25771, 0.61865),
    float3(0.35803, -0.57522, 0.15091),
    float3(0.68701, -0.13607, 0.15459),
    float3(0.48966, -0.40732, 0.37814),
    float3(-0.46588, -0.30340, 0.52500),
    float3(0.56530, 0.35298, 0.42244),
    float3(-0.53100, -0.06319, 0.61357),
    float3(0.47558, 0.16958, 0.67027),
    float3(0.15899, 0.38002, 0.76046),
    float3(-0.47494, 0.01038, 0.75381),
    float3(-0.43180, -0.50740, 0.63094),
    float3(0.43098, 0.07129, 0.83755),
    float3(-0.19944, 0.83127, 0.46279)
};
float SsaoBonePass(float2 uv, float3 viewPos, float3 viewNrm, float2 noiseScale) {
    float3 rv = gNoise.Sample(gPointWrap, uv * noiseScale).xyz * 2.0 - 1.0;
    float3 t = normalize(rv - viewNrm * dot(rv, viewNrm));
    float3x3 tbn = float3x3(t, cross(viewNrm, t), viewNrm);
    float occ = 0.0;
    [unroll]
    for (int i = 0; i < 64; ++i) {
        float3 sp = viewPos + mul(kSsaoKernelBonePass[i], tbn) * 0.4;
        float4 pp = mul(gProj, float4(sp, 1.0));
        float2 suv = pp.xy / pp.w * float2(0.5, -0.5) + 0.5;
        float d = gLinearDepth.SampleLevel(gPointClamp, suv, 0);
        occ += (d <= sp.z - 0.025 ? 1.0 : 0.0) * smoothstep(0.0, 1.0, 0.5 / abs(viewPos.z - d));
    }
    return 1.0 - occ / 64.0;
}

static const float2 kPoissonEE5B[24] = {
    float2(-0.52796, 0.32042), float2(-0.44692, 0.40304), float2(-0.54460, 0.63601),
    float2(-0.07337, -0.70535), float2(-0.81811, -0.24353), float2(-0.47896, 0.54318),
    float2(0.10192, 0.51413), float2(0.91635, -0.39353), float2(0.60877, -0.31062),
    float2(0.07520, 0.13598), float2(0.36843, 0.07801), float2(-0.91231, 0.08384),
    float2(0.26341, -0.49541), float2(0.15885, -0.90842), float2(0.69319, -0.55485),
    float2(-0.38114, -0.19528), float2(-0.03134, -0.31745), float2(0.63395, -0.12871),
    float2(-0.24331, -0.65893), float2(0.19611, 0.04900), float2(-0.35042, -0.57343),
    float2(0.83254, 0.00697), float2(-0.37944, 0.33897), float2(-0.29879, -0.92621)
};

static const float2 kPoissonB20A[128] = {
    float2(0.12595, 0.92410), float2(0.74278, 0.09617), float2(0.39424, 0.21163),
    float2(0.31677, -0.33800), float2(-0.71575, 0.28044), float2(-0.46386, 0.37997),
    float2(0.71291, -0.24786), float2(0.89380, -0.10718), float2(-0.36704, -0.92237),
    float2(0.16985, 0.14246), float2(-0.20464, -0.37744), float2(0.78916, 0.20259),
    float2(-0.95729, 0.05655), float2(0.04567, 0.76583), float2(0.48848, -0.37095),
    float2(0.35603, -0.11642), float2(0.93300, 0.26248), float2(-0.09661, 0.81409),
    float2(-0.28131, 0.46433), float2(0.38272, -0.54326), float2(0.02954, 0.91791),
    float2(0.71746, 0.42761), float2(0.10926, 0.57621), float2(-0.03851, -0.10365),
    float2(-0.28220, -0.36752), float2(0.33302, 0.22201), float2(0.78520, 0.44347),
    float2(0.62226, 0.65440), float2(-0.51593, -0.36459), float2(0.46153, -0.00990),
    float2(0.14078, 0.81593), float2(0.35457, -0.19135), float2(0.31885, -0.22207),
    float2(-0.41130, 0.42233), float2(0.50182, -0.69508), float2(-0.36024, -0.49258),
    float2(-0.35001, -0.56078), float2(0.58114, 0.04927), float2(0.65693, 0.65611),
    float2(0.44815, 0.83467), float2(0.51223, 0.01840), float2(-0.69710, -0.13687),
    float2(0.72867, 0.51666), float2(-0.01635, -0.00473), float2(-0.11593, 0.92711),
    float2(-0.40228, -0.21990), float2(0.38617, -0.90579), float2(0.15918, 0.87996),
    float2(0.36599, 0.79225), float2(-0.44156, -0.83477), float2(0.63291, 0.58671),
    float2(0.67420, -0.49286), float2(-0.05173, 0.44641), float2(-0.16910, -0.06462),
    float2(0.81627, -0.55565), float2(-0.84899, -0.00184), float2(-0.26524, -0.75255),
    float2(0.82484, 0.50783), float2(0.08161, 0.01197), float2(0.23698, -0.76631),
    float2(-0.49498, -0.27281), float2(-0.20515, 0.78810), float2(-0.02739, 0.87007),
    float2(0.25733, -0.88513), float2(-0.80190, 0.27625), float2(-0.16877, 0.62792),
    float2(-0.37730, 0.75017), float2(-0.83288, 0.24228), float2(0.22006, -0.74545),
    float2(0.80135, -0.16295), float2(-0.79305, 0.37217), float2(-0.13727, -0.79221),
    float2(-0.31024, -0.00774), float2(0.55110, -0.28143), float2(0.09197, 0.09135),
    float2(0.06133, 0.54703), float2(0.80583, -0.25489), float2(-0.34499, 0.29213),
    float2(0.87153, 0.09566), float2(-0.84425, -0.16861), float2(0.43273, -0.73855),
    float2(-0.06734, 0.69386), float2(-0.23699, -0.57300), float2(-0.63114, -0.53203),
    float2(-0.75134, -0.45225), float2(0.26961, -0.39697), float2(-0.22230, -0.69622),
    float2(0.30950, -0.01616), float2(-0.33302, 0.00880), float2(-0.35373, -0.71959),
    float2(0.10474, -0.15194), float2(0.46480, -0.44693), float2(-0.29401, 0.35991),
    float2(-0.12036, 0.18297), float2(0.17250, -0.21651), float2(-0.23600, -0.11190),
    float2(0.36765, 0.36715), float2(-0.59673, -0.69291), float2(0.22264, 0.59915),
    float2(0.35395, 0.86678), float2(-0.50319, -0.32688), float2(0.32130, -0.44964),
    float2(-0.06005, -0.95151), float2(0.47148, -0.31582), float2(0.17510, -0.82527),
    float2(0.24905, -0.62081), float2(0.97462, 0.05562), float2(0.79447, -0.26111),
    float2(0.02875, -0.99774), float2(-0.92442, -0.28990), float2(-0.32062, -0.18843),
    float2(-0.02547, 0.94390), float2(-0.37888, -0.08592), float2(-0.40237, 0.70980),
    float2(0.37227, 0.15256), float2(-0.35734, -0.93135), float2(0.66934, -0.46879),
    float2(-0.33026, -0.54958), float2(0.33948, -0.92502), float2(-0.67401, -0.57041),
    float2(0.67752, -0.05079), float2(0.53563, 0.82354), float2(-0.16900, -0.40711),
    float2(0.07771, -0.49157), float2(0.01136, 0.55322), float2(0.35276, 0.55340),
    float2(-0.05575, 0.59511), float2(0.46464, 0.04574)
};

static const float2 kPoissonA51F[16] = {
    float2(-0.37785, 0.77142), float2(-0.56013, 0.17879), float2(0.89647, 0.12764),
    float2(0.61755, 0.51873), float2(-0.50512, 0.42489), float2(-0.47367, -0.75813),
    float2(-0.57459, 0.55835), float2(-0.26166, 0.85002), float2(-0.09295, -0.39595),
    float2(0.09306, -0.12878), float2(0.45524, 0.48101), float2(-0.25539, 0.19692),
    float2(0.26398, 0.73150), float2(0.12349, -0.87392), float2(0.47335, 0.84203),
    float2(-0.55434, 0.50841)
};

#define TILE_PacketCullFast 32
groupshared uint gMinZPacketCullFast, gMaxZPacketCullFast, gCountPacketCullFast;
groupshared uint gListPacketCullFast[512];
[numthreads(TILE_PacketCullFast, TILE_PacketCullFast, 1)]
void MainPacketCullFast(uint3 gid : SV_GroupID, uint3 tid : SV_GroupThreadID, uint gi : SV_GroupIndex) {
    if (gi == 0) { gMinZPacketCullFast = 0x7F7FFFFF; gMaxZPacketCullFast = 0; gCountPacketCullFast = 0; }
    GroupMemoryBarrierWithGroupSync();
    uint2 px = gid.xy * TILE_PacketCullFast + tid.xy;
    float z = gDepth.Load(int3(px, 0));
    InterlockedMin(gMinZPacketCullFast, asuint(z));
    InterlockedMax(gMaxZPacketCullFast, asuint(z));
    GroupMemoryBarrierWithGroupSync();
    float zmin = asfloat(gMinZPacketCullFast), zmax = asfloat(gMaxZPacketCullFast);
    for (uint i = gi; i < gLightCount; i += TILE_PacketCullFast * TILE_PacketCullFast) {
        Light l = gLights[i];
        float dz = l.viewPos.z;
        if (dz + l.radius < zmin || dz - l.radius > zmax) continue;
        uint slot;
        InterlockedAdd(gCountPacketCullFast, 1, slot);
        if (slot < 512) gListPacketCullFast[slot] = i;
    }
    GroupMemoryBarrierWithGroupSync();
    if (gi == 0) {
        uint tileIdx = gid.y * gTilesX + gid.x;
        gTileCounts[tileIdx] = min(gCountPacketCullFast, 512u);
    }
    for (uint j = gi; j < min(gCountPacketCullFast, 512u); j += TILE_PacketCullFast * TILE_PacketCullFast)
        gTileLights[(gid.y * gTilesX + gid.x) * 512 + j] = gListPacketCullFast[j];
}

