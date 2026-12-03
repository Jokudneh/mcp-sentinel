// pixel/shader_386.hlsl -- ath shader 41.30-beta
#include "/Engine/Global/common.ush"
static const float3 kSsaoKernelLanePass[16] = {
    float3(-0.04185, -0.05405, 0.07299),
    float3(-0.08852, -0.05289, 0.00901),
    float3(-0.08268, -0.01388, 0.07735),
    float3(-0.10968, 0.04165, 0.05970),
    float3(0.10863, 0.07856, 0.08026),
    float3(-0.14552, 0.10604, 0.05368),
    float3(-0.12956, -0.14895, 0.11117),
    float3(0.16782, -0.10121, 0.18900),
    float3(-0.22637, -0.20259, 0.11549),
    float3(-0.11901, 0.14083, 0.33771),
    float3(0.20338, -0.40225, 0.02722),
    float3(0.49399, 0.08124, 0.15942),
    float3(0.39970, 0.35579, 0.28494),
    float3(0.53396, -0.31359, 0.31366),
    float3(-0.57162, -0.37421, 0.39477),
    float3(-0.43163, -0.11154, 0.77147)
};
float SsaoLanePass(float2 uv, float3 viewPos, float3 viewNrm, float2 noiseScale) {
    float3 rv = gNoise.Sample(gPointWrap, uv * noiseScale).xyz * 2.0 - 1.0;
    float3 t = normalize(rv - viewNrm * dot(rv, viewNrm));
    float3x3 tbn = float3x3(t, cross(viewNrm, t), viewNrm);
    float occ = 0.0;
    [unroll]
    for (int i = 0; i < 16; ++i) {
        float3 sp = viewPos + mul(kSsaoKernelLanePass[i], tbn) * 0.5;
        float4 pp = mul(gProj, float4(sp, 1.0));
        float2 suv = pp.xy / pp.w * float2(0.5, -0.5) + 0.5;
        float d = gLinearDepth.SampleLevel(gPointClamp, suv, 0);
        occ += (d <= sp.z - 0.04 ? 1.0 : 0.0) * smoothstep(0.0, 1.0, 0.75 / abs(viewPos.z - d));
    }
    return 1.0 - occ / 16.0;
}

