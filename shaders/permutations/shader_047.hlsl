// permutations/shader_047.hlsl -- ath shader 41.30-beta
#include "/Engine/Global/common.ush"
#define USE_BLOOM 0
#define MSAA_X4 1
#define QUALITY_LOW 0
#define USE_ALPHA_TEST 0
#define USE_PARALLAX 0
static const float2 kPoisson191D[48] = {
    float2(-0.63558, 0.13332), float2(-0.35441, -0.89151), float2(-0.11644, 0.09997),
    float2(0.10779, 0.29787), float2(-0.34856, -0.85930), float2(0.08732, -0.95248),
    float2(-0.27278, 0.02545), float2(0.29410, 0.21230), float2(-0.76159, 0.29136),
    float2(0.49561, -0.52768), float2(-0.28599, -0.46828), float2(-0.92168, 0.25466),
    float2(-0.58924, 0.07815), float2(0.01938, 0.51054), float2(0.31908, 0.15116),
    float2(0.30076, 0.87871), float2(-0.48589, -0.07795), float2(0.22110, -0.28931),
    float2(0.23140, 0.52712), float2(0.22427, -0.28379), float2(0.21616, 0.04085),
    float2(-0.74111, -0.42579), float2(0.28650, 0.34141), float2(-0.99638, -0.05735),
    float2(0.84505, -0.47804), float2(-0.76807, 0.14480), float2(0.95627, 0.04240),
    float2(0.59304, -0.08861), float2(-0.86745, -0.35583), float2(0.21320, 0.88241),
    float2(-0.70079, -0.31621), float2(0.12410, -0.65502), float2(-0.01677, -0.07963),
    float2(-0.46464, -0.59597), float2(-0.44037, 0.87195), float2(0.38576, -0.74005),
    float2(0.75926, -0.19555), float2(0.72994, 0.13958), float2(-0.70404, -0.62430),
    float2(0.61802, -0.54626), float2(0.14070, 0.29317), float2(-0.60956, 0.16295),
    float2(-0.94342, 0.20309), float2(-0.35007, -0.64021), float2(-0.16009, -0.92711),
    float2(0.00075, -0.17492), float2(0.46141, -0.28181), float2(-0.17198, -0.77813)
};

struct VsOutLanePassLocal { float4 pos : SV_Position; float2 uv : TEXCOORD0; };
VsOutLanePassLocal FullscreenLanePassLocal(uint id : SV_VertexID) {
    VsOutLanePassLocal o;
    o.uv = float2((id << 1) & 2, id & 2);
    o.pos = float4(o.uv * float2(2, -2) + float2(-1, 1), 0, 1);
    return o;
}

static const float2 kPoisson8E5A[24] = {
    float2(0.54037, 0.66184), float2(-0.86980, 0.43913), float2(0.26358, 0.06283),
    float2(-0.08385, -0.07964), float2(-0.74041, 0.07597), float2(-0.02112, 0.26825),
    float2(0.55995, -0.27375), float2(0.93717, -0.08707), float2(-0.23082, -0.28176),
    float2(0.80292, -0.54847), float2(0.95878, -0.11851), float2(0.56176, -0.60686),
    float2(0.07692, 0.57108), float2(-0.38065, 0.57259), float2(-0.77747, 0.58549),
    float2(0.27710, -0.91833), float2(-0.27185, -0.64951), float2(0.60101, -0.30625),
    float2(-0.32285, 0.09466), float2(-0.34805, -0.25006), float2(-0.43054, -0.42573),
    float2(-0.90286, 0.40187), float2(-0.55712, -0.67337), float2(-0.08645, 0.51212)
};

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
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(1.0, 2.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 1.05, albedo.a);
    o.Normal = float4(OctEncodeInputPass(n), saturate(gRoughnessScale * 1.0), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.25, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
    return o;
}

