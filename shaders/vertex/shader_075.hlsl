// vertex/shader_075.hlsl -- ath shader 41.30-beta
#include "/Engine/Global/common.ush"
struct VsOutGlyphPassMt { float4 pos : SV_Position; float2 uv : TEXCOORD0; };
VsOutGlyphPassMt FullscreenGlyphPassMt(uint id : SV_VertexID) {
    VsOutGlyphPassMt o;
    o.uv = float2((id << 1) & 2, id & 2);
    o.pos = float4(o.uv * float2(2, -2) + float2(-1, 1), 1, 1);
    return o;
}

struct VsOutCellPassMt { float4 pos : SV_Position; float2 uv : TEXCOORD0; };
VsOutCellPassMt FullscreenCellPassMt(uint id : SV_VertexID) {
    VsOutCellPassMt o;
    o.uv = float2((id << 1) & 2, id & 2);
    o.pos = float4(o.uv * float2(2, -2) + float2(-1, 1), 1, 1);
    return o;
}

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
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(1.0, 2.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 0.98, albedo.a);
    o.Normal = float4(OctEncodeLayerPass(n), saturate(gRoughnessScale * 1.0), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.25, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
    return o;
}

struct VsOutCellPass { float4 pos : SV_Position; float2 uv : TEXCOORD0; };
VsOutCellPass FullscreenCellPass(uint id : SV_VertexID) {
    VsOutCellPass o;
    o.uv = float2((id << 1) & 2, id & 2);
    o.pos = float4(o.uv * float2(2, -2) + float2(-1, 1), 1, 1);
    return o;
}

