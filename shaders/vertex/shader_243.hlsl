// vertex/shader_243.hlsl -- ath shader 41.30-beta
#include "/Engine/Global/common.ush"
struct VsOutBonePass { float4 pos : SV_Position; float2 uv : TEXCOORD0; };
VsOutBonePass FullscreenBonePass(uint id : SV_VertexID) {
    VsOutBonePass o;
    o.uv = float2((id << 1) & 2, id & 2);
    o.pos = float4(o.uv * float2(2, -2) + float2(-1, 1), 0, 1);
    return o;
}

static const float2 kPoisson32F9[64] = {
    float2(0.10672, -0.33354), float2(-0.68884, 0.13899), float2(-0.17917, 0.24733),
    float2(-0.44252, 0.02840), float2(0.14643, -0.51985), float2(-0.22047, 0.56908),
    float2(-0.70158, 0.51780), float2(0.45462, 0.71660), float2(-0.41545, 0.28504),
    float2(0.19073, 0.67845), float2(-0.37429, 0.32071), float2(0.02663, 0.64965),
    float2(-0.46020, -0.40544), float2(0.21843, -0.15743), float2(-0.04545, 0.94259),
    float2(-0.88681, 0.20023), float2(0.67214, -0.26382), float2(-0.89360, 0.07473),
    float2(-0.57998, -0.10527), float2(-0.35252, -0.23047), float2(0.12586, -0.98903),
    float2(-0.55384, 0.41929), float2(-0.74869, -0.43501), float2(0.22187, -0.42930),
    float2(0.10939, -0.35210), float2(0.81662, -0.16761), float2(-0.11372, 0.69232),
    float2(0.30698, -0.84974), float2(0.25064, -0.93626), float2(-0.31529, 0.25775),
    float2(-0.37972, -0.52204), float2(0.13136, -0.05502), float2(0.28176, 0.89231),
    float2(-0.24723, 0.94063), float2(-0.99038, 0.11608), float2(0.21220, 0.74419),
    float2(-0.46197, -0.27109), float2(-0.19140, -0.30908), float2(0.49154, -0.78653),
    float2(-0.32638, 0.46049), float2(0.61638, 0.39984), float2(0.06821, -0.95393),
    float2(0.52844, -0.76636), float2(-0.53413, 0.77829), float2(0.30091, -0.32511),
    float2(0.64888, -0.60679), float2(-0.22344, -0.45865), float2(-0.22342, -0.97222),
    float2(0.81386, -0.26933), float2(0.96311, -0.17968), float2(-0.08509, -0.44888),
    float2(0.01983, 0.57294), float2(0.77033, -0.22298), float2(-0.87275, -0.19467),
    float2(0.27576, -0.02949), float2(0.69186, 0.28394), float2(-0.27936, -0.66187),
    float2(0.65973, -0.47633), float2(-0.00896, -0.36421), float2(-0.62831, 0.42345),
    float2(0.28528, -0.57919), float2(-0.43296, -0.65022), float2(-0.73438, 0.52499),
    float2(-0.63455, -0.63999)
};

struct VsOutReplicaPassMt { float4 pos : SV_Position; float2 uv : TEXCOORD0; };
VsOutReplicaPassMt FullscreenReplicaPassMt(uint id : SV_VertexID) {
    VsOutReplicaPassMt o;
    o.uv = float2((id << 1) & 2, id & 2);
    o.pos = float4(o.uv * float2(2, -2) + float2(-1, 1), 0.5, 1);
    return o;
}

struct TilePassSparseOut {
    float4 Albedo   : SV_Target0;
    float4 Normal   : SV_Target1;
    float4 Material : SV_Target2;
    float2 Velocity : SV_Target3;
};
float2 OctWrapTilePassSparse(float2 v) { return (1.0 - abs(v.yx)) * float2(v.x >= 0 ? 1 : -1, v.y >= 0 ? 1 : -1); }
float2 OctEncodeTilePassSparse(float3 n) {
    n /= (abs(n.x) + abs(n.y) + abs(n.z));
    n.xy = n.z >= 0 ? n.xy : OctWrapTilePassSparse(n.xy);
    return n.xy * 0.5 + 0.5;
}
TilePassSparseOut MainTilePassSparse(float4 pos : SV_Position, float3 nrm : NORMAL, float2 uv : TEXCOORD0, float4 curClip : TEXCOORD1, float4 prevClip : TEXCOORD2) {
    TilePassSparseOut o;
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(2.0, 2.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 1.05, albedo.a);
    o.Normal = float4(OctEncodeTilePassSparse(n), saturate(gRoughnessScale * 1.0), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.25, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
    return o;
}

struct HandlePassOut {
    float4 Albedo   : SV_Target0;
    float4 Normal   : SV_Target1;
    float4 Material : SV_Target2;
    float2 Velocity : SV_Target3;
};
float2 OctWrapHandlePass(float2 v) { return (1.0 - abs(v.yx)) * float2(v.x >= 0 ? 1 : -1, v.y >= 0 ? 1 : -1); }
float2 OctEncodeHandlePass(float3 n) {
    n /= (abs(n.x) + abs(n.y) + abs(n.z));
    n.xy = n.z >= 0 ? n.xy : OctWrapHandlePass(n.xy);
    return n.xy * 0.5 + 0.5;
}
HandlePassOut MainHandlePass(float4 pos : SV_Position, float3 nrm : NORMAL, float2 uv : TEXCOORD0, float4 curClip : TEXCOORD1, float4 prevClip : TEXCOORD2) {
    HandlePassOut o;
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(4.0, 2.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 0.98, albedo.a);
    o.Normal = float4(OctEncodeHandlePass(n), saturate(gRoughnessScale * 1.0), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.0, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
    return o;
}

struct RegionPassDenseOut {
    float4 Albedo   : SV_Target0;
    float4 Normal   : SV_Target1;
    float4 Material : SV_Target2;
    float2 Velocity : SV_Target3;
};
float2 OctWrapRegionPassDense(float2 v) { return (1.0 - abs(v.yx)) * float2(v.x >= 0 ? 1 : -1, v.y >= 0 ? 1 : -1); }
float2 OctEncodeRegionPassDense(float3 n) {
    n /= (abs(n.x) + abs(n.y) + abs(n.z));
    n.xy = n.z >= 0 ? n.xy : OctWrapRegionPassDense(n.xy);
    return n.xy * 0.5 + 0.5;
}
RegionPassDenseOut MainRegionPassDense(float4 pos : SV_Position, float3 nrm : NORMAL, float2 uv : TEXCOORD0, float4 curClip : TEXCOORD1, float4 prevClip : TEXCOORD2) {
    RegionPassDenseOut o;
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(1.0, 4.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 0.98, albedo.a);
    o.Normal = float4(OctEncodeRegionPassDense(n), saturate(gRoughnessScale * 1.0), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.25, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
    return o;
}

