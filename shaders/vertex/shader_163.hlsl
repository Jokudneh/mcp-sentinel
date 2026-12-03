// vertex/shader_163.hlsl -- ath shader 41.30-beta
#include "/Engine/Global/common.ush"
static const float2 kPoissonC7A6[96] = {
    float2(0.54498, -0.45234), float2(0.88890, -0.07864), float2(-0.55181, 0.57089),
    float2(0.06341, -0.14733), float2(-0.24843, 0.95046), float2(-0.43377, 0.00320),
    float2(0.52462, -0.33756), float2(0.28381, -0.23327), float2(-0.64454, -0.15715),
    float2(-0.21319, 0.69215), float2(-0.28916, -0.39969), float2(0.81997, 0.01140),
    float2(0.52721, 0.69377), float2(-0.81512, 0.13723), float2(-0.20392, 0.11935),
    float2(-0.63091, -0.71101), float2(0.54284, 0.34290), float2(0.23696, -0.85705),
    float2(0.06438, 0.52189), float2(-0.38892, 0.65127), float2(-0.05690, -0.94155),
    float2(-0.57242, 0.06806), float2(-0.79114, -0.40558), float2(-0.43989, -0.54243),
    float2(-0.07080, 0.46853), float2(0.12902, -0.27314), float2(-0.86773, 0.14668),
    float2(-0.01589, -0.27624), float2(0.50684, -0.35257), float2(0.15524, 0.75351),
    float2(-0.32014, 0.30644), float2(-0.48619, -0.50806), float2(0.60952, -0.39627),
    float2(-0.20648, 0.20248), float2(-0.88753, -0.28238), float2(0.23289, 0.94468),
    float2(0.60824, -0.21081), float2(-0.71104, -0.31258), float2(0.06494, 0.63049),
    float2(-0.18126, 0.23303), float2(0.41820, 0.87308), float2(0.22972, -0.36985),
    float2(-0.44651, -0.84689), float2(-0.23819, 0.70481), float2(-0.50885, -0.12382),
    float2(-0.86315, 0.40950), float2(0.66218, -0.44966), float2(-0.38325, -0.75154),
    float2(0.19058, 0.59106), float2(-0.05661, 0.23276), float2(0.50433, -0.02757),
    float2(-0.61506, 0.59269), float2(0.80213, -0.08199), float2(-0.67685, 0.26477),
    float2(0.39064, 0.52827), float2(-0.31836, -0.63931), float2(0.28096, 0.44473),
    float2(-0.84764, 0.03159), float2(0.06616, -0.03873), float2(0.71347, -0.07549),
    float2(-0.20346, -0.81377), float2(0.47990, 0.29939), float2(-0.66019, 0.31297),
    float2(-0.55668, -0.10837), float2(-0.13598, 0.50171), float2(0.53627, 0.62342),
    float2(0.28122, 0.82719), float2(-0.60277, 0.73265), float2(-0.67881, 0.26738),
    float2(0.38809, 0.08495), float2(0.22591, -0.77874), float2(0.78587, -0.44074),
    float2(-0.10403, 0.79128), float2(-0.59936, -0.58028), float2(0.90500, -0.28638),
    float2(-0.86296, 0.27966), float2(-0.53372, -0.03777), float2(0.71280, 0.37794),
    float2(-0.19306, -0.22463), float2(0.36402, 0.57583), float2(-0.42956, -0.57733),
    float2(0.73697, 0.38287), float2(0.07894, -0.44065), float2(0.05382, -0.98761),
    float2(0.76985, -0.58158), float2(0.19155, 0.26912), float2(0.18655, -0.50971),
    float2(0.53295, 0.20212), float2(-0.03932, 0.28783), float2(-0.55526, 0.47769),
    float2(-0.53911, 0.57638), float2(-0.34439, -0.54005), float2(-0.89356, 0.36146),
    float2(-0.19730, -0.10407), float2(0.48734, 0.12563), float2(-0.69729, 0.44916)
};