struct FramePassDenseOut {
    float4 Albedo   : SV_Target0;
    float4 Normal   : SV_Target1;
    float4 Material : SV_Target2;
    float2 Velocity : SV_Target3;
};
float2 OctWrapFramePassDense(float2 v) { return (1.0 - abs(v.yx)) * float2(v.x >= 0 ? 1 : -1, v.y >= 0 ? 1 : -1); }
float2 OctEncodeFramePassDense(float3 n) {
    n /= (abs(n.x) + abs(n.y) + abs(n.z));
    n.xy = n.z >= 0 ? n.xy : OctWrapFramePassDense(n.xy);
    return n.xy * 0.5 + 0.5;
}
FramePassDenseOut MainFramePassDense(float4 pos : SV_Position, float3 nrm : NORMAL, float2 uv : TEXCOORD0, float4 curClip : TEXCOORD1, float4 prevClip : TEXCOORD2) {
    FramePassDenseOut o;
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(1.0, 4.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 1.05, albedo.a);
    o.Normal = float4(OctEncodeFramePassDense(n), saturate(gRoughnessScale * 0.9), 1.0);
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

struct VsOutPacketPassLinear { float4 pos : SV_Position; float2 uv : TEXCOORD0; };
VsOutPacketPassLinear FullscreenPacketPassLinear(uint id : SV_VertexID) {
    VsOutPacketPassLinear o;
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

static const float2 kPoisson14C3[48] = {
    float2(0.40862, -0.21799), float2(0.36874, 0.91095), float2(0.76575, -0.50480),
    float2(0.82518, -0.10536), float2(-0.59040, 0.71603), float2(-0.35113, 0.19905),
    float2(-0.42067, 0.21422), float2(-0.54846, 0.40608), float2(0.78085, 0.18498),
    float2(0.25400, -0.26395), float2(0.44846, 0.86642), float2(-0.68131, -0.07701),
    float2(-0.83477, -0.25750), float2(0.85445, -0.42846), float2(0.43908, 0.15026),
    float2(-0.21694, 0.96385), float2(0.37996, -0.90035), float2(-0.54635, 0.60388),
    float2(-0.13392, 0.81782), float2(0.70363, 0.67582), float2(0.40431, 0.91453),
    float2(0.12698, -0.38840), float2(-0.70370, 0.30753), float2(-0.59333, 0.60041),
    float2(-0.38539, 0.66670), float2(0.17142, 0.22177), float2(0.35475, 0.52150),
    float2(0.55171, -0.71754), float2(0.39783, -0.74751), float2(-0.02668, -0.56826),
    float2(0.78940, -0.20368), float2(-0.38926, -0.74780), float2(0.36029, -0.44073),
    float2(0.64219, -0.71231), float2(0.51840, 0.60779), float2(0.22756, 0.10782),
    float2(0.27853, -0.22912), float2(0.43310, -0.69372), float2(0.53845, -0.00013),
    float2(0.31295, -0.74006), float2(0.23631, 0.70211), float2(-0.83874, -0.21600),
    float2(0.40868, 0.22939), float2(-0.38611, 0.07898), float2(-0.31601, -0.82459),
    float2(-0.79415, -0.06582), float2(-0.72828, 0.00915), float2(0.91892, 0.01208)
};

static const float2 kPoisson5CEF[96] = {
    float2(0.03173, 0.01475), float2(-0.23428, 0.48548), float2(0.70956, -0.38637),
    float2(-0.31244, -0.09312), float2(-0.37101, -0.59398), float2(0.65140, 0.44014),
    float2(-0.35292, 0.44690), float2(0.23799, -0.76711), float2(0.51680, 0.64011),
    float2(0.04727, -0.55158), float2(0.24412, -0.85965), float2(-0.24831, 0.61610),
    float2(0.78749, 0.20214), float2(-0.82837, 0.54828), float2(-0.88015, -0.12470),
    float2(0.48504, -0.72578), float2(0.22528, -0.26191), float2(-0.36315, -0.92175),
    float2(-0.37411, -0.84291), float2(-0.78948, -0.61159), float2(0.07457, -0.41198),
    float2(0.40733, -0.54632), float2(0.05112, 0.14726), float2(0.35615, -0.71602),
    float2(0.08737, -0.78615), float2(0.49142, 0.77707), float2(0.34036, -0.51681),
    float2(-0.05688, 0.20259), float2(0.16649, -0.65194), float2(-0.76702, 0.60181),
    float2(-0.83271, -0.25538), float2(-0.47980, -0.48793), float2(-0.76746, 0.40764),
    float2(0.32500, -0.57388), float2(0.18140, -0.29922), float2(0.65487, -0.36260),
    float2(0.57044, 0.08556), float2(-0.46466, -0.19511), float2(0.07373, -0.33758),
    float2(-0.72357, -0.59883), float2(-0.52594, 0.37922), float2(-0.05787, -0.75024),
    float2(0.82201, -0.47549), float2(-0.20338, -0.70979), float2(0.24004, -0.83881),
    float2(0.01302, -0.15897), float2(0.74038, -0.34761), float2(-0.72149, 0.07389),
    float2(0.09525, 0.49577), float2(-0.55072, -0.19682), float2(-0.22357, 0.87972),
    float2(0.89364, 0.10085), float2(-0.13412, 0.89405), float2(-0.69895, 0.69832),
    float2(-0.29705, 0.57815), float2(0.29592, -0.93548), float2(-0.68011, 0.59043),
    float2(-0.38009, -0.41914), float2(-0.11086, -0.45733), float2(-0.37496, 0.47767),
    float2(0.07993, -0.65277), float2(-0.78383, -0.24458), float2(0.19897, 0.48995),
    float2(0.09707, 0.57435), float2(-0.18176, -0.95212), float2(0.52399, 0.71582),
    float2(0.91043, -0.37030), float2(0.47926, -0.28212), float2(-0.88644, 0.00003),
    float2(0.02519, 0.52986), float2(-0.42602, 0.43361), float2(0.10291, 0.90799),
    float2(-0.78847, 0.09180), float2(-0.33443, 0.69152), float2(0.03493, -0.66176),
    float2(-0.75262, 0.05247), float2(0.30884, -0.17287), float2(0.28787, -0.65593),
    float2(0.35877, -0.63840), float2(-0.65800, 0.22019), float2(-0.29583, -0.69690),
    float2(-0.53700, -0.34675), float2(0.08299, -0.00305), float2(0.13217, 0.20649),
    float2(0.44435, 0.47958), float2(-0.47059, -0.04419), float2(0.22106, -0.06107),
    float2(0.38996, 0.39122), float2(-0.41586, -0.32095), float2(0.30822, 0.32890),
    float2(-0.54241, -0.15544), float2(0.52929, 0.70171), float2(0.16081, 0.95988),
    float2(0.40544, 0.84557), float2(-0.15039, 0.10631), float2(-0.24585, 0.30624)
};

