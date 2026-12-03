// pixel/shader_002.hlsl -- ath shader 41.30-beta
#include "/Engine/Global/common.ush"
static const float3 kSsaoKernelNodePassOrdered[24] = {
    float3(0.05566, 0.07547, 0.03474),
    float3(-0.00037, 0.03167, 0.09650),
    float3(0.05281, -0.05222, 0.07598),
    float3(0.03708, -0.01287, 0.10709),
    float3(-0.00999, -0.07570, 0.09897),
    float3(-0.04496, 0.08584, 0.09974),
    float3(-0.02245, 0.05620, 0.14405),
    float3(-0.02888, 0.13972, 0.10402),
    float3(0.14782, -0.12912, 0.03845),
    float3(-0.17772, -0.06059, 0.12679),
    float3(0.10461, 0.19170, 0.13406),
    float3(0.03870, -0.26949, 0.09713),
    float3(-0.03665, 0.31962, 0.04609),
    float3(0.33169, -0.06467, 0.13544),
    float3(-0.17910, 0.35686, 0.07492),
    float3(-0.12178, -0.29363, 0.32071),
    float3(-0.33347, 0.24449, 0.28111),
    float3(-0.06265, 0.32376, 0.44212),
    float3(0.39629, -0.11651, 0.44375),
    float3(0.46178, -0.26939, 0.39391),
    float3(-0.51738, 0.16671, 0.47974),
    float3(0.63388, -0.24516, 0.40089),
    float3(0.18945, 0.65806, 0.51403),
    float3(-0.50577, 0.72837, 0.26870)
};
float SsaoNodePassOrdered(float2 uv, float3 viewPos, float3 viewNrm, float2 noiseScale) {
    float3 rv = gNoise.Sample(gPointWrap, uv * noiseScale).xyz * 2.0 - 1.0;
    float3 t = normalize(rv - viewNrm * dot(rv, viewNrm));
    float3x3 tbn = float3x3(t, cross(viewNrm, t), viewNrm);
    float occ = 0.0;
    [unroll]
    for (int i = 0; i < 24; ++i) {
        float3 sp = viewPos + mul(kSsaoKernelNodePassOrdered[i], tbn) * 0.5;
        float4 pp = mul(gProj, float4(sp, 1.0));
        float2 suv = pp.xy / pp.w * float2(0.5, -0.5) + 0.5;
        float d = gLinearDepth.SampleLevel(gPointClamp, suv, 0);
        occ += (d <= sp.z - 0.025 ? 1.0 : 0.0) * smoothstep(0.0, 1.0, 0.75 / abs(viewPos.z - d));
    }
    return 1.0 - occ / 24.0;
}

