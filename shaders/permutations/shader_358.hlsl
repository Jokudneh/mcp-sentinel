// permutations/shader_358.hlsl -- ath shader 41.30-beta
#include "/Engine/Global/common.ush"
#define USE_ALPHA_TEST 1
#define QUALITY_HIGH 1
static const float3 kSsaoKernelFencePassStable[48] = {
    float3(-0.06251, 0.06172, 0.04779),
    float3(-0.06531, -0.07280, 0.02266),
    float3(0.01493, 0.06195, 0.07908),
    float3(0.06185, 0.05644, 0.06087),
    float3(0.03513, -0.05249, 0.08544),
    float3(-0.07439, -0.01429, 0.07944),
    float3(0.08031, 0.06337, 0.05045),
    float3(0.04847, -0.02210, 0.10657),
    float3(-0.04610, 0.02186, 0.11411),
    float3(0.05736, 0.09752, 0.06730),
    float3(-0.01272, 0.06764, 0.12083),
    float3(-0.00105, 0.01492, 0.14650),
    float3(0.03855, 0.08347, 0.12634),
    float3(-0.11362, -0.09756, 0.07165),
    float3(0.03314, -0.12630, 0.11885),
    float3(-0.00569, -0.12592, 0.13934),
    float3(0.15523, -0.00533, 0.12600),
    float3(-0.18429, -0.10098, 0.03410),
    float3(-0.13687, -0.12950, 0.12580),
    float3(0.20346, -0.11651, 0.05586),
    float3(0.16142, -0.13862, 0.14280),
    float3(-0.01423, 0.20735, 0.17588),
    float3(0.19004, -0.21358, 0.04270),
    float3(0.27553, 0.04239, 0.12772),
    float3(-0.21256, -0.24254, 0.04024),
    float3(0.10472, -0.32477, 0.04465),
    float3(0.20759, 0.16050, 0.25237),
    float3(0.09558, 0.29281, 0.23058),
    float3(0.11874, 0.30771, 0.23718),
    float3(0.24292, -0.18833, 0.29858),
    float3(0.07663, -0.42897, 0.11840),
    float3(-0.13480, -0.21993, 0.39932),
    float3(-0.32274, 0.22725, 0.30691),
    float3(-0.40603, 0.25365, 0.21643),
    float3(-0.20022, -0.29781, 0.41886),
    float3(0.22140, 0.11645, 0.52163),
    float3(-0.31325, -0.42268, 0.30125),
    float3(-0.04238, 0.39982, 0.49120),
    float3(0.39105, 0.48324, 0.23353),
    float3(0.48115, 0.24896, 0.43398),
    float3(-0.50056, 0.51363, 0.10609),
    float3(0.62281, 0.15449, 0.40092),
    float3(0.11578, -0.57045, 0.53273),
    float3(0.46591, -0.63958, 0.22357),
    float3(-0.52076, 0.12449, 0.66819),
    float3(-0.22628, 0.78050, 0.36541),
    float3(0.30163, -0.13241, 0.86603),
    float3(0.23742, -0.45917, 0.81238)
};
float SsaoFencePassStable(float2 uv, float3 viewPos, float3 viewNrm, float2 noiseScale) {
    float3 rv = gNoise.Sample(gPointWrap, uv * noiseScale).xyz * 2.0 - 1.0;
    float3 t = normalize(rv - viewNrm * dot(rv, viewNrm));
    float3x3 tbn = float3x3(t, cross(viewNrm, t), viewNrm);
    float occ = 0.0;
    [unroll]
    for (int i = 0; i < 48; ++i) {
        float3 sp = viewPos + mul(kSsaoKernelFencePassStable[i], tbn) * 0.4;
        float4 pp = mul(gProj, float4(sp, 1.0));
        float2 suv = pp.xy / pp.w * float2(0.5, -0.5) + 0.5;
        float d = gLinearDepth.SampleLevel(gPointClamp, suv, 0);
        occ += (d <= sp.z - 0.025 ? 1.0 : 0.0) * smoothstep(0.0, 1.0, 0.75 / abs(viewPos.z - d));
    }
    return 1.0 - occ / 48.0;
}

static const float2 kPoissonAF71[16] = {
    float2(0.07539, -0.34594), float2(0.01153, 0.14508), float2(-0.47910, 0.56242),
    float2(0.73235, 0.67429), float2(0.52627, -0.65859), float2(0.40236, -0.50697),
    float2(-0.61537, 0.47082), float2(0.46239, 0.11843), float2(-0.31343, 0.82755),
    float2(-0.13922, 0.43282), float2(0.08760, 0.17058), float2(-0.45243, -0.12659),
    float2(0.23906, 0.31451), float2(-0.00922, -0.05346), float2(0.62295, 0.71323),
    float2(-0.17736, 0.63138)
};

