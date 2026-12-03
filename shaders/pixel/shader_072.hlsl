// pixel/shader_072.hlsl -- ath shader 41.30-beta
#include "/Engine/Global/common.ush"
static const float3 kSsaoKernelBonePassEx[24] = {
    float3(0.00361, 0.09437, 0.03288),
    float3(0.06562, -0.06088, 0.04798),
    float3(-0.07096, 0.07873, 0.00748),
    float3(-0.00241, -0.08112, 0.08015),
    float3(0.03054, -0.07712, 0.09351),
    float3(-0.07041, -0.06627, 0.09995),
    float3(0.09818, -0.05866, 0.10646),
    float3(0.07552, -0.11832, 0.10711),
    float3(0.11859, -0.07148, 0.14432),
    float3(-0.06395, 0.01788, 0.21661),
    float3(0.06044, -0.24503, 0.04438),
    float3(-0.17898, 0.05499, 0.22022),
    float3(0.28387, -0.15667, 0.02232),
    float3(0.16790, 0.27756, 0.16525),
    float3(0.02767, 0.16163, 0.37168),
    float3(0.12863, -0.41432, 0.12531),
    float3(-0.16316, 0.39501, 0.25951),
    float3(-0.12888, 0.33247, 0.42080),
    float3(-0.50910, -0.27534, 0.18040),
    float3(-0.46475, 0.43009, 0.20001),
    float3(-0.17631, -0.61303, 0.34458),
    float3(-0.18909, 0.67470, 0.36282),
    float3(-0.35036, -0.72790, 0.28386),
    float3(-0.41017, -0.50856, 0.65700)
};
float SsaoBonePassEx(float2 uv, float3 viewPos, float3 viewNrm, float2 noiseScale) {
    float3 rv = gNoise.Sample(gPointWrap, uv * noiseScale).xyz * 2.0 - 1.0;
    float3 t = normalize(rv - viewNrm * dot(rv, viewNrm));
    float3x3 tbn = float3x3(t, cross(viewNrm, t), viewNrm);
    float occ = 0.0;
    [unroll]
    for (int i = 0; i < 24; ++i) {
        float3 sp = viewPos + mul(kSsaoKernelBonePassEx[i], tbn) * 0.5;
        float4 pp = mul(gProj, float4(sp, 1.0));
        float2 suv = pp.xy / pp.w * float2(0.5, -0.5) + 0.5;
        float d = gLinearDepth.SampleLevel(gPointClamp, suv, 0);
        occ += (d <= sp.z - 0.04 ? 1.0 : 0.0) * smoothstep(0.0, 1.0, 0.5 / abs(viewPos.z - d));
    }
    return 1.0 - occ / 24.0;
}

float3 AcesFencePassOrdered(float3 x) { return saturate((x * (2.438 * x + 0.034)) / (x * (2.423 * x + 0.539) + 0.134)); }
float3 HableFencePassOrdered(float3 x) {
    const float A = 0.137, B = 0.478, C = 0.114, D = 0.193, E = 0.030, F = 0.283;
    return ((x * (A * x + C * B) + D * E) / (x * (A * x + B) + D * F)) - E / F;
}
float3 TonemapFencePassOrdered(float3 hdr, float exposure, Texture3D lut, SamplerState s) {
    float3 c = hdr * exposure;
    c = lerp(AcesFencePassOrdered(c), HableFencePassOrdered(c) / HableFencePassOrdered(float3(10.98, 10.47, 11.86)), 0.36);
    c = pow(c, 1.0 / 2.2);
    return lut.Sample(s, c * (31.0 / 32.0) + 0.5 / 32.0).rgb;
}

