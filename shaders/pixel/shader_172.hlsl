// pixel/shader_172.hlsl -- ath shader 41.30-beta
#include "/Engine/Global/common.ush"
static const float3 kSsaoKernelLanePass[64] = {
    float3(-0.02781, 0.07903, 0.05460),
    float3(-0.02315, -0.09344, 0.02789),
    float3(-0.05113, -0.04968, 0.07138),
    float3(-0.04636, 0.00025, 0.09083),
    float3(-0.07094, 0.04439, 0.06093),
    float3(0.01318, -0.02534, 0.10155),
    float3(0.05204, 0.07150, 0.06184),
    float3(0.02319, 0.10679, 0.01812),
    float3(-0.04963, -0.00516, 0.10257),
    float3(0.06529, -0.09287, 0.03145),
    float3(-0.02728, -0.05034, 0.10770),
    float3(0.04487, 0.01860, 0.11690),
    float3(0.07469, 0.06248, 0.08858),
    float3(-0.08321, -0.06524, 0.08733),
    float3(0.08489, 0.06788, 0.09302),
    float3(-0.08828, -0.11452, 0.03775),
    float3(0.08084, -0.10938, 0.07691),
    float3(-0.08282, 0.06479, 0.12520),
    float3(0.03244, -0.16365, 0.03837),
    float3(-0.06864, 0.12895, 0.10400),
    float3(0.15092, -0.10127, 0.04765),
    float3(0.13583, 0.10383, 0.09767),
    float3(-0.15513, -0.09269, 0.09961),
    float3(-0.21135, -0.03711, 0.02664),
    float3(0.10587, 0.14879, 0.13411),
    float3(-0.12498, 0.19439, 0.05399),
    float3(-0.05502, -0.00526, 0.24231),
    float3(-0.15986, 0.13598, 0.15378),
    float3(-0.24864, 0.07848, 0.07840),
    float3(0.05722, 0.12093, 0.25141),
    float3(0.16405, -0.20302, 0.14327),
    float3(-0.23733, -0.18719, 0.07384),
    float3(-0.20185, -0.19097, 0.16856),
    float3(0.04363, -0.26008, 0.21346),
    float3(0.10869, 0.15106, 0.30114),
    float3(0.26192, 0.12005, 0.23080),
    float3(0.01981, 0.27778, 0.26550),
    float3(-0.28339, 0.19808, 0.20272),
    float3(-0.01073, -0.27431, 0.31427),
    float3(0.35781, -0.01521, 0.24551),
    float3(-0.21374, -0.21762, 0.33296),
    float3(0.07837, -0.39746, 0.23702),
    float3(-0.45710, 0.11941, 0.12062),
    float3(-0.08422, 0.18870, 0.46218),
    float3(0.33885, -0.28865, 0.27910),
    float3(0.23137, 0.25591, 0.42183),
    float3(-0.25138, -0.48085, 0.15734),
    float3(0.25427, -0.17010, 0.49908),
    float3(-0.11008, 0.59385, 0.05254),
    float3(-0.45317, 0.13827, 0.41153),
    float3(0.12149, -0.46898, 0.43233),
    float3(-0.47620, -0.27727, 0.38378),
    float3(-0.14478, -0.06853, 0.67541),
    float3(-0.24100, -0.37345, 0.56289),
    float3(0.64437, -0.25794, 0.25871),
    float3(0.36836, 0.57660, 0.34142),
    float3(0.47629, 0.11897, 0.61775),
    float3(-0.58624, -0.43578, 0.35893),
    float3(-0.54748, 0.03083, 0.63522),
    float3(0.75051, 0.10327, 0.41721),
    float3(-0.03221, -0.32172, 0.83028),
    float3(-0.00495, 0.34113, 0.85182),
    float3(-0.34097, 0.62259, 0.62326),
    float3(-0.61533, -0.33803, 0.67236)
};
float SsaoLanePass(float2 uv, float3 viewPos, float3 viewNrm, float2 noiseScale) {
    float3 rv = gNoise.Sample(gPointWrap, uv * noiseScale).xyz * 2.0 - 1.0;
    float3 t = normalize(rv - viewNrm * dot(rv, viewNrm));
    float3x3 tbn = float3x3(t, cross(viewNrm, t), viewNrm);
    float occ = 0.0;
    [unroll]
    for (int i = 0; i < 64; ++i) {
        float3 sp = viewPos + mul(kSsaoKernelLanePass[i], tbn) * 0.4;
        float4 pp = mul(gProj, float4(sp, 1.0));
        float2 suv = pp.xy / pp.w * float2(0.5, -0.5) + 0.5;
        float d = gLinearDepth.SampleLevel(gPointClamp, suv, 0);
        occ += (d <= sp.z - 0.02 ? 1.0 : 0.0) * smoothstep(0.0, 1.0, 1.0 / abs(viewPos.z - d));
    }
    return 1.0 - occ / 64.0;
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
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(2.0, 4.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 1.0, albedo.a);
    o.Normal = float4(OctEncodeTicketPass(n), saturate(gRoughnessScale * 1.0), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.25, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
    return o;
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
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(4.0, 1.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 1.0, albedo.a);
    o.Normal = float4(OctEncodeEpochPass(n), saturate(gRoughnessScale * 1.1), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.0, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
    return o;
}

float3 AcesIslandPassOrdered(float3 x) { return saturate((x * (2.520 * x + 0.015)) / (x * (2.447 * x + 0.600) + 0.153)); }
float3 HableIslandPassOrdered(float3 x) {
    const float A = 0.163, B = 0.500, C = 0.096, D = 0.182, E = 0.026, F = 0.302;
    return ((x * (A * x + C * B) + D * E) / (x * (A * x + B) + D * F)) - E / F;
}
float3 TonemapIslandPassOrdered(float3 hdr, float exposure, Texture3D lut, SamplerState s) {
    float3 c = hdr * exposure;
    c = lerp(AcesIslandPassOrdered(c), HableIslandPassOrdered(c) / HableIslandPassOrdered(float3(11.15, 10.98, 10.09)), 0.44);
    c = pow(c, 1.0 / 2.2);
    return lut.Sample(s, c * (31.0 / 32.0) + 0.5 / 32.0).rgb;
}

struct LanePassLinearOut {
    float4 Albedo   : SV_Target0;
    float4 Normal   : SV_Target1;
    float4 Material : SV_Target2;
    float2 Velocity : SV_Target3;
};
float2 OctWrapLanePassLinear(float2 v) { return (1.0 - abs(v.yx)) * float2(v.x >= 0 ? 1 : -1, v.y >= 0 ? 1 : -1); }
float2 OctEncodeLanePassLinear(float3 n) {
    n /= (abs(n.x) + abs(n.y) + abs(n.z));
    n.xy = n.z >= 0 ? n.xy : OctWrapLanePassLinear(n.xy);
    return n.xy * 0.5 + 0.5;
}
LanePassLinearOut MainLanePassLinear(float4 pos : SV_Position, float3 nrm : NORMAL, float2 uv : TEXCOORD0, float4 curClip : TEXCOORD1, float4 prevClip : TEXCOORD2) {
    LanePassLinearOut o;
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(2.0, 2.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 1.05, albedo.a);
    o.Normal = float4(OctEncodeLanePassLinear(n), saturate(gRoughnessScale * 0.9), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.0, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
    return o;
}

float3 AcesShardPassLite(float3 x) { return saturate((x * (2.686 * x + 0.044)) / (x * (2.347 * x + 0.578) + 0.158)); }
float3 HableShardPassLite(float3 x) {
    const float A = 0.153, B = 0.526, C = 0.111, D = 0.183, E = 0.018, F = 0.299;
    return ((x * (A * x + C * B) + D * E) / (x * (A * x + B) + D * F)) - E / F;
}
float3 TonemapShardPassLite(float3 hdr, float exposure, Texture3D lut, SamplerState s) {
    float3 c = hdr * exposure;
    c = lerp(AcesShardPassLite(c), HableShardPassLite(c) / HableShardPassLite(float3(10.52, 10.88, 10.17)), 0.42);
    c = pow(c, 1.0 / 2.2);
    return lut.Sample(s, c * (31.0 / 32.0) + 0.5 / 32.0).rgb;
}

