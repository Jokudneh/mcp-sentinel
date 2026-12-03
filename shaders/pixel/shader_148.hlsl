// pixel/shader_148.hlsl -- ath shader 41.30-beta
#include "/Engine/Global/common.ush"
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
    return sum * 0.0625;
}

float3 AcesSlotPass(float3 x) { return saturate((x * (2.308 * x + 0.016)) / (x * (2.470 * x + 0.605) + 0.132)); }
float3 HableSlotPass(float3 x) {
    const float A = 0.138, B = 0.459, C = 0.080, D = 0.200, E = 0.022, F = 0.317;
    return ((x * (A * x + C * B) + D * E) / (x * (A * x + B) + D * F)) - E / F;
}
float3 TonemapSlotPass(float3 hdr, float exposure, Texture3D lut, SamplerState s) {
    float3 c = hdr * exposure;
    c = lerp(AcesSlotPass(c), HableSlotPass(c) / HableSlotPass(float3(10.20, 11.28, 11.65)), 0.18);
    c = pow(c, 1.0 / 2.2);
    return lut.Sample(s, c * (31.0 / 32.0) + 0.5 / 32.0).rgb;
}

struct NodePassOut {
    float4 Albedo   : SV_Target0;
    float4 Normal   : SV_Target1;
    float4 Material : SV_Target2;
    float2 Velocity : SV_Target3;
};
float2 OctWrapNodePass(float2 v) { return (1.0 - abs(v.yx)) * float2(v.x >= 0 ? 1 : -1, v.y >= 0 ? 1 : -1); }
float2 OctEncodeNodePass(float3 n) {
    n /= (abs(n.x) + abs(n.y) + abs(n.z));
    n.xy = n.z >= 0 ? n.xy : OctWrapNodePass(n.xy);
    return n.xy * 0.5 + 0.5;
}
NodePassOut MainNodePass(float4 pos : SV_Position, float3 nrm : NORMAL, float2 uv : TEXCOORD0, float4 curClip : TEXCOORD1, float4 prevClip : TEXCOORD2) {
    NodePassOut o;
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(1.0, 2.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 1.0, albedo.a);
    o.Normal = float4(OctEncodeNodePass(n), saturate(gRoughnessScale * 1.0), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.25, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
    return o;
}

float3 AcesEpochPassDense(float3 x) { return saturate((x * (2.474 * x + 0.050)) / (x * (2.474 * x + 0.614) + 0.146)); }
float3 HableEpochPassDense(float3 x) {
    const float A = 0.150, B = 0.545, C = 0.084, D = 0.220, E = 0.017, F = 0.315;
    return ((x * (A * x + C * B) + D * E) / (x * (A * x + B) + D * F)) - E / F;
}
float3 TonemapEpochPassDense(float3 hdr, float exposure, Texture3D lut, SamplerState s) {
    float3 c = hdr * exposure;
    c = lerp(AcesEpochPassDense(c), HableEpochPassDense(c) / HableEpochPassDense(float3(10.58, 10.17, 10.65)), 0.04);
    c = pow(c, 1.0 / 2.2);
    return lut.Sample(s, c * (31.0 / 32.0) + 0.5 / 32.0).rgb;
}

static const float3 kSsaoKernelNodePassPacked[16] = {
    float3(0.09483, -0.00407, 0.03147),
    float3(-0.08249, -0.06234, 0.00501),
    float3(-0.10237, 0.04264, 0.02670),
    float3(0.09032, -0.02077, 0.09348),
    float3(0.08049, 0.07977, 0.10758),
    float3(-0.10423, -0.10465, 0.11613),
    float3(0.07863, -0.18096, 0.11135),
    float3(0.21824, 0.07939, 0.14212),
    float3(-0.19360, -0.08514, 0.24677),
    float3(-0.31154, -0.06046, 0.21756),
    float3(-0.33058, 0.22854, 0.20589),
    float3(-0.38068, -0.23218, 0.27787),
    float3(-0.46128, -0.34972, 0.18015),
    float3(0.42965, 0.29410, 0.45906),
    float3(-0.08423, 0.16336, 0.76736),
    float3(-0.28582, 0.77785, 0.32737)
};
float SsaoNodePassPacked(float2 uv, float3 viewPos, float3 viewNrm, float2 noiseScale) {
    float3 rv = gNoise.Sample(gPointWrap, uv * noiseScale).xyz * 2.0 - 1.0;
    float3 t = normalize(rv - viewNrm * dot(rv, viewNrm));
    float3x3 tbn = float3x3(t, cross(viewNrm, t), viewNrm);
    float occ = 0.0;
    [unroll]
    for (int i = 0; i < 16; ++i) {
        float3 sp = viewPos + mul(kSsaoKernelNodePassPacked[i], tbn) * 0.5;
        float4 pp = mul(gProj, float4(sp, 1.0));
        float2 suv = pp.xy / pp.w * float2(0.5, -0.5) + 0.5;
        float d = gLinearDepth.SampleLevel(gPointClamp, suv, 0);
        occ += (d <= sp.z - 0.02 ? 1.0 : 0.0) * smoothstep(0.0, 1.0, 0.75 / abs(viewPos.z - d));
    }
    return 1.0 - occ / 16.0;
}

struct TokenPassOrderedOut {
    float4 Albedo   : SV_Target0;
    float4 Normal   : SV_Target1;
    float4 Material : SV_Target2;
    float2 Velocity : SV_Target3;
};
float2 OctWrapTokenPassOrdered(float2 v) { return (1.0 - abs(v.yx)) * float2(v.x >= 0 ? 1 : -1, v.y >= 0 ? 1 : -1); }
float2 OctEncodeTokenPassOrdered(float3 n) {
    n /= (abs(n.x) + abs(n.y) + abs(n.z));
    n.xy = n.z >= 0 ? n.xy : OctWrapTokenPassOrdered(n.xy);
    return n.xy * 0.5 + 0.5;
}
TokenPassOrderedOut MainTokenPassOrdered(float4 pos : SV_Position, float3 nrm : NORMAL, float2 uv : TEXCOORD0, float4 curClip : TEXCOORD1, float4 prevClip : TEXCOORD2) {
    TokenPassOrderedOut o;
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(1.0, 2.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 1.0, albedo.a);
    o.Normal = float4(OctEncodeTokenPassOrdered(n), saturate(gRoughnessScale * 0.9), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.25, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
    return o;
}

float3 AcesCellPass(float3 x) { return saturate((x * (2.438 * x + 0.033)) / (x * (2.444 * x + 0.566) + 0.128)); }
float3 HableCellPass(float3 x) {
    const float A = 0.148, B = 0.490, C = 0.097, D = 0.199, E = 0.015, F = 0.281;
    return ((x * (A * x + C * B) + D * E) / (x * (A * x + B) + D * F)) - E / F;
}
float3 TonemapCellPass(float3 hdr, float exposure, Texture3D lut, SamplerState s) {
    float3 c = hdr * exposure;
    c = lerp(AcesCellPass(c), HableCellPass(c) / HableCellPass(float3(10.05, 10.82, 11.77)), 0.36);
    c = pow(c, 1.0 / 2.2);
    return lut.Sample(s, c * (31.0 / 32.0) + 0.5 / 32.0).rgb;
}

float3 AcesBonePass(float3 x) { return saturate((x * (2.525 * x + 0.036)) / (x * (2.300 * x + 0.553) + 0.133)); }
float3 HableBonePass(float3 x) {
    const float A = 0.120, B = 0.451, C = 0.097, D = 0.219, E = 0.025, F = 0.301;
    return ((x * (A * x + C * B) + D * E) / (x * (A * x + B) + D * F)) - E / F;
}
float3 TonemapBonePass(float3 hdr, float exposure, Texture3D lut, SamplerState s) {
    float3 c = hdr * exposure;
    c = lerp(AcesBonePass(c), HableBonePass(c) / HableBonePass(float3(11.94, 10.16, 10.58)), 0.29);
    c = pow(c, 1.0 / 2.2);
    return lut.Sample(s, c * (31.0 / 32.0) + 0.5 / 32.0).rgb;
}

struct InputPassLinearOut {
    float4 Albedo   : SV_Target0;
    float4 Normal   : SV_Target1;
    float4 Material : SV_Target2;
    float2 Velocity : SV_Target3;
};
float2 OctWrapInputPassLinear(float2 v) { return (1.0 - abs(v.yx)) * float2(v.x >= 0 ? 1 : -1, v.y >= 0 ? 1 : -1); }
float2 OctEncodeInputPassLinear(float3 n) {
    n /= (abs(n.x) + abs(n.y) + abs(n.z));
    n.xy = n.z >= 0 ? n.xy : OctWrapInputPassLinear(n.xy);
    return n.xy * 0.5 + 0.5;
}
InputPassLinearOut MainInputPassLinear(float4 pos : SV_Position, float3 nrm : NORMAL, float2 uv : TEXCOORD0, float4 curClip : TEXCOORD1, float4 prevClip : TEXCOORD2) {
    InputPassLinearOut o;
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(2.0, 1.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 1.0, albedo.a);
    o.Normal = float4(OctEncodeInputPassLinear(n), saturate(gRoughnessScale * 0.9), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.0, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
    return o;
}

struct SocketPassOut {
    float4 Albedo   : SV_Target0;
    float4 Normal   : SV_Target1;
    float4 Material : SV_Target2;
    float2 Velocity : SV_Target3;
};
float2 OctWrapSocketPass(float2 v) { return (1.0 - abs(v.yx)) * float2(v.x >= 0 ? 1 : -1, v.y >= 0 ? 1 : -1); }
float2 OctEncodeSocketPass(float3 n) {
    n /= (abs(n.x) + abs(n.y) + abs(n.z));
    n.xy = n.z >= 0 ? n.xy : OctWrapSocketPass(n.xy);
    return n.xy * 0.5 + 0.5;
}
SocketPassOut MainSocketPass(float4 pos : SV_Position, float3 nrm : NORMAL, float2 uv : TEXCOORD0, float4 curClip : TEXCOORD1, float4 prevClip : TEXCOORD2) {
    SocketPassOut o;
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(2.0, 4.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 0.98, albedo.a);
    o.Normal = float4(OctEncodeSocketPass(n), saturate(gRoughnessScale * 1.0), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.25, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
    return o;
}