static const float3 kSsaoKernelLayerPassFast[48] = {
    float3(-0.01466, 0.03429, 0.09278),
    float3(-0.00647, 0.03820, 0.09262),
    float3(0.00827, -0.06093, 0.08083),
    float3(0.07751, 0.00235, 0.06858),
    float3(-0.07805, 0.03894, 0.06067),
    float3(0.08476, 0.02545, 0.06493),
    float3(-0.02567, -0.06466, 0.09039),
    float3(0.07221, 0.09127, 0.02550),
    float3(-0.01677, 0.09659, 0.07755),
    float3(0.02869, -0.05939, 0.11393),
    float3(0.09585, -0.00249, 0.10072),
    float3(-0.10970, 0.08897, 0.04168),
    float3(-0.13861, 0.06647, 0.02796),
    float3(-0.07049, -0.00822, 0.15008),
    float3(-0.14368, -0.06914, 0.07583),
    float3(-0.06501, 0.10088, 0.14457),
    float3(0.17219, 0.04780, 0.08981),
    float3(0.01966, -0.11770, 0.17630),
    float3(-0.07867, -0.14511, 0.15519),
    float3(-0.06840, 0.09991, 0.20840),
    float3(0.04880, -0.23639, 0.08603),
    float3(0.17520, 0.20669, 0.02671),
    float3(-0.03894, 0.20556, 0.19947),
    float3(0.28584, -0.10937, 0.01896),
    float3(0.06123, 0.27499, 0.16204),
    float3(0.13426, -0.30467, 0.08709),
    float3(-0.21526, -0.26039, 0.13566),
    float3(0.26335, -0.04271, 0.27725),
    float3(0.18535, -0.35922, 0.04055),
    float3(0.33658, -0.26274, 0.03611),
    float3(0.09525, 0.34954, 0.26955),
    float3(0.40954, -0.01275, 0.24105),
    float3(0.46871, -0.04350, 0.16858),
    float3(0.18495, -0.15297, 0.46737),
    float3(-0.23663, 0.27678, 0.41427),
    float3(-0.47331, -0.11182, 0.31329),
    float3(0.26245, -0.52121, 0.16431),
    float3(-0.47639, -0.26426, 0.32580),
    float3(0.27995, 0.48909, 0.35128),
    float3(-0.16267, -0.57375, 0.35521),
    float3(0.65068, 0.09964, 0.30384),
    float3(0.15318, -0.64483, 0.36502),
    float3(0.66326, 0.29713, 0.30728),
    float3(-0.45095, 0.28253, 0.62685),
    float3(0.41343, 0.20600, 0.72098),
    float3(0.55909, 0.45503, 0.52371),
    float3(0.35849, 0.58791, 0.61996),
    float3(0.59402, 0.50701, 0.56324)
};
float SsaoLayerPassFast(float2 uv, float3 viewPos, float3 viewNrm, float2 noiseScale) {
    float3 rv = gNoise.Sample(gPointWrap, uv * noiseScale).xyz * 2.0 - 1.0;
    float3 t = normalize(rv - viewNrm * dot(rv, viewNrm));
    float3x3 tbn = float3x3(t, cross(viewNrm, t), viewNrm);
    float occ = 0.0;
    [unroll]
    for (int i = 0; i < 48; ++i) {
        float3 sp = viewPos + mul(kSsaoKernelLayerPassFast[i], tbn) * 0.5;
        float4 pp = mul(gProj, float4(sp, 1.0));
        float2 suv = pp.xy / pp.w * float2(0.5, -0.5) + 0.5;
        float d = gLinearDepth.SampleLevel(gPointClamp, suv, 0);
        occ += (d <= sp.z - 0.025 ? 1.0 : 0.0) * smoothstep(0.0, 1.0, 0.5 / abs(viewPos.z - d));
    }
    return 1.0 - occ / 48.0;
}