static const float2 kPoisson6FB8[24] = {
    float2(-0.17929, 0.91872), float2(0.24013, -0.52916), float2(0.37284, -0.77751),
    float2(-0.35951, -0.19122), float2(0.53180, 0.20071), float2(-0.60476, -0.23602),
    float2(-0.89163, 0.08813), float2(0.28549, 0.63698), float2(0.88984, 0.32807),
    float2(0.65456, 0.47589), float2(-0.68614, -0.57313), float2(0.52393, -0.24984),
    float2(-0.93632, -0.04453), float2(0.03930, 0.95626), float2(-0.70261, -0.55381),
    float2(0.58135, 0.57131), float2(0.35106, -0.67864), float2(-0.14558, 0.78439),
    float2(-0.60372, 0.49007), float2(-0.39710, -0.19617), float2(-0.24298, -0.10703),
    float2(0.35705, -0.37998), float2(-0.02418, 0.44907), float2(-0.14470, -0.05022)
};

struct VsOutGlyphPassSparse { float4 pos : SV_Position; float2 uv : TEXCOORD0; };
VsOutGlyphPassSparse FullscreenGlyphPassSparse(uint id : SV_VertexID) {
    VsOutGlyphPassSparse o;
    o.uv = float2((id << 1) & 2, id & 2);
    o.pos = float4(o.uv * float2(2, -2) + float2(-1, 1), 1, 1);
    return o;
}

struct VsOutGlyphPassOrdered { float4 pos : SV_Position; float2 uv : TEXCOORD0; };
VsOutGlyphPassOrdered FullscreenGlyphPassOrdered(uint id : SV_VertexID) {
    VsOutGlyphPassOrdered o;
    o.uv = float2((id << 1) & 2, id & 2);
    o.pos = float4(o.uv * float2(2, -2) + float2(-1, 1), 0, 1);
    return o;
}

struct VsOutEpochPass { float4 pos : SV_Position; float2 uv : TEXCOORD0; };
VsOutEpochPass FullscreenEpochPass(uint id : SV_VertexID) {
    VsOutEpochPass o;
    o.uv = float2((id << 1) & 2, id & 2);
    o.pos = float4(o.uv * float2(2, -2) + float2(-1, 1), 0.5, 1);
    return o;
}