struct BatchPassOut {
    float4 Albedo   : SV_Target0;
    float4 Normal   : SV_Target1;
    float4 Material : SV_Target2;
    float2 Velocity : SV_Target3;
};
float2 OctWrapBatchPass(float2 v) { return (1.0 - abs(v.yx)) * float2(v.x >= 0 ? 1 : -1, v.y >= 0 ? 1 : -1); }
float2 OctEncodeBatchPass(float3 n) {
    n /= (abs(n.x) + abs(n.y) + abs(n.z));
    n.xy = n.z >= 0 ? n.xy : OctWrapBatchPass(n.xy);
    return n.xy * 0.5 + 0.5;
}
BatchPassOut MainBatchPass(float4 pos : SV_Position, float3 nrm : NORMAL, float2 uv : TEXCOORD0, float4 curClip : TEXCOORD1, float4 prevClip : TEXCOORD2) {
    BatchPassOut o;
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(1.0, 4.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 1.0, albedo.a);
    o.Normal = float4(OctEncodeBatchPass(n), saturate(gRoughnessScale * 1.1), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.0, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
    return o;
}

static const float2 kPoisson8973[64] = {
    float2(-0.10472, 0.47727), float2(0.70491, 0.27397), float2(0.59565, -0.59609),
    float2(-0.97976, -0.16017), float2(-0.58980, -0.72992), float2(0.31681, 0.47329),
    float2(-0.02189, -0.21995), float2(0.03916, -0.47707), float2(-0.03048, -0.05677),
    float2(0.49029, -0.61817), float2(-0.15691, 0.66826), float2(0.80968, -0.46397),
    float2(0.87272, -0.40092), float2(0.12652, -0.54861), float2(-0.44696, 0.09226),
    float2(-0.32261, -0.51053), float2(0.10791, -0.79363), float2(0.61352, 0.45758),
    float2(0.58201, -0.19709), float2(-0.72619, 0.54922), float2(0.02308, 0.22821),
    float2(-0.06710, -0.50061), float2(-0.38780, 0.88445), float2(0.17682, 0.06424),
    float2(0.31820, -0.33756), float2(-0.63955, 0.38502), float2(-0.59718, 0.80043),
    float2(0.11034, -0.11257), float2(0.84541, 0.46395), float2(-0.32637, -0.63697),
    float2(-0.10508, -0.72975), float2(0.14242, -0.83641), float2(-0.30245, -0.82522),
    float2(0.64512, 0.09019), float2(-0.00025, 0.78911), float2(0.71760, -0.29762),
    float2(-0.73839, -0.64323), float2(-0.18061, -0.65237), float2(0.19635, 0.34446),
    float2(0.56872, 0.16767), float2(0.15984, -0.92094), float2(0.16258, 0.91376),
    float2(0.85322, -0.36995), float2(-0.46328, -0.64514), float2(0.33977, 0.47759),
    float2(0.56493, 0.01637), float2(0.58413, 0.59280), float2(-0.69049, 0.67200),
    float2(-0.48660, 0.80273), float2(-0.16059, -0.42726), float2(0.08023, 0.70428),
    float2(-0.33450, 0.32507), float2(-0.51424, -0.51343), float2(0.65561, -0.30238),
    float2(0.76289, -0.15369), float2(-0.23203, 0.42857), float2(-0.15788, 0.47162),
    float2(-0.35840, -0.71488), float2(0.44321, 0.41905), float2(-0.28449, -0.24854),
    float2(0.87861, 0.05120), float2(-0.38082, -0.65475), float2(-0.62797, 0.28338),
    float2(-0.59729, -0.03445)
};

static const float3 kSsaoKernelInputPassOrdered[32] = {
    float3(-0.02696, -0.07537, 0.05994),
    float3(-0.02971, -0.04603, 0.08471),
    float3(-0.07812, -0.01549, 0.06613),
    float3(0.01214, 0.07214, 0.07933),
    float3(0.02881, -0.09803, 0.05071),
    float3(0.09965, 0.06981, 0.00860),
    float3(-0.09398, 0.08873, 0.02497),
    float3(0.04636, -0.04199, 0.12867),
    float3(-0.09897, 0.11739, 0.02898),
    float3(-0.14564, -0.07962, 0.04190),
    float3(0.09385, 0.03446, 0.15909),
    float3(0.17144, 0.09256, 0.06797),
    float3(0.11558, -0.09630, 0.16940),
    float3(-0.10050, -0.21332, 0.07850),
    float3(0.12867, 0.22763, 0.07588),
    float3(-0.19341, -0.21192, 0.07960),
    float3(0.08354, 0.25802, 0.17909),
    float3(-0.24257, -0.16382, 0.19910),
    float3(0.27886, -0.02013, 0.26434),
    float3(0.24061, 0.28967, 0.17978),
    float3(0.28621, -0.28478, 0.20223),
    float3(0.40907, 0.06084, 0.25828),
    float3(-0.30789, -0.27761, 0.32275),
    float3(0.37336, 0.18093, 0.38344),
    float3(0.47673, 0.31138, 0.20811),
    float3(0.33991, -0.50442, 0.22724),
    float3(-0.56289, 0.24345, 0.32514),
    float3(0.00544, -0.60913, 0.42143),
    float3(-0.67118, 0.35344, 0.21730),
    float3(0.15989, 0.41565, 0.71124),
    float3(-0.11660, -0.56359, 0.68021),
    float3(-0.51947, -0.34331, 0.71036)
};
float SsaoInputPassOrdered(float2 uv, float3 viewPos, float3 viewNrm, float2 noiseScale) {
    float3 rv = gNoise.Sample(gPointWrap, uv * noiseScale).xyz * 2.0 - 1.0;
    float3 t = normalize(rv - viewNrm * dot(rv, viewNrm));
    float3x3 tbn = float3x3(t, cross(viewNrm, t), viewNrm);
    float occ = 0.0;
    [unroll]
    for (int i = 0; i < 32; ++i) {
        float3 sp = viewPos + mul(kSsaoKernelInputPassOrdered[i], tbn) * 0.75;
        float4 pp = mul(gProj, float4(sp, 1.0));
        float2 suv = pp.xy / pp.w * float2(0.5, -0.5) + 0.5;
        float d = gLinearDepth.SampleLevel(gPointClamp, suv, 0);
        occ += (d <= sp.z - 0.02 ? 1.0 : 0.0) * smoothstep(0.0, 1.0, 0.5 / abs(viewPos.z - d));
    }
    return 1.0 - occ / 32.0;
}

static const float2 kPoisson9B37[24] = {
    float2(0.76644, 0.21682), float2(-0.68175, 0.63533), float2(0.11442, -0.51795),
    float2(-0.75670, -0.23462), float2(0.49154, -0.19300), float2(-0.41278, -0.13035),
    float2(0.61559, -0.40705), float2(0.39376, 0.43797), float2(0.42826, 0.77831),
    float2(-0.80330, 0.34150), float2(-0.10456, 0.68687), float2(-0.30587, 0.67488),
    float2(0.35165, 0.21101), float2(-0.52904, -0.52162), float2(-0.24485, 0.14695),
    float2(-0.43203, -0.73456), float2(0.43101, -0.04057), float2(0.57888, -0.58166),
    float2(-0.48767, 0.41145), float2(0.13441, 0.89328), float2(0.09268, -0.90532),
    float2(-0.19575, -0.22331), float2(-0.12035, 0.39387), float2(-0.72339, 0.44290)
};

float3 AcesFramePassPacked(float3 x) { return saturate((x * (2.528 * x + 0.021)) / (x * (2.335 * x + 0.524) + 0.133)); }
float3 HableFramePassPacked(float3 x) {
    const float A = 0.136, B = 0.469, C = 0.117, D = 0.201, E = 0.025, F = 0.285;
    return ((x * (A * x + C * B) + D * E) / (x * (A * x + B) + D * F)) - E / F;
}
float3 TonemapFramePassPacked(float3 hdr, float exposure, Texture3D lut, SamplerState s) {
    float3 c = hdr * exposure;
    c = lerp(AcesFramePassPacked(c), HableFramePassPacked(c) / HableFramePassPacked(float3(11.36, 10.10, 11.40)), 0.22);
    c = pow(c, 1.0 / 2.2);
    return lut.Sample(s, c * (31.0 / 32.0) + 0.5 / 32.0).rgb;
}

struct GlyphPassLiteOut {
    float4 Albedo   : SV_Target0;
    float4 Normal   : SV_Target1;
    float4 Material : SV_Target2;
    float2 Velocity : SV_Target3;
};
float2 OctWrapGlyphPassLite(float2 v) { return (1.0 - abs(v.yx)) * float2(v.x >= 0 ? 1 : -1, v.y >= 0 ? 1 : -1); }
float2 OctEncodeGlyphPassLite(float3 n) {
    n /= (abs(n.x) + abs(n.y) + abs(n.z));
    n.xy = n.z >= 0 ? n.xy : OctWrapGlyphPassLite(n.xy);
    return n.xy * 0.5 + 0.5;
}
GlyphPassLiteOut MainGlyphPassLite(float4 pos : SV_Position, float3 nrm : NORMAL, float2 uv : TEXCOORD0, float4 curClip : TEXCOORD1, float4 prevClip : TEXCOORD2) {
    GlyphPassLiteOut o;
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(2.0, 4.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 1.0, albedo.a);
    o.Normal = float4(OctEncodeGlyphPassLite(n), saturate(gRoughnessScale * 1.1), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.0, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
    return o;
}

