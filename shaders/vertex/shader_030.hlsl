// vertex/shader_030.hlsl -- ath shader 41.30-beta
#include "/Engine/Global/common_v2_missing.ush"
struct ShardPassOut {
    float4 Albedo   : SV_Target0;
    float4 Normal   : SV_Target1;
    float4 Material : SV_Target2;
    float2 Velocity : SV_Target3;
};
float2 OctWrapShardPass(float2 v) { return (1.0 - abs(v.yx)) * float2(v.x >= 0 ? 1 : -1, v.y >= 0 ? 1 : -1); }
float2 OctEncodeShardPass(float3 n) {
    n /= (abs(n.x) + abs(n.y) + abs(n.z));
    n.xy = n.z >= 0 ? n.xy : OctWrapShardPass(n.xy);
    return n.xy * 0.5 + 0.5;
}
ShardPassOut MainShardPass(float4 pos : SV_Position, float3 nrm : NORMAL, float2 uv : TEXCOORD0, float4 curClip : TEXCOORD1, float4 prevClip : TEXCOORD2) {
    ShardPassOut o;
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(2.0, 2.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 0.98, albedo.a);
    o.Normal = float4(OctEncodeShardPass(n), saturate(gRoughnessScale * 1.0), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.0, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
    return o;
}

static const float2 kPoisson3BC1[128] = {
    float2(-0.12134, 0.95730), float2(-0.38323, 0.64226), float2(0.42172, 0.58072),
    float2(-0.02329, -0.70951), float2(-0.05733, 0.00820), float2(-0.19133, 0.67274),
    float2(0.85351, 0.14481), float2(0.00508, 0.75487), float2(-0.51425, -0.28745),
    float2(0.83598, 0.26334), float2(-0.84602, 0.23856), float2(-0.90714, 0.13529),
    float2(-0.11943, -0.46807), float2(-0.51397, -0.02759), float2(-0.80216, -0.00853),
    float2(0.86791, -0.44292), float2(0.22918, 0.95847), float2(0.68631, 0.36143),
    float2(-0.73487, 0.27264), float2(-0.00832, 0.38370), float2(0.57922, -0.42418),
    float2(0.65916, -0.27260), float2(0.23552, 0.60726), float2(-0.21928, -0.16760),
    float2(0.31996, 0.25945), float2(0.96139, -0.10883), float2(0.83293, 0.40229),
    float2(-0.65769, -0.17751), float2(0.19286, 0.30957), float2(-0.39528, 0.73254),
    float2(-0.62987, -0.68266), float2(0.52213, 0.63761), float2(-0.69400, -0.13911),
    float2(-0.43712, 0.46124), float2(0.37647, -0.44407), float2(-0.59314, 0.42305),
    float2(0.41877, 0.23530), float2(0.20771, 0.84789), float2(0.36797, -0.07712),
    float2(-0.07001, 0.14581), float2(0.84461, -0.29103), float2(0.63332, -0.16511),
    float2(-0.49675, 0.01465), float2(0.79515, 0.48331), float2(0.44081, -0.35440),
    float2(0.39174, -0.00393), float2(0.05547, 0.83194), float2(0.93624, 0.31238),
    float2(0.11321, 0.99305), float2(-0.31682, 0.56846), float2(0.95967, 0.05959),
    float2(0.50406, -0.77595), float2(0.86417, -0.00410), float2(-0.81095, -0.11982),
    float2(-0.48970, -0.54262), float2(-0.54876, -0.25499), float2(-0.28446, -0.85245),
    float2(-0.32200, 0.83924), float2(0.19585, -0.65092), float2(0.63017, 0.00077),
    float2(-0.83178, -0.54566), float2(0.75945, -0.17239), float2(0.76997, -0.14308),
    float2(-0.50617, 0.76442), float2(-0.56616, 0.26737), float2(-0.48655, -0.80891),
    float2(-0.76664, -0.07043), float2(-0.49661, 0.76451), float2(-0.78801, 0.16643),
    float2(0.57979, 0.70528), float2(-0.55910, -0.09165), float2(0.04136, 0.23208),
    float2(-0.25366, 0.11603), float2(-0.29724, 0.24396), float2(0.29351, -0.83152),
    float2(-0.02124, -0.19831), float2(0.19606, -0.71724), float2(-0.08816, 0.68059),
    float2(0.54778, 0.70903), float2(-0.64714, 0.73219), float2(-0.39963, -0.26165),
    float2(0.64087, 0.64492), float2(-0.59246, -0.60093), float2(-0.08021, -0.56490),
    float2(-0.37750, 0.55538), float2(0.12183, -0.72617), float2(0.69049, -0.49245),
    float2(-0.67305, 0.64906), float2(-0.14761, -0.96987), float2(0.66034, -0.04598),
    float2(0.06386, 0.82891), float2(0.04532, -0.48795), float2(-0.24623, 0.17555),
    float2(0.05986, -0.95295), float2(-0.65657, 0.36936), float2(-0.64816, -0.29901),
    float2(-0.17007, 0.50935), float2(0.02158, 0.56470), float2(-0.29740, -0.17738),
    float2(0.68665, -0.67727), float2(0.50487, -0.68713), float2(0.14180, -0.82573),
    float2(-0.42824, -0.85671), float2(-0.77712, -0.52082), float2(-0.13803, -0.62898),
    float2(0.73445, 0.64330), float2(-0.86677, -0.14139), float2(-0.22999, 0.29937),
    float2(-0.24321, 0.13015), float2(0.37916, -0.92026), float2(0.82863, -0.44542),
    float2(0.54285, 0.08210), float2(-0.72644, -0.38196), float2(-0.67283, -0.05155),
    float2(0.25558, 0.40801), float2(-0.71574, -0.14754), float2(-0.51461, 0.48394),
    float2(-0.07295, 0.91543), float2(-0.76516, 0.44070), float2(0.24430, 0.30675),
    float2(-0.43288, 0.06862), float2(0.92714, 0.00746), float2(-0.38070, 0.75579),
    float2(0.27766, -0.56894), float2(0.22927, -0.03567), float2(0.46078, 0.25201),
    float2(0.66617, -0.72496), float2(0.47153, -0.68911)
};

