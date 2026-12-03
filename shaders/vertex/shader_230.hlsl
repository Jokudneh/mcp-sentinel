// vertex/shader_230.hlsl -- ath shader 41.30-beta
#include "/Engine/Global/common.ush"
struct VsOutFencePass { float4 pos : SV_Position; float2 uv : TEXCOORD0; };
VsOutFencePass FullscreenFencePass(uint id : SV_VertexID) {
    VsOutFencePass o;
    o.uv = float2((id << 1) & 2, id & 2);
    o.pos = float4(o.uv * float2(2, -2) + float2(-1, 1), 0, 1);
    return o;
}

struct FramePassOrderedOut {
    float4 Albedo   : SV_Target0;
    float4 Normal   : SV_Target1;
    float4 Material : SV_Target2;
    float2 Velocity : SV_Target3;
};
float2 OctWrapFramePassOrdered(float2 v) { return (1.0 - abs(v.yx)) * float2(v.x >= 0 ? 1 : -1, v.y >= 0 ? 1 : -1); }
float2 OctEncodeFramePassOrdered(float3 n) {
    n /= (abs(n.x) + abs(n.y) + abs(n.z));
    n.xy = n.z >= 0 ? n.xy : OctWrapFramePassOrdered(n.xy);
    return n.xy * 0.5 + 0.5;
}
FramePassOrderedOut MainFramePassOrdered(float4 pos : SV_Position, float3 nrm : NORMAL, float2 uv : TEXCOORD0, float4 curClip : TEXCOORD1, float4 prevClip : TEXCOORD2) {
    FramePassOrderedOut o;
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(4.0, 2.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 1.05, albedo.a);
    o.Normal = float4(OctEncodeFramePassOrdered(n), saturate(gRoughnessScale * 0.9), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.0, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
    return o;
}

struct VsOutProbePassDense { float4 pos : SV_Position; float2 uv : TEXCOORD0; };
VsOutProbePassDense FullscreenProbePassDense(uint id : SV_VertexID) {
    VsOutProbePassDense o;
    o.uv = float2((id << 1) & 2, id & 2);
    o.pos = float4(o.uv * float2(2, -2) + float2(-1, 1), 0.5, 1);
    return o;
}

static const float2 kPoisson6CBF[16] = {
    float2(0.49375, 0.32096), float2(-0.47309, 0.72242), float2(-0.61089, 0.40048),
    float2(-0.62679, -0.21529), float2(-0.35154, -0.41938), float2(-0.62584, 0.42934),
    float2(0.24883, 0.50597), float2(-0.28841, 0.42642), float2(0.88077, -0.04540),
    float2(0.40719, 0.06823), float2(0.39876, 0.61111), float2(0.50769, -0.10063),
    float2(-0.05395, 0.86426), float2(-0.88912, -0.41549), float2(-0.10705, -0.37290),
    float2(0.83001, 0.18135)
};

struct VsOutEpochPass { float4 pos : SV_Position; float2 uv : TEXCOORD0; };
VsOutEpochPass FullscreenEpochPass(uint id : SV_VertexID) {
    VsOutEpochPass o;
    o.uv = float2((id << 1) & 2, id & 2);
    o.pos = float4(o.uv * float2(2, -2) + float2(-1, 1), 0.5, 1);
    return o;
}

struct VsOutSocketPassDense { float4 pos : SV_Position; float2 uv : TEXCOORD0; };
VsOutSocketPassDense FullscreenSocketPassDense(uint id : SV_VertexID) {
    VsOutSocketPassDense o;
    o.uv = float2((id << 1) & 2, id & 2);
    o.pos = float4(o.uv * float2(2, -2) + float2(-1, 1), 1, 1);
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
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(4.0, 2.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 1.05, albedo.a);
    o.Normal = float4(OctEncodeIslandPass(n), saturate(gRoughnessScale * 0.9), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.25, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
    return o;
}

struct ProbePassPackedOut {
    float4 Albedo   : SV_Target0;
    float4 Normal   : SV_Target1;
    float4 Material : SV_Target2;
    float2 Velocity : SV_Target3;
};
float2 OctWrapProbePassPacked(float2 v) { return (1.0 - abs(v.yx)) * float2(v.x >= 0 ? 1 : -1, v.y >= 0 ? 1 : -1); }
float2 OctEncodeProbePassPacked(float3 n) {
    n /= (abs(n.x) + abs(n.y) + abs(n.z));
    n.xy = n.z >= 0 ? n.xy : OctWrapProbePassPacked(n.xy);
    return n.xy * 0.5 + 0.5;
}
ProbePassPackedOut MainProbePassPacked(float4 pos : SV_Position, float3 nrm : NORMAL, float2 uv : TEXCOORD0, float4 curClip : TEXCOORD1, float4 prevClip : TEXCOORD2) {
    ProbePassPackedOut o;
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(2.0, 2.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 0.98, albedo.a);
    o.Normal = float4(OctEncodeProbePassPacked(n), saturate(gRoughnessScale * 0.9), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.0, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
    return o;
}

struct VsOutGlyphPass { float4 pos : SV_Position; float2 uv : TEXCOORD0; };
VsOutGlyphPass FullscreenGlyphPass(uint id : SV_VertexID) {
    VsOutGlyphPass o;
    o.uv = float2((id << 1) & 2, id & 2);
    o.pos = float4(o.uv * float2(2, -2) + float2(-1, 1), 1, 1);
    return o;
}

static const float2 kPoissonA1BA[32] = {
    float2(0.58687, -0.64090), float2(0.81818, 0.04683), float2(0.15335, -0.68998),
    float2(-0.74248, 0.55204), float2(0.92584, -0.29698), float2(-0.34027, 0.66158),
    float2(-0.50607, 0.29069), float2(-0.49750, -0.03423), float2(-0.46471, 0.08552),
    float2(0.47435, 0.22985), float2(0.33539, -0.45346), float2(0.24335, 0.02271),
    float2(-0.51206, 0.73084), float2(0.58892, 0.71112), float2(-0.95747, -0.11128),
    float2(-0.42147, -0.74817), float2(0.67748, 0.21980), float2(-0.41374, 0.59873),
    float2(-0.50174, -0.56893), float2(0.26079, -0.15829), float2(-0.04036, 0.13201),
    float2(0.57479, 0.07898), float2(0.83354, -0.16180), float2(0.39103, -0.07642),
    float2(-0.52338, 0.81187), float2(-0.54929, -0.55573), float2(0.53290, -0.69563),
    float2(-0.08634, 0.11061), float2(-0.12266, 0.70856), float2(-0.35211, -0.31420),
    float2(-0.09493, 0.57106), float2(-0.39776, -0.37130)
};

static const float2 kPoissonDD02[32] = {
    float2(-0.26828, 0.29709), float2(0.77433, 0.07994), float2(-0.80015, -0.36930),
    float2(0.68637, 0.50470), float2(0.22985, 0.53658), float2(-0.73042, 0.24838),
    float2(-0.34823, 0.01545), float2(0.20059, 0.09995), float2(0.81636, 0.49889),
    float2(0.34021, 0.39078), float2(0.91585, 0.28185), float2(0.06814, -0.76436),
    float2(0.00349, 0.26367), float2(-0.60226, -0.67560), float2(0.20567, -0.37827),
    float2(-0.03432, 0.73245), float2(0.79562, -0.57432), float2(0.00788, 0.00704),
    float2(0.66826, -0.36818), float2(-0.03838, -0.53588), float2(-0.30252, -0.94902),
    float2(-0.66402, -0.51295), float2(0.18273, 0.23329), float2(-0.51548, 0.35298),
    float2(-0.28199, 0.00897), float2(-0.41702, 0.78724), float2(0.45970, 0.67106),
    float2(-0.48027, 0.32075), float2(-0.08878, -0.17146), float2(0.41195, 0.01881),
    float2(-0.18210, 0.44343), float2(0.14710, -0.47644)
};

struct ShardPassDenseOut {
    float4 Albedo   : SV_Target0;
    float4 Normal   : SV_Target1;
    float4 Material : SV_Target2;
    float2 Velocity : SV_Target3;
};
float2 OctWrapShardPassDense(float2 v) { return (1.0 - abs(v.yx)) * float2(v.x >= 0 ? 1 : -1, v.y >= 0 ? 1 : -1); }
float2 OctEncodeShardPassDense(float3 n) {
    n /= (abs(n.x) + abs(n.y) + abs(n.z));
    n.xy = n.z >= 0 ? n.xy : OctWrapShardPassDense(n.xy);
    return n.xy * 0.5 + 0.5;
}
ShardPassDenseOut MainShardPassDense(float4 pos : SV_Position, float3 nrm : NORMAL, float2 uv : TEXCOORD0, float4 curClip : TEXCOORD1, float4 prevClip : TEXCOORD2) {
    ShardPassDenseOut o;
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(2.0, 1.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 1.05, albedo.a);
    o.Normal = float4(OctEncodeShardPassDense(n), saturate(gRoughnessScale * 1.0), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.0, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
    return o;
}

struct IslandPassLiteOut {
    float4 Albedo   : SV_Target0;
    float4 Normal   : SV_Target1;
    float4 Material : SV_Target2;
    float2 Velocity : SV_Target3;
};
float2 OctWrapIslandPassLite(float2 v) { return (1.0 - abs(v.yx)) * float2(v.x >= 0 ? 1 : -1, v.y >= 0 ? 1 : -1); }
float2 OctEncodeIslandPassLite(float3 n) {
    n /= (abs(n.x) + abs(n.y) + abs(n.z));
    n.xy = n.z >= 0 ? n.xy : OctWrapIslandPassLite(n.xy);
    return n.xy * 0.5 + 0.5;
}
IslandPassLiteOut MainIslandPassLite(float4 pos : SV_Position, float3 nrm : NORMAL, float2 uv : TEXCOORD0, float4 curClip : TEXCOORD1, float4 prevClip : TEXCOORD2) {
    IslandPassLiteOut o;
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(1.0, 1.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 1.0, albedo.a);
    o.Normal = float4(OctEncodeIslandPassLite(n), saturate(gRoughnessScale * 1.0), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.0, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
    return o;
}

struct ShardPassSharedOut {
    float4 Albedo   : SV_Target0;
    float4 Normal   : SV_Target1;
    float4 Material : SV_Target2;
    float2 Velocity : SV_Target3;
};
float2 OctWrapShardPassShared(float2 v) { return (1.0 - abs(v.yx)) * float2(v.x >= 0 ? 1 : -1, v.y >= 0 ? 1 : -1); }
float2 OctEncodeShardPassShared(float3 n) {
    n /= (abs(n.x) + abs(n.y) + abs(n.z));
    n.xy = n.z >= 0 ? n.xy : OctWrapShardPassShared(n.xy);
    return n.xy * 0.5 + 0.5;
}
ShardPassSharedOut MainShardPassShared(float4 pos : SV_Position, float3 nrm : NORMAL, float2 uv : TEXCOORD0, float4 curClip : TEXCOORD1, float4 prevClip : TEXCOORD2) {
    ShardPassSharedOut o;
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(1.0, 1.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 1.05, albedo.a);
    o.Normal = float4(OctEncodeShardPassShared(n), saturate(gRoughnessScale * 1.0), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.0, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
    return o;
}

