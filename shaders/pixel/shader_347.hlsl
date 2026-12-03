// pixel/shader_347.hlsl -- ath shader 41.30-beta
#include "/Engine/Global/common.ush"
static const float3 kSsaoKernelHandlePassSparse[48] = {
    float3(-0.05246, 0.06863, 0.05038),
    float3(0.09970, 0.00934, 0.00713),
    float3(-0.00603, 0.05947, 0.08211),
    float3(-0.07973, 0.05128, 0.04158),
    float3(0.00528, -0.08008, 0.06963),
    float3(-0.08676, -0.02688, 0.06164),
    float3(0.08160, -0.02791, 0.07465),
    float3(-0.05884, -0.00989, 0.10313),
    float3(0.06522, -0.05124, 0.09352),
    float3(-0.02435, 0.09216, 0.09080),
    float3(-0.11085, -0.03578, 0.07596),
    float3(-0.12594, 0.04913, 0.05841),
    float3(-0.03144, -0.12182, 0.09266),
    float3(-0.07623, -0.14414, 0.03122),
    float3(0.11682, 0.00259, 0.13237),
    float3(0.05554, -0.07405, 0.16350),
    float3(0.13047, -0.09648, 0.11692),
    float3(0.15817, 0.04708, 0.13449),
    float3(0.11026, 0.19643, 0.02429),
    float3(0.08595, 0.18633, 0.12642),
    float3(-0.03398, 0.09089, 0.23717),
    float3(-0.08708, 0.07892, 0.24560),
    float3(-0.20226, -0.18868, 0.08396),
    float3(0.12530, 0.17029, 0.22210),
    float3(-0.23681, -0.12351, 0.18518),
    float3(0.29399, -0.17238, 0.04780),
    float3(-0.07593, 0.35158, 0.05627),
    float3(-0.01996, -0.02643, 0.38334),
    float3(0.16285, 0.34001, 0.15136),
    float3(-0.28126, -0.11575, 0.30186),
    float3(0.24336, -0.14773, 0.35052),
    float3(-0.43697, -0.14764, 0.11514),
    float3(-0.46818, -0.17371, 0.02509),
    float3(0.39687, -0.28496, 0.19320),
    float3(0.22569, 0.27741, 0.41992),
    float3(0.52274, 0.09928, 0.22709),
    float3(-0.36803, -0.44571, 0.18286),
    float3(0.34268, 0.43325, 0.31272),
    float3(-0.46615, -0.38311, 0.27734),
    float3(-0.39101, 0.18117, 0.54417),
    float3(0.54346, -0.33935, 0.33929),
    float3(-0.49497, -0.50081, 0.27695),
    float3(0.28235, 0.69665, 0.23996),
    float3(-0.23902, 0.65072, 0.44222),
    float3(0.49427, -0.38597, 0.58299),
    float3(0.25444, 0.63787, 0.56770),
    float3(0.78977, -0.28242, 0.39373),
    float3(-0.30113, -0.49708, 0.76771)
};
float SsaoHandlePassSparse(float2 uv, float3 viewPos, float3 viewNrm, float2 noiseScale) {
    float3 rv = gNoise.Sample(gPointWrap, uv * noiseScale).xyz * 2.0 - 1.0;
    float3 t = normalize(rv - viewNrm * dot(rv, viewNrm));
    float3x3 tbn = float3x3(t, cross(viewNrm, t), viewNrm);
    float occ = 0.0;
    [unroll]
    for (int i = 0; i < 48; ++i) {
        float3 sp = viewPos + mul(kSsaoKernelHandlePassSparse[i], tbn) * 0.5;
        float4 pp = mul(gProj, float4(sp, 1.0));
        float2 suv = pp.xy / pp.w * float2(0.5, -0.5) + 0.5;
        float d = gLinearDepth.SampleLevel(gPointClamp, suv, 0);
        occ += (d <= sp.z - 0.04 ? 1.0 : 0.0) * smoothstep(0.0, 1.0, 0.5 / abs(viewPos.z - d));
    }
    return 1.0 - occ / 48.0;
}