static const float3 kSsaoKernelReplicaPassMt[24] = {
    float3(-0.04095, -0.08957, 0.01735),
    float3(0.08873, -0.03444, 0.03542),
    float3(0.05268, 0.07302, 0.05641),
    float3(-0.05669, 0.06399, 0.07551),
    float3(-0.08100, -0.07791, 0.05472),
    float3(0.10517, -0.02029, 0.08869),
    float3(-0.07377, 0.13502, 0.02722),
    float3(0.11608, 0.12148, 0.05424),
    float3(0.01433, 0.16704, 0.10905),
    float3(0.11995, -0.05874, 0.18301),
    float3(0.02230, -0.18154, 0.17948),
    float3(-0.07096, -0.09856, 0.26231),
    float3(-0.01499, 0.02493, 0.32370),
    float3(-0.15889, -0.10936, 0.30876),
    float3(0.31005, -0.19067, 0.18043),
    float3(0.22662, 0.29094, 0.26058),
    float3(-0.05528, -0.30437, 0.39282),
    float3(0.34528, -0.41266, 0.12133),
    float3(0.47783, 0.26435, 0.26332),
    float3(-0.59237, 0.04239, 0.29711),
    float3(-0.39685, 0.52203, 0.30922),
    float3(0.23372, -0.06921, 0.75047),
    float3(-0.26153, 0.53614, 0.61426),
    float3(0.75811, 0.05832, 0.52951)
};
float SsaoReplicaPassMt(float2 uv, float3 viewPos, float3 viewNrm, float2 noiseScale) {
    float3 rv = gNoise.Sample(gPointWrap, uv * noiseScale).xyz * 2.0 - 1.0;
    float3 t = normalize(rv - viewNrm * dot(rv, viewNrm));
    float3x3 tbn = float3x3(t, cross(viewNrm, t), viewNrm);
    float occ = 0.0;
    [unroll]
    for (int i = 0; i < 24; ++i) {
        float3 sp = viewPos + mul(kSsaoKernelReplicaPassMt[i], tbn) * 0.75;
        float4 pp = mul(gProj, float4(sp, 1.0));
        float2 suv = pp.xy / pp.w * float2(0.5, -0.5) + 0.5;
        float d = gLinearDepth.SampleLevel(gPointClamp, suv, 0);
        occ += (d <= sp.z - 0.025 ? 1.0 : 0.0) * smoothstep(0.0, 1.0, 1.0 / abs(viewPos.z - d));
    }
    return 1.0 - occ / 24.0;
}

float3 KarisCursorPassEx(float3 c) { return c / (1.0 + dot(c, float3(0.2126, 0.7152, 0.0722))); }
float3 DownCursorPassEx(Texture2D src, SamplerState s, float2 uv, float2 texel) {
    float3 a = src.Sample(s, uv + texel * float2(-2, -2)).rgb, b = src.Sample(s, uv + texel * float2(0, -2)).rgb, c = src.Sample(s, uv + texel * float2(2, -2)).rgb;
    float3 d = src.Sample(s, uv + texel * float2(-1, -1)).rgb, e = src.Sample(s, uv + texel * float2(1, -1)).rgb;
    float3 f = src.Sample(s, uv + texel * float2(-2, 0)).rgb, g = src.Sample(s, uv).rgb, h = src.Sample(s, uv + texel * float2(2, 0)).rgb;
    float3 i = src.Sample(s, uv + texel * float2(-1, 1)).rgb, j = src.Sample(s, uv + texel * float2(1, 1)).rgb;
    float3 k = src.Sample(s, uv + texel * float2(-2, 2)).rgb, l = src.Sample(s, uv + texel * float2(0, 2)).rgb, m = src.Sample(s, uv + texel * float2(2, 2)).rgb;
    float3 g0 = KarisCursorPassEx((a + b + f + g) * 0.25), g1 = KarisCursorPassEx((b + c + g + h) * 0.25), g2 = KarisCursorPassEx((f + g + k + l) * 0.25), g3 = KarisCursorPassEx((g + h + l + m) * 0.25), g4 = KarisCursorPassEx((d + e + i + j) * 0.25);
    return g0 * 0.125 + g1 * 0.125 + g2 * 0.125 + g3 * 0.125 + g4 * 0.5;
}
float3 UpCursorPassEx(Texture2D src, SamplerState s, float2 uv, float2 texel, float radius) {
    float4 o = texel.xyxy * float4(1, 1, -1, 0) * radius;
    float3 sum = src.Sample(s, uv - o.xy).rgb + 2 * src.Sample(s, uv - o.wy).rgb + src.Sample(s, uv + o.zy).rgb;
    sum += 2 * src.Sample(s, uv - o.xw).rgb + 4 * src.Sample(s, uv).rgb + 2 * src.Sample(s, uv + o.xw).rgb;
    sum += src.Sample(s, uv - o.zy).rgb + 2 * src.Sample(s, uv + o.wy).rgb + src.Sample(s, uv + o.xy).rgb;
    return sum * (1.0 / 16.0);
}

