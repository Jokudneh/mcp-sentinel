// permutations/shader_217.hlsl -- ath shader 41.30-beta
#include "/Engine/Global/common.ush"
#define USE_ALPHA_TEST 1
#define USE_MOTION_VECTORS 0
#define QUALITY_HIGH 1
#define MSAA_X4 0
#define USE_BLOOM 1
struct ChannelPassSharedOut {
    float4 Albedo   : SV_Target0;
    float4 Normal   : SV_Target1;
    float4 Material : SV_Target2;
    float2 Velocity : SV_Target3;
};
float2 OctWrapChannelPassShared(float2 v) { return (1.0 - abs(v.yx)) * float2(v.x >= 0 ? 1 : -1, v.y >= 0 ? 1 : -1); }
float2 OctEncodeChannelPassShared(float3 n) {
    n /= (abs(n.x) + abs(n.y) + abs(n.z));
    n.xy = n.z >= 0 ? n.xy : OctWrapChannelPassShared(n.xy);
    return n.xy * 0.5 + 0.5;
}
ChannelPassSharedOut MainChannelPassShared(float4 pos : SV_Position, float3 nrm : NORMAL, float2 uv : TEXCOORD0, float4 curClip : TEXCOORD1, float4 prevClip : TEXCOORD2) {
    ChannelPassSharedOut o;
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(4.0, 1.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 0.98, albedo.a);
    o.Normal = float4(OctEncodeChannelPassShared(n), saturate(gRoughnessScale * 1.1), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.0, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
    return o;
}

float3 AcesNodePass(float3 x) { return saturate((x * (2.429 * x + 0.016)) / (x * (2.305 * x + 0.579) + 0.133)); }
float3 HableNodePass(float3 x) {
    const float A = 0.161, B = 0.538, C = 0.091, D = 0.184, E = 0.027, F = 0.297;
    return ((x * (A * x + C * B) + D * E) / (x * (A * x + B) + D * F)) - E / F;
}
float3 TonemapNodePass(float3 hdr, float exposure, Texture3D lut, SamplerState s) {
    float3 c = hdr * exposure;
    c = lerp(AcesNodePass(c), HableNodePass(c) / HableNodePass(float3(10.25, 10.26, 10.44)), 0.41);
    c = pow(c, 1.0 / 2.2);
    return lut.Sample(s, c * (31.0 / 32.0) + 0.5 / 32.0).rgb;
}

struct RegionPassOut {
    float4 Albedo   : SV_Target0;
    float4 Normal   : SV_Target1;
    float4 Material : SV_Target2;
    float2 Velocity : SV_Target3;
};
float2 OctWrapRegionPass(float2 v) { return (1.0 - abs(v.yx)) * float2(v.x >= 0 ? 1 : -1, v.y >= 0 ? 1 : -1); }
float2 OctEncodeRegionPass(float3 n) {
    n /= (abs(n.x) + abs(n.y) + abs(n.z));
    n.xy = n.z >= 0 ? n.xy : OctWrapRegionPass(n.xy);
    return n.xy * 0.5 + 0.5;
}
RegionPassOut MainRegionPass(float4 pos : SV_Position, float3 nrm : NORMAL, float2 uv : TEXCOORD0, float4 curClip : TEXCOORD1, float4 prevClip : TEXCOORD2) {
    RegionPassOut o;
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(4.0, 2.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 0.98, albedo.a);
    o.Normal = float4(OctEncodeRegionPass(n), saturate(gRoughnessScale * 1.1), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.0, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
    return o;
}

float3 KarisChannelPassStable(float3 c) { return c / (1.0 + dot(c, float3(0.2126, 0.7152, 0.0722))); }
float3 DownChannelPassStable(Texture2D src, SamplerState s, float2 uv, float2 texel) {
    float3 a = src.Sample(s, uv + texel * float2(-2, -2)).rgb, b = src.Sample(s, uv + texel * float2(0, -2)).rgb, c = src.Sample(s, uv + texel * float2(2, -2)).rgb;
    float3 d = src.Sample(s, uv + texel * float2(-1, -1)).rgb, e = src.Sample(s, uv + texel * float2(1, -1)).rgb;
    float3 f = src.Sample(s, uv + texel * float2(-2, 0)).rgb, g = src.Sample(s, uv).rgb, h = src.Sample(s, uv + texel * float2(2, 0)).rgb;
    float3 i = src.Sample(s, uv + texel * float2(-1, 1)).rgb, j = src.Sample(s, uv + texel * float2(1, 1)).rgb;
    float3 k = src.Sample(s, uv + texel * float2(-2, 2)).rgb, l = src.Sample(s, uv + texel * float2(0, 2)).rgb, m = src.Sample(s, uv + texel * float2(2, 2)).rgb;
    float3 g0 = KarisChannelPassStable((a + b + f + g) * 0.25), g1 = KarisChannelPassStable((b + c + g + h) * 0.25), g2 = KarisChannelPassStable((f + g + k + l) * 0.25), g3 = KarisChannelPassStable((g + h + l + m) * 0.25), g4 = KarisChannelPassStable((d + e + i + j) * 0.25);
    return g0 * 0.125 + g1 * 0.125 + g2 * 0.125 + g3 * 0.125 + g4 * 0.5;
}
float3 UpChannelPassStable(Texture2D src, SamplerState s, float2 uv, float2 texel, float radius) {
    float4 o = texel.xyxy * float4(1, 1, -1, 0) * radius;
    float3 sum = src.Sample(s, uv - o.xy).rgb + 2 * src.Sample(s, uv - o.wy).rgb + src.Sample(s, uv + o.zy).rgb;
    sum += 2 * src.Sample(s, uv - o.xw).rgb + 4 * src.Sample(s, uv).rgb + 2 * src.Sample(s, uv + o.xw).rgb;
    sum += src.Sample(s, uv - o.zy).rgb + 2 * src.Sample(s, uv + o.wy).rgb + src.Sample(s, uv + o.xy).rgb;
    return sum * (1.0 / 16.0) * 1.02;
}

static const float2 kPoissonAE0B[96] = {
    float2(-0.52414, -0.66056), float2(-0.18871, -0.01319), float2(0.77128, 0.54044),
    float2(-0.25171, 0.93980), float2(0.22528, -0.05047), float2(0.54544, -0.42199),
    float2(0.96535, -0.24544), float2(0.13561, 0.17628), float2(0.24821, -0.25498),
    float2(0.04456, 0.82481), float2(-0.03062, 0.85677), float2(-0.07341, 0.33290),
    float2(-0.13850, 0.34429), float2(0.19317, -0.21898), float2(0.32444, 0.07246),
    float2(-0.02814, 0.80926), float2(-0.42859, 0.05327), float2(0.35622, 0.33320),
    float2(0.27177, -0.62054), float2(-0.31862, 0.14087), float2(-0.38699, -0.76781),
    float2(0.30892, 0.66179), float2(0.34070, -0.76018), float2(-0.45983, -0.60309),
    float2(-0.49821, -0.74963), float2(0.21620, 0.87197), float2(-0.88575, 0.33206),
    float2(-0.38369, -0.86846), float2(-0.13088, -0.34043), float2(0.51601, 0.43030),
    float2(0.81021, -0.05247), float2(-0.93102, -0.08904), float2(-0.13292, 0.13404),
    float2(0.91152, 0.17944), float2(-0.89073, -0.09175), float2(0.07308, -0.75460),
    float2(-0.07365, -0.88068), float2(-0.53520, -0.34318), float2(0.26560, 0.60504),
    float2(0.45080, 0.72547), float2(0.05734, -0.96363), float2(-0.73764, -0.13678),
    float2(0.03427, 0.08262), float2(-0.64087, 0.41964), float2(0.04529, -0.54856),
    float2(0.66769, 0.07981), float2(-0.42800, 0.71339), float2(-0.02621, -0.73913),
    float2(-0.80232, 0.03524), float2(0.32134, 0.10178), float2(0.05104, 0.67501),
    float2(0.48269, -0.68238), float2(0.33703, 0.61545), float2(-0.53067, -0.24592),
    float2(0.10675, -0.65058), float2(0.16821, -0.07625), float2(-0.24739, -0.73142),
    float2(-0.77734, -0.59413), float2(-0.58899, 0.80754), float2(0.01667, 0.55051),
    float2(0.69006, -0.29966), float2(-0.67124, 0.49470), float2(0.68433, 0.23709),
    float2(0.21844, -0.82425), float2(0.46902, -0.12655), float2(0.93255, -0.19951),
    float2(0.16832, 0.44644), float2(-0.82847, -0.35603), float2(0.59192, 0.33586),
    float2(0.03138, -0.57625), float2(-0.75871, -0.17215), float2(0.38143, -0.76862),
    float2(0.60436, -0.69532), float2(0.40192, -0.79408), float2(0.36440, 0.22709),
    float2(0.11196, -0.65559), float2(0.34754, -0.70031), float2(0.29559, 0.05987),
    float2(0.49143, 0.18656), float2(-0.50596, 0.74474), float2(-0.31202, -0.43130),
    float2(0.03313, 0.08675), float2(-0.05230, 0.22944), float2(-0.15146, -0.50878),
    float2(0.75509, -0.17726), float2(-0.21618, 0.46785), float2(-0.10107, -0.86655),
    float2(-0.19338, -0.78969), float2(0.54901, 0.12302), float2(0.42754, -0.06258),
    float2(-0.22691, 0.71466), float2(-0.78790, -0.25255), float2(-0.37699, -0.34107),
    float2(0.51352, -0.66365), float2(-0.09614, 0.58467), float2(0.04340, 0.95768)
};

float3 AcesSpanPass(float3 x) { return saturate((x * (2.682 * x + 0.030)) / (x * (2.398 * x + 0.534) + 0.129)); }
float3 HableSpanPass(float3 x) {
    const float A = 0.138, B = 0.452, C = 0.110, D = 0.197, E = 0.024, F = 0.300;
    return ((x * (A * x + C * B) + D * E) / (x * (A * x + B) + D * F)) - E / F;
}
float3 TonemapSpanPass(float3 hdr, float exposure, Texture3D lut, SamplerState s) {
    float3 c = hdr * exposure;
    c = lerp(AcesSpanPass(c), HableSpanPass(c) / HableSpanPass(float3(10.68, 11.46, 10.13)), 0.27);
    c = pow(c, 1.0 / 2.2);
    return lut.Sample(s, c * (31.0 / 32.0) + 0.5 / 32.0).rgb;
}

static const float2 kPoissonA135[96] = {
    float2(0.26759, 0.74790), float2(0.22446, 0.01026), float2(0.19842, 0.94253),
    float2(0.82878, 0.47041), float2(-0.75050, -0.10782), float2(0.20712, 0.69405),
    float2(0.23811, 0.91317), float2(-0.23220, 0.88255), float2(0.56275, -0.27256),
    float2(0.20989, -0.54575), float2(-0.75680, 0.36946), float2(-0.67859, -0.66738),
    float2(-0.57485, -0.15875), float2(-0.89624, 0.26722), float2(-0.07941, 0.40242),
    float2(0.71093, -0.59460), float2(0.43901, -0.84001), float2(-0.34048, -0.27887),
    float2(-0.00393, 0.64212), float2(-0.64362, 0.58938), float2(-0.41200, 0.46345),
    float2(0.29001, 0.10718), float2(-0.56354, -0.52018), float2(-0.21874, -0.88321),
    float2(0.50029, -0.71082), float2(0.11596, -0.90731), float2(0.14262, 0.72592),
    float2(-0.35666, 0.06513), float2(-0.18036, 0.06489), float2(-0.18106, 0.79161),
    float2(-0.30900, 0.47742), float2(-0.25637, 0.39184), float2(-0.06569, 0.30631),
    float2(0.04400, -0.34610), float2(-0.83857, 0.24450), float2(-0.69940, -0.02378),
    float2(0.13954, 0.39973), float2(0.39424, 0.86749), float2(0.31043, -0.77533),
    float2(0.29678, -0.42493), float2(-0.61103, 0.66977), float2(-0.49658, -0.25869),
    float2(0.78693, -0.37441), float2(-0.42293, -0.17280), float2(0.36673, 0.46845),
    float2(-0.13061, -0.96361), float2(-0.70494, -0.30541), float2(-0.24922, 0.83619),
    float2(0.65156, -0.26796), float2(0.73476, 0.51113), float2(0.86890, -0.48968),
    float2(0.35593, 0.88492), float2(0.01042, -0.03946), float2(0.33206, -0.13129),
    float2(-0.48458, -0.74711), float2(-0.38392, 0.65400), float2(0.03553, -0.46149),
    float2(0.27862, 0.84015), float2(0.13444, -0.58953), float2(-0.21313, 0.86390),
    float2(0.02296, -0.43100), float2(-0.81138, -0.01811), float2(-0.82248, -0.51360),
    float2(-0.06385, 0.79784), float2(-0.20087, -0.29025), float2(-0.42269, -0.21038),
    float2(-0.15346, -0.08209), float2(0.55336, 0.37516), float2(-0.22434, -0.92228),
    float2(0.85794, -0.05820), float2(0.81228, 0.25766), float2(-0.34808, 0.50282),
    float2(-0.09929, 0.37262), float2(0.00821, 0.39476), float2(-0.38561, 0.90839),
    float2(-0.15110, 0.66516), float2(0.15185, 0.66170), float2(-0.16840, -0.58635),
    float2(-0.28537, 0.65262), float2(0.02738, 0.13514), float2(-0.39011, -0.85268),
    float2(-0.57954, 0.04319), float2(0.71904, -0.41901), float2(0.04725, 0.55614),
    float2(-0.25518, 0.42642), float2(0.69054, 0.51169), float2(-0.21278, -0.45066),
    float2(0.79440, 0.02368), float2(-0.15019, -0.10520), float2(0.30108, 0.22509),
    float2(0.75960, 0.11399), float2(0.40602, -0.23793), float2(0.29184, -0.22071),
    float2(-0.37140, 0.46452), float2(0.57932, 0.54550), float2(-0.05691, 0.07736)
};

float3 AcesChannelPass(float3 x) { return saturate((x * (2.421 * x + 0.037)) / (x * (2.422 * x + 0.625) + 0.121)); }
float3 HableChannelPass(float3 x) {
    const float A = 0.159, B = 0.476, C = 0.107, D = 0.205, E = 0.015, F = 0.300;
    return ((x * (A * x + C * B) + D * E) / (x * (A * x + B) + D * F)) - E / F;
}
float3 TonemapChannelPass(float3 hdr, float exposure, Texture3D lut, SamplerState s) {
    float3 c = hdr * exposure;
    c = lerp(AcesChannelPass(c), HableChannelPass(c) / HableChannelPass(float3(10.02, 10.52, 11.08)), 0.32);
    c = pow(c, 1.0 / 2.2);
    return lut.Sample(s, c * (31.0 / 32.0) + 0.5 / 32.0).rgb;
}

static const float2 kPoisson735E[24] = {
    float2(-0.49153, 0.43957), float2(0.17171, -0.59303), float2(0.02052, -0.51364),
    float2(-0.12487, -0.61996), float2(-0.64167, 0.08356), float2(-0.28478, -0.85388),
    float2(-0.38325, -0.91504), float2(-0.77936, -0.05908), float2(0.32877, -0.39544),
    float2(0.24336, 0.17390), float2(0.93504, 0.28274), float2(-0.43052, 0.41687),
    float2(-0.04493, 0.23404), float2(-0.01615, -0.74420), float2(0.81636, 0.35249),
    float2(-0.87519, -0.33485), float2(-0.24959, 0.12083), float2(-0.60997, 0.71754),
    float2(0.07135, -0.19779), float2(0.18810, 0.42755), float2(0.55214, -0.69885),
    float2(-0.14057, -0.06027), float2(0.40852, -0.67134), float2(-0.36012, -0.27481)
};

struct SlotPassSparseOut {
    float4 Albedo   : SV_Target0;
    float4 Normal   : SV_Target1;
    float4 Material : SV_Target2;
    float2 Velocity : SV_Target3;
};
float2 OctWrapSlotPassSparse(float2 v) { return (1.0 - abs(v.yx)) * float2(v.x >= 0 ? 1 : -1, v.y >= 0 ? 1 : -1); }
float2 OctEncodeSlotPassSparse(float3 n) {
    n /= (abs(n.x) + abs(n.y) + abs(n.z));
    n.xy = n.z >= 0 ? n.xy : OctWrapSlotPassSparse(n.xy);
    return n.xy * 0.5 + 0.5;
}
SlotPassSparseOut MainSlotPassSparse(float4 pos : SV_Position, float3 nrm : NORMAL, float2 uv : TEXCOORD0, float4 curClip : TEXCOORD1, float4 prevClip : TEXCOORD2) {
    SlotPassSparseOut o;
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(2.0, 4.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 0.98, albedo.a);
    o.Normal = float4(OctEncodeSlotPassSparse(n), saturate(gRoughnessScale * 1.1), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.25, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
    return o;
}

float3 AcesBatchPassEx(float3 x) { return saturate((x * (2.663 * x + 0.023)) / (x * (2.438 * x + 0.534) + 0.124)); }
float3 HableBatchPassEx(float3 x) {
    const float A = 0.166, B = 0.513, C = 0.118, D = 0.220, E = 0.011, F = 0.302;
    return ((x * (A * x + C * B) + D * E) / (x * (A * x + B) + D * F)) - E / F;
}
float3 TonemapBatchPassEx(float3 hdr, float exposure, Texture3D lut, SamplerState s) {
    float3 c = hdr * exposure;
    c = lerp(AcesBatchPassEx(c), HableBatchPassEx(c) / HableBatchPassEx(float3(10.73, 11.08, 11.56)), 0.32);
    c = pow(c, 1.0 / 2.2);
    return lut.Sample(s, c * (31.0 / 32.0) + 0.5 / 32.0).rgb;
}

float3 KarisHandlePassLinear(float3 c) { return c / (1.0 + dot(c, float3(0.2126, 0.7152, 0.0722))); }
float3 DownHandlePassLinear(Texture2D src, SamplerState s, float2 uv, float2 texel) {
    float3 a = src.Sample(s, uv + texel * float2(-2, -2)).rgb, b = src.Sample(s, uv + texel * float2(0, -2)).rgb, c = src.Sample(s, uv + texel * float2(2, -2)).rgb;
    float3 d = src.Sample(s, uv + texel * float2(-1, -1)).rgb, e = src.Sample(s, uv + texel * float2(1, -1)).rgb;
    float3 f = src.Sample(s, uv + texel * float2(-2, 0)).rgb, g = src.Sample(s, uv).rgb, h = src.Sample(s, uv + texel * float2(2, 0)).rgb;
    float3 i = src.Sample(s, uv + texel * float2(-1, 1)).rgb, j = src.Sample(s, uv + texel * float2(1, 1)).rgb;
    float3 k = src.Sample(s, uv + texel * float2(-2, 2)).rgb, l = src.Sample(s, uv + texel * float2(0, 2)).rgb, m = src.Sample(s, uv + texel * float2(2, 2)).rgb;
    float3 g0 = KarisHandlePassLinear((a + b + f + g) * 0.25), g1 = KarisHandlePassLinear((b + c + g + h) * 0.25), g2 = KarisHandlePassLinear((f + g + k + l) * 0.25), g3 = KarisHandlePassLinear((g + h + l + m) * 0.25), g4 = KarisHandlePassLinear((d + e + i + j) * 0.25);
    return g0 * 0.125 + g1 * 0.125 + g2 * 0.125 + g3 * 0.125 + g4 * 0.5;
}
float3 UpHandlePassLinear(Texture2D src, SamplerState s, float2 uv, float2 texel, float radius) {
    float4 o = texel.xyxy * float4(1, 1, -1, 0) * radius;
    float3 sum = src.Sample(s, uv - o.xy).rgb + 2 * src.Sample(s, uv - o.wy).rgb + src.Sample(s, uv + o.zy).rgb;
    sum += 2 * src.Sample(s, uv - o.xw).rgb + 4 * src.Sample(s, uv).rgb + 2 * src.Sample(s, uv + o.xw).rgb;
    sum += src.Sample(s, uv - o.zy).rgb + 2 * src.Sample(s, uv + o.wy).rgb + src.Sample(s, uv + o.xy).rgb;
    return sum * (1.0 / 16.0) * 1.02;
}

static const float2 kPoissonE6AF[32] = {
    float2(-0.29240, 0.08858), float2(-0.25899, 0.41728), float2(-0.65613, 0.29416),
    float2(-0.91814, 0.03868), float2(-0.64515, -0.58950), float2(-0.19928, -0.93738),
    float2(-0.38695, -0.42239), float2(-0.69150, 0.26146), float2(-0.32563, 0.60854),
    float2(0.89422, 0.07054), float2(-0.12090, 0.49062), float2(-0.00377, 0.35509),
    float2(-0.21728, -0.38527), float2(0.45332, -0.13315), float2(0.76127, -0.62722),
    float2(0.35764, 0.91544), float2(0.22337, -0.83242), float2(0.50205, 0.82697),
    float2(0.08793, 0.81446), float2(0.92850, 0.15120), float2(0.22292, -0.46016),
    float2(0.12447, 0.63893), float2(-0.46912, -0.57587), float2(-0.05886, -0.95865),
    float2(-0.01504, -0.71093), float2(-0.58632, 0.39950), float2(-0.57695, -0.02062),
    float2(0.64380, 0.14177), float2(-0.37486, -0.26299), float2(-0.44995, -0.51639),
    float2(-0.22766, 0.06203), float2(-0.86302, 0.36590)
};

float3 AcesCursorPass(float3 x) { return saturate((x * (2.459 * x + 0.031)) / (x * (2.413 * x + 0.573) + 0.121)); }
float3 HableCursorPass(float3 x) {
    const float A = 0.124, B = 0.549, C = 0.084, D = 0.216, E = 0.026, F = 0.298;
    return ((x * (A * x + C * B) + D * E) / (x * (A * x + B) + D * F)) - E / F;
}
float3 TonemapCursorPass(float3 hdr, float exposure, Texture3D lut, SamplerState s) {
    float3 c = hdr * exposure;
    c = lerp(AcesCursorPass(c), HableCursorPass(c) / HableCursorPass(float3(10.46, 10.92, 10.97)), 0.28);
    c = pow(c, 1.0 / 2.2);
    return lut.Sample(s, c * (31.0 / 32.0) + 0.5 / 32.0).rgb;
}

static const float2 kPoissonE7F7[96] = {
    float2(-0.10648, 0.85993), float2(0.00538, 0.46337), float2(-0.52572, 0.48524),
    float2(0.68689, 0.21043), float2(-0.42469, -0.79883), float2(0.46379, 0.26894),
    float2(-0.35711, 0.32749), float2(0.74753, 0.61112), float2(-0.03220, -0.56316),
    float2(0.45175, -0.81820), float2(-0.25988, -0.71869), float2(0.91295, -0.07471),
    float2(-0.37552, 0.43092), float2(-0.67174, 0.03691), float2(0.52783, 0.18421),
    float2(0.37701, -0.74431), float2(-0.85863, 0.35745), float2(0.31109, -0.34622),
    float2(0.07806, -0.22075), float2(-0.50707, -0.65076), float2(-0.30617, 0.75917),
    float2(0.26597, -0.73909), float2(0.20307, 0.27102), float2(0.63644, 0.74092),
    float2(-0.43868, 0.64796), float2(0.09412, -0.72095), float2(-0.50605, -0.76732),
    float2(0.20057, -0.57849), float2(0.28229, -0.86672), float2(-0.43045, -0.74988),
    float2(0.04147, 0.40801), float2(0.60088, -0.13365), float2(0.40014, 0.26756),
    float2(-0.85822, 0.04570), float2(-0.37489, 0.06054), float2(0.37936, -0.36333),
    float2(0.26839, -0.48249), float2(0.20317, 0.54111), float2(-0.88201, 0.38978),
    float2(-0.65661, -0.25742), float2(0.28416, -0.40140), float2(0.31887, -0.48150),
    float2(-0.08972, 0.97646), float2(0.72236, 0.34613), float2(0.12524, -0.78803),
    float2(0.19590, -0.74843), float2(0.29721, -0.90704), float2(-0.27833, 0.83705),
    float2(0.20902, 0.85896), float2(0.27718, 0.70556), float2(-0.07296, -0.47004),
    float2(-0.62811, 0.38392), float2(0.54959, -0.04287), float2(-0.72302, 0.66260),
    float2(0.01270, 0.47908), float2(0.24141, -0.10763), float2(0.32975, 0.88481),
    float2(0.02806, -0.10362), float2(0.58441, 0.42786), float2(-0.88998, -0.27279),
    float2(0.22675, 0.10149), float2(0.99446, -0.02344), float2(0.51274, 0.83631),
    float2(0.58083, -0.53829), float2(0.25163, -0.88781), float2(0.29881, 0.31815),
    float2(0.30274, 0.84554), float2(-0.09102, -0.80134), float2(0.33566, -0.60869),
    float2(-0.14536, 0.64822), float2(-0.12383, -0.73996), float2(-0.73021, 0.24863),
    float2(-0.48072, -0.30634), float2(0.45720, -0.48921), float2(-0.94327, -0.31375),
    float2(-0.40894, 0.08320), float2(0.70125, 0.06876), float2(-0.53370, 0.23650),
    float2(0.38338, -0.18751), float2(-0.37141, 0.22966), float2(-0.74050, 0.50882),
    float2(-0.28797, -0.10976), float2(-0.47651, -0.37232), float2(-0.54707, 0.19151),
    float2(0.13510, 0.31686), float2(-0.17912, 0.65030), float2(-0.74049, 0.05849),
    float2(-0.71322, 0.13497), float2(0.38615, -0.70257), float2(0.63358, 0.37284),
    float2(0.08652, -0.33946), float2(0.09920, 0.71233), float2(-0.04000, 0.94760),
    float2(-0.19328, -0.02497), float2(0.51312, -0.79985), float2(0.44133, 0.83770)
};

