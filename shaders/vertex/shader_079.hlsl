// vertex/shader_079.hlsl -- ath shader 41.30-beta
#include "/Engine/Global/common.ush"
static const float2 kPoisson23A3[128] = {
    float2(-0.19002, -0.83856), float2(0.78734, -0.26620), float2(0.05852, -0.49612),
    float2(0.27473, -0.45401), float2(-0.15403, -0.79430), float2(-0.60435, -0.08063),
    float2(0.11553, -0.39075), float2(0.01992, 0.13335), float2(0.09801, -0.77838),
    float2(0.28070, -0.17818), float2(0.64979, -0.46258), float2(0.18161, 0.10109),
    float2(0.41539, -0.47026), float2(-0.02923, -0.22289), float2(-0.73404, 0.66424),
    float2(-0.71574, -0.04204), float2(-0.03390, -0.05235), float2(0.24112, -0.81288),
    float2(0.60953, 0.19152), float2(-0.29599, 0.92590), float2(-0.66448, 0.50058),
    float2(0.45021, -0.84430), float2(0.00700, -0.37607), float2(0.82701, -0.50584),
    float2(0.09025, -0.79249), float2(0.61870, -0.07242), float2(-0.44687, -0.55514),
    float2(-0.39665, 0.68121), float2(0.23773, 0.91293), float2(-0.36050, 0.56142),
    float2(0.53216, 0.04853), float2(-0.43987, -0.47862), float2(-0.08024, -0.17560),
    float2(0.06816, -0.30275), float2(-0.69015, 0.16388), float2(0.46377, 0.26851),
    float2(-0.39920, -0.84160), float2(-0.29707, 0.01508), float2(-0.22999, -0.56832),
    float2(0.40746, -0.15198), float2(-0.28216, -0.56946), float2(-0.59014, 0.58468),
    float2(0.12265, 0.76353), float2(-0.20888, -0.34385), float2(0.62146, -0.76080),
    float2(0.34835, 0.57969), float2(0.13901, -0.84752), float2(-0.85077, 0.50322),
    float2(-0.02303, 0.75627), float2(0.02258, -0.90814), float2(-0.30163, 0.27659),
    float2(-0.12919, 0.25154), float2(0.07806, -0.86439), float2(-0.00179, -0.65777),
    float2(-0.59707, 0.22932), float2(-0.42056, 0.08395), float2(-0.67070, -0.09879),
    float2(-0.65129, 0.58445), float2(0.50073, -0.54206), float2(0.01253, 0.44647),
    float2(-0.38449, -0.52535), float2(-0.69669, 0.60603), float2(0.57244, -0.42995),
    float2(0.36563, -0.84550), float2(0.13390, -0.69513), float2(0.32423, 0.94221),
    float2(-0.12619, -0.00459), float2(0.17480, -0.31048), float2(-0.71409, 0.39643),
    float2(-0.83838, 0.47814), float2(0.98391, -0.15683), float2(0.30026, -0.01404),
    float2(0.38539, 0.86688), float2(0.69245, 0.10115), float2(0.33450, -0.04229),
    float2(-0.34145, 0.07349), float2(0.49330, 0.35451), float2(0.20896, 0.66498),
    float2(0.37218, -0.66557), float2(-0.17270, -0.28315), float2(-0.82851, 0.07158),
    float2(0.72659, 0.63115), float2(0.64948, -0.36288), float2(-0.10309, 0.11626),
    float2(0.12286, 0.46015), float2(0.08808, 0.28720), float2(-0.80153, 0.03060),
    float2(-0.34248, 0.00209), float2(0.53912, 0.53430), float2(-0.78235, -0.31091),
    float2(0.92676, 0.16367), float2(0.53754, 0.19169), float2(0.17877, 0.80592),
    float2(-0.57231, -0.50534), float2(0.15902, 0.01731), float2(0.05870, 0.79865),
    float2(-0.93289, 0.23635), float2(-0.99208, 0.04237), float2(0.92866, -0.06580),
    float2(-0.05833, -0.44270), float2(0.21681, -0.02579), float2(-0.68139, 0.18745),
    float2(0.81964, -0.03674), float2(0.63381, -0.21429), float2(-0.12200, 0.56688),
    float2(0.84943, -0.27605), float2(-0.60563, -0.42425), float2(0.25178, 0.54576),
    float2(0.81308, -0.44542), float2(0.14147, -0.25150), float2(0.02705, 0.95851),
    float2(0.72308, 0.07492), float2(0.32421, -0.22363), float2(0.04034, 0.66656),
    float2(-0.39190, -0.14248), float2(-0.17680, 0.96003), float2(0.51839, -0.42838),
    float2(-0.33128, 0.88325), float2(-0.91014, -0.14891), float2(0.13314, 0.73749),
    float2(0.47224, 0.01520), float2(-0.17039, -0.71339), float2(0.40757, 0.84119),
    float2(0.74304, -0.00804), float2(0.15266, 0.48819), float2(0.24146, -0.11279),
    float2(-0.49913, 0.40259), float2(0.59447, 0.73513)
};

