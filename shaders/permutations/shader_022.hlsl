// permutations/shader_022.hlsl -- ath shader 41.30-beta
#include "/Engine/Global/common.ush"
#define USE_PARALLAX 1
#define USE_BLOOM 0
#define USE_MOTION_VECTORS 1
#define USE_TILED_LIGHTS 0
#define USE_SSAO 1
float3 KarisChunkPass(float3 c) { return c / (1.0 + dot(c, float3(0.2126, 0.7152, 0.0722))); }
float3 DownChunkPass(Texture2D src, SamplerState s, float2 uv, float2 texel) {
    float3 a = src.Sample(s, uv + texel * float2(-2, -2)).rgb, b = src.Sample(s, uv + texel * float2(0, -2)).rgb, c = src.Sample(s, uv + texel * float2(2, -2)).rgb;
    float3 d = src.Sample(s, uv + texel * float2(-1, -1)).rgb, e = src.Sample(s, uv + texel * float2(1, -1)).rgb;
    float3 f = src.Sample(s, uv + texel * float2(-2, 0)).rgb, g = src.Sample(s, uv).rgb, h = src.Sample(s, uv + texel * float2(2, 0)).rgb;
    float3 i = src.Sample(s, uv + texel * float2(-1, 1)).rgb, j = src.Sample(s, uv + texel * float2(1, 1)).rgb;
    float3 k = src.Sample(s, uv + texel * float2(-2, 2)).rgb, l = src.Sample(s, uv + texel * float2(0, 2)).rgb, m = src.Sample(s, uv + texel * float2(2, 2)).rgb;
    float3 g0 = KarisChunkPass((a + b + f + g) * 0.25), g1 = KarisChunkPass((b + c + g + h) * 0.25), g2 = KarisChunkPass((f + g + k + l) * 0.25), g3 = KarisChunkPass((g + h + l + m) * 0.25), g4 = KarisChunkPass((d + e + i + j) * 0.25);
    return g0 * 0.125 + g1 * 0.125 + g2 * 0.125 + g3 * 0.125 + g4 * 0.5;
}
float3 UpChunkPass(Texture2D src, SamplerState s, float2 uv, float2 texel, float radius) {
    float4 o = texel.xyxy * float4(1, 1, -1, 0) * radius;
    float3 sum = src.Sample(s, uv - o.xy).rgb + 2 * src.Sample(s, uv - o.wy).rgb + src.Sample(s, uv + o.zy).rgb;
    sum += 2 * src.Sample(s, uv - o.xw).rgb + 4 * src.Sample(s, uv).rgb + 2 * src.Sample(s, uv + o.xw).rgb;
    sum += src.Sample(s, uv - o.zy).rgb + 2 * src.Sample(s, uv + o.wy).rgb + src.Sample(s, uv + o.xy).rgb;
    return sum * 0.0625;
}

float3 KarisLayerPassPacked(float3 c) { return c / (1.0 + dot(c, float3(0.2126, 0.7152, 0.0722))); }
float3 DownLayerPassPacked(Texture2D src, SamplerState s, float2 uv, float2 texel) {
    float3 a = src.Sample(s, uv + texel * float2(-2, -2)).rgb, b = src.Sample(s, uv + texel * float2(0, -2)).rgb, c = src.Sample(s, uv + texel * float2(2, -2)).rgb;
    float3 d = src.Sample(s, uv + texel * float2(-1, -1)).rgb, e = src.Sample(s, uv + texel * float2(1, -1)).rgb;
    float3 f = src.Sample(s, uv + texel * float2(-2, 0)).rgb, g = src.Sample(s, uv).rgb, h = src.Sample(s, uv + texel * float2(2, 0)).rgb;
    float3 i = src.Sample(s, uv + texel * float2(-1, 1)).rgb, j = src.Sample(s, uv + texel * float2(1, 1)).rgb;
    float3 k = src.Sample(s, uv + texel * float2(-2, 2)).rgb, l = src.Sample(s, uv + texel * float2(0, 2)).rgb, m = src.Sample(s, uv + texel * float2(2, 2)).rgb;
    float3 g0 = KarisLayerPassPacked((a + b + f + g) * 0.25), g1 = KarisLayerPassPacked((b + c + g + h) * 0.25), g2 = KarisLayerPassPacked((f + g + k + l) * 0.25), g3 = KarisLayerPassPacked((g + h + l + m) * 0.25), g4 = KarisLayerPassPacked((d + e + i + j) * 0.25);
    return g0 * 0.125 + g1 * 0.125 + g2 * 0.125 + g3 * 0.125 + g4 * 0.5;
}
float3 UpLayerPassPacked(Texture2D src, SamplerState s, float2 uv, float2 texel, float radius) {
    float4 o = texel.xyxy * float4(1, 1, -1, 0) * radius;
    float3 sum = src.Sample(s, uv - o.xy).rgb + 2 * src.Sample(s, uv - o.wy).rgb + src.Sample(s, uv + o.zy).rgb;
    sum += 2 * src.Sample(s, uv - o.xw).rgb + 4 * src.Sample(s, uv).rgb + 2 * src.Sample(s, uv + o.xw).rgb;
    sum += src.Sample(s, uv - o.zy).rgb + 2 * src.Sample(s, uv + o.wy).rgb + src.Sample(s, uv + o.xy).rgb;
    return sum * (1.0 / 16.0);
}

