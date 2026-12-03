// pixel/shader_346.hlsl -- ath shader 41.30-beta
#include "/Engine/Global/common.ush"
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
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(4.0, 1.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 1.0, albedo.a);
    o.Normal = float4(OctEncodeBonePass(n), saturate(gRoughnessScale * 1.1), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.25, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
    return o;
}

static const float2 kPoisson5F6D[48] = {
    float2(-0.60676, 0.22669), float2(-0.25880, 0.19323), float2(-0.60598, 0.02591),
    float2(0.83013, -0.20801), float2(0.40622, 0.88143), float2(0.50366, 0.74388),
    float2(0.21688, 0.56747), float2(-0.56511, 0.21147), float2(-0.74500, -0.40690),
    float2(-0.37411, 0.37753), float2(0.31562, -0.42861), float2(-0.65395, -0.12016),
    float2(0.33177, -0.13931), float2(0.30495, -0.82555), float2(-0.32838, 0.49778),
    float2(-0.65355, -0.66870), float2(0.13568, -0.64615), float2(0.90435, 0.41938),
    float2(0.24466, 0.13611), float2(0.09376, -0.95064), float2(-0.77038, -0.29472),
    float2(0.06421, -0.92586), float2(-0.45046, -0.60521), float2(-0.24948, -0.95574),
    float2(-0.37589, -0.91637), float2(-0.51427, 0.66196), float2(0.81180, -0.10255),
    float2(-0.05750, -0.96400), float2(-0.10321, -0.47140), float2(-0.81702, -0.51172),
    float2(-0.69055, -0.19245), float2(0.33485, -0.00985), float2(-0.62894, -0.34092),
    float2(0.63344, 0.48002), float2(-0.63011, 0.31550), float2(-0.37652, 0.54878),
    float2(0.76536, 0.44856), float2(-0.45769, 0.01207), float2(-0.26647, 0.48586),
    float2(-0.61118, 0.54298), float2(0.51365, 0.05223), float2(0.18876, -0.34423),
    float2(0.32819, -0.73429), float2(0.37543, 0.80215), float2(0.68069, -0.44191),
    float2(-0.23856, -0.52765), float2(0.07853, 0.91479), float2(-0.29970, -0.86980)
};

struct HandlePassOut {
    float4 Albedo   : SV_Target0;
    float4 Normal   : SV_Target1;
    float4 Material : SV_Target2;
    float2 Velocity : SV_Target3;
};
float2 OctWrapHandlePass(float2 v) { return (1.0 - abs(v.yx)) * float2(v.x >= 0 ? 1 : -1, v.y >= 0 ? 1 : -1); }
float2 OctEncodeHandlePass(float3 n) {
    n /= (abs(n.x) + abs(n.y) + abs(n.z));
    n.xy = n.z >= 0 ? n.xy : OctWrapHandlePass(n.xy);
    return n.xy * 0.5 + 0.5;
}
HandlePassOut MainHandlePass(float4 pos : SV_Position, float3 nrm : NORMAL, float2 uv : TEXCOORD0, float4 curClip : TEXCOORD1, float4 prevClip : TEXCOORD2) {
    HandlePassOut o;
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(2.0, 1.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 1.0, albedo.a);
    o.Normal = float4(OctEncodeHandlePass(n), saturate(gRoughnessScale * 1.0), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.25, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
    return o;
}

static const float3 kSsaoKernelFencePass[48] = {
    float3(-0.00343, -0.06698, 0.07418),
    float3(0.05669, -0.03686, 0.07420),
    float3(0.09159, 0.04348, 0.00593),
    float3(0.03617, -0.07891, 0.05639),
    float3(-0.04879, -0.07371, 0.05896),
    float3(0.00896, -0.04292, 0.10063),
    float3(0.06094, -0.08515, 0.04523),
    float3(-0.04425, -0.04771, 0.09980),
    float3(0.07082, 0.03143, 0.09809),
    float3(-0.07440, 0.08503, 0.06755),
    float3(-0.09965, -0.03255, 0.09137),
    float3(-0.09383, 0.11243, 0.01556),
    float3(0.02623, 0.01047, 0.15368),
    float3(0.09047, 0.13241, 0.04294),
    float3(-0.16724, 0.05453, 0.01526),
    float3(0.10214, -0.08043, 0.13565),
    float3(0.04223, 0.18215, 0.07099),
    float3(0.13189, 0.16550, 0.02314),
    float3(0.08474, 0.17208, 0.12057),
    float3(-0.00347, 0.20017, 0.13420),
    float3(0.12263, -0.18935, 0.12154),
    float3(-0.20320, -0.02947, 0.17881),
    float3(-0.23502, -0.06448, 0.15545),
    float3(0.07141, -0.22686, 0.19355),
    float3(0.25540, -0.16453, 0.11544),
    float3(-0.16218, 0.18309, 0.24210),
    float3(-0.23124, 0.05734, 0.27529),
    float3(-0.10030, 0.12840, 0.34857),
    float3(0.13352, -0.33024, 0.19533),
    float3(-0.34434, -0.22996, 0.11035),
    float3(-0.30326, 0.07632, 0.32576),
    float3(-0.22567, 0.14796, 0.39138),
    float3(-0.36993, 0.21195, 0.26121),
    float3(-0.25320, 0.37400, 0.26842),
    float3(-0.05587, 0.40499, 0.37025),
    float3(0.52707, 0.10500, 0.21413),
    float3(-0.45453, -0.14194, 0.37522),
    float3(0.21352, -0.01225, 0.59765),
    float3(0.18527, -0.37629, 0.51484),
    float3(-0.51507, 0.41173, 0.21683),
    float3(-0.34941, -0.43952, 0.45865),
    float3(-0.12272, -0.71338, 0.22030),
    float3(0.57516, 0.19155, 0.50510),
    float3(-0.70142, 0.07661, 0.42220),
    float3(-0.11668, 0.34435, 0.77523),
    float3(-0.52117, 0.32277, 0.64662),
    float3(-0.46213, 0.34830, 0.72363),
    float3(-0.24258, -0.47972, 0.79886)
};
float SsaoFencePass(float2 uv, float3 viewPos, float3 viewNrm, float2 noiseScale) {
    float3 rv = gNoise.Sample(gPointWrap, uv * noiseScale).xyz * 2.0 - 1.0;
    float3 t = normalize(rv - viewNrm * dot(rv, viewNrm));
    float3x3 tbn = float3x3(t, cross(viewNrm, t), viewNrm);
    float occ = 0.0;
    [unroll]
    for (int i = 0; i < 48; ++i) {
        float3 sp = viewPos + mul(kSsaoKernelFencePass[i], tbn) * 0.4;
        float4 pp = mul(gProj, float4(sp, 1.0));
        float2 suv = pp.xy / pp.w * float2(0.5, -0.5) + 0.5;
        float d = gLinearDepth.SampleLevel(gPointClamp, suv, 0);
        occ += (d <= sp.z - 0.02 ? 1.0 : 0.0) * smoothstep(0.0, 1.0, 0.5 / abs(viewPos.z - d));
    }
    return 1.0 - occ / 48.0;
}