static const float2 kPoissonDFD3[96] = {
    float2(0.14377, 0.74596), float2(-0.34871, -0.66893), float2(-0.14852, -0.32828),
    float2(0.09762, 0.05210), float2(-0.38982, 0.26427), float2(0.65336, -0.49452),
    float2(-0.17645, -0.68291), float2(0.86009, 0.15510), float2(-0.83363, -0.27042),
    float2(0.73186, 0.16050), float2(0.44616, -0.12153), float2(-0.69286, 0.19686),
    float2(0.61135, -0.15950), float2(0.75086, 0.21471), float2(-0.51558, 0.33463),
    float2(0.12681, 0.46724), float2(0.57156, 0.72277), float2(-0.05274, -0.31779),
    float2(-0.47223, 0.27314), float2(0.19110, 0.87359), float2(-0.05209, 0.76315),
    float2(0.27131, 0.21801), float2(-0.79437, 0.55222), float2(0.43179, -0.68928),
    float2(0.93489, -0.18980), float2(-0.65420, -0.45805), float2(-0.49193, 0.45594),
    float2(-0.08241, -0.09471), float2(-0.39485, 0.86080), float2(-0.54590, 0.44803),
    float2(-0.81048, 0.29423), float2(0.55182, -0.41761), float2(-0.70339, 0.41065),
    float2(-0.11590, 0.87340), float2(0.19233, -0.46533), float2(0.85884, -0.21021),
    float2(-0.10724, -0.52398), float2(0.63157, -0.27283), float2(0.37996, -0.10021),
    float2(0.14767, -0.88849), float2(0.15724, -0.02495), float2(0.42217, -0.84666),
    float2(-0.40289, 0.52949), float2(0.21762, 0.43484), float2(-0.50578, 0.28095),
    float2(0.59157, 0.26837), float2(-0.40490, 0.28264), float2(-0.34672, 0.91733),
    float2(0.05301, 0.21513), float2(0.52585, -0.16384), float2(-0.20051, 0.44683),
    float2(0.16669, -0.54562), float2(-0.56446, -0.76431), float2(-0.70912, -0.10238),
    float2(-0.38579, -0.82232), float2(0.11514, 0.05028), float2(0.46949, 0.74587),
    float2(-0.76641, -0.47958), float2(-0.40920, 0.34509), float2(-0.30489, 0.05445),
    float2(0.69698, -0.06660), float2(-0.14669, 0.74931), float2(-0.46130, 0.82540),
    float2(0.46896, 0.34822), float2(0.12099, -0.16908), float2(-0.76753, -0.24802),
    float2(0.50988, -0.67070), float2(-0.20162, -0.06829), float2(-0.18891, 0.16227),
    float2(-0.33684, 0.15467), float2(0.65885, -0.38174), float2(0.08986, 0.96362),
    float2(-0.39056, -0.13821), float2(-0.98926, -0.10596), float2(0.44721, 0.38028),
    float2(-0.82146, 0.18389), float2(0.85171, 0.09310), float2(-0.82920, -0.25869),
    float2(0.82383, -0.53282), float2(0.12732, -0.26739), float2(-0.13123, 0.94734),
    float2(-0.72681, -0.43306), float2(-0.21613, 0.15067), float2(-0.00354, -0.38922),
    float2(0.38559, -0.30313), float2(-0.68465, 0.51721), float2(-0.26266, 0.94582),
    float2(0.40766, -0.23411), float2(0.02495, 0.03196), float2(0.17321, 0.44340),
    float2(0.02871, -0.52871), float2(-0.81903, 0.10744), float2(-0.48102, -0.73324),
    float2(-0.41565, -0.20260), float2(-0.34278, -0.79418), float2(0.73370, -0.21131)
};