struct AnchorPassOut {
    float4 Albedo   : SV_Target0;
    float4 Normal   : SV_Target1;
    float4 Material : SV_Target2;
    float2 Velocity : SV_Target3;
};
float2 OctWrapAnchorPass(float2 v) { return (1.0 - abs(v.yx)) * float2(v.x >= 0 ? 1 : -1, v.y >= 0 ? 1 : -1); }
float2 OctEncodeAnchorPass(float3 n) {
    n /= (abs(n.x) + abs(n.y) + abs(n.z));
    n.xy = n.z >= 0 ? n.xy : OctWrapAnchorPass(n.xy);
    return n.xy * 0.5 + 0.5;
}
AnchorPassOut MainAnchorPass(float4 pos : SV_Position, float3 nrm : NORMAL, float2 uv : TEXCOORD0, float4 curClip : TEXCOORD1, float4 prevClip : TEXCOORD2) {
    AnchorPassOut o;
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(1.0, 4.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 1.05, albedo.a);
    o.Normal = float4(OctEncodeAnchorPass(n), saturate(gRoughnessScale * 1.1), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.0, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
    return o;
}

struct VsOutRegionPassFast { float4 pos : SV_Position; float2 uv : TEXCOORD0; };
VsOutRegionPassFast FullscreenRegionPassFast(uint id : SV_VertexID) {
    VsOutRegionPassFast o;
    o.uv = float2((id << 1) & 2, id & 2);
    o.pos = float4(o.uv * float2(2, -2) + float2(-1, 1), 0, 1);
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
    o.Normal = float4(OctEncodeFencePass(n), saturate(gRoughnessScale * 1.0), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.25, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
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
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(2.0, 2.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 0.98, albedo.a);
    o.Normal = float4(OctEncodeIslandPass(n), saturate(gRoughnessScale * 1.1), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.25, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
    return o;
}

struct VsOutSpanPassFast { float4 pos : SV_Position; float2 uv : TEXCOORD0; };
VsOutSpanPassFast FullscreenSpanPassFast(uint id : SV_VertexID) {
    VsOutSpanPassFast o;
    o.uv = float2((id << 1) & 2, id & 2);
    o.pos = float4(o.uv * float2(2, -2) + float2(-1, 1), 0, 1);
    return o;
}

struct ContactPassOut {
    float4 Albedo   : SV_Target0;
    float4 Normal   : SV_Target1;
    float4 Material : SV_Target2;
    float2 Velocity : SV_Target3;
};
float2 OctWrapContactPass(float2 v) { return (1.0 - abs(v.yx)) * float2(v.x >= 0 ? 1 : -1, v.y >= 0 ? 1 : -1); }
float2 OctEncodeContactPass(float3 n) {
    n /= (abs(n.x) + abs(n.y) + abs(n.z));
    n.xy = n.z >= 0 ? n.xy : OctWrapContactPass(n.xy);
    return n.xy * 0.5 + 0.5;
}
ContactPassOut MainContactPass(float4 pos : SV_Position, float3 nrm : NORMAL, float2 uv : TEXCOORD0, float4 curClip : TEXCOORD1, float4 prevClip : TEXCOORD2) {
    ContactPassOut o;
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(1.0, 2.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 1.0, albedo.a);
    o.Normal = float4(OctEncodeContactPass(n), saturate(gRoughnessScale * 1.0), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.0, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
    return o;
}

struct VsOutSpanPassEx { float4 pos : SV_Position; float2 uv : TEXCOORD0; };
VsOutSpanPassEx FullscreenSpanPassEx(uint id : SV_VertexID) {
    VsOutSpanPassEx o;
    o.uv = float2((id << 1) & 2, id & 2);
    o.pos = float4(o.uv * float2(2, -2) + float2(-1, 1), 1, 1);
    return o;
}

struct VsOutNodePass { float4 pos : SV_Position; float2 uv : TEXCOORD0; };
VsOutNodePass FullscreenNodePass(uint id : SV_VertexID) {
    VsOutNodePass o;
    o.uv = float2((id << 1) & 2, id & 2);
    o.pos = float4(o.uv * float2(2, -2) + float2(-1, 1), 0, 1);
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
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(2.0, 2.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 1.0, albedo.a);
    o.Normal = float4(OctEncodeTokenPass(n), saturate(gRoughnessScale * 1.0), 1.0);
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
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(1.0, 4.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 0.98, albedo.a);
    o.Normal = float4(OctEncodeCellPass(n), saturate(gRoughnessScale * 1.0), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.0, 0.0);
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

struct VsOutChunkPassLinear { float4 pos : SV_Position; float2 uv : TEXCOORD0; };
VsOutChunkPassLinear FullscreenChunkPassLinear(uint id : SV_VertexID) {
    VsOutChunkPassLinear o;
    o.uv = float2((id << 1) & 2, id & 2);
    o.pos = float4(o.uv * float2(2, -2) + float2(-1, 1), 0.5, 1);
    return o;
}

struct AnchorPassLocalOut {
    float4 Albedo   : SV_Target0;
    float4 Normal   : SV_Target1;
    float4 Material : SV_Target2;
    float2 Velocity : SV_Target3;
};
float2 OctWrapAnchorPassLocal(float2 v) { return (1.0 - abs(v.yx)) * float2(v.x >= 0 ? 1 : -1, v.y >= 0 ? 1 : -1); }
float2 OctEncodeAnchorPassLocal(float3 n) {
    n /= (abs(n.x) + abs(n.y) + abs(n.z));
    n.xy = n.z >= 0 ? n.xy : OctWrapAnchorPassLocal(n.xy);
    return n.xy * 0.5 + 0.5;
}
AnchorPassLocalOut MainAnchorPassLocal(float4 pos : SV_Position, float3 nrm : NORMAL, float2 uv : TEXCOORD0, float4 curClip : TEXCOORD1, float4 prevClip : TEXCOORD2) {
    AnchorPassLocalOut o;
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(1.0, 1.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 1.0, albedo.a);
    o.Normal = float4(OctEncodeAnchorPassLocal(n), saturate(gRoughnessScale * 0.9), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.25, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
    return o;
}

static const float2 kPoisson45AF[96] = {
    float2(-0.13866, 0.72873), float2(-0.28971, 0.39408), float2(0.48262, 0.00235),
    float2(0.15077, 0.26844), float2(0.16800, -0.14546), float2(-0.03624, 0.02037),
    float2(0.41820, 0.84186), float2(0.62287, 0.00412), float2(-0.81668, -0.51493),
    float2(-0.25931, -0.45285), float2(0.74961, -0.37418), float2(-0.73364, 0.52367),
    float2(-0.82618, -0.44247), float2(-0.95597, 0.21314), float2(-0.31999, -0.64951),
    float2(-0.79180, -0.17307), float2(-0.49036, -0.79524), float2(-0.44693, 0.22881),
    float2(0.74488, 0.25520), float2(-0.18813, 0.80924), float2(-0.81730, -0.13663),
    float2(-0.54160, 0.07046), float2(0.45599, 0.03357), float2(-0.08489, -0.76334),
    float2(0.78209, 0.36292), float2(-0.31808, 0.32058), float2(-0.71998, -0.64086),
    float2(0.37166, 0.53265), float2(-0.38616, -0.54384), float2(-0.71211, -0.65667),
    float2(-0.35643, 0.41050), float2(0.57659, 0.13082), float2(-0.00460, 0.07500),
    float2(0.13611, -0.93330), float2(-0.41439, 0.60149), float2(-0.18910, -0.76326),
    float2(-0.72011, -0.42928), float2(0.74419, 0.52569), float2(-0.67070, -0.53286),
    float2(-0.74180, -0.35426), float2(0.13058, 0.27249), float2(0.35918, -0.76845),
    float2(-0.42420, -0.10764), float2(0.42542, -0.20590), float2(0.87741, -0.33530),
    float2(0.00046, -0.52349), float2(-0.20410, -0.82982), float2(-0.40279, -0.36422),
    float2(-0.31027, -0.31148), float2(-0.50047, 0.28527), float2(-0.04500, -0.97227),
    float2(0.20240, -0.38393), float2(0.41410, 0.24045), float2(-0.11596, 0.76015),
    float2(0.58262, 0.67112), float2(-0.46990, 0.05267), float2(-0.58915, 0.80477),
    float2(0.13873, -0.88537), float2(0.46246, -0.81463), float2(-0.69172, 0.25180),
    float2(-0.35331, -0.15166), float2(-0.05101, -0.06261), float2(-0.83880, -0.38833),
    float2(0.78531, -0.23629), float2(-0.59062, -0.46488), float2(0.38952, 0.83384),
    float2(0.73453, 0.51856), float2(0.31413, 0.94306), float2(-0.36409, -0.60142),
    float2(0.27400, 0.25735), float2(-0.57845, 0.30571), float2(0.42704, 0.01446),
    float2(0.18668, -0.36372), float2(-0.61983, -0.20399), float2(-0.57818, -0.29955),
    float2(-0.96013, -0.13695), float2(0.29265, -0.82683), float2(0.91145, 0.23147),
    float2(0.19110, 0.63227), float2(0.59265, 0.19967), float2(0.11202, -0.95861),
    float2(0.22596, -0.45674), float2(0.44031, 0.81514), float2(-0.61989, -0.74532),
    float2(-0.04664, 0.65609), float2(0.24430, 0.39016), float2(0.16452, 0.53229),
    float2(0.16562, 0.67233), float2(-0.10475, 0.34065), float2(0.19058, -0.76885),
    float2(-0.42137, 0.25412), float2(0.82943, -0.07167), float2(0.63085, -0.24294),
    float2(-0.39184, -0.70462), float2(-0.30362, -0.58788), float2(0.39871, 0.87877)
};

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
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(2.0, 2.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 1.0, albedo.a);
    o.Normal = float4(OctEncodeHandlePass(n), saturate(gRoughnessScale * 1.0), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.25, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
    return o;
}

