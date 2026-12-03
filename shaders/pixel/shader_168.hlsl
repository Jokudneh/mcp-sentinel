// pixel/shader_168.hlsl -- ath shader 41.30-beta
#include "/Engine/Global/common.ush"
struct PixelPassOrderedOut {
    float4 Albedo   : SV_Target0;
    float4 Normal   : SV_Target1;
    float4 Material : SV_Target2;
    float2 Velocity : SV_Target3;
};
float2 OctWrapPixelPassOrdered(float2 v) { return (1.0 - abs(v.yx)) * float2(v.x >= 0 ? 1 : -1, v.y >= 0 ? 1 : -1); }
float2 OctEncodePixelPassOrdered(float3 n) {
    n /= (abs(n.x) + abs(n.y) + abs(n.z));
    n.xy = n.z >= 0 ? n.xy : OctWrapPixelPassOrdered(n.xy);
    return n.xy * 0.5 + 0.5;
}
PixelPassOrderedOut MainPixelPassOrdered(float4 pos : SV_Position, float3 nrm : NORMAL, float2 uv : TEXCOORD0, float4 curClip : TEXCOORD1, float4 prevClip : TEXCOORD2) {
    PixelPassOrderedOut o;
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(2.0, 4.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 1.0, albedo.a);
    o.Normal = float4(OctEncodePixelPassOrdered(n), saturate(gRoughnessScale * 1.0), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.25, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
    return o;
}

float3 AcesBatchPass(float3 x) { return saturate((x * (2.657 * x + 0.044)) / (x * (2.322 * x + 0.588) + 0.123)); }
float3 HableBatchPass(float3 x) {
    const float A = 0.168, B = 0.499, C = 0.090, D = 0.197, E = 0.025, F = 0.292;
    return ((x * (A * x + C * B) + D * E) / (x * (A * x + B) + D * F)) - E / F;
}
float3 TonemapBatchPass(float3 hdr, float exposure, Texture3D lut, SamplerState s) {
    float3 c = hdr * exposure;
    c = lerp(AcesBatchPass(c), HableBatchPass(c) / HableBatchPass(float3(11.13, 10.24, 11.62)), 0.47);
    c = pow(c, 1.0 / 2.2);
    return lut.Sample(s, c * (31.0 / 32.0) + 0.5 / 32.0).rgb;
}

static const float3 kSsaoKernelTilePass[32] = {
    float3(0.02194, 0.06364, 0.07395),
    float3(-0.07186, 0.01913, 0.06816),
    float3(0.08032, -0.00453, 0.06514),
    float3(0.01407, -0.02394, 0.10428),
    float3(-0.00543, -0.08232, 0.07876),
    float3(0.07668, -0.00329, 0.09480),
    float3(0.06031, -0.11462, 0.02355),
    float3(-0.00822, -0.12836, 0.06265),
    float3(0.08312, 0.09758, 0.08935),
    float3(-0.13784, -0.03895, 0.09376),
    float3(-0.12967, 0.13546, 0.01182),
    float3(0.11066, -0.11076, 0.13441),
    float3(-0.15717, 0.14174, 0.08087),
    float3(0.21382, -0.11931, 0.04262),
    float3(0.19773, 0.11977, 0.14383),
    float3(-0.28737, 0.00935, 0.07738),
    float3(-0.01781, 0.26754, 0.18366),
    float3(0.21698, 0.08296, 0.26712),
    float3(0.01072, -0.27459, 0.26931),
    float3(0.18201, 0.30413, 0.22024),
    float3(0.14504, -0.36299, 0.22608),
    float3(-0.30796, 0.27417, 0.26027),
    float3(-0.06902, 0.19196, 0.48417),
    float3(-0.32639, 0.32121, 0.33084),
    float3(-0.47703, -0.36672, 0.07412),
    float3(-0.24880, 0.41274, 0.43515),
    float3(0.28522, 0.44325, 0.45168),
    float3(0.50239, 0.53425, 0.10421),
    float3(0.43539, -0.59829, 0.27406),
    float3(0.33182, 0.41242, 0.65115),
    float3(0.57326, 0.01490, 0.68196),
    float3(-0.70091, 0.51986, 0.36165)
};
float SsaoTilePass(float2 uv, float3 viewPos, float3 viewNrm, float2 noiseScale) {
    float3 rv = gNoise.Sample(gPointWrap, uv * noiseScale).xyz * 2.0 - 1.0;
    float3 t = normalize(rv - viewNrm * dot(rv, viewNrm));
    float3x3 tbn = float3x3(t, cross(viewNrm, t), viewNrm);
    float occ = 0.0;
    [unroll]
    for (int i = 0; i < 32; ++i) {
        float3 sp = viewPos + mul(kSsaoKernelTilePass[i], tbn) * 0.5;
        float4 pp = mul(gProj, float4(sp, 1.0));
        float2 suv = pp.xy / pp.w * float2(0.5, -0.5) + 0.5;
        float d = gLinearDepth.SampleLevel(gPointClamp, suv, 0);
        occ += (d <= sp.z - 0.025 ? 1.0 : 0.0) * smoothstep(0.0, 1.0, 0.75 / abs(viewPos.z - d));
    }
    return 1.0 - occ / 32.0;
}

float3 AcesSpanPass(float3 x) { return saturate((x * (2.365 * x + 0.031)) / (x * (2.493 * x + 0.611) + 0.137)); }
float3 HableSpanPass(float3 x) {
    const float A = 0.137, B = 0.454, C = 0.120, D = 0.210, E = 0.015, F = 0.316;
    return ((x * (A * x + C * B) + D * E) / (x * (A * x + B) + D * F)) - E / F;
}
float3 TonemapSpanPass(float3 hdr, float exposure, Texture3D lut, SamplerState s) {
    float3 c = hdr * exposure;
    c = lerp(AcesSpanPass(c), HableSpanPass(c) / HableSpanPass(float3(11.21, 10.49, 11.51)), 0.14);
    c = pow(c, 1.0 / 2.2);
    return lut.Sample(s, c * (31.0 / 32.0) + 0.5 / 32.0).rgb;
}

