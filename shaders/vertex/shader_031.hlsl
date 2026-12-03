// vertex/shader_031.hlsl -- ath shader 41.30-beta
#include "/Engine/Global/common.ush"
struct VsOutFencePassFast { float4 pos : SV_Position; float2 uv : TEXCOORD0; };
VsOutFencePassFast FullscreenFencePassFast(uint id : SV_VertexID) {
    VsOutFencePassFast o;
    o.uv = float2((id << 1) & 2, id & 2);
    o.pos = float4(o.uv * float2(2, -2) + float2(-1, 1), 0.5, 1);
    return o;
}

struct VsOutLayerPassMt { float4 pos : SV_Position; float2 uv : TEXCOORD0; };
VsOutLayerPassMt FullscreenLayerPassMt(uint id : SV_VertexID) {
    VsOutLayerPassMt o;
    o.uv = float2((id << 1) & 2, id & 2);
    o.pos = float4(o.uv * float2(2, -2) + float2(-1, 1), 0, 1);
    return o;
}

struct LayerPassDenseOut {
    float4 Albedo   : SV_Target0;
    float4 Normal   : SV_Target1;
    float4 Material : SV_Target2;
    float2 Velocity : SV_Target3;
};
float2 OctWrapLayerPassDense(float2 v) { return (1.0 - abs(v.yx)) * float2(v.x >= 0 ? 1 : -1, v.y >= 0 ? 1 : -1); }
float2 OctEncodeLayerPassDense(float3 n) {
    n /= (abs(n.x) + abs(n.y) + abs(n.z));
    n.xy = n.z >= 0 ? n.xy : OctWrapLayerPassDense(n.xy);
    return n.xy * 0.5 + 0.5;
}
LayerPassDenseOut MainLayerPassDense(float4 pos : SV_Position, float3 nrm : NORMAL, float2 uv : TEXCOORD0, float4 curClip : TEXCOORD1, float4 prevClip : TEXCOORD2) {
    LayerPassDenseOut o;
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(2.0, 2.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 1.0, albedo.a);
    o.Normal = float4(OctEncodeLayerPassDense(n), saturate(gRoughnessScale * 1.0), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.0, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
    return o;
}

struct BatchPassOut {
    float4 Albedo   : SV_Target0;
    float4 Normal   : SV_Target1;
    float4 Material : SV_Target2;
    float2 Velocity : SV_Target3;
};
float2 OctWrapBatchPass(float2 v) { return (1.0 - abs(v.yx)) * float2(v.x >= 0 ? 1 : -1, v.y >= 0 ? 1 : -1); }
float2 OctEncodeBatchPass(float3 n) {
    n /= (abs(n.x) + abs(n.y) + abs(n.z));
    n.xy = n.z >= 0 ? n.xy : OctWrapBatchPass(n.xy);
    return n.xy * 0.5 + 0.5;
}
BatchPassOut MainBatchPass(float4 pos : SV_Position, float3 nrm : NORMAL, float2 uv : TEXCOORD0, float4 curClip : TEXCOORD1, float4 prevClip : TEXCOORD2) {
    BatchPassOut o;
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(2.0, 4.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 1.0, albedo.a);
    o.Normal = float4(OctEncodeBatchPass(n), saturate(gRoughnessScale * 1.1), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.25, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
    return o;
}

struct VsOutAnchorPass { float4 pos : SV_Position; float2 uv : TEXCOORD0; };
VsOutAnchorPass FullscreenAnchorPass(uint id : SV_VertexID) {
    VsOutAnchorPass o;
    o.uv = float2((id << 1) & 2, id & 2);
    o.pos = float4(o.uv * float2(2, -2) + float2(-1, 1), 0, 1);
    return o;
}

struct VsOutBucketPassShared { float4 pos : SV_Position; float2 uv : TEXCOORD0; };
VsOutBucketPassShared FullscreenBucketPassShared(uint id : SV_VertexID) {
    VsOutBucketPassShared o;
    o.uv = float2((id << 1) & 2, id & 2);
    o.pos = float4(o.uv * float2(2, -2) + float2(-1, 1), 0, 1);
    return o;
}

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
    o.Normal = float4(OctEncodeVoicePass(n), saturate(gRoughnessScale * 1.1), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.25, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
    return o;
}

struct VsOutTokenPass { float4 pos : SV_Position; float2 uv : TEXCOORD0; };
VsOutTokenPass FullscreenTokenPass(uint id : SV_VertexID) {
    VsOutTokenPass o;
    o.uv = float2((id << 1) & 2, id & 2);
    o.pos = float4(o.uv * float2(2, -2) + float2(-1, 1), 0, 1);
    return o;
}

struct VsOutGlyphPass { float4 pos : SV_Position; float2 uv : TEXCOORD0; };
VsOutGlyphPass FullscreenGlyphPass(uint id : SV_VertexID) {
    VsOutGlyphPass o;
    o.uv = float2((id << 1) & 2, id & 2);
    o.pos = float4(o.uv * float2(2, -2) + float2(-1, 1), 0, 1);
    return o;
}

struct ContactPassMtOut {
    float4 Albedo   : SV_Target0;
    float4 Normal   : SV_Target1;
    float4 Material : SV_Target2;
    float2 Velocity : SV_Target3;
};
float2 OctWrapContactPassMt(float2 v) { return (1.0 - abs(v.yx)) * float2(v.x >= 0 ? 1 : -1, v.y >= 0 ? 1 : -1); }
float2 OctEncodeContactPassMt(float3 n) {
    n /= (abs(n.x) + abs(n.y) + abs(n.z));
    n.xy = n.z >= 0 ? n.xy : OctWrapContactPassMt(n.xy);
    return n.xy * 0.5 + 0.5;
}
ContactPassMtOut MainContactPassMt(float4 pos : SV_Position, float3 nrm : NORMAL, float2 uv : TEXCOORD0, float4 curClip : TEXCOORD1, float4 prevClip : TEXCOORD2) {
    ContactPassMtOut o;
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(4.0, 4.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 0.98, albedo.a);
    o.Normal = float4(OctEncodeContactPassMt(n), saturate(gRoughnessScale * 1.0), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.25, 0.0);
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
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(2.0, 1.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 1.0, albedo.a);
    o.Normal = float4(OctEncodeLanePass(n), saturate(gRoughnessScale * 0.9), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.25, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
    return o;
}

static const float2 kPoisson8311[128] = {
    float2(-0.78028, -0.13998), float2(0.87678, -0.07069), float2(0.84076, -0.01409),
    float2(0.70284, -0.27924), float2(-0.07496, -0.48582), float2(0.51607, -0.19406),
    float2(0.72120, 0.30134), float2(0.42269, 0.47397), float2(-0.65536, 0.40585),
    float2(-0.11154, 0.33171), float2(0.46826, -0.75082), float2(-0.40762, 0.46742),
    float2(-0.62880, -0.76766), float2(-0.00930, -0.79380), float2(0.05951, -0.72309),
    float2(-0.63205, 0.30238), float2(0.90445, 0.04638), float2(0.78576, 0.41354),
    float2(-0.45322, -0.36292), float2(-0.65902, 0.44424), float2(-0.70301, -0.09487),
    float2(-0.21207, -0.78210), float2(-0.44911, -0.82606), float2(0.14351, -0.38099),
    float2(-0.80734, 0.46947), float2(0.35792, -0.15362), float2(0.80482, 0.58015),
    float2(-0.10851, 0.00818), float2(-0.22272, -0.88984), float2(-0.65202, 0.26668),
    float2(0.06386, -0.35014), float2(0.28321, 0.28302), float2(-0.17200, 0.88118),
    float2(0.24588, 0.35419), float2(-0.56192, -0.79429), float2(0.05391, 0.82470),
    float2(0.01432, -0.32991), float2(0.62055, 0.51597), float2(-0.73982, 0.29657),
    float2(-0.12827, 0.17509), float2(-0.81992, 0.54578), float2(-0.50044, 0.34283),
    float2(-0.47470, 0.37834), float2(-0.73377, 0.43688), float2(-0.39226, 0.17319),
    float2(0.67268, 0.59330), float2(-0.01348, 0.47050), float2(-0.65437, -0.09271),
    float2(0.42414, -0.86405), float2(0.66414, -0.39503), float2(0.58970, -0.27953),
    float2(-0.09466, 0.70039), float2(0.21599, 0.33004), float2(-0.64235, 0.31563),
    float2(0.24665, -0.24894), float2(-0.79028, -0.27078), float2(0.79865, 0.09116),
    float2(0.06418, 0.42698), float2(0.57660, 0.16906), float2(-0.75344, 0.17906),
    float2(-0.22739, -0.87326), float2(0.27862, -0.57789), float2(0.89230, 0.43770),
    float2(-0.00767, -0.02228), float2(0.01912, 0.45228), float2(-0.74149, -0.48131),
    float2(0.02369, -0.90512), float2(0.69611, -0.26138), float2(0.43196, 0.74462),
    float2(-0.42067, 0.90593), float2(0.09485, 0.61302), float2(-0.03311, 0.92527),
    float2(0.14441, 0.87715), float2(-0.04481, -0.98535), float2(0.36836, 0.60438),
    float2(0.43525, -0.47411), float2(0.70941, 0.52955), float2(0.42990, -0.22852),
    float2(0.17333, -0.25448), float2(0.33867, 0.63454), float2(0.12853, 0.39118),
    float2(-0.55909, 0.41315), float2(-0.78682, -0.00277), float2(0.38232, -0.55138),
    float2(-0.78892, -0.52760), float2(-0.14377, 0.66136), float2(0.73706, 0.62638),
    float2(-0.50085, 0.07417), float2(0.58066, 0.26332), float2(-0.13090, 0.55063),
    float2(-0.89586, -0.30412), float2(0.81422, 0.44792), float2(0.65056, 0.19502),
    float2(0.75977, -0.20961), float2(-0.11002, 0.98935), float2(-0.64880, -0.16597),
    float2(-0.07784, 0.68158), float2(-0.14840, -0.21487), float2(0.79465, -0.58151),
    float2(-0.51741, -0.74827), float2(0.35058, 0.78344), float2(0.40215, 0.39391),
    float2(0.40545, -0.11066), float2(0.55208, 0.45997), float2(-0.09362, 0.38728),
    float2(-0.55915, 0.25860), float2(0.58752, -0.24854), float2(0.28464, -0.55960),
    float2(0.34293, -0.88639), float2(0.50156, -0.65015), float2(-0.15634, 0.37207),
    float2(0.00884, -0.55210), float2(0.11497, 0.17452), float2(0.58291, -0.50474),
    float2(-0.37993, -0.81756), float2(0.64092, 0.13606), float2(-0.73524, -0.37201),
    float2(-0.73973, 0.63624), float2(-0.15958, 0.29083), float2(0.29137, -0.46056),
    float2(0.26235, 0.31328), float2(-0.87984, 0.06528), float2(0.33191, 0.37422),
    float2(0.57724, -0.38050), float2(0.98123, -0.07632), float2(-0.81218, 0.01090),
    float2(-0.42229, -0.58008), float2(0.60463, 0.39236)
};

static const float2 kPoissonF787[128] = {
    float2(-0.48159, -0.62389), float2(-0.46551, 0.24158), float2(0.03468, 0.79258),
    float2(-0.68884, -0.56144), float2(0.22076, -0.00986), float2(-0.76476, 0.42992),
    float2(-0.49678, 0.32578), float2(-0.18380, 0.22801), float2(0.60496, -0.23323),
    float2(-0.21978, -0.47104), float2(-0.31527, -0.81455), float2(0.60863, 0.76171),
    float2(0.32195, -0.93516), float2(0.04663, 0.03032), float2(-0.90826, -0.09534),
    float2(-0.30022, 0.00140), float2(-0.03275, 0.56964), float2(-0.26929, 0.26448),
    float2(-0.44249, -0.86571), float2(0.12155, 0.60628), float2(-0.28816, -0.85796),
    float2(-0.74133, -0.54968), float2(-0.61923, 0.16791), float2(0.27712, -0.26706),
    float2(0.39593, -0.11934), float2(-0.52043, -0.26389), float2(-0.57180, -0.33130),
    float2(0.18093, -0.00876), float2(-0.07555, 0.36378), float2(-0.03922, -0.16879),
    float2(0.34818, -0.65121), float2(0.61574, 0.12065), float2(0.65701, 0.36107),
    float2(-0.77260, -0.07156), float2(-0.69688, -0.27852), float2(-0.31890, 0.74502),
    float2(-0.54942, -0.46572), float2(0.54086, 0.71501), float2(0.53716, -0.57400),
    float2(-0.54595, 0.57312), float2(-0.64752, 0.60510), float2(-0.38419, 0.87538),
    float2(0.80837, -0.26631), float2(0.08779, 0.60407), float2(-0.88609, 0.19923),
    float2(0.50190, -0.60915), float2(0.21037, 0.18709), float2(-0.20488, 0.76913),
    float2(-0.59065, -0.22664), float2(-0.19951, -0.90264), float2(-0.27930, -0.40944),
    float2(0.05848, 0.95710), float2(-0.20579, -0.34730), float2(-0.92163, -0.03174),
    float2(-0.80663, 0.54338), float2(-0.09812, -0.30450), float2(0.21079, 0.26672),
    float2(-0.97329, -0.12469), float2(-0.07357, 0.90294), float2(0.72029, 0.51439),
    float2(0.01226, 0.72142), float2(0.17253, 0.39375), float2(0.20146, 0.49577),
    float2(0.67818, 0.40159), float2(-0.73473, 0.25742), float2(-0.24125, 0.86933),
    float2(-0.90805, 0.13182), float2(-0.27913, 0.71225), float2(-0.33538, 0.48308),
    float2(-0.20115, -0.81398), float2(0.51593, 0.15783), float2(0.18964, 0.34341),
    float2(0.42768, 0.08680), float2(-0.90514, 0.30390), float2(0.02549, -0.11343),
    float2(0.13565, -0.45941), float2(-0.78255, -0.38287), float2(-0.15751, -0.01843),
    float2(-0.68907, 0.34602), float2(-0.82870, 0.51400), float2(0.70599, -0.12688),
    float2(-0.22493, 0.32492), float2(-0.46632, -0.68344), float2(-0.00929, 0.87819),
    float2(-0.85862, -0.16661), float2(-0.30259, -0.50365), float2(-0.12938, -0.34783),
    float2(-0.52499, -0.44002), float2(-0.11741, -0.51681), float2(-0.31938, 0.22084),
    float2(-0.10298, 0.81478), float2(-0.68287, -0.60345), float2(0.78085, 0.26699),
    float2(0.85992, -0.26942), float2(-0.34110, -0.65149), float2(-0.20775, -0.33221),
    float2(-0.54387, -0.22570), float2(-0.89102, -0.39918), float2(-0.28891, 0.51812),
    float2(-0.05763, 0.23188), float2(-0.71791, -0.39126), float2(0.62505, -0.55591),
    float2(0.89239, -0.35627), float2(0.33837, -0.08958), float2(-0.81035, -0.05409),
    float2(-0.12908, -0.71485), float2(-0.52578, 0.50020), float2(-0.33124, -0.03181),
    float2(0.90498, 0.20187), float2(-0.01126, 0.36033), float2(0.15796, -0.83597),
    float2(0.77477, -0.57096), float2(0.27434, -0.22190), float2(-0.34443, -0.26786),
    float2(0.62873, -0.00736), float2(-0.29415, -0.85702), float2(0.27936, -0.78761),
    float2(-0.04091, 0.58653), float2(0.45239, -0.88099), float2(0.43098, 0.77781),
    float2(-0.71131, -0.37091), float2(0.04284, -0.55624), float2(0.15775, -0.38973),
    float2(-0.75282, 0.55704), float2(0.32172, -0.53581), float2(-0.83589, -0.15198),
    float2(0.37369, -0.64769), float2(0.83846, -0.16611)
};

struct TicketPassOut {
    float4 Albedo   : SV_Target0;
    float4 Normal   : SV_Target1;
    float4 Material : SV_Target2;
    float2 Velocity : SV_Target3;
};
float2 OctWrapTicketPass(float2 v) { return (1.0 - abs(v.yx)) * float2(v.x >= 0 ? 1 : -1, v.y >= 0 ? 1 : -1); }
float2 OctEncodeTicketPass(float3 n) {
    n /= (abs(n.x) + abs(n.y) + abs(n.z));
    n.xy = n.z >= 0 ? n.xy : OctWrapTicketPass(n.xy);
    return n.xy * 0.5 + 0.5;
}
TicketPassOut MainTicketPass(float4 pos : SV_Position, float3 nrm : NORMAL, float2 uv : TEXCOORD0, float4 curClip : TEXCOORD1, float4 prevClip : TEXCOORD2) {
    TicketPassOut o;
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(2.0, 2.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 1.05, albedo.a);
    o.Normal = float4(OctEncodeTicketPass(n), saturate(gRoughnessScale * 1.1), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.0, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
    return o;
}

struct ShardPassLocalOut {
    float4 Albedo   : SV_Target0;
    float4 Normal   : SV_Target1;
    float4 Material : SV_Target2;
    float2 Velocity : SV_Target3;
};
float2 OctWrapShardPassLocal(float2 v) { return (1.0 - abs(v.yx)) * float2(v.x >= 0 ? 1 : -1, v.y >= 0 ? 1 : -1); }
float2 OctEncodeShardPassLocal(float3 n) {
    n /= (abs(n.x) + abs(n.y) + abs(n.z));
    n.xy = n.z >= 0 ? n.xy : OctWrapShardPassLocal(n.xy);
    return n.xy * 0.5 + 0.5;
}
ShardPassLocalOut MainShardPassLocal(float4 pos : SV_Position, float3 nrm : NORMAL, float2 uv : TEXCOORD0, float4 curClip : TEXCOORD1, float4 prevClip : TEXCOORD2) {
    ShardPassLocalOut o;
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(1.0, 2.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 1.0, albedo.a);
    o.Normal = float4(OctEncodeShardPassLocal(n), saturate(gRoughnessScale * 0.9), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.0, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
    return o;
}

struct SlotPassLiteOut {
    float4 Albedo   : SV_Target0;
    float4 Normal   : SV_Target1;
    float4 Material : SV_Target2;
    float2 Velocity : SV_Target3;
};
float2 OctWrapSlotPassLite(float2 v) { return (1.0 - abs(v.yx)) * float2(v.x >= 0 ? 1 : -1, v.y >= 0 ? 1 : -1); }
float2 OctEncodeSlotPassLite(float3 n) {
    n /= (abs(n.x) + abs(n.y) + abs(n.z));
    n.xy = n.z >= 0 ? n.xy : OctWrapSlotPassLite(n.xy);
    return n.xy * 0.5 + 0.5;
}
SlotPassLiteOut MainSlotPassLite(float4 pos : SV_Position, float3 nrm : NORMAL, float2 uv : TEXCOORD0, float4 curClip : TEXCOORD1, float4 prevClip : TEXCOORD2) {
    SlotPassLiteOut o;
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(2.0, 4.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 1.0, albedo.a);
    o.Normal = float4(OctEncodeSlotPassLite(n), saturate(gRoughnessScale * 1.1), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.25, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
    return o;
}

struct VsOutRegionPassPacked { float4 pos : SV_Position; float2 uv : TEXCOORD0; };
VsOutRegionPassPacked FullscreenRegionPassPacked(uint id : SV_VertexID) {
    VsOutRegionPassPacked o;
    o.uv = float2((id << 1) & 2, id & 2);
    o.pos = float4(o.uv * float2(2, -2) + float2(-1, 1), 0.5, 1);
    return o;
}

struct EntryPassSharedOut {
    float4 Albedo   : SV_Target0;
    float4 Normal   : SV_Target1;
    float4 Material : SV_Target2;
    float2 Velocity : SV_Target3;
};
float2 OctWrapEntryPassShared(float2 v) { return (1.0 - abs(v.yx)) * float2(v.x >= 0 ? 1 : -1, v.y >= 0 ? 1 : -1); }
float2 OctEncodeEntryPassShared(float3 n) {
    n /= (abs(n.x) + abs(n.y) + abs(n.z));
    n.xy = n.z >= 0 ? n.xy : OctWrapEntryPassShared(n.xy);
    return n.xy * 0.5 + 0.5;
}
EntryPassSharedOut MainEntryPassShared(float4 pos : SV_Position, float3 nrm : NORMAL, float2 uv : TEXCOORD0, float4 curClip : TEXCOORD1, float4 prevClip : TEXCOORD2) {
    EntryPassSharedOut o;
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(1.0, 1.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 0.98, albedo.a);
    o.Normal = float4(OctEncodeEntryPassShared(n), saturate(gRoughnessScale * 0.9), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.25, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
    return o;
}

static const float2 kPoisson3BC4[24] = {
    float2(-0.63163, 0.65400), float2(-0.14547, 0.37163), float2(-0.08614, 0.46347),
    float2(-0.37146, -0.43021), float2(0.00497, 0.29860), float2(-0.82536, 0.10525),
    float2(-0.21039, -0.54050), float2(-0.95304, 0.14174), float2(0.40748, 0.90511),
    float2(0.55846, -0.50227), float2(-0.40224, 0.75454), float2(0.02492, 0.32305),
    float2(-0.21383, -0.38480), float2(0.34367, -0.70301), float2(-0.36395, -0.12641),
    float2(-0.56938, 0.38488), float2(0.22537, -0.37717), float2(0.09524, -0.58498),
    float2(-0.01608, 0.29354), float2(0.31815, 0.63589), float2(-0.57188, -0.60120),
    float2(-0.20247, 0.82386), float2(0.64029, 0.31349), float2(0.32284, 0.63129)
};

struct VsOutRegionPass { float4 pos : SV_Position; float2 uv : TEXCOORD0; };
VsOutRegionPass FullscreenRegionPass(uint id : SV_VertexID) {
    VsOutRegionPass o;
    o.uv = float2((id << 1) & 2, id & 2);
    o.pos = float4(o.uv * float2(2, -2) + float2(-1, 1), 0, 1);
    return o;
}

struct VsOutGlyphPassLite { float4 pos : SV_Position; float2 uv : TEXCOORD0; };
VsOutGlyphPassLite FullscreenGlyphPassLite(uint id : SV_VertexID) {
    VsOutGlyphPassLite o;
    o.uv = float2((id << 1) & 2, id & 2);
    o.pos = float4(o.uv * float2(2, -2) + float2(-1, 1), 1, 1);
    return o;
}

struct VsOutIslandPassSparse { float4 pos : SV_Position; float2 uv : TEXCOORD0; };
VsOutIslandPassSparse FullscreenIslandPassSparse(uint id : SV_VertexID) {
    VsOutIslandPassSparse o;
    o.uv = float2((id << 1) & 2, id & 2);
    o.pos = float4(o.uv * float2(2, -2) + float2(-1, 1), 1, 1);
    return o;
}

static const float2 kPoisson0ED1[96] = {
    float2(0.42566, 0.37055), float2(0.96416, 0.11429), float2(0.21366, 0.53619),
    float2(-0.40507, 0.38430), float2(0.72008, 0.68979), float2(0.61215, -0.06951),
    float2(-0.01693, -0.56308), float2(-0.58096, 0.20929), float2(0.09007, 0.49363),
    float2(0.71970, 0.08082), float2(0.54881, -0.71256), float2(-0.59545, 0.39224),
    float2(-0.26697, 0.16863), float2(-0.62886, -0.66985), float2(-0.12011, -0.04097),
    float2(-0.81538, -0.34153), float2(-0.52197, 0.72466), float2(0.35652, -0.21652),
    float2(-0.53792, -0.28058), float2(-0.04464, 0.89216), float2(0.08418, -0.69481),
    float2(-0.77748, -0.11493), float2(-0.38873, -0.91612), float2(-0.63843, 0.24903),
    float2(-0.62489, 0.03172), float2(0.50768, 0.45273), float2(0.48838, 0.78608),
    float2(0.16494, 0.04458), float2(0.14864, -0.84288), float2(0.22400, -0.35020),
    float2(0.88853, -0.10452), float2(-0.41869, 0.66646), float2(-0.11164, -0.30877),
    float2(0.30335, -0.76975), float2(-0.14996, -0.01086), float2(-0.79369, 0.03513),
    float2(-0.53784, -0.24236), float2(-0.06375, -0.68823), float2(-0.46063, 0.54686),
    float2(-0.24658, 0.95686), float2(-0.84014, -0.43243), float2(0.30509, 0.51396),
    float2(0.07509, -0.17898), float2(0.78778, 0.18512), float2(-0.91846, -0.01571),
    float2(-0.26295, 0.00642), float2(0.97318, 0.17138), float2(-0.59610, -0.00616),
    float2(0.12061, 0.41307), float2(0.65557, -0.74322), float2(-0.33986, -0.20725),
    float2(-0.36572, -0.84831), float2(0.44263, 0.35414), float2(-0.25654, 0.09886),
    float2(0.17900, 0.69891), float2(0.97817, 0.15759), float2(0.10427, 0.32180),
    float2(0.71582, -0.60916), float2(-0.41387, 0.21804), float2(-0.33131, 0.06970),
    float2(-0.45691, -0.62430), float2(0.04987, 0.59983), float2(-0.77530, 0.54279),
    float2(-0.00201, -0.62970), float2(0.58160, 0.69940), float2(0.28915, 0.21090),
    float2(0.66820, 0.35811), float2(-0.95713, 0.03174), float2(-0.25151, -0.54691),
    float2(-0.41392, -0.50251), float2(0.12770, -0.34214), float2(-0.01013, 0.96569),
    float2(-0.76181, -0.48144), float2(0.54020, 0.80793), float2(0.85617, -0.47725),
    float2(0.86748, 0.21889), float2(0.50664, 0.76928), float2(0.41982, -0.74741),
    float2(-0.75563, -0.54082), float2(0.25228, 0.77633), float2(-0.44667, -0.27292),
    float2(0.30221, 0.40597), float2(0.60328, -0.34693), float2(0.56135, -0.79565),
    float2(-0.36944, -0.31555), float2(-0.41808, 0.28979), float2(-0.77144, -0.63118),
    float2(0.48763, -0.26126), float2(-0.63101, -0.55271), float2(0.52715, 0.78696),
    float2(0.03701, 0.77551), float2(-0.16122, -0.73551), float2(-0.63449, 0.18563),
    float2(-0.60128, -0.53660), float2(-0.29814, -0.10064), float2(-0.81936, 0.40132)
};

struct ReplicaPassPackedOut {
    float4 Albedo   : SV_Target0;
    float4 Normal   : SV_Target1;
    float4 Material : SV_Target2;
    float2 Velocity : SV_Target3;
};
float2 OctWrapReplicaPassPacked(float2 v) { return (1.0 - abs(v.yx)) * float2(v.x >= 0 ? 1 : -1, v.y >= 0 ? 1 : -1); }
float2 OctEncodeReplicaPassPacked(float3 n) {
    n /= (abs(n.x) + abs(n.y) + abs(n.z));
    n.xy = n.z >= 0 ? n.xy : OctWrapReplicaPassPacked(n.xy);
    return n.xy * 0.5 + 0.5;
}
ReplicaPassPackedOut MainReplicaPassPacked(float4 pos : SV_Position, float3 nrm : NORMAL, float2 uv : TEXCOORD0, float4 curClip : TEXCOORD1, float4 prevClip : TEXCOORD2) {
    ReplicaPassPackedOut o;
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(2.0, 2.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 1.05, albedo.a);
    o.Normal = float4(OctEncodeReplicaPassPacked(n), saturate(gRoughnessScale * 1.1), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.0, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
    return o;
}