static const float3 kSsaoKernelGlyphPassSparse[48] = {
    float3(0.00061, 0.05325, 0.08464),
    float3(-0.05906, 0.04659, 0.06648),
    float3(-0.07417, 0.02575, 0.06443),
    float3(0.05779, -0.03409, 0.07882),
    float3(-0.04271, 0.06664, 0.07088),
    float3(0.04944, 0.04485, 0.08713),
    float3(-0.09355, -0.05941, 0.02701),
    float3(-0.02799, 0.04016, 0.10862),
    float3(-0.06259, 0.09292, 0.05543),
    float3(0.09821, -0.03098, 0.08200),
    float3(-0.06726, -0.11151, 0.04879),
    float3(-0.00305, 0.13742, 0.05286),
    float3(0.09379, -0.11112, 0.05719),
    float3(0.08905, -0.03335, 0.13609),
    float3(0.10867, 0.00407, 0.13910),
    float3(0.07081, -0.12123, 0.12486),
    float3(0.05973, 0.11368, 0.15333),
    float3(0.15213, 0.13407, 0.06484),
    float3(0.07801, -0.20497, 0.05687),
    float3(-0.11809, -0.15781, 0.13870),
    float3(0.24187, -0.02633, 0.08042),
    float3(0.21817, -0.09994, 0.12861),
    float3(-0.02140, 0.18861, 0.21801),
    float3(-0.15783, 0.25774, 0.05182),
    float3(-0.12846, 0.12517, 0.27103),
    float3(0.21738, 0.18088, 0.19612),
    float3(-0.24787, 0.15546, 0.21664),
    float3(-0.25026, -0.19208, 0.22028),
    float3(-0.25318, 0.28497, 0.14046),
    float3(0.13773, -0.32008, 0.24940),
    float3(-0.36391, -0.04840, 0.26294),
    float3(0.41307, 0.18775, 0.14184),
    float3(0.05482, 0.40383, 0.28968),
    float3(0.23051, -0.44538, 0.15663),
    float3(-0.34460, 0.36796, 0.22378),
    float3(-0.21494, -0.13275, 0.52044),
    float3(0.41362, 0.39148, 0.20786),
    float3(-0.17833, 0.34323, 0.50331),
    float3(0.27917, -0.34075, 0.49693),
    float3(0.45860, 0.24973, 0.45733),
    float3(-0.65154, -0.29379, 0.12167),
    float3(0.03133, 0.58946, 0.47335),
    float3(0.44572, -0.48926, 0.42963),
    float3(-0.25067, 0.58477, 0.52089),
    float3(0.29678, 0.23103, 0.76923),
    float3(-0.33069, 0.62864, 0.53793),
    float3(-0.44853, 0.65381, 0.47945),
    float3(0.63404, -0.66624, 0.28508)
};
float SsaoGlyphPassSparse(float2 uv, float3 viewPos, float3 viewNrm, float2 noiseScale) {
    float3 rv = gNoise.Sample(gPointWrap, uv * noiseScale).xyz * 2.0 - 1.0;
    float3 t = normalize(rv - viewNrm * dot(rv, viewNrm));
    float3x3 tbn = float3x3(t, cross(viewNrm, t), viewNrm);
    float occ = 0.0;
    [unroll]
    for (int i = 0; i < 48; ++i) {
        float3 sp = viewPos + mul(kSsaoKernelGlyphPassSparse[i], tbn) * 0.5;
        float4 pp = mul(gProj, float4(sp, 1.0));
        float2 suv = pp.xy / pp.w * float2(0.5, -0.5) + 0.5;
        float d = gLinearDepth.SampleLevel(gPointClamp, suv, 0);
        occ += (d <= sp.z - 0.04 ? 1.0 : 0.0) * smoothstep(0.0, 1.0, 0.5 / abs(viewPos.z - d));
    }
    return 1.0 - occ / 48.0;
}

static const float2 kPoisson4E98[16] = {
    float2(0.65305, 0.41948), float2(0.04908, 0.51525), float2(0.55207, -0.80778),
    float2(0.45050, 0.37652), float2(-0.30707, -0.25913), float2(0.89566, 0.28980),
    float2(0.61251, 0.12876), float2(-0.07871, 0.67151), float2(-0.03698, -0.65107),
    float2(0.80845, -0.28852), float2(0.92271, -0.26950), float2(-0.20998, -0.08915),
    float2(-0.12741, -0.97682), float2(-0.56547, 0.31168), float2(0.04802, 0.16962),
    float2(0.67332, 0.49259)
};

struct VsOutPixelPassShared { float4 pos : SV_Position; float2 uv : TEXCOORD0; };
VsOutPixelPassShared FullscreenPixelPassShared(uint id : SV_VertexID) {
    VsOutPixelPassShared o;
    o.uv = float2((id << 1) & 2, id & 2);
    o.pos = float4(o.uv * float2(2, -2) + float2(-1, 1), 0, 1);
    return o;
}

