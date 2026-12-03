// vertex/shader_196.hlsl -- ath shader 41.30-beta
#include "/Engine/Global/common.ush"
static const float2 kPoissonB93F[96] = {
    float2(-0.77294, 0.37859), float2(-0.21254, -0.22920), float2(0.43625, -0.22069),
    float2(-0.50239, -0.38934), float2(-0.49010, -0.85430), float2(-0.32577, 0.03947),
    float2(0.33488, 0.22549), float2(0.13954, -0.51741), float2(0.21184, -0.59317),
    float2(-0.77571, -0.30524), float2(-0.68707, -0.03171), float2(0.58212, 0.17830),
    float2(-0.24657, 0.44639), float2(0.91195, 0.34931), float2(0.37204, -0.30133),
    float2(-0.84950, -0.29633), float2(-0.75564, 0.61157), float2(-0.78628, -0.53582),
    float2(-0.93638, 0.20065), float2(0.20068, -0.00346), float2(-0.91438, -0.32453),
    float2(-0.26043, -0.70896), float2(0.81128, -0.04760), float2(0.46775, 0.42353),
    float2(-0.94492, -0.19549), float2(0.62368, 0.30739), float2(-0.59113, 0.28087),
    float2(0.37305, 0.35091), float2(0.29096, 0.46446), float2(-0.89330, -0.10905),
    float2(0.72561, 0.49013), float2(0.32112, -0.58063), float2(0.06313, 0.87788),
    float2(-0.48344, -0.80992), float2(0.50040, 0.63943), float2(0.88038, -0.15620),
    float2(-0.07172, 0.42258), float2(-0.55074, -0.73942), float2(0.76611, -0.25376),
    float2(0.55306, -0.77425), float2(-0.60956, 0.26382), float2(-0.28042, 0.66042),
    float2(0.24957, -0.34884), float2(-0.85839, 0.19063), float2(-0.33006, 0.56419),
    float2(-0.33805, 0.93227), float2(0.21053, 0.55597), float2(0.27304, -0.11258),
    float2(0.83152, -0.03440), float2(-0.15769, -0.43399), float2(0.15733, 0.70204),
    float2(-0.66523, 0.29703), float2(-0.11935, 0.12527), float2(-0.05428, 0.99004),
    float2(0.26150, 0.51957), float2(-0.21656, -0.07343), float2(-0.96407, 0.18848),
    float2(0.03586, -0.92711), float2(-0.20756, -0.67907), float2(-0.12004, -0.91632),
    float2(0.28387, -0.14720), float2(-0.52270, 0.56647), float2(0.18560, 0.85522),
    float2(0.56321, -0.03758), float2(0.46323, 0.37624), float2(0.85071, 0.31322),
    float2(-0.29638, -0.32301), float2(-0.26340, 0.57901), float2(0.83461, 0.08274),
    float2(-0.18891, -0.76693), float2(-0.66517, 0.33015), float2(0.44439, 0.80128),
    float2(0.47364, -0.15271), float2(0.46169, -0.68624), float2(0.62151, -0.61961),
    float2(0.53252, 0.69867), float2(-0.02166, -0.57044), float2(0.79739, -0.01704),
    float2(-0.43329, 0.11584), float2(0.37482, 0.28275), float2(0.08556, 0.38269),
    float2(-0.47702, 0.17680), float2(0.20890, -0.48536), float2(0.15900, 0.55293),
    float2(-0.31265, -0.75864), float2(0.15550, 0.48493), float2(-0.95744, -0.24845),
    float2(-0.80384, -0.38944), float2(-0.95633, -0.20433), float2(0.85846, -0.24969),
    float2(0.29796, -0.10460), float2(0.60431, -0.22131), float2(-0.18439, -0.64874),
    float2(-0.72310, -0.01393), float2(0.41401, 0.89097), float2(-0.02843, -0.11286)
};

struct ShardPassOrderedOut {
    float4 Albedo   : SV_Target0;
    float4 Normal   : SV_Target1;
    float4 Material : SV_Target2;
    float2 Velocity : SV_Target3;
};
float2 OctWrapShardPassOrdered(float2 v) { return (1.0 - abs(v.yx)) * float2(v.x >= 0 ? 1 : -1, v.y >= 0 ? 1 : -1); }
float2 OctEncodeShardPassOrdered(float3 n) {
    n /= (abs(n.x) + abs(n.y) + abs(n.z));
    n.xy = n.z >= 0 ? n.xy : OctWrapShardPassOrdered(n.xy);
    return n.xy * 0.5 + 0.5;
}
ShardPassOrderedOut MainShardPassOrdered(float4 pos : SV_Position, float3 nrm : NORMAL, float2 uv : TEXCOORD0, float4 curClip : TEXCOORD1, float4 prevClip : TEXCOORD2) {
    ShardPassOrderedOut o;
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(1.0, 2.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 1.05, albedo.a);
    o.Normal = float4(OctEncodeShardPassOrdered(n), saturate(gRoughnessScale * 1.1), 1.0);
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
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(2.0, 1.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 0.98, albedo.a);
    o.Normal = float4(OctEncodeEpochPass(n), saturate(gRoughnessScale * 0.9), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.0, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
    return o;
}

struct ContactPassFastOut {
    float4 Albedo   : SV_Target0;
    float4 Normal   : SV_Target1;
    float4 Material : SV_Target2;
    float2 Velocity : SV_Target3;
};
float2 OctWrapContactPassFast(float2 v) { return (1.0 - abs(v.yx)) * float2(v.x >= 0 ? 1 : -1, v.y >= 0 ? 1 : -1); }
float2 OctEncodeContactPassFast(float3 n) {
    n /= (abs(n.x) + abs(n.y) + abs(n.z));
    n.xy = n.z >= 0 ? n.xy : OctWrapContactPassFast(n.xy);
    return n.xy * 0.5 + 0.5;
}
ContactPassFastOut MainContactPassFast(float4 pos : SV_Position, float3 nrm : NORMAL, float2 uv : TEXCOORD0, float4 curClip : TEXCOORD1, float4 prevClip : TEXCOORD2) {
    ContactPassFastOut o;
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(4.0, 2.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 0.98, albedo.a);
    o.Normal = float4(OctEncodeContactPassFast(n), saturate(gRoughnessScale * 1.0), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.25, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
    return o;
}

