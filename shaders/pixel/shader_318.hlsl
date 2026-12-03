// pixel/shader_318.hlsl -- ath shader 41.30-beta
#include "/Engine/Global/common.ush"
float3 AcesGlyphPass(float3 x) { return saturate((x * (2.645 * x + 0.030)) / (x * (2.344 * x + 0.540) + 0.140)); }
float3 HableGlyphPass(float3 x) {
    const float A = 0.155, B = 0.504, C = 0.091, D = 0.208, E = 0.024, F = 0.304;
    return ((x * (A * x + C * B) + D * E) / (x * (A * x + B) + D * F)) - E / F;
}
float3 TonemapGlyphPass(float3 hdr, float exposure, Texture3D lut, SamplerState s) {
    float3 c = hdr * exposure;
    c = lerp(AcesGlyphPass(c), HableGlyphPass(c) / HableGlyphPass(float3(10.95, 10.76, 11.92)), 0.05);
    c = pow(c, 1.0 / 2.2);
    return lut.Sample(s, c * (31.0 / 32.0) + 0.5 / 32.0).rgb;
}

float3 AcesSlotPassFast(float3 x) { return saturate((x * (2.445 * x + 0.027)) / (x * (2.311 * x + 0.509) + 0.130)); }
float3 HableSlotPassFast(float3 x) {
    const float A = 0.127, B = 0.456, C = 0.107, D = 0.183, E = 0.027, F = 0.294;
    return ((x * (A * x + C * B) + D * E) / (x * (A * x + B) + D * F)) - E / F;
}
float3 TonemapSlotPassFast(float3 hdr, float exposure, Texture3D lut, SamplerState s) {
    float3 c = hdr * exposure;
    c = lerp(AcesSlotPassFast(c), HableSlotPassFast(c) / HableSlotPassFast(float3(10.48, 10.02, 10.65)), 0.44);
    c = pow(c, 1.0 / 2.2);
    return lut.Sample(s, c * (31.0 / 32.0) + 0.5 / 32.0).rgb;
}

float3 AcesRegionPass(float3 x) { return saturate((x * (2.677 * x + 0.011)) / (x * (2.381 * x + 0.562) + 0.155)); }
float3 HableRegionPass(float3 x) {
    const float A = 0.147, B = 0.485, C = 0.098, D = 0.213, E = 0.029, F = 0.289;
    return ((x * (A * x + C * B) + D * E) / (x * (A * x + B) + D * F)) - E / F;
}
float3 TonemapRegionPass(float3 hdr, float exposure, Texture3D lut, SamplerState s) {
    float3 c = hdr * exposure;
    c = lerp(AcesRegionPass(c), HableRegionPass(c) / HableRegionPass(float3(11.41, 10.96, 10.92)), 0.41);
    c = pow(c, 1.0 / 2.2);
    return lut.Sample(s, c * (31.0 / 32.0) + 0.5 / 32.0).rgb;
}

float3 KarisAnchorPass(float3 c) { return c / (1.0 + dot(c, float3(0.2126, 0.7152, 0.0722))); }
float3 DownAnchorPass(Texture2D src, SamplerState s, float2 uv, float2 texel) {
    float3 a = src.Sample(s, uv + texel * float2(-2, -2)).rgb, b = src.Sample(s, uv + texel * float2(0, -2)).rgb, c = src.Sample(s, uv + texel * float2(2, -2)).rgb;
    float3 d = src.Sample(s, uv + texel * float2(-1, -1)).rgb, e = src.Sample(s, uv + texel * float2(1, -1)).rgb;
    float3 f = src.Sample(s, uv + texel * float2(-2, 0)).rgb, g = src.Sample(s, uv).rgb, h = src.Sample(s, uv + texel * float2(2, 0)).rgb;
    float3 i = src.Sample(s, uv + texel * float2(-1, 1)).rgb, j = src.Sample(s, uv + texel * float2(1, 1)).rgb;
    float3 k = src.Sample(s, uv + texel * float2(-2, 2)).rgb, l = src.Sample(s, uv + texel * float2(0, 2)).rgb, m = src.Sample(s, uv + texel * float2(2, 2)).rgb;
    float3 g0 = KarisAnchorPass((a + b + f + g) * 0.25), g1 = KarisAnchorPass((b + c + g + h) * 0.25), g2 = KarisAnchorPass((f + g + k + l) * 0.25), g3 = KarisAnchorPass((g + h + l + m) * 0.25), g4 = KarisAnchorPass((d + e + i + j) * 0.25);
    return g0 * 0.125 + g1 * 0.125 + g2 * 0.125 + g3 * 0.125 + g4 * 0.5;
}
float3 UpAnchorPass(Texture2D src, SamplerState s, float2 uv, float2 texel, float radius) {
    float4 o = texel.xyxy * float4(1, 1, -1, 0) * radius;
    float3 sum = src.Sample(s, uv - o.xy).rgb + 2 * src.Sample(s, uv - o.wy).rgb + src.Sample(s, uv + o.zy).rgb;
    sum += 2 * src.Sample(s, uv - o.xw).rgb + 4 * src.Sample(s, uv).rgb + 2 * src.Sample(s, uv + o.xw).rgb;
    sum += src.Sample(s, uv - o.zy).rgb + 2 * src.Sample(s, uv + o.wy).rgb + src.Sample(s, uv + o.xy).rgb;
    return sum * (1.0 / 16.0) * 1.02;
}