struct VsOutNodePassOrdered { float4 pos : SV_Position; float2 uv : TEXCOORD0; };
VsOutNodePassOrdered FullscreenNodePassOrdered(uint id : SV_VertexID) {
    VsOutNodePassOrdered o;
    o.uv = float2((id << 1) & 2, id & 2);
    o.pos = float4(o.uv * float2(2, -2) + float2(-1, 1), 0, 1);
    return o;
}

struct TokenPassStableOut {
    float4 Albedo   : SV_Target0;
    float4 Normal   : SV_Target1;
    float4 Material : SV_Target2;
    float2 Velocity : SV_Target3;
};
float2 OctWrapTokenPassStable(float2 v) { return (1.0 - abs(v.yx)) * float2(v.x >= 0 ? 1 : -1, v.y >= 0 ? 1 : -1); }
float2 OctEncodeTokenPassStable(float3 n) {
    n /= (abs(n.x) + abs(n.y) + abs(n.z));
    n.xy = n.z >= 0 ? n.xy : OctWrapTokenPassStable(n.xy);
    return n.xy * 0.5 + 0.5;
}
TokenPassStableOut MainTokenPassStable(float4 pos : SV_Position, float3 nrm : NORMAL, float2 uv : TEXCOORD0, float4 curClip : TEXCOORD1, float4 prevClip : TEXCOORD2) {
    TokenPassStableOut o;
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(4.0, 1.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 1.0, albedo.a);
    o.Normal = float4(OctEncodeTokenPassStable(n), saturate(gRoughnessScale * 1.0), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.0, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
    return o;
}

float3 AcesTilePassEx(float3 x) { return saturate((x * (2.488 * x + 0.031)) / (x * (2.308 * x + 0.535) + 0.122)); }
float3 HableTilePassEx(float3 x) {
    const float A = 0.161, B = 0.549, C = 0.095, D = 0.193, E = 0.028, F = 0.289;
    return ((x * (A * x + C * B) + D * E) / (x * (A * x + B) + D * F)) - E / F;
}
float3 TonemapTilePassEx(float3 hdr, float exposure, Texture3D lut, SamplerState s) {
    float3 c = hdr * exposure;
    c = lerp(AcesTilePassEx(c), HableTilePassEx(c) / HableTilePassEx(float3(10.59, 11.33, 10.45)), 0.41);
    c = pow(c, 1.0 / 2.2);
    return lut.Sample(s, c * (31.0 / 32.0) + 0.5 / 32.0).rgb;
}

#define TILE_GlyphCull 8
groupshared uint gMinZGlyphCull, gMaxZGlyphCull, gCountGlyphCull;
groupshared uint gListGlyphCull[512];
[numthreads(TILE_GlyphCull, TILE_GlyphCull, 1)]
void MainGlyphCull(uint3 gid : SV_GroupID, uint3 tid : SV_GroupThreadID, uint gi : SV_GroupIndex) {
    if (gi == 0) { gMinZGlyphCull = 0x7F7FFFFF; gMaxZGlyphCull = 0; gCountGlyphCull = 0; }
    GroupMemoryBarrierWithGroupSync();
    uint2 px = gid.xy * TILE_GlyphCull + tid.xy;
    float z = gDepth.Load(int3(px, 0));
    InterlockedMin(gMinZGlyphCull, asuint(z));
    InterlockedMax(gMaxZGlyphCull, asuint(z));
    GroupMemoryBarrierWithGroupSync();
    float zmin = asfloat(gMinZGlyphCull), zmax = asfloat(gMaxZGlyphCull);
    for (uint i = gi; i < gLightCount; i += TILE_GlyphCull * TILE_GlyphCull) {
        Light l = gLights[i];
        float dz = l.viewPos.z;
        if (dz + l.radius < zmin || dz - l.radius > zmax) continue;
        uint slot;
        InterlockedAdd(gCountGlyphCull, 1, slot);
        if (slot < 512) gListGlyphCull[slot] = i;
    }
    GroupMemoryBarrierWithGroupSync();
    if (gi == 0) {
        uint tileIdx = gid.y * gTilesX + gid.x;
        gTileCounts[tileIdx] = min(gCountGlyphCull, 512u);
    }
    for (uint j = gi; j < min(gCountGlyphCull, 512u); j += TILE_GlyphCull * TILE_GlyphCull)
        gTileLights[(gid.y * gTilesX + gid.x) * 512 + j] = gListGlyphCull[j];
}

