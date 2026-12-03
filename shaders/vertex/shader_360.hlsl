// vertex/shader_360.hlsl -- ath shader 41.30-beta
#include "/Engine/Global/common.ush"
static const float2 kPoissonA92B[16] = {
    float2(0.77235, -0.60938), float2(-0.56698, 0.65538), float2(-0.62566, 0.04882),
    float2(-0.37086, -0.70379), float2(0.16676, -0.61925), float2(-0.41665, -0.89564),
    float2(-0.43384, -0.53361), float2(0.58254, 0.33269), float2(-0.08080, -0.75941),
    float2(0.74171, 0.10896), float2(-0.64990, -0.47803), float2(-0.01625, 0.52943),
    float2(0.43793, 0.37263), float2(0.65704, 0.44482), float2(0.44170, 0.89704),
    float2(0.15005, 0.80988)
};

struct VsOutVoicePass { float4 pos : SV_Position; float2 uv : TEXCOORD0; };
VsOutVoicePass FullscreenVoicePass(uint id : SV_VertexID) {
    VsOutVoicePass o;
    o.uv = float2((id << 1) & 2, id & 2);
    o.pos = float4(o.uv * float2(2, -2) + float2(-1, 1), 0.5, 1);
    return o;
}

struct VsOutLanePass { float4 pos : SV_Position; float2 uv : TEXCOORD0; };
VsOutLanePass FullscreenLanePass(uint id : SV_VertexID) {
    VsOutLanePass o;
    o.uv = float2((id << 1) & 2, id & 2);
    o.pos = float4(o.uv * float2(2, -2) + float2(-1, 1), 1, 1);
    return o;
}

