// vertex/shader_118.hlsl -- ath shader 41.30-beta
#include "/Engine/Global/common.ush"
struct LayerPassOut {
    float4 Albedo   : SV_Target0;
    float4 Normal   : SV_Target1;
    float4 Material : SV_Target2;
    float2 Velocity : SV_Target3;
};
float2 OctWrapLayerPass(float2 v) { return (1.0 - abs(v.yx)) * float2(v.x >= 0 ? 1 : -1, v.y >= 0 ? 1 : -1); }
float2 OctEncodeLayerPass(float3 n) {
    n /= (abs(n.x) + abs(n.y) + abs(n.z));
    n.xy = n.z >= 0 ? n.xy : OctWrapLayerPass(n.xy);
    return n.xy * 0.5 + 0.5;
}
LayerPassOut MainLayerPass(float4 pos : SV_Position, float3 nrm : NORMAL, float2 uv : TEXCOORD0, float4 curClip : TEXCOORD1, float4 prevClip : TEXCOORD2) {
    LayerPassOut o;
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(2.0, 4.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 1.05, albedo.a);
    o.Normal = float4(OctEncodeLayerPass(n), saturate(gRoughnessScale * 1.1), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.0, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
    return o;
}

static const float2 kPoissonB9F0[64] = {
    float2(-0.34784, -0.15031), float2(-0.75923, -0.07965), float2(-0.49988, 0.70754),
    float2(0.06504, 0.74279), float2(-0.42554, 0.78411), float2(-0.33531, 0.31787),
    float2(0.01546, -0.20417), float2(-0.22062, -0.97331), float2(0.23085, 0.10827),
    float2(0.47522, -0.84418), float2(-0.81235, -0.21465), float2(0.58597, 0.09680),
    float2(-0.74476, -0.65298), float2(-0.57699, 0.70089), float2(0.41175, -0.34921),
    float2(-0.10942, 0.40140), float2(0.02108, 0.96906), float2(-0.82552, 0.54346),
    float2(-0.31117, 0.04815), float2(0.08320, -0.50903), float2(0.61397, -0.02938),
    float2(0.54594, -0.09261), float2(-0.05026, 0.48242), float2(-0.63155, 0.73822),
    float2(-0.07924, -0.02652), float2(0.83208, -0.50012), float2(0.14439, 0.24274),
    float2(0.06095, 0.81231), float2(0.65646, 0.49103), float2(-0.30917, 0.36183),
    float2(0.73488, -0.31800), float2(0.92590, -0.35694), float2(0.26525, 0.68011),
    float2(-0.43159, 0.36479), float2(-0.77797, -0.62769), float2(0.55607, -0.29611),
    float2(0.65560, -0.40821), float2(0.64384, -0.61904), float2(0.20755, 0.45526),
    float2(0.28542, 0.69068), float2(0.04400, -0.04727), float2(0.02577, 0.14363),
    float2(0.51217, 0.23256), float2(-0.01727, -0.25445), float2(-0.38831, -0.09382),
    float2(-0.26294, -0.78929), float2(0.47689, 0.02081), float2(-0.10347, 0.39154),
    float2(-0.63014, 0.38665), float2(-0.41228, -0.37142), float2(-0.59958, -0.18875),
    float2(-0.23853, 0.07813), float2(0.48833, -0.82387), float2(-0.06464, 0.60494),
    float2(-0.07801, -0.18046), float2(-0.93395, 0.15667), float2(-0.53415, 0.68324),
    float2(-0.72051, 0.37029), float2(-0.50766, 0.45708), float2(0.48918, 0.67621),
    float2(-0.97286, 0.13144), float2(0.96521, -0.07399), float2(-0.74302, 0.30769),
    float2(0.42850, 0.05792)
};

struct VsOutCellPassDense { float4 pos : SV_Position; float2 uv : TEXCOORD0; };
VsOutCellPassDense FullscreenCellPassDense(uint id : SV_VertexID) {
    VsOutCellPassDense o;
    o.uv = float2((id << 1) & 2, id & 2);
    o.pos = float4(o.uv * float2(2, -2) + float2(-1, 1), 0, 1);
    return o;
}

struct VsOutBatchPassMt { float4 pos : SV_Position; float2 uv : TEXCOORD0; };
VsOutBatchPassMt FullscreenBatchPassMt(uint id : SV_VertexID) {
    VsOutBatchPassMt o;
    o.uv = float2((id << 1) & 2, id & 2);
    o.pos = float4(o.uv * float2(2, -2) + float2(-1, 1), 1, 1);
    return o;
}

struct VsOutCursorPass { float4 pos : SV_Position; float2 uv : TEXCOORD0; };
VsOutCursorPass FullscreenCursorPass(uint id : SV_VertexID) {
    VsOutCursorPass o;
    o.uv = float2((id << 1) & 2, id & 2);
    o.pos = float4(o.uv * float2(2, -2) + float2(-1, 1), 0.5, 1);
    return o;
}

struct ProbePassOut {
    float4 Albedo   : SV_Target0;
    float4 Normal   : SV_Target1;
    float4 Material : SV_Target2;
    float2 Velocity : SV_Target3;
};
float2 OctWrapProbePass(float2 v) { return (1.0 - abs(v.yx)) * float2(v.x >= 0 ? 1 : -1, v.y >= 0 ? 1 : -1); }
float2 OctEncodeProbePass(float3 n) {
    n /= (abs(n.x) + abs(n.y) + abs(n.z));
    n.xy = n.z >= 0 ? n.xy : OctWrapProbePass(n.xy);
    return n.xy * 0.5 + 0.5;
}
ProbePassOut MainProbePass(float4 pos : SV_Position, float3 nrm : NORMAL, float2 uv : TEXCOORD0, float4 curClip : TEXCOORD1, float4 prevClip : TEXCOORD2) {
    ProbePassOut o;
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(1.0, 2.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 1.05, albedo.a);
    o.Normal = float4(OctEncodeProbePass(n), saturate(gRoughnessScale * 1.0), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.0, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
    return o;
}

struct VsOutFramePassDense { float4 pos : SV_Position; float2 uv : TEXCOORD0; };
VsOutFramePassDense FullscreenFramePassDense(uint id : SV_VertexID) {
    VsOutFramePassDense o;
    o.uv = float2((id << 1) & 2, id & 2);
    o.pos = float4(o.uv * float2(2, -2) + float2(-1, 1), 0, 1);
    return o;
}

struct VsOutVoicePass { float4 pos : SV_Position; float2 uv : TEXCOORD0; };
VsOutVoicePass FullscreenVoicePass(uint id : SV_VertexID) {
    VsOutVoicePass o;
    o.uv = float2((id << 1) & 2, id & 2);
    o.pos = float4(o.uv * float2(2, -2) + float2(-1, 1), 0, 1);
    return o;
}

static const float2 kPoissonD20D[16] = {
    float2(-0.06180, -0.52507), float2(0.23350, -0.48316), float2(-0.41197, -0.27646),
    float2(0.17065, -0.65095), float2(-0.08216, 0.58442), float2(-0.72766, -0.45141),
    float2(0.25836, -0.15671), float2(-0.73236, 0.61505), float2(0.28721, 0.44059),
    float2(-0.58228, -0.41934), float2(-0.08605, 0.90508), float2(-0.58394, -0.72516),
    float2(0.93048, 0.01234), float2(0.29965, -0.09199), float2(-0.60150, -0.15640),
    float2(0.40084, 0.33774)
};

static const float2 kPoisson119F[24] = {
    float2(-0.89087, -0.27698), float2(0.27743, -0.39110), float2(0.48094, -0.69754),
    float2(0.08552, 0.28740), float2(-0.09998, -0.85454), float2(0.93394, 0.20669),
    float2(0.61043, 0.16952), float2(0.29587, -0.13048), float2(0.66039, 0.66248),
    float2(0.74022, -0.33469), float2(0.04536, -0.64266), float2(-0.61770, 0.37610),
    float2(-0.22790, -0.07397), float2(0.76050, 0.08091), float2(-0.82608, 0.25301),
    float2(-0.05879, 0.73887), float2(-0.18845, -0.44707), float2(0.27940, 0.88582),
    float2(0.83555, 0.46293), float2(-0.90280, -0.18875), float2(-0.60109, 0.70443),
    float2(0.11623, 0.65280), float2(-0.76611, -0.47525), float2(0.06304, -0.70258)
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
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(2.0, 1.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 1.05, albedo.a);
    o.Normal = float4(OctEncodeTicketPass(n), saturate(gRoughnessScale * 1.1), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.0, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
    return o;
}

struct VsOutEpochPassPacked { float4 pos : SV_Position; float2 uv : TEXCOORD0; };
VsOutEpochPassPacked FullscreenEpochPassPacked(uint id : SV_VertexID) {
    VsOutEpochPassPacked o;
    o.uv = float2((id << 1) & 2, id & 2);
    o.pos = float4(o.uv * float2(2, -2) + float2(-1, 1), 1, 1);
    return o;
}

static const float2 kPoisson5C4C[32] = {
    float2(0.49662, -0.29872), float2(-0.90953, -0.09809), float2(0.71070, 0.19849),
    float2(-0.69868, 0.33010), float2(0.37815, -0.85646), float2(0.82745, -0.29999),
    float2(0.29634, 0.09902), float2(-0.92843, 0.21901), float2(0.06562, 0.59623),
    float2(-0.18712, -0.33617), float2(-0.21425, 0.21077), float2(0.02438, -0.64171),
    float2(-0.21972, -0.43643), float2(0.90655, -0.04371), float2(0.11189, -0.31371),
    float2(0.95283, 0.24019), float2(-0.04457, 0.48215), float2(-0.80569, 0.04665),
    float2(0.70305, -0.67899), float2(-0.01093, 0.39994), float2(-0.53126, -0.82009),
    float2(0.69388, 0.33274), float2(0.32619, 0.77270), float2(-0.68367, 0.14129),
    float2(-0.25662, -0.55398), float2(-0.49378, 0.71586), float2(0.17568, 0.80791),
    float2(0.19231, -0.12281), float2(-0.01455, 0.81785), float2(0.40251, 0.44503),
    float2(-0.22685, -0.79132), float2(0.30781, 0.91273)
};