struct VsOutAnchorPass { float4 pos : SV_Position; float2 uv : TEXCOORD0; };
VsOutAnchorPass FullscreenAnchorPass(uint id : SV_VertexID) {
    VsOutAnchorPass o;
    o.uv = float2((id << 1) & 2, id & 2);
    o.pos = float4(o.uv * float2(2, -2) + float2(-1, 1), 0, 1);
    return o;
}

float3 AcesChannelPass(float3 x) { return saturate((x * (2.479 * x + 0.038)) / (x * (2.446 * x + 0.531) + 0.147)); }
float3 HableChannelPass(float3 x) {
    const float A = 0.147, B = 0.503, C = 0.096, D = 0.189, E = 0.014, F = 0.291;
    return ((x * (A * x + C * B) + D * E) / (x * (A * x + B) + D * F)) - E / F;
}
float3 TonemapChannelPass(float3 hdr, float exposure, Texture3D lut, SamplerState s) {
    float3 c = hdr * exposure;
    c = lerp(AcesChannelPass(c), HableChannelPass(c) / HableChannelPass(float3(11.34, 10.04, 11.61)), 0.02);
    c = pow(c, 1.0 / 2.2);
    return lut.Sample(s, c * (31.0 / 32.0) + 0.5 / 32.0).rgb;
}

#define TILE_TicketCullEx 32
groupshared uint gMinZTicketCullEx, gMaxZTicketCullEx, gCountTicketCullEx;
groupshared uint gListTicketCullEx[512];
[numthreads(TILE_TicketCullEx, TILE_TicketCullEx, 1)]
void MainTicketCullEx(uint3 gid : SV_GroupID, uint3 tid : SV_GroupThreadID, uint gi : SV_GroupIndex) {
    if (gi == 0) { gMinZTicketCullEx = 0x7F7FFFFF; gMaxZTicketCullEx = 0; gCountTicketCullEx = 0; }
    GroupMemoryBarrierWithGroupSync();
    uint2 px = gid.xy * TILE_TicketCullEx + tid.xy;
    float z = gDepth.Load(int3(px, 0));
    InterlockedMin(gMinZTicketCullEx, asuint(z));
    InterlockedMax(gMaxZTicketCullEx, asuint(z));
    GroupMemoryBarrierWithGroupSync();
    float zmin = asfloat(gMinZTicketCullEx), zmax = asfloat(gMaxZTicketCullEx);
    for (uint i = gi; i < gLightCount; i += TILE_TicketCullEx * TILE_TicketCullEx) {
        Light l = gLights[i];
        float dz = l.viewPos.z;
        if (dz + l.radius < zmin || dz - l.radius > zmax) continue;
        uint slot;
        InterlockedAdd(gCountTicketCullEx, 1, slot);
        if (slot < 512) gListTicketCullEx[slot] = i;
    }
    GroupMemoryBarrierWithGroupSync();
    if (gi == 0) {
        uint tileIdx = gid.y * gTilesX + gid.x;
        gTileCounts[tileIdx] = min(gCountTicketCullEx, 512u);
    }
    for (uint j = gi; j < min(gCountTicketCullEx, 512u); j += TILE_TicketCullEx * TILE_TicketCullEx)
        gTileLights[(gid.y * gTilesX + gid.x) * 512 + j] = gListTicketCullEx[j];
}

static const float2 kPoissonF83B[16] = {
    float2(0.01710, -0.54359), float2(0.82847, -0.16879), float2(0.91111, -0.21152),
    float2(-0.56711, -0.60223), float2(-0.51899, 0.60780), float2(-0.26675, -0.91201),
    float2(0.14855, -0.41103), float2(-0.35022, 0.11287), float2(-0.89837, 0.30686),
    float2(-0.18465, 0.49337), float2(0.88033, -0.15816), float2(-0.80088, -0.58450),
    float2(-0.40443, -0.66076), float2(0.49890, 0.35166), float2(0.56733, -0.34169),
    float2(-0.83579, -0.40045)
};

struct VsOutBucketPass { float4 pos : SV_Position; float2 uv : TEXCOORD0; };
VsOutBucketPass FullscreenBucketPass(uint id : SV_VertexID) {
    VsOutBucketPass o;
    o.uv = float2((id << 1) & 2, id & 2);
    o.pos = float4(o.uv * float2(2, -2) + float2(-1, 1), 0.5, 1);
    return o;
}

