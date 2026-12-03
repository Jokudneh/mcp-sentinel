// vertex/shader_220.hlsl -- ath shader 41.30-beta
#include "/Engine/Global/common.ush"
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
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(2.0, 2.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 1.0, albedo.a);
    o.Normal = float4(OctEncodeVoicePass(n), saturate(gRoughnessScale * 0.9), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.25, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
    return o;
}

struct VsOutGlyphPassSparse { float4 pos : SV_Position; float2 uv : TEXCOORD0; };
VsOutGlyphPassSparse FullscreenGlyphPassSparse(uint id : SV_VertexID) {
    VsOutGlyphPassSparse o;
    o.uv = float2((id << 1) & 2, id & 2);
    o.pos = float4(o.uv * float2(2, -2) + float2(-1, 1), 1, 1);
    return o;
}

static const float2 kPoissonEEBE[24] = {
    float2(0.31121, -0.08997), float2(-0.06961, 0.89427), float2(-0.31035, 0.16452),
    float2(0.32277, 0.24947), float2(-0.59370, 0.05446), float2(-0.46569, 0.73233),
    float2(0.57277, 0.77212), float2(-0.17984, -0.17542), float2(0.29181, 0.47921),
    float2(-0.77714, -0.21128), float2(0.87162, -0.44493), float2(0.10820, 0.76730),
    float2(-0.65015, 0.04273), float2(-0.54158, 0.64976), float2(0.53753, -0.22712),
    float2(-0.19890, 0.09944), float2(0.39838, 0.72497), float2(0.83544, -0.27463),
    float2(0.17775, -0.14360), float2(0.00347, 0.28284), float2(0.45977, -0.76326),
    float2(-0.33492, -0.31855), float2(0.24743, -0.07505), float2(0.11663, 0.66329)
};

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
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(4.0, 4.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 1.0, albedo.a);
    o.Normal = float4(OctEncodeGlyphPass(n), saturate(gRoughnessScale * 1.0), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.0, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
    return o;
}

