// vertex/shader_338.hlsl -- ath shader 41.30-beta
#include "/Engine/Global/common.ush"
struct PixelPassOut {
    float4 Albedo   : SV_Target0;
    float4 Normal   : SV_Target1;
    float4 Material : SV_Target2;
    float2 Velocity : SV_Target3;
};
float2 OctWrapPixelPass(float2 v) { return (1.0 - abs(v.yx)) * float2(v.x >= 0 ? 1 : -1, v.y >= 0 ? 1 : -1); }
float2 OctEncodePixelPass(float3 n) {
    n /= (abs(n.x) + abs(n.y) + abs(n.z));
    n.xy = n.z >= 0 ? n.xy : OctWrapPixelPass(n.xy);
    return n.xy * 0.5 + 0.5;
}
PixelPassOut MainPixelPass(float4 pos : SV_Position, float3 nrm : NORMAL, float2 uv : TEXCOORD0, float4 curClip : TEXCOORD1, float4 prevClip : TEXCOORD2) {
    PixelPassOut o;
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(1.0, 1.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 1.05, albedo.a);
    o.Normal = float4(OctEncodePixelPass(n), saturate(gRoughnessScale * 1.1), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.25, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
    return o;
}

struct HandlePassOrderedOut {
    float4 Albedo   : SV_Target0;
    float4 Normal   : SV_Target1;
    float4 Material : SV_Target2;
    float2 Velocity : SV_Target3;
};
float2 OctWrapHandlePassOrdered(float2 v) { return (1.0 - abs(v.yx)) * float2(v.x >= 0 ? 1 : -1, v.y >= 0 ? 1 : -1); }
float2 OctEncodeHandlePassOrdered(float3 n) {
    n /= (abs(n.x) + abs(n.y) + abs(n.z));
    n.xy = n.z >= 0 ? n.xy : OctWrapHandlePassOrdered(n.xy);
    return n.xy * 0.5 + 0.5;
}
HandlePassOrderedOut MainHandlePassOrdered(float4 pos : SV_Position, float3 nrm : NORMAL, float2 uv : TEXCOORD0, float4 curClip : TEXCOORD1, float4 prevClip : TEXCOORD2) {
    HandlePassOrderedOut o;
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(4.0, 4.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 1.0, albedo.a);
    o.Normal = float4(OctEncodeHandlePassOrdered(n), saturate(gRoughnessScale * 1.1), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.0, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
    return o;
}

struct LanePassOut {
    float4 Albedo   : SV_Target0;
    float4 Normal   : SV_Target1;
    float4 Material : SV_Target2;
    float2 Velocity : SV_Target3;
};
float2 OctWrapLanePass(float2 v) { return (1.0 - abs(v.yx)) * float2(v.x >= 0 ? 1 : -1, v.y >= 0 ? 1 : -1); }
float2 OctEncodeLanePass(float3 n) {
    n /= (abs(n.x) + abs(n.y) + abs(n.z));
    n.xy = n.z >= 0 ? n.xy : OctWrapLanePass(n.xy);
    return n.xy * 0.5 + 0.5;
}
LanePassOut MainLanePass(float4 pos : SV_Position, float3 nrm : NORMAL, float2 uv : TEXCOORD0, float4 curClip : TEXCOORD1, float4 prevClip : TEXCOORD2) {
    LanePassOut o;
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(4.0, 4.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 1.0, albedo.a);
    o.Normal = float4(OctEncodeLanePass(n), saturate(gRoughnessScale * 1.1), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.25, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
    return o;
}

struct VsOutPacketPass { float4 pos : SV_Position; float2 uv : TEXCOORD0; };
VsOutPacketPass FullscreenPacketPass(uint id : SV_VertexID) {
    VsOutPacketPass o;
    o.uv = float2((id << 1) & 2, id & 2);
    o.pos = float4(o.uv * float2(2, -2) + float2(-1, 1), 0.5, 1);
    return o;
}

struct VsOutCellPass { float4 pos : SV_Position; float2 uv : TEXCOORD0; };
VsOutCellPass FullscreenCellPass(uint id : SV_VertexID) {
    VsOutCellPass o;
    o.uv = float2((id << 1) & 2, id & 2);
    o.pos = float4(o.uv * float2(2, -2) + float2(-1, 1), 0.5, 1);
    return o;
}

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
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(2.0, 4.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 1.05, albedo.a);
    o.Normal = float4(OctEncodeShardPass(n), saturate(gRoughnessScale * 1.1), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.0, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
    return o;
}

struct IslandPassOut {
    float4 Albedo   : SV_Target0;
    float4 Normal   : SV_Target1;
    float4 Material : SV_Target2;
    float2 Velocity : SV_Target3;
};
float2 OctWrapIslandPass(float2 v) { return (1.0 - abs(v.yx)) * float2(v.x >= 0 ? 1 : -1, v.y >= 0 ? 1 : -1); }
float2 OctEncodeIslandPass(float3 n) {
    n /= (abs(n.x) + abs(n.y) + abs(n.z));
    n.xy = n.z >= 0 ? n.xy : OctWrapIslandPass(n.xy);
    return n.xy * 0.5 + 0.5;
}
IslandPassOut MainIslandPass(float4 pos : SV_Position, float3 nrm : NORMAL, float2 uv : TEXCOORD0, float4 curClip : TEXCOORD1, float4 prevClip : TEXCOORD2) {
    IslandPassOut o;
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(1.0, 2.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 1.05, albedo.a);
    o.Normal = float4(OctEncodeIslandPass(n), saturate(gRoughnessScale * 1.0), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.0, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
    return o;
}

struct VsOutRegionPass { float4 pos : SV_Position; float2 uv : TEXCOORD0; };
VsOutRegionPass FullscreenRegionPass(uint id : SV_VertexID) {
    VsOutRegionPass o;
    o.uv = float2((id << 1) & 2, id & 2);
    o.pos = float4(o.uv * float2(2, -2) + float2(-1, 1), 1, 1);
    return o;
}

static const float2 kPoisson71A1[24] = {
    float2(0.43708, 0.54067), float2(0.47937, 0.29394), float2(0.03535, 0.66023),
    float2(-0.51614, 0.66808), float2(-0.15396, 0.10384), float2(-0.24341, 0.86275),
    float2(0.33793, -0.30461), float2(-0.84470, 0.20501), float2(-0.23401, -0.49083),
    float2(0.94777, 0.02976), float2(-0.35553, 0.09031), float2(0.30808, -0.63410),
    float2(0.18348, -0.97510), float2(-0.74326, 0.12210), float2(-0.06410, -0.22602),
    float2(-0.61375, 0.57930), float2(0.64909, -0.06101), float2(-0.53137, -0.52109),
    float2(0.88363, -0.44125), float2(0.26063, 0.12021), float2(0.28824, -0.36290),
    float2(-0.48270, 0.79737), float2(0.84331, 0.37369), float2(0.52748, -0.51588)
};

struct VsOutEpochPassStable { float4 pos : SV_Position; float2 uv : TEXCOORD0; };
VsOutEpochPassStable FullscreenEpochPassStable(uint id : SV_VertexID) {
    VsOutEpochPassStable o;
    o.uv = float2((id << 1) & 2, id & 2);
    o.pos = float4(o.uv * float2(2, -2) + float2(-1, 1), 0.5, 1);
    return o;
}

static const float2 kPoisson303E[96] = {
    float2(-0.43790, 0.81689), float2(0.45084, -0.79677), float2(0.69683, -0.35915),
    float2(-0.52036, 0.56885), float2(0.32892, -0.50023), float2(0.64914, 0.16684),
    float2(-0.28124, -0.44746), float2(-0.30599, 0.74043), float2(0.12105, -0.06391),
    float2(-0.60612, -0.21533), float2(0.10876, -0.83931), float2(0.26347, -0.55135),
    float2(-0.52653, -0.59852), float2(0.10696, -0.77974), float2(0.03911, -0.72640),
    float2(-0.69596, -0.38343), float2(-0.25066, 0.69824), float2(-0.48848, 0.81892),
    float2(-0.59623, 0.40074), float2(-0.79107, -0.32765), float2(0.05665, 0.48814),
    float2(0.68711, 0.67516), float2(-0.58224, -0.13169), float2(-0.08342, -0.35400),
    float2(0.72303, 0.22273), float2(-0.30592, 0.13951), float2(0.31780, -0.22653),
    float2(0.80788, -0.35745), float2(-0.83337, 0.06007), float2(0.87636, 0.04736),
    float2(-0.61994, -0.48735), float2(0.94938, 0.20145), float2(0.06639, 0.63082),
    float2(0.71202, -0.04794), float2(-0.67409, -0.61532), float2(0.54452, -0.29987),
    float2(-0.49916, -0.20713), float2(0.08592, 0.49436), float2(-0.69280, -0.19159),
    float2(0.28985, 0.70335), float2(0.05428, 0.41286), float2(0.27558, 0.46091),
    float2(0.25713, -0.51889), float2(0.39120, -0.65707), float2(0.83285, -0.04944),
    float2(0.47767, -0.06900), float2(-0.02741, -0.40336), float2(-0.34353, -0.24693),
    float2(-0.07415, 0.21568), float2(0.58358, -0.00364), float2(-0.28498, -0.02031),
    float2(-0.63207, -0.63875), float2(0.15393, 0.62509), float2(-0.33492, -0.45857),
    float2(0.00257, -0.32197), float2(-0.03317, 0.13735), float2(-0.43474, -0.86881),
    float2(-0.08648, 0.23652), float2(0.55583, 0.04495), float2(0.60244, -0.31468),
    float2(0.02828, -0.07703), float2(-0.59842, 0.06540), float2(0.69525, 0.58788),
    float2(-0.72498, -0.59005), float2(-0.38284, 0.84647), float2(-0.54064, -0.75972),
    float2(0.27333, 0.01925), float2(-0.57714, 0.11056), float2(-0.41706, -0.45573),
    float2(0.67780, -0.53419), float2(0.25135, -0.89000), float2(0.49366, 0.81742),
    float2(0.34227, 0.43216), float2(-0.04447, 0.47737), float2(-0.67682, 0.61083),
    float2(0.61568, 0.05998), float2(-0.72775, -0.04686), float2(-0.72259, -0.04783),
    float2(-0.20086, 0.53938), float2(-0.77098, -0.58271), float2(0.27785, 0.07490),
    float2(-0.81631, 0.43098), float2(0.42317, -0.30037), float2(0.71609, 0.45920),
    float2(-0.61053, -0.40082), float2(-0.73035, 0.13283), float2(-0.71137, -0.44646),
    float2(-0.34259, 0.24304), float2(-0.77189, 0.34154), float2(0.66324, -0.07703),
    float2(-0.25535, -0.62396), float2(0.95808, 0.22994), float2(0.51486, 0.11406),
    float2(0.00371, -0.18759), float2(0.00232, -0.51003), float2(0.00458, -0.45431)
};

struct VsOutEpochPass { float4 pos : SV_Position; float2 uv : TEXCOORD0; };
VsOutEpochPass FullscreenEpochPass(uint id : SV_VertexID) {
    VsOutEpochPass o;
    o.uv = float2((id << 1) & 2, id & 2);
    o.pos = float4(o.uv * float2(2, -2) + float2(-1, 1), 0, 1);
    return o;
}

struct VsOutEntryPass { float4 pos : SV_Position; float2 uv : TEXCOORD0; };
VsOutEntryPass FullscreenEntryPass(uint id : SV_VertexID) {
    VsOutEntryPass o;
    o.uv = float2((id << 1) & 2, id & 2);
    o.pos = float4(o.uv * float2(2, -2) + float2(-1, 1), 0, 1);
    return o;
}

struct VsOutFencePass { float4 pos : SV_Position; float2 uv : TEXCOORD0; };
VsOutFencePass FullscreenFencePass(uint id : SV_VertexID) {
    VsOutFencePass o;
    o.uv = float2((id << 1) & 2, id & 2);
    o.pos = float4(o.uv * float2(2, -2) + float2(-1, 1), 1, 1);
    return o;
}

struct LanePassMtOut {
    float4 Albedo   : SV_Target0;
    float4 Normal   : SV_Target1;
    float4 Material : SV_Target2;
    float2 Velocity : SV_Target3;
};
float2 OctWrapLanePassMt(float2 v) { return (1.0 - abs(v.yx)) * float2(v.x >= 0 ? 1 : -1, v.y >= 0 ? 1 : -1); }
float2 OctEncodeLanePassMt(float3 n) {
    n /= (abs(n.x) + abs(n.y) + abs(n.z));
    n.xy = n.z >= 0 ? n.xy : OctWrapLanePassMt(n.xy);
    return n.xy * 0.5 + 0.5;
}
LanePassMtOut MainLanePassMt(float4 pos : SV_Position, float3 nrm : NORMAL, float2 uv : TEXCOORD0, float4 curClip : TEXCOORD1, float4 prevClip : TEXCOORD2) {
    LanePassMtOut o;
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(4.0, 2.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 0.98, albedo.a);
    o.Normal = float4(OctEncodeLanePassMt(n), saturate(gRoughnessScale * 0.9), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.25, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
    return o;
}

struct VsOutFramePassShared { float4 pos : SV_Position; float2 uv : TEXCOORD0; };
VsOutFramePassShared FullscreenFramePassShared(uint id : SV_VertexID) {
    VsOutFramePassShared o;
    o.uv = float2((id << 1) & 2, id & 2);
    o.pos = float4(o.uv * float2(2, -2) + float2(-1, 1), 0.5, 1);
    return o;
}

struct VsOutTilePassPacked { float4 pos : SV_Position; float2 uv : TEXCOORD0; };
VsOutTilePassPacked FullscreenTilePassPacked(uint id : SV_VertexID) {
    VsOutTilePassPacked o;
    o.uv = float2((id << 1) & 2, id & 2);
    o.pos = float4(o.uv * float2(2, -2) + float2(-1, 1), 0.5, 1);
    return o;
}

static const float2 kPoisson15B4[64] = {
    float2(0.62505, 0.04781), float2(-0.49048, 0.25064), float2(0.52038, 0.57371),
    float2(-0.03591, -0.91134), float2(-0.24746, -0.10253), float2(0.69620, -0.22995),
    float2(-0.49009, 0.09896), float2(0.54603, 0.71142), float2(0.26076, 0.02031),
    float2(-0.76033, -0.38691), float2(-0.35257, -0.39330), float2(-0.29769, -0.37070),
    float2(0.11427, 0.90821), float2(0.47242, -0.24373), float2(0.08667, -0.01401),
    float2(0.74680, -0.51341), float2(0.66384, -0.46098), float2(0.83036, 0.38197),
    float2(0.13786, -0.96513), float2(-0.05620, 0.07757), float2(-0.81603, -0.03327),
    float2(0.96286, 0.19728), float2(-0.58977, 0.02856), float2(0.64983, -0.55031),
    float2(-0.43880, -0.01411), float2(0.50605, 0.03717), float2(-0.59666, -0.68577),
    float2(-0.05713, 0.40077), float2(0.15215, 0.29190), float2(0.73807, -0.37953),
    float2(-0.21898, 0.22341), float2(0.65259, 0.12963), float2(-0.02936, -0.99386),
    float2(-0.23159, 0.44968), float2(0.09567, -0.03437), float2(-0.64005, 0.31387),
    float2(0.81322, 0.49960), float2(0.13566, 0.57193), float2(0.12512, 0.26043),
    float2(0.73780, -0.66313), float2(-0.13536, -0.90989), float2(0.04522, 0.30840),
    float2(-0.75272, -0.43837), float2(-0.21865, 0.56038), float2(-0.48263, 0.48770),
    float2(-0.20200, -0.89660), float2(-0.66378, -0.74215), float2(-0.30476, -0.66208),
    float2(0.51902, 0.33216), float2(-0.45137, -0.01272), float2(0.20729, 0.82980),
    float2(0.70304, 0.57032), float2(-0.79367, -0.42515), float2(0.04740, -0.33423),
    float2(-0.29328, -0.32049), float2(0.74923, -0.13763), float2(0.54573, -0.35549),
    float2(-0.14551, 0.39072), float2(-0.38267, -0.69093), float2(-0.99536, -0.05550),
    float2(0.10775, -0.78991), float2(-0.09750, -0.62904), float2(0.00974, 0.63136),
    float2(0.22205, 0.07688)
};