struct RegionPassLinearOut {
    float4 Albedo   : SV_Target0;
    float4 Normal   : SV_Target1;
    float4 Material : SV_Target2;
    float2 Velocity : SV_Target3;
};
float2 OctWrapRegionPassLinear(float2 v) { return (1.0 - abs(v.yx)) * float2(v.x >= 0 ? 1 : -1, v.y >= 0 ? 1 : -1); }
float2 OctEncodeRegionPassLinear(float3 n) {
    n /= (abs(n.x) + abs(n.y) + abs(n.z));
    n.xy = n.z >= 0 ? n.xy : OctWrapRegionPassLinear(n.xy);
    return n.xy * 0.5 + 0.5;
}
RegionPassLinearOut MainRegionPassLinear(float4 pos : SV_Position, float3 nrm : NORMAL, float2 uv : TEXCOORD0, float4 curClip : TEXCOORD1, float4 prevClip : TEXCOORD2) {
    RegionPassLinearOut o;
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(1.0, 2.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 1.0, albedo.a);
    o.Normal = float4(OctEncodeRegionPassLinear(n), saturate(gRoughnessScale * 1.0), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.0, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
    return o;
}

float3 AcesCursorPass(float3 x) { return saturate((x * (2.697 * x + 0.022)) / (x * (2.401 * x + 0.586) + 0.159)); }
float3 HableCursorPass(float3 x) {
    const float A = 0.127, B = 0.524, C = 0.119, D = 0.218, E = 0.024, F = 0.309;
    return ((x * (A * x + C * B) + D * E) / (x * (A * x + B) + D * F)) - E / F;
}
float3 TonemapCursorPass(float3 hdr, float exposure, Texture3D lut, SamplerState s) {
    float3 c = hdr * exposure;
    c = lerp(AcesCursorPass(c), HableCursorPass(c) / HableCursorPass(float3(10.52, 11.49, 11.41)), 0.11);
    c = pow(c, 1.0 / 2.2);
    return lut.Sample(s, c * (31.0 / 32.0) + 0.5 / 32.0).rgb;
}

#define TILE_ProbeCull 16
groupshared uint gMinZProbeCull, gMaxZProbeCull, gCountProbeCull;
groupshared uint gListProbeCull[256];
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
        if (slot < 256) gListProbeCull[slot] = i;
    }
    GroupMemoryBarrierWithGroupSync();
    if (gi == 0) {
        uint tileIdx = gid.y * gTilesX + gid.x;
        gTileCounts[tileIdx] = min(gCountProbeCull, 256u);
    }
    for (uint j = gi; j < min(gCountProbeCull, 256u); j += TILE_ProbeCull * TILE_ProbeCull)
        gTileLights[(gid.y * gTilesX + gid.x) * 256 + j] = gListProbeCull[j];
}

#define TILE_EpochCullMt 32
groupshared uint gMinZEpochCullMt, gMaxZEpochCullMt, gCountEpochCullMt;
groupshared uint gListEpochCullMt[128];
[numthreads(TILE_EpochCullMt, TILE_EpochCullMt, 1)]
void MainEpochCullMt(uint3 gid : SV_GroupID, uint3 tid : SV_GroupThreadID, uint gi : SV_GroupIndex) {
    if (gi == 0) { gMinZEpochCullMt = 0x7F7FFFFF; gMaxZEpochCullMt = 0; gCountEpochCullMt = 0; }
    GroupMemoryBarrierWithGroupSync();
    uint2 px = gid.xy * TILE_EpochCullMt + tid.xy;
    float z = gDepth.Load(int3(px, 0));
    InterlockedMin(gMinZEpochCullMt, asuint(z));
    InterlockedMax(gMaxZEpochCullMt, asuint(z));
    GroupMemoryBarrierWithGroupSync();
    float zmin = asfloat(gMinZEpochCullMt), zmax = asfloat(gMaxZEpochCullMt);
    for (uint i = gi; i < gLightCount; i += TILE_EpochCullMt * TILE_EpochCullMt) {
        Light l = gLights[i];
        float dz = l.viewPos.z;
        if (dz + l.radius < zmin || dz - l.radius > zmax) continue;
        uint slot;
        InterlockedAdd(gCountEpochCullMt, 1, slot);
        if (slot < 128) gListEpochCullMt[slot] = i;
    }
    GroupMemoryBarrierWithGroupSync();
    if (gi == 0) {
        uint tileIdx = gid.y * gTilesX + gid.x;
        gTileCounts[tileIdx] = min(gCountEpochCullMt, 128u);
    }
    for (uint j = gi; j < min(gCountEpochCullMt, 128u); j += TILE_EpochCullMt * TILE_EpochCullMt)
        gTileLights[(gid.y * gTilesX + gid.x) * 128 + j] = gListEpochCullMt[j];
}

static const float2 kPoissonE9CD[24] = {
    float2(-0.79248, -0.35176), float2(0.78756, 0.12562), float2(-0.56185, -0.69670),
    float2(0.73290, -0.68011), float2(-0.08140, -0.71969), float2(0.87941, -0.27516),
    float2(-0.66560, 0.00284), float2(-0.10529, -0.26640), float2(-0.46620, -0.66222),
    float2(-0.36199, -0.41582), float2(0.50815, 0.58116), float2(0.69930, -0.02717),
    float2(0.31560, -0.00540), float2(0.25775, -0.52140), float2(0.41268, 0.89329),
    float2(0.50356, 0.64491), float2(-0.69054, -0.65789), float2(-0.28817, 0.28461),
    float2(0.56654, 0.13917), float2(0.03442, -0.64444), float2(0.05969, 0.31989),
    float2(-0.34170, -0.62462), float2(-0.09491, -0.04925), float2(-0.47956, 0.73735)
};

