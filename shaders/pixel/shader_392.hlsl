// pixel/shader_392.hlsl -- ath shader 41.30-beta
#include "/Engine/Global/common.ush"
static const float3 kSsaoKernelFencePassStable[64] = {
    float3(0.07308, 0.06715, 0.01227),
    float3(0.02443, 0.04392, 0.08671),
    float3(-0.05896, -0.07895, 0.02162),
    float3(-0.09207, -0.03083, 0.03118),
    float3(-0.02386, 0.01102, 0.10012),
    float3(-0.07942, 0.03977, 0.05692),
    float3(-0.06507, -0.07233, 0.04667),
    float3(-0.01523, -0.07661, 0.07854),
    float3(0.02462, 0.07884, 0.07867),
    float3(-0.07386, -0.06007, 0.06937),
    float3(0.04406, -0.08638, 0.07399),
    float3(-0.11370, -0.03495, 0.04330),
    float3(-0.08834, -0.09497, 0.02248),
    float3(0.04855, -0.00710, 0.12805),
    float3(-0.02270, -0.11380, 0.08368),
    float3(0.07306, 0.12783, 0.02559),
    float3(0.12877, 0.08568, 0.02218),
    float3(0.10549, 0.08724, 0.08941),
    float3(-0.01615, 0.16411, 0.04597),
    float3(-0.11619, -0.09725, 0.09591),
    float3(0.06361, 0.07121, 0.16182),
    float3(0.05087, -0.12223, 0.14574),
    float3(-0.17728, 0.07189, 0.07736),
    float3(-0.03936, -0.12599, 0.17127),
    float3(0.15961, -0.13267, 0.09085),
    float3(0.06683, 0.00822, 0.22758),
    float3(0.14898, -0.13501, 0.14611),
    float3(-0.24545, 0.00022, 0.08630),
    float3(0.10537, 0.06355, 0.24287),
    float3(0.04893, -0.18632, 0.20976),
    float3(0.08602, 0.21200, 0.19056),
    float3(0.22871, -0.06487, 0.20075),
    float3(-0.14086, -0.14953, 0.25184),
    float3(0.31787, -0.11263, 0.03725),
    float3(-0.25264, -0.16058, 0.18896),
    float3(-0.15215, 0.23174, 0.24378),
    float3(0.31181, 0.02992, 0.22344),
    float3(-0.28627, 0.27205, 0.06844),
    float3(-0.31201, 0.25856, 0.09960),
    float3(-0.24010, 0.31451, 0.17880),
    float3(0.02689, 0.34572, 0.28924),
    float3(0.34846, 0.29744, 0.10200),
    float3(0.31975, 0.02743, 0.36710),
    float3(0.32059, -0.23618, 0.31266),
    float3(-0.06987, 0.02048, 0.52032),
    float3(0.25030, -0.42558, 0.23064),
    float3(-0.12182, 0.35813, 0.41960),
    float3(-0.36906, -0.43460, 0.13259),
    float3(0.37690, -0.06966, 0.46971),
    float3(0.26430, 0.02474, 0.56865),
    float3(-0.30638, 0.43040, 0.37749),
    float3(0.39619, 0.43309, 0.32618),
    float3(-0.00607, -0.66250, 0.20711),
    float3(0.59330, 0.17529, 0.36285),
    float3(0.05382, -0.38111, 0.63287),
    float3(0.69023, -0.24893, 0.21527),
    float3(0.58486, 0.52693, 0.05395),
    float3(0.63331, -0.44140, 0.25788),
    float3(0.44792, -0.14168, 0.69533),
    float3(0.12040, -0.34790, 0.78260),
    float3(-0.47601, 0.51873, 0.54612),
    float3(0.69280, -0.58978, 0.11911),
    float3(-0.70686, -0.34269, 0.52463),
    float3(-0.24220, -0.87905, 0.33702)
};
float SsaoFencePassStable(float2 uv, float3 viewPos, float3 viewNrm, float2 noiseScale) {
    float3 rv = gNoise.Sample(gPointWrap, uv * noiseScale).xyz * 2.0 - 1.0;
    float3 t = normalize(rv - viewNrm * dot(rv, viewNrm));
    float3x3 tbn = float3x3(t, cross(viewNrm, t), viewNrm);
    float occ = 0.0;
    [unroll]
    for (int i = 0; i < 64; ++i) {
        float3 sp = viewPos + mul(kSsaoKernelFencePassStable[i], tbn) * 0.5;
        float4 pp = mul(gProj, float4(sp, 1.0));
        float2 suv = pp.xy / pp.w * float2(0.5, -0.5) + 0.5;
        float d = gLinearDepth.SampleLevel(gPointClamp, suv, 0);
        occ += (d <= sp.z - 0.02 ? 1.0 : 0.0) * smoothstep(0.0, 1.0, 0.75 / abs(viewPos.z - d));
    }
    return 1.0 - occ / 64.0;
}

