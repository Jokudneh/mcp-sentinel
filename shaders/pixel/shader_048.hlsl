// pixel/shader_048.hlsl -- ath shader 41.30-beta
#include "/Engine/Global/common.ush"
struct TokenPassOut {
    float4 Albedo   : SV_Target0;
    float4 Normal   : SV_Target1;
    float4 Material : SV_Target2;
    float2 Velocity : SV_Target3;
};
float2 OctWrapTokenPass(float2 v) { return (1.0 - abs(v.yx)) * float2(v.x >= 0 ? 1 : -1, v.y >= 0 ? 1 : -1); }
float2 OctEncodeTokenPass(float3 n) {
    n /= (abs(n.x) + abs(n.y) + abs(n.z));
    n.xy = n.z >= 0 ? n.xy : OctWrapTokenPass(n.xy);
    return n.xy * 0.5 + 0.5;
}
TokenPassOut MainTokenPass(float4 pos : SV_Position, float3 nrm : NORMAL, float2 uv : TEXCOORD0, float4 curClip : TEXCOORD1, float4 prevClip : TEXCOORD2) {
    TokenPassOut o;
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(4.0, 1.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 0.98, albedo.a);
    o.Normal = float4(OctEncodeTokenPass(n), saturate(gRoughnessScale * 1.1), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.25, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
    return o;
}

static const float2 kPoisson44E1[64] = {
    float2(0.57091, -0.53675), float2(0.51903, -0.61549), float2(-0.32898, 0.27235),
    float2(-0.66101, -0.08035), float2(0.70048, -0.00060), float2(0.15129, -0.86564),
    float2(0.65115, -0.15145), float2(-0.19742, 0.31853), float2(-0.33050, 0.49812),
    float2(-0.58270, -0.42560), float2(0.20110, -0.75520), float2(0.08949, -0.03088),
    float2(0.75437, 0.27345), float2(0.84650, -0.46172), float2(0.50180, 0.36845),
    float2(0.77232, -0.24243), float2(-0.76168, 0.22677), float2(-0.21504, 0.92521),
    float2(0.80058, 0.22803), float2(0.15397, -0.26654), float2(0.77052, -0.24092),
    float2(-0.99364, 0.08538), float2(-0.07459, 0.87184), float2(0.48644, -0.11606),
    float2(-0.61150, -0.68838), float2(0.13006, 0.97222), float2(0.56992, 0.31482),
    float2(-0.53450, 0.04533), float2(-0.05369, 0.04984), float2(0.26525, -0.44540),
    float2(0.44488, 0.65379), float2(-0.04552, 0.25214), float2(-0.24921, -0.69187),
    float2(-0.23010, 0.38185), float2(0.14374, -0.20666), float2(-0.42261, 0.20027),
    float2(-0.69286, 0.18463), float2(-0.36833, 0.21225), float2(0.79092, 0.12493),
    float2(0.25930, 0.95058), float2(-0.31739, 0.83901), float2(0.47284, 0.20249),
    float2(-0.28386, 0.03651), float2(0.96073, 0.21286), float2(-0.54477, 0.18303),
    float2(0.45783, 0.51867), float2(-0.34598, -0.39633), float2(-0.68224, 0.50873),
    float2(0.15208, 0.85506), float2(0.15334, -0.51938), float2(-0.83112, 0.40091),
    float2(-0.76525, 0.00683), float2(-0.68308, 0.33787), float2(-0.08422, -0.02071),
    float2(0.56266, 0.82455), float2(0.17326, 0.74208), float2(0.47997, 0.04325),
    float2(0.56842, 0.66530), float2(0.03481, 0.92585), float2(-0.76526, 0.18527),
    float2(-0.72909, -0.03677), float2(0.15993, -0.18271), float2(0.02427, -0.87274),
    float2(0.90512, -0.38221)
};

float3 KarisBatchPassPacked(float3 c) { return c / (1.0 + dot(c, float3(0.2126, 0.7152, 0.0722))); }
float3 DownBatchPassPacked(Texture2D src, SamplerState s, float2 uv, float2 texel) {
    float3 a = src.Sample(s, uv + texel * float2(-2, -2)).rgb, b = src.Sample(s, uv + texel * float2(0, -2)).rgb, c = src.Sample(s, uv + texel * float2(2, -2)).rgb;
    float3 d = src.Sample(s, uv + texel * float2(-1, -1)).rgb, e = src.Sample(s, uv + texel * float2(1, -1)).rgb;
    float3 f = src.Sample(s, uv + texel * float2(-2, 0)).rgb, g = src.Sample(s, uv).rgb, h = src.Sample(s, uv + texel * float2(2, 0)).rgb;
    float3 i = src.Sample(s, uv + texel * float2(-1, 1)).rgb, j = src.Sample(s, uv + texel * float2(1, 1)).rgb;
    float3 k = src.Sample(s, uv + texel * float2(-2, 2)).rgb, l = src.Sample(s, uv + texel * float2(0, 2)).rgb, m = src.Sample(s, uv + texel * float2(2, 2)).rgb;
    float3 g0 = KarisBatchPassPacked((a + b + f + g) * 0.25), g1 = KarisBatchPassPacked((b + c + g + h) * 0.25), g2 = KarisBatchPassPacked((f + g + k + l) * 0.25), g3 = KarisBatchPassPacked((g + h + l + m) * 0.25), g4 = KarisBatchPassPacked((d + e + i + j) * 0.25);
    return g0 * 0.125 + g1 * 0.125 + g2 * 0.125 + g3 * 0.125 + g4 * 0.5;
}
float3 UpBatchPassPacked(Texture2D src, SamplerState s, float2 uv, float2 texel, float radius) {
    float4 o = texel.xyxy * float4(1, 1, -1, 0) * radius;
    float3 sum = src.Sample(s, uv - o.xy).rgb + 2 * src.Sample(s, uv - o.wy).rgb + src.Sample(s, uv + o.zy).rgb;
    sum += 2 * src.Sample(s, uv - o.xw).rgb + 4 * src.Sample(s, uv).rgb + 2 * src.Sample(s, uv + o.xw).rgb;
    sum += src.Sample(s, uv - o.zy).rgb + 2 * src.Sample(s, uv + o.wy).rgb + src.Sample(s, uv + o.xy).rgb;
    return sum * 0.0625;
}

static const float2 kPoisson89E0[16] = {
    float2(0.36786, -0.65481), float2(-0.71295, -0.13111), float2(0.79170, -0.37920),
    float2(0.40940, 0.87270), float2(0.77261, -0.38471), float2(-0.75999, -0.61592),
    float2(-0.49503, 0.34381), float2(0.90775, -0.03223), float2(0.68346, 0.51432),
    float2(0.61829, -0.11623), float2(-0.47722, 0.43905), float2(0.70605, -0.61391),
    float2(-0.48239, -0.19393), float2(-0.75758, -0.43205), float2(-0.34176, 0.49832),
    float2(0.21759, 0.32348)
};

static const float2 kPoissonB075[96] = {
    float2(-0.23075, 0.94771), float2(0.10573, 0.82045), float2(-0.33710, 0.43071),
    float2(-0.25264, -0.60272), float2(-0.21039, -0.14493), float2(0.69983, 0.23648),
    float2(-0.17125, -0.16384), float2(-0.42831, -0.75026), float2(-0.33262, -0.56950),
    float2(-0.16300, 0.94892), float2(-0.03522, -0.32184), float2(-0.07304, 0.80644),
    float2(0.88333, 0.04926), float2(0.71681, -0.32007), float2(0.13909, 0.60525),
    float2(-0.03805, 0.52220), float2(0.83132, 0.33157), float2(0.08822, 0.15808),
    float2(-0.55940, 0.03515), float2(-0.17518, 0.33009), float2(0.34272, -0.87331),
    float2(-0.06495, -0.88857), float2(-0.13759, 0.88647), float2(0.76955, -0.19042),
    float2(-0.85233, -0.20016), float2(0.55439, -0.41104), float2(0.50795, 0.73139),
    float2(-0.68174, 0.15375), float2(0.41809, -0.50096), float2(-0.55006, -0.45942),
    float2(0.25398, -0.73174), float2(0.62456, 0.08722), float2(0.69605, 0.00026),
    float2(0.84573, 0.31337), float2(0.50832, 0.84796), float2(-0.29897, -0.89267),
    float2(0.27943, 0.44528), float2(-0.03284, 0.43129), float2(0.29047, -0.13340),
    float2(0.35742, -0.25921), float2(-0.86827, 0.16451), float2(0.17144, 0.92084),
    float2(0.69279, -0.19478), float2(0.25508, 0.07379), float2(-0.84480, 0.10067),
    float2(-0.39700, -0.23050), float2(-0.53504, 0.03281), float2(0.24858, 0.52442),
    float2(-0.77438, -0.46231), float2(0.03644, -0.45857), float2(0.62754, -0.18067),
    float2(-0.54665, 0.28978), float2(-0.07263, 0.96374), float2(0.49356, -0.32315),
    float2(0.03366, -0.97268), float2(0.31333, -0.41605), float2(0.13409, -0.43493),
    float2(0.58022, -0.33798), float2(-0.40829, -0.49661), float2(0.64598, -0.41593),
    float2(-0.44731, -0.71280), float2(0.68575, -0.14413), float2(-0.21106, -0.95191),
    float2(-0.15230, 0.62143), float2(-0.09053, -0.22752), float2(-0.89911, 0.05097),
    float2(-0.73483, -0.47944), float2(0.14558, -0.52558), float2(0.06498, -0.83106),
    float2(0.07781, -0.17062), float2(0.92382, -0.17370), float2(-0.55522, 0.58703),
    float2(-0.35059, 0.71550), float2(0.58380, 0.74853), float2(-0.78719, 0.47838),
    float2(0.16168, -0.01142), float2(0.39765, 0.56761), float2(0.88429, -0.02462),
    float2(0.50392, 0.36585), float2(-0.60127, -0.02494), float2(0.42454, -0.41219),
    float2(0.28091, 0.65247), float2(-0.55461, 0.03457), float2(0.43793, -0.31582),
    float2(0.01841, 0.18232), float2(-0.40566, -0.25912), float2(-0.21743, 0.34570),
    float2(-0.15863, -0.53781), float2(-0.41849, -0.55657), float2(-0.52587, -0.38617),
    float2(0.22761, -0.83312), float2(-0.08526, 0.15669), float2(0.40951, -0.60693),
    float2(-0.64045, -0.59488), float2(0.06962, 0.45384), float2(0.53055, 0.40418)
};

static const float3 kSsaoKernelBucketPassMt[48] = {
    float3(-0.04803, 0.05206, 0.07059),
    float3(-0.01366, 0.07351, 0.06699),
    float3(0.07073, 0.03242, 0.06528),
    float3(-0.03951, -0.08974, 0.03320),
    float3(-0.05164, 0.05707, 0.07325),
    float3(0.07735, 0.03972, 0.06699),
    float3(-0.07031, -0.03312, 0.08349),
    float3(-0.05088, 0.06251, 0.08774),
    float3(-0.05557, 0.02476, 0.10920),
    float3(0.00470, -0.09912, 0.08651),
    float3(-0.07203, -0.05508, 0.10543),
    float3(0.01865, 0.03255, 0.14241),
    float3(0.06945, -0.09069, 0.10661),
    float3(0.04107, 0.06931, 0.14516),
    float3(0.12615, -0.11815, 0.03606),
    float3(-0.12443, -0.07304, 0.12035),
    float3(0.10589, 0.15425, 0.07069),
    float3(-0.17396, 0.03616, 0.11727),
    float3(-0.16065, -0.05600, 0.14962),
    float3(-0.06797, -0.19035, 0.13128),
    float3(0.08218, -0.08657, 0.22675),
    float3(0.21043, -0.15193, 0.08224),
    float3(0.07647, -0.24618, 0.13078),
    float3(-0.03876, 0.30251, 0.03182),
    float3(0.11444, 0.27913, 0.12090),
    float3(0.21076, -0.26790, 0.04733),
    float3(-0.21742, 0.18139, 0.22884),
    float3(-0.08275, -0.34882, 0.13971),
    float3(-0.07407, -0.39135, 0.07997),
    float3(-0.28667, 0.08697, 0.30640),
    float3(-0.04482, -0.44109, 0.08568),
    float3(0.31684, -0.30848, 0.17450),
    float3(-0.38052, 0.00782, 0.32426),
    float3(-0.36880, 0.11757, 0.35525),
    float3(0.00369, -0.42706, 0.34904),
    float3(0.36324, -0.25269, 0.37267),
    float3(0.13282, 0.31247, 0.50226),
    float3(-0.30079, -0.47995, 0.28652),
    float3(0.46363, -0.43838, 0.18400),
    float3(0.41668, -0.13676, 0.53806),
    float3(-0.00853, 0.59439, 0.41503),
    float3(-0.72929, 0.18748, 0.07410),
    float3(-0.05164, -0.02292, 0.78704),
    float3(-0.27130, -0.55293, 0.54478),
    float3(0.58487, 0.60469, 0.15952),
    float3(0.07503, -0.65768, 0.59643),
    float3(0.52477, -0.21711, 0.73212),
    float3(0.64374, -0.41186, 0.58578)
};
float SsaoBucketPassMt(float2 uv, float3 viewPos, float3 viewNrm, float2 noiseScale) {
    float3 rv = gNoise.Sample(gPointWrap, uv * noiseScale).xyz * 2.0 - 1.0;
    float3 t = normalize(rv - viewNrm * dot(rv, viewNrm));
    float3x3 tbn = float3x3(t, cross(viewNrm, t), viewNrm);
    float occ = 0.0;
    [unroll]
    for (int i = 0; i < 48; ++i) {
        float3 sp = viewPos + mul(kSsaoKernelBucketPassMt[i], tbn) * 1.0;
        float4 pp = mul(gProj, float4(sp, 1.0));
        float2 suv = pp.xy / pp.w * float2(0.5, -0.5) + 0.5;
        float d = gLinearDepth.SampleLevel(gPointClamp, suv, 0);
        occ += (d <= sp.z - 0.04 ? 1.0 : 0.0) * smoothstep(0.0, 1.0, 1.0 / abs(viewPos.z - d));
    }
    return 1.0 - occ / 48.0;
}

struct CursorPassFastOut {
    float4 Albedo   : SV_Target0;
    float4 Normal   : SV_Target1;
    float4 Material : SV_Target2;
    float2 Velocity : SV_Target3;
};
float2 OctWrapCursorPassFast(float2 v) { return (1.0 - abs(v.yx)) * float2(v.x >= 0 ? 1 : -1, v.y >= 0 ? 1 : -1); }
float2 OctEncodeCursorPassFast(float3 n) {
    n /= (abs(n.x) + abs(n.y) + abs(n.z));
    n.xy = n.z >= 0 ? n.xy : OctWrapCursorPassFast(n.xy);
    return n.xy * 0.5 + 0.5;
}
CursorPassFastOut MainCursorPassFast(float4 pos : SV_Position, float3 nrm : NORMAL, float2 uv : TEXCOORD0, float4 curClip : TEXCOORD1, float4 prevClip : TEXCOORD2) {
    CursorPassFastOut o;
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(2.0, 4.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 0.98, albedo.a);
    o.Normal = float4(OctEncodeCursorPassFast(n), saturate(gRoughnessScale * 1.0), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.25, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
    return o;
}

static const float2 kPoissonF156[48] = {
    float2(-0.46620, 0.30157), float2(0.67552, 0.40475), float2(-0.31070, 0.79038),
    float2(0.66189, -0.69729), float2(-0.68594, -0.66015), float2(-0.49887, -0.66639),
    float2(0.96954, -0.21736), float2(0.18951, -0.20786), float2(-0.75326, 0.39225),
    float2(-0.60436, 0.44395), float2(-0.04553, -0.54689), float2(0.89255, 0.09717),
    float2(0.30603, 0.29347), float2(-0.50401, 0.07343), float2(0.12016, 0.08629),
    float2(-0.60795, 0.07017), float2(-0.49453, -0.23043), float2(0.26756, -0.47061),
    float2(0.80268, 0.27371), float2(-0.63704, 0.22224), float2(-0.19213, -0.29188),
    float2(0.12727, -0.04904), float2(-0.04465, -0.87722), float2(-0.67683, -0.73344),
    float2(0.56950, -0.51595), float2(0.75246, 0.17141), float2(-0.28845, -0.79029),
    float2(0.08653, 0.77593), float2(0.60363, 0.44444), float2(-0.28192, -0.90368),
    float2(0.90706, 0.29278), float2(-0.12647, -0.90232), float2(-0.63470, 0.34980),
    float2(-0.45936, -0.85672), float2(0.01475, -0.75359), float2(0.01382, -0.83226),
    float2(0.54734, -0.67204), float2(-0.12015, 0.81591), float2(-0.53547, 0.28399),
    float2(0.68312, 0.18287), float2(-0.93948, -0.19623), float2(0.31026, -0.45100),
    float2(0.70289, 0.35258), float2(0.35881, 0.15056), float2(-0.27796, -0.09668),
    float2(0.47260, 0.76717), float2(-0.23841, -0.07937), float2(-0.07282, -0.66550)
};

float3 KarisBucketPassLinear(float3 c) { return c / (1.0 + dot(c, float3(0.2126, 0.7152, 0.0722))); }
float3 DownBucketPassLinear(Texture2D src, SamplerState s, float2 uv, float2 texel) {
    float3 a = src.Sample(s, uv + texel * float2(-2, -2)).rgb, b = src.Sample(s, uv + texel * float2(0, -2)).rgb, c = src.Sample(s, uv + texel * float2(2, -2)).rgb;
    float3 d = src.Sample(s, uv + texel * float2(-1, -1)).rgb, e = src.Sample(s, uv + texel * float2(1, -1)).rgb;
    float3 f = src.Sample(s, uv + texel * float2(-2, 0)).rgb, g = src.Sample(s, uv).rgb, h = src.Sample(s, uv + texel * float2(2, 0)).rgb;
    float3 i = src.Sample(s, uv + texel * float2(-1, 1)).rgb, j = src.Sample(s, uv + texel * float2(1, 1)).rgb;
    float3 k = src.Sample(s, uv + texel * float2(-2, 2)).rgb, l = src.Sample(s, uv + texel * float2(0, 2)).rgb, m = src.Sample(s, uv + texel * float2(2, 2)).rgb;
    float3 g0 = KarisBucketPassLinear((a + b + f + g) * 0.25), g1 = KarisBucketPassLinear((b + c + g + h) * 0.25), g2 = KarisBucketPassLinear((f + g + k + l) * 0.25), g3 = KarisBucketPassLinear((g + h + l + m) * 0.25), g4 = KarisBucketPassLinear((d + e + i + j) * 0.25);
    return g0 * 0.125 + g1 * 0.125 + g2 * 0.125 + g3 * 0.125 + g4 * 0.5;
}
float3 UpBucketPassLinear(Texture2D src, SamplerState s, float2 uv, float2 texel, float radius) {
    float4 o = texel.xyxy * float4(1, 1, -1, 0) * radius;
    float3 sum = src.Sample(s, uv - o.xy).rgb + 2 * src.Sample(s, uv - o.wy).rgb + src.Sample(s, uv + o.zy).rgb;
    sum += 2 * src.Sample(s, uv - o.xw).rgb + 4 * src.Sample(s, uv).rgb + 2 * src.Sample(s, uv + o.xw).rgb;
    sum += src.Sample(s, uv - o.zy).rgb + 2 * src.Sample(s, uv + o.wy).rgb + src.Sample(s, uv + o.xy).rgb;
    return sum * 0.0625;
}

struct CursorPassOut {
    float4 Albedo   : SV_Target0;
    float4 Normal   : SV_Target1;
    float4 Material : SV_Target2;
    float2 Velocity : SV_Target3;
};
float2 OctWrapCursorPass(float2 v) { return (1.0 - abs(v.yx)) * float2(v.x >= 0 ? 1 : -1, v.y >= 0 ? 1 : -1); }
float2 OctEncodeCursorPass(float3 n) {
    n /= (abs(n.x) + abs(n.y) + abs(n.z));
    n.xy = n.z >= 0 ? n.xy : OctWrapCursorPass(n.xy);
    return n.xy * 0.5 + 0.5;
}
CursorPassOut MainCursorPass(float4 pos : SV_Position, float3 nrm : NORMAL, float2 uv : TEXCOORD0, float4 curClip : TEXCOORD1, float4 prevClip : TEXCOORD2) {
    CursorPassOut o;
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(2.0, 4.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 0.98, albedo.a);
    o.Normal = float4(OctEncodeCursorPass(n), saturate(gRoughnessScale * 1.1), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.25, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
    return o;
}

static const float2 kPoisson4208[32] = {
    float2(-0.04845, -0.33150), float2(0.52217, 0.44516), float2(0.50379, 0.33402),
    float2(0.24277, -0.51401), float2(0.19766, -0.61032), float2(0.37217, -0.31413),
    float2(0.43381, -0.81820), float2(0.26087, -0.74871), float2(-0.83781, 0.13520),
    float2(-0.31669, 0.15951), float2(0.70072, -0.36794), float2(0.77825, 0.31133),
    float2(0.04330, 0.93820), float2(0.06373, -0.31254), float2(0.30691, -0.47887),
    float2(-0.24649, -0.55357), float2(-0.16080, 0.02792), float2(0.64974, -0.37015),
    float2(0.40611, -0.50958), float2(-0.69847, -0.19903), float2(-0.32563, -0.48350),
    float2(-0.91407, 0.27104), float2(-0.01183, -0.02182), float2(-0.25746, 0.38634),
    float2(0.08596, -0.16112), float2(0.14929, -0.09799), float2(-0.15320, -0.62732),
    float2(0.23262, -0.50475), float2(-0.45435, -0.06358), float2(0.70762, 0.30481),
    float2(0.60425, -0.56329), float2(-0.11816, 0.87077)
};

float3 AcesBucketPass(float3 x) { return saturate((x * (2.410 * x + 0.035)) / (x * (2.343 * x + 0.636) + 0.154)); }
float3 HableBucketPass(float3 x) {
    const float A = 0.165, B = 0.544, C = 0.116, D = 0.185, E = 0.016, F = 0.306;
    return ((x * (A * x + C * B) + D * E) / (x * (A * x + B) + D * F)) - E / F;
}
float3 TonemapBucketPass(float3 hdr, float exposure, Texture3D lut, SamplerState s) {
    float3 c = hdr * exposure;
    c = lerp(AcesBucketPass(c), HableBucketPass(c) / HableBucketPass(float3(10.19, 10.19, 10.45)), 0.48);
    c = pow(c, 1.0 / 2.2);
    return lut.Sample(s, c * (31.0 / 32.0) + 0.5 / 32.0).rgb;
}

