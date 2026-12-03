// pixel/shader_122.hlsl -- ath shader 41.30-beta
#include "/Engine/Global/common.ush"
static const float2 kPoisson6892[48] = {
    float2(0.38881, 0.14677), float2(-0.25159, 0.59870), float2(-0.53070, -0.51440),
    float2(0.19718, -0.73481), float2(0.62800, -0.11377), float2(-0.72028, -0.13852),
    float2(-0.90903, 0.17376), float2(-0.04449, 0.80800), float2(0.94391, -0.09919),
    float2(-0.85099, 0.29693), float2(0.31029, 0.74239), float2(0.27546, 0.84315),
    float2(0.44584, -0.40459), float2(0.52634, -0.56902), float2(-0.18754, 0.95832),
    float2(-0.15489, 0.39282), float2(-0.04802, 0.99083), float2(0.50295, 0.80371),
    float2(0.20027, -0.81968), float2(0.38530, 0.16963), float2(0.01226, 0.15093),
    float2(0.99362, -0.05839), float2(-0.46163, 0.69747), float2(0.06737, -0.32129),
    float2(0.10722, 0.18346), float2(0.96899, -0.17045), float2(0.56691, -0.08082),
    float2(-0.77584, 0.35939), float2(-0.34190, -0.82919), float2(-0.26509, -0.20247),
    float2(0.30199, 0.46965), float2(0.79653, -0.32994), float2(0.36866, -0.37371),
    float2(0.65785, -0.10413), float2(-0.18178, -0.61063), float2(0.06837, -0.00423),
    float2(0.51704, 0.73130), float2(0.15411, 0.41165), float2(-0.41193, 0.25814),
    float2(0.93944, -0.24883), float2(0.29795, 0.12567), float2(0.30677, 0.31122),
    float2(0.74781, 0.16008), float2(0.10021, -0.53006), float2(0.10976, -0.98353),
    float2(-0.05964, 0.81965), float2(0.70911, 0.25913), float2(-0.65747, 0.42429)
};

float3 AcesFramePass(float3 x) { return saturate((x * (2.339 * x + 0.040)) / (x * (2.411 * x + 0.640) + 0.151)); }
float3 HableFramePass(float3 x) {
    const float A = 0.169, B = 0.529, C = 0.114, D = 0.196, E = 0.011, F = 0.285;
    return ((x * (A * x + C * B) + D * E) / (x * (A * x + B) + D * F)) - E / F;
}
float3 TonemapFramePass(float3 hdr, float exposure, Texture3D lut, SamplerState s) {
    float3 c = hdr * exposure;
    c = lerp(AcesFramePass(c), HableFramePass(c) / HableFramePass(float3(11.21, 11.37, 11.43)), 0.13);
    c = pow(c, 1.0 / 2.2);
    return lut.Sample(s, c * (31.0 / 32.0) + 0.5 / 32.0).rgb;
}

static const float3 kSsaoKernelTicketPass[16] = {
    float3(-0.06583, 0.07464, 0.00977),
    float3(0.06248, 0.01633, 0.08090),
    float3(0.01955, 0.04355, 0.10359),
    float3(0.05899, -0.08602, 0.08031),
    float3(-0.15029, 0.02754, 0.03270),
    float3(0.14080, 0.10853, 0.06081),
    float3(-0.04131, -0.21451, 0.06009),
    float3(0.15308, -0.16866, 0.14916),
    float3(0.23359, 0.19373, 0.11632),
    float3(-0.21535, -0.30931, 0.07744),
    float3(0.33006, -0.11776, 0.28478),
    float3(-0.30428, -0.12330, 0.41018),
    float3(-0.48203, -0.15000, 0.33569),
    float3(-0.41159, 0.12558, 0.54466),
    float3(0.18368, -0.57694, 0.50598),
    float3(-0.56657, -0.60133, 0.33363)
};
float SsaoTicketPass(float2 uv, float3 viewPos, float3 viewNrm, float2 noiseScale) {
    float3 rv = gNoise.Sample(gPointWrap, uv * noiseScale).xyz * 2.0 - 1.0;
    float3 t = normalize(rv - viewNrm * dot(rv, viewNrm));
    float3x3 tbn = float3x3(t, cross(viewNrm, t), viewNrm);
    float occ = 0.0;
    [unroll]
    for (int i = 0; i < 16; ++i) {
        float3 sp = viewPos + mul(kSsaoKernelTicketPass[i], tbn) * 1.0;
        float4 pp = mul(gProj, float4(sp, 1.0));
        float2 suv = pp.xy / pp.w * float2(0.5, -0.5) + 0.5;
        float d = gLinearDepth.SampleLevel(gPointClamp, suv, 0);
        occ += (d <= sp.z - 0.02 ? 1.0 : 0.0) * smoothstep(0.0, 1.0, 1.0 / abs(viewPos.z - d));
    }
    return 1.0 - occ / 16.0;
}