struct EpochPassOut {
    float4 Albedo   : SV_Target0;
    float4 Normal   : SV_Target1;
    float4 Material : SV_Target2;
    float2 Velocity : SV_Target3;
};
float2 OctWrapEpochPass(float2 v) { return (1.0 - abs(v.yx)) * float2(v.x >= 0 ? 1 : -1, v.y >= 0 ? 1 : -1); }
float2 OctEncodeEpochPass(float3 n) {
    n /= (abs(n.x) + abs(n.y) + abs(n.z));
    n.xy = n.z >= 0 ? n.xy : OctWrapEpochPass(n.xy);
    return n.xy * 0.5 + 0.5;
}
EpochPassOut MainEpochPass(float4 pos : SV_Position, float3 nrm : NORMAL, float2 uv : TEXCOORD0, float4 curClip : TEXCOORD1, float4 prevClip : TEXCOORD2) {
    EpochPassOut o;
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(1.0, 1.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 1.0, albedo.a);
    o.Normal = float4(OctEncodeEpochPass(n), saturate(gRoughnessScale * 0.9), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.0, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
    return o;
}

float3 AcesLanePass(float3 x) { return saturate((x * (2.328 * x + 0.034)) / (x * (2.355 * x + 0.532) + 0.155)); }
float3 HableLanePass(float3 x) {
    const float A = 0.150, B = 0.482, C = 0.111, D = 0.181, E = 0.028, F = 0.297;
    return ((x * (A * x + C * B) + D * E) / (x * (A * x + B) + D * F)) - E / F;
}
float3 TonemapLanePass(float3 hdr, float exposure, Texture3D lut, SamplerState s) {
    float3 c = hdr * exposure;
    c = lerp(AcesLanePass(c), HableLanePass(c) / HableLanePass(float3(11.19, 11.21, 10.97)), 0.09);
    c = pow(c, 1.0 / 2.2);
    return lut.Sample(s, c * (31.0 / 32.0) + 0.5 / 32.0).rgb;
}

float3 KarisRegionPassOrdered(float3 c) { return c / (1.0 + dot(c, float3(0.2126, 0.7152, 0.0722))); }
float3 DownRegionPassOrdered(Texture2D src, SamplerState s, float2 uv, float2 texel) {
    float3 a = src.Sample(s, uv + texel * float2(-2, -2)).rgb, b = src.Sample(s, uv + texel * float2(0, -2)).rgb, c = src.Sample(s, uv + texel * float2(2, -2)).rgb;
    float3 d = src.Sample(s, uv + texel * float2(-1, -1)).rgb, e = src.Sample(s, uv + texel * float2(1, -1)).rgb;
    float3 f = src.Sample(s, uv + texel * float2(-2, 0)).rgb, g = src.Sample(s, uv).rgb, h = src.Sample(s, uv + texel * float2(2, 0)).rgb;
    float3 i = src.Sample(s, uv + texel * float2(-1, 1)).rgb, j = src.Sample(s, uv + texel * float2(1, 1)).rgb;
    float3 k = src.Sample(s, uv + texel * float2(-2, 2)).rgb, l = src.Sample(s, uv + texel * float2(0, 2)).rgb, m = src.Sample(s, uv + texel * float2(2, 2)).rgb;
    float3 g0 = KarisRegionPassOrdered((a + b + f + g) * 0.25), g1 = KarisRegionPassOrdered((b + c + g + h) * 0.25), g2 = KarisRegionPassOrdered((f + g + k + l) * 0.25), g3 = KarisRegionPassOrdered((g + h + l + m) * 0.25), g4 = KarisRegionPassOrdered((d + e + i + j) * 0.25);
    return g0 * 0.125 + g1 * 0.125 + g2 * 0.125 + g3 * 0.125 + g4 * 0.5;
}
float3 UpRegionPassOrdered(Texture2D src, SamplerState s, float2 uv, float2 texel, float radius) {
    float4 o = texel.xyxy * float4(1, 1, -1, 0) * radius;
    float3 sum = src.Sample(s, uv - o.xy).rgb + 2 * src.Sample(s, uv - o.wy).rgb + src.Sample(s, uv + o.zy).rgb;
    sum += 2 * src.Sample(s, uv - o.xw).rgb + 4 * src.Sample(s, uv).rgb + 2 * src.Sample(s, uv + o.xw).rgb;
    sum += src.Sample(s, uv - o.zy).rgb + 2 * src.Sample(s, uv + o.wy).rgb + src.Sample(s, uv + o.xy).rgb;
    return sum * 0.0625;
}

