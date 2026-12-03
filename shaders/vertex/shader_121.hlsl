// vertex/shader_121.hlsl -- ath shader 41.30-beta
#include "/Engine/Global/common.ush"
static const float2 kPoisson44B0[16] = {
    float2(-0.84056, 0.37470), float2(-0.19559, 0.50793), float2(-0.49063, -0.79097),
    float2(0.59649, -0.02851), float2(0.05039, 0.26150), float2(0.30130, 0.31922),
    float2(0.79825, 0.28680), float2(-0.48420, 0.67100), float2(0.47246, 0.23313),
    float2(0.07208, -0.16031), float2(0.70481, 0.53990), float2(0.89352, 0.28670),
    float2(-0.28276, -0.60782), float2(0.20761, 0.92089), float2(0.56838, -0.74237),
    float2(-0.85286, 0.00788)
};

static const float2 kPoisson9B4D[48] = {
    float2(0.23280, 0.52636), float2(-0.37510, 0.81937), float2(0.88988, 0.40731),
    float2(-0.22792, 0.90851), float2(0.87967, -0.20748), float2(0.14212, -0.26465),
    float2(0.63394, 0.17767), float2(-0.60053, 0.39756), float2(0.63824, -0.34417),
    float2(-0.30763, -0.82309), float2(0.46559, 0.04320), float2(-0.95966, 0.17373),
    float2(-0.76335, 0.49546), float2(-0.62766, 0.49527), float2(-0.32908, 0.90672),
    float2(-0.30067, 0.16470), float2(0.99646, 0.02894), float2(-0.21734, -0.14321),
    float2(0.56932, 0.25390), float2(0.50728, 0.02758), float2(0.02400, 0.52510),
    float2(-0.21719, 0.97581), float2(0.31255, -0.02458), float2(-0.43913, 0.26207),
    float2(-0.15958, 0.88929), float2(0.64165, 0.25211), float2(0.54771, 0.23690),
    float2(0.80648, -0.46110), float2(-0.81722, 0.42185), float2(-0.28638, -0.53413),
    float2(-0.66670, -0.50237), float2(0.59043, -0.45828), float2(0.07113, -0.11618),
    float2(0.05054, -0.52696), float2(-0.04310, -0.57203), float2(0.88458, -0.40589),
    float2(0.83394, 0.15432), float2(0.54992, 0.66644), float2(0.34272, -0.57009),
    float2(0.03576, 0.42493), float2(0.27016, 0.03399), float2(-0.50504, -0.71364),
    float2(0.38320, 0.57906), float2(-0.60490, -0.31600), float2(0.34201, -0.72527),
    float2(-0.19181, 0.83139), float2(0.27664, -0.45140), float2(0.39404, 0.07379)
};

struct VoicePassExOut {
    float4 Albedo   : SV_Target0;
    float4 Normal   : SV_Target1;
    float4 Material : SV_Target2;
    float2 Velocity : SV_Target3;
};
float2 OctWrapVoicePassEx(float2 v) { return (1.0 - abs(v.yx)) * float2(v.x >= 0 ? 1 : -1, v.y >= 0 ? 1 : -1); }
float2 OctEncodeVoicePassEx(float3 n) {
    n /= (abs(n.x) + abs(n.y) + abs(n.z));
    n.xy = n.z >= 0 ? n.xy : OctWrapVoicePassEx(n.xy);
    return n.xy * 0.5 + 0.5;
}
VoicePassExOut MainVoicePassEx(float4 pos : SV_Position, float3 nrm : NORMAL, float2 uv : TEXCOORD0, float4 curClip : TEXCOORD1, float4 prevClip : TEXCOORD2) {
    VoicePassExOut o;
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(4.0, 1.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 1.0, albedo.a);
    o.Normal = float4(OctEncodeVoicePassEx(n), saturate(gRoughnessScale * 1.0), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.0, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
    return o;
}

struct TokenPassSharedOut {
    float4 Albedo   : SV_Target0;
    float4 Normal   : SV_Target1;
    float4 Material : SV_Target2;
    float2 Velocity : SV_Target3;
};
float2 OctWrapTokenPassShared(float2 v) { return (1.0 - abs(v.yx)) * float2(v.x >= 0 ? 1 : -1, v.y >= 0 ? 1 : -1); }
float2 OctEncodeTokenPassShared(float3 n) {
    n /= (abs(n.x) + abs(n.y) + abs(n.z));
    n.xy = n.z >= 0 ? n.xy : OctWrapTokenPassShared(n.xy);
    return n.xy * 0.5 + 0.5;
}
TokenPassSharedOut MainTokenPassShared(float4 pos : SV_Position, float3 nrm : NORMAL, float2 uv : TEXCOORD0, float4 curClip : TEXCOORD1, float4 prevClip : TEXCOORD2) {
    TokenPassSharedOut o;
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(4.0, 4.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 1.0, albedo.a);
    o.Normal = float4(OctEncodeTokenPassShared(n), saturate(gRoughnessScale * 1.0), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.25, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
    return o;
}

