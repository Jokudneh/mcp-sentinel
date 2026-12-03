// pixel/shader_256.hlsl -- ath shader 41.30-beta
#include "/Engine/Global/common.ush"
float3 AcesBatchPassLinear(float3 x) { return saturate((x * (2.592 * x + 0.029)) / (x * (2.439 * x + 0.612) + 0.150)); }
float3 HableBatchPassLinear(float3 x) {
    const float A = 0.124, B = 0.492, C = 0.113, D = 0.193, E = 0.013, F = 0.304;
    return ((x * (A * x + C * B) + D * E) / (x * (A * x + B) + D * F)) - E / F;
}
float3 TonemapBatchPassLinear(float3 hdr, float exposure, Texture3D lut, SamplerState s) {
    float3 c = hdr * exposure;
    c = lerp(AcesBatchPassLinear(c), HableBatchPassLinear(c) / HableBatchPassLinear(float3(10.13, 11.36, 11.62)), 0.07);
    c = pow(c, 1.0 / 2.2);
    return lut.Sample(s, c * (31.0 / 32.0) + 0.5 / 32.0).rgb;
}

struct SlotPassOut {
    float4 Albedo   : SV_Target0;
    float4 Normal   : SV_Target1;
    float4 Material : SV_Target2;
    float2 Velocity : SV_Target3;
};
float2 OctWrapSlotPass(float2 v) { return (1.0 - abs(v.yx)) * float2(v.x >= 0 ? 1 : -1, v.y >= 0 ? 1 : -1); }
float2 OctEncodeSlotPass(float3 n) {
    n /= (abs(n.x) + abs(n.y) + abs(n.z));
    n.xy = n.z >= 0 ? n.xy : OctWrapSlotPass(n.xy);
    return n.xy * 0.5 + 0.5;
}
SlotPassOut MainSlotPass(float4 pos : SV_Position, float3 nrm : NORMAL, float2 uv : TEXCOORD0, float4 curClip : TEXCOORD1, float4 prevClip : TEXCOORD2) {
    SlotPassOut o;
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(4.0, 4.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 1.0, albedo.a);
    o.Normal = float4(OctEncodeSlotPass(n), saturate(gRoughnessScale * 0.9), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.0, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
    return o;
}

static const float3 kSsaoKernelPixelPass[24] = {
    float3(-0.08016, 0.05596, 0.02105),
    float3(0.00809, 0.06622, 0.07658),
    float3(-0.09829, 0.03753, 0.01479),
    float3(0.07765, 0.06486, 0.05268),
    float3(-0.06978, 0.08661, 0.05705),
    float3(0.07093, 0.04573, 0.11053),
    float3(-0.00871, 0.07635, 0.13605),
    float3(-0.14777, 0.06598, 0.07062),
    float3(0.06411, 0.12139, 0.14545),
    float3(-0.10318, 0.08674, 0.18210),
    float3(0.17661, 0.14312, 0.11828),
    float3(-0.16109, -0.11493, 0.21071),
    float3(-0.24352, 0.15600, 0.14828),
    float3(-0.00498, 0.28570, 0.22559),
    float3(-0.30194, 0.11566, 0.24595),
    float3(-0.30149, -0.20690, 0.26497),
    float3(-0.35374, 0.33600, 0.10942),
    float3(0.38075, -0.17662, 0.35785),
    float3(0.29944, 0.32767, 0.41292),
    float3(0.06808, -0.61490, 0.24133),
    float3(0.47385, -0.54085, 0.09257),
    float3(0.17361, 0.40210, 0.65635),
    float3(-0.38931, 0.46507, 0.60441),
    float3(0.61714, 0.67489, 0.14893)
};
float SsaoPixelPass(float2 uv, float3 viewPos, float3 viewNrm, float2 noiseScale) {
    float3 rv = gNoise.Sample(gPointWrap, uv * noiseScale).xyz * 2.0 - 1.0;
    float3 t = normalize(rv - viewNrm * dot(rv, viewNrm));
    float3x3 tbn = float3x3(t, cross(viewNrm, t), viewNrm);
    float occ = 0.0;
    [unroll]
    for (int i = 0; i < 24; ++i) {
        float3 sp = viewPos + mul(kSsaoKernelPixelPass[i], tbn) * 0.5;
        float4 pp = mul(gProj, float4(sp, 1.0));
        float2 suv = pp.xy / pp.w * float2(0.5, -0.5) + 0.5;
        float d = gLinearDepth.SampleLevel(gPointClamp, suv, 0);
        occ += (d <= sp.z - 0.025 ? 1.0 : 0.0) * smoothstep(0.0, 1.0, 0.5 / abs(viewPos.z - d));
    }
    return 1.0 - occ / 24.0;
}

struct ContactPassOut {
    float4 Albedo   : SV_Target0;
    float4 Normal   : SV_Target1;
    float4 Material : SV_Target2;
    float2 Velocity : SV_Target3;
};
float2 OctWrapContactPass(float2 v) { return (1.0 - abs(v.yx)) * float2(v.x >= 0 ? 1 : -1, v.y >= 0 ? 1 : -1); }
float2 OctEncodeContactPass(float3 n) {
    n /= (abs(n.x) + abs(n.y) + abs(n.z));
    n.xy = n.z >= 0 ? n.xy : OctWrapContactPass(n.xy);
    return n.xy * 0.5 + 0.5;
}
ContactPassOut MainContactPass(float4 pos : SV_Position, float3 nrm : NORMAL, float2 uv : TEXCOORD0, float4 curClip : TEXCOORD1, float4 prevClip : TEXCOORD2) {
    ContactPassOut o;
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(2.0, 2.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 0.98, albedo.a);
    o.Normal = float4(OctEncodeContactPass(n), saturate(gRoughnessScale * 1.0), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.25, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
    return o;
}

struct ProbePassOut {
    float4 Albedo   : SV_Target0;
    float4 Normal   : SV_Target1;
    float4 Material : SV_Target2;
    float2 Velocity : SV_Target3;
};
float2 OctWrapProbePass(float2 v) { return (1.0 - abs(v.yx)) * float2(v.x >= 0 ? 1 : -1, v.y >= 0 ? 1 : -1); }
float2 OctEncodeProbePass(float3 n) {
    n /= (abs(n.x) + abs(n.y) + abs(n.z));
    n.xy = n.z >= 0 ? n.xy : OctWrapProbePass(n.xy);
    return n.xy * 0.5 + 0.5;
}
ProbePassOut MainProbePass(float4 pos : SV_Position, float3 nrm : NORMAL, float2 uv : TEXCOORD0, float4 curClip : TEXCOORD1, float4 prevClip : TEXCOORD2) {
    ProbePassOut o;
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(2.0, 4.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 1.05, albedo.a);
    o.Normal = float4(OctEncodeProbePass(n), saturate(gRoughnessScale * 1.1), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.25, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
    return o;
}

static const float3 kSsaoKernelHandlePassOrdered[24] = {
    float3(-0.00795, 0.06350, 0.07684),
    float3(0.06221, 0.01409, 0.07903),
    float3(-0.02184, 0.08471, 0.06030),
    float3(0.09155, -0.05103, 0.04500),
    float3(0.10799, -0.01090, 0.06200),
    float3(-0.07153, -0.09162, 0.07635),
    float3(-0.08147, -0.12475, 0.04707),
    float3(0.10071, -0.09931, 0.10568),
    float3(0.04640, -0.00391, 0.19450),
    float3(-0.11234, -0.17618, 0.08760),
    float3(-0.09790, 0.23352, 0.03937),
    float3(0.17054, 0.14091, 0.18606),
    float3(0.10916, -0.21367, 0.21921),
    float3(0.19570, -0.04634, 0.30347),
    float3(0.13044, 0.34335, 0.17359),
    float3(0.16989, 0.33205, 0.25454),
    float3(-0.32510, 0.21509, 0.31313),
    float3(-0.20578, -0.43962, 0.26194),
    float3(-0.55793, -0.22041, 0.08760),
    float3(0.13611, 0.62940, 0.16219),
    float3(-0.34685, 0.22405, 0.59592),
    float3(0.28346, -0.20600, 0.70699),
    float3(-0.24917, -0.72994, 0.37185),
    float3(0.62954, -0.54324, 0.40877)
};
float SsaoHandlePassOrdered(float2 uv, float3 viewPos, float3 viewNrm, float2 noiseScale) {
    float3 rv = gNoise.Sample(gPointWrap, uv * noiseScale).xyz * 2.0 - 1.0;
    float3 t = normalize(rv - viewNrm * dot(rv, viewNrm));
    float3x3 tbn = float3x3(t, cross(viewNrm, t), viewNrm);
    float occ = 0.0;
    [unroll]
    for (int i = 0; i < 24; ++i) {
        float3 sp = viewPos + mul(kSsaoKernelHandlePassOrdered[i], tbn) * 1.0;
        float4 pp = mul(gProj, float4(sp, 1.0));
        float2 suv = pp.xy / pp.w * float2(0.5, -0.5) + 0.5;
        float d = gLinearDepth.SampleLevel(gPointClamp, suv, 0);
        occ += (d <= sp.z - 0.02 ? 1.0 : 0.0) * smoothstep(0.0, 1.0, 0.5 / abs(viewPos.z - d));
    }
    return 1.0 - occ / 24.0;
}

static const float2 kPoissonDCF3[64] = {
    float2(0.60321, -0.12828), float2(-0.24067, 0.92245), float2(-0.91429, 0.25498),
    float2(-0.17760, -0.73896), float2(0.06995, 0.69610), float2(-0.83914, 0.53551),
    float2(0.51928, -0.55834), float2(-0.86526, 0.08049), float2(0.47873, -0.73944),
    float2(-0.83251, -0.23149), float2(0.59698, 0.43288), float2(0.09345, -0.84556),
    float2(-0.42429, -0.10675), float2(0.05809, -0.21516), float2(0.17863, -0.30418),
    float2(0.68165, 0.62253), float2(-0.24586, 0.55015), float2(0.29626, 0.15432),
    float2(0.68619, 0.65312), float2(-0.57602, 0.69154), float2(0.03695, 0.40819),
    float2(0.05098, -0.95301), float2(-0.24612, -0.21660), float2(0.31524, -0.55546),
    float2(-0.23566, 0.02030), float2(0.14266, 0.54576), float2(0.66792, -0.47565),
    float2(-0.30366, 0.76964), float2(-0.07224, -0.53106), float2(0.09687, -0.55277),
    float2(-0.82790, 0.02233), float2(0.23243, -0.63500), float2(0.16227, 0.84146),
    float2(0.40231, 0.29669), float2(-0.76409, 0.26240), float2(-0.31777, -0.05649),
    float2(0.77486, 0.37563), float2(0.39488, 0.07553), float2(0.51034, -0.46807),
    float2(0.39602, 0.61807), float2(0.18965, 0.03213), float2(-0.48985, -0.15585),
    float2(0.94546, 0.10298), float2(0.72607, -0.64085), float2(0.62548, -0.76927),
    float2(0.53308, 0.04658), float2(-0.71674, 0.67084), float2(0.21178, -0.11262),
    float2(-0.33022, 0.42160), float2(0.64509, 0.30609), float2(0.23243, -0.08537),
    float2(-0.04035, -0.89893), float2(0.78715, -0.00670), float2(0.55025, -0.80085),
    float2(0.58259, -0.02269), float2(0.23450, 0.50350), float2(-0.39647, 0.74801),
    float2(0.24184, -0.54005), float2(-0.19872, -0.95557), float2(0.21402, 0.18001),
    float2(0.03369, -0.76518), float2(-0.58464, -0.49772), float2(0.87330, 0.36376),
    float2(0.81203, 0.20012)
};

