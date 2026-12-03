// vertex/shader_187.hlsl -- ath shader 41.30-beta
#include "/Engine/Global/common.ush"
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
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(4.0, 1.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 0.98, albedo.a);
    o.Normal = float4(OctEncodeFencePass(n), saturate(gRoughnessScale * 1.0), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.25, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
    return o;
}

struct VsOutTilePass { float4 pos : SV_Position; float2 uv : TEXCOORD0; };
VsOutTilePass FullscreenTilePass(uint id : SV_VertexID) {
    VsOutTilePass o;
    o.uv = float2((id << 1) & 2, id & 2);
    o.pos = float4(o.uv * float2(2, -2) + float2(-1, 1), 0, 1);
    return o;
}

struct ContactPassFastOut {
    float4 Albedo   : SV_Target0;
    float4 Normal   : SV_Target1;
    float4 Material : SV_Target2;
    float2 Velocity : SV_Target3;
};
float2 OctWrapContactPassFast(float2 v) { return (1.0 - abs(v.yx)) * float2(v.x >= 0 ? 1 : -1, v.y >= 0 ? 1 : -1); }
float2 OctEncodeContactPassFast(float3 n) {
    n /= (abs(n.x) + abs(n.y) + abs(n.z));
    n.xy = n.z >= 0 ? n.xy : OctWrapContactPassFast(n.xy);
    return n.xy * 0.5 + 0.5;
}
ContactPassFastOut MainContactPassFast(float4 pos : SV_Position, float3 nrm : NORMAL, float2 uv : TEXCOORD0, float4 curClip : TEXCOORD1, float4 prevClip : TEXCOORD2) {
    ContactPassFastOut o;
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(1.0, 2.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 0.98, albedo.a);
    o.Normal = float4(OctEncodeContactPassFast(n), saturate(gRoughnessScale * 0.9), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.0, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
    return o;
}

static const float2 kPoisson1808[48] = {
    float2(-0.62262, -0.48770), float2(-0.85049, 0.17662), float2(-0.38610, 0.57118),
    float2(0.48213, 0.09310), float2(-0.04700, 0.99834), float2(-0.76455, 0.28434),
    float2(0.82841, -0.45408), float2(0.68266, 0.55806), float2(-0.01029, -0.00998),
    float2(-0.02219, 0.21335), float2(0.28961, -0.52449), float2(0.37201, 0.82418),
    float2(0.07347, -0.21698), float2(-0.06849, 0.25058), float2(0.92994, 0.14125),
    float2(0.80475, -0.23571), float2(-0.35459, -0.15575), float2(-0.80733, 0.35536),
    float2(-0.52034, 0.80725), float2(-0.05527, -0.04060), float2(0.46216, 0.75675),
    float2(0.80003, 0.20304), float2(-0.45749, -0.54164), float2(-0.11096, -0.97942),
    float2(-0.19034, 0.97979), float2(-0.46305, 0.29414), float2(0.79782, 0.58807),
    float2(-0.83180, -0.16461), float2(0.37276, -0.18306), float2(-0.40524, -0.27760),
    float2(-0.40462, -0.23654), float2(0.25646, -0.91496), float2(-0.29357, -0.16424),
    float2(-0.66681, -0.38166), float2(-0.59398, -0.61519), float2(-0.42765, 0.83474),
    float2(0.24504, -0.17500), float2(0.15307, 0.40337), float2(-0.52800, 0.55614),
    float2(0.37143, -0.64244), float2(-0.21264, -0.06010), float2(0.00096, 0.72521),
    float2(-0.73624, 0.23329), float2(-0.22372, 0.25884), float2(0.19950, -0.08558),
    float2(0.15211, -0.14086), float2(0.43085, -0.21718), float2(0.71776, -0.50881)
};

struct VsOutCursorPassMt { float4 pos : SV_Position; float2 uv : TEXCOORD0; };
VsOutCursorPassMt FullscreenCursorPassMt(uint id : SV_VertexID) {
    VsOutCursorPassMt o;
    o.uv = float2((id << 1) & 2, id & 2);
    o.pos = float4(o.uv * float2(2, -2) + float2(-1, 1), 0, 1);
    return o;
}

struct VsOutSpanPass { float4 pos : SV_Position; float2 uv : TEXCOORD0; };
VsOutSpanPass FullscreenSpanPass(uint id : SV_VertexID) {
    VsOutSpanPass o;
    o.uv = float2((id << 1) & 2, id & 2);
    o.pos = float4(o.uv * float2(2, -2) + float2(-1, 1), 0, 1);
    return o;
}

static const float2 kPoisson607C[128] = {
    float2(-0.48432, -0.82728), float2(-0.21413, -0.40740), float2(0.21266, 0.82549),
    float2(-0.74040, -0.00920), float2(0.54290, 0.50426), float2(0.14366, -0.48648),
    float2(0.24090, 0.28168), float2(-0.99316, -0.03574), float2(-0.40858, -0.57318),
    float2(-0.64997, 0.35234), float2(0.12096, 0.22714), float2(0.84757, 0.39667),
    float2(-0.95192, -0.18016), float2(-0.13446, -0.75175), float2(0.20214, 0.39378),
    float2(0.47668, 0.84927), float2(0.21754, -0.50826), float2(-0.82199, 0.34386),
    float2(-0.37688, 0.89986), float2(0.61902, -0.59954), float2(-0.21180, -0.51099),
    float2(0.22065, 0.91339), float2(-0.33041, 0.49703), float2(0.68171, 0.53271),
    float2(0.16460, 0.55583), float2(-0.70693, -0.36510), float2(0.62341, -0.54359),
    float2(-0.66328, -0.69223), float2(0.46499, -0.77851), float2(0.50770, -0.00177),
    float2(0.44943, 0.59566), float2(-0.69684, 0.16715), float2(-0.53076, -0.22116),
    float2(-0.59716, 0.57504), float2(0.55011, 0.15810), float2(0.72474, -0.08482),
    float2(-0.11752, -0.67740), float2(-0.09707, -0.69550), float2(-0.58748, -0.02692),
    float2(-0.05311, -0.09304), float2(-0.25278, 0.46311), float2(-0.01279, -0.45065),
    float2(-0.28886, 0.36265), float2(-0.40356, -0.39519), float2(-0.07917, 0.60094),
    float2(-0.39263, -0.15824), float2(-0.60356, 0.70900), float2(-0.91259, -0.01254),
    float2(0.42186, 0.64914), float2(0.21258, 0.52748), float2(-0.70348, -0.46487),
    float2(-0.57161, -0.79023), float2(-0.31825, -0.53660), float2(0.46583, -0.47555),
    float2(-0.51089, 0.18159), float2(-0.79724, 0.57473), float2(-0.02198, -0.23240),
    float2(-0.19698, 0.41377), float2(0.08522, 0.56819), float2(0.50358, -0.82701),
    float2(-0.12969, 0.72287), float2(0.54837, -0.60264), float2(0.76403, 0.49571),
    float2(-0.52785, 0.14354), float2(0.43627, -0.84130), float2(0.15013, -0.45643),
    float2(-0.64845, -0.01473), float2(0.93887, 0.10120), float2(-0.56273, -0.40867),
    float2(-0.18745, 0.35608), float2(-0.87915, 0.32825), float2(-0.06879, 0.56487),
    float2(0.05253, -0.35797), float2(0.28608, -0.32499), float2(-0.44659, 0.15942),
    float2(0.31325, -0.69515), float2(0.17231, 0.80098), float2(-0.94943, 0.05170),
    float2(-0.58599, -0.34685), float2(0.56279, 0.70291), float2(-0.11299, 0.14817),
    float2(-0.75741, -0.34417), float2(-0.14706, 0.38222), float2(0.41633, -0.76644),
    float2(-0.73058, 0.63514), float2(-0.04265, 0.27014), float2(0.08308, -0.40499),
    float2(-0.46116, 0.56790), float2(-0.61697, 0.71753), float2(0.73718, -0.21011),
    float2(0.43326, 0.66076), float2(0.22943, 0.70678), float2(0.76630, -0.50022),
    float2(-0.14729, 0.40422), float2(0.46306, -0.34718), float2(-0.15267, -0.46880),
    float2(-0.74300, 0.01119), float2(-0.83734, -0.22975), float2(0.34530, 0.66792),
    float2(0.22837, 0.11068), float2(0.83571, -0.47672), float2(0.76478, 0.10051),
    float2(0.49857, 0.40885), float2(0.45845, -0.37397), float2(-0.64260, 0.67121),
    float2(-0.08849, 0.34179), float2(0.39522, 0.00190), float2(-0.63219, -0.48960),
    float2(-0.34548, 0.74004), float2(-0.11195, -0.76714), float2(-0.14435, 0.10885),
    float2(-0.15824, 0.51847), float2(-0.07496, 0.18221), float2(0.49142, 0.34695),
    float2(0.19964, 0.82386), float2(0.37910, -0.80440), float2(0.11096, 0.45681),
    float2(0.78564, -0.04428), float2(0.76005, 0.16838), float2(0.88105, -0.11635),
    float2(-0.04555, -0.72770), float2(-0.52131, 0.36279), float2(-0.38470, -0.39867),
    float2(0.71486, -0.64220), float2(-0.29016, 0.69435), float2(-0.52899, 0.53331),
    float2(-0.45076, 0.36551), float2(0.28334, -0.92972)
};

struct RegionPassSparseOut {
    float4 Albedo   : SV_Target0;
    float4 Normal   : SV_Target1;
    float4 Material : SV_Target2;
    float2 Velocity : SV_Target3;
};
float2 OctWrapRegionPassSparse(float2 v) { return (1.0 - abs(v.yx)) * float2(v.x >= 0 ? 1 : -1, v.y >= 0 ? 1 : -1); }
float2 OctEncodeRegionPassSparse(float3 n) {
    n /= (abs(n.x) + abs(n.y) + abs(n.z));
    n.xy = n.z >= 0 ? n.xy : OctWrapRegionPassSparse(n.xy);
    return n.xy * 0.5 + 0.5;
}
RegionPassSparseOut MainRegionPassSparse(float4 pos : SV_Position, float3 nrm : NORMAL, float2 uv : TEXCOORD0, float4 curClip : TEXCOORD1, float4 prevClip : TEXCOORD2) {
    RegionPassSparseOut o;
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(4.0, 2.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 1.05, albedo.a);
    o.Normal = float4(OctEncodeRegionPassSparse(n), saturate(gRoughnessScale * 1.1), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.25, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
    return o;
}

struct BucketPassLocalOut {
    float4 Albedo   : SV_Target0;
    float4 Normal   : SV_Target1;
    float4 Material : SV_Target2;
    float2 Velocity : SV_Target3;
};
float2 OctWrapBucketPassLocal(float2 v) { return (1.0 - abs(v.yx)) * float2(v.x >= 0 ? 1 : -1, v.y >= 0 ? 1 : -1); }
float2 OctEncodeBucketPassLocal(float3 n) {
    n /= (abs(n.x) + abs(n.y) + abs(n.z));
    n.xy = n.z >= 0 ? n.xy : OctWrapBucketPassLocal(n.xy);
    return n.xy * 0.5 + 0.5;
}
BucketPassLocalOut MainBucketPassLocal(float4 pos : SV_Position, float3 nrm : NORMAL, float2 uv : TEXCOORD0, float4 curClip : TEXCOORD1, float4 prevClip : TEXCOORD2) {
    BucketPassLocalOut o;
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(4.0, 4.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 1.05, albedo.a);
    o.Normal = float4(OctEncodeBucketPassLocal(n), saturate(gRoughnessScale * 1.0), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.0, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
    return o;
}