static const float3 kSsaoKernelCellPass[32] = {
    float3(0.01857, -0.07918, 0.05818),
    float3(0.08516, 0.03393, 0.04210),
    float3(0.06284, 0.04994, 0.06537),
    float3(-0.08123, 0.04814, 0.05224),
    float3(0.08530, 0.03460, 0.06736),
    float3(0.10174, 0.06436, 0.01959),
    float3(0.09072, 0.09425, 0.01472),
    float3(-0.09362, -0.02331, 0.10564),
    float3(0.02866, -0.11958, 0.09640),
    float3(-0.00397, 0.02667, 0.16905),
    float3(0.15671, 0.00687, 0.10342),
    float3(0.04601, -0.04635, 0.19574),
    float3(0.09116, 0.09041, 0.18667),
    float3(0.22377, -0.03699, 0.10163),
    float3(-0.20765, -0.13384, 0.11444),
    float3(0.13847, 0.21874, 0.14709),
    float3(-0.02642, 0.22070, 0.23711),
    float3(0.23359, -0.01428, 0.26562),
    float3(0.24257, -0.22737, 0.19367),
    float3(0.35297, -0.19209, 0.11242),
    float3(0.00354, 0.44530, 0.07487),
    float3(0.32926, -0.34196, 0.11137),
    float3(-0.09420, -0.08108, 0.51048),
    float3(0.05371, -0.49524, 0.26648),
    float3(0.35831, 0.34399, 0.34760),
    float3(-0.36497, 0.48117, 0.23851),
    float3(-0.56273, 0.25152, 0.31922),
    float3(0.50522, 0.48092, 0.24929),
    float3(0.01258, 0.70642, 0.35133),
    float3(-0.78445, 0.24677, 0.16714),
    float3(0.25633, -0.74388, 0.41816),
    float3(0.58457, 0.67576, 0.30651)
};
float SsaoCellPass(float2 uv, float3 viewPos, float3 viewNrm, float2 noiseScale) {
    float3 rv = gNoise.Sample(gPointWrap, uv * noiseScale).xyz * 2.0 - 1.0;
    float3 t = normalize(rv - viewNrm * dot(rv, viewNrm));
    float3x3 tbn = float3x3(t, cross(viewNrm, t), viewNrm);
    float occ = 0.0;
    [unroll]
    for (int i = 0; i < 32; ++i) {
        float3 sp = viewPos + mul(kSsaoKernelCellPass[i], tbn) * 1.0;
        float4 pp = mul(gProj, float4(sp, 1.0));
        float2 suv = pp.xy / pp.w * float2(0.5, -0.5) + 0.5;
        float d = gLinearDepth.SampleLevel(gPointClamp, suv, 0);
        occ += (d <= sp.z - 0.025 ? 1.0 : 0.0) * smoothstep(0.0, 1.0, 0.75 / abs(viewPos.z - d));
    }
    return 1.0 - occ / 32.0;
}

static const float2 kPoissonF97F[64] = {
    float2(0.43502, -0.73687), float2(-0.80861, -0.09910), float2(0.22357, 0.31367),
    float2(0.51289, 0.04007), float2(0.69588, -0.52740), float2(0.11318, -0.11043),
    float2(-0.71755, 0.04042), float2(0.23404, 0.70691), float2(0.65918, 0.22316),
    float2(-0.29208, 0.59140), float2(0.23315, -0.64078), float2(-0.10335, 0.10220),
    float2(-0.39851, 0.58437), float2(-0.41205, 0.62462), float2(-0.71839, 0.33965),
    float2(-0.98701, 0.02521), float2(0.69739, 0.53202), float2(-0.51711, -0.53673),
    float2(0.13746, 0.83819), float2(0.12875, 0.14889), float2(0.29377, 0.48466),
    float2(-0.00476, -0.06743), float2(0.36625, 0.14615), float2(0.08034, -0.30322),
    float2(-0.29317, 0.92554), float2(0.47013, -0.62074), float2(-0.72954, 0.60353),
    float2(-0.52899, -0.03693), float2(-0.10236, -0.02621), float2(-0.66796, -0.53519),
    float2(0.30348, 0.87859), float2(0.47615, -0.57095), float2(-0.85686, 0.38920),
    float2(-0.87553, 0.32230), float2(0.52935, -0.09622), float2(0.28048, 0.31743),
    float2(-0.30011, -0.04511), float2(-0.12458, 0.91400), float2(0.35569, -0.69119),
    float2(0.66718, -0.05442), float2(0.55384, 0.66821), float2(0.43228, 0.35100),
    float2(-0.53336, 0.77407), float2(0.37813, -0.33721), float2(0.03370, 0.67352),
    float2(0.30428, -0.25746), float2(0.50044, 0.77774), float2(-0.68780, 0.72108),
    float2(-0.55307, -0.11937), float2(0.34957, 0.59284), float2(-0.63463, 0.55734),
    float2(-0.24977, 0.24831), float2(-0.08419, 0.92621), float2(-0.06938, -0.92956),
    float2(0.73881, 0.58886), float2(0.60130, 0.62343), float2(-0.68381, 0.11467),
    float2(-0.73337, -0.65416), float2(-0.13605, -0.82526), float2(-0.90942, -0.23147),
    float2(0.21856, -0.09532), float2(0.60225, 0.17367), float2(-0.73979, 0.11974),
    float2(0.13070, -0.43931)
};