static const float3 kSsaoKernelPixelPassStable[24] = {
    float3(0.06460, 0.07530, 0.01253),
    float3(-0.06112, -0.06865, 0.04320),
    float3(0.07501, -0.01438, 0.07386),
    float3(-0.00287, -0.08749, 0.07313),
    float3(-0.03028, 0.09429, 0.07628),
    float3(0.01729, -0.10480, 0.08976),
    float3(-0.08848, -0.07357, 0.10570),
    float3(0.01910, 0.01857, 0.17454),
    float3(-0.02313, 0.04884, 0.19256),
    float3(-0.12448, 0.04857, 0.18297),
    float3(-0.25098, -0.02212, 0.04674),
    float3(-0.06356, -0.28035, 0.03037),
    float3(0.05655, 0.30947, 0.08159),
    float3(-0.21414, -0.07312, 0.28520),
    float3(-0.15703, -0.01309, 0.37445),
    float3(0.15640, 0.20774, 0.36918),
    float3(-0.45298, -0.20677, 0.04534),
    float3(0.43818, 0.06652, 0.32832),
    float3(0.42553, -0.14381, 0.40716),
    float3(0.26325, -0.32756, 0.51418),
    float3(0.34743, 0.19188, 0.60671),
    float3(0.14761, -0.57025, 0.52502),
    float3(0.07924, -0.35836, 0.77360),
    float3(0.62859, -0.62935, 0.25944)
};
float SsaoPixelPassStable(float2 uv, float3 viewPos, float3 viewNrm, float2 noiseScale) {
    float3 rv = gNoise.Sample(gPointWrap, uv * noiseScale).xyz * 2.0 - 1.0;
    float3 t = normalize(rv - viewNrm * dot(rv, viewNrm));
    float3x3 tbn = float3x3(t, cross(viewNrm, t), viewNrm);
    float occ = 0.0;
    [unroll]
    for (int i = 0; i < 24; ++i) {
        float3 sp = viewPos + mul(kSsaoKernelPixelPassStable[i], tbn) * 0.5;
        float4 pp = mul(gProj, float4(sp, 1.0));
        float2 suv = pp.xy / pp.w * float2(0.5, -0.5) + 0.5;
        float d = gLinearDepth.SampleLevel(gPointClamp, suv, 0);
        occ += (d <= sp.z - 0.025 ? 1.0 : 0.0) * smoothstep(0.0, 1.0, 0.75 / abs(viewPos.z - d));
    }
    return 1.0 - occ / 24.0;
}

