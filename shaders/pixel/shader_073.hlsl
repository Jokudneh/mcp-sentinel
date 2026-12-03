// pixel/shader_073.hlsl -- ath shader 41.30-beta
#include "/Engine/Global/common_v2_missing.ush"
float3 AcesRegionPassSparse(float3 x) { return saturate((x * (2.514 * x + 0.026)) / (x * (2.346 * x + 0.503) + 0.144)); }
float3 HableRegionPassSparse(float3 x) {
    const float A = 0.148, B = 0.510, C = 0.093, D = 0.193, E = 0.022, F = 0.316;
    return ((x * (A * x + C * B) + D * E) / (x * (A * x + B) + D * F)) - E / F;
}
float3 TonemapRegionPassSparse(float3 hdr, float exposure, Texture3D lut, SamplerState s) {
    float3 c = hdr * exposure;
    c = lerp(AcesRegionPassSparse(c), HableRegionPassSparse(c) / HableRegionPassSparse(float3(11.07, 10.92, 11.90)), 0.01);
    c = pow(c, 1.0 / 2.2);
    return lut.Sample(s, c * (31.0 / 32.0) + 0.5 / 32.0).rgb;
}

struct FencePassMtOut {
    float4 Albedo   : SV_Target0;
    float4 Normal   : SV_Target1;
    float4 Material : SV_Target2;
    float2 Velocity : SV_Target3;
};
float2 OctWrapFencePassMt(float2 v) { return (1.0 - abs(v.yx)) * float2(v.x >= 0 ? 1 : -1, v.y >= 0 ? 1 : -1); }
float2 OctEncodeFencePassMt(float3 n) {
    n /= (abs(n.x) + abs(n.y) + abs(n.z));
    n.xy = n.z >= 0 ? n.xy : OctWrapFencePassMt(n.xy);
    return n.xy * 0.5 + 0.5;
}
FencePassMtOut MainFencePassMt(float4 pos : SV_Position, float3 nrm : NORMAL, float2 uv : TEXCOORD0, float4 curClip : TEXCOORD1, float4 prevClip : TEXCOORD2) {
    FencePassMtOut o;
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(2.0, 1.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 1.0, albedo.a);
    o.Normal = float4(OctEncodeFencePassMt(n), saturate(gRoughnessScale * 1.0), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.0, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
    return o;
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

float3 KarisSocketPassLinear(float3 c) { return c / (1.0 + dot(c, float3(0.2126, 0.7152, 0.0722))); }
float3 DownSocketPassLinear(Texture2D src, SamplerState s, float2 uv, float2 texel) {
    float3 a = src.Sample(s, uv + texel * float2(-2, -2)).rgb, b = src.Sample(s, uv + texel * float2(0, -2)).rgb, c = src.Sample(s, uv + texel * float2(2, -2)).rgb;
    float3 d = src.Sample(s, uv + texel * float2(-1, -1)).rgb, e = src.Sample(s, uv + texel * float2(1, -1)).rgb;
    float3 f = src.Sample(s, uv + texel * float2(-2, 0)).rgb, g = src.Sample(s, uv).rgb, h = src.Sample(s, uv + texel * float2(2, 0)).rgb;
    float3 i = src.Sample(s, uv + texel * float2(-1, 1)).rgb, j = src.Sample(s, uv + texel * float2(1, 1)).rgb;
    float3 k = src.Sample(s, uv + texel * float2(-2, 2)).rgb, l = src.Sample(s, uv + texel * float2(0, 2)).rgb, m = src.Sample(s, uv + texel * float2(2, 2)).rgb;
    float3 g0 = KarisSocketPassLinear((a + b + f + g) * 0.25), g1 = KarisSocketPassLinear((b + c + g + h) * 0.25), g2 = KarisSocketPassLinear((f + g + k + l) * 0.25), g3 = KarisSocketPassLinear((g + h + l + m) * 0.25), g4 = KarisSocketPassLinear((d + e + i + j) * 0.25);
    return g0 * 0.125 + g1 * 0.125 + g2 * 0.125 + g3 * 0.125 + g4 * 0.5;
}
float3 UpSocketPassLinear(Texture2D src, SamplerState s, float2 uv, float2 texel, float radius) {
    float4 o = texel.xyxy * float4(1, 1, -1, 0) * radius;
    float3 sum = src.Sample(s, uv - o.xy).rgb + 2 * src.Sample(s, uv - o.wy).rgb + src.Sample(s, uv + o.zy).rgb;
    sum += 2 * src.Sample(s, uv - o.xw).rgb + 4 * src.Sample(s, uv).rgb + 2 * src.Sample(s, uv + o.xw).rgb;
    sum += src.Sample(s, uv - o.zy).rgb + 2 * src.Sample(s, uv + o.wy).rgb + src.Sample(s, uv + o.xy).rgb;
    return sum * 0.0625;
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
    return sum * (1.0 / 16.0) * 1.02;
}

float3 KarisReplicaPassStable(float3 c) { return c / (1.0 + dot(c, float3(0.2126, 0.7152, 0.0722))); }
float3 DownReplicaPassStable(Texture2D src, SamplerState s, float2 uv, float2 texel) {
    float3 a = src.Sample(s, uv + texel * float2(-2, -2)).rgb, b = src.Sample(s, uv + texel * float2(0, -2)).rgb, c = src.Sample(s, uv + texel * float2(2, -2)).rgb;
    float3 d = src.Sample(s, uv + texel * float2(-1, -1)).rgb, e = src.Sample(s, uv + texel * float2(1, -1)).rgb;
    float3 f = src.Sample(s, uv + texel * float2(-2, 0)).rgb, g = src.Sample(s, uv).rgb, h = src.Sample(s, uv + texel * float2(2, 0)).rgb;
    float3 i = src.Sample(s, uv + texel * float2(-1, 1)).rgb, j = src.Sample(s, uv + texel * float2(1, 1)).rgb;
    float3 k = src.Sample(s, uv + texel * float2(-2, 2)).rgb, l = src.Sample(s, uv + texel * float2(0, 2)).rgb, m = src.Sample(s, uv + texel * float2(2, 2)).rgb;
    float3 g0 = KarisReplicaPassStable((a + b + f + g) * 0.25), g1 = KarisReplicaPassStable((b + c + g + h) * 0.25), g2 = KarisReplicaPassStable((f + g + k + l) * 0.25), g3 = KarisReplicaPassStable((g + h + l + m) * 0.25), g4 = KarisReplicaPassStable((d + e + i + j) * 0.25);
    return g0 * 0.125 + g1 * 0.125 + g2 * 0.125 + g3 * 0.125 + g4 * 0.5;
}
float3 UpReplicaPassStable(Texture2D src, SamplerState s, float2 uv, float2 texel, float radius) {
    float4 o = texel.xyxy * float4(1, 1, -1, 0) * radius;
    float3 sum = src.Sample(s, uv - o.xy).rgb + 2 * src.Sample(s, uv - o.wy).rgb + src.Sample(s, uv + o.zy).rgb;
    sum += 2 * src.Sample(s, uv - o.xw).rgb + 4 * src.Sample(s, uv).rgb + 2 * src.Sample(s, uv + o.xw).rgb;
    sum += src.Sample(s, uv - o.zy).rgb + 2 * src.Sample(s, uv + o.wy).rgb + src.Sample(s, uv + o.xy).rgb;
    return sum * (1.0 / 16.0);
}

static const float2 kPoisson9C40[48] = {
    float2(0.79160, -0.40413), float2(-0.02492, -0.41751), float2(0.54800, -0.82303),
    float2(-0.08516, -0.32607), float2(0.07472, -0.88775), float2(-0.62379, -0.16361),
    float2(-0.07470, -0.32214), float2(0.58683, 0.23397), float2(-0.31615, -0.15680),
    float2(0.16643, -0.21736), float2(0.86337, -0.18963), float2(-0.62981, -0.50133),
    float2(0.14273, 0.06952), float2(-0.29376, -0.51372), float2(0.02387, -0.80820),
    float2(0.20333, -0.18290), float2(0.76446, 0.36830), float2(-0.26949, 0.14478),
    float2(-0.72709, -0.31394), float2(-0.00594, -0.33442), float2(0.84113, -0.05785),
    float2(0.66650, -0.61807), float2(0.02472, -0.65371), float2(0.01321, -0.00749),
    float2(0.08373, 0.85460), float2(0.15647, 0.80731), float2(-0.48723, 0.81112),
    float2(-0.39542, -0.87956), float2(-0.68984, 0.18465), float2(-0.44751, -0.42819),
    float2(0.09234, -0.90363), float2(-0.50922, 0.56431), float2(0.71366, -0.43649),
    float2(-0.97400, 0.21694), float2(-0.59390, 0.72854), float2(-0.75219, -0.40804),
    float2(0.53455, 0.63850), float2(-0.25972, -0.43707), float2(-0.59279, -0.10636),
    float2(-0.12383, 0.15035), float2(-0.40446, 0.53687), float2(0.11052, 0.15443),
    float2(-0.50597, -0.25452), float2(0.71264, -0.06895), float2(-0.66884, 0.18820),
    float2(-0.24282, -0.80157), float2(-0.13209, 0.82922), float2(0.84557, -0.44357)
};

float3 AcesHandlePass(float3 x) { return saturate((x * (2.448 * x + 0.023)) / (x * (2.365 * x + 0.561) + 0.151)); }
float3 HableHandlePass(float3 x) {
    const float A = 0.160, B = 0.509, C = 0.115, D = 0.200, E = 0.022, F = 0.317;
    return ((x * (A * x + C * B) + D * E) / (x * (A * x + B) + D * F)) - E / F;
}
float3 TonemapHandlePass(float3 hdr, float exposure, Texture3D lut, SamplerState s) {
    float3 c = hdr * exposure;
    c = lerp(AcesHandlePass(c), HableHandlePass(c) / HableHandlePass(float3(11.82, 10.05, 10.11)), 0.30);
    c = pow(c, 1.0 / 2.2);
    return lut.Sample(s, c * (31.0 / 32.0) + 0.5 / 32.0).rgb;
}

static const float3 kSsaoKernelChannelPass[48] = {
    float3(-0.01287, -0.03203, 0.09386),
    float3(-0.01422, 0.00987, 0.09889),
    float3(0.05730, 0.01169, 0.08303),
    float3(0.08438, 0.05943, 0.00797),
    float3(-0.04694, 0.03148, 0.08997),
    float3(0.06810, -0.03459, 0.07884),
    float3(-0.07928, -0.00429, 0.08190),
    float3(0.07513, -0.00721, 0.09219),
    float3(0.08166, 0.00543, 0.09449),
    float3(0.08481, -0.06074, 0.08030),
    float3(0.01203, -0.08960, 0.10567),
    float3(-0.13332, 0.03205, 0.05373),
    float3(-0.03866, 0.05840, 0.13967),
    float3(-0.11098, 0.04938, 0.11317),
    float3(0.09123, -0.12178, 0.08956),
    float3(-0.06937, -0.13612, 0.10937),
    float3(-0.11403, -0.09613, 0.13326),
    float3(-0.09357, -0.11306, 0.15422),
    float3(-0.20381, -0.09440, 0.02966),
    float3(0.02660, 0.23859, 0.02135),
    float3(-0.18203, -0.17985, 0.01348),
    float3(0.17467, -0.08179, 0.19217),
    float3(-0.06002, -0.18828, 0.21096),
    float3(0.17501, 0.18038, 0.17568),
    float3(0.05231, -0.27283, 0.16868),
    float3(-0.02484, 0.18638, 0.28824),
    float3(-0.18027, 0.31326, 0.04374),
    float3(0.25355, 0.07714, 0.27893),
    float3(-0.28462, -0.07571, 0.27982),
    float3(0.35199, -0.19652, 0.14529),
    float3(0.00195, 0.44955, 0.04251),
    float3(-0.07583, 0.10363, 0.45772),
    float3(-0.44364, 0.09985, 0.20788),
    float3(-0.24122, -0.41087, 0.22144),
    float3(-0.22724, 0.47499, 0.16421),
    float3(0.47768, -0.32251, 0.04986),
    float3(-0.06309, -0.02472, 0.60245),
    float3(-0.22643, 0.46547, 0.36742),
    float3(-0.61990, -0.20553, 0.12023),
    float3(-0.40585, -0.41986, 0.37528),
    float3(0.04753, -0.44395, 0.57121),
    float3(0.65550, 0.37233, 0.06476),
    float3(-0.39985, -0.13217, 0.66729),
    float3(-0.18756, 0.10653, 0.79347),
    float3(0.73777, -0.05083, 0.43160),
    float3(0.53326, -0.39598, 0.59393),
    float3(0.06432, -0.18035, 0.90656),
    float3(-0.64534, -0.36255, 0.61583)
};
float SsaoChannelPass(float2 uv, float3 viewPos, float3 viewNrm, float2 noiseScale) {
    float3 rv = gNoise.Sample(gPointWrap, uv * noiseScale).xyz * 2.0 - 1.0;
    float3 t = normalize(rv - viewNrm * dot(rv, viewNrm));
    float3x3 tbn = float3x3(t, cross(viewNrm, t), viewNrm);
    float occ = 0.0;
    [unroll]
    for (int i = 0; i < 48; ++i) {
        float3 sp = viewPos + mul(kSsaoKernelChannelPass[i], tbn) * 1.0;
        float4 pp = mul(gProj, float4(sp, 1.0));
        float2 suv = pp.xy / pp.w * float2(0.5, -0.5) + 0.5;
        float d = gLinearDepth.SampleLevel(gPointClamp, suv, 0);
        occ += (d <= sp.z - 0.025 ? 1.0 : 0.0) * smoothstep(0.0, 1.0, 1.0 / abs(viewPos.z - d));
    }
    return 1.0 - occ / 48.0;
}

float3 AcesBatchPassLocal(float3 x) { return saturate((x * (2.409 * x + 0.028)) / (x * (2.478 * x + 0.580) + 0.150)); }
float3 HableBatchPassLocal(float3 x) {
    const float A = 0.134, B = 0.468, C = 0.110, D = 0.193, E = 0.012, F = 0.298;
    return ((x * (A * x + C * B) + D * E) / (x * (A * x + B) + D * F)) - E / F;
}
float3 TonemapBatchPassLocal(float3 hdr, float exposure, Texture3D lut, SamplerState s) {
    float3 c = hdr * exposure;
    c = lerp(AcesBatchPassLocal(c), HableBatchPassLocal(c) / HableBatchPassLocal(float3(11.15, 11.23, 11.18)), 0.35);
    c = pow(c, 1.0 / 2.2);
    return lut.Sample(s, c * (31.0 / 32.0) + 0.5 / 32.0).rgb;
}

float3 AcesTicketPassMt(float3 x) { return saturate((x * (2.351 * x + 0.020)) / (x * (2.459 * x + 0.643) + 0.132)); }
float3 HableTicketPassMt(float3 x) {
    const float A = 0.153, B = 0.478, C = 0.087, D = 0.195, E = 0.025, F = 0.319;
    return ((x * (A * x + C * B) + D * E) / (x * (A * x + B) + D * F)) - E / F;
}
float3 TonemapTicketPassMt(float3 hdr, float exposure, Texture3D lut, SamplerState s) {
    float3 c = hdr * exposure;
    c = lerp(AcesTicketPassMt(c), HableTicketPassMt(c) / HableTicketPassMt(float3(10.84, 10.57, 10.42)), 0.33);
    c = pow(c, 1.0 / 2.2);
    return lut.Sample(s, c * (31.0 / 32.0) + 0.5 / 32.0).rgb;
}

static const float2 kPoisson554E[96] = {
    float2(-0.02064, 0.57022), float2(-0.32683, 0.41560), float2(-0.09364, -0.05679),
    float2(-0.15045, 0.96107), float2(-0.60177, -0.79372), float2(-0.12440, 0.79053),
    float2(0.71001, 0.53786), float2(0.16999, 0.80252), float2(0.96316, 0.17378),
    float2(-0.70907, -0.63792), float2(0.51112, 0.61935), float2(-0.63748, -0.69182),
    float2(0.61212, -0.55482), float2(0.15213, 0.20530), float2(0.59347, 0.65773),
    float2(-0.43726, -0.34974), float2(0.84047, 0.03325), float2(0.48049, 0.62260),
    float2(0.37200, -0.75555), float2(-0.18722, 0.49415), float2(0.04202, -0.17291),
    float2(-0.26902, 0.14510), float2(0.04930, -0.39331), float2(0.05013, 0.76898),
    float2(-0.35409, -0.92713), float2(0.03363, -0.41712), float2(0.03110, 0.88988),
    float2(0.93595, -0.31492), float2(0.89583, 0.42675), float2(-0.48286, -0.45854),
    float2(0.00373, 0.10850), float2(-0.61843, 0.67194), float2(0.28105, 0.85498),
    float2(-0.49526, -0.63016), float2(-0.67215, 0.67544), float2(0.04311, -0.56818),
    float2(-0.12092, -0.28951), float2(-0.24289, 0.68497), float2(-0.34468, -0.61204),
    float2(0.35222, 0.53177), float2(0.43211, -0.26158), float2(-0.84499, -0.20148),
    float2(-0.43723, 0.78394), float2(0.48254, 0.84721), float2(0.66383, -0.27244),
    float2(-0.48835, 0.40283), float2(-0.21766, 0.81432), float2(-0.27048, 0.03631),
    float2(-0.72531, 0.24202), float2(-0.38107, 0.63230), float2(0.01308, 0.15252),
    float2(0.17056, -0.35465), float2(-0.68547, -0.52998), float2(0.79434, 0.16395),
    float2(0.41592, 0.34924), float2(0.35794, 0.31294), float2(0.16225, -0.11857),
    float2(-0.14068, 0.89338), float2(-0.03301, 0.07898), float2(-0.67562, -0.69625),
    float2(-0.35133, -0.11653), float2(-0.13871, -0.44424), float2(-0.74659, 0.51835),
    float2(-0.69781, 0.62439), float2(-0.21520, -0.06027), float2(-0.89447, -0.09878),
    float2(0.22178, 0.22042), float2(-0.23434, -0.81486), float2(0.19723, 0.71048),
    float2(0.11551, -0.26641), float2(0.71863, 0.17782), float2(0.27470, -0.24796),
    float2(0.62383, 0.44716), float2(-0.57612, 0.60618), float2(-0.88864, 0.35482),
    float2(-0.02520, 0.40883), float2(0.44458, 0.09223), float2(0.06021, 0.25533),
    float2(-0.50681, 0.63534), float2(-0.37655, 0.81752), float2(-0.36608, 0.71193),
    float2(-0.03032, -0.74361), float2(-0.63752, -0.28918), float2(-0.55657, -0.02202),
    float2(-0.08510, -0.08932), float2(0.71112, -0.69020), float2(0.87524, -0.33453),
    float2(0.40630, 0.16733), float2(-0.79207, -0.44980), float2(0.22207, -0.96754),
    float2(0.71961, 0.14647), float2(-0.11689, 0.24089), float2(0.82123, 0.21162),
    float2(-0.02869, -0.10281), float2(-0.65162, -0.15389), float2(0.04562, -0.88679)
};

static const float2 kPoisson7361[64] = {
    float2(-0.06741, 0.27866), float2(0.57094, 0.41739), float2(-0.27911, -0.22123),
    float2(-0.26890, -0.72860), float2(-0.63091, -0.06406), float2(-0.15371, -0.44989),
    float2(-0.02053, -0.81821), float2(-0.33480, 0.76892), float2(0.32055, -0.29100),
    float2(0.54843, 0.30610), float2(0.01752, 0.73311), float2(-0.15034, -0.92667),
    float2(-0.44329, 0.23826), float2(0.68594, -0.08673), float2(-0.76138, 0.36039),
    float2(-0.44128, -0.11788), float2(0.64704, 0.25634), float2(-0.60190, 0.40263),
    float2(0.07447, -0.64696), float2(0.95840, 0.10298), float2(-0.88986, -0.32450),
    float2(0.57314, 0.78249), float2(-0.20340, -0.38661), float2(0.01212, -0.61309),
    float2(0.65551, -0.18408), float2(-0.10025, 0.68678), float2(0.93478, 0.04819),
    float2(0.10069, 0.60911), float2(0.66278, 0.47398), float2(-0.67130, 0.44214),
    float2(0.41867, -0.06817), float2(0.86098, 0.41932), float2(0.17741, 0.30499),
    float2(0.27347, 0.70291), float2(-0.82069, -0.09102), float2(0.53455, -0.45373),
    float2(0.95560, 0.03091), float2(-0.11372, -0.96161), float2(-0.25928, -0.19260),
    float2(-0.98388, -0.01058), float2(-0.14467, -0.39164), float2(0.69761, 0.30382),
    float2(-0.92898, 0.25402), float2(0.03810, 0.82362), float2(-0.42570, -0.58779),
    float2(0.60652, 0.24158), float2(-0.33894, -0.86317), float2(0.36035, 0.37575),
    float2(0.06884, 0.06844), float2(-0.18247, -0.01769), float2(-0.53931, 0.46073),
    float2(0.92659, -0.12493), float2(0.13130, 0.36579), float2(-0.48347, 0.59614),
    float2(-0.02246, 0.29232), float2(-0.59608, -0.11557), float2(0.65583, -0.32296),
    float2(0.46583, -0.87279), float2(0.24200, 0.47042), float2(0.56571, 0.38479),
    float2(0.18067, -0.01147), float2(0.14348, 0.08114), float2(0.32679, -0.33691),
    float2(0.04414, -0.82090)
};

struct SocketPassExOut {
    float4 Albedo   : SV_Target0;
    float4 Normal   : SV_Target1;
    float4 Material : SV_Target2;
    float2 Velocity : SV_Target3;
};
float2 OctWrapSocketPassEx(float2 v) { return (1.0 - abs(v.yx)) * float2(v.x >= 0 ? 1 : -1, v.y >= 0 ? 1 : -1); }
float2 OctEncodeSocketPassEx(float3 n) {
    n /= (abs(n.x) + abs(n.y) + abs(n.z));
    n.xy = n.z >= 0 ? n.xy : OctWrapSocketPassEx(n.xy);
    return n.xy * 0.5 + 0.5;
}
SocketPassExOut MainSocketPassEx(float4 pos : SV_Position, float3 nrm : NORMAL, float2 uv : TEXCOORD0, float4 curClip : TEXCOORD1, float4 prevClip : TEXCOORD2) {
    SocketPassExOut o;
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(2.0, 2.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 1.0, albedo.a);
    o.Normal = float4(OctEncodeSocketPassEx(n), saturate(gRoughnessScale * 1.0), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.25, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
    return o;
}