float3 KarisChannelPassEx(float3 c) { return c / (1.0 + dot(c, float3(0.2126, 0.7152, 0.0722))); }
float3 DownChannelPassEx(Texture2D src, SamplerState s, float2 uv, float2 texel) {
    float3 a = src.Sample(s, uv + texel * float2(-2, -2)).rgb, b = src.Sample(s, uv + texel * float2(0, -2)).rgb, c = src.Sample(s, uv + texel * float2(2, -2)).rgb;
    float3 d = src.Sample(s, uv + texel * float2(-1, -1)).rgb, e = src.Sample(s, uv + texel * float2(1, -1)).rgb;
    float3 f = src.Sample(s, uv + texel * float2(-2, 0)).rgb, g = src.Sample(s, uv).rgb, h = src.Sample(s, uv + texel * float2(2, 0)).rgb;
    float3 i = src.Sample(s, uv + texel * float2(-1, 1)).rgb, j = src.Sample(s, uv + texel * float2(1, 1)).rgb;
    float3 k = src.Sample(s, uv + texel * float2(-2, 2)).rgb, l = src.Sample(s, uv + texel * float2(0, 2)).rgb, m = src.Sample(s, uv + texel * float2(2, 2)).rgb;
    float3 g0 = KarisChannelPassEx((a + b + f + g) * 0.25), g1 = KarisChannelPassEx((b + c + g + h) * 0.25), g2 = KarisChannelPassEx((f + g + k + l) * 0.25), g3 = KarisChannelPassEx((g + h + l + m) * 0.25), g4 = KarisChannelPassEx((d + e + i + j) * 0.25);
    return g0 * 0.125 + g1 * 0.125 + g2 * 0.125 + g3 * 0.125 + g4 * 0.5;
}
float3 UpChannelPassEx(Texture2D src, SamplerState s, float2 uv, float2 texel, float radius) {
    float4 o = texel.xyxy * float4(1, 1, -1, 0) * radius;
    float3 sum = src.Sample(s, uv - o.xy).rgb + 2 * src.Sample(s, uv - o.wy).rgb + src.Sample(s, uv + o.zy).rgb;
    sum += 2 * src.Sample(s, uv - o.xw).rgb + 4 * src.Sample(s, uv).rgb + 2 * src.Sample(s, uv + o.xw).rgb;
    sum += src.Sample(s, uv - o.zy).rgb + 2 * src.Sample(s, uv + o.wy).rgb + src.Sample(s, uv + o.xy).rgb;
    return sum * (1.0 / 16.0);
}

static const float2 kPoissonFCF6[48] = {
    float2(0.38931, -0.87507), float2(0.33213, -0.12480), float2(-0.24663, 0.87841),
    float2(-0.07170, -0.84688), float2(-0.07814, -0.93369), float2(-0.07094, 0.07164),
    float2(-0.08720, -0.94469), float2(-0.22216, -0.15775), float2(0.66166, -0.22130),
    float2(-0.40331, 0.85841), float2(0.67690, 0.64666), float2(0.60572, -0.13193),
    float2(0.76909, -0.48597), float2(0.77958, -0.10772), float2(-0.10455, -0.75265),
    float2(-0.96015, 0.23892), float2(0.67702, -0.22281), float2(-0.07386, -0.36197),
    float2(-0.13251, 0.45119), float2(-0.35924, 0.46408), float2(0.59977, -0.04571),
    float2(-0.14070, -0.85163), float2(0.80599, -0.45950), float2(0.19725, -0.23771),
    float2(-0.39263, 0.34742), float2(-0.35223, 0.79449), float2(0.30369, -0.42927),
    float2(-0.56153, 0.27285), float2(0.29905, -0.87577), float2(-0.63400, 0.68373),
    float2(-0.15829, -0.33902), float2(-0.42301, -0.58606), float2(-0.37956, -0.09876),
    float2(0.12617, 0.43592), float2(-0.58971, -0.76644), float2(0.84214, 0.24788),
    float2(0.31563, -0.51760), float2(0.13061, -0.28454), float2(-0.27318, -0.15812),
    float2(0.46701, 0.20518), float2(0.01858, -0.73139), float2(0.34071, 0.55043),
    float2(-0.14940, 0.29601), float2(-0.29021, 0.75100), float2(0.76559, -0.49650),
    float2(0.03605, -0.29055), float2(-0.54845, -0.38159), float2(-0.24274, -0.10721)
};