float3 KarisIslandPassSparse(float3 c) { return c / (1.0 + dot(c, float3(0.2126, 0.7152, 0.0722))); }
float3 DownIslandPassSparse(Texture2D src, SamplerState s, float2 uv, float2 texel) {
    float3 a = src.Sample(s, uv + texel * float2(-2, -2)).rgb, b = src.Sample(s, uv + texel * float2(0, -2)).rgb, c = src.Sample(s, uv + texel * float2(2, -2)).rgb;
    float3 d = src.Sample(s, uv + texel * float2(-1, -1)).rgb, e = src.Sample(s, uv + texel * float2(1, -1)).rgb;
    float3 f = src.Sample(s, uv + texel * float2(-2, 0)).rgb, g = src.Sample(s, uv).rgb, h = src.Sample(s, uv + texel * float2(2, 0)).rgb;
    float3 i = src.Sample(s, uv + texel * float2(-1, 1)).rgb, j = src.Sample(s, uv + texel * float2(1, 1)).rgb;
    float3 k = src.Sample(s, uv + texel * float2(-2, 2)).rgb, l = src.Sample(s, uv + texel * float2(0, 2)).rgb, m = src.Sample(s, uv + texel * float2(2, 2)).rgb;
    float3 g0 = KarisIslandPassSparse((a + b + f + g) * 0.25), g1 = KarisIslandPassSparse((b + c + g + h) * 0.25), g2 = KarisIslandPassSparse((f + g + k + l) * 0.25), g3 = KarisIslandPassSparse((g + h + l + m) * 0.25), g4 = KarisIslandPassSparse((d + e + i + j) * 0.25);
    return g0 * 0.125 + g1 * 0.125 + g2 * 0.125 + g3 * 0.125 + g4 * 0.5;
}
float3 UpIslandPassSparse(Texture2D src, SamplerState s, float2 uv, float2 texel, float radius) {
    float4 o = texel.xyxy * float4(1, 1, -1, 0) * radius;
    float3 sum = src.Sample(s, uv - o.xy).rgb + 2 * src.Sample(s, uv - o.wy).rgb + src.Sample(s, uv + o.zy).rgb;
    sum += 2 * src.Sample(s, uv - o.xw).rgb + 4 * src.Sample(s, uv).rgb + 2 * src.Sample(s, uv + o.xw).rgb;
    sum += src.Sample(s, uv - o.zy).rgb + 2 * src.Sample(s, uv + o.wy).rgb + src.Sample(s, uv + o.xy).rgb;
    return sum * 0.0625;
}

static const float3 kSsaoKernelSpanPass[24] = {
    float3(0.05263, 0.07202, 0.04521),
    float3(0.06317, 0.03385, 0.07196),
    float3(-0.06668, -0.06872, 0.04605),
    float3(-0.07481, 0.07294, 0.04574),
    float3(-0.06441, -0.09406, 0.05128),
    float3(0.01629, 0.04213, 0.13152),
    float3(-0.09086, -0.11497, 0.05422),
    float3(-0.05668, 0.09137, 0.14005),
    float3(-0.10167, -0.12013, 0.12342),
    float3(-0.11655, 0.15509, 0.11701),
    float3(-0.19947, 0.00241, 0.16084),
    float3(-0.06701, -0.22899, 0.16320),
    float3(0.17899, 0.23759, 0.13092),
    float3(-0.24484, 0.02784, 0.26799),
    float3(-0.02080, 0.27481, 0.29847),
    float3(0.29664, -0.28792, 0.18170),
    float3(0.18715, -0.30743, 0.34707),
    float3(0.24270, 0.20003, 0.45311),
    float3(0.13051, -0.05125, 0.58981),
    float3(0.48306, 0.10245, 0.44399),
    float3(-0.49466, -0.04352, 0.52825),
    float3(0.42400, 0.56422, 0.35285),
    float3(0.47731, -0.32833, 0.63051),
    float3(0.66926, -0.26600, 0.58296)
};
float SsaoSpanPass(float2 uv, float3 viewPos, float3 viewNrm, float2 noiseScale) {
    float3 rv = gNoise.Sample(gPointWrap, uv * noiseScale).xyz * 2.0 - 1.0;
    float3 t = normalize(rv - viewNrm * dot(rv, viewNrm));
    float3x3 tbn = float3x3(t, cross(viewNrm, t), viewNrm);
    float occ = 0.0;
    [unroll]
    for (int i = 0; i < 24; ++i) {
        float3 sp = viewPos + mul(kSsaoKernelSpanPass[i], tbn) * 1.0;
        float4 pp = mul(gProj, float4(sp, 1.0));
        float2 suv = pp.xy / pp.w * float2(0.5, -0.5) + 0.5;
        float d = gLinearDepth.SampleLevel(gPointClamp, suv, 0);
        occ += (d <= sp.z - 0.025 ? 1.0 : 0.0) * smoothstep(0.0, 1.0, 0.5 / abs(viewPos.z - d));
    }
    return 1.0 - occ / 24.0;
}