struct RegionPassOut {
    float4 Albedo   : SV_Target0;
    float4 Normal   : SV_Target1;
    float4 Material : SV_Target2;
    float2 Velocity : SV_Target3;
};
float2 OctWrapRegionPass(float2 v) { return (1.0 - abs(v.yx)) * float2(v.x >= 0 ? 1 : -1, v.y >= 0 ? 1 : -1); }
float2 OctEncodeRegionPass(float3 n) {
    n /= (abs(n.x) + abs(n.y) + abs(n.z));
    n.xy = n.z >= 0 ? n.xy : OctWrapRegionPass(n.xy);
    return n.xy * 0.5 + 0.5;
}
RegionPassOut MainRegionPass(float4 pos : SV_Position, float3 nrm : NORMAL, float2 uv : TEXCOORD0, float4 curClip : TEXCOORD1, float4 prevClip : TEXCOORD2) {
    RegionPassOut o;
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(1.0, 1.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 1.0, albedo.a);
    o.Normal = float4(OctEncodeRegionPass(n), saturate(gRoughnessScale * 1.0), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.25, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
    return o;
}

struct IslandPassSparseOut {
    float4 Albedo   : SV_Target0;
    float4 Normal   : SV_Target1;
    float4 Material : SV_Target2;
    float2 Velocity : SV_Target3;
};
float2 OctWrapIslandPassSparse(float2 v) { return (1.0 - abs(v.yx)) * float2(v.x >= 0 ? 1 : -1, v.y >= 0 ? 1 : -1); }
float2 OctEncodeIslandPassSparse(float3 n) {
    n /= (abs(n.x) + abs(n.y) + abs(n.z));
    n.xy = n.z >= 0 ? n.xy : OctWrapIslandPassSparse(n.xy);
    return n.xy * 0.5 + 0.5;
}
IslandPassSparseOut MainIslandPassSparse(float4 pos : SV_Position, float3 nrm : NORMAL, float2 uv : TEXCOORD0, float4 curClip : TEXCOORD1, float4 prevClip : TEXCOORD2) {
    IslandPassSparseOut o;
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(4.0, 1.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 0.98, albedo.a);
    o.Normal = float4(OctEncodeIslandPassSparse(n), saturate(gRoughnessScale * 1.0), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.0, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
    return o;
}

struct ChannelPassSharedOut {
    float4 Albedo   : SV_Target0;
    float4 Normal   : SV_Target1;
    float4 Material : SV_Target2;
    float2 Velocity : SV_Target3;
};
float2 OctWrapChannelPassShared(float2 v) { return (1.0 - abs(v.yx)) * float2(v.x >= 0 ? 1 : -1, v.y >= 0 ? 1 : -1); }
float2 OctEncodeChannelPassShared(float3 n) {
    n /= (abs(n.x) + abs(n.y) + abs(n.z));
    n.xy = n.z >= 0 ? n.xy : OctWrapChannelPassShared(n.xy);
    return n.xy * 0.5 + 0.5;
}
ChannelPassSharedOut MainChannelPassShared(float4 pos : SV_Position, float3 nrm : NORMAL, float2 uv : TEXCOORD0, float4 curClip : TEXCOORD1, float4 prevClip : TEXCOORD2) {
    ChannelPassSharedOut o;
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(2.0, 4.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 1.05, albedo.a);
    o.Normal = float4(OctEncodeChannelPassShared(n), saturate(gRoughnessScale * 1.1), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.0, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
    return o;
}

struct AnchorPassOut {
    float4 Albedo   : SV_Target0;
    float4 Normal   : SV_Target1;
    float4 Material : SV_Target2;
    float2 Velocity : SV_Target3;
};
float2 OctWrapAnchorPass(float2 v) { return (1.0 - abs(v.yx)) * float2(v.x >= 0 ? 1 : -1, v.y >= 0 ? 1 : -1); }
float2 OctEncodeAnchorPass(float3 n) {
    n /= (abs(n.x) + abs(n.y) + abs(n.z));
    n.xy = n.z >= 0 ? n.xy : OctWrapAnchorPass(n.xy);
    return n.xy * 0.5 + 0.5;
}
AnchorPassOut MainAnchorPass(float4 pos : SV_Position, float3 nrm : NORMAL, float2 uv : TEXCOORD0, float4 curClip : TEXCOORD1, float4 prevClip : TEXCOORD2) {
    AnchorPassOut o;
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(2.0, 1.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 1.05, albedo.a);
    o.Normal = float4(OctEncodeAnchorPass(n), saturate(gRoughnessScale * 0.9), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.25, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
    return o;
}

static const float2 kPoissonD8D7[96] = {
    float2(0.48695, 0.58327), float2(-0.00414, 0.87762), float2(0.27507, 0.56085),
    float2(-0.34475, -0.53890), float2(-0.21675, 0.62059), float2(-0.51851, 0.24527),
    float2(0.09170, 0.81024), float2(0.76650, -0.51806), float2(0.02758, -0.07546),
    float2(-0.64032, 0.47884), float2(-0.36412, 0.24240), float2(-0.32756, -0.35214),
    float2(0.20345, 0.65580), float2(0.67131, 0.42534), float2(0.25429, 0.65625),
    float2(0.83157, 0.14721), float2(-0.09912, -0.50992), float2(-0.10213, -0.97574),
    float2(0.24033, -0.07911), float2(-0.73532, -0.61156), float2(-0.65453, -0.22874),
    float2(0.66749, -0.25426), float2(-0.23957, -0.95205), float2(0.45000, 0.79404),
    float2(-0.77597, -0.46425), float2(0.12573, 0.63358), float2(0.18361, -0.30545),
    float2(-0.21975, 0.49510), float2(-0.05505, 0.35116), float2(-0.10727, -0.38865),
    float2(-0.34724, -0.13996), float2(0.10531, -0.03566), float2(-0.84639, -0.03204),
    float2(0.51797, -0.73193), float2(0.02899, 0.54310), float2(0.19589, -0.06247),
    float2(0.18548, 0.17984), float2(0.60560, 0.06413), float2(0.08185, -0.71014),
    float2(-0.62503, -0.22349), float2(-0.48902, -0.07774), float2(0.38414, -0.06964),
    float2(-0.37660, 0.27145), float2(0.34393, 0.91802), float2(0.16405, -0.32399),
    float2(-0.73988, -0.58883), float2(-0.02583, 0.30055), float2(0.12095, 0.54727),
    float2(0.30456, -0.48444), float2(-0.58062, 0.73207), float2(0.54208, -0.00992),
    float2(0.34287, -0.79033), float2(0.02782, -0.22906), float2(-0.38662, -0.65357),
    float2(0.48401, -0.15570), float2(0.10037, -0.97031), float2(-0.60629, 0.31943),
    float2(-0.08824, -0.04320), float2(-0.64149, -0.53083), float2(-0.06309, -0.53275),
    float2(-0.14565, -0.27117), float2(0.09730, 0.04474), float2(-0.22763, -0.41789),
    float2(0.51201, -0.80473), float2(-0.43745, -0.19675), float2(-0.43348, 0.59648),
    float2(0.49685, 0.46696), float2(-0.76211, 0.49831), float2(-0.47983, -0.22755),
    float2(-0.57060, 0.59424), float2(-0.05083, -0.49588), float2(-0.23328, -0.03955),
    float2(0.58497, 0.81051), float2(-0.35752, -0.39317), float2(-0.51908, 0.79861),
    float2(0.26259, -0.02325), float2(0.84144, -0.40203), float2(0.34094, -0.21216),
    float2(0.09330, -0.04922), float2(0.08711, 0.80891), float2(-0.67486, 0.60940),
    float2(0.43467, 0.46227), float2(-0.53679, 0.26606), float2(-0.19452, 0.57899),
    float2(0.38273, 0.74482), float2(-0.49474, -0.15523), float2(0.31135, -0.62361),
    float2(-0.05110, 0.85614), float2(-0.34979, -0.73104), float2(0.38424, -0.34493),
    float2(0.54764, -0.11192), float2(0.78703, 0.20126), float2(-0.19904, -0.81911),
    float2(-0.13963, -0.21857), float2(0.91813, -0.19595), float2(-0.74162, -0.48577)
};

struct ContactPassOut {
    float4 Albedo   : SV_Target0;
    float4 Normal   : SV_Target1;
    float4 Material : SV_Target2;
    float2 Velocity : SV_Target3;
};
float2 OctWrapContactPass(float2 v) { return (1.0 - abs(v.yx)) * float2(v.x >= 0 ? 1 : -1, v.y >= 0 ? 1 : -1); }
float2 OctEncodeContactPass(float3 n) {
    n /= (abs(n.x) + abs(n.y) + abs(n.z));
    n.xy = n.z >= 0 ? n.xy : OctWrapContactPass(n.xy);
    return n.xy * 0.5 + 0.5;
}
ContactPassOut MainContactPass(float4 pos : SV_Position, float3 nrm : NORMAL, float2 uv : TEXCOORD0, float4 curClip : TEXCOORD1, float4 prevClip : TEXCOORD2) {
    ContactPassOut o;
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(2.0, 2.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 1.05, albedo.a);
    o.Normal = float4(OctEncodeContactPass(n), saturate(gRoughnessScale * 1.1), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.0, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
    return o;
}

struct RegionPassPackedOut {
    float4 Albedo   : SV_Target0;
    float4 Normal   : SV_Target1;
    float4 Material : SV_Target2;
    float2 Velocity : SV_Target3;
};
float2 OctWrapRegionPassPacked(float2 v) { return (1.0 - abs(v.yx)) * float2(v.x >= 0 ? 1 : -1, v.y >= 0 ? 1 : -1); }
float2 OctEncodeRegionPassPacked(float3 n) {
    n /= (abs(n.x) + abs(n.y) + abs(n.z));
    n.xy = n.z >= 0 ? n.xy : OctWrapRegionPassPacked(n.xy);
    return n.xy * 0.5 + 0.5;
}
RegionPassPackedOut MainRegionPassPacked(float4 pos : SV_Position, float3 nrm : NORMAL, float2 uv : TEXCOORD0, float4 curClip : TEXCOORD1, float4 prevClip : TEXCOORD2) {
    RegionPassPackedOut o;
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(2.0, 2.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 1.0, albedo.a);
    o.Normal = float4(OctEncodeRegionPassPacked(n), saturate(gRoughnessScale * 0.9), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.25, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
    return o;
}

