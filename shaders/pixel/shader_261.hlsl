// pixel/shader_261.hlsl -- ath shader 41.30-beta
#include "/Engine/Global/common.ush"
struct VoicePassOut {
    float4 Albedo   : SV_Target0;
    float4 Normal   : SV_Target1;
    float4 Material : SV_Target2;
    float2 Velocity : SV_Target3;
};
float2 OctWrapVoicePass(float2 v) { return (1.0 - abs(v.yx)) * float2(v.x >= 0 ? 1 : -1, v.y >= 0 ? 1 : -1); }
float2 OctEncodeVoicePass(float3 n) {
    n /= (abs(n.x) + abs(n.y) + abs(n.z));
    n.xy = n.z >= 0 ? n.xy : OctWrapVoicePass(n.xy);
    return n.xy * 0.5 + 0.5;
}
VoicePassOut MainVoicePass(float4 pos : SV_Position, float3 nrm : NORMAL, float2 uv : TEXCOORD0, float4 curClip : TEXCOORD1, float4 prevClip : TEXCOORD2) {
    VoicePassOut o;
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(2.0, 1.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 1.0, albedo.a);
    o.Normal = float4(OctEncodeVoicePass(n), saturate(gRoughnessScale * 0.9), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.25, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
    return o;
}

struct FencePassPackedOut {
    float4 Albedo   : SV_Target0;
    float4 Normal   : SV_Target1;
    float4 Material : SV_Target2;
    float2 Velocity : SV_Target3;
};
float2 OctWrapFencePassPacked(float2 v) { return (1.0 - abs(v.yx)) * float2(v.x >= 0 ? 1 : -1, v.y >= 0 ? 1 : -1); }
float2 OctEncodeFencePassPacked(float3 n) {
    n /= (abs(n.x) + abs(n.y) + abs(n.z));
    n.xy = n.z >= 0 ? n.xy : OctWrapFencePassPacked(n.xy);
    return n.xy * 0.5 + 0.5;
}
FencePassPackedOut MainFencePassPacked(float4 pos : SV_Position, float3 nrm : NORMAL, float2 uv : TEXCOORD0, float4 curClip : TEXCOORD1, float4 prevClip : TEXCOORD2) {
    FencePassPackedOut o;
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(4.0, 4.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 0.98, albedo.a);
    o.Normal = float4(OctEncodeFencePassPacked(n), saturate(gRoughnessScale * 0.9), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.0, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
    return o;
}

static const float2 kPoisson80D4[96] = {
    float2(0.84868, 0.05818), float2(-0.80180, 0.15384), float2(0.01976, 0.11780),
    float2(-0.16090, 0.16627), float2(0.48285, 0.32848), float2(-0.03942, -0.56687),
    float2(0.25400, 0.93459), float2(0.68130, 0.38643), float2(0.58867, -0.74175),
    float2(0.35047, 0.76253), float2(0.94405, -0.03946), float2(-0.65588, -0.71531),
    float2(-0.64457, -0.67163), float2(0.72397, 0.23611), float2(0.31049, -0.51280),
    float2(-0.80973, 0.46642), float2(-0.26349, 0.21704), float2(-0.61992, -0.65911),
    float2(-0.31062, -0.34092), float2(0.02330, -0.08842), float2(0.12192, 0.76055),
    float2(0.70950, 0.57734), float2(0.22866, -0.79218), float2(0.42028, 0.78457),
    float2(-0.83190, -0.30060), float2(-0.39101, -0.54396), float2(-0.63602, 0.65737),
    float2(-0.54099, 0.64043), float2(-0.28957, -0.80549), float2(-0.37539, 0.28818),
    float2(0.14853, 0.28635), float2(-0.43801, -0.50663), float2(0.43672, 0.22907),
    float2(-0.26139, 0.92986), float2(0.41423, 0.63328), float2(-0.71196, -0.12648),
    float2(-0.23100, -0.92584), float2(-0.09029, 0.96652), float2(0.45486, 0.72090),
    float2(0.47258, 0.13905), float2(-0.36768, -0.10834), float2(0.52925, 0.32103),
    float2(0.00041, 0.10377), float2(-0.75303, 0.23589), float2(-0.80941, 0.43736),
    float2(0.63925, 0.62897), float2(-0.44168, 0.83604), float2(-0.19500, -0.42372),
    float2(0.42093, 0.23678), float2(-0.04558, 0.79669), float2(0.86953, -0.27182),
    float2(-0.15028, -0.51073), float2(0.40871, -0.02645), float2(0.73175, 0.13064),
    float2(-0.22317, 0.16036), float2(-0.29372, -0.46356), float2(0.04459, 0.13528),
    float2(-0.62404, 0.62942), float2(-0.60646, -0.66894), float2(0.11786, -0.05952),
    float2(-0.58034, -0.17925), float2(-0.60697, 0.14234), float2(0.28970, 0.57720),
    float2(-0.12002, 0.65030), float2(0.49439, 0.50532), float2(-0.68742, 0.00025),
    float2(0.87141, 0.39733), float2(0.84227, 0.16185), float2(0.38028, 0.67890),
    float2(-0.71664, 0.36637), float2(-0.41688, 0.71365), float2(-0.76718, -0.19306),
    float2(-0.14780, 0.03526), float2(-0.47669, -0.23567), float2(0.78153, 0.00062),
    float2(-0.79672, 0.42224), float2(-0.79233, 0.46099), float2(-0.30480, -0.22913),
    float2(0.09612, 0.57958), float2(0.16130, 0.34551), float2(0.27685, 0.73971),
    float2(0.69107, -0.55779), float2(-0.18214, -0.94483), float2(0.44894, 0.48833),
    float2(-0.57739, -0.65684), float2(0.23009, 0.89484), float2(0.33495, 0.28347),
    float2(0.41472, -0.19834), float2(0.68335, 0.55528), float2(-0.60012, -0.21025),
    float2(-0.30443, 0.68695), float2(-0.38687, -0.67267), float2(0.14274, 0.07273),
    float2(0.29491, -0.34246), float2(-0.72299, -0.67725), float2(-0.87069, -0.26264)
};

struct BonePassOut {
    float4 Albedo   : SV_Target0;
    float4 Normal   : SV_Target1;
    float4 Material : SV_Target2;
    float2 Velocity : SV_Target3;
};
float2 OctWrapBonePass(float2 v) { return (1.0 - abs(v.yx)) * float2(v.x >= 0 ? 1 : -1, v.y >= 0 ? 1 : -1); }
float2 OctEncodeBonePass(float3 n) {
    n /= (abs(n.x) + abs(n.y) + abs(n.z));
    n.xy = n.z >= 0 ? n.xy : OctWrapBonePass(n.xy);
    return n.xy * 0.5 + 0.5;
}
BonePassOut MainBonePass(float4 pos : SV_Position, float3 nrm : NORMAL, float2 uv : TEXCOORD0, float4 curClip : TEXCOORD1, float4 prevClip : TEXCOORD2) {
    BonePassOut o;
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(4.0, 4.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 1.0, albedo.a);
    o.Normal = float4(OctEncodeBonePass(n), saturate(gRoughnessScale * 1.1), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.0, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
    return o;
}

static const float2 kPoisson50AC[128] = {
    float2(0.25606, 0.01849), float2(0.37919, -0.06268), float2(0.06375, 0.35000),
    float2(-0.01248, 0.70643), float2(0.67577, 0.34443), float2(-0.59349, -0.27822),
    float2(-0.10506, 0.73200), float2(0.56111, 0.39376), float2(0.66952, -0.26463),
    float2(0.48587, -0.08881), float2(-0.19552, -0.83123), float2(-0.70909, -0.34541),
    float2(-0.37175, 0.45034), float2(-0.17353, 0.93147), float2(0.55471, 0.09197),
    float2(0.15768, 0.18666), float2(-0.51329, -0.35743), float2(-0.45868, 0.73174),
    float2(0.13343, -0.74167), float2(0.27513, 0.77095), float2(-0.32733, 0.05929),
    float2(-0.75174, 0.44175), float2(0.31696, -0.50948), float2(-0.10925, -0.97305),
    float2(-0.24335, -0.73396), float2(0.22928, 0.42624), float2(0.23450, 0.53958),
    float2(-0.30411, -0.03583), float2(-0.01247, -0.12367), float2(-0.30301, 0.20830),
    float2(-0.64046, 0.70963), float2(-0.48602, 0.47668), float2(0.86350, -0.43912),
    float2(-0.79994, 0.43174), float2(0.81116, -0.43481), float2(0.04490, -0.31237),
    float2(0.63610, -0.01687), float2(0.66673, -0.53732), float2(-0.25973, -0.75635),
    float2(-0.17667, -0.39227), float2(-0.58158, 0.54288), float2(-0.74615, 0.53411),
    float2(0.51851, -0.46094), float2(0.62973, -0.58943), float2(0.13452, -0.58268),
    float2(-0.08495, -0.36284), float2(0.26688, -0.90011), float2(-0.80037, 0.26499),
    float2(-0.66805, -0.67985), float2(-0.07780, 0.52220), float2(-0.00797, 0.29335),
    float2(0.75444, 0.27169), float2(-0.71941, -0.21259), float2(0.41484, 0.75702),
    float2(0.49243, -0.50633), float2(0.49837, -0.53921), float2(0.60290, 0.35843),
    float2(0.64767, 0.05463), float2(-0.70970, 0.44601), float2(0.62468, -0.66511),
    float2(0.64467, 0.41464), float2(0.31391, -0.61816), float2(0.97196, 0.16590),
    float2(-0.56565, 0.70614), float2(0.05648, -0.81354), float2(0.09840, -0.25818),
    float2(-0.24044, 0.26488), float2(-0.17490, -0.80941), float2(0.51590, 0.56221),
    float2(0.48786, -0.80526), float2(-0.39155, -0.79406), float2(0.56645, -0.59625),
    float2(0.63432, 0.50387), float2(0.74277, 0.29412), float2(0.89441, -0.27095),
    float2(0.60340, -0.79332), float2(-0.42215, 0.90504), float2(-0.40495, 0.55375),
    float2(-0.37886, -0.61265), float2(-0.57741, 0.74552), float2(-0.16815, -0.24767),
    float2(-0.26228, 0.08433), float2(0.01712, 0.14278), float2(-0.25974, -0.84845),
    float2(-0.17988, 0.63889), float2(-0.69620, -0.68940), float2(-0.33806, -0.44872),
    float2(0.92060, 0.06757), float2(0.31087, 0.10938), float2(0.23468, 0.30876),
    float2(0.93308, -0.13409), float2(0.70623, -0.23226), float2(-0.42358, 0.13241),
    float2(0.06740, 0.06413), float2(0.48135, -0.69517), float2(-0.20994, 0.38351),
    float2(0.89277, -0.27457), float2(-0.67121, -0.71982), float2(0.44453, -0.69576),
    float2(0.57658, -0.64880), float2(-0.59576, -0.41464), float2(-0.01486, -0.76153),
    float2(0.26505, 0.04373), float2(0.34675, 0.18528), float2(-0.30318, 0.46708),
    float2(-0.02918, -0.57048), float2(0.02041, -0.65538), float2(-0.01567, -0.30057),
    float2(0.29409, 0.77833), float2(-0.51219, -0.13271), float2(-0.85038, 0.32374),
    float2(-0.89494, -0.38079), float2(0.77825, 0.32295), float2(0.23461, -0.15843),
    float2(0.02546, -0.38548), float2(0.00023, 0.97269), float2(0.64280, -0.54030),
    float2(-0.61442, 0.37188), float2(-0.85886, 0.20083), float2(0.46225, -0.62363),
    float2(-0.20950, -0.72599), float2(-0.25498, 0.71480), float2(0.04319, -0.19489),
    float2(-0.54335, 0.45854), float2(0.97507, -0.22004), float2(0.35288, -0.00636),
    float2(0.50760, 0.76583), float2(0.98365, 0.07423)
};

static const float3 kSsaoKernelProbePass[48] = {
    float3(0.04067, -0.02349, 0.08828),
    float3(0.05757, -0.05946, 0.05682),
    float3(-0.08105, 0.01767, 0.05860),
    float3(0.08045, 0.02757, 0.05902),
    float3(0.02386, -0.07282, 0.07360),
    float3(0.08318, 0.00225, 0.07158),
    float3(-0.04743, 0.08633, 0.05751),
    float3(-0.11805, 0.01028, 0.01236),
    float3(-0.02798, -0.08952, 0.08264),
    float3(-0.06550, 0.11389, 0.00823),
    float3(-0.07599, 0.07901, 0.08556),
    float3(-0.08413, 0.05050, 0.10981),
    float3(-0.00002, 0.10475, 0.11593),
    float3(0.13187, -0.08089, 0.06025),
    float3(0.02812, -0.13061, 0.11543),
    float3(0.08344, 0.15124, 0.07395),
    float3(-0.09249, 0.15261, 0.09032),
    float3(-0.18226, 0.10384, 0.03634),
    float3(0.00754, -0.01835, 0.22569),
    float3(-0.09809, 0.12323, 0.18243),
    float3(0.08268, -0.13359, 0.20244),
    float3(-0.20901, 0.14828, 0.09195),
    float3(-0.22392, 0.17074, 0.06531),
    float3(-0.20007, -0.16097, 0.16759),
    float3(-0.22020, -0.01261, 0.23870),
    float3(-0.14385, 0.10932, 0.29290),
    float3(0.20891, -0.09175, 0.28369),
    float3(-0.04501, 0.09213, 0.37085),
    float3(-0.19004, 0.11167, 0.34125),
    float3(-0.10500, 0.13334, 0.39347),
    float3(0.17577, -0.38352, 0.16100),
    float3(0.04683, -0.14016, 0.45184),
    float3(0.34416, 0.25462, 0.25831),
    float3(-0.13400, -0.27031, 0.43013),
    float3(-0.35479, -0.31167, 0.28496),
    float3(0.07422, -0.30786, 0.48414),
    float3(-0.45501, 0.36974, 0.15427),
    float3(0.34651, 0.49287, 0.19984),
    float3(-0.16206, -0.59948, 0.23525),
    float3(0.29769, 0.60056, 0.18041),
    float3(-0.52017, 0.13052, 0.48786),
    float3(0.66352, -0.15181, 0.33046),
    float3(0.22582, -0.75279, 0.07018),
    float3(-0.47428, -0.43416, 0.51252),
    float3(-0.30406, -0.58455, 0.54682),
    float3(-0.46756, -0.61836, 0.43923),
    float3(-0.08996, -0.79250, 0.47155),
    float3(-0.59042, 0.75143, 0.11800)
};
float SsaoProbePass(float2 uv, float3 viewPos, float3 viewNrm, float2 noiseScale) {
    float3 rv = gNoise.Sample(gPointWrap, uv * noiseScale).xyz * 2.0 - 1.0;
    float3 t = normalize(rv - viewNrm * dot(rv, viewNrm));
    float3x3 tbn = float3x3(t, cross(viewNrm, t), viewNrm);
    float occ = 0.0;
    [unroll]
    for (int i = 0; i < 48; ++i) {
        float3 sp = viewPos + mul(kSsaoKernelProbePass[i], tbn) * 0.75;
        float4 pp = mul(gProj, float4(sp, 1.0));
        float2 suv = pp.xy / pp.w * float2(0.5, -0.5) + 0.5;
        float d = gLinearDepth.SampleLevel(gPointClamp, suv, 0);
        occ += (d <= sp.z - 0.025 ? 1.0 : 0.0) * smoothstep(0.0, 1.0, 0.5 / abs(viewPos.z - d));
    }
    return 1.0 - occ / 48.0;
}