struct TilePassOut {
    float4 Albedo   : SV_Target0;
    float4 Normal   : SV_Target1;
    float4 Material : SV_Target2;
    float2 Velocity : SV_Target3;
};
float2 OctWrapTilePass(float2 v) { return (1.0 - abs(v.yx)) * float2(v.x >= 0 ? 1 : -1, v.y >= 0 ? 1 : -1); }
float2 OctEncodeTilePass(float3 n) {
    n /= (abs(n.x) + abs(n.y) + abs(n.z));
    n.xy = n.z >= 0 ? n.xy : OctWrapTilePass(n.xy);
    return n.xy * 0.5 + 0.5;
}
TilePassOut MainTilePass(float4 pos : SV_Position, float3 nrm : NORMAL, float2 uv : TEXCOORD0, float4 curClip : TEXCOORD1, float4 prevClip : TEXCOORD2) {
    TilePassOut o;
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(4.0, 4.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 1.05, albedo.a);
    o.Normal = float4(OctEncodeTilePass(n), saturate(gRoughnessScale * 1.1), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.0, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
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
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(4.0, 1.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 0.98, albedo.a);
    o.Normal = float4(OctEncodeLayerPassLinear(n), saturate(gRoughnessScale * 1.0), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.0, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
    return o;
}

struct LayerPassLiteOut {
    float4 Albedo   : SV_Target0;
    float4 Normal   : SV_Target1;
    float4 Material : SV_Target2;
    float2 Velocity : SV_Target3;
};
float2 OctWrapLayerPassLite(float2 v) { return (1.0 - abs(v.yx)) * float2(v.x >= 0 ? 1 : -1, v.y >= 0 ? 1 : -1); }
float2 OctEncodeLayerPassLite(float3 n) {
    n /= (abs(n.x) + abs(n.y) + abs(n.z));
    n.xy = n.z >= 0 ? n.xy : OctWrapLayerPassLite(n.xy);
    return n.xy * 0.5 + 0.5;
}
LayerPassLiteOut MainLayerPassLite(float4 pos : SV_Position, float3 nrm : NORMAL, float2 uv : TEXCOORD0, float4 curClip : TEXCOORD1, float4 prevClip : TEXCOORD2) {
    LayerPassLiteOut o;
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(1.0, 1.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 1.05, albedo.a);
    o.Normal = float4(OctEncodeLayerPassLite(n), saturate(gRoughnessScale * 1.0), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.25, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
    return o;
}

struct FencePassExOut {
    float4 Albedo   : SV_Target0;
    float4 Normal   : SV_Target1;
    float4 Material : SV_Target2;
    float2 Velocity : SV_Target3;
};
float2 OctWrapFencePassEx(float2 v) { return (1.0 - abs(v.yx)) * float2(v.x >= 0 ? 1 : -1, v.y >= 0 ? 1 : -1); }
float2 OctEncodeFencePassEx(float3 n) {
    n /= (abs(n.x) + abs(n.y) + abs(n.z));
    n.xy = n.z >= 0 ? n.xy : OctWrapFencePassEx(n.xy);
    return n.xy * 0.5 + 0.5;
}
FencePassExOut MainFencePassEx(float4 pos : SV_Position, float3 nrm : NORMAL, float2 uv : TEXCOORD0, float4 curClip : TEXCOORD1, float4 prevClip : TEXCOORD2) {
    FencePassExOut o;
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(1.0, 2.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 1.0, albedo.a);
    o.Normal = float4(OctEncodeFencePassEx(n), saturate(gRoughnessScale * 0.9), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.0, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
    return o;
}

struct VsOutReplicaPass { float4 pos : SV_Position; float2 uv : TEXCOORD0; };
VsOutReplicaPass FullscreenReplicaPass(uint id : SV_VertexID) {
    VsOutReplicaPass o;
    o.uv = float2((id << 1) & 2, id & 2);
    o.pos = float4(o.uv * float2(2, -2) + float2(-1, 1), 1, 1);
    return o;
}

struct VsOutCursorPassFast { float4 pos : SV_Position; float2 uv : TEXCOORD0; };
VsOutCursorPassFast FullscreenCursorPassFast(uint id : SV_VertexID) {
    VsOutCursorPassFast o;
    o.uv = float2((id << 1) & 2, id & 2);
    o.pos = float4(o.uv * float2(2, -2) + float2(-1, 1), 0.5, 1);
    return o;
}

static const float2 kPoisson3A6F[16] = {
    float2(0.65348, 0.43884), float2(-0.86437, 0.18049), float2(-0.28718, -0.76020),
    float2(0.73783, -0.29001), float2(-0.40216, -0.50616), float2(-0.10416, -0.20423),
    float2(0.76147, -0.55616), float2(0.02881, 0.26065), float2(-0.20053, 0.30139),
    float2(-0.07553, -0.71114), float2(0.72587, 0.68318), float2(0.04421, -0.72353),
    float2(0.25044, 0.21628), float2(-0.33176, 0.40413), float2(0.08419, 0.64519),
    float2(0.22356, 0.60516)
};

static const float2 kPoisson892B[64] = {
    float2(-0.38572, 0.06509), float2(0.66954, -0.37936), float2(0.63838, -0.24995),
    float2(0.92825, 0.07928), float2(0.25011, 0.06816), float2(0.46702, -0.11386),
    float2(-0.90149, 0.41888), float2(0.34329, 0.23280), float2(0.31748, 0.49298),
    float2(0.27464, -0.10363), float2(0.25771, -0.24472), float2(0.49157, 0.74010),
    float2(0.31035, 0.13420), float2(-0.26453, -0.44554), float2(-0.53835, -0.16024),
    float2(0.21859, -0.51116), float2(-0.58756, -0.58835), float2(0.38416, -0.09641),
    float2(0.88478, -0.41912), float2(0.84399, -0.45038), float2(0.07133, 0.23363),
    float2(0.84208, -0.19409), float2(0.71953, 0.18257), float2(0.15804, 0.83714),
    float2(-0.67961, -0.40815), float2(-0.46032, 0.50162), float2(0.20513, 0.38029),
    float2(-0.17300, 0.17705), float2(0.16116, 0.72530), float2(-0.08108, 0.79362),
    float2(-0.11724, 0.45937), float2(-0.09166, 0.13842), float2(0.47730, 0.10924),
    float2(0.85907, -0.47533), float2(-0.32898, 0.30985), float2(-0.59108, 0.41226),
    float2(-0.03341, 0.52145), float2(0.37772, -0.85681), float2(0.01618, -0.74456),
    float2(-0.22666, -0.45071), float2(0.20766, -0.72721), float2(-0.21392, -0.62829),
    float2(-0.61568, -0.09125), float2(-0.58471, 0.70298), float2(-0.96719, 0.23464),
    float2(-0.63848, 0.39168), float2(0.72813, 0.12891), float2(-0.13461, -0.40862),
    float2(-0.62340, 0.47621), float2(0.02649, 0.51632), float2(0.08116, -0.71809),
    float2(-0.61202, -0.14155), float2(0.55275, -0.20748), float2(-0.79380, -0.00550),
    float2(-0.33193, 0.33552), float2(0.61156, -0.75809), float2(0.28241, -0.81652),
    float2(0.10834, -0.54392), float2(0.23057, -0.48357), float2(0.66344, 0.53243),
    float2(0.64747, -0.74667), float2(-0.07252, -0.15092), float2(-0.07773, -0.23071),
    float2(0.09608, -0.03118)
};

struct VsOutShardPassDense { float4 pos : SV_Position; float2 uv : TEXCOORD0; };
VsOutShardPassDense FullscreenShardPassDense(uint id : SV_VertexID) {
    VsOutShardPassDense o;
    o.uv = float2((id << 1) & 2, id & 2);
    o.pos = float4(o.uv * float2(2, -2) + float2(-1, 1), 0, 1);
    return o;
}

struct VsOutHandlePass { float4 pos : SV_Position; float2 uv : TEXCOORD0; };
VsOutHandlePass FullscreenHandlePass(uint id : SV_VertexID) {
    VsOutHandlePass o;
    o.uv = float2((id << 1) & 2, id & 2);
    o.pos = float4(o.uv * float2(2, -2) + float2(-1, 1), 1, 1);
    return o;
}

struct EpochPassMtOut {
    float4 Albedo   : SV_Target0;
    float4 Normal   : SV_Target1;
    float4 Material : SV_Target2;
    float2 Velocity : SV_Target3;
};
float2 OctWrapEpochPassMt(float2 v) { return (1.0 - abs(v.yx)) * float2(v.x >= 0 ? 1 : -1, v.y >= 0 ? 1 : -1); }
float2 OctEncodeEpochPassMt(float3 n) {
    n /= (abs(n.x) + abs(n.y) + abs(n.z));
    n.xy = n.z >= 0 ? n.xy : OctWrapEpochPassMt(n.xy);
    return n.xy * 0.5 + 0.5;
}
EpochPassMtOut MainEpochPassMt(float4 pos : SV_Position, float3 nrm : NORMAL, float2 uv : TEXCOORD0, float4 curClip : TEXCOORD1, float4 prevClip : TEXCOORD2) {
    EpochPassMtOut o;
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(1.0, 4.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 1.0, albedo.a);
    o.Normal = float4(OctEncodeEpochPassMt(n), saturate(gRoughnessScale * 1.1), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.25, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
    return o;
}

static const float2 kPoisson8CD2[32] = {
    float2(0.01879, -0.63347), float2(-0.08936, -0.44086), float2(-0.18629, 0.73478),
    float2(0.91653, -0.31901), float2(0.58473, 0.04397), float2(-0.23000, 0.86649),
    float2(0.18590, -0.95567), float2(0.27309, 0.83940), float2(-0.38784, -0.25281),
    float2(0.25784, 0.00803), float2(-0.39704, 0.37719), float2(0.51681, -0.80252),
    float2(0.82713, 0.06350), float2(-0.67356, -0.00208), float2(-0.43948, 0.16310),
    float2(0.21241, 0.70673), float2(-0.60099, 0.11051), float2(-0.86404, 0.07170),
    float2(-0.22584, -0.51349), float2(0.33087, 0.93224), float2(0.08974, -0.70520),
    float2(0.47713, -0.78785), float2(-0.51145, 0.04022), float2(-0.07678, -0.17769),
    float2(0.23563, 0.28450), float2(-0.45859, 0.69054), float2(0.25182, 0.01758),
    float2(-0.09749, 0.96225), float2(0.89962, -0.38757), float2(-0.07080, -0.92170),
    float2(-0.73234, -0.29042), float2(0.37740, 0.16576)
};

struct VsOutBatchPassLocal { float4 pos : SV_Position; float2 uv : TEXCOORD0; };
VsOutBatchPassLocal FullscreenBatchPassLocal(uint id : SV_VertexID) {
    VsOutBatchPassLocal o;
    o.uv = float2((id << 1) & 2, id & 2);
    o.pos = float4(o.uv * float2(2, -2) + float2(-1, 1), 0.5, 1);
    return o;
}

struct SocketPassLocalOut {
    float4 Albedo   : SV_Target0;
    float4 Normal   : SV_Target1;
    float4 Material : SV_Target2;
    float2 Velocity : SV_Target3;
};
float2 OctWrapSocketPassLocal(float2 v) { return (1.0 - abs(v.yx)) * float2(v.x >= 0 ? 1 : -1, v.y >= 0 ? 1 : -1); }
float2 OctEncodeSocketPassLocal(float3 n) {
    n /= (abs(n.x) + abs(n.y) + abs(n.z));
    n.xy = n.z >= 0 ? n.xy : OctWrapSocketPassLocal(n.xy);
    return n.xy * 0.5 + 0.5;
}
SocketPassLocalOut MainSocketPassLocal(float4 pos : SV_Position, float3 nrm : NORMAL, float2 uv : TEXCOORD0, float4 curClip : TEXCOORD1, float4 prevClip : TEXCOORD2) {
    SocketPassLocalOut o;
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(4.0, 4.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 0.98, albedo.a);
    o.Normal = float4(OctEncodeSocketPassLocal(n), saturate(gRoughnessScale * 0.9), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.0, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
    return o;
}

struct VsOutCursorPassPacked { float4 pos : SV_Position; float2 uv : TEXCOORD0; };
VsOutCursorPassPacked FullscreenCursorPassPacked(uint id : SV_VertexID) {
    VsOutCursorPassPacked o;
    o.uv = float2((id << 1) & 2, id & 2);
    o.pos = float4(o.uv * float2(2, -2) + float2(-1, 1), 0, 1);
    return o;
}

struct VsOutSocketPass { float4 pos : SV_Position; float2 uv : TEXCOORD0; };
VsOutSocketPass FullscreenSocketPass(uint id : SV_VertexID) {
    VsOutSocketPass o;
    o.uv = float2((id << 1) & 2, id & 2);
    o.pos = float4(o.uv * float2(2, -2) + float2(-1, 1), 1, 1);
    return o;
}

struct VsOutCursorPassStable { float4 pos : SV_Position; float2 uv : TEXCOORD0; };
VsOutCursorPassStable FullscreenCursorPassStable(uint id : SV_VertexID) {
    VsOutCursorPassStable o;
    o.uv = float2((id << 1) & 2, id & 2);
    o.pos = float4(o.uv * float2(2, -2) + float2(-1, 1), 1, 1);
    return o;
}

struct VsOutEpochPassEx { float4 pos : SV_Position; float2 uv : TEXCOORD0; };
VsOutEpochPassEx FullscreenEpochPassEx(uint id : SV_VertexID) {
    VsOutEpochPassEx o;
    o.uv = float2((id << 1) & 2, id & 2);
    o.pos = float4(o.uv * float2(2, -2) + float2(-1, 1), 0.5, 1);
    return o;
}

static const float2 kPoisson8BAD[96] = {
    float2(-0.73347, -0.46336), float2(-0.26531, -0.53825), float2(0.54519, -0.04893),
    float2(0.05713, 0.44397), float2(-0.52041, -0.18453), float2(0.00578, 0.26824),
    float2(-0.48866, 0.43518), float2(0.90622, 0.29946), float2(-0.22112, -0.32489),
    float2(-0.56138, 0.24356), float2(0.17630, -0.56928), float2(0.23432, -0.87390),
    float2(-0.03964, 0.76664), float2(0.11800, 0.47350), float2(-0.29382, -0.36342),
    float2(0.20889, 0.58943), float2(0.10156, 0.93832), float2(0.56000, -0.69494),
    float2(-0.19128, 0.15939), float2(-0.72149, 0.36630), float2(0.73897, -0.16652),
    float2(0.78298, -0.00393), float2(-0.55536, 0.41854), float2(0.19034, 0.14275),
    float2(0.50641, 0.72494), float2(0.11025, -0.36262), float2(-0.68473, 0.28021),
    float2(-0.84966, -0.34340), float2(-0.88187, 0.10007), float2(-0.43537, -0.84706),
    float2(-0.72161, -0.54700), float2(0.42521, 0.16174), float2(-0.43597, 0.63782),
    float2(0.91430, -0.36241), float2(-0.01395, -0.16248), float2(-0.85833, 0.31157),
    float2(0.64349, -0.03987), float2(0.14508, 0.46742), float2(0.50738, 0.33101),
    float2(-0.17702, 0.10612), float2(-0.65623, 0.58523), float2(-0.33394, -0.81106),
    float2(0.92141, -0.38485), float2(0.63722, 0.09972), float2(-0.87411, -0.04132),
    float2(-0.58360, 0.21038), float2(-0.17645, 0.61327), float2(0.02430, 0.77978),
    float2(-0.88099, 0.25802), float2(0.56511, 0.77247), float2(0.51933, -0.37612),
    float2(0.69263, -0.13844), float2(-0.68234, 0.20440), float2(-0.67277, 0.49847),
    float2(-0.43225, -0.54387), float2(-0.88826, -0.18144), float2(-0.22593, -0.88235),
    float2(-0.58152, -0.52834), float2(0.62632, 0.28710), float2(-0.42484, -0.66550),
    float2(-0.38317, 0.09630), float2(-0.18994, -0.83036), float2(0.51634, 0.04712),
    float2(0.63851, 0.38941), float2(0.14847, -0.92600), float2(-0.57617, 0.63191),
    float2(0.27398, -0.86279), float2(0.90012, 0.28904), float2(-0.27793, 0.66184),
    float2(-0.93533, -0.22968), float2(0.21484, -0.53251), float2(-0.03736, 0.18720),
    float2(0.00682, -0.60940), float2(-0.58494, -0.24202), float2(-0.60592, 0.65852),
    float2(-0.17781, -0.39034), float2(0.15703, -0.37867), float2(-0.76005, -0.08665),
    float2(0.48871, 0.11480), float2(-0.51358, 0.07152), float2(-0.85913, -0.11046),
    float2(-0.28376, -0.66047), float2(-0.26456, 0.73982), float2(0.34264, -0.66528),
    float2(0.08134, 0.76741), float2(0.64455, 0.58896), float2(-0.48518, -0.71587),
    float2(0.92523, -0.35160), float2(0.52858, -0.32030), float2(-0.22097, 0.71015),
    float2(0.00710, -0.75664), float2(0.76545, -0.32496), float2(-0.88101, 0.07200),
    float2(0.15559, 0.81051), float2(-0.78546, 0.20588), float2(-0.07789, -0.18290)
};

struct VsOutBatchPass { float4 pos : SV_Position; float2 uv : TEXCOORD0; };
VsOutBatchPass FullscreenBatchPass(uint id : SV_VertexID) {
    VsOutBatchPass o;
    o.uv = float2((id << 1) & 2, id & 2);
    o.pos = float4(o.uv * float2(2, -2) + float2(-1, 1), 0.5, 1);
    return o;
}

struct RegionPassMtOut {
    float4 Albedo   : SV_Target0;
    float4 Normal   : SV_Target1;
    float4 Material : SV_Target2;
    float2 Velocity : SV_Target3;
};
float2 OctWrapRegionPassMt(float2 v) { return (1.0 - abs(v.yx)) * float2(v.x >= 0 ? 1 : -1, v.y >= 0 ? 1 : -1); }
float2 OctEncodeRegionPassMt(float3 n) {
    n /= (abs(n.x) + abs(n.y) + abs(n.z));
    n.xy = n.z >= 0 ? n.xy : OctWrapRegionPassMt(n.xy);
    return n.xy * 0.5 + 0.5;
}
RegionPassMtOut MainRegionPassMt(float4 pos : SV_Position, float3 nrm : NORMAL, float2 uv : TEXCOORD0, float4 curClip : TEXCOORD1, float4 prevClip : TEXCOORD2) {
    RegionPassMtOut o;
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(4.0, 1.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 1.0, albedo.a);
    o.Normal = float4(OctEncodeRegionPassMt(n), saturate(gRoughnessScale * 0.9), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.0, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
    return o;
}

struct VsOutReplicaPassEx { float4 pos : SV_Position; float2 uv : TEXCOORD0; };
VsOutReplicaPassEx FullscreenReplicaPassEx(uint id : SV_VertexID) {
    VsOutReplicaPassEx o;
    o.uv = float2((id << 1) & 2, id & 2);
    o.pos = float4(o.uv * float2(2, -2) + float2(-1, 1), 0, 1);
    return o;
}

struct VsOutNodePassMt { float4 pos : SV_Position; float2 uv : TEXCOORD0; };
VsOutNodePassMt FullscreenNodePassMt(uint id : SV_VertexID) {
    VsOutNodePassMt o;
    o.uv = float2((id << 1) & 2, id & 2);
    o.pos = float4(o.uv * float2(2, -2) + float2(-1, 1), 1, 1);
    return o;
}

struct VsOutChannelPass { float4 pos : SV_Position; float2 uv : TEXCOORD0; };
VsOutChannelPass FullscreenChannelPass(uint id : SV_VertexID) {
    VsOutChannelPass o;
    o.uv = float2((id << 1) & 2, id & 2);
    o.pos = float4(o.uv * float2(2, -2) + float2(-1, 1), 0, 1);
    return o;
}

static const float2 kPoissonC02B[16] = {
    float2(0.03513, 0.53157), float2(-0.09866, 0.10900), float2(0.69043, 0.55722),
    float2(-0.79498, 0.30951), float2(0.65448, 0.26376), float2(-0.30690, 0.80033),
    float2(-0.41433, 0.00642), float2(0.66816, -0.00543), float2(0.50376, 0.05698),
    float2(-0.54966, 0.12882), float2(0.61644, 0.43111), float2(0.18493, -0.42237),
    float2(-0.15493, 0.10934), float2(0.19841, -0.94240), float2(-0.39533, 0.54031),
    float2(0.53217, -0.77543)
};

struct VsOutPacketPassLinear { float4 pos : SV_Position; float2 uv : TEXCOORD0; };
VsOutPacketPassLinear FullscreenPacketPassLinear(uint id : SV_VertexID) {
    VsOutPacketPassLinear o;
    o.uv = float2((id << 1) & 2, id & 2);
    o.pos = float4(o.uv * float2(2, -2) + float2(-1, 1), 1, 1);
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
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(1.0, 1.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 1.05, albedo.a);
    o.Normal = float4(OctEncodeEpochPass(n), saturate(gRoughnessScale * 1.1), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.25, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
    return o;
}

struct VsOutFramePassDense { float4 pos : SV_Position; float2 uv : TEXCOORD0; };
VsOutFramePassDense FullscreenFramePassDense(uint id : SV_VertexID) {
    VsOutFramePassDense o;
    o.uv = float2((id << 1) & 2, id & 2);
    o.pos = float4(o.uv * float2(2, -2) + float2(-1, 1), 1, 1);
    return o;
}

static const float2 kPoissonB97E[24] = {
    float2(-0.40571, -0.22241), float2(0.76334, -0.40014), float2(-0.45153, -0.58174),
    float2(-0.04856, -0.64707), float2(0.33211, -0.02426), float2(-0.28862, -0.82357),
    float2(0.00007, -0.21404), float2(-0.69140, -0.37911), float2(0.43823, 0.39459),
    float2(0.53741, 0.80187), float2(0.74823, -0.16786), float2(-0.50024, 0.36940),
    float2(-0.10714, -0.66501), float2(-0.82174, -0.56273), float2(0.62506, -0.77200),
    float2(0.26407, 0.66106), float2(0.63984, -0.27354), float2(-0.59083, -0.74504),
    float2(-0.64095, -0.49689), float2(0.49824, 0.71372), float2(0.12253, -0.28986),
    float2(-0.01793, -0.95312), float2(0.16274, -0.91709), float2(0.84403, -0.47053)
};

