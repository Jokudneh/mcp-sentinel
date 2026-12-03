// vertex/shader_209.hlsl -- ath shader 41.30-beta
#include "/Engine/Global/common.ush"
struct PacketPassFastOut {
    float4 Albedo   : SV_Target0;
    float4 Normal   : SV_Target1;
    float4 Material : SV_Target2;
    float2 Velocity : SV_Target3;
};
float2 OctWrapPacketPassFast(float2 v) { return (1.0 - abs(v.yx)) * float2(v.x >= 0 ? 1 : -1, v.y >= 0 ? 1 : -1); }
float2 OctEncodePacketPassFast(float3 n) {
    n /= (abs(n.x) + abs(n.y) + abs(n.z));
    n.xy = n.z >= 0 ? n.xy : OctWrapPacketPassFast(n.xy);
    return n.xy * 0.5 + 0.5;
}
PacketPassFastOut MainPacketPassFast(float4 pos : SV_Position, float3 nrm : NORMAL, float2 uv : TEXCOORD0, float4 curClip : TEXCOORD1, float4 prevClip : TEXCOORD2) {
    PacketPassFastOut o;
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(4.0, 4.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 1.0, albedo.a);
    o.Normal = float4(OctEncodePacketPassFast(n), saturate(gRoughnessScale * 1.1), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.25, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
    return o;
}

struct GlyphPassOut {
    float4 Albedo   : SV_Target0;
    float4 Normal   : SV_Target1;
    float4 Material : SV_Target2;
    float2 Velocity : SV_Target3;
};
float2 OctWrapGlyphPass(float2 v) { return (1.0 - abs(v.yx)) * float2(v.x >= 0 ? 1 : -1, v.y >= 0 ? 1 : -1); }
float2 OctEncodeGlyphPass(float3 n) {
    n /= (abs(n.x) + abs(n.y) + abs(n.z));
    n.xy = n.z >= 0 ? n.xy : OctWrapGlyphPass(n.xy);
    return n.xy * 0.5 + 0.5;
}
GlyphPassOut MainGlyphPass(float4 pos : SV_Position, float3 nrm : NORMAL, float2 uv : TEXCOORD0, float4 curClip : TEXCOORD1, float4 prevClip : TEXCOORD2) {
    GlyphPassOut o;
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(2.0, 1.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 1.0, albedo.a);
    o.Normal = float4(OctEncodeGlyphPass(n), saturate(gRoughnessScale * 1.1), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.0, 0.0);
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

struct ShardPassFastOut {
    float4 Albedo   : SV_Target0;
    float4 Normal   : SV_Target1;
    float4 Material : SV_Target2;
    float2 Velocity : SV_Target3;
};
float2 OctWrapShardPassFast(float2 v) { return (1.0 - abs(v.yx)) * float2(v.x >= 0 ? 1 : -1, v.y >= 0 ? 1 : -1); }
float2 OctEncodeShardPassFast(float3 n) {
    n /= (abs(n.x) + abs(n.y) + abs(n.z));
    n.xy = n.z >= 0 ? n.xy : OctWrapShardPassFast(n.xy);
    return n.xy * 0.5 + 0.5;
}
ShardPassFastOut MainShardPassFast(float4 pos : SV_Position, float3 nrm : NORMAL, float2 uv : TEXCOORD0, float4 curClip : TEXCOORD1, float4 prevClip : TEXCOORD2) {
    ShardPassFastOut o;
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(2.0, 4.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 0.98, albedo.a);
    o.Normal = float4(OctEncodeShardPassFast(n), saturate(gRoughnessScale * 0.9), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.0, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
    return o;
}

struct VsOutTicketPassSparse { float4 pos : SV_Position; float2 uv : TEXCOORD0; };
VsOutTicketPassSparse FullscreenTicketPassSparse(uint id : SV_VertexID) {
    VsOutTicketPassSparse o;
    o.uv = float2((id << 1) & 2, id & 2);
    o.pos = float4(o.uv * float2(2, -2) + float2(-1, 1), 1, 1);
    return o;
}

struct VsOutPixelPassLinear { float4 pos : SV_Position; float2 uv : TEXCOORD0; };
VsOutPixelPassLinear FullscreenPixelPassLinear(uint id : SV_VertexID) {
    VsOutPixelPassLinear o;
    o.uv = float2((id << 1) & 2, id & 2);
    o.pos = float4(o.uv * float2(2, -2) + float2(-1, 1), 0, 1);
    return o;
}

static const float2 kPoissonFAF0[96] = {
    float2(0.52114, 0.07805), float2(0.38479, -0.15910), float2(-0.83367, -0.24646),
    float2(-0.08489, 0.00440), float2(0.69996, 0.54099), float2(0.35360, 0.35658),
    float2(-0.50143, 0.37325), float2(0.02753, -0.27161), float2(0.23605, 0.31127),
    float2(-0.22159, -0.51315), float2(0.44924, -0.16519), float2(-0.37238, 0.13345),
    float2(0.56910, -0.01462), float2(-0.31366, -0.26767), float2(-0.24961, -0.02148),
    float2(-0.57335, 0.78014), float2(0.09729, 0.41684), float2(-0.21365, 0.53476),
    float2(0.64911, 0.67640), float2(0.27561, -0.28333), float2(-0.61861, -0.62258),
    float2(0.44994, -0.09591), float2(-0.68978, -0.39974), float2(0.29558, -0.67625),
    float2(0.38951, -0.17490), float2(0.50753, -0.59753), float2(-0.20615, -0.07289),
    float2(0.34454, -0.63764), float2(0.54018, -0.78036), float2(0.34946, -0.90079),
    float2(0.06197, -0.14122), float2(0.45625, 0.04029), float2(0.66399, -0.53471),
    float2(-0.33299, -0.91515), float2(0.40293, -0.38346), float2(-0.15471, 0.31115),
    float2(-0.51351, -0.18465), float2(0.84904, -0.46981), float2(-0.23809, -0.85394),
    float2(-0.29277, -0.21131), float2(0.94085, 0.26055), float2(0.15891, -0.84967),
    float2(-0.38375, 0.22692), float2(0.13492, -0.65243), float2(0.30885, -0.85765),
    float2(-0.77268, 0.61808), float2(0.43120, 0.30941), float2(-0.14404, 0.66152),
    float2(-0.16982, 0.17442), float2(-0.83387, -0.10482), float2(-0.67295, -0.18132),
    float2(-0.05467, 0.13671), float2(-0.52044, -0.11824), float2(-0.18086, 0.83852),
    float2(-0.14032, 0.48396), float2(-0.11495, 0.71267), float2(-0.52964, -0.12778),
    float2(-0.73291, 0.67245), float2(-0.13180, 0.20284), float2(0.08572, -0.68268),
    float2(-0.44745, 0.43822), float2(0.55200, 0.13548), float2(-0.75454, 0.26053),
    float2(-0.87645, -0.23122), float2(-0.11136, -0.00762), float2(0.35195, -0.55495),
    float2(0.11038, -0.83760), float2(-0.78428, 0.09821), float2(-0.18489, -0.93379),
    float2(-0.27089, -0.64345), float2(0.30551, -0.49271), float2(0.01551, 0.20620),
    float2(-0.58352, -0.42617), float2(0.28335, -0.74050), float2(-0.61625, -0.74968),
    float2(0.38775, 0.19860), float2(-0.26937, -0.66496), float2(-0.07069, 0.78786),
    float2(-0.77536, -0.53807), float2(0.07571, -0.00807), float2(-0.06579, -0.18796),
    float2(-0.67223, 0.22385), float2(0.16326, 0.52916), float2(-0.48061, -0.09975),
    float2(0.15096, -0.35111), float2(0.05878, -0.14701), float2(-0.72218, 0.63043),
    float2(0.54776, -0.06865), float2(0.41266, 0.60089), float2(-0.22055, 0.86669),
    float2(0.12149, 0.10528), float2(-0.05686, -0.80051), float2(-0.94284, -0.25829),
    float2(0.17916, 0.20795), float2(-0.54629, 0.45617), float2(0.14860, 0.25675)
};

struct TicketPassLinearOut {
    float4 Albedo   : SV_Target0;
    float4 Normal   : SV_Target1;
    float4 Material : SV_Target2;
    float2 Velocity : SV_Target3;
};
float2 OctWrapTicketPassLinear(float2 v) { return (1.0 - abs(v.yx)) * float2(v.x >= 0 ? 1 : -1, v.y >= 0 ? 1 : -1); }
float2 OctEncodeTicketPassLinear(float3 n) {
    n /= (abs(n.x) + abs(n.y) + abs(n.z));
    n.xy = n.z >= 0 ? n.xy : OctWrapTicketPassLinear(n.xy);
    return n.xy * 0.5 + 0.5;
}
TicketPassLinearOut MainTicketPassLinear(float4 pos : SV_Position, float3 nrm : NORMAL, float2 uv : TEXCOORD0, float4 curClip : TEXCOORD1, float4 prevClip : TEXCOORD2) {
    TicketPassLinearOut o;
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(2.0, 4.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 1.05, albedo.a);
    o.Normal = float4(OctEncodeTicketPassLinear(n), saturate(gRoughnessScale * 1.1), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.0, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
    return o;
}

struct VoicePassPackedOut {
    float4 Albedo   : SV_Target0;
    float4 Normal   : SV_Target1;
    float4 Material : SV_Target2;
    float2 Velocity : SV_Target3;
};
float2 OctWrapVoicePassPacked(float2 v) { return (1.0 - abs(v.yx)) * float2(v.x >= 0 ? 1 : -1, v.y >= 0 ? 1 : -1); }
float2 OctEncodeVoicePassPacked(float3 n) {
    n /= (abs(n.x) + abs(n.y) + abs(n.z));
    n.xy = n.z >= 0 ? n.xy : OctWrapVoicePassPacked(n.xy);
    return n.xy * 0.5 + 0.5;
}
VoicePassPackedOut MainVoicePassPacked(float4 pos : SV_Position, float3 nrm : NORMAL, float2 uv : TEXCOORD0, float4 curClip : TEXCOORD1, float4 prevClip : TEXCOORD2) {
    VoicePassPackedOut o;
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(4.0, 2.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 1.05, albedo.a);
    o.Normal = float4(OctEncodeVoicePassPacked(n), saturate(gRoughnessScale * 1.0), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.0, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
    return o;
}

static const float2 kPoissonD841[96] = {
    float2(0.62242, -0.01264), float2(0.21630, 0.64722), float2(0.55235, -0.46692),
    float2(0.32000, -0.51498), float2(-0.39767, -0.11721), float2(0.82795, 0.34963),
    float2(-0.74748, 0.26985), float2(0.85705, 0.00654), float2(0.08213, -0.48619),
    float2(0.02829, 0.45856), float2(0.39030, 0.08040), float2(0.79655, 0.52688),
    float2(0.21315, 0.12755), float2(-0.06149, -0.71274), float2(0.11598, -0.77960),
    float2(-0.42588, -0.60097), float2(0.54444, 0.68808), float2(-0.03553, 0.02086),
    float2(0.89805, 0.36515), float2(-0.69556, 0.06240), float2(0.51575, -0.09122),
    float2(-0.48910, 0.55851), float2(0.52938, 0.76704), float2(-0.03927, 0.41319),
    float2(0.06962, 0.20509), float2(-0.28408, 0.56046), float2(-0.86727, 0.44501),
    float2(-0.17479, -0.14126), float2(-0.05703, 0.49634), float2(-0.23592, 0.38371),
    float2(-0.63006, 0.58877), float2(-0.45363, -0.74736), float2(0.54166, -0.27862),
    float2(0.50425, 0.64606), float2(0.59622, 0.40142), float2(-0.40537, -0.89034),
    float2(-0.28119, -0.81215), float2(-0.36953, -0.22948), float2(-0.36766, 0.30860),
    float2(-0.07979, -0.23885), float2(-0.46392, 0.02004), float2(-0.05218, 0.17844),
    float2(-0.45860, -0.80233), float2(0.54367, -0.15368), float2(0.06120, -0.00355),
    float2(-0.04102, 0.93984), float2(0.10915, 0.67423), float2(-0.57400, 0.80564),
    float2(-0.77449, 0.42805), float2(0.78972, -0.39083), float2(0.04005, -0.03823),
    float2(-0.56217, -0.05540), float2(0.12244, -0.45708), float2(0.20327, 0.31900),
    float2(-0.82759, -0.30714), float2(0.58459, 0.39546), float2(-0.02494, -0.93413),
    float2(0.62307, 0.73988), float2(-0.03104, 0.14824), float2(0.28673, 0.17580),
    float2(0.45706, -0.88913), float2(-0.44699, -0.56425), float2(0.48604, -0.06535),
    float2(-0.27153, -0.88460), float2(0.66202, -0.55077), float2(-0.47108, 0.51969),
    float2(-0.20245, -0.22050), float2(0.36534, 0.90418), float2(-0.87895, 0.00188),
    float2(0.02712, -0.69745), float2(-0.71401, 0.59424), float2(-0.04297, -0.97130),
    float2(0.55567, -0.17095), float2(0.80081, 0.41755), float2(-0.55376, 0.37212),
    float2(0.33309, 0.87456), float2(-0.75035, -0.15793), float2(0.23308, 0.23407),
    float2(-0.13143, 0.80042), float2(-0.22193, -0.76544), float2(0.06751, -0.90645),
    float2(0.39250, -0.26021), float2(0.06456, 0.33068), float2(0.17786, -0.20515),
    float2(0.90570, -0.28291), float2(-0.43002, 0.60034), float2(0.30394, 0.16832),
    float2(-0.54642, 0.57103), float2(0.86071, -0.08670), float2(-0.29904, 0.73897),
    float2(-0.24390, 0.30662), float2(0.04166, 0.19282), float2(0.86246, -0.46405),
    float2(0.31823, 0.16193), float2(-0.53851, -0.75053), float2(0.35960, 0.05911)
};

struct FramePassOut {
    float4 Albedo   : SV_Target0;
    float4 Normal   : SV_Target1;
    float4 Material : SV_Target2;
    float2 Velocity : SV_Target3;
};
float2 OctWrapFramePass(float2 v) { return (1.0 - abs(v.yx)) * float2(v.x >= 0 ? 1 : -1, v.y >= 0 ? 1 : -1); }
float2 OctEncodeFramePass(float3 n) {
    n /= (abs(n.x) + abs(n.y) + abs(n.z));
    n.xy = n.z >= 0 ? n.xy : OctWrapFramePass(n.xy);
    return n.xy * 0.5 + 0.5;
}
FramePassOut MainFramePass(float4 pos : SV_Position, float3 nrm : NORMAL, float2 uv : TEXCOORD0, float4 curClip : TEXCOORD1, float4 prevClip : TEXCOORD2) {
    FramePassOut o;
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(4.0, 2.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 1.05, albedo.a);
    o.Normal = float4(OctEncodeFramePass(n), saturate(gRoughnessScale * 0.9), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.25, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
    return o;
}

struct VsOutSpanPassPacked { float4 pos : SV_Position; float2 uv : TEXCOORD0; };
VsOutSpanPassPacked FullscreenSpanPassPacked(uint id : SV_VertexID) {
    VsOutSpanPassPacked o;
    o.uv = float2((id << 1) & 2, id & 2);
    o.pos = float4(o.uv * float2(2, -2) + float2(-1, 1), 0, 1);
    return o;
}

struct CursorPassOut {
    float4 Albedo   : SV_Target0;
    float4 Normal   : SV_Target1;
    float4 Material : SV_Target2;
    float2 Velocity : SV_Target3;
};
float2 OctWrapCursorPass(float2 v) { return (1.0 - abs(v.yx)) * float2(v.x >= 0 ? 1 : -1, v.y >= 0 ? 1 : -1); }
float2 OctEncodeCursorPass(float3 n) {
    n /= (abs(n.x) + abs(n.y) + abs(n.z));
    n.xy = n.z >= 0 ? n.xy : OctWrapCursorPass(n.xy);
    return n.xy * 0.5 + 0.5;
}
CursorPassOut MainCursorPass(float4 pos : SV_Position, float3 nrm : NORMAL, float2 uv : TEXCOORD0, float4 curClip : TEXCOORD1, float4 prevClip : TEXCOORD2) {
    CursorPassOut o;
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(2.0, 4.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 0.98, albedo.a);
    o.Normal = float4(OctEncodeCursorPass(n), saturate(gRoughnessScale * 1.0), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.0, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
    return o;
}

struct TicketPassFastOut {
    float4 Albedo   : SV_Target0;
    float4 Normal   : SV_Target1;
    float4 Material : SV_Target2;
    float2 Velocity : SV_Target3;
};
float2 OctWrapTicketPassFast(float2 v) { return (1.0 - abs(v.yx)) * float2(v.x >= 0 ? 1 : -1, v.y >= 0 ? 1 : -1); }
float2 OctEncodeTicketPassFast(float3 n) {
    n /= (abs(n.x) + abs(n.y) + abs(n.z));
    n.xy = n.z >= 0 ? n.xy : OctWrapTicketPassFast(n.xy);
    return n.xy * 0.5 + 0.5;
}
TicketPassFastOut MainTicketPassFast(float4 pos : SV_Position, float3 nrm : NORMAL, float2 uv : TEXCOORD0, float4 curClip : TEXCOORD1, float4 prevClip : TEXCOORD2) {
    TicketPassFastOut o;
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(2.0, 4.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 0.98, albedo.a);
    o.Normal = float4(OctEncodeTicketPassFast(n), saturate(gRoughnessScale * 1.1), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.25, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
    return o;
}

struct GlyphPassFastOut {
    float4 Albedo   : SV_Target0;
    float4 Normal   : SV_Target1;
    float4 Material : SV_Target2;
    float2 Velocity : SV_Target3;
};
float2 OctWrapGlyphPassFast(float2 v) { return (1.0 - abs(v.yx)) * float2(v.x >= 0 ? 1 : -1, v.y >= 0 ? 1 : -1); }
float2 OctEncodeGlyphPassFast(float3 n) {
    n /= (abs(n.x) + abs(n.y) + abs(n.z));
    n.xy = n.z >= 0 ? n.xy : OctWrapGlyphPassFast(n.xy);
    return n.xy * 0.5 + 0.5;
}
GlyphPassFastOut MainGlyphPassFast(float4 pos : SV_Position, float3 nrm : NORMAL, float2 uv : TEXCOORD0, float4 curClip : TEXCOORD1, float4 prevClip : TEXCOORD2) {
    GlyphPassFastOut o;
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(2.0, 4.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 1.05, albedo.a);
    o.Normal = float4(OctEncodeGlyphPassFast(n), saturate(gRoughnessScale * 1.1), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.25, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
    return o;
}

static const float2 kPoisson0141[24] = {
    float2(-0.76887, -0.38448), float2(0.61088, 0.08869), float2(-0.03426, 0.05152),
    float2(0.29442, -0.76987), float2(-0.05143, -0.10704), float2(-0.79453, -0.13128),
    float2(-0.10783, 0.70329), float2(0.49776, 0.41091), float2(0.34744, 0.04590),
    float2(0.02148, 0.03795), float2(-0.45785, 0.38663), float2(0.38781, 0.02165),
    float2(-0.03644, 0.26104), float2(0.19156, -0.90490), float2(0.90765, 0.25312),
    float2(0.05603, 0.96140), float2(0.48962, -0.30422), float2(-0.06368, -0.72342),
    float2(0.43899, -0.71667), float2(0.28317, -0.57193), float2(0.52899, -0.24691),
    float2(0.00480, 0.79365), float2(-0.03983, -0.53168), float2(0.70018, -0.09439)
};

struct VsOutTokenPassFast { float4 pos : SV_Position; float2 uv : TEXCOORD0; };
VsOutTokenPassFast FullscreenTokenPassFast(uint id : SV_VertexID) {
    VsOutTokenPassFast o;
    o.uv = float2((id << 1) & 2, id & 2);
    o.pos = float4(o.uv * float2(2, -2) + float2(-1, 1), 0, 1);
    return o;
}

struct ChunkPassOut {
    float4 Albedo   : SV_Target0;
    float4 Normal   : SV_Target1;
    float4 Material : SV_Target2;
    float2 Velocity : SV_Target3;
};
float2 OctWrapChunkPass(float2 v) { return (1.0 - abs(v.yx)) * float2(v.x >= 0 ? 1 : -1, v.y >= 0 ? 1 : -1); }
float2 OctEncodeChunkPass(float3 n) {
    n /= (abs(n.x) + abs(n.y) + abs(n.z));
    n.xy = n.z >= 0 ? n.xy : OctWrapChunkPass(n.xy);
    return n.xy * 0.5 + 0.5;
}
ChunkPassOut MainChunkPass(float4 pos : SV_Position, float3 nrm : NORMAL, float2 uv : TEXCOORD0, float4 curClip : TEXCOORD1, float4 prevClip : TEXCOORD2) {
    ChunkPassOut o;
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(2.0, 1.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 1.05, albedo.a);
    o.Normal = float4(OctEncodeChunkPass(n), saturate(gRoughnessScale * 0.9), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.25, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
    return o;
}

struct ContactPassOrderedOut {
    float4 Albedo   : SV_Target0;
    float4 Normal   : SV_Target1;
    float4 Material : SV_Target2;
    float2 Velocity : SV_Target3;
};
float2 OctWrapContactPassOrdered(float2 v) { return (1.0 - abs(v.yx)) * float2(v.x >= 0 ? 1 : -1, v.y >= 0 ? 1 : -1); }
float2 OctEncodeContactPassOrdered(float3 n) {
    n /= (abs(n.x) + abs(n.y) + abs(n.z));
    n.xy = n.z >= 0 ? n.xy : OctWrapContactPassOrdered(n.xy);
    return n.xy * 0.5 + 0.5;
}
ContactPassOrderedOut MainContactPassOrdered(float4 pos : SV_Position, float3 nrm : NORMAL, float2 uv : TEXCOORD0, float4 curClip : TEXCOORD1, float4 prevClip : TEXCOORD2) {
    ContactPassOrderedOut o;
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(4.0, 2.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 0.98, albedo.a);
    o.Normal = float4(OctEncodeContactPassOrdered(n), saturate(gRoughnessScale * 1.0), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.25, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
    return o;
}

struct VsOutVoicePass { float4 pos : SV_Position; float2 uv : TEXCOORD0; };
VsOutVoicePass FullscreenVoicePass(uint id : SV_VertexID) {
    VsOutVoicePass o;
    o.uv = float2((id << 1) & 2, id & 2);
    o.pos = float4(o.uv * float2(2, -2) + float2(-1, 1), 0.5, 1);
    return o;
}