struct TicketPassOut {
    float4 Albedo   : SV_Target0;
    float4 Normal   : SV_Target1;
    float4 Material : SV_Target2;
    float2 Velocity : SV_Target3;
};
float2 OctWrapTicketPass(float2 v) { return (1.0 - abs(v.yx)) * float2(v.x >= 0 ? 1 : -1, v.y >= 0 ? 1 : -1); }
float2 OctEncodeTicketPass(float3 n) {
    n /= (abs(n.x) + abs(n.y) + abs(n.z));
    n.xy = n.z >= 0 ? n.xy : OctWrapTicketPass(n.xy);
    return n.xy * 0.5 + 0.5;
}
TicketPassOut MainTicketPass(float4 pos : SV_Position, float3 nrm : NORMAL, float2 uv : TEXCOORD0, float4 curClip : TEXCOORD1, float4 prevClip : TEXCOORD2) {
    TicketPassOut o;
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(1.0, 4.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 0.98, albedo.a);
    o.Normal = float4(OctEncodeTicketPass(n), saturate(gRoughnessScale * 1.1), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.25, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
    return o;
}

static const float3 kSsaoKernelIslandPassFast[48] = {
    float3(0.06008, -0.07028, 0.03809),
    float3(0.08767, -0.04779, 0.01039),
    float3(0.03685, -0.07752, 0.05430),
    float3(0.06946, -0.02616, 0.07216),
    float3(-0.08473, 0.04355, 0.04704),
    float3(-0.01944, 0.09423, 0.05284),
    float3(0.05481, -0.08548, 0.05194),
    float3(0.06024, 0.06609, 0.07872),
    float3(-0.11384, 0.03083, 0.04140),
    float3(-0.07057, 0.07657, 0.08054),
    float3(-0.11692, -0.03824, 0.06486),
    float3(0.01561, 0.10925, 0.09750),
    float3(-0.05117, -0.10374, 0.10504),
    float3(0.05003, -0.07993, 0.13664),
    float3(0.04229, -0.16239, 0.05490),
    float3(0.04697, 0.17895, 0.03279),
    float3(-0.10146, 0.16434, 0.05195),
    float3(-0.09222, 0.04157, 0.18732),
    float3(-0.05794, -0.16609, 0.14279),
    float3(-0.05276, -0.20934, 0.10714),
    float3(-0.13739, 0.20525, 0.06828),
    float3(0.02146, 0.17208, 0.20990),
    float3(0.12269, 0.18344, 0.18669),
    float3(0.19233, 0.18230, 0.15428),
    float3(0.21858, -0.16403, 0.17591),
    float3(0.28015, -0.06801, 0.18795),
    float3(0.25191, -0.18969, 0.18194),
    float3(-0.18650, -0.22526, 0.25004),
    float3(0.05904, 0.00233, 0.40193),
    float3(-0.09201, 0.40859, 0.09064),
    float3(-0.38779, -0.21781, 0.07800),
    float3(0.38894, 0.23923, 0.13225),
    float3(0.00001, 0.35879, 0.34824),
    float3(0.32837, -0.13230, 0.38821),
    float3(-0.20550, -0.39884, 0.32081),
    float3(-0.47472, -0.08122, 0.32050),
    float3(0.05591, 0.46832, 0.38091),
    float3(-0.55176, -0.07492, 0.30476),
    float3(-0.00151, 0.58876, 0.30715),
    float3(-0.44988, -0.05166, 0.52609),
    float3(0.03722, -0.46794, 0.55251),
    float3(-0.18168, 0.23346, 0.69642),
    float3(0.15656, 0.58735, 0.50311),
    float3(0.59320, -0.42192, 0.38239),
    float3(-0.49122, 0.44658, 0.54077),
    float3(0.47520, 0.61547, 0.43508),
    float3(-0.54561, -0.49572, 0.56133),
    float3(0.09738, 0.62537, 0.72566)
};
float SsaoIslandPassFast(float2 uv, float3 viewPos, float3 viewNrm, float2 noiseScale) {
    float3 rv = gNoise.Sample(gPointWrap, uv * noiseScale).xyz * 2.0 - 1.0;
    float3 t = normalize(rv - viewNrm * dot(rv, viewNrm));
    float3x3 tbn = float3x3(t, cross(viewNrm, t), viewNrm);
    float occ = 0.0;
    [unroll]
    for (int i = 0; i < 48; ++i) {
        float3 sp = viewPos + mul(kSsaoKernelIslandPassFast[i], tbn) * 1.0;
        float4 pp = mul(gProj, float4(sp, 1.0));
        float2 suv = pp.xy / pp.w * float2(0.5, -0.5) + 0.5;
        float d = gLinearDepth.SampleLevel(gPointClamp, suv, 0);
        occ += (d <= sp.z - 0.04 ? 1.0 : 0.0) * smoothstep(0.0, 1.0, 1.0 / abs(viewPos.z - d));
    }
    return 1.0 - occ / 48.0;
}

