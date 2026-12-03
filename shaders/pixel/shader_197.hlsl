// pixel/shader_197.hlsl -- ath shader 41.30-beta
#include "/Engine/Global/common.ush"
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
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(4.0, 4.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 0.98, albedo.a);
    o.Normal = float4(OctEncodeShardPass(n), saturate(gRoughnessScale * 0.9), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.25, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
    return o;
}

struct ChannelPassLinearOut {
    float4 Albedo   : SV_Target0;
    float4 Normal   : SV_Target1;
    float4 Material : SV_Target2;
    float2 Velocity : SV_Target3;
};
float2 OctWrapChannelPassLinear(float2 v) { return (1.0 - abs(v.yx)) * float2(v.x >= 0 ? 1 : -1, v.y >= 0 ? 1 : -1); }
float2 OctEncodeChannelPassLinear(float3 n) {
    n /= (abs(n.x) + abs(n.y) + abs(n.z));
    n.xy = n.z >= 0 ? n.xy : OctWrapChannelPassLinear(n.xy);
    return n.xy * 0.5 + 0.5;
}
ChannelPassLinearOut MainChannelPassLinear(float4 pos : SV_Position, float3 nrm : NORMAL, float2 uv : TEXCOORD0, float4 curClip : TEXCOORD1, float4 prevClip : TEXCOORD2) {
    ChannelPassLinearOut o;
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(4.0, 4.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 0.98, albedo.a);
    o.Normal = float4(OctEncodeChannelPassLinear(n), saturate(gRoughnessScale * 1.1), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.25, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
    return o;
}

static const float2 kPoisson57F9[48] = {
    float2(0.89871, -0.25649), float2(0.01807, 0.05836), float2(-0.66990, -0.10441),
    float2(0.05763, -0.48524), float2(-0.98146, -0.03833), float2(0.60958, 0.54892),
    float2(-0.12636, -0.42473), float2(-0.30016, -0.82497), float2(0.04031, -0.62314),
    float2(-0.10753, 0.60430), float2(-0.42469, -0.74640), float2(0.24014, 0.92222),
    float2(-0.61938, 0.55479), float2(-0.30294, -0.40807), float2(-0.03775, -0.09916),
    float2(0.02330, -0.31629), float2(0.01832, 0.12066), float2(0.25850, -0.49618),
    float2(-0.38948, 0.04701), float2(-0.84291, -0.39049), float2(0.85906, -0.41143),
    float2(-0.21952, -0.71546), float2(0.31134, 0.77573), float2(-0.39960, 0.25432),
    float2(-0.82999, -0.04626), float2(-0.33231, 0.25485), float2(-0.15207, -0.88983),
    float2(-0.88952, 0.25175), float2(0.51721, -0.84932), float2(-0.36097, 0.77075),
    float2(0.16541, 0.55570), float2(-0.22109, -0.51811), float2(0.49307, 0.26156),
    float2(-0.36480, -0.29351), float2(0.60285, -0.36932), float2(-0.96066, -0.18772),
    float2(0.30457, -0.82034), float2(0.08732, 0.67647), float2(-0.44196, 0.14798),
    float2(-0.45067, 0.75314), float2(0.31995, -0.44443), float2(0.74792, -0.48751),
    float2(-0.18992, 0.64119), float2(-0.70507, 0.33354), float2(0.32459, 0.37967),
    float2(-0.71054, 0.42169), float2(-0.65079, 0.17803), float2(0.36717, 0.07046)
};