struct CellPassOut {
    float4 Albedo   : SV_Target0;
    float4 Normal   : SV_Target1;
    float4 Material : SV_Target2;
    float2 Velocity : SV_Target3;
};
float2 OctWrapCellPass(float2 v) { return (1.0 - abs(v.yx)) * float2(v.x >= 0 ? 1 : -1, v.y >= 0 ? 1 : -1); }
float2 OctEncodeCellPass(float3 n) {
    n /= (abs(n.x) + abs(n.y) + abs(n.z));
    n.xy = n.z >= 0 ? n.xy : OctWrapCellPass(n.xy);
    return n.xy * 0.5 + 0.5;
}
CellPassOut MainCellPass(float4 pos : SV_Position, float3 nrm : NORMAL, float2 uv : TEXCOORD0, float4 curClip : TEXCOORD1, float4 prevClip : TEXCOORD2) {
    CellPassOut o;
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(2.0, 1.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 0.98, albedo.a);
    o.Normal = float4(OctEncodeCellPass(n), saturate(gRoughnessScale * 1.1), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.25, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
    return o;
}

struct EntryPassOut {
    float4 Albedo   : SV_Target0;
    float4 Normal   : SV_Target1;
    float4 Material : SV_Target2;
    float2 Velocity : SV_Target3;
};
float2 OctWrapEntryPass(float2 v) { return (1.0 - abs(v.yx)) * float2(v.x >= 0 ? 1 : -1, v.y >= 0 ? 1 : -1); }
float2 OctEncodeEntryPass(float3 n) {
    n /= (abs(n.x) + abs(n.y) + abs(n.z));
    n.xy = n.z >= 0 ? n.xy : OctWrapEntryPass(n.xy);
    return n.xy * 0.5 + 0.5;
}
EntryPassOut MainEntryPass(float4 pos : SV_Position, float3 nrm : NORMAL, float2 uv : TEXCOORD0, float4 curClip : TEXCOORD1, float4 prevClip : TEXCOORD2) {
    EntryPassOut o;
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(2.0, 2.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 1.05, albedo.a);
    o.Normal = float4(OctEncodeEntryPass(n), saturate(gRoughnessScale * 1.0), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.25, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
    return o;
}

static const float3 kSsaoKernelHandlePass[32] = {
    float3(0.04318, 0.08242, 0.03664),
    float3(0.01864, -0.06368, 0.07599),
    float3(-0.01027, -0.05035, 0.08986),
    float3(-0.03241, 0.08070, 0.06389),
    float3(-0.07807, 0.03967, 0.07309),
    float3(0.03032, 0.10074, 0.06172),
    float3(0.10478, 0.05500, 0.05767),
    float3(-0.06108, -0.07201, 0.10748),
    float3(0.08717, 0.06907, 0.10975),
    float3(-0.07289, -0.14055, 0.06511),
    float3(0.06433, 0.15759, 0.07956),
    float3(0.11943, -0.10354, 0.13265),
    float3(-0.21519, 0.04104, 0.05780),
    float3(-0.08878, 0.01175, 0.23184),
    float3(-0.26680, 0.03405, 0.04224),
    float3(-0.13543, 0.25601, 0.06911),
    float3(-0.21888, -0.03445, 0.23776),
    float3(0.02550, -0.06709, 0.34665),
    float3(-0.33195, -0.11895, 0.15397),
    float3(-0.28668, 0.19143, 0.23515),
    float3(0.06580, -0.36693, 0.25484),
    float3(-0.26828, 0.03196, 0.40590),
    float3(0.46929, 0.16868, 0.16538),
    float3(0.15698, 0.50405, 0.20112),
    float3(0.48843, 0.32810, 0.14602),
    float3(-0.36097, -0.29685, 0.45077),
    float3(0.44572, -0.46617, 0.25661),
    float3(-0.03323, 0.15684, 0.72317),
    float3(0.58344, 0.36363, 0.38729),
    float3(0.13483, -0.70020, 0.44241),
    float3(-0.66308, -0.26654, 0.53216),
    float3(0.40492, -0.66312, 0.53725)
};
float SsaoHandlePass(float2 uv, float3 viewPos, float3 viewNrm, float2 noiseScale) {
    float3 rv = gNoise.Sample(gPointWrap, uv * noiseScale).xyz * 2.0 - 1.0;
    float3 t = normalize(rv - viewNrm * dot(rv, viewNrm));
    float3x3 tbn = float3x3(t, cross(viewNrm, t), viewNrm);
    float occ = 0.0;
    [unroll]
    for (int i = 0; i < 32; ++i) {
        float3 sp = viewPos + mul(kSsaoKernelHandlePass[i], tbn) * 0.4;
        float4 pp = mul(gProj, float4(sp, 1.0));
        float2 suv = pp.xy / pp.w * float2(0.5, -0.5) + 0.5;
        float d = gLinearDepth.SampleLevel(gPointClamp, suv, 0);
        occ += (d <= sp.z - 0.02 ? 1.0 : 0.0) * smoothstep(0.0, 1.0, 0.75 / abs(viewPos.z - d));
    }
    return 1.0 - occ / 32.0;
}

static const float2 kPoisson53E2[64] = {
    float2(0.16314, -0.83965), float2(0.51870, 0.34508), float2(0.28176, -0.07941),
    float2(0.53903, 0.29843), float2(-0.31779, 0.91884), float2(0.23494, 0.75060),
    float2(-0.14098, 0.98001), float2(-0.19387, -0.55712), float2(0.02873, 0.19354),
    float2(0.51320, 0.79438), float2(0.79350, -0.54694), float2(-0.73651, -0.48792),
    float2(0.38062, 0.79451), float2(-0.01988, 0.13697), float2(-0.35367, 0.33829),
    float2(0.20764, 0.03013), float2(-0.50622, 0.81987), float2(-0.21309, -0.73424),
    float2(0.40564, -0.26704), float2(-0.17273, 0.07738), float2(-0.01794, -0.72397),
    float2(-0.54967, -0.58614), float2(-0.02197, 0.08791), float2(0.92011, -0.32153),
    float2(0.86788, -0.10481), float2(-0.74936, 0.43502), float2(0.60649, 0.52764),
    float2(-0.29210, 0.23352), float2(-0.92790, -0.24761), float2(-0.12681, 0.36328),
    float2(0.71647, 0.34098), float2(-0.67957, -0.42518), float2(0.28112, 0.09333),
    float2(-0.01333, -0.83998), float2(0.25538, -0.58909), float2(-0.01984, -0.11291),
    float2(0.42724, -0.46442), float2(-0.58186, -0.72646), float2(-0.53275, -0.72001),
    float2(0.71507, -0.14505), float2(-0.43098, -0.39246), float2(0.23281, 0.52839),
    float2(0.53161, 0.19347), float2(-0.30332, 0.67066), float2(-0.51695, -0.80794),
    float2(0.75111, 0.60158), float2(-0.39334, -0.20618), float2(0.54227, -0.24104),
    float2(0.44553, 0.58170), float2(-0.46846, 0.00980), float2(-0.80841, 0.25836),
    float2(-0.16901, -0.72035), float2(0.18800, 0.15514), float2(0.22151, 0.02205),
    float2(0.38878, 0.17866), float2(-0.00687, 0.88968), float2(-0.31368, 0.28755),
    float2(-0.10984, 0.92555), float2(-0.63667, 0.73869), float2(0.72844, 0.31094),
    float2(0.36542, 0.39267), float2(-0.90486, 0.34672), float2(0.88119, 0.24900),
    float2(-0.05030, -0.88648)
};

struct PixelPassMtOut {
    float4 Albedo   : SV_Target0;
    float4 Normal   : SV_Target1;
    float4 Material : SV_Target2;
    float2 Velocity : SV_Target3;
};
float2 OctWrapPixelPassMt(float2 v) { return (1.0 - abs(v.yx)) * float2(v.x >= 0 ? 1 : -1, v.y >= 0 ? 1 : -1); }
float2 OctEncodePixelPassMt(float3 n) {
    n /= (abs(n.x) + abs(n.y) + abs(n.z));
    n.xy = n.z >= 0 ? n.xy : OctWrapPixelPassMt(n.xy);
    return n.xy * 0.5 + 0.5;
}
PixelPassMtOut MainPixelPassMt(float4 pos : SV_Position, float3 nrm : NORMAL, float2 uv : TEXCOORD0, float4 curClip : TEXCOORD1, float4 prevClip : TEXCOORD2) {
    PixelPassMtOut o;
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(1.0, 2.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 0.98, albedo.a);
    o.Normal = float4(OctEncodePixelPassMt(n), saturate(gRoughnessScale * 0.9), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.25, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
    return o;
}

float3 AcesEpochPassEx(float3 x) { return saturate((x * (2.588 * x + 0.033)) / (x * (2.405 * x + 0.622) + 0.136)); }
float3 HableEpochPassEx(float3 x) {
    const float A = 0.151, B = 0.548, C = 0.095, D = 0.211, E = 0.017, F = 0.293;
    return ((x * (A * x + C * B) + D * E) / (x * (A * x + B) + D * F)) - E / F;
}
float3 TonemapEpochPassEx(float3 hdr, float exposure, Texture3D lut, SamplerState s) {
    float3 c = hdr * exposure;
    c = lerp(AcesEpochPassEx(c), HableEpochPassEx(c) / HableEpochPassEx(float3(10.02, 11.22, 10.02)), 0.36);
    c = pow(c, 1.0 / 2.2);
    return lut.Sample(s, c * (31.0 / 32.0) + 0.5 / 32.0).rgb;
}

float3 AcesReplicaPass(float3 x) { return saturate((x * (2.362 * x + 0.014)) / (x * (2.496 * x + 0.555) + 0.127)); }
float3 HableReplicaPass(float3 x) {
    const float A = 0.135, B = 0.501, C = 0.120, D = 0.218, E = 0.029, F = 0.293;
    return ((x * (A * x + C * B) + D * E) / (x * (A * x + B) + D * F)) - E / F;
}
float3 TonemapReplicaPass(float3 hdr, float exposure, Texture3D lut, SamplerState s) {
    float3 c = hdr * exposure;
    c = lerp(AcesReplicaPass(c), HableReplicaPass(c) / HableReplicaPass(float3(10.82, 11.13, 11.94)), 0.27);
    c = pow(c, 1.0 / 2.2);
    return lut.Sample(s, c * (31.0 / 32.0) + 0.5 / 32.0).rgb;
}

static const float2 kPoissonE413[24] = {
    float2(0.44702, 0.67217), float2(-0.28499, -0.29185), float2(0.28314, 0.75380),
    float2(-0.76329, 0.53568), float2(0.68421, -0.53724), float2(0.25836, -0.16246),
    float2(0.91426, -0.29517), float2(-0.24928, -0.01971), float2(0.46156, 0.54412),
    float2(0.41948, 0.27424), float2(0.37561, -0.78957), float2(0.24404, -0.75733),
    float2(0.77041, 0.34851), float2(0.25091, 0.74273), float2(-0.34588, -0.73286),
    float2(0.10951, -0.15217), float2(-0.11476, 0.66332), float2(0.03163, -0.42529),
    float2(-0.21827, -0.49914), float2(0.31958, 0.45278), float2(0.31759, 0.34246),
    float2(0.12586, -0.59830), float2(0.25902, 0.17424), float2(-0.04725, -0.99382)
};

struct LanePassExOut {
    float4 Albedo   : SV_Target0;
    float4 Normal   : SV_Target1;
    float4 Material : SV_Target2;
    float2 Velocity : SV_Target3;
};
float2 OctWrapLanePassEx(float2 v) { return (1.0 - abs(v.yx)) * float2(v.x >= 0 ? 1 : -1, v.y >= 0 ? 1 : -1); }
float2 OctEncodeLanePassEx(float3 n) {
    n /= (abs(n.x) + abs(n.y) + abs(n.z));
    n.xy = n.z >= 0 ? n.xy : OctWrapLanePassEx(n.xy);
    return n.xy * 0.5 + 0.5;
}
LanePassExOut MainLanePassEx(float4 pos : SV_Position, float3 nrm : NORMAL, float2 uv : TEXCOORD0, float4 curClip : TEXCOORD1, float4 prevClip : TEXCOORD2) {
    LanePassExOut o;
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(2.0, 1.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 0.98, albedo.a);
    o.Normal = float4(OctEncodeLanePassEx(n), saturate(gRoughnessScale * 0.9), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.25, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
    return o;
}

static const float3 kSsaoKernelShardPass[24] = {
    float3(-0.07690, 0.06105, 0.01897),
    float3(-0.05882, -0.02746, 0.07811),
    float3(0.06556, 0.05727, 0.06092),
    float3(0.06181, 0.02213, 0.09328),
    float3(0.10695, 0.02290, 0.06051),
    float3(-0.00855, 0.08372, 0.11071),
    float3(-0.12909, 0.06273, 0.06177),
    float3(-0.08825, 0.03810, 0.14811),
    float3(-0.09501, -0.13556, 0.11224),
    float3(0.15191, -0.05715, 0.15808),
    float3(0.22491, 0.05049, 0.11193),
    float3(0.16376, 0.01930, 0.23742),
    float3(0.08722, 0.16421, 0.26655),
    float3(-0.24686, -0.05687, 0.26147),
    float3(-0.29787, 0.25906, 0.09592),
    float3(0.29383, 0.16063, 0.30294),
    float3(0.24467, -0.31175, 0.30487),
    float3(-0.16564, -0.00694, 0.52606),
    float3(0.45574, 0.32856, 0.22779),
    float3(-0.52447, 0.34881, 0.21033),
    float3(-0.29060, 0.62484, 0.22527),
    float3(-0.06436, -0.51981, 0.59015),
    float3(0.68297, -0.20471, 0.47414),
    float3(0.32398, -0.31014, 0.81078)
};
float SsaoShardPass(float2 uv, float3 viewPos, float3 viewNrm, float2 noiseScale) {
    float3 rv = gNoise.Sample(gPointWrap, uv * noiseScale).xyz * 2.0 - 1.0;
    float3 t = normalize(rv - viewNrm * dot(rv, viewNrm));
    float3x3 tbn = float3x3(t, cross(viewNrm, t), viewNrm);
    float occ = 0.0;
    [unroll]
    for (int i = 0; i < 24; ++i) {
        float3 sp = viewPos + mul(kSsaoKernelShardPass[i], tbn) * 0.75;
        float4 pp = mul(gProj, float4(sp, 1.0));
        float2 suv = pp.xy / pp.w * float2(0.5, -0.5) + 0.5;
        float d = gLinearDepth.SampleLevel(gPointClamp, suv, 0);
        occ += (d <= sp.z - 0.04 ? 1.0 : 0.0) * smoothstep(0.0, 1.0, 0.75 / abs(viewPos.z - d));
    }
    return 1.0 - occ / 24.0;
}

struct GlyphPassOut {
    float4 Albedo   : SV_Target0;
    float4 Normal   : SV_Target1;
    float4 Material : SV_Target2;
    float2 Velocity : SV_Target3;
};
float2 OctWrapGlyphPass(float2 v) { return (1.0 - abs(v.yx)) * float2(v.x >= 0 ? 1 : -1, v.y >= 0 ? 1 : -1); }
float2 OctEncodeGlyphPass(float3 n) {
    n /= (abs(n.x) + abs(n.y) + abs(n.z));
    n.xy = n.z >= 0 ? n.xy : OctWrapGlyphPass(n.xy);
    return n.xy * 0.5 + 0.5;
}
GlyphPassOut MainGlyphPass(float4 pos : SV_Position, float3 nrm : NORMAL, float2 uv : TEXCOORD0, float4 curClip : TEXCOORD1, float4 prevClip : TEXCOORD2) {
    GlyphPassOut o;
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(1.0, 1.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 1.05, albedo.a);
    o.Normal = float4(OctEncodeGlyphPass(n), saturate(gRoughnessScale * 0.9), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.0, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
    return o;
}

float3 AcesPacketPass(float3 x) { return saturate((x * (2.430 * x + 0.031)) / (x * (2.324 * x + 0.629) + 0.127)); }
float3 HablePacketPass(float3 x) {
    const float A = 0.123, B = 0.485, C = 0.117, D = 0.197, E = 0.016, F = 0.318;
    return ((x * (A * x + C * B) + D * E) / (x * (A * x + B) + D * F)) - E / F;
}
float3 TonemapPacketPass(float3 hdr, float exposure, Texture3D lut, SamplerState s) {
    float3 c = hdr * exposure;
    c = lerp(AcesPacketPass(c), HablePacketPass(c) / HablePacketPass(float3(10.74, 11.62, 11.62)), 0.05);
    c = pow(c, 1.0 / 2.2);
    return lut.Sample(s, c * (31.0 / 32.0) + 0.5 / 32.0).rgb;
}

float3 KarisNodePassSparse(float3 c) { return c / (1.0 + dot(c, float3(0.2126, 0.7152, 0.0722))); }
float3 DownNodePassSparse(Texture2D src, SamplerState s, float2 uv, float2 texel) {
    float3 a = src.Sample(s, uv + texel * float2(-2, -2)).rgb, b = src.Sample(s, uv + texel * float2(0, -2)).rgb, c = src.Sample(s, uv + texel * float2(2, -2)).rgb;
    float3 d = src.Sample(s, uv + texel * float2(-1, -1)).rgb, e = src.Sample(s, uv + texel * float2(1, -1)).rgb;
    float3 f = src.Sample(s, uv + texel * float2(-2, 0)).rgb, g = src.Sample(s, uv).rgb, h = src.Sample(s, uv + texel * float2(2, 0)).rgb;
    float3 i = src.Sample(s, uv + texel * float2(-1, 1)).rgb, j = src.Sample(s, uv + texel * float2(1, 1)).rgb;
    float3 k = src.Sample(s, uv + texel * float2(-2, 2)).rgb, l = src.Sample(s, uv + texel * float2(0, 2)).rgb, m = src.Sample(s, uv + texel * float2(2, 2)).rgb;
    float3 g0 = KarisNodePassSparse((a + b + f + g) * 0.25), g1 = KarisNodePassSparse((b + c + g + h) * 0.25), g2 = KarisNodePassSparse((f + g + k + l) * 0.25), g3 = KarisNodePassSparse((g + h + l + m) * 0.25), g4 = KarisNodePassSparse((d + e + i + j) * 0.25);
    return g0 * 0.125 + g1 * 0.125 + g2 * 0.125 + g3 * 0.125 + g4 * 0.5;
}
float3 UpNodePassSparse(Texture2D src, SamplerState s, float2 uv, float2 texel, float radius) {
    float4 o = texel.xyxy * float4(1, 1, -1, 0) * radius;
    float3 sum = src.Sample(s, uv - o.xy).rgb + 2 * src.Sample(s, uv - o.wy).rgb + src.Sample(s, uv + o.zy).rgb;
    sum += 2 * src.Sample(s, uv - o.xw).rgb + 4 * src.Sample(s, uv).rgb + 2 * src.Sample(s, uv + o.xw).rgb;
    sum += src.Sample(s, uv - o.zy).rgb + 2 * src.Sample(s, uv + o.wy).rgb + src.Sample(s, uv + o.xy).rgb;
    return sum * (1.0 / 16.0);
}

