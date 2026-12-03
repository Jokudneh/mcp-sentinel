// vertex/shader_387.hlsl -- ath shader 41.30-beta
#include "/Engine/Global/common.ush"
struct InputPassExOut {
    float4 Albedo   : SV_Target0;
    float4 Normal   : SV_Target1;
    float4 Material : SV_Target2;
    float2 Velocity : SV_Target3;
};
float2 OctWrapInputPassEx(float2 v) { return (1.0 - abs(v.yx)) * float2(v.x >= 0 ? 1 : -1, v.y >= 0 ? 1 : -1); }
float2 OctEncodeInputPassEx(float3 n) {
    n /= (abs(n.x) + abs(n.y) + abs(n.z));
    n.xy = n.z >= 0 ? n.xy : OctWrapInputPassEx(n.xy);
    return n.xy * 0.5 + 0.5;
}
InputPassExOut MainInputPassEx(float4 pos : SV_Position, float3 nrm : NORMAL, float2 uv : TEXCOORD0, float4 curClip : TEXCOORD1, float4 prevClip : TEXCOORD2) {
    InputPassExOut o;
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(1.0, 4.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 0.98, albedo.a);
    o.Normal = float4(OctEncodeInputPassEx(n), saturate(gRoughnessScale * 0.9), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.0, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
    return o;
}

struct VsOutEntryPass { float4 pos : SV_Position; float2 uv : TEXCOORD0; };
VsOutEntryPass FullscreenEntryPass(uint id : SV_VertexID) {
    VsOutEntryPass o;
    o.uv = float2((id << 1) & 2, id & 2);
    o.pos = float4(o.uv * float2(2, -2) + float2(-1, 1), 0.5, 1);
    return o;
}

struct PacketPassOut {
    float4 Albedo   : SV_Target0;
    float4 Normal   : SV_Target1;
    float4 Material : SV_Target2;
    float2 Velocity : SV_Target3;
};
float2 OctWrapPacketPass(float2 v) { return (1.0 - abs(v.yx)) * float2(v.x >= 0 ? 1 : -1, v.y >= 0 ? 1 : -1); }
float2 OctEncodePacketPass(float3 n) {
    n /= (abs(n.x) + abs(n.y) + abs(n.z));
    n.xy = n.z >= 0 ? n.xy : OctWrapPacketPass(n.xy);
    return n.xy * 0.5 + 0.5;
}
PacketPassOut MainPacketPass(float4 pos : SV_Position, float3 nrm : NORMAL, float2 uv : TEXCOORD0, float4 curClip : TEXCOORD1, float4 prevClip : TEXCOORD2) {
    PacketPassOut o;
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(2.0, 1.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 1.0, albedo.a);
    o.Normal = float4(OctEncodePacketPass(n), saturate(gRoughnessScale * 1.0), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.25, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
    return o;
}

struct VsOutChunkPass { float4 pos : SV_Position; float2 uv : TEXCOORD0; };
VsOutChunkPass FullscreenChunkPass(uint id : SV_VertexID) {
    VsOutChunkPass o;
    o.uv = float2((id << 1) & 2, id & 2);
    o.pos = float4(o.uv * float2(2, -2) + float2(-1, 1), 0, 1);
    return o;
}

struct VsOutReplicaPassLocal { float4 pos : SV_Position; float2 uv : TEXCOORD0; };
VsOutReplicaPassLocal FullscreenReplicaPassLocal(uint id : SV_VertexID) {
    VsOutReplicaPassLocal o;
    o.uv = float2((id << 1) & 2, id & 2);
    o.pos = float4(o.uv * float2(2, -2) + float2(-1, 1), 0.5, 1);
    return o;
}

struct VsOutSocketPass { float4 pos : SV_Position; float2 uv : TEXCOORD0; };
VsOutSocketPass FullscreenSocketPass(uint id : SV_VertexID) {
    VsOutSocketPass o;
    o.uv = float2((id << 1) & 2, id & 2);
    o.pos = float4(o.uv * float2(2, -2) + float2(-1, 1), 1, 1);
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
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(1.0, 1.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 1.0, albedo.a);
    o.Normal = float4(OctEncodeCursorPass(n), saturate(gRoughnessScale * 0.9), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.0, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
    return o;
}

struct GlyphPassDenseOut {
    float4 Albedo   : SV_Target0;
    float4 Normal   : SV_Target1;
    float4 Material : SV_Target2;
    float2 Velocity : SV_Target3;
};
float2 OctWrapGlyphPassDense(float2 v) { return (1.0 - abs(v.yx)) * float2(v.x >= 0 ? 1 : -1, v.y >= 0 ? 1 : -1); }
float2 OctEncodeGlyphPassDense(float3 n) {
    n /= (abs(n.x) + abs(n.y) + abs(n.z));
    n.xy = n.z >= 0 ? n.xy : OctWrapGlyphPassDense(n.xy);
    return n.xy * 0.5 + 0.5;
}
GlyphPassDenseOut MainGlyphPassDense(float4 pos : SV_Position, float3 nrm : NORMAL, float2 uv : TEXCOORD0, float4 curClip : TEXCOORD1, float4 prevClip : TEXCOORD2) {
    GlyphPassDenseOut o;
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(4.0, 1.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 0.98, albedo.a);
    o.Normal = float4(OctEncodeGlyphPassDense(n), saturate(gRoughnessScale * 1.0), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.25, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
    return o;
}

struct VsOutRegionPassPacked { float4 pos : SV_Position; float2 uv : TEXCOORD0; };
VsOutRegionPassPacked FullscreenRegionPassPacked(uint id : SV_VertexID) {
    VsOutRegionPassPacked o;
    o.uv = float2((id << 1) & 2, id & 2);
    o.pos = float4(o.uv * float2(2, -2) + float2(-1, 1), 0, 1);
    return o;
}

static const float2 kPoissonCB82[128] = {
    float2(0.46474, -0.88329), float2(-0.22890, 0.38963), float2(0.03309, 0.54452),
    float2(0.78064, 0.50110), float2(-0.73924, 0.37189), float2(-0.83607, -0.48242),
    float2(0.45563, 0.65674), float2(0.58316, 0.42385), float2(0.05463, 0.32069),
    float2(0.18867, 0.94073), float2(-0.63657, -0.44376), float2(-0.68823, -0.28158),
    float2(-0.85835, 0.42832), float2(-0.38089, 0.26340), float2(0.25640, -0.69129),
    float2(0.16572, 0.86849), float2(-0.87043, 0.12486), float2(0.66218, -0.22119),
    float2(-0.09306, -0.03143), float2(0.80417, -0.42312), float2(0.17685, 0.71711),
    float2(0.61950, -0.60985), float2(0.84722, -0.45201), float2(-0.28204, 0.54273),
    float2(-0.93701, 0.16523), float2(-0.73180, -0.19203), float2(-0.00733, 0.48410),
    float2(0.89867, 0.14371), float2(0.17996, 0.95533), float2(0.60222, -0.24170),
    float2(0.65513, 0.14218), float2(-0.26988, 0.64896), float2(0.82783, 0.10921),
    float2(-0.33013, -0.08457), float2(0.03068, 0.59476), float2(-0.71347, 0.47042),
    float2(-0.38622, -0.58315), float2(-0.52920, -0.52382), float2(-0.29322, 0.41465),
    float2(0.12439, 0.63892), float2(0.46305, 0.22917), float2(-0.89942, 0.07480),
    float2(-0.14039, -0.94321), float2(-0.76833, 0.15606), float2(0.30865, -0.40103),
    float2(0.13297, -0.75819), float2(-0.14509, -0.74468), float2(-0.84105, -0.01755),
    float2(-0.41097, -0.56381), float2(-0.78508, -0.19822), float2(0.25438, 0.88999),
    float2(0.27577, -0.88664), float2(0.03981, -0.49050), float2(0.79773, 0.02897),
    float2(-0.18994, 0.48961), float2(-0.42228, -0.34375), float2(-0.41623, 0.27137),
    float2(0.62017, -0.10744), float2(-0.95217, -0.05003), float2(-0.93264, -0.24696),
    float2(0.04273, 0.17915), float2(-0.12313, -0.69030), float2(0.42606, 0.57573),
    float2(-0.03974, 0.94827), float2(-0.42178, -0.58117), float2(0.29551, 0.02145),
    float2(0.14978, -0.72780), float2(-0.62660, -0.45408), float2(0.45409, 0.57772),
    float2(-0.08479, 0.02866), float2(-0.06601, -0.82496), float2(0.42010, 0.61412),
    float2(0.33749, -0.88144), float2(-0.83647, -0.20357), float2(-0.25341, 0.09899),
    float2(-0.05631, -0.67395), float2(0.44304, -0.01847), float2(0.99425, 0.03688),
    float2(-0.27812, -0.13184), float2(-0.54871, -0.36774), float2(0.06330, -0.57433),
    float2(-0.48603, 0.51526), float2(-0.92242, 0.21800), float2(0.36313, 0.31316),
    float2(0.22134, -0.77662), float2(-0.34967, 0.14622), float2(-0.74041, -0.38427),
    float2(0.63015, 0.65276), float2(0.41006, 0.32242), float2(-0.61610, 0.15084),
    float2(0.33186, -0.87633), float2(-0.39291, 0.48316), float2(-0.69848, -0.03283),
    float2(-0.44617, -0.67985), float2(0.19653, -0.84301), float2(0.30030, 0.56250),
    float2(-0.10026, 0.90603), float2(0.06050, -0.02905), float2(-0.71793, 0.27223),
    float2(-0.26269, 0.75567), float2(0.11486, -0.13509), float2(0.63125, 0.25967),
    float2(0.65053, -0.70021), float2(-0.05246, 0.69224), float2(-0.00770, -0.90134),
    float2(0.34829, 0.38336), float2(-0.53850, -0.08607), float2(0.49833, -0.67909),
    float2(0.77213, -0.08819), float2(-0.48250, 0.64381), float2(-0.78330, -0.51316),
    float2(-0.31251, -0.32757), float2(-0.56757, 0.40508), float2(0.19914, -0.78738),
    float2(0.76072, 0.53633), float2(0.90354, -0.29685), float2(0.44396, 0.38521),
    float2(0.77095, 0.16266), float2(-0.86197, -0.39633), float2(0.02742, -0.71331),
    float2(-0.00400, 0.39920), float2(0.44904, 0.77469), float2(-0.55183, 0.71874),
    float2(0.64940, -0.66788), float2(-0.54568, 0.50464), float2(0.22360, 0.81642),
    float2(-0.76735, 0.58959), float2(-0.26496, -0.33055)
};

static const float2 kPoisson95BF[16] = {
    float2(0.72377, -0.14140), float2(0.01295, 0.84288), float2(-0.47539, -0.38359),
    float2(-0.19846, 0.53528), float2(-0.26436, -0.01062), float2(0.56310, 0.19934),
    float2(-0.53956, 0.09755), float2(0.92907, 0.33489), float2(-0.39325, -0.04176),
    float2(0.09548, -0.44869), float2(0.31727, 0.93452), float2(0.85168, -0.13072),
    float2(-0.36165, -0.36067), float2(-0.51293, -0.42345), float2(0.63923, -0.16124),
    float2(0.69264, -0.08825)
};

static const float2 kPoisson31BF[16] = {
    float2(-0.22636, -0.49948), float2(0.29951, 0.58963), float2(-0.31249, 0.19808),
    float2(0.10469, 0.59999), float2(0.77099, -0.37118), float2(-0.06418, 0.35071),
    float2(-0.60541, -0.08938), float2(-0.34105, 0.58891), float2(0.27914, -0.38746),
    float2(0.53765, 0.55468), float2(-0.07395, 0.33520), float2(0.51076, 0.76442),
    float2(-0.33760, -0.55059), float2(-0.61314, -0.20394), float2(-0.51349, -0.11519),
    float2(0.39391, 0.62951)
};

struct VsOutInputPassSparse { float4 pos : SV_Position; float2 uv : TEXCOORD0; };
VsOutInputPassSparse FullscreenInputPassSparse(uint id : SV_VertexID) {
    VsOutInputPassSparse o;
    o.uv = float2((id << 1) & 2, id & 2);
    o.pos = float4(o.uv * float2(2, -2) + float2(-1, 1), 0.5, 1);
    return o;
}

static const float2 kPoisson8EF3[24] = {
    float2(0.35795, -0.00215), float2(0.25520, -0.21054), float2(-0.26489, 0.62907),
    float2(0.08853, 0.53472), float2(0.45328, -0.16582), float2(0.26496, 0.43020),
    float2(0.38843, -0.30215), float2(-0.32931, 0.28559), float2(-0.51713, 0.28931),
    float2(0.13794, -0.03218), float2(-0.18809, -0.19835), float2(0.22733, -0.27258),
    float2(-0.13551, 0.48320), float2(-0.44873, -0.63227), float2(-0.16761, -0.49505),
    float2(-0.37755, -0.29434), float2(0.55252, -0.82611), float2(0.95909, -0.09990),
    float2(0.03489, -0.22741), float2(-0.85814, -0.48953), float2(-0.82444, -0.55672),
    float2(-0.16740, 0.17900), float2(0.28457, -0.80051), float2(0.97889, 0.14812)
};

struct VsOutCursorPassPacked { float4 pos : SV_Position; float2 uv : TEXCOORD0; };
VsOutCursorPassPacked FullscreenCursorPassPacked(uint id : SV_VertexID) {
    VsOutCursorPassPacked o;
    o.uv = float2((id << 1) & 2, id & 2);
    o.pos = float4(o.uv * float2(2, -2) + float2(-1, 1), 1, 1);
    return o;
}

struct GlyphPassLiteOut {
    float4 Albedo   : SV_Target0;
    float4 Normal   : SV_Target1;
    float4 Material : SV_Target2;
    float2 Velocity : SV_Target3;
};
float2 OctWrapGlyphPassLite(float2 v) { return (1.0 - abs(v.yx)) * float2(v.x >= 0 ? 1 : -1, v.y >= 0 ? 1 : -1); }
float2 OctEncodeGlyphPassLite(float3 n) {
    n /= (abs(n.x) + abs(n.y) + abs(n.z));
    n.xy = n.z >= 0 ? n.xy : OctWrapGlyphPassLite(n.xy);
    return n.xy * 0.5 + 0.5;
}
GlyphPassLiteOut MainGlyphPassLite(float4 pos : SV_Position, float3 nrm : NORMAL, float2 uv : TEXCOORD0, float4 curClip : TEXCOORD1, float4 prevClip : TEXCOORD2) {
    GlyphPassLiteOut o;
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(1.0, 4.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 1.0, albedo.a);
    o.Normal = float4(OctEncodeGlyphPassLite(n), saturate(gRoughnessScale * 0.9), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.25, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
    return o;
}

struct TokenPassOut {
    float4 Albedo   : SV_Target0;
    float4 Normal   : SV_Target1;
    float4 Material : SV_Target2;
    float2 Velocity : SV_Target3;
};
float2 OctWrapTokenPass(float2 v) { return (1.0 - abs(v.yx)) * float2(v.x >= 0 ? 1 : -1, v.y >= 0 ? 1 : -1); }
float2 OctEncodeTokenPass(float3 n) {
    n /= (abs(n.x) + abs(n.y) + abs(n.z));
    n.xy = n.z >= 0 ? n.xy : OctWrapTokenPass(n.xy);
    return n.xy * 0.5 + 0.5;
}
TokenPassOut MainTokenPass(float4 pos : SV_Position, float3 nrm : NORMAL, float2 uv : TEXCOORD0, float4 curClip : TEXCOORD1, float4 prevClip : TEXCOORD2) {
    TokenPassOut o;
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(4.0, 1.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 1.0, albedo.a);
    o.Normal = float4(OctEncodeTokenPass(n), saturate(gRoughnessScale * 0.9), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.0, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
    return o;
}