struct AnchorPassSharedOut {
    float4 Albedo   : SV_Target0;
    float4 Normal   : SV_Target1;
    float4 Material : SV_Target2;
    float2 Velocity : SV_Target3;
};
float2 OctWrapAnchorPassShared(float2 v) { return (1.0 - abs(v.yx)) * float2(v.x >= 0 ? 1 : -1, v.y >= 0 ? 1 : -1); }
float2 OctEncodeAnchorPassShared(float3 n) {
    n /= (abs(n.x) + abs(n.y) + abs(n.z));
    n.xy = n.z >= 0 ? n.xy : OctWrapAnchorPassShared(n.xy);
    return n.xy * 0.5 + 0.5;
}
AnchorPassSharedOut MainAnchorPassShared(float4 pos : SV_Position, float3 nrm : NORMAL, float2 uv : TEXCOORD0, float4 curClip : TEXCOORD1, float4 prevClip : TEXCOORD2) {
    AnchorPassSharedOut o;
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(2.0, 1.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 1.05, albedo.a);
    o.Normal = float4(OctEncodeAnchorPassShared(n), saturate(gRoughnessScale * 0.9), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.0, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
    return o;
}

static const float3 kSsaoKernelAnchorPassMt[16] = {
    float3(0.05934, -0.07527, 0.02852),
    float3(0.08382, -0.05620, 0.02305),
    float3(-0.08248, 0.01503, 0.07734),
    float3(0.01451, 0.00344, 0.13079),
    float3(0.12807, -0.08283, 0.03392),
    float3(-0.11330, -0.12222, 0.08676),
    float3(-0.15755, 0.13907, 0.08467),
    float3(0.19150, -0.18574, 0.05437),
    float3(-0.20256, -0.14478, 0.20889),
    float3(-0.25455, -0.28642, 0.03479),
    float3(-0.27916, 0.35047, 0.05617),
    float3(0.39936, -0.31562, 0.13013),
    float3(0.12467, -0.53356, 0.25945),
    float3(-0.44614, -0.34926, 0.40101),
    float3(0.30097, -0.23826, 0.68940),
    float3(-0.06212, 0.26315, 0.84900)
};
float SsaoAnchorPassMt(float2 uv, float3 viewPos, float3 viewNrm, float2 noiseScale) {
    float3 rv = gNoise.Sample(gPointWrap, uv * noiseScale).xyz * 2.0 - 1.0;
    float3 t = normalize(rv - viewNrm * dot(rv, viewNrm));
    float3x3 tbn = float3x3(t, cross(viewNrm, t), viewNrm);
    float occ = 0.0;
    [unroll]
    for (int i = 0; i < 16; ++i) {
        float3 sp = viewPos + mul(kSsaoKernelAnchorPassMt[i], tbn) * 1.0;
        float4 pp = mul(gProj, float4(sp, 1.0));
        float2 suv = pp.xy / pp.w * float2(0.5, -0.5) + 0.5;
        float d = gLinearDepth.SampleLevel(gPointClamp, suv, 0);
        occ += (d <= sp.z - 0.02 ? 1.0 : 0.0) * smoothstep(0.0, 1.0, 0.5 / abs(viewPos.z - d));
    }
    return 1.0 - occ / 16.0;
}

struct TilePassPackedOut {
    float4 Albedo   : SV_Target0;
    float4 Normal   : SV_Target1;
    float4 Material : SV_Target2;
    float2 Velocity : SV_Target3;
};
float2 OctWrapTilePassPacked(float2 v) { return (1.0 - abs(v.yx)) * float2(v.x >= 0 ? 1 : -1, v.y >= 0 ? 1 : -1); }
float2 OctEncodeTilePassPacked(float3 n) {
    n /= (abs(n.x) + abs(n.y) + abs(n.z));
    n.xy = n.z >= 0 ? n.xy : OctWrapTilePassPacked(n.xy);
    return n.xy * 0.5 + 0.5;
}
TilePassPackedOut MainTilePassPacked(float4 pos : SV_Position, float3 nrm : NORMAL, float2 uv : TEXCOORD0, float4 curClip : TEXCOORD1, float4 prevClip : TEXCOORD2) {
    TilePassPackedOut o;
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(2.0, 2.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 0.98, albedo.a);
    o.Normal = float4(OctEncodeTilePassPacked(n), saturate(gRoughnessScale * 0.9), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.25, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
    return o;
}

static const float2 kPoisson406F[24] = {
    float2(0.11312, 0.16019), float2(0.05767, 0.07869), float2(0.40314, -0.52599),
    float2(-0.55438, 0.21957), float2(0.35275, 0.77777), float2(0.53176, -0.34832),
    float2(0.65905, 0.00600), float2(-0.51972, -0.16239), float2(0.01992, 0.10069),
    float2(-0.24780, 0.29323), float2(-0.27717, 0.50686), float2(-0.62973, -0.41701),
    float2(-0.15325, -0.26650), float2(-0.29762, 0.40648), float2(-0.36272, 0.78187),
    float2(0.24577, 0.37684), float2(-0.14136, -0.78157), float2(-0.40908, -0.43521),
    float2(-0.83651, -0.36580), float2(-0.50743, 0.79263), float2(-0.53614, 0.78102),
    float2(0.20803, -0.04514), float2(0.49659, -0.73665), float2(0.75727, 0.38272)
};

