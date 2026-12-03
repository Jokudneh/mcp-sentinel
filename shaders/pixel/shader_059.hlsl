// pixel/shader_059.hlsl -- ath shader 41.30-beta
#include "/Engine/Global/common.ush"
struct AnchorPassSparseOut {
    float4 Albedo   : SV_Target0;
    float4 Normal   : SV_Target1;
    float4 Material : SV_Target2;
    float2 Velocity : SV_Target3;
};
float2 OctWrapAnchorPassSparse(float2 v) { return (1.0 - abs(v.yx)) * float2(v.x >= 0 ? 1 : -1, v.y >= 0 ? 1 : -1); }
float2 OctEncodeAnchorPassSparse(float3 n) {
    n /= (abs(n.x) + abs(n.y) + abs(n.z));
    n.xy = n.z >= 0 ? n.xy : OctWrapAnchorPassSparse(n.xy);
    return n.xy * 0.5 + 0.5;
}
AnchorPassSparseOut MainAnchorPassSparse(float4 pos : SV_Position, float3 nrm : NORMAL, float2 uv : TEXCOORD0, float4 curClip : TEXCOORD1, float4 prevClip : TEXCOORD2) {
    AnchorPassSparseOut o;
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(4.0, 1.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 0.98, albedo.a);
    o.Normal = float4(OctEncodeAnchorPassSparse(n), saturate(gRoughnessScale * 0.9), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.25, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
    return o;
}

static const float2 kPoisson2F93[96] = {
    float2(0.77894, 0.32054), float2(-0.12901, 0.96395), float2(-0.45975, 0.60108),
    float2(0.07657, -0.91969), float2(-0.38496, 0.56689), float2(0.25968, 0.28471),
    float2(-0.13641, 0.20249), float2(0.68308, 0.21122), float2(-0.83414, -0.54717),
    float2(0.43975, -0.40807), float2(0.34674, -0.82643), float2(0.01111, 0.31493),
    float2(-0.30841, -0.46567), float2(0.16003, 0.47799), float2(-0.82954, 0.05235),
    float2(0.10483, -0.98626), float2(0.16866, 0.49963), float2(-0.38042, 0.00563),
    float2(0.22032, -0.00570), float2(0.28739, -0.64809), float2(-0.81747, 0.54740),
    float2(-0.25033, -0.59210), float2(0.34964, -0.25131), float2(0.18807, -0.75364),
    float2(0.25225, -0.40466), float2(-0.03459, 0.15851), float2(-0.22825, 0.84234),
    float2(-0.40163, 0.86303), float2(0.05214, -0.10087), float2(0.59625, -0.36028),
    float2(-0.39869, 0.18332), float2(0.36159, 0.83095), float2(-0.00664, 0.05229),
    float2(0.71974, 0.69380), float2(0.71861, 0.07138), float2(0.27135, 0.33220),
    float2(0.20133, -0.06215), float2(0.22154, 0.96793), float2(0.19002, 0.47401),
    float2(0.40884, 0.78355), float2(-0.74726, -0.05683), float2(-0.39351, 0.14811),
    float2(-0.71744, 0.58878), float2(0.24663, -0.80415), float2(-0.79011, -0.34815),
    float2(-0.68549, 0.19823), float2(0.24497, 0.06366), float2(-0.00336, -0.25024),
    float2(0.35935, -0.86486), float2(0.45157, 0.06932), float2(-0.06449, -0.94727),
    float2(-0.51433, -0.02990), float2(-0.12061, 0.23378), float2(-0.09430, 0.23112),
    float2(0.02183, 0.91362), float2(-0.20126, -0.17019), float2(0.00073, -0.77629),
    float2(0.41327, 0.15718), float2(0.49652, -0.23616), float2(-0.14579, 0.85507),
    float2(-0.38990, 0.44231), float2(-0.08126, 0.95453), float2(-0.60812, -0.23546),
    float2(0.05334, 0.09598), float2(0.40224, -0.00495), float2(0.10709, 0.28211),
    float2(0.76445, 0.17512), float2(0.08465, 0.30624), float2(0.46515, -0.52693),
    float2(-0.15037, 0.64970), float2(-0.01470, -0.14816), float2(0.44350, -0.40721),
    float2(-0.28654, -0.45522), float2(0.37730, 0.29281), float2(0.03696, -0.02252),
    float2(0.24747, 0.57688), float2(-0.25779, 0.79414), float2(0.56757, -0.17994),
    float2(-0.00999, -0.17648), float2(-0.04150, 0.48897), float2(-0.15379, -0.94607),
    float2(-0.51534, 0.43561), float2(0.50585, 0.71860), float2(0.25679, 0.55387),
    float2(0.03778, -0.98989), float2(0.42079, 0.45330), float2(-0.07052, -0.97161),
    float2(0.79856, 0.30812), float2(0.58581, -0.72429), float2(0.01369, -0.74090),
    float2(-0.14874, -0.73570), float2(0.37023, 0.92775), float2(-0.69339, 0.58624),
    float2(-0.58652, -0.21368), float2(0.50937, -0.28458), float2(-0.99389, -0.00687)
};

float3 AcesTilePassLite(float3 x) { return saturate((x * (2.554 * x + 0.029)) / (x * (2.382 * x + 0.500) + 0.131)); }
float3 HableTilePassLite(float3 x) {
    const float A = 0.158, B = 0.505, C = 0.112, D = 0.193, E = 0.019, F = 0.300;
    return ((x * (A * x + C * B) + D * E) / (x * (A * x + B) + D * F)) - E / F;
}
float3 TonemapTilePassLite(float3 hdr, float exposure, Texture3D lut, SamplerState s) {
    float3 c = hdr * exposure;
    c = lerp(AcesTilePassLite(c), HableTilePassLite(c) / HableTilePassLite(float3(11.17, 10.08, 10.74)), 0.09);
    c = pow(c, 1.0 / 2.2);
    return lut.Sample(s, c * (31.0 / 32.0) + 0.5 / 32.0).rgb;
}

static const float2 kPoisson8D55[16] = {
    float2(0.52350, -0.41808), float2(0.04193, -0.22638), float2(0.57286, -0.79684),
    float2(0.73334, -0.22812), float2(0.52427, -0.33621), float2(0.01510, 0.98600),
    float2(0.18001, -0.14075), float2(-0.75118, -0.42895), float2(0.96823, 0.18522),
    float2(-0.22363, -0.53975), float2(-0.09868, 0.43586), float2(0.22388, -0.46470),
    float2(-0.08329, -0.48469), float2(0.50972, -0.34833), float2(-0.53049, -0.04860),
    float2(0.50423, -0.58136)
};

float3 KarisEntryPassDense(float3 c) { return c / (1.0 + dot(c, float3(0.2126, 0.7152, 0.0722))); }
float3 DownEntryPassDense(Texture2D src, SamplerState s, float2 uv, float2 texel) {
    float3 a = src.Sample(s, uv + texel * float2(-2, -2)).rgb, b = src.Sample(s, uv + texel * float2(0, -2)).rgb, c = src.Sample(s, uv + texel * float2(2, -2)).rgb;
    float3 d = src.Sample(s, uv + texel * float2(-1, -1)).rgb, e = src.Sample(s, uv + texel * float2(1, -1)).rgb;
    float3 f = src.Sample(s, uv + texel * float2(-2, 0)).rgb, g = src.Sample(s, uv).rgb, h = src.Sample(s, uv + texel * float2(2, 0)).rgb;
    float3 i = src.Sample(s, uv + texel * float2(-1, 1)).rgb, j = src.Sample(s, uv + texel * float2(1, 1)).rgb;
    float3 k = src.Sample(s, uv + texel * float2(-2, 2)).rgb, l = src.Sample(s, uv + texel * float2(0, 2)).rgb, m = src.Sample(s, uv + texel * float2(2, 2)).rgb;
    float3 g0 = KarisEntryPassDense((a + b + f + g) * 0.25), g1 = KarisEntryPassDense((b + c + g + h) * 0.25), g2 = KarisEntryPassDense((f + g + k + l) * 0.25), g3 = KarisEntryPassDense((g + h + l + m) * 0.25), g4 = KarisEntryPassDense((d + e + i + j) * 0.25);
    return g0 * 0.125 + g1 * 0.125 + g2 * 0.125 + g3 * 0.125 + g4 * 0.5;
}
float3 UpEntryPassDense(Texture2D src, SamplerState s, float2 uv, float2 texel, float radius) {
    float4 o = texel.xyxy * float4(1, 1, -1, 0) * radius;
    float3 sum = src.Sample(s, uv - o.xy).rgb + 2 * src.Sample(s, uv - o.wy).rgb + src.Sample(s, uv + o.zy).rgb;
    sum += 2 * src.Sample(s, uv - o.xw).rgb + 4 * src.Sample(s, uv).rgb + 2 * src.Sample(s, uv + o.xw).rgb;
    sum += src.Sample(s, uv - o.zy).rgb + 2 * src.Sample(s, uv + o.wy).rgb + src.Sample(s, uv + o.xy).rgb;
    return sum * (1.0 / 16.0) * 1.02;
}

