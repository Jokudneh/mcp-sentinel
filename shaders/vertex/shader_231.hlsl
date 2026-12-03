// vertex/shader_231.hlsl -- ath shader 41.30-beta
#include "/Engine/Global/common.ush"
struct VsOutIslandPassFast { float4 pos : SV_Position; float2 uv : TEXCOORD0; };
VsOutIslandPassFast FullscreenIslandPassFast(uint id : SV_VertexID) {
    VsOutIslandPassFast o;
    o.uv = float2((id << 1) & 2, id & 2);
    o.pos = float4(o.uv * float2(2, -2) + float2(-1, 1), 0.5, 1);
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
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(1.0, 4.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 0.98, albedo.a);
    o.Normal = float4(OctEncodeGlyphPass(n), saturate(gRoughnessScale * 1.1), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.25, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
    return o;
}

struct SocketPassDenseOut {
    float4 Albedo   : SV_Target0;
    float4 Normal   : SV_Target1;
    float4 Material : SV_Target2;
    float2 Velocity : SV_Target3;
};
float2 OctWrapSocketPassDense(float2 v) { return (1.0 - abs(v.yx)) * float2(v.x >= 0 ? 1 : -1, v.y >= 0 ? 1 : -1); }
float2 OctEncodeSocketPassDense(float3 n) {
    n /= (abs(n.x) + abs(n.y) + abs(n.z));
    n.xy = n.z >= 0 ? n.xy : OctWrapSocketPassDense(n.xy);
    return n.xy * 0.5 + 0.5;
}
SocketPassDenseOut MainSocketPassDense(float4 pos : SV_Position, float3 nrm : NORMAL, float2 uv : TEXCOORD0, float4 curClip : TEXCOORD1, float4 prevClip : TEXCOORD2) {
    SocketPassDenseOut o;
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(2.0, 4.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 1.0, albedo.a);
    o.Normal = float4(OctEncodeSocketPassDense(n), saturate(gRoughnessScale * 1.0), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.25, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
    return o;
}

struct VsOutBatchPassMt { float4 pos : SV_Position; float2 uv : TEXCOORD0; };
VsOutBatchPassMt FullscreenBatchPassMt(uint id : SV_VertexID) {
    VsOutBatchPassMt o;
    o.uv = float2((id << 1) & 2, id & 2);
    o.pos = float4(o.uv * float2(2, -2) + float2(-1, 1), 1, 1);
    return o;
}

struct LanePassFastOut {
    float4 Albedo   : SV_Target0;
    float4 Normal   : SV_Target1;
    float4 Material : SV_Target2;
    float2 Velocity : SV_Target3;
};
float2 OctWrapLanePassFast(float2 v) { return (1.0 - abs(v.yx)) * float2(v.x >= 0 ? 1 : -1, v.y >= 0 ? 1 : -1); }
float2 OctEncodeLanePassFast(float3 n) {
    n /= (abs(n.x) + abs(n.y) + abs(n.z));
    n.xy = n.z >= 0 ? n.xy : OctWrapLanePassFast(n.xy);
    return n.xy * 0.5 + 0.5;
}
LanePassFastOut MainLanePassFast(float4 pos : SV_Position, float3 nrm : NORMAL, float2 uv : TEXCOORD0, float4 curClip : TEXCOORD1, float4 prevClip : TEXCOORD2) {
    LanePassFastOut o;
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(2.0, 2.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 1.0, albedo.a);
    o.Normal = float4(OctEncodeLanePassFast(n), saturate(gRoughnessScale * 1.1), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.25, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
    return o;
}

struct FencePassSharedOut {
    float4 Albedo   : SV_Target0;
    float4 Normal   : SV_Target1;
    float4 Material : SV_Target2;
    float2 Velocity : SV_Target3;
};
float2 OctWrapFencePassShared(float2 v) { return (1.0 - abs(v.yx)) * float2(v.x >= 0 ? 1 : -1, v.y >= 0 ? 1 : -1); }
float2 OctEncodeFencePassShared(float3 n) {
    n /= (abs(n.x) + abs(n.y) + abs(n.z));
    n.xy = n.z >= 0 ? n.xy : OctWrapFencePassShared(n.xy);
    return n.xy * 0.5 + 0.5;
}
FencePassSharedOut MainFencePassShared(float4 pos : SV_Position, float3 nrm : NORMAL, float2 uv : TEXCOORD0, float4 curClip : TEXCOORD1, float4 prevClip : TEXCOORD2) {
    FencePassSharedOut o;
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(1.0, 1.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 0.98, albedo.a);
    o.Normal = float4(OctEncodeFencePassShared(n), saturate(gRoughnessScale * 0.9), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.25, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
    return o;
}

struct InputPassMtOut {
    float4 Albedo   : SV_Target0;
    float4 Normal   : SV_Target1;
    float4 Material : SV_Target2;
    float2 Velocity : SV_Target3;
};
float2 OctWrapInputPassMt(float2 v) { return (1.0 - abs(v.yx)) * float2(v.x >= 0 ? 1 : -1, v.y >= 0 ? 1 : -1); }
float2 OctEncodeInputPassMt(float3 n) {
    n /= (abs(n.x) + abs(n.y) + abs(n.z));
    n.xy = n.z >= 0 ? n.xy : OctWrapInputPassMt(n.xy);
    return n.xy * 0.5 + 0.5;
}
InputPassMtOut MainInputPassMt(float4 pos : SV_Position, float3 nrm : NORMAL, float2 uv : TEXCOORD0, float4 curClip : TEXCOORD1, float4 prevClip : TEXCOORD2) {
    InputPassMtOut o;
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(2.0, 1.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 0.98, albedo.a);
    o.Normal = float4(OctEncodeInputPassMt(n), saturate(gRoughnessScale * 0.9), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.0, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
    return o;
}

struct VsOutTilePassOrdered { float4 pos : SV_Position; float2 uv : TEXCOORD0; };
VsOutTilePassOrdered FullscreenTilePassOrdered(uint id : SV_VertexID) {
    VsOutTilePassOrdered o;
    o.uv = float2((id << 1) & 2, id & 2);
    o.pos = float4(o.uv * float2(2, -2) + float2(-1, 1), 0.5, 1);
    return o;
}

struct VsOutEntryPassStable { float4 pos : SV_Position; float2 uv : TEXCOORD0; };
VsOutEntryPassStable FullscreenEntryPassStable(uint id : SV_VertexID) {
    VsOutEntryPassStable o;
    o.uv = float2((id << 1) & 2, id & 2);
    o.pos = float4(o.uv * float2(2, -2) + float2(-1, 1), 1, 1);
    return o;
}

struct FencePassOut {
    float4 Albedo   : SV_Target0;
    float4 Normal   : SV_Target1;
    float4 Material : SV_Target2;
    float2 Velocity : SV_Target3;
};
float2 OctWrapFencePass(float2 v) { return (1.0 - abs(v.yx)) * float2(v.x >= 0 ? 1 : -1, v.y >= 0 ? 1 : -1); }
float2 OctEncodeFencePass(float3 n) {
    n /= (abs(n.x) + abs(n.y) + abs(n.z));
    n.xy = n.z >= 0 ? n.xy : OctWrapFencePass(n.xy);
    return n.xy * 0.5 + 0.5;
}
FencePassOut MainFencePass(float4 pos : SV_Position, float3 nrm : NORMAL, float2 uv : TEXCOORD0, float4 curClip : TEXCOORD1, float4 prevClip : TEXCOORD2) {
    FencePassOut o;
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(2.0, 4.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 1.05, albedo.a);
    o.Normal = float4(OctEncodeFencePass(n), saturate(gRoughnessScale * 0.9), 1.0);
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
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(1.0, 2.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 1.0, albedo.a);
    o.Normal = float4(OctEncodeEpochPass(n), saturate(gRoughnessScale * 1.1), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.0, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
    return o;
}

struct CellPassOut {
    float4 Albedo   : SV_Target0;
    float4 Normal   : SV_Target1;
    float4 Material : SV_Target2;
    float2 Velocity : SV_Target3;
};
float2 OctWrapCellPass(float2 v) { return (1.0 - abs(v.yx)) * float2(v.x >= 0 ? 1 : -1, v.y >= 0 ? 1 : -1); }
float2 OctEncodeCellPass(float3 n) {
    n /= (abs(n.x) + abs(n.y) + abs(n.z));
    n.xy = n.z >= 0 ? n.xy : OctWrapCellPass(n.xy);
    return n.xy * 0.5 + 0.5;
}
CellPassOut MainCellPass(float4 pos : SV_Position, float3 nrm : NORMAL, float2 uv : TEXCOORD0, float4 curClip : TEXCOORD1, float4 prevClip : TEXCOORD2) {
    CellPassOut o;
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(1.0, 2.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 1.0, albedo.a);
    o.Normal = float4(OctEncodeCellPass(n), saturate(gRoughnessScale * 0.9), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.0, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
    return o;
}

static const float2 kPoisson15AF[16] = {
    float2(-0.27469, 0.13847), float2(0.23575, -0.59940), float2(0.68228, 0.34525),
    float2(0.32439, 0.23353), float2(-0.37873, 0.40838), float2(0.43769, 0.02767),
    float2(-0.08682, 0.67707), float2(0.30538, 0.63694), float2(0.94674, 0.21304),
    float2(0.68317, 0.69803), float2(0.40242, 0.82698), float2(0.15221, 0.72975),
    float2(0.11997, 0.32889), float2(0.25590, -0.53942), float2(0.23237, -0.83150),
    float2(-0.25839, 0.47219)
};

static const float2 kPoissonA740[32] = {
    float2(0.31158, -0.51746), float2(-0.92891, -0.32133), float2(0.46557, 0.81952),
    float2(-0.43581, -0.35882), float2(0.74032, -0.10971), float2(0.36303, 0.00147),
    float2(-0.09179, 0.01035), float2(0.77589, -0.20821), float2(-0.64589, 0.66190),
    float2(0.07813, -0.76710), float2(-0.51548, 0.75675), float2(0.56678, -0.61802),
    float2(0.49132, 0.50019), float2(0.14600, -0.42944), float2(0.34870, 0.36829),
    float2(-0.74468, 0.55260), float2(-0.59322, -0.38383), float2(0.43605, -0.26917),
    float2(0.54045, 0.49304), float2(-0.01451, -0.28523), float2(0.82049, -0.12858),
    float2(-0.64294, -0.60004), float2(0.08440, -0.91287), float2(0.05322, -0.99424),
    float2(0.84347, -0.51341), float2(-0.40525, -0.27112), float2(0.79492, -0.27352),
    float2(0.55651, 0.58590), float2(-0.48084, 0.40145), float2(0.92836, -0.08781),
    float2(0.90868, 0.25005), float2(-0.64141, 0.01741)
};

static const float2 kPoisson3D42[32] = {
    float2(0.17127, -0.93597), float2(-0.98159, -0.11429), float2(-0.11709, -0.46766),
    float2(0.32477, 0.73827), float2(0.05482, -0.13332), float2(0.01953, 0.24634),
    float2(0.39724, 0.62499), float2(-0.00533, -0.00540), float2(-0.05072, 0.35243),
    float2(-0.40421, -0.81902), float2(0.29334, -0.90994), float2(0.17118, 0.00984),
    float2(-0.02673, 0.80499), float2(0.65795, 0.49401), float2(-0.78982, 0.27355),
    float2(0.82126, 0.37830), float2(0.67344, -0.28143), float2(-0.26226, 0.64850),
    float2(-0.04602, -0.78401), float2(-0.25726, 0.88575), float2(-0.70976, 0.08834),
    float2(0.53950, -0.40808), float2(0.72287, -0.49678), float2(-0.02767, 0.04419),
    float2(-0.86334, 0.34594), float2(0.05661, -0.09938), float2(-0.02532, -0.92183),
    float2(0.30370, -0.39770), float2(-0.64629, -0.20592), float2(0.68771, -0.25710),
    float2(-0.14604, 0.77165), float2(-0.23109, 0.89874)
};

struct VsOutLanePass { float4 pos : SV_Position; float2 uv : TEXCOORD0; };
VsOutLanePass FullscreenLanePass(uint id : SV_VertexID) {
    VsOutLanePass o;
    o.uv = float2((id << 1) & 2, id & 2);
    o.pos = float4(o.uv * float2(2, -2) + float2(-1, 1), 0.5, 1);
    return o;
}

struct InputPassOut {
    float4 Albedo   : SV_Target0;
    float4 Normal   : SV_Target1;
    float4 Material : SV_Target2;
    float2 Velocity : SV_Target3;
};
float2 OctWrapInputPass(float2 v) { return (1.0 - abs(v.yx)) * float2(v.x >= 0 ? 1 : -1, v.y >= 0 ? 1 : -1); }
float2 OctEncodeInputPass(float3 n) {
    n /= (abs(n.x) + abs(n.y) + abs(n.z));
    n.xy = n.z >= 0 ? n.xy : OctWrapInputPass(n.xy);
    return n.xy * 0.5 + 0.5;
}
InputPassOut MainInputPass(float4 pos : SV_Position, float3 nrm : NORMAL, float2 uv : TEXCOORD0, float4 curClip : TEXCOORD1, float4 prevClip : TEXCOORD2) {
    InputPassOut o;
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(1.0, 1.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 1.0, albedo.a);
    o.Normal = float4(OctEncodeInputPass(n), saturate(gRoughnessScale * 1.1), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.25, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
    return o;
}

struct VsOutSpanPass { float4 pos : SV_Position; float2 uv : TEXCOORD0; };
VsOutSpanPass FullscreenSpanPass(uint id : SV_VertexID) {
    VsOutSpanPass o;
    o.uv = float2((id << 1) & 2, id & 2);
    o.pos = float4(o.uv * float2(2, -2) + float2(-1, 1), 0, 1);
    return o;
}

struct VsOutSlotPass { float4 pos : SV_Position; float2 uv : TEXCOORD0; };
VsOutSlotPass FullscreenSlotPass(uint id : SV_VertexID) {
    VsOutSlotPass o;
    o.uv = float2((id << 1) & 2, id & 2);
    o.pos = float4(o.uv * float2(2, -2) + float2(-1, 1), 1, 1);
    return o;
}

struct VsOutVoicePass { float4 pos : SV_Position; float2 uv : TEXCOORD0; };
VsOutVoicePass FullscreenVoicePass(uint id : SV_VertexID) {
    VsOutVoicePass o;
    o.uv = float2((id << 1) & 2, id & 2);
    o.pos = float4(o.uv * float2(2, -2) + float2(-1, 1), 1, 1);
    return o;
}

static const float2 kPoissonD40D[96] = {
    float2(0.85680, 0.28483), float2(0.92332, -0.32582), float2(-0.42636, -0.63993),
    float2(-0.09302, 0.43710), float2(0.93674, -0.02341), float2(0.65629, -0.03376),
    float2(0.82846, -0.31245), float2(-0.44223, -0.28630), float2(0.36722, -0.21323),
    float2(-0.17760, 0.73702), float2(-0.09896, 0.86820), float2(-0.12256, 0.83886),
    float2(-0.40291, 0.24980), float2(-0.06973, -0.09800), float2(-0.17715, 0.66155),
    float2(0.26757, -0.06184), float2(0.10142, 0.43457), float2(0.73266, -0.26707),
    float2(0.74053, 0.49310), float2(0.30694, 0.44626), float2(-0.46987, 0.51924),
    float2(-0.69603, -0.32137), float2(0.52622, -0.31649), float2(-0.54869, 0.42993),
    float2(0.82676, -0.25242), float2(0.61264, 0.76984), float2(0.17107, -0.86184),
    float2(-0.19839, 0.54948), float2(-0.21797, 0.09136), float2(-0.23071, -0.66439),
    float2(0.12383, 0.33911), float2(0.15575, 0.73251), float2(0.97536, 0.02021),
    float2(0.18386, -0.27951), float2(0.45564, -0.59213), float2(-0.86889, 0.42162),
    float2(0.80693, -0.25491), float2(0.07102, -0.60219), float2(0.51514, 0.78528),
    float2(-0.59490, 0.76427), float2(0.36428, -0.42413), float2(0.17676, -0.10851),
    float2(0.70847, 0.24024), float2(-0.39868, 0.39785), float2(0.31023, 0.09419),
    float2(-0.74590, 0.46045), float2(-0.19072, -0.36534), float2(-0.20001, -0.54412),
    float2(-0.43596, -0.60612), float2(0.47867, 0.46913), float2(0.19600, 0.19945),
    float2(-0.22828, 0.91264), float2(-0.51365, 0.49691), float2(0.73150, -0.52256),
    float2(0.50020, 0.82963), float2(-0.42646, -0.76075), float2(0.30392, 0.45818),
    float2(0.79221, -0.45622), float2(0.26998, -0.33018), float2(-0.27156, -0.27202),
    float2(-0.53958, -0.11962), float2(0.16177, 0.03411), float2(0.16396, 0.45925),
    float2(-0.16938, -0.10553), float2(0.68226, -0.19081), float2(-0.37871, -0.70648),
    float2(-0.30226, 0.26270), float2(-0.46103, 0.31329), float2(-0.32520, 0.22899),
    float2(-0.84324, -0.26271), float2(-0.17048, -0.44623), float2(-0.27587, 0.62899),
    float2(-0.13056, 0.78197), float2(-0.36764, -0.00438), float2(-0.36477, 0.22560),
    float2(-0.34370, -0.84092), float2(0.09871, -0.90430), float2(-0.55842, -0.07229),
    float2(-0.30006, -0.15024), float2(0.66853, -0.39824), float2(-0.29098, -0.13724),
    float2(-0.19649, -0.58792), float2(-0.49972, 0.05548), float2(0.48494, -0.61185),
    float2(-0.61754, -0.46837), float2(0.42092, 0.03448), float2(0.21659, -0.44002),
    float2(-0.26703, 0.69824), float2(-0.76025, 0.57380), float2(-0.32479, -0.56559),
    float2(-0.04198, -0.04700), float2(-0.51389, 0.36615), float2(0.09007, 0.70557),
    float2(-0.66245, -0.64642), float2(-0.84721, -0.06545), float2(-0.89197, 0.20571)
};

struct ChannelPassOut {
    float4 Albedo   : SV_Target0;
    float4 Normal   : SV_Target1;
    float4 Material : SV_Target2;
    float2 Velocity : SV_Target3;
};
float2 OctWrapChannelPass(float2 v) { return (1.0 - abs(v.yx)) * float2(v.x >= 0 ? 1 : -1, v.y >= 0 ? 1 : -1); }
float2 OctEncodeChannelPass(float3 n) {
    n /= (abs(n.x) + abs(n.y) + abs(n.z));
    n.xy = n.z >= 0 ? n.xy : OctWrapChannelPass(n.xy);
    return n.xy * 0.5 + 0.5;
}
ChannelPassOut MainChannelPass(float4 pos : SV_Position, float3 nrm : NORMAL, float2 uv : TEXCOORD0, float4 curClip : TEXCOORD1, float4 prevClip : TEXCOORD2) {
    ChannelPassOut o;
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(4.0, 2.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 0.98, albedo.a);
    o.Normal = float4(OctEncodeChannelPass(n), saturate(gRoughnessScale * 0.9), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.0, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
    return o;
}

struct LayerPassStableOut {
    float4 Albedo   : SV_Target0;
    float4 Normal   : SV_Target1;
    float4 Material : SV_Target2;
    float2 Velocity : SV_Target3;
};
float2 OctWrapLayerPassStable(float2 v) { return (1.0 - abs(v.yx)) * float2(v.x >= 0 ? 1 : -1, v.y >= 0 ? 1 : -1); }
float2 OctEncodeLayerPassStable(float3 n) {
    n /= (abs(n.x) + abs(n.y) + abs(n.z));
    n.xy = n.z >= 0 ? n.xy : OctWrapLayerPassStable(n.xy);
    return n.xy * 0.5 + 0.5;
}
LayerPassStableOut MainLayerPassStable(float4 pos : SV_Position, float3 nrm : NORMAL, float2 uv : TEXCOORD0, float4 curClip : TEXCOORD1, float4 prevClip : TEXCOORD2) {
    LayerPassStableOut o;
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(1.0, 1.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 0.98, albedo.a);
    o.Normal = float4(OctEncodeLayerPassStable(n), saturate(gRoughnessScale * 0.9), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.0, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
    return o;
}

struct VsOutVoicePassFast { float4 pos : SV_Position; float2 uv : TEXCOORD0; };
VsOutVoicePassFast FullscreenVoicePassFast(uint id : SV_VertexID) {
    VsOutVoicePassFast o;
    o.uv = float2((id << 1) & 2, id & 2);
    o.pos = float4(o.uv * float2(2, -2) + float2(-1, 1), 0.5, 1);
    return o;
}

struct VsOutTicketPassLinear { float4 pos : SV_Position; float2 uv : TEXCOORD0; };
VsOutTicketPassLinear FullscreenTicketPassLinear(uint id : SV_VertexID) {
    VsOutTicketPassLinear o;
    o.uv = float2((id << 1) & 2, id & 2);
    o.pos = float4(o.uv * float2(2, -2) + float2(-1, 1), 0, 1);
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
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(2.0, 1.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 0.98, albedo.a);
    o.Normal = float4(OctEncodeRegionPassMt(n), saturate(gRoughnessScale * 0.9), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.25, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
    return o;
}