struct PixelPassOut {
    float4 Albedo   : SV_Target0;
    float4 Normal   : SV_Target1;
    float4 Material : SV_Target2;
    float2 Velocity : SV_Target3;
};
float2 OctWrapPixelPass(float2 v) { return (1.0 - abs(v.yx)) * float2(v.x >= 0 ? 1 : -1, v.y >= 0 ? 1 : -1); }
float2 OctEncodePixelPass(float3 n) {
    n /= (abs(n.x) + abs(n.y) + abs(n.z));
    n.xy = n.z >= 0 ? n.xy : OctWrapPixelPass(n.xy);
    return n.xy * 0.5 + 0.5;
}
PixelPassOut MainPixelPass(float4 pos : SV_Position, float3 nrm : NORMAL, float2 uv : TEXCOORD0, float4 curClip : TEXCOORD1, float4 prevClip : TEXCOORD2) {
    PixelPassOut o;
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(1.0, 1.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 1.0, albedo.a);
    o.Normal = float4(OctEncodePixelPass(n), saturate(gRoughnessScale * 1.0), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.25, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
    return o;
}

static const float2 kPoisson6817[128] = {
    float2(-0.62779, 0.05326), float2(-0.15401, 0.02414), float2(-0.20565, -0.39328),
    float2(-0.07105, -0.12377), float2(0.74603, -0.38269), float2(-0.13931, 0.67190),
    float2(0.35383, 0.68787), float2(-0.40448, 0.89227), float2(-0.90920, -0.36606),
    float2(0.13333, 0.11795), float2(-0.14319, -0.68448), float2(0.55273, 0.31968),
    float2(-0.90996, 0.17732), float2(-0.03363, -0.91584), float2(-0.66629, 0.73079),
    float2(-0.23832, 0.79955), float2(-0.12634, -0.16544), float2(0.58466, 0.68770),
    float2(0.04756, 0.08144), float2(0.87285, 0.31853), float2(0.38288, -0.57448),
    float2(0.67505, 0.00282), float2(-0.29265, 0.93226), float2(-0.15480, 0.43383),
    float2(-0.14852, 0.46959), float2(0.72853, 0.09123), float2(0.17911, 0.29376),
    float2(-0.07286, -0.00605), float2(0.91840, -0.04053), float2(0.54240, -0.50913),
    float2(-0.43606, -0.64989), float2(-0.68853, 0.68840), float2(0.49037, -0.22368),
    float2(-0.64916, -0.56240), float2(0.13756, 0.29507), float2(0.13891, 0.58642),
    float2(-0.05062, -0.99281), float2(-0.77742, 0.55110), float2(-0.18685, -0.71511),
    float2(0.89529, -0.17365), float2(-0.31594, -0.77766), float2(0.26208, -0.17248),
    float2(0.35986, 0.66584), float2(0.76044, -0.55825), float2(-0.50939, 0.14078),
    float2(0.00552, -0.25596), float2(0.23890, -0.40927), float2(-0.02476, -0.70977),
    float2(-0.35756, -0.62782), float2(-0.08088, -0.53141), float2(-0.15778, -0.81742),
    float2(-0.02797, -0.94981), float2(0.16249, -0.62063), float2(0.09169, -0.70360),
    float2(0.37174, -0.40391), float2(0.21353, -0.13236), float2(-0.14405, -0.40440),
    float2(0.66257, 0.53492), float2(-0.22379, -0.66373), float2(0.36070, 0.90000),
    float2(-0.37692, 0.55824), float2(-0.36609, 0.09760), float2(0.66419, -0.02956),
    float2(-0.01948, 0.21541), float2(0.64449, -0.23765), float2(0.30562, 0.75572),
    float2(0.12367, -0.79685), float2(0.01843, 0.90240), float2(0.45614, -0.26610),
    float2(0.37566, 0.55845), float2(-0.62904, -0.57255), float2(0.37949, -0.44021),
    float2(-0.72754, -0.17211), float2(0.37902, -0.78148), float2(0.65657, -0.37863),
    float2(0.49568, -0.32088), float2(0.55655, 0.42866), float2(-0.57963, 0.24789),
    float2(-0.19678, -0.79884), float2(0.03102, -0.90145), float2(-0.37540, -0.76045),
    float2(0.04624, -0.53435), float2(0.16910, 0.34836), float2(-0.44325, 0.63200),
    float2(0.11422, -0.19527), float2(-0.69414, 0.62177), float2(-0.15610, -0.64558),
    float2(0.42887, 0.30834), float2(0.77695, -0.13396), float2(-0.55602, 0.37256),
    float2(0.45525, 0.16950), float2(0.22819, -0.19019), float2(-0.54604, 0.52541),
    float2(-0.39429, -0.75965), float2(-0.23586, 0.12177), float2(0.00934, 0.02575),
    float2(0.49463, -0.29122), float2(-0.76853, 0.30360), float2(0.17065, 0.32684),
    float2(-0.69505, 0.08827), float2(-0.83057, 0.15435), float2(0.86283, -0.30573),
    float2(0.57859, 0.38284), float2(0.65732, 0.12222), float2(0.84211, -0.31134),
    float2(-0.68004, -0.22998), float2(-0.00789, 0.64349), float2(0.02909, -0.52166),
    float2(-0.75554, -0.06083), float2(-0.34355, 0.48861), float2(-0.62998, 0.18471),
    float2(0.31147, 0.86572), float2(0.28774, -0.61830), float2(0.22304, 0.24179),
    float2(0.09848, -0.30879), float2(0.12378, -0.96386), float2(0.01753, 0.22859),
    float2(0.04385, 0.57930), float2(0.34793, 0.43777), float2(0.26594, -0.62647),
    float2(-0.35072, -0.71016), float2(-0.34522, 0.27886), float2(-0.22825, 0.16676),
    float2(0.32429, -0.35169), float2(-0.34974, 0.63157), float2(0.80158, -0.13695),
    float2(-0.54356, 0.07796), float2(-0.53534, 0.55227)
};

float3 AcesLanePass(float3 x) { return saturate((x * (2.553 * x + 0.020)) / (x * (2.429 * x + 0.528) + 0.153)); }
float3 HableLanePass(float3 x) {
    const float A = 0.152, B = 0.479, C = 0.080, D = 0.219, E = 0.015, F = 0.284;
    return ((x * (A * x + C * B) + D * E) / (x * (A * x + B) + D * F)) - E / F;
}
float3 TonemapLanePass(float3 hdr, float exposure, Texture3D lut, SamplerState s) {
    float3 c = hdr * exposure;
    c = lerp(AcesLanePass(c), HableLanePass(c) / HableLanePass(float3(11.14, 11.58, 10.01)), 0.05);
    c = pow(c, 1.0 / 2.2);
    return lut.Sample(s, c * (31.0 / 32.0) + 0.5 / 32.0).rgb;
}

static const float2 kPoisson4004[16] = {
    float2(0.73945, 0.61276), float2(0.85281, -0.48954), float2(-0.67426, 0.31378),
    float2(-0.23835, 0.57690), float2(0.84742, -0.12933), float2(0.74343, 0.10813),
    float2(0.75829, -0.46451), float2(-0.30341, 0.92004), float2(-0.74255, 0.29397),
    float2(0.69014, -0.36380), float2(0.78045, 0.36549), float2(0.69368, 0.65844),
    float2(0.24650, -0.49080), float2(-0.93159, -0.31271), float2(0.54498, -0.79012),
    float2(-0.43910, 0.15917)
};

static const float3 kSsaoKernelHandlePassLinear[48] = {
    float3(-0.06409, -0.04989, 0.05834),
    float3(-0.06992, 0.04277, 0.05797),
    float3(-0.08755, -0.03748, 0.03529),
    float3(0.05387, -0.08404, 0.02739),
    float3(0.05147, -0.06646, 0.06498),
    float3(0.06584, -0.05992, 0.06421),
    float3(0.07432, 0.07149, 0.04874),
    float3(-0.06771, -0.02847, 0.09381),
    float3(-0.05326, -0.08611, 0.07331),
    float3(0.01923, 0.05652, 0.11732),
    float3(-0.11005, -0.01349, 0.08393),
    float3(0.06751, 0.03111, 0.12713),
    float3(0.01076, 0.10818, 0.11223),
    float3(0.10258, -0.00986, 0.13016),
    float3(0.04747, 0.15582, 0.06811),
    float3(-0.14280, -0.04790, 0.11233),
    float3(-0.07680, 0.05785, 0.17537),
    float3(-0.00387, 0.21140, 0.02482),
    float3(0.14760, 0.05333, 0.16340),
    float3(-0.04301, 0.09411, 0.21767),
    float3(0.14960, -0.16385, 0.12821),
    float3(-0.06859, -0.04737, 0.25919),
    float3(0.05056, 0.16914, 0.22890),
    float3(0.07008, -0.20542, 0.21661),
    float3(-0.14624, -0.19027, 0.21918),
    float3(-0.03925, -0.15799, 0.30320),
    float3(-0.07420, -0.15131, 0.32271),
    float3(0.22183, -0.21458, 0.22976),
    float3(-0.15437, 0.05954, 0.37103),
    float3(-0.29656, -0.30654, 0.04135),
    float3(0.19841, -0.17252, 0.36712),
    float3(-0.27898, 0.30757, 0.23144),
    float3(0.31987, 0.05117, 0.38087),
    float3(0.23700, 0.01355, 0.46870),
    float3(-0.12046, 0.03745, 0.53694),
    float3(-0.52390, -0.15085, 0.19354),
    float3(-0.40709, 0.00702, 0.44919),
    float3(-0.56109, 0.18925, 0.22868),
    float3(-0.14200, 0.63079, 0.15140),
    float3(0.25533, -0.02144, 0.64512),
    float3(0.56523, -0.36584, 0.26890),
    float3(0.20041, 0.19438, 0.70325),
    float3(0.08393, 0.50448, 0.60090),
    float3(-0.07073, 0.20260, 0.79377),
    float3(-0.49374, 0.65119, 0.25563),
    float3(0.25785, -0.57938, 0.62589),
    float3(0.27031, -0.73513, 0.49502),
    float3(0.06708, 0.94389, 0.17815)
};
float SsaoHandlePassLinear(float2 uv, float3 viewPos, float3 viewNrm, float2 noiseScale) {
    float3 rv = gNoise.Sample(gPointWrap, uv * noiseScale).xyz * 2.0 - 1.0;
    float3 t = normalize(rv - viewNrm * dot(rv, viewNrm));
    float3x3 tbn = float3x3(t, cross(viewNrm, t), viewNrm);
    float occ = 0.0;
    [unroll]
    for (int i = 0; i < 48; ++i) {
        float3 sp = viewPos + mul(kSsaoKernelHandlePassLinear[i], tbn) * 0.4;
        float4 pp = mul(gProj, float4(sp, 1.0));
        float2 suv = pp.xy / pp.w * float2(0.5, -0.5) + 0.5;
        float d = gLinearDepth.SampleLevel(gPointClamp, suv, 0);
        occ += (d <= sp.z - 0.04 ? 1.0 : 0.0) * smoothstep(0.0, 1.0, 0.75 / abs(viewPos.z - d));
    }
    return 1.0 - occ / 48.0;
}

static const float2 kPoissonEC98[128] = {
    float2(-0.45756, -0.22966), float2(-0.40906, 0.26576), float2(0.01654, -0.76271),
    float2(0.04164, 0.09799), float2(-0.90659, 0.08204), float2(0.15682, 0.38227),
    float2(-0.19439, -0.37965), float2(-0.81259, 0.28236), float2(0.85900, -0.21247),
    float2(-0.01459, -0.63497), float2(-0.48632, -0.23920), float2(-0.09968, -0.90123),
    float2(0.27233, 0.64166), float2(0.09788, 0.59121), float2(-0.60218, -0.45594),
    float2(0.60403, -0.05053), float2(0.78510, 0.18568), float2(0.92324, -0.27196),
    float2(-0.18693, 0.32786), float2(-0.84206, 0.09874), float2(-0.20548, 0.25653),
    float2(-0.27503, -0.25966), float2(0.87011, 0.43847), float2(0.08581, 0.68478),
    float2(-0.12225, -0.64751), float2(0.79884, 0.06347), float2(-0.18998, 0.37454),
    float2(0.40412, -0.54769), float2(-0.15384, -0.33805), float2(-0.24041, -0.23804),
    float2(-0.67535, 0.22000), float2(-0.25207, 0.12909), float2(-0.29119, -0.91619),
    float2(-0.17809, 0.16368), float2(-0.38769, -0.23862), float2(-0.91597, 0.36286),
    float2(0.35109, -0.00903), float2(-0.37406, 0.16773), float2(0.50346, -0.46863),
    float2(-0.91864, -0.04196), float2(-0.58433, 0.35430), float2(-0.05779, -0.55641),
    float2(0.91643, -0.10991), float2(-0.10318, 0.25770), float2(0.53587, -0.74193),
    float2(0.29182, 0.83716), float2(-0.37352, -0.08551), float2(-0.19936, -0.72843),
    float2(0.77317, 0.12967), float2(-0.43469, 0.61730), float2(0.88054, -0.35562),
    float2(-0.02856, 0.30895), float2(0.93594, 0.33341), float2(0.52113, 0.55674),
    float2(-0.46232, 0.30598), float2(-0.29083, -0.36968), float2(-0.45953, 0.26041),
    float2(-0.65040, -0.35257), float2(0.04690, 0.88491), float2(-0.42830, -0.48314),
    float2(-0.07545, 0.91346), float2(-0.81241, 0.20257), float2(-0.41370, -0.65181),
    float2(0.61043, -0.27605), float2(0.16357, -0.12497), float2(-0.00672, 0.33845),
    float2(0.48035, 0.08544), float2(-0.31786, -0.09872), float2(0.05645, 0.63741),
    float2(-0.70428, 0.63683), float2(-0.87747, 0.13954), float2(0.30656, 0.39822),
    float2(0.05519, -0.23444), float2(-0.46894, -0.22452), float2(0.04952, 0.84639),
    float2(0.01508, 0.02965), float2(0.07750, -0.53676), float2(-0.90737, -0.26976),
    float2(0.72658, -0.01285), float2(0.46765, -0.68900), float2(0.68527, -0.46495),
    float2(-0.44080, 0.39350), float2(-0.44975, -0.29856), float2(0.43430, 0.06361),
    float2(0.31927, 0.03531), float2(-0.22813, 0.21089), float2(-0.55842, -0.77790),
    float2(-0.13168, -0.04016), float2(-0.22384, 0.66912), float2(-0.44962, -0.23861),
    float2(0.38473, 0.38603), float2(-0.29027, 0.02893), float2(0.25431, 0.04175),
    float2(0.31406, -0.03957), float2(0.35345, 0.57451), float2(0.14795, -0.00933),
    float2(0.72771, 0.16466), float2(0.27606, -0.70297), float2(0.52373, -0.35923),
    float2(0.08109, -0.78740), float2(0.57214, 0.50870), float2(-0.34825, 0.32206),
    float2(-0.29497, -0.52520), float2(-0.61382, -0.13242), float2(0.01657, 0.75544),
    float2(0.51029, 0.83513), float2(-0.26815, -0.11079), float2(0.31905, -0.52344),
    float2(-0.76330, -0.36875), float2(0.15465, 0.80424), float2(0.13965, 0.76031),
    float2(-0.17841, 0.45089), float2(0.12961, 0.19597), float2(-0.07814, 0.42174),
    float2(-0.00313, 0.92800), float2(-0.80794, 0.00747), float2(0.72607, 0.34290),
    float2(0.76065, -0.63879), float2(0.14341, 0.05813), float2(-0.05865, -0.35267),
    float2(0.55237, -0.56728), float2(-0.72141, 0.21291), float2(-0.43840, -0.09280),
    float2(0.63407, 0.08161), float2(0.58726, -0.10712), float2(0.56590, -0.51487),
    float2(-0.43858, 0.63842), float2(-0.05455, -0.19010)
};

