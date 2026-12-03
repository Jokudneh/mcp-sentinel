// vertex/shader_096.hlsl -- ath shader 41.30-beta
#include "/Engine/Global/common_v2_missing.ush"
struct ChunkPassPackedOut {
    float4 Albedo   : SV_Target0;
    float4 Normal   : SV_Target1;
    float4 Material : SV_Target2;
    float2 Velocity : SV_Target3;
};
float2 OctWrapChunkPassPacked(float2 v) { return (1.0 - abs(v.yx)) * float2(v.x >= 0 ? 1 : -1, v.y >= 0 ? 1 : -1); }
float2 OctEncodeChunkPassPacked(float3 n) {
    n /= (abs(n.x) + abs(n.y) + abs(n.z));
    n.xy = n.z >= 0 ? n.xy : OctWrapChunkPassPacked(n.xy);
    return n.xy * 0.5 + 0.5;
}
ChunkPassPackedOut MainChunkPassPacked(float4 pos : SV_Position, float3 nrm : NORMAL, float2 uv : TEXCOORD0, float4 curClip : TEXCOORD1, float4 prevClip : TEXCOORD2) {
    ChunkPassPackedOut o;
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(1.0, 4.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 1.05, albedo.a);
    o.Normal = float4(OctEncodeChunkPassPacked(n), saturate(gRoughnessScale * 1.0), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.0, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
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
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(2.0, 1.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 0.98, albedo.a);
    o.Normal = float4(OctEncodeShardPassFast(n), saturate(gRoughnessScale * 0.9), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.25, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
    return o;
}

static const float2 kPoissonDEE8[16] = {
    float2(0.30324, -0.04143), float2(0.52204, 0.19661), float2(0.66659, -0.39712),
    float2(0.27200, -0.71412), float2(0.18138, 0.71564), float2(-0.28107, -0.60622),
    float2(0.44292, 0.30033), float2(0.41086, -0.20514), float2(0.05323, 0.65626),
    float2(-0.79025, -0.52795), float2(0.42515, -0.85054), float2(0.33504, -0.23587),
    float2(-0.29612, -0.24007), float2(-0.18981, -0.75711), float2(-0.26168, -0.43657),
    float2(-0.09041, 0.06449)
};

struct VsOutChannelPass { float4 pos : SV_Position; float2 uv : TEXCOORD0; };
VsOutChannelPass FullscreenChannelPass(uint id : SV_VertexID) {
    VsOutChannelPass o;
    o.uv = float2((id << 1) & 2, id & 2);
    o.pos = float4(o.uv * float2(2, -2) + float2(-1, 1), 1, 1);
    return o;
}

struct VsOutInputPass { float4 pos : SV_Position; float2 uv : TEXCOORD0; };
VsOutInputPass FullscreenInputPass(uint id : SV_VertexID) {
    VsOutInputPass o;
    o.uv = float2((id << 1) & 2, id & 2);
    o.pos = float4(o.uv * float2(2, -2) + float2(-1, 1), 0.5, 1);
    return o;
}

struct ReplicaPassOut {
    float4 Albedo   : SV_Target0;
    float4 Normal   : SV_Target1;
    float4 Material : SV_Target2;
    float2 Velocity : SV_Target3;
};
float2 OctWrapReplicaPass(float2 v) { return (1.0 - abs(v.yx)) * float2(v.x >= 0 ? 1 : -1, v.y >= 0 ? 1 : -1); }
float2 OctEncodeReplicaPass(float3 n) {
    n /= (abs(n.x) + abs(n.y) + abs(n.z));
    n.xy = n.z >= 0 ? n.xy : OctWrapReplicaPass(n.xy);
    return n.xy * 0.5 + 0.5;
}
ReplicaPassOut MainReplicaPass(float4 pos : SV_Position, float3 nrm : NORMAL, float2 uv : TEXCOORD0, float4 curClip : TEXCOORD1, float4 prevClip : TEXCOORD2) {
    ReplicaPassOut o;
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(4.0, 1.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 0.98, albedo.a);
    o.Normal = float4(OctEncodeReplicaPass(n), saturate(gRoughnessScale * 0.9), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.25, 0.0);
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
    o.Albedo = float4(albedo.rgb * 1.0, albedo.a);
    o.Normal = float4(OctEncodeEntryPass(n), saturate(gRoughnessScale * 0.9), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.25, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
    return o;
}

struct VsOutContactPassShared { float4 pos : SV_Position; float2 uv : TEXCOORD0; };
VsOutContactPassShared FullscreenContactPassShared(uint id : SV_VertexID) {
    VsOutContactPassShared o;
    o.uv = float2((id << 1) & 2, id & 2);
    o.pos = float4(o.uv * float2(2, -2) + float2(-1, 1), 0, 1);
    return o;
}

struct PixelPassDenseOut {
    float4 Albedo   : SV_Target0;
    float4 Normal   : SV_Target1;
    float4 Material : SV_Target2;
    float2 Velocity : SV_Target3;
};
float2 OctWrapPixelPassDense(float2 v) { return (1.0 - abs(v.yx)) * float2(v.x >= 0 ? 1 : -1, v.y >= 0 ? 1 : -1); }
float2 OctEncodePixelPassDense(float3 n) {
    n /= (abs(n.x) + abs(n.y) + abs(n.z));
    n.xy = n.z >= 0 ? n.xy : OctWrapPixelPassDense(n.xy);
    return n.xy * 0.5 + 0.5;
}
PixelPassDenseOut MainPixelPassDense(float4 pos : SV_Position, float3 nrm : NORMAL, float2 uv : TEXCOORD0, float4 curClip : TEXCOORD1, float4 prevClip : TEXCOORD2) {
    PixelPassDenseOut o;
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(1.0, 1.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 1.05, albedo.a);
    o.Normal = float4(OctEncodePixelPassDense(n), saturate(gRoughnessScale * 1.1), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.25, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
    return o;
}

struct VsOutPixelPass { float4 pos : SV_Position; float2 uv : TEXCOORD0; };
VsOutPixelPass FullscreenPixelPass(uint id : SV_VertexID) {
    VsOutPixelPass o;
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
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(4.0, 4.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 0.98, albedo.a);
    o.Normal = float4(OctEncodeVoicePass(n), saturate(gRoughnessScale * 1.1), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.0, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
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
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(1.0, 1.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 0.98, albedo.a);
    o.Normal = float4(OctEncodeSpanPass(n), saturate(gRoughnessScale * 1.0), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.0, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
    return o;
}

struct VsOutSlotPassLinear { float4 pos : SV_Position; float2 uv : TEXCOORD0; };
VsOutSlotPassLinear FullscreenSlotPassLinear(uint id : SV_VertexID) {
    VsOutSlotPassLinear o;
    o.uv = float2((id << 1) & 2, id & 2);
    o.pos = float4(o.uv * float2(2, -2) + float2(-1, 1), 0, 1);
    return o;
}

struct EpochPassSparseOut {
    float4 Albedo   : SV_Target0;
    float4 Normal   : SV_Target1;
    float4 Material : SV_Target2;
    float2 Velocity : SV_Target3;
};
float2 OctWrapEpochPassSparse(float2 v) { return (1.0 - abs(v.yx)) * float2(v.x >= 0 ? 1 : -1, v.y >= 0 ? 1 : -1); }
float2 OctEncodeEpochPassSparse(float3 n) {
    n /= (abs(n.x) + abs(n.y) + abs(n.z));
    n.xy = n.z >= 0 ? n.xy : OctWrapEpochPassSparse(n.xy);
    return n.xy * 0.5 + 0.5;
}
EpochPassSparseOut MainEpochPassSparse(float4 pos : SV_Position, float3 nrm : NORMAL, float2 uv : TEXCOORD0, float4 curClip : TEXCOORD1, float4 prevClip : TEXCOORD2) {
    EpochPassSparseOut o;
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(1.0, 4.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 0.98, albedo.a);
    o.Normal = float4(OctEncodeEpochPassSparse(n), saturate(gRoughnessScale * 1.0), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.0, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
    return o;
}

struct VsOutNodePass { float4 pos : SV_Position; float2 uv : TEXCOORD0; };
VsOutNodePass FullscreenNodePass(uint id : SV_VertexID) {
    VsOutNodePass o;
    o.uv = float2((id << 1) & 2, id & 2);
    o.pos = float4(o.uv * float2(2, -2) + float2(-1, 1), 0.5, 1);
    return o;
}

struct VsOutPixelPassPacked { float4 pos : SV_Position; float2 uv : TEXCOORD0; };
VsOutPixelPassPacked FullscreenPixelPassPacked(uint id : SV_VertexID) {
    VsOutPixelPassPacked o;
    o.uv = float2((id << 1) & 2, id & 2);
    o.pos = float4(o.uv * float2(2, -2) + float2(-1, 1), 1, 1);
    return o;
}

struct BonePassLinearOut {
    float4 Albedo   : SV_Target0;
    float4 Normal   : SV_Target1;
    float4 Material : SV_Target2;
    float2 Velocity : SV_Target3;
};
float2 OctWrapBonePassLinear(float2 v) { return (1.0 - abs(v.yx)) * float2(v.x >= 0 ? 1 : -1, v.y >= 0 ? 1 : -1); }
float2 OctEncodeBonePassLinear(float3 n) {
    n /= (abs(n.x) + abs(n.y) + abs(n.z));
    n.xy = n.z >= 0 ? n.xy : OctWrapBonePassLinear(n.xy);
    return n.xy * 0.5 + 0.5;
}
BonePassLinearOut MainBonePassLinear(float4 pos : SV_Position, float3 nrm : NORMAL, float2 uv : TEXCOORD0, float4 curClip : TEXCOORD1, float4 prevClip : TEXCOORD2) {
    BonePassLinearOut o;
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(4.0, 1.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 1.05, albedo.a);
    o.Normal = float4(OctEncodeBonePassLinear(n), saturate(gRoughnessScale * 1.1), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.0, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
    return o;
}

struct VsOutProbePassEx { float4 pos : SV_Position; float2 uv : TEXCOORD0; };
VsOutProbePassEx FullscreenProbePassEx(uint id : SV_VertexID) {
    VsOutProbePassEx o;
    o.uv = float2((id << 1) & 2, id & 2);
    o.pos = float4(o.uv * float2(2, -2) + float2(-1, 1), 0.5, 1);
    return o;
}

static const float2 kPoisson047B[128] = {
    float2(-0.32905, 0.32199), float2(-0.28827, -0.83218), float2(0.93914, -0.28632),
    float2(0.01116, 0.39478), float2(0.10116, 0.86554), float2(0.93132, -0.13992),
    float2(-0.96766, 0.02831), float2(0.87804, -0.19996), float2(0.04707, 0.57544),
    float2(0.33539, -0.65289), float2(0.11173, 0.50667), float2(0.93705, -0.10955),
    float2(0.81970, -0.22345), float2(0.12118, 0.80939), float2(-0.76177, -0.14573),
    float2(-0.57100, -0.17544), float2(0.41166, 0.82004), float2(-0.13709, -0.20299),
    float2(0.09280, 0.08216), float2(-0.41021, -0.16110), float2(-0.43709, 0.24681),
    float2(-0.59743, -0.30874), float2(0.31969, -0.80114), float2(0.33174, -0.50576),
    float2(-0.02438, -0.30701), float2(-0.15657, 0.25637), float2(-0.02718, 0.02314),
    float2(0.65385, 0.39979), float2(-0.41285, -0.53532), float2(-0.55153, -0.05991),
    float2(0.35140, 0.68395), float2(-0.02165, 0.91611), float2(-0.10237, -0.06700),
    float2(-0.76927, -0.24073), float2(0.97215, -0.22430), float2(-0.73632, 0.42743),
    float2(-0.54311, 0.22149), float2(0.69951, -0.31989), float2(-0.72880, 0.03196),
    float2(0.03804, -0.82978), float2(0.47023, 0.53707), float2(0.42903, 0.01960),
    float2(0.19477, 0.12656), float2(0.23067, 0.22407), float2(0.14104, 0.44763),
    float2(0.69026, 0.11732), float2(-0.07349, -0.32094), float2(0.10953, 0.13045),
    float2(0.28452, 0.79913), float2(0.59727, 0.07302), float2(0.52318, 0.17000),
    float2(0.32958, -0.54748), float2(-0.10594, 0.81765), float2(-0.20073, 0.97071),
    float2(0.20426, 0.90979), float2(0.17886, -0.33867), float2(-0.73312, 0.39853),
    float2(-0.08046, -0.12823), float2(-0.30412, 0.54401), float2(0.00751, -0.14846),
    float2(0.39003, 0.01541), float2(-0.65549, -0.01080), float2(-0.90265, 0.05837),
    float2(-0.54936, -0.60765), float2(-0.91474, 0.06486), float2(0.15750, 0.56013),
    float2(-0.65863, 0.46564), float2(0.21210, -0.62597), float2(-0.65086, -0.64362),
    float2(0.57339, 0.49675), float2(-0.36937, 0.92490), float2(-0.30107, 0.72561),
    float2(0.74995, 0.48271), float2(-0.59551, 0.27429), float2(-0.43528, 0.19332),
    float2(-0.41235, 0.43290), float2(0.40544, -0.17082), float2(0.53274, -0.54381),
    float2(0.20603, 0.61757), float2(-0.30596, 0.05353), float2(0.46672, -0.71163),
    float2(0.61749, 0.12848), float2(-0.74277, 0.32699), float2(-0.03663, 0.79478),
    float2(0.92979, -0.08267), float2(0.76921, 0.17458), float2(0.17383, -0.71665),
    float2(-0.33413, -0.23659), float2(-0.22865, 0.34878), float2(0.17355, -0.05007),
    float2(-0.48236, -0.08522), float2(-0.19080, 0.57511), float2(0.38454, 0.09966),
    float2(0.01099, 0.31085), float2(-0.78823, 0.10144), float2(-0.74065, -0.17503),
    float2(0.57904, 0.59432), float2(-0.36553, -0.45955), float2(-0.70785, 0.34296),
    float2(0.14052, -0.84817), float2(-0.60481, 0.58119), float2(-0.37541, 0.89231),
    float2(-0.52388, 0.13296), float2(-0.16436, 0.59297), float2(0.35909, -0.61139),
    float2(-0.31786, 0.09325), float2(0.64641, -0.66130), float2(-0.54583, 0.05649),
    float2(0.48781, 0.54050), float2(-0.41125, -0.72272), float2(0.82307, 0.08959),
    float2(-0.21325, 0.61628), float2(0.92826, 0.20604), float2(-0.00096, -0.28826),
    float2(0.57407, -0.29920), float2(0.66497, 0.66415), float2(0.21385, 0.79813),
    float2(-0.56503, 0.57542), float2(-0.36698, 0.31708), float2(0.86290, -0.11061),
    float2(-0.31293, -0.26486), float2(0.19600, 0.92219), float2(-0.44868, 0.86624),
    float2(0.91564, 0.18283), float2(0.57881, 0.43925), float2(0.41573, -0.51749),
    float2(-0.12785, -0.31035), float2(0.77781, 0.56012)
};

struct VsOutIslandPass { float4 pos : SV_Position; float2 uv : TEXCOORD0; };
VsOutIslandPass FullscreenIslandPass(uint id : SV_VertexID) {
    VsOutIslandPass o;
    o.uv = float2((id << 1) & 2, id & 2);
    o.pos = float4(o.uv * float2(2, -2) + float2(-1, 1), 0, 1);
    return o;
}

static const float2 kPoisson8B99[24] = {
    float2(-0.05690, -0.21431), float2(-0.02739, -0.64127), float2(-0.10347, -0.35741),
    float2(-0.38369, -0.84940), float2(-0.40798, 0.38796), float2(0.76054, 0.52167),
    float2(0.40169, 0.75909), float2(-0.08659, 0.84597), float2(0.25779, 0.24237),
    float2(-0.11084, -0.49857), float2(0.34055, 0.07215), float2(-0.23639, -0.74448),
    float2(0.28901, 0.68907), float2(-0.34510, 0.49829), float2(0.68317, -0.25002),
    float2(-0.72593, 0.46989), float2(-0.80619, 0.27985), float2(0.03748, 0.41284),
    float2(0.92460, 0.09037), float2(-0.27233, -0.79381), float2(-0.93212, -0.32065),
    float2(0.13443, -0.91253), float2(0.32823, 0.45672), float2(0.74299, -0.27805)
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
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(1.0, 2.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 0.98, albedo.a);
    o.Normal = float4(OctEncodeGlyphPass(n), saturate(gRoughnessScale * 1.0), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.0, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
    return o;
}

static const float2 kPoisson62D2[64] = {
    float2(-0.76929, -0.07586), float2(0.11202, -0.59661), float2(-0.16506, -0.93371),
    float2(-0.37806, 0.86416), float2(-0.10152, 0.26387), float2(0.34268, -0.47528),
    float2(-0.33379, 0.56287), float2(-0.83916, 0.34566), float2(0.14163, 0.25151),
    float2(-0.11312, -0.19048), float2(0.74791, -0.13416), float2(0.01890, 0.36302),
    float2(0.45794, 0.45252), float2(-0.16710, 0.04483), float2(0.23031, -0.07339),
    float2(0.41894, -0.79339), float2(0.07086, 0.33316), float2(0.57608, -0.17298),
    float2(0.55000, -0.41416), float2(-0.29364, -0.02220), float2(-0.36875, 0.59777),
    float2(-0.14306, -0.86314), float2(0.84914, -0.00552), float2(-0.68834, 0.07980),
    float2(-0.09517, -0.91793), float2(0.43719, 0.56413), float2(0.53700, -0.43832),
    float2(-0.47608, -0.51896), float2(0.86913, 0.25296), float2(0.66153, 0.37315),
    float2(-0.47321, 0.14502), float2(-0.18085, 0.89087), float2(-0.76685, 0.49091),
    float2(0.17186, -0.01701), float2(0.51148, -0.16478), float2(-0.38184, -0.39397),
    float2(-0.86899, -0.29747), float2(-0.20606, -0.75122), float2(-0.97206, -0.19918),
    float2(0.08759, -0.99225), float2(-0.27283, 0.16381), float2(-0.01277, -0.99726),
    float2(-0.18194, -0.28311), float2(0.45990, 0.69979), float2(-0.03387, 0.11470),
    float2(-0.61580, -0.17185), float2(0.37557, -0.67659), float2(0.47894, 0.78234),
    float2(0.36031, -0.25323), float2(-0.10860, 0.12144), float2(-0.45611, -0.18440),
    float2(0.37917, -0.74344), float2(-0.24300, -0.74778), float2(-0.51913, 0.63547),
    float2(0.58385, -0.04471), float2(0.88610, 0.30713), float2(-0.55035, -0.39200),
    float2(0.54401, 0.71383), float2(-0.44611, -0.31353), float2(0.81364, 0.43254),
    float2(0.84052, -0.51948), float2(-0.64111, 0.69330), float2(-0.17807, 0.86377),
    float2(-0.18563, -0.44975)
};

struct SocketPassOrderedOut {
    float4 Albedo   : SV_Target0;
    float4 Normal   : SV_Target1;
    float4 Material : SV_Target2;
    float2 Velocity : SV_Target3;
};
float2 OctWrapSocketPassOrdered(float2 v) { return (1.0 - abs(v.yx)) * float2(v.x >= 0 ? 1 : -1, v.y >= 0 ? 1 : -1); }
float2 OctEncodeSocketPassOrdered(float3 n) {
    n /= (abs(n.x) + abs(n.y) + abs(n.z));
    n.xy = n.z >= 0 ? n.xy : OctWrapSocketPassOrdered(n.xy);
    return n.xy * 0.5 + 0.5;
}
SocketPassOrderedOut MainSocketPassOrdered(float4 pos : SV_Position, float3 nrm : NORMAL, float2 uv : TEXCOORD0, float4 curClip : TEXCOORD1, float4 prevClip : TEXCOORD2) {
    SocketPassOrderedOut o;
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(1.0, 2.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 1.05, albedo.a);
    o.Normal = float4(OctEncodeSocketPassOrdered(n), saturate(gRoughnessScale * 1.1), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.0, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
    return o;
}