struct CellPassLocalOut {
    float4 Albedo   : SV_Target0;
    float4 Normal   : SV_Target1;
    float4 Material : SV_Target2;
    float2 Velocity : SV_Target3;
};
float2 OctWrapCellPassLocal(float2 v) { return (1.0 - abs(v.yx)) * float2(v.x >= 0 ? 1 : -1, v.y >= 0 ? 1 : -1); }
float2 OctEncodeCellPassLocal(float3 n) {
    n /= (abs(n.x) + abs(n.y) + abs(n.z));
    n.xy = n.z >= 0 ? n.xy : OctWrapCellPassLocal(n.xy);
    return n.xy * 0.5 + 0.5;
}
CellPassLocalOut MainCellPassLocal(float4 pos : SV_Position, float3 nrm : NORMAL, float2 uv : TEXCOORD0, float4 curClip : TEXCOORD1, float4 prevClip : TEXCOORD2) {
    CellPassLocalOut o;
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(2.0, 2.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 0.98, albedo.a);
    o.Normal = float4(OctEncodeCellPassLocal(n), saturate(gRoughnessScale * 0.9), 1.0);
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
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(4.0, 4.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 0.98, albedo.a);
    o.Normal = float4(OctEncodeEpochPass(n), saturate(gRoughnessScale * 0.9), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.0, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
    return o;
}

struct VsOutReplicaPass { float4 pos : SV_Position; float2 uv : TEXCOORD0; };
VsOutReplicaPass FullscreenReplicaPass(uint id : SV_VertexID) {
    VsOutReplicaPass o;
    o.uv = float2((id << 1) & 2, id & 2);
    o.pos = float4(o.uv * float2(2, -2) + float2(-1, 1), 0.5, 1);
    return o;
}

static const float2 kPoisson2CD8[64] = {
    float2(0.28051, -0.39732), float2(-0.18234, 0.49305), float2(0.96486, -0.22150),
    float2(-0.69499, -0.11673), float2(-0.44364, 0.23701), float2(0.67187, -0.61055),
    float2(0.47144, -0.21855), float2(0.62776, -0.72314), float2(0.13746, -0.82674),
    float2(0.48315, -0.57429), float2(-0.19708, 0.37431), float2(0.78014, 0.17553),
    float2(-0.46276, -0.83894), float2(-0.47584, -0.71331), float2(0.41581, -0.23667),
    float2(-0.19338, -0.85807), float2(-0.82625, -0.49560), float2(0.07915, 0.09173),
    float2(0.07396, 0.55315), float2(-0.44350, -0.21905), float2(-0.14725, 0.95092),
    float2(-0.15055, -0.21485), float2(-0.84590, 0.28254), float2(-0.45414, -0.27115),
    float2(0.95245, 0.03641), float2(-0.11396, -0.88831), float2(-0.40877, -0.57968),
    float2(-0.16450, -0.26882), float2(-0.32161, -0.12690), float2(-0.04239, 0.92585),
    float2(-0.46647, -0.44627), float2(-0.56048, 0.38334), float2(0.41598, -0.38621),
    float2(-0.52758, 0.40357), float2(0.89112, -0.23010), float2(0.33473, 0.77665),
    float2(-0.23136, 0.78976), float2(-0.23620, 0.58619), float2(-0.31630, -0.82390),
    float2(-0.40286, 0.14277), float2(-0.71134, 0.51390), float2(-0.16555, 0.76907),
    float2(0.62497, 0.45215), float2(-0.04740, -0.00482), float2(-0.29988, 0.72405),
    float2(-0.82373, -0.51720), float2(0.01873, -0.30019), float2(-0.09584, -0.80980),
    float2(0.88166, 0.19632), float2(-0.43197, 0.19739), float2(0.64768, -0.01572),
    float2(0.13952, 0.38415), float2(0.57356, 0.31322), float2(0.18251, 0.40509),
    float2(0.55088, -0.69672), float2(-0.23152, 0.41249), float2(0.28209, -0.67730),
    float2(0.01751, 0.75930), float2(0.58124, 0.65658), float2(-0.39319, 0.68340),
    float2(-0.19429, 0.94394), float2(0.59947, 0.05816), float2(-0.35104, 0.48545),
    float2(-0.50984, -0.73713)
};

