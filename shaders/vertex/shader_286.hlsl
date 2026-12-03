// vertex/shader_286.hlsl -- ath shader 41.30-beta
#include "/Engine/Global/common.ush"
struct VsOutIslandPass { float4 pos : SV_Position; float2 uv : TEXCOORD0; };
VsOutIslandPass FullscreenIslandPass(uint id : SV_VertexID) {
    VsOutIslandPass o;
    o.uv = float2((id << 1) & 2, id & 2);
    o.pos = float4(o.uv * float2(2, -2) + float2(-1, 1), 0, 1);
    return o;
}

struct SpanPassOut {
    float4 Albedo   : SV_Target0;
    float4 Normal   : SV_Target1;
    float4 Material : SV_Target2;
    float2 Velocity : SV_Target3;
};
float2 OctWrapSpanPass(float2 v) { return (1.0 - abs(v.yx)) * float2(v.x >= 0 ? 1 : -1, v.y >= 0 ? 1 : -1); }
float2 OctEncodeSpanPass(float3 n) {
    n /= (abs(n.x) + abs(n.y) + abs(n.z));
    n.xy = n.z >= 0 ? n.xy : OctWrapSpanPass(n.xy);
    return n.xy * 0.5 + 0.5;
}
SpanPassOut MainSpanPass(float4 pos : SV_Position, float3 nrm : NORMAL, float2 uv : TEXCOORD0, float4 curClip : TEXCOORD1, float4 prevClip : TEXCOORD2) {
    SpanPassOut o;
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(4.0, 4.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 1.0, albedo.a);
    o.Normal = float4(OctEncodeSpanPass(n), saturate(gRoughnessScale * 0.9), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.0, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
    return o;
}

struct EntryPassOut {
    float4 Albedo   : SV_Target0;
    float4 Normal   : SV_Target1;
    float4 Material : SV_Target2;
    float2 Velocity : SV_Target3;
};
float2 OctWrapEntryPass(float2 v) { return (1.0 - abs(v.yx)) * float2(v.x >= 0 ? 1 : -1, v.y >= 0 ? 1 : -1); }
float2 OctEncodeEntryPass(float3 n) {
    n /= (abs(n.x) + abs(n.y) + abs(n.z));
    n.xy = n.z >= 0 ? n.xy : OctWrapEntryPass(n.xy);
    return n.xy * 0.5 + 0.5;
}
EntryPassOut MainEntryPass(float4 pos : SV_Position, float3 nrm : NORMAL, float2 uv : TEXCOORD0, float4 curClip : TEXCOORD1, float4 prevClip : TEXCOORD2) {
    EntryPassOut o;
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(4.0, 1.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 0.98, albedo.a);
    o.Normal = float4(OctEncodeEntryPass(n), saturate(gRoughnessScale * 0.9), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.0, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
    return o;
}

struct VsOutLanePass { float4 pos : SV_Position; float2 uv : TEXCOORD0; };
VsOutLanePass FullscreenLanePass(uint id : SV_VertexID) {
    VsOutLanePass o;
    o.uv = float2((id << 1) & 2, id & 2);
    o.pos = float4(o.uv * float2(2, -2) + float2(-1, 1), 1, 1);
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
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(1.0, 1.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 1.0, albedo.a);
    o.Normal = float4(OctEncodeHandlePassOrdered(n), saturate(gRoughnessScale * 0.9), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.0, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
    return o;
}

struct VsOutIslandPassDense { float4 pos : SV_Position; float2 uv : TEXCOORD0; };
VsOutIslandPassDense FullscreenIslandPassDense(uint id : SV_VertexID) {
    VsOutIslandPassDense o;
    o.uv = float2((id << 1) & 2, id & 2);
    o.pos = float4(o.uv * float2(2, -2) + float2(-1, 1), 0, 1);
    return o;
}

static const float2 kPoisson6BEE[96] = {
    float2(-0.58435, 0.23097), float2(0.22766, 0.36972), float2(-0.94393, -0.28863),
    float2(0.58704, 0.62056), float2(0.78500, -0.33865), float2(0.50947, 0.83245),
    float2(0.85693, -0.39253), float2(-0.45962, 0.79751), float2(-0.88949, -0.04050),
    float2(0.10509, 0.11792), float2(-0.36649, 0.24731), float2(-0.33533, 0.12786),
    float2(-0.21145, -0.16900), float2(0.26395, -0.45958), float2(0.72221, -0.06476),
    float2(0.10759, 0.27852), float2(0.36232, 0.84385), float2(-0.52132, -0.48048),
    float2(0.73239, 0.35604), float2(-0.05010, 0.05625), float2(-0.88798, -0.44313),
    float2(0.96092, -0.24599), float2(-0.74381, 0.60436), float2(-0.16019, -0.33885),
    float2(0.29379, 0.86189), float2(-0.40419, 0.58607), float2(0.81431, -0.13124),
    float2(-0.03440, -0.19581), float2(-0.85973, -0.12896), float2(0.61325, -0.62819),
    float2(0.12248, 0.36626), float2(-0.72570, 0.60786), float2(0.31678, -0.94484),
    float2(0.28066, 0.70679), float2(-0.46640, 0.75944), float2(-0.18314, 0.14084),
    float2(-0.62696, 0.32048), float2(-0.13302, 0.34446), float2(0.82551, 0.03095),
    float2(-0.53836, 0.69711), float2(0.38877, -0.79080), float2(0.50368, -0.33340),
    float2(-0.69840, 0.07574), float2(-0.17856, 0.43195), float2(-0.42004, -0.74425),
    float2(-0.65202, 0.64983), float2(0.40302, 0.27609), float2(0.69751, -0.15346),
    float2(-0.16958, -0.65468), float2(-0.89553, -0.12096), float2(0.05737, 0.65096),
    float2(0.39926, -0.06220), float2(0.96757, -0.18078), float2(0.32420, -0.62716),
    float2(-0.70144, 0.56993), float2(0.18525, -0.52249), float2(-0.27636, -0.06646),
    float2(0.21373, -0.23310), float2(-0.18043, 0.26330), float2(0.45428, -0.55760),
    float2(-0.36306, 0.12822), float2(0.14275, -0.67434), float2(-0.25643, 0.87162),
    float2(-0.04332, 0.80256), float2(-0.14603, -0.36571), float2(-0.10836, -0.74341),
    float2(0.71132, -0.32230), float2(-0.31619, 0.48946), float2(0.79274, 0.02050),
    float2(-0.57697, -0.81359), float2(0.28466, 0.50514), float2(-0.20291, 0.15557),
    float2(0.90960, 0.39393), float2(-0.06771, 0.54495), float2(0.00654, 0.36798),
    float2(-0.58936, 0.46469), float2(0.32801, -0.00877), float2(0.07722, -0.57238),
    float2(0.75475, 0.19603), float2(0.90626, -0.25957), float2(-0.34375, -0.20418),
    float2(0.49238, 0.49230), float2(-0.46684, -0.70444), float2(-0.53328, 0.08167),
    float2(-0.06134, 0.46141), float2(-0.29231, -0.87939), float2(0.07893, 0.00153),
    float2(0.12408, -0.63038), float2(-0.67021, 0.74047), float2(-0.82311, 0.47457),
    float2(0.54588, 0.64465), float2(0.59056, -0.31834), float2(-0.41031, 0.02840),
    float2(0.42521, 0.63273), float2(-0.24997, -0.22375), float2(0.29380, -0.72258)
};

static const float2 kPoisson5AFD[64] = {
    float2(0.88305, -0.28117), float2(-0.92122, 0.09736), float2(-0.90508, -0.02772),
    float2(-0.15851, -0.76033), float2(-0.07281, 0.23187), float2(-0.06049, -0.60555),
    float2(0.20787, 0.78262), float2(0.52284, 0.71024), float2(-0.39618, 0.61237),
    float2(0.21266, -0.77650), float2(0.43182, 0.52089), float2(-0.61204, -0.35301),
    float2(-0.83631, 0.13011), float2(0.37779, 0.77774), float2(0.11606, -0.42778),
    float2(0.12843, -0.44460), float2(0.04469, 0.60039), float2(-0.46728, -0.32112),
    float2(-0.61818, 0.34632), float2(-0.02549, 0.19343), float2(-0.52070, -0.20741),
    float2(-0.30780, -0.42769), float2(0.25931, 0.31416), float2(-0.31597, 0.91653),
    float2(-0.03717, 0.09717), float2(-0.67226, 0.36761), float2(0.43529, 0.45689),
    float2(0.65941, -0.34191), float2(0.09195, 0.91104), float2(0.64602, 0.62747),
    float2(0.60535, 0.02759), float2(-0.47377, 0.39329), float2(0.39820, 0.81578),
    float2(0.56585, 0.69438), float2(0.15761, -0.07789), float2(0.57284, 0.18986),
    float2(-0.59482, 0.45320), float2(0.37209, 0.20793), float2(0.10429, 0.00571),
    float2(0.51464, 0.47844), float2(0.73593, 0.13291), float2(0.30787, -0.38902),
    float2(0.51395, 0.67639), float2(0.74669, 0.14617), float2(-0.67549, -0.15796),
    float2(-0.03189, 0.73765), float2(-0.07799, 0.23018), float2(0.66309, 0.54326),
    float2(0.35497, -0.90654), float2(-0.48484, 0.08866), float2(-0.29642, -0.86979),
    float2(-0.27652, 0.28271), float2(-0.72454, -0.21307), float2(0.14251, -0.74597),
    float2(-0.41010, 0.43163), float2(0.19388, 0.39620), float2(-0.42998, 0.24696),
    float2(-0.79331, -0.28482), float2(-0.47849, 0.71267), float2(-0.66340, 0.29345),
    float2(-0.76006, -0.62623), float2(0.66087, -0.39537), float2(0.10256, 0.94309),
    float2(0.89036, 0.10772)
};

struct VsOutFramePassLocal { float4 pos : SV_Position; float2 uv : TEXCOORD0; };
VsOutFramePassLocal FullscreenFramePassLocal(uint id : SV_VertexID) {
    VsOutFramePassLocal o;
    o.uv = float2((id << 1) & 2, id & 2);
    o.pos = float4(o.uv * float2(2, -2) + float2(-1, 1), 1, 1);
    return o;
}

struct VsOutCursorPassLite { float4 pos : SV_Position; float2 uv : TEXCOORD0; };
VsOutCursorPassLite FullscreenCursorPassLite(uint id : SV_VertexID) {
    VsOutCursorPassLite o;
    o.uv = float2((id << 1) & 2, id & 2);
    o.pos = float4(o.uv * float2(2, -2) + float2(-1, 1), 0, 1);
    return o;
}

struct VsOutAnchorPassLocal { float4 pos : SV_Position; float2 uv : TEXCOORD0; };
VsOutAnchorPassLocal FullscreenAnchorPassLocal(uint id : SV_VertexID) {
    VsOutAnchorPassLocal o;
    o.uv = float2((id << 1) & 2, id & 2);
    o.pos = float4(o.uv * float2(2, -2) + float2(-1, 1), 1, 1);
    return o;
}

static const float2 kPoisson02A0[24] = {
    float2(-0.90951, -0.19754), float2(-0.57777, -0.27317), float2(0.44615, 0.43737),
    float2(-0.63451, 0.68311), float2(-0.79455, 0.01432), float2(-0.58791, -0.45740),
    float2(0.25651, 0.77690), float2(0.39899, -0.58788), float2(-0.03133, -0.06498),
    float2(-0.37259, 0.71315), float2(0.23456, 0.43575), float2(0.75538, -0.41107),
    float2(0.10948, -0.12044), float2(-0.50115, 0.09385), float2(-0.41020, -0.58830),
    float2(0.34518, -0.63660), float2(0.10527, 0.89377), float2(-0.05321, 0.30292),
    float2(-0.09485, 0.91581), float2(0.05675, 0.74895), float2(0.05957, 0.33221),
    float2(-0.70395, -0.33809), float2(0.86529, 0.19869), float2(0.53337, -0.64613)
};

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
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(2.0, 1.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 1.0, albedo.a);
    o.Normal = float4(OctEncodeBatchPass(n), saturate(gRoughnessScale * 1.0), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.0, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
    return o;
}

struct PixelPassExOut {
    float4 Albedo   : SV_Target0;
    float4 Normal   : SV_Target1;
    float4 Material : SV_Target2;
    float2 Velocity : SV_Target3;
};
float2 OctWrapPixelPassEx(float2 v) { return (1.0 - abs(v.yx)) * float2(v.x >= 0 ? 1 : -1, v.y >= 0 ? 1 : -1); }
float2 OctEncodePixelPassEx(float3 n) {
    n /= (abs(n.x) + abs(n.y) + abs(n.z));
    n.xy = n.z >= 0 ? n.xy : OctWrapPixelPassEx(n.xy);
    return n.xy * 0.5 + 0.5;
}
PixelPassExOut MainPixelPassEx(float4 pos : SV_Position, float3 nrm : NORMAL, float2 uv : TEXCOORD0, float4 curClip : TEXCOORD1, float4 prevClip : TEXCOORD2) {
    PixelPassExOut o;
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(4.0, 4.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 1.0, albedo.a);
    o.Normal = float4(OctEncodePixelPassEx(n), saturate(gRoughnessScale * 1.0), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.0, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
    return o;
}

struct VsOutVoicePass { float4 pos : SV_Position; float2 uv : TEXCOORD0; };
VsOutVoicePass FullscreenVoicePass(uint id : SV_VertexID) {
    VsOutVoicePass o;
    o.uv = float2((id << 1) & 2, id & 2);
    o.pos = float4(o.uv * float2(2, -2) + float2(-1, 1), 0, 1);
    return o;
}

struct LayerPassLinearOut {
    float4 Albedo   : SV_Target0;
    float4 Normal   : SV_Target1;
    float4 Material : SV_Target2;
    float2 Velocity : SV_Target3;
};
float2 OctWrapLayerPassLinear(float2 v) { return (1.0 - abs(v.yx)) * float2(v.x >= 0 ? 1 : -1, v.y >= 0 ? 1 : -1); }
float2 OctEncodeLayerPassLinear(float3 n) {
    n /= (abs(n.x) + abs(n.y) + abs(n.z));
    n.xy = n.z >= 0 ? n.xy : OctWrapLayerPassLinear(n.xy);
    return n.xy * 0.5 + 0.5;
}
LayerPassLinearOut MainLayerPassLinear(float4 pos : SV_Position, float3 nrm : NORMAL, float2 uv : TEXCOORD0, float4 curClip : TEXCOORD1, float4 prevClip : TEXCOORD2) {
    LayerPassLinearOut o;
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(2.0, 4.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 0.98, albedo.a);
    o.Normal = float4(OctEncodeLayerPassLinear(n), saturate(gRoughnessScale * 1.0), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.0, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
    return o;
}

struct VsOutContactPass { float4 pos : SV_Position; float2 uv : TEXCOORD0; };
VsOutContactPass FullscreenContactPass(uint id : SV_VertexID) {
    VsOutContactPass o;
    o.uv = float2((id << 1) & 2, id & 2);
    o.pos = float4(o.uv * float2(2, -2) + float2(-1, 1), 0.5, 1);
    return o;
}

struct VsOutNodePassOrdered { float4 pos : SV_Position; float2 uv : TEXCOORD0; };
VsOutNodePassOrdered FullscreenNodePassOrdered(uint id : SV_VertexID) {
    VsOutNodePassOrdered o;
    o.uv = float2((id << 1) & 2, id & 2);
    o.pos = float4(o.uv * float2(2, -2) + float2(-1, 1), 0, 1);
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
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(1.0, 1.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 1.0, albedo.a);
    o.Normal = float4(OctEncodeTicketPassFast(n), saturate(gRoughnessScale * 0.9), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.0, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
    return o;
}

struct VsOutTicketPass { float4 pos : SV_Position; float2 uv : TEXCOORD0; };
VsOutTicketPass FullscreenTicketPass(uint id : SV_VertexID) {
    VsOutTicketPass o;
    o.uv = float2((id << 1) & 2, id & 2);
    o.pos = float4(o.uv * float2(2, -2) + float2(-1, 1), 1, 1);
    return o;
}

struct ChannelPassMtOut {
    float4 Albedo   : SV_Target0;
    float4 Normal   : SV_Target1;
    float4 Material : SV_Target2;
    float2 Velocity : SV_Target3;
};
float2 OctWrapChannelPassMt(float2 v) { return (1.0 - abs(v.yx)) * float2(v.x >= 0 ? 1 : -1, v.y >= 0 ? 1 : -1); }
float2 OctEncodeChannelPassMt(float3 n) {
    n /= (abs(n.x) + abs(n.y) + abs(n.z));
    n.xy = n.z >= 0 ? n.xy : OctWrapChannelPassMt(n.xy);
    return n.xy * 0.5 + 0.5;
}
ChannelPassMtOut MainChannelPassMt(float4 pos : SV_Position, float3 nrm : NORMAL, float2 uv : TEXCOORD0, float4 curClip : TEXCOORD1, float4 prevClip : TEXCOORD2) {
    ChannelPassMtOut o;
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(1.0, 2.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 1.0, albedo.a);
    o.Normal = float4(OctEncodeChannelPassMt(n), saturate(gRoughnessScale * 1.0), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.0, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
    return o;
}

struct EpochPassFastOut {
    float4 Albedo   : SV_Target0;
    float4 Normal   : SV_Target1;
    float4 Material : SV_Target2;
    float2 Velocity : SV_Target3;
};
float2 OctWrapEpochPassFast(float2 v) { return (1.0 - abs(v.yx)) * float2(v.x >= 0 ? 1 : -1, v.y >= 0 ? 1 : -1); }
float2 OctEncodeEpochPassFast(float3 n) {
    n /= (abs(n.x) + abs(n.y) + abs(n.z));
    n.xy = n.z >= 0 ? n.xy : OctWrapEpochPassFast(n.xy);
    return n.xy * 0.5 + 0.5;
}
EpochPassFastOut MainEpochPassFast(float4 pos : SV_Position, float3 nrm : NORMAL, float2 uv : TEXCOORD0, float4 curClip : TEXCOORD1, float4 prevClip : TEXCOORD2) {
    EpochPassFastOut o;
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(2.0, 1.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 1.05, albedo.a);
    o.Normal = float4(OctEncodeEpochPassFast(n), saturate(gRoughnessScale * 1.0), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.25, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
    return o;
}

struct BonePassMtOut {
    float4 Albedo   : SV_Target0;
    float4 Normal   : SV_Target1;
    float4 Material : SV_Target2;
    float2 Velocity : SV_Target3;
};
float2 OctWrapBonePassMt(float2 v) { return (1.0 - abs(v.yx)) * float2(v.x >= 0 ? 1 : -1, v.y >= 0 ? 1 : -1); }
float2 OctEncodeBonePassMt(float3 n) {
    n /= (abs(n.x) + abs(n.y) + abs(n.z));
    n.xy = n.z >= 0 ? n.xy : OctWrapBonePassMt(n.xy);
    return n.xy * 0.5 + 0.5;
}
BonePassMtOut MainBonePassMt(float4 pos : SV_Position, float3 nrm : NORMAL, float2 uv : TEXCOORD0, float4 curClip : TEXCOORD1, float4 prevClip : TEXCOORD2) {
    BonePassMtOut o;
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(1.0, 2.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 1.0, albedo.a);
    o.Normal = float4(OctEncodeBonePassMt(n), saturate(gRoughnessScale * 1.0), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.25, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
    return o;
}

static const float2 kPoissonAD09[24] = {
    float2(-0.06539, -0.89387), float2(0.16634, -0.91071), float2(0.45778, 0.12640),
    float2(-0.59517, -0.23752), float2(0.31775, 0.10555), float2(-0.01125, 0.57221),
    float2(-0.45497, 0.82100), float2(0.45576, -0.14022), float2(-0.63333, -0.63697),
    float2(0.79776, -0.45500), float2(-0.70960, 0.25036), float2(0.45449, 0.55456),
    float2(0.40177, -0.61649), float2(-0.05993, -0.67218), float2(-0.91861, -0.20346),
    float2(-0.41673, 0.37277), float2(0.43526, -0.87611), float2(-0.65924, 0.54950),
    float2(-0.80334, -0.30825), float2(-0.25561, 0.37544), float2(-0.75324, 0.38095),
    float2(0.30658, 0.07206), float2(0.99015, -0.00347), float2(-0.50237, 0.73407)
};

struct ChunkPassLiteOut {
    float4 Albedo   : SV_Target0;
    float4 Normal   : SV_Target1;
    float4 Material : SV_Target2;
    float2 Velocity : SV_Target3;
};
float2 OctWrapChunkPassLite(float2 v) { return (1.0 - abs(v.yx)) * float2(v.x >= 0 ? 1 : -1, v.y >= 0 ? 1 : -1); }
float2 OctEncodeChunkPassLite(float3 n) {
    n /= (abs(n.x) + abs(n.y) + abs(n.z));
    n.xy = n.z >= 0 ? n.xy : OctWrapChunkPassLite(n.xy);
    return n.xy * 0.5 + 0.5;
}
ChunkPassLiteOut MainChunkPassLite(float4 pos : SV_Position, float3 nrm : NORMAL, float2 uv : TEXCOORD0, float4 curClip : TEXCOORD1, float4 prevClip : TEXCOORD2) {
    ChunkPassLiteOut o;
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(1.0, 4.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 1.0, albedo.a);
    o.Normal = float4(OctEncodeChunkPassLite(n), saturate(gRoughnessScale * 1.0), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.0, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
    return o;
}