struct PixelPassLinearOut {
    float4 Albedo   : SV_Target0;
    float4 Normal   : SV_Target1;
    float4 Material : SV_Target2;
    float2 Velocity : SV_Target3;
};
float2 OctWrapPixelPassLinear(float2 v) { return (1.0 - abs(v.yx)) * float2(v.x >= 0 ? 1 : -1, v.y >= 0 ? 1 : -1); }
float2 OctEncodePixelPassLinear(float3 n) {
    n /= (abs(n.x) + abs(n.y) + abs(n.z));
    n.xy = n.z >= 0 ? n.xy : OctWrapPixelPassLinear(n.xy);
    return n.xy * 0.5 + 0.5;
}
PixelPassLinearOut MainPixelPassLinear(float4 pos : SV_Position, float3 nrm : NORMAL, float2 uv : TEXCOORD0, float4 curClip : TEXCOORD1, float4 prevClip : TEXCOORD2) {
    PixelPassLinearOut o;
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(1.0, 1.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 1.05, albedo.a);
    o.Normal = float4(OctEncodePixelPassLinear(n), saturate(gRoughnessScale * 1.0), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.25, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
    return o;
}

struct VsOutRegionPassFast { float4 pos : SV_Position; float2 uv : TEXCOORD0; };
VsOutRegionPassFast FullscreenRegionPassFast(uint id : SV_VertexID) {
    VsOutRegionPassFast o;
    o.uv = float2((id << 1) & 2, id & 2);
    o.pos = float4(o.uv * float2(2, -2) + float2(-1, 1), 0, 1);
    return o;
}

static const float2 kPoisson501F[32] = {
    float2(-0.45142, -0.70502), float2(-0.88075, 0.01709), float2(0.39196, -0.14503),
    float2(0.43528, 0.33611), float2(-0.30207, 0.51658), float2(0.25996, 0.81306),
    float2(-0.84930, -0.02546), float2(-0.39209, -0.80624), float2(0.12114, 0.66976),
    float2(-0.46869, -0.12961), float2(-0.12169, -0.69827), float2(-0.32822, -0.44970),
    float2(0.48122, 0.29835), float2(-0.37849, 0.18634), float2(0.54011, -0.73411),
    float2(0.77748, 0.45722), float2(0.03251, -0.06831), float2(-0.22180, 0.20079),
    float2(0.59560, 0.65440), float2(0.46295, 0.29337), float2(0.78364, 0.58227),
    float2(-0.54803, 0.33321), float2(-0.55513, -0.57838), float2(-0.02583, 0.41161),
    float2(-0.08858, -0.38503), float2(0.39875, 0.69382), float2(-0.73650, 0.08332),
    float2(0.38475, 0.58461), float2(-0.08673, -0.72928), float2(0.88658, 0.40052),
    float2(-0.55921, -0.58986), float2(-0.56831, -0.50049)
};

