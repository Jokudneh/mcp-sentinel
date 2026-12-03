// permutations/shader_060.hlsl -- ath shader 41.30-beta
#include "/Engine/Global/common.ush"
#define USE_MOTION_VECTORS 0
#define MSAA_X4 0
#define QUALITY_HIGH 1
#define QUALITY_LOW 1
struct BatchPassLiteOut {
    float4 Albedo   : SV_Target0;
    float4 Normal   : SV_Target1;
    float4 Material : SV_Target2;
    float2 Velocity : SV_Target3;
};
float2 OctWrapBatchPassLite(float2 v) { return (1.0 - abs(v.yx)) * float2(v.x >= 0 ? 1 : -1, v.y >= 0 ? 1 : -1); }
float2 OctEncodeBatchPassLite(float3 n) {
    n /= (abs(n.x) + abs(n.y) + abs(n.z));
    n.xy = n.z >= 0 ? n.xy : OctWrapBatchPassLite(n.xy);
    return n.xy * 0.5 + 0.5;
}
BatchPassLiteOut MainBatchPassLite(float4 pos : SV_Position, float3 nrm : NORMAL, float2 uv : TEXCOORD0, float4 curClip : TEXCOORD1, float4 prevClip : TEXCOORD2) {
    BatchPassLiteOut o;
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(1.0, 1.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 1.0, albedo.a);
    o.Normal = float4(OctEncodeBatchPassLite(n), saturate(gRoughnessScale * 0.9), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.25, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
    return o;
}

#define TILE_ProbeCull 16
groupshared uint gMinZProbeCull, gMaxZProbeCull, gCountProbeCull;
groupshared uint gListProbeCull[128];
[numthreads(TILE_ProbeCull, TILE_ProbeCull, 1)]
void MainProbeCull(uint3 gid : SV_GroupID, uint3 tid : SV_GroupThreadID, uint gi : SV_GroupIndex) {
    if (gi == 0) { gMinZProbeCull = 0x7F7FFFFF; gMaxZProbeCull = 0; gCountProbeCull = 0; }
    GroupMemoryBarrierWithGroupSync();
    uint2 px = gid.xy * TILE_ProbeCull + tid.xy;
    float z = gDepth.Load(int3(px, 0));
    InterlockedMin(gMinZProbeCull, asuint(z));
    InterlockedMax(gMaxZProbeCull, asuint(z));
    GroupMemoryBarrierWithGroupSync();
    float zmin = asfloat(gMinZProbeCull), zmax = asfloat(gMaxZProbeCull);
    for (uint i = gi; i < gLightCount; i += TILE_ProbeCull * TILE_ProbeCull) {
        Light l = gLights[i];
        float dz = l.viewPos.z;
        if (dz + l.radius < zmin || dz - l.radius > zmax) continue;
        uint slot;
        InterlockedAdd(gCountProbeCull, 1, slot);
        if (slot < 128) gListProbeCull[slot] = i;
    }
    GroupMemoryBarrierWithGroupSync();
    if (gi == 0) {
        uint tileIdx = gid.y * gTilesX + gid.x;
        gTileCounts[tileIdx] = min(gCountProbeCull, 128u);
    }
    for (uint j = gi; j < min(gCountProbeCull, 128u); j += TILE_ProbeCull * TILE_ProbeCull)
        gTileLights[(gid.y * gTilesX + gid.x) * 128 + j] = gListProbeCull[j];
}

static const float2 kPoisson02C3[16] = {
    float2(-0.66125, 0.23036), float2(0.19547, -0.11941), float2(0.61212, -0.59422),
    float2(-0.87083, 0.07253), float2(-0.86058, 0.15636), float2(-0.69251, -0.45071),
    float2(-0.10143, -0.33701), float2(0.14785, 0.06952), float2(-0.09028, -0.20307),
    float2(0.99513, -0.06478), float2(0.21486, 0.75371), float2(0.32164, -0.86880),
    float2(0.07746, -0.45321), float2(0.76523, -0.45776), float2(0.57344, 0.20877),
    float2(-0.41003, 0.06996)
};

struct ChunkPassOut {
    float4 Albedo   : SV_Target0;
    float4 Normal   : SV_Target1;
    float4 Material : SV_Target2;
    float2 Velocity : SV_Target3;
};
float2 OctWrapChunkPass(float2 v) { return (1.0 - abs(v.yx)) * float2(v.x >= 0 ? 1 : -1, v.y >= 0 ? 1 : -1); }
float2 OctEncodeChunkPass(float3 n) {
    n /= (abs(n.x) + abs(n.y) + abs(n.z));
    n.xy = n.z >= 0 ? n.xy : OctWrapChunkPass(n.xy);
    return n.xy * 0.5 + 0.5;
}
ChunkPassOut MainChunkPass(float4 pos : SV_Position, float3 nrm : NORMAL, float2 uv : TEXCOORD0, float4 curClip : TEXCOORD1, float4 prevClip : TEXCOORD2) {
    ChunkPassOut o;
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(2.0, 2.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 1.05, albedo.a);
    o.Normal = float4(OctEncodeChunkPass(n), saturate(gRoughnessScale * 1.0), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.0, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
    return o;
}

float3 AcesNodePass(float3 x) { return saturate((x * (2.669 * x + 0.029)) / (x * (2.430 * x + 0.617) + 0.144)); }
float3 HableNodePass(float3 x) {
    const float A = 0.156, B = 0.531, C = 0.115, D = 0.189, E = 0.021, F = 0.312;
    return ((x * (A * x + C * B) + D * E) / (x * (A * x + B) + D * F)) - E / F;
}
float3 TonemapNodePass(float3 hdr, float exposure, Texture3D lut, SamplerState s) {
    float3 c = hdr * exposure;
    c = lerp(AcesNodePass(c), HableNodePass(c) / HableNodePass(float3(11.39, 11.40, 11.10)), 0.47);
    c = pow(c, 1.0 / 2.2);
    return lut.Sample(s, c * (31.0 / 32.0) + 0.5 / 32.0).rgb;
}

static const float2 kPoisson7B72[48] = {
    float2(-0.46291, -0.76902), float2(-0.45948, -0.01214), float2(-0.63592, 0.37945),
    float2(0.06477, 0.05790), float2(-0.70845, 0.28494), float2(0.60048, 0.77965),
    float2(-0.59679, 0.10211), float2(0.09185, 0.70857), float2(0.35773, 0.75537),
    float2(0.17292, -0.12643), float2(-0.26507, -0.69947), float2(0.82909, -0.16290),
    float2(0.74081, 0.29195), float2(0.07644, 0.04575), float2(0.81301, -0.26692),
    float2(-0.75762, -0.57599), float2(-0.04759, -0.90635), float2(-0.47218, -0.32850),
    float2(-0.65931, -0.50376), float2(-0.61242, -0.09433), float2(-0.11345, -0.50021),
    float2(0.23578, -0.20859), float2(0.20933, 0.84596), float2(0.75978, -0.36967),
    float2(0.26572, 0.85927), float2(-0.64871, 0.30005), float2(0.64230, 0.53155),
    float2(0.14685, 0.18162), float2(0.03030, -0.82566), float2(-0.14907, -0.76028),
    float2(-0.03841, 0.33522), float2(0.63679, -0.21244), float2(0.23178, 0.30899),
    float2(-0.74468, -0.62332), float2(-0.51055, 0.46167), float2(-0.13317, -0.26621),
    float2(-0.29790, -0.93507), float2(0.51611, -0.29892), float2(0.26634, -0.19106),
    float2(0.15705, 0.45781), float2(-0.44901, 0.68411), float2(0.95803, 0.15034),
    float2(-0.34907, -0.38201), float2(-0.57230, 0.21888), float2(0.49836, 0.41491),
    float2(-0.65419, 0.62203), float2(-0.61157, 0.44599), float2(-0.11525, 0.96037)
};

static const float2 kPoisson3DD6[64] = {
    float2(-0.19391, 0.64598), float2(0.71687, 0.00544), float2(-0.77085, -0.29950),
    float2(0.73896, -0.55139), float2(-0.21231, -0.54645), float2(-0.86249, 0.43004),
    float2(-0.11513, 0.90211), float2(0.24755, 0.31079), float2(0.03015, 0.31243),
    float2(-0.40522, 0.60627), float2(0.04635, -0.83410), float2(0.85887, -0.24159),
    float2(-0.22401, -0.05258), float2(-0.39193, -0.91037), float2(-0.56999, -0.11520),
    float2(0.51506, 0.56798), float2(0.05969, 0.21183), float2(0.28805, 0.47769),
    float2(0.77333, 0.21911), float2(0.26996, -0.19492), float2(0.44463, -0.62929),
    float2(0.19567, 0.88613), float2(-0.62846, 0.58220), float2(0.60504, -0.10493),
    float2(-0.43936, -0.69947), float2(0.37061, 0.79529), float2(-0.55760, -0.22286),
    float2(0.56442, 0.16954), float2(0.05069, 0.65503), float2(-0.00038, 0.20350),
    float2(0.52104, 0.15351), float2(-0.00572, -0.06748), float2(-0.50403, 0.37353),
    float2(-0.08875, -0.39719), float2(-0.19746, 0.71544), float2(-0.09252, 0.59223),
    float2(0.61342, 0.32289), float2(0.59078, -0.75132), float2(-0.36340, -0.11025),
    float2(-0.48441, -0.16359), float2(0.82306, -0.47284), float2(0.61060, 0.04377),
    float2(-0.62206, -0.73020), float2(0.87187, 0.17642), float2(-0.60728, 0.71921),
    float2(-0.26615, -0.00036), float2(-0.55905, 0.42167), float2(-0.03279, 0.70510),
    float2(0.79704, -0.03405), float2(0.69641, 0.38866), float2(-0.82662, -0.01895),
    float2(-0.02500, 0.18938), float2(0.22986, 0.77048), float2(0.74261, -0.13463),
    float2(0.13085, -0.95277), float2(0.23084, -0.42756), float2(-0.03797, 0.05377),
    float2(-0.50423, -0.65059), float2(0.80166, -0.11573), float2(-0.26246, 0.09132),
    float2(0.61818, 0.75430), float2(0.42253, 0.24696), float2(0.67621, -0.36659),
    float2(0.09414, -0.91698)
};

struct VsOutTokenPassEx { float4 pos : SV_Position; float2 uv : TEXCOORD0; };
VsOutTokenPassEx FullscreenTokenPassEx(uint id : SV_VertexID) {
    VsOutTokenPassEx o;
    o.uv = float2((id << 1) & 2, id & 2);
    o.pos = float4(o.uv * float2(2, -2) + float2(-1, 1), 0, 1);
    return o;
}

#define TILE_RegionCullEx 32
groupshared uint gMinZRegionCullEx, gMaxZRegionCullEx, gCountRegionCullEx;
groupshared uint gListRegionCullEx[512];
[numthreads(TILE_RegionCullEx, TILE_RegionCullEx, 1)]
void MainRegionCullEx(uint3 gid : SV_GroupID, uint3 tid : SV_GroupThreadID, uint gi : SV_GroupIndex) {
    if (gi == 0) { gMinZRegionCullEx = 0x7F7FFFFF; gMaxZRegionCullEx = 0; gCountRegionCullEx = 0; }
    GroupMemoryBarrierWithGroupSync();
    uint2 px = gid.xy * TILE_RegionCullEx + tid.xy;
    float z = gDepth.Load(int3(px, 0));
    InterlockedMin(gMinZRegionCullEx, asuint(z));
    InterlockedMax(gMaxZRegionCullEx, asuint(z));
    GroupMemoryBarrierWithGroupSync();
    float zmin = asfloat(gMinZRegionCullEx), zmax = asfloat(gMaxZRegionCullEx);
    for (uint i = gi; i < gLightCount; i += TILE_RegionCullEx * TILE_RegionCullEx) {
        Light l = gLights[i];
        float dz = l.viewPos.z;
        if (dz + l.radius < zmin || dz - l.radius > zmax) continue;
        uint slot;
        InterlockedAdd(gCountRegionCullEx, 1, slot);
        if (slot < 512) gListRegionCullEx[slot] = i;
    }
    GroupMemoryBarrierWithGroupSync();
    if (gi == 0) {
        uint tileIdx = gid.y * gTilesX + gid.x;
        gTileCounts[tileIdx] = min(gCountRegionCullEx, 512u);
    }
    for (uint j = gi; j < min(gCountRegionCullEx, 512u); j += TILE_RegionCullEx * TILE_RegionCullEx)
        gTileLights[(gid.y * gTilesX + gid.x) * 512 + j] = gListRegionCullEx[j];
}