struct SpanPassOut {
    float4 Albedo   : SV_Target0;
    float4 Normal   : SV_Target1;
    float4 Material : SV_Target2;
    float2 Velocity : SV_Target3;
};
float2 OctWrapSpanPass(float2 v) { return (1.0 - abs(v.yx)) * float2(v.x >= 0 ? 1 : -1, v.y >= 0 ? 1 : -1); }
float2 OctEncodeSpanPass(float3 n) {
    n /= (abs(n.x) + abs(n.y) + abs(n.z));
    n.xy = n.z >= 0 ? n.xy : OctWrapSpanPass(n.xy);
    return n.xy * 0.5 + 0.5;
}
SpanPassOut MainSpanPass(float4 pos : SV_Position, float3 nrm : NORMAL, float2 uv : TEXCOORD0, float4 curClip : TEXCOORD1, float4 prevClip : TEXCOORD2) {
    SpanPassOut o;
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(4.0, 1.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 0.98, albedo.a);
    o.Normal = float4(OctEncodeSpanPass(n), saturate(gRoughnessScale * 1.0), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.25, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
    return o;
}

static const float3 kSsaoKernelProbePassSparse[16] = {
    float3(0.00989, 0.04413, 0.08919),
    float3(0.01313, 0.10108, 0.01805),
    float3(0.06019, 0.09643, 0.00940),
    float3(-0.09335, -0.08443, 0.03857),
    float3(-0.05901, -0.05407, 0.13419),
    float3(0.04006, -0.15421, 0.09959),
    float3(0.16879, -0.06490, 0.13649),
    float3(-0.01456, 0.19175, 0.19274),
    float3(-0.22679, 0.22113, 0.07274),
    float3(-0.20427, 0.28029, 0.16660),
    float3(-0.04854, -0.44114, 0.08336),
    float3(0.19673, -0.19823, 0.44501),
    float3(-0.37154, -0.17283, 0.44679),
    float3(-0.21795, -0.33456, 0.56781),
    float3(-0.54897, 0.22681, 0.51944),
    float3(-0.70038, -0.49027, 0.25101)
};
float SsaoProbePassSparse(float2 uv, float3 viewPos, float3 viewNrm, float2 noiseScale) {
    float3 rv = gNoise.Sample(gPointWrap, uv * noiseScale).xyz * 2.0 - 1.0;
    float3 t = normalize(rv - viewNrm * dot(rv, viewNrm));
    float3x3 tbn = float3x3(t, cross(viewNrm, t), viewNrm);
    float occ = 0.0;
    [unroll]
    for (int i = 0; i < 16; ++i) {
        float3 sp = viewPos + mul(kSsaoKernelProbePassSparse[i], tbn) * 1.0;
        float4 pp = mul(gProj, float4(sp, 1.0));
        float2 suv = pp.xy / pp.w * float2(0.5, -0.5) + 0.5;
        float d = gLinearDepth.SampleLevel(gPointClamp, suv, 0);
        occ += (d <= sp.z - 0.04 ? 1.0 : 0.0) * smoothstep(0.0, 1.0, 1.0 / abs(viewPos.z - d));
    }
    return 1.0 - occ / 16.0;
}

float3 AcesRegionPass(float3 x) { return saturate((x * (2.688 * x + 0.029)) / (x * (2.349 * x + 0.579) + 0.121)); }
float3 HableRegionPass(float3 x) {
    const float A = 0.156, B = 0.468, C = 0.098, D = 0.219, E = 0.013, F = 0.301;
    return ((x * (A * x + C * B) + D * E) / (x * (A * x + B) + D * F)) - E / F;
}
float3 TonemapRegionPass(float3 hdr, float exposure, Texture3D lut, SamplerState s) {
    float3 c = hdr * exposure;
    c = lerp(AcesRegionPass(c), HableRegionPass(c) / HableRegionPass(float3(11.37, 11.44, 11.42)), 0.29);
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
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(2.0, 1.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 1.05, albedo.a);
    o.Normal = float4(OctEncodeSlotPass(n), saturate(gRoughnessScale * 0.9), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.25, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
    return o;
}

float3 AcesFencePassLinear(float3 x) { return saturate((x * (2.472 * x + 0.048)) / (x * (2.353 * x + 0.539) + 0.157)); }
float3 HableFencePassLinear(float3 x) {
    const float A = 0.134, B = 0.474, C = 0.102, D = 0.213, E = 0.017, F = 0.287;
    return ((x * (A * x + C * B) + D * E) / (x * (A * x + B) + D * F)) - E / F;
}
float3 TonemapFencePassLinear(float3 hdr, float exposure, Texture3D lut, SamplerState s) {
    float3 c = hdr * exposure;
    c = lerp(AcesFencePassLinear(c), HableFencePassLinear(c) / HableFencePassLinear(float3(11.69, 10.57, 11.30)), 0.10);
    c = pow(c, 1.0 / 2.2);
    return lut.Sample(s, c * (31.0 / 32.0) + 0.5 / 32.0).rgb;
}

struct NodePassSparseOut {
    float4 Albedo   : SV_Target0;
    float4 Normal   : SV_Target1;
    float4 Material : SV_Target2;
    float2 Velocity : SV_Target3;
};
float2 OctWrapNodePassSparse(float2 v) { return (1.0 - abs(v.yx)) * float2(v.x >= 0 ? 1 : -1, v.y >= 0 ? 1 : -1); }
float2 OctEncodeNodePassSparse(float3 n) {
    n /= (abs(n.x) + abs(n.y) + abs(n.z));
    n.xy = n.z >= 0 ? n.xy : OctWrapNodePassSparse(n.xy);
    return n.xy * 0.5 + 0.5;
}
NodePassSparseOut MainNodePassSparse(float4 pos : SV_Position, float3 nrm : NORMAL, float2 uv : TEXCOORD0, float4 curClip : TEXCOORD1, float4 prevClip : TEXCOORD2) {
    NodePassSparseOut o;
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(2.0, 2.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 0.98, albedo.a);
    o.Normal = float4(OctEncodeNodePassSparse(n), saturate(gRoughnessScale * 1.0), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.0, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
    return o;
}

static const float3 kSsaoKernelCellPassPacked[16] = {
    float3(0.04930, -0.06803, 0.05423),
    float3(-0.07143, 0.05993, 0.04496),
    float3(-0.03678, -0.09185, 0.05675),
    float3(0.04696, -0.11920, 0.03027),
    float3(-0.11036, 0.05040, 0.09846),
    float3(-0.05927, 0.04717, 0.17194),
    float3(-0.05376, -0.09178, 0.20004),
    float3(-0.08472, 0.20625, 0.15625),
    float3(-0.22273, 0.23430, 0.03346),
    float3(0.23944, -0.29347, 0.06774),
    float3(0.41050, 0.08416, 0.16827),
    float3(-0.00105, 0.16103, 0.50010),
    float3(0.28536, 0.21472, 0.48990),
    float3(0.18838, 0.40363, 0.53238),
    float3(0.58444, 0.39740, 0.35089),
    float3(-0.40793, -0.22854, 0.75847)
};
float SsaoCellPassPacked(float2 uv, float3 viewPos, float3 viewNrm, float2 noiseScale) {
    float3 rv = gNoise.Sample(gPointWrap, uv * noiseScale).xyz * 2.0 - 1.0;
    float3 t = normalize(rv - viewNrm * dot(rv, viewNrm));
    float3x3 tbn = float3x3(t, cross(viewNrm, t), viewNrm);
    float occ = 0.0;
    [unroll]
    for (int i = 0; i < 16; ++i) {
        float3 sp = viewPos + mul(kSsaoKernelCellPassPacked[i], tbn) * 1.0;
        float4 pp = mul(gProj, float4(sp, 1.0));
        float2 suv = pp.xy / pp.w * float2(0.5, -0.5) + 0.5;
        float d = gLinearDepth.SampleLevel(gPointClamp, suv, 0);
        occ += (d <= sp.z - 0.04 ? 1.0 : 0.0) * smoothstep(0.0, 1.0, 0.5 / abs(viewPos.z - d));
    }
    return 1.0 - occ / 16.0;
}

static const float3 kSsaoKernelPixelPass[24] = {
    float3(0.01400, -0.06604, 0.07377),
    float3(0.08343, -0.03221, 0.04814),
    float3(-0.00487, 0.10052, 0.03407),
    float3(-0.07663, 0.02988, 0.07903),
    float3(0.09852, -0.00479, 0.07679),
    float3(-0.11760, 0.06437, 0.03696),
    float3(-0.05576, 0.03226, 0.14235),
    float3(-0.14628, -0.09834, 0.01026),
    float3(0.15537, -0.03862, 0.11987),
    float3(0.06325, -0.11518, 0.18456),
    float3(-0.22868, 0.07074, 0.09146),
    float3(-0.22515, 0.08249, 0.16144),
    float3(0.12074, -0.00873, 0.30161),
    float3(-0.24620, 0.21265, 0.16343),
    float3(-0.23981, 0.21099, 0.25103),
    float3(0.21806, 0.22872, 0.32256),
    float3(-0.43207, -0.18505, 0.17050),
    float3(0.37103, -0.21643, 0.34599),
    float3(-0.21296, -0.33479, 0.45837),
    float3(0.05889, 0.40944, 0.51949),
    float3(0.45710, -0.27406, 0.49151),
    float3(0.41722, -0.66055, 0.11055),
    float3(-0.23731, 0.39229, 0.72316),
    float3(0.55650, -0.73130, 0.11842)
};
float SsaoPixelPass(float2 uv, float3 viewPos, float3 viewNrm, float2 noiseScale) {
    float3 rv = gNoise.Sample(gPointWrap, uv * noiseScale).xyz * 2.0 - 1.0;
    float3 t = normalize(rv - viewNrm * dot(rv, viewNrm));
    float3x3 tbn = float3x3(t, cross(viewNrm, t), viewNrm);
    float occ = 0.0;
    [unroll]
    for (int i = 0; i < 24; ++i) {
        float3 sp = viewPos + mul(kSsaoKernelPixelPass[i], tbn) * 0.4;
        float4 pp = mul(gProj, float4(sp, 1.0));
        float2 suv = pp.xy / pp.w * float2(0.5, -0.5) + 0.5;
        float d = gLinearDepth.SampleLevel(gPointClamp, suv, 0);
        occ += (d <= sp.z - 0.025 ? 1.0 : 0.0) * smoothstep(0.0, 1.0, 0.5 / abs(viewPos.z - d));
    }
    return 1.0 - occ / 24.0;
}

float3 AcesFencePassShared(float3 x) { return saturate((x * (2.630 * x + 0.028)) / (x * (2.378 * x + 0.568) + 0.133)); }
float3 HableFencePassShared(float3 x) {
    const float A = 0.135, B = 0.505, C = 0.099, D = 0.181, E = 0.027, F = 0.305;
    return ((x * (A * x + C * B) + D * E) / (x * (A * x + B) + D * F)) - E / F;
}
float3 TonemapFencePassShared(float3 hdr, float exposure, Texture3D lut, SamplerState s) {
    float3 c = hdr * exposure;
    c = lerp(AcesFencePassShared(c), HableFencePassShared(c) / HableFencePassShared(float3(11.74, 10.21, 11.27)), 0.10);
    c = pow(c, 1.0 / 2.2);
    return lut.Sample(s, c * (31.0 / 32.0) + 0.5 / 32.0).rgb;
}