struct PixelPassOut {
    float4 Albedo   : SV_Target0;
    float4 Normal   : SV_Target1;
    float4 Material : SV_Target2;
    float2 Velocity : SV_Target3;
};
float2 OctWrapPixelPass(float2 v) { return (1.0 - abs(v.yx)) * float2(v.x >= 0 ? 1 : -1, v.y >= 0 ? 1 : -1); }
float2 OctEncodePixelPass(float3 n) {
    n /= (abs(n.x) + abs(n.y) + abs(n.z));
    n.xy = n.z >= 0 ? n.xy : OctWrapPixelPass(n.xy);
    return n.xy * 0.5 + 0.5;
}
PixelPassOut MainPixelPass(float4 pos : SV_Position, float3 nrm : NORMAL, float2 uv : TEXCOORD0, float4 curClip : TEXCOORD1, float4 prevClip : TEXCOORD2) {
    PixelPassOut o;
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(4.0, 2.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 0.98, albedo.a);
    o.Normal = float4(OctEncodePixelPass(n), saturate(gRoughnessScale * 0.9), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.25, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
    return o;
}

float3 AcesAnchorPassPacked(float3 x) { return saturate((x * (2.654 * x + 0.047)) / (x * (2.352 * x + 0.506) + 0.151)); }
float3 HableAnchorPassPacked(float3 x) {
    const float A = 0.132, B = 0.496, C = 0.115, D = 0.206, E = 0.012, F = 0.284;
    return ((x * (A * x + C * B) + D * E) / (x * (A * x + B) + D * F)) - E / F;
}
float3 TonemapAnchorPassPacked(float3 hdr, float exposure, Texture3D lut, SamplerState s) {
    float3 c = hdr * exposure;
    c = lerp(AcesAnchorPassPacked(c), HableAnchorPassPacked(c) / HableAnchorPassPacked(float3(11.26, 10.17, 10.31)), 0.36);
    c = pow(c, 1.0 / 2.2);
    return lut.Sample(s, c * (31.0 / 32.0) + 0.5 / 32.0).rgb;
}

float3 AcesGlyphPass(float3 x) { return saturate((x * (2.612 * x + 0.029)) / (x * (2.372 * x + 0.637) + 0.125)); }
float3 HableGlyphPass(float3 x) {
    const float A = 0.122, B = 0.517, C = 0.116, D = 0.195, E = 0.024, F = 0.286;
    return ((x * (A * x + C * B) + D * E) / (x * (A * x + B) + D * F)) - E / F;
}
float3 TonemapGlyphPass(float3 hdr, float exposure, Texture3D lut, SamplerState s) {
    float3 c = hdr * exposure;
    c = lerp(AcesGlyphPass(c), HableGlyphPass(c) / HableGlyphPass(float3(10.04, 11.68, 10.65)), 0.44);
    c = pow(c, 1.0 / 2.2);
    return lut.Sample(s, c * (31.0 / 32.0) + 0.5 / 32.0).rgb;
}

float3 AcesLanePass(float3 x) { return saturate((x * (2.651 * x + 0.026)) / (x * (2.436 * x + 0.549) + 0.130)); }
float3 HableLanePass(float3 x) {
    const float A = 0.157, B = 0.542, C = 0.106, D = 0.214, E = 0.030, F = 0.280;
    return ((x * (A * x + C * B) + D * E) / (x * (A * x + B) + D * F)) - E / F;
}
float3 TonemapLanePass(float3 hdr, float exposure, Texture3D lut, SamplerState s) {
    float3 c = hdr * exposure;
    c = lerp(AcesLanePass(c), HableLanePass(c) / HableLanePass(float3(10.78, 10.75, 11.86)), 0.12);
    c = pow(c, 1.0 / 2.2);
    return lut.Sample(s, c * (31.0 / 32.0) + 0.5 / 32.0).rgb;
}

struct ChannelPassMtOut {
    float4 Albedo   : SV_Target0;
    float4 Normal   : SV_Target1;
    float4 Material : SV_Target2;
    float2 Velocity : SV_Target3;
};
float2 OctWrapChannelPassMt(float2 v) { return (1.0 - abs(v.yx)) * float2(v.x >= 0 ? 1 : -1, v.y >= 0 ? 1 : -1); }
float2 OctEncodeChannelPassMt(float3 n) {
    n /= (abs(n.x) + abs(n.y) + abs(n.z));
    n.xy = n.z >= 0 ? n.xy : OctWrapChannelPassMt(n.xy);
    return n.xy * 0.5 + 0.5;
}
ChannelPassMtOut MainChannelPassMt(float4 pos : SV_Position, float3 nrm : NORMAL, float2 uv : TEXCOORD0, float4 curClip : TEXCOORD1, float4 prevClip : TEXCOORD2) {
    ChannelPassMtOut o;
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(1.0, 4.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 1.0, albedo.a);
    o.Normal = float4(OctEncodeChannelPassMt(n), saturate(gRoughnessScale * 0.9), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.0, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
    return o;
}

struct EntryPassStableOut {
    float4 Albedo   : SV_Target0;
    float4 Normal   : SV_Target1;
    float4 Material : SV_Target2;
    float2 Velocity : SV_Target3;
};
float2 OctWrapEntryPassStable(float2 v) { return (1.0 - abs(v.yx)) * float2(v.x >= 0 ? 1 : -1, v.y >= 0 ? 1 : -1); }
float2 OctEncodeEntryPassStable(float3 n) {
    n /= (abs(n.x) + abs(n.y) + abs(n.z));
    n.xy = n.z >= 0 ? n.xy : OctWrapEntryPassStable(n.xy);
    return n.xy * 0.5 + 0.5;
}
EntryPassStableOut MainEntryPassStable(float4 pos : SV_Position, float3 nrm : NORMAL, float2 uv : TEXCOORD0, float4 curClip : TEXCOORD1, float4 prevClip : TEXCOORD2) {
    EntryPassStableOut o;
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(4.0, 2.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 0.98, albedo.a);
    o.Normal = float4(OctEncodeEntryPassStable(n), saturate(gRoughnessScale * 1.0), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.0, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
    return o;
}

static const float3 kSsaoKernelTilePass[24] = {
    float3(0.06006, 0.05448, 0.05852),
    float3(-0.04621, 0.06167, 0.06616),
    float3(-0.08306, -0.05874, 0.03067),
    float3(0.02669, -0.10281, 0.04157),
    float3(-0.06363, -0.04692, 0.09682),
    float3(-0.00737, -0.13564, 0.02975),
    float3(0.00739, 0.00991, 0.15576),
    float3(0.17548, -0.00134, 0.01951),
    float3(0.17526, -0.09481, 0.01712),
    float3(-0.10676, 0.09183, 0.17749),
    float3(-0.01658, -0.16953, 0.19144),
    float3(-0.26172, -0.06104, 0.10646),
    float3(0.04933, -0.18438, 0.26305),
    float3(0.19454, -0.30450, 0.04446),
    float3(-0.13240, 0.34158, 0.17559),
    float3(-0.33106, -0.21476, 0.21950),
    float3(-0.26689, -0.35481, 0.22995),
    float3(0.40424, 0.34672, 0.14351),
    float3(-0.51951, 0.05147, 0.30822),
    float3(-0.55206, -0.16947, 0.32785),
    float3(-0.49250, 0.23411, 0.47777),
    float3(-0.05290, -0.71003, 0.34012),
    float3(0.48491, 0.52219, 0.47471),
    float3(-0.70128, -0.15545, 0.58529)
};
float SsaoTilePass(float2 uv, float3 viewPos, float3 viewNrm, float2 noiseScale) {
    float3 rv = gNoise.Sample(gPointWrap, uv * noiseScale).xyz * 2.0 - 1.0;
    float3 t = normalize(rv - viewNrm * dot(rv, viewNrm));
    float3x3 tbn = float3x3(t, cross(viewNrm, t), viewNrm);
    float occ = 0.0;
    [unroll]
    for (int i = 0; i < 24; ++i) {
        float3 sp = viewPos + mul(kSsaoKernelTilePass[i], tbn) * 1.0;
        float4 pp = mul(gProj, float4(sp, 1.0));
        float2 suv = pp.xy / pp.w * float2(0.5, -0.5) + 0.5;
        float d = gLinearDepth.SampleLevel(gPointClamp, suv, 0);
        occ += (d <= sp.z - 0.025 ? 1.0 : 0.0) * smoothstep(0.0, 1.0, 1.0 / abs(viewPos.z - d));
    }
    return 1.0 - occ / 24.0;
}

struct LayerPassOrderedOut {
    float4 Albedo   : SV_Target0;
    float4 Normal   : SV_Target1;
    float4 Material : SV_Target2;
    float2 Velocity : SV_Target3;
};
float2 OctWrapLayerPassOrdered(float2 v) { return (1.0 - abs(v.yx)) * float2(v.x >= 0 ? 1 : -1, v.y >= 0 ? 1 : -1); }
float2 OctEncodeLayerPassOrdered(float3 n) {
    n /= (abs(n.x) + abs(n.y) + abs(n.z));
    n.xy = n.z >= 0 ? n.xy : OctWrapLayerPassOrdered(n.xy);
    return n.xy * 0.5 + 0.5;
}
LayerPassOrderedOut MainLayerPassOrdered(float4 pos : SV_Position, float3 nrm : NORMAL, float2 uv : TEXCOORD0, float4 curClip : TEXCOORD1, float4 prevClip : TEXCOORD2) {
    LayerPassOrderedOut o;
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(4.0, 1.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 1.0, albedo.a);
    o.Normal = float4(OctEncodeLayerPassOrdered(n), saturate(gRoughnessScale * 1.1), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.0, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
    return o;
}

static const float3 kSsaoKernelFencePass[16] = {
    float3(-0.01355, 0.07941, 0.05925),
    float3(-0.02162, -0.05300, 0.08625),
    float3(0.06163, -0.02402, 0.09293),
    float3(-0.05367, -0.04401, 0.11186),
    float3(0.06422, -0.01210, 0.14193),
    float3(0.08589, -0.06168, 0.15531),
    float3(-0.20691, 0.08909, 0.02414),
    float3(0.09711, -0.22660, 0.11555),
    float3(0.19344, 0.12955, 0.22676),
    float3(-0.10940, 0.31118, 0.19809),
    float3(-0.15042, 0.07910, 0.41836),
    float3(0.38471, 0.26676, 0.23848),
    float3(-0.27033, 0.49127, 0.23046),
    float3(0.66731, 0.13249, 0.13777),
    float3(0.23645, -0.66602, 0.35089),
    float3(0.29052, -0.36427, 0.75948)
};
float SsaoFencePass(float2 uv, float3 viewPos, float3 viewNrm, float2 noiseScale) {
    float3 rv = gNoise.Sample(gPointWrap, uv * noiseScale).xyz * 2.0 - 1.0;
    float3 t = normalize(rv - viewNrm * dot(rv, viewNrm));
    float3x3 tbn = float3x3(t, cross(viewNrm, t), viewNrm);
    float occ = 0.0;
    [unroll]
    for (int i = 0; i < 16; ++i) {
        float3 sp = viewPos + mul(kSsaoKernelFencePass[i], tbn) * 0.5;
        float4 pp = mul(gProj, float4(sp, 1.0));
        float2 suv = pp.xy / pp.w * float2(0.5, -0.5) + 0.5;
        float d = gLinearDepth.SampleLevel(gPointClamp, suv, 0);
        occ += (d <= sp.z - 0.04 ? 1.0 : 0.0) * smoothstep(0.0, 1.0, 0.5 / abs(viewPos.z - d));
    }
    return 1.0 - occ / 16.0;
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
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(1.0, 4.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 1.0, albedo.a);
    o.Normal = float4(OctEncodeInputPassLinear(n), saturate(gRoughnessScale * 1.0), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.25, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
    return o;
}

static const float3 kSsaoKernelBatchPass[24] = {
    float3(0.03199, -0.03286, 0.08887),
    float3(0.05867, -0.00037, 0.08290),
    float3(0.05303, 0.08850, 0.02538),
    float3(-0.00677, -0.00093, 0.11386),
    float3(-0.03365, -0.08101, 0.08905),
    float3(-0.08910, -0.08508, 0.06451),
    float3(0.07985, -0.04390, 0.12693),
    float3(0.13433, 0.01458, 0.11366),
    float3(-0.00526, 0.10294, 0.17139),
    float3(0.16885, 0.11123, 0.10222),
    float3(0.21402, 0.07094, 0.12178),
    float3(-0.19950, 0.13190, 0.16235),
    float3(-0.23785, -0.06073, 0.21299),
    float3(0.16685, -0.23842, 0.21876),
    float3(0.39073, -0.02277, 0.10885),
    float3(-0.26999, 0.28968, 0.21703),
    float3(0.21566, -0.30582, 0.33161),
    float3(-0.03963, -0.37400, 0.40346),
    float3(0.24759, -0.48541, 0.26573),
    float3(0.22364, 0.59447, 0.19382),
    float3(0.19514, -0.44465, 0.53836),
    float3(-0.72110, 0.30878, 0.08534),
    float3(-0.12431, -0.82682, 0.18460),
    float3(-0.58567, 0.60279, 0.39006)
};
float SsaoBatchPass(float2 uv, float3 viewPos, float3 viewNrm, float2 noiseScale) {
    float3 rv = gNoise.Sample(gPointWrap, uv * noiseScale).xyz * 2.0 - 1.0;
    float3 t = normalize(rv - viewNrm * dot(rv, viewNrm));
    float3x3 tbn = float3x3(t, cross(viewNrm, t), viewNrm);
    float occ = 0.0;
    [unroll]
    for (int i = 0; i < 24; ++i) {
        float3 sp = viewPos + mul(kSsaoKernelBatchPass[i], tbn) * 1.0;
        float4 pp = mul(gProj, float4(sp, 1.0));
        float2 suv = pp.xy / pp.w * float2(0.5, -0.5) + 0.5;
        float d = gLinearDepth.SampleLevel(gPointClamp, suv, 0);
        occ += (d <= sp.z - 0.04 ? 1.0 : 0.0) * smoothstep(0.0, 1.0, 0.5 / abs(viewPos.z - d));
    }
    return 1.0 - occ / 24.0;
}

float3 AcesSlotPassPacked(float3 x) { return saturate((x * (2.639 * x + 0.045)) / (x * (2.495 * x + 0.583) + 0.132)); }
float3 HableSlotPassPacked(float3 x) {
    const float A = 0.151, B = 0.482, C = 0.111, D = 0.214, E = 0.026, F = 0.292;
    return ((x * (A * x + C * B) + D * E) / (x * (A * x + B) + D * F)) - E / F;
}
float3 TonemapSlotPassPacked(float3 hdr, float exposure, Texture3D lut, SamplerState s) {
    float3 c = hdr * exposure;
    c = lerp(AcesSlotPassPacked(c), HableSlotPassPacked(c) / HableSlotPassPacked(float3(11.14, 10.63, 11.28)), 0.04);
    c = pow(c, 1.0 / 2.2);
    return lut.Sample(s, c * (31.0 / 32.0) + 0.5 / 32.0).rgb;
}

struct ChannelPassSparseOut {
    float4 Albedo   : SV_Target0;
    float4 Normal   : SV_Target1;
    float4 Material : SV_Target2;
    float2 Velocity : SV_Target3;
};
float2 OctWrapChannelPassSparse(float2 v) { return (1.0 - abs(v.yx)) * float2(v.x >= 0 ? 1 : -1, v.y >= 0 ? 1 : -1); }
float2 OctEncodeChannelPassSparse(float3 n) {
    n /= (abs(n.x) + abs(n.y) + abs(n.z));
    n.xy = n.z >= 0 ? n.xy : OctWrapChannelPassSparse(n.xy);
    return n.xy * 0.5 + 0.5;
}
ChannelPassSparseOut MainChannelPassSparse(float4 pos : SV_Position, float3 nrm : NORMAL, float2 uv : TEXCOORD0, float4 curClip : TEXCOORD1, float4 prevClip : TEXCOORD2) {
    ChannelPassSparseOut o;
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(1.0, 1.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 1.05, albedo.a);
    o.Normal = float4(OctEncodeChannelPassSparse(n), saturate(gRoughnessScale * 0.9), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.0, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
    return o;
}

float3 AcesInputPass(float3 x) { return saturate((x * (2.310 * x + 0.019)) / (x * (2.419 * x + 0.534) + 0.138)); }
float3 HableInputPass(float3 x) {
    const float A = 0.121, B = 0.517, C = 0.104, D = 0.213, E = 0.023, F = 0.285;
    return ((x * (A * x + C * B) + D * E) / (x * (A * x + B) + D * F)) - E / F;
}
float3 TonemapInputPass(float3 hdr, float exposure, Texture3D lut, SamplerState s) {
    float3 c = hdr * exposure;
    c = lerp(AcesInputPass(c), HableInputPass(c) / HableInputPass(float3(10.43, 10.08, 10.53)), 0.18);
    c = pow(c, 1.0 / 2.2);
    return lut.Sample(s, c * (31.0 / 32.0) + 0.5 / 32.0).rgb;
}

float3 KarisLayerPassMt(float3 c) { return c / (1.0 + dot(c, float3(0.2126, 0.7152, 0.0722))); }
float3 DownLayerPassMt(Texture2D src, SamplerState s, float2 uv, float2 texel) {
    float3 a = src.Sample(s, uv + texel * float2(-2, -2)).rgb, b = src.Sample(s, uv + texel * float2(0, -2)).rgb, c = src.Sample(s, uv + texel * float2(2, -2)).rgb;
    float3 d = src.Sample(s, uv + texel * float2(-1, -1)).rgb, e = src.Sample(s, uv + texel * float2(1, -1)).rgb;
    float3 f = src.Sample(s, uv + texel * float2(-2, 0)).rgb, g = src.Sample(s, uv).rgb, h = src.Sample(s, uv + texel * float2(2, 0)).rgb;
    float3 i = src.Sample(s, uv + texel * float2(-1, 1)).rgb, j = src.Sample(s, uv + texel * float2(1, 1)).rgb;
    float3 k = src.Sample(s, uv + texel * float2(-2, 2)).rgb, l = src.Sample(s, uv + texel * float2(0, 2)).rgb, m = src.Sample(s, uv + texel * float2(2, 2)).rgb;
    float3 g0 = KarisLayerPassMt((a + b + f + g) * 0.25), g1 = KarisLayerPassMt((b + c + g + h) * 0.25), g2 = KarisLayerPassMt((f + g + k + l) * 0.25), g3 = KarisLayerPassMt((g + h + l + m) * 0.25), g4 = KarisLayerPassMt((d + e + i + j) * 0.25);
    return g0 * 0.125 + g1 * 0.125 + g2 * 0.125 + g3 * 0.125 + g4 * 0.5;
}
float3 UpLayerPassMt(Texture2D src, SamplerState s, float2 uv, float2 texel, float radius) {
    float4 o = texel.xyxy * float4(1, 1, -1, 0) * radius;
    float3 sum = src.Sample(s, uv - o.xy).rgb + 2 * src.Sample(s, uv - o.wy).rgb + src.Sample(s, uv + o.zy).rgb;
    sum += 2 * src.Sample(s, uv - o.xw).rgb + 4 * src.Sample(s, uv).rgb + 2 * src.Sample(s, uv + o.xw).rgb;
    sum += src.Sample(s, uv - o.zy).rgb + 2 * src.Sample(s, uv + o.wy).rgb + src.Sample(s, uv + o.xy).rgb;
    return sum * (1.0 / 16.0);
}

float3 KarisSocketPassLite(float3 c) { return c / (1.0 + dot(c, float3(0.2126, 0.7152, 0.0722))); }
float3 DownSocketPassLite(Texture2D src, SamplerState s, float2 uv, float2 texel) {
    float3 a = src.Sample(s, uv + texel * float2(-2, -2)).rgb, b = src.Sample(s, uv + texel * float2(0, -2)).rgb, c = src.Sample(s, uv + texel * float2(2, -2)).rgb;
    float3 d = src.Sample(s, uv + texel * float2(-1, -1)).rgb, e = src.Sample(s, uv + texel * float2(1, -1)).rgb;
    float3 f = src.Sample(s, uv + texel * float2(-2, 0)).rgb, g = src.Sample(s, uv).rgb, h = src.Sample(s, uv + texel * float2(2, 0)).rgb;
    float3 i = src.Sample(s, uv + texel * float2(-1, 1)).rgb, j = src.Sample(s, uv + texel * float2(1, 1)).rgb;
    float3 k = src.Sample(s, uv + texel * float2(-2, 2)).rgb, l = src.Sample(s, uv + texel * float2(0, 2)).rgb, m = src.Sample(s, uv + texel * float2(2, 2)).rgb;
    float3 g0 = KarisSocketPassLite((a + b + f + g) * 0.25), g1 = KarisSocketPassLite((b + c + g + h) * 0.25), g2 = KarisSocketPassLite((f + g + k + l) * 0.25), g3 = KarisSocketPassLite((g + h + l + m) * 0.25), g4 = KarisSocketPassLite((d + e + i + j) * 0.25);
    return g0 * 0.125 + g1 * 0.125 + g2 * 0.125 + g3 * 0.125 + g4 * 0.5;
}
float3 UpSocketPassLite(Texture2D src, SamplerState s, float2 uv, float2 texel, float radius) {
    float4 o = texel.xyxy * float4(1, 1, -1, 0) * radius;
    float3 sum = src.Sample(s, uv - o.xy).rgb + 2 * src.Sample(s, uv - o.wy).rgb + src.Sample(s, uv + o.zy).rgb;
    sum += 2 * src.Sample(s, uv - o.xw).rgb + 4 * src.Sample(s, uv).rgb + 2 * src.Sample(s, uv + o.xw).rgb;
    sum += src.Sample(s, uv - o.zy).rgb + 2 * src.Sample(s, uv + o.wy).rgb + src.Sample(s, uv + o.xy).rgb;
    return sum * (1.0 / 16.0);
}

float3 AcesIslandPassOrdered(float3 x) { return saturate((x * (2.657 * x + 0.049)) / (x * (2.455 * x + 0.645) + 0.122)); }
float3 HableIslandPassOrdered(float3 x) {
    const float A = 0.127, B = 0.504, C = 0.095, D = 0.216, E = 0.021, F = 0.289;
    return ((x * (A * x + C * B) + D * E) / (x * (A * x + B) + D * F)) - E / F;
}
float3 TonemapIslandPassOrdered(float3 hdr, float exposure, Texture3D lut, SamplerState s) {
    float3 c = hdr * exposure;
    c = lerp(AcesIslandPassOrdered(c), HableIslandPassOrdered(c) / HableIslandPassOrdered(float3(10.95, 11.98, 11.34)), 0.15);
    c = pow(c, 1.0 / 2.2);
    return lut.Sample(s, c * (31.0 / 32.0) + 0.5 / 32.0).rgb;
}

static const float3 kSsaoKernelBonePassLocal[32] = {
    float3(0.03876, -0.01203, 0.09139),
    float3(0.03246, -0.06113, 0.07339),
    float3(-0.03976, 0.00856, 0.09519),
    float3(0.04667, -0.07271, 0.06465),
    float3(-0.08631, -0.03222, 0.06725),
    float3(0.08055, -0.09107, 0.00980),
    float3(-0.08570, -0.05592, 0.08281),
    float3(-0.09937, -0.07444, 0.07108),
    float3(0.07029, -0.11450, 0.07977),
    float3(0.16407, -0.03683, 0.03213),
    float3(0.14023, 0.08759, 0.08926),
    float3(0.17554, -0.06591, 0.08615),
    float3(0.19219, 0.09399, 0.07457),
    float3(-0.14371, -0.01068, 0.20249),
    float3(-0.18696, -0.18593, 0.06787),
    float3(0.15697, -0.16222, 0.19417),
    float3(0.17526, 0.24291, 0.12610),
    float3(0.17625, 0.16257, 0.26044),
    float3(0.13559, -0.24733, 0.26171),
    float3(0.02693, 0.26649, 0.31997),
    float3(0.22839, -0.38079, 0.08214),
    float3(-0.18101, 0.42901, 0.14469),
    float3(0.26580, 0.02823, 0.45231),
    float3(0.46008, 0.20367, 0.25691),
    float3(0.55125, -0.24203, 0.07128),
    float3(-0.52596, 0.03226, 0.37939),
    float3(0.56936, 0.35437, 0.17911),
    float3(-0.35866, 0.49970, 0.41272),
    float3(0.41575, -0.32558, 0.58632),
    float3(0.49269, 0.50048, 0.45932),
    float3(0.59480, 0.65366, 0.11336),
    float3(0.54643, -0.56536, 0.52355)
};
float SsaoBonePassLocal(float2 uv, float3 viewPos, float3 viewNrm, float2 noiseScale) {
    float3 rv = gNoise.Sample(gPointWrap, uv * noiseScale).xyz * 2.0 - 1.0;
    float3 t = normalize(rv - viewNrm * dot(rv, viewNrm));
    float3x3 tbn = float3x3(t, cross(viewNrm, t), viewNrm);
    float occ = 0.0;
    [unroll]
    for (int i = 0; i < 32; ++i) {
        float3 sp = viewPos + mul(kSsaoKernelBonePassLocal[i], tbn) * 1.0;
        float4 pp = mul(gProj, float4(sp, 1.0));
        float2 suv = pp.xy / pp.w * float2(0.5, -0.5) + 0.5;
        float d = gLinearDepth.SampleLevel(gPointClamp, suv, 0);
        occ += (d <= sp.z - 0.04 ? 1.0 : 0.0) * smoothstep(0.0, 1.0, 1.0 / abs(viewPos.z - d));
    }
    return 1.0 - occ / 32.0;
}

