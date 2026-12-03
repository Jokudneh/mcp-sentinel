// pixel/shader_222.hlsl -- ath shader 41.30-beta
#include "/Engine/Global/common.ush"
struct CursorPassOut {
    float4 Albedo   : SV_Target0;
    float4 Normal   : SV_Target1;
    float4 Material : SV_Target2;
    float2 Velocity : SV_Target3;
};
float2 OctWrapCursorPass(float2 v) { return (1.0 - abs(v.yx)) * float2(v.x >= 0 ? 1 : -1, v.y >= 0 ? 1 : -1); }
float2 OctEncodeCursorPass(float3 n) {
    n /= (abs(n.x) + abs(n.y) + abs(n.z));
    n.xy = n.z >= 0 ? n.xy : OctWrapCursorPass(n.xy);
    return n.xy * 0.5 + 0.5;
}
CursorPassOut MainCursorPass(float4 pos : SV_Position, float3 nrm : NORMAL, float2 uv : TEXCOORD0, float4 curClip : TEXCOORD1, float4 prevClip : TEXCOORD2) {
    CursorPassOut o;
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(4.0, 1.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 1.05, albedo.a);
    o.Normal = float4(OctEncodeCursorPass(n), saturate(gRoughnessScale * 1.1), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.0, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
    return o;
}

static const float3 kSsaoKernelReplicaPass[24] = {
    float3(0.02050, 0.07772, 0.05950),
    float3(0.06298, -0.07816, 0.01546),
    float3(0.03451, 0.05871, 0.08156),
    float3(0.07444, 0.04928, 0.07099),
    float3(-0.09904, 0.03987, 0.06501),
    float3(0.05360, 0.08957, 0.09188),
    float3(-0.08241, -0.09506, 0.09266),
    float3(0.09777, 0.14474, 0.02578),
    float3(-0.14374, 0.00345, 0.13902),
    float3(0.17363, -0.13841, 0.04500),
    float3(0.09900, 0.05092, 0.23081),
    float3(-0.13642, -0.24764, 0.06018),
    float3(0.17143, 0.16260, 0.22315),
    float3(0.07673, -0.01266, 0.35566),
    float3(0.19595, -0.20675, 0.28965),
    float3(0.12489, -0.38138, 0.20703),
    float3(-0.40134, 0.26481, 0.13710),
    float3(0.00197, 0.15614, 0.52900),
    float3(0.23144, 0.37276, 0.41836),
    float3(-0.25483, -0.22958, 0.56862),
    float3(0.25259, -0.64840, 0.20347),
    float3(-0.50217, -0.45111, 0.40859),
    float3(0.58248, 0.62139, 0.08810),
    float3(-0.79135, -0.47836, 0.05882)
};
float SsaoReplicaPass(float2 uv, float3 viewPos, float3 viewNrm, float2 noiseScale) {
    float3 rv = gNoise.Sample(gPointWrap, uv * noiseScale).xyz * 2.0 - 1.0;
    float3 t = normalize(rv - viewNrm * dot(rv, viewNrm));
    float3x3 tbn = float3x3(t, cross(viewNrm, t), viewNrm);
    float occ = 0.0;
    [unroll]
    for (int i = 0; i < 24; ++i) {
        float3 sp = viewPos + mul(kSsaoKernelReplicaPass[i], tbn) * 0.5;
        float4 pp = mul(gProj, float4(sp, 1.0));
        float2 suv = pp.xy / pp.w * float2(0.5, -0.5) + 0.5;
        float d = gLinearDepth.SampleLevel(gPointClamp, suv, 0);
        occ += (d <= sp.z - 0.02 ? 1.0 : 0.0) * smoothstep(0.0, 1.0, 1.0 / abs(viewPos.z - d));
    }
    return 1.0 - occ / 24.0;
}

static const float3 kSsaoKernelInputPassDense[64] = {
    float3(-0.03026, -0.05987, 0.07416),
    float3(0.07570, 0.05881, 0.02925),
    float3(0.05389, -0.03945, 0.07561),
    float3(0.03827, 0.02867, 0.09007),
    float3(0.07668, -0.03183, 0.06183),
    float3(-0.08010, 0.04934, 0.04774),
    float3(-0.07719, 0.04508, 0.06045),
    float3(0.06162, -0.01255, 0.09118),
    float3(0.07853, 0.02009, 0.08025),
    float3(-0.07880, 0.03071, 0.08200),
    float3(0.10704, 0.04178, 0.04092),
    float3(0.07215, 0.07048, 0.07650),
    float3(-0.10363, 0.01964, 0.07876),
    float3(0.03548, 0.10856, 0.07590),
    float3(0.09981, -0.08148, 0.06218),
    float3(0.12389, 0.04717, 0.06897),
    float3(0.10911, 0.11112, 0.01274),
    float3(0.15668, -0.04575, 0.00952),
    float3(0.01155, -0.09688, 0.14066),
    float3(-0.09969, -0.04944, 0.14062),
    float3(-0.12879, 0.00235, 0.13679),
    float3(0.04172, 0.16754, 0.09465),
    float3(0.10958, -0.15638, 0.07820),
    float3(-0.13788, -0.04269, 0.16101),
    float3(0.15950, 0.15972, 0.01956),
    float3(-0.13037, -0.00507, 0.19825),
    float3(0.13720, -0.15773, 0.13441),
    float3(-0.12105, 0.06474, 0.22102),
    float3(0.16201, 0.11282, 0.18749),
    float3(-0.20181, 0.09750, 0.17571),
    float3(-0.20339, -0.16271, 0.14428),
    float3(0.30340, -0.06599, 0.02039),
    float3(0.24265, -0.12650, 0.17533),
    float3(0.21340, 0.07380, 0.25323),
    float3(-0.29293, -0.15888, 0.11944),
    float3(0.35484, 0.06457, 0.07876),
    float3(0.27420, -0.26271, 0.06200),
    float3(-0.16071, -0.28342, 0.23343),
    float3(-0.23648, -0.14019, 0.31393),
    float3(0.13897, -0.28333, 0.29824),
    float3(-0.31388, 0.07600, 0.31562),
    float3(0.10843, -0.24603, 0.38472),
    float3(0.38473, 0.24480, 0.17265),
    float3(0.23930, -0.22076, 0.38771),
    float3(0.17651, -0.44582, 0.21477),
    float3(-0.32599, 0.19855, 0.38894),
    float3(0.54533, -0.07633, 0.12629),
    float3(-0.45657, -0.34816, 0.11398),
    float3(-0.30783, -0.08711, 0.51497),
    float3(0.02309, 0.61614, 0.11692),
    float3(-0.45683, -0.41404, 0.20370),
    float3(-0.07696, 0.46861, 0.47477),
    float3(0.03467, -0.37778, 0.58130),
    float3(-0.47945, 0.45335, 0.28106),
    float3(-0.18373, 0.49719, 0.51741),
    float3(-0.43116, 0.42338, 0.46859),
    float3(0.09995, 0.31276, 0.71750),
    float3(-0.28438, 0.47936, 0.59309),
    float3(0.31342, -0.69662, 0.34739),
    float3(-0.11810, -0.84351, 0.15011),
    float3(-0.35376, 0.06092, 0.81551),
    float3(-0.09364, -0.49505, 0.76691),
    float3(-0.87211, -0.31424, 0.18166),
    float3(-0.21921, -0.94308, 0.08666)
};
float SsaoInputPassDense(float2 uv, float3 viewPos, float3 viewNrm, float2 noiseScale) {
    float3 rv = gNoise.Sample(gPointWrap, uv * noiseScale).xyz * 2.0 - 1.0;
    float3 t = normalize(rv - viewNrm * dot(rv, viewNrm));
    float3x3 tbn = float3x3(t, cross(viewNrm, t), viewNrm);
    float occ = 0.0;
    [unroll]
    for (int i = 0; i < 64; ++i) {
        float3 sp = viewPos + mul(kSsaoKernelInputPassDense[i], tbn) * 0.75;
        float4 pp = mul(gProj, float4(sp, 1.0));
        float2 suv = pp.xy / pp.w * float2(0.5, -0.5) + 0.5;
        float d = gLinearDepth.SampleLevel(gPointClamp, suv, 0);
        occ += (d <= sp.z - 0.025 ? 1.0 : 0.0) * smoothstep(0.0, 1.0, 0.75 / abs(viewPos.z - d));
    }
    return 1.0 - occ / 64.0;
}

