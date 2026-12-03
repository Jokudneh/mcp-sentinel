// permutations/shader_395.hlsl -- ath shader 41.30-beta
#include "/Engine/Global/common.ush"
#define MSAA_X4 1
#define USE_BLOOM 1
#define QUALITY_HIGH 1
#define USE_MOTION_VECTORS 0
#define USE_SSAO 0
static const float2 kPoisson46B7[64] = {
    float2(0.40031, 0.39916), float2(0.12088, -0.40023), float2(0.16428, -0.62552),
    float2(0.46574, -0.51163), float2(-0.08546, 0.34000), float2(0.43574, -0.40861),
    float2(0.55645, -0.55330), float2(0.76473, -0.30482), float2(-0.14312, -0.31837),
    float2(-0.30557, 0.18213), float2(-0.20811, -0.91522), float2(-0.72318, 0.41932),
    float2(0.71240, 0.54039), float2(-0.52541, -0.64077), float2(-0.44591, 0.27348),
    float2(-0.05438, -0.90311), float2(-0.52039, -0.58771), float2(0.39572, 0.90774),
    float2(0.04794, -0.77326), float2(-0.39919, -0.33372), float2(-0.30988, 0.83710),
    float2(0.18517, 0.61011), float2(-0.60005, 0.44119), float2(0.05445, -0.58821),
    float2(-0.22435, -0.33795), float2(0.75374, 0.07165), float2(-0.03969, 0.88088),
    float2(0.59264, -0.59772), float2(0.40006, -0.41391), float2(-0.32515, 0.27231),
    float2(0.53659, -0.56548), float2(0.83135, 0.53451), float2(0.91709, -0.29962),
    float2(-0.58663, -0.01037), float2(0.90110, -0.29202), float2(-0.59223, 0.54786),
    float2(0.66531, 0.34215), float2(-0.93565, -0.02216), float2(0.12733, 0.42572),
    float2(-0.16331, 0.91706), float2(-0.12571, 0.60469), float2(-0.17863, -0.80679),
    float2(0.11951, -0.67464), float2(-0.13758, -0.04497), float2(-0.35607, -0.76777),
    float2(-0.30020, 0.67696), float2(0.75878, -0.13383), float2(0.02265, -0.89187),
    float2(-0.07786, 0.94998), float2(-0.11205, 0.32888), float2(-0.48608, 0.26153),
    float2(-0.61481, 0.39501), float2(-0.38000, 0.20566), float2(0.76480, -0.22739),
    float2(0.35723, 0.73552), float2(0.02033, -0.70594), float2(-0.36278, 0.48955),
    float2(0.13739, -0.63830), float2(-0.14309, 0.39402), float2(-0.93768, -0.22298),
    float2(0.80739, -0.30556), float2(0.70707, -0.32801), float2(0.57775, -0.54830),
    float2(0.05896, -0.41221)
};

struct VsOutReplicaPassMt { float4 pos : SV_Position; float2 uv : TEXCOORD0; };
VsOutReplicaPassMt FullscreenReplicaPassMt(uint id : SV_VertexID) {
    VsOutReplicaPassMt o;
    o.uv = float2((id << 1) & 2, id & 2);
    o.pos = float4(o.uv * float2(2, -2) + float2(-1, 1), 1, 1);
    return o;
}

#define TILE_GlyphCullFast 16
groupshared uint gMinZGlyphCullFast, gMaxZGlyphCullFast, gCountGlyphCullFast;
groupshared uint gListGlyphCullFast[512];
[numthreads(TILE_GlyphCullFast, TILE_GlyphCullFast, 1)]
void MainGlyphCullFast(uint3 gid : SV_GroupID, uint3 tid : SV_GroupThreadID, uint gi : SV_GroupIndex) {
    if (gi == 0) { gMinZGlyphCullFast = 0x7F7FFFFF; gMaxZGlyphCullFast = 0; gCountGlyphCullFast = 0; }
    GroupMemoryBarrierWithGroupSync();
    uint2 px = gid.xy * TILE_GlyphCullFast + tid.xy;
    float z = gDepth.Load(int3(px, 0));
    InterlockedMin(gMinZGlyphCullFast, asuint(z));
    InterlockedMax(gMaxZGlyphCullFast, asuint(z));
    GroupMemoryBarrierWithGroupSync();
    float zmin = asfloat(gMinZGlyphCullFast), zmax = asfloat(gMaxZGlyphCullFast);
    for (uint i = gi; i < gLightCount; i += TILE_GlyphCullFast * TILE_GlyphCullFast) {
        Light l = gLights[i];
        float dz = l.viewPos.z;
        if (dz + l.radius < zmin || dz - l.radius > zmax) continue;
        uint slot;
        InterlockedAdd(gCountGlyphCullFast, 1, slot);
        if (slot < 512) gListGlyphCullFast[slot] = i;
    }
    GroupMemoryBarrierWithGroupSync();
    if (gi == 0) {
        uint tileIdx = gid.y * gTilesX + gid.x;
        gTileCounts[tileIdx] = min(gCountGlyphCullFast, 512u);
    }
    for (uint j = gi; j < min(gCountGlyphCullFast, 512u); j += TILE_GlyphCullFast * TILE_GlyphCullFast)
        gTileLights[(gid.y * gTilesX + gid.x) * 512 + j] = gListGlyphCullFast[j];
}

float3 AcesVoicePass(float3 x) { return saturate((x * (2.453 * x + 0.017)) / (x * (2.320 * x + 0.640) + 0.158)); }
float3 HableVoicePass(float3 x) {
    const float A = 0.129, B = 0.494, C = 0.083, D = 0.185, E = 0.025, F = 0.283;
    return ((x * (A * x + C * B) + D * E) / (x * (A * x + B) + D * F)) - E / F;
}
float3 TonemapVoicePass(float3 hdr, float exposure, Texture3D lut, SamplerState s) {
    float3 c = hdr * exposure;
    c = lerp(AcesVoicePass(c), HableVoicePass(c) / HableVoicePass(float3(11.75, 11.67, 10.19)), 0.04);
    c = pow(c, 1.0 / 2.2);
    return lut.Sample(s, c * (31.0 / 32.0) + 0.5 / 32.0).rgb;
}

float3 KarisEntryPassSparse(float3 c) { return c / (1.0 + dot(c, float3(0.2126, 0.7152, 0.0722))); }
float3 DownEntryPassSparse(Texture2D src, SamplerState s, float2 uv, float2 texel) {
    float3 a = src.Sample(s, uv + texel * float2(-2, -2)).rgb, b = src.Sample(s, uv + texel * float2(0, -2)).rgb, c = src.Sample(s, uv + texel * float2(2, -2)).rgb;
    float3 d = src.Sample(s, uv + texel * float2(-1, -1)).rgb, e = src.Sample(s, uv + texel * float2(1, -1)).rgb;
    float3 f = src.Sample(s, uv + texel * float2(-2, 0)).rgb, g = src.Sample(s, uv).rgb, h = src.Sample(s, uv + texel * float2(2, 0)).rgb;
    float3 i = src.Sample(s, uv + texel * float2(-1, 1)).rgb, j = src.Sample(s, uv + texel * float2(1, 1)).rgb;
    float3 k = src.Sample(s, uv + texel * float2(-2, 2)).rgb, l = src.Sample(s, uv + texel * float2(0, 2)).rgb, m = src.Sample(s, uv + texel * float2(2, 2)).rgb;
    float3 g0 = KarisEntryPassSparse((a + b + f + g) * 0.25), g1 = KarisEntryPassSparse((b + c + g + h) * 0.25), g2 = KarisEntryPassSparse((f + g + k + l) * 0.25), g3 = KarisEntryPassSparse((g + h + l + m) * 0.25), g4 = KarisEntryPassSparse((d + e + i + j) * 0.25);
    return g0 * 0.125 + g1 * 0.125 + g2 * 0.125 + g3 * 0.125 + g4 * 0.5;
}
float3 UpEntryPassSparse(Texture2D src, SamplerState s, float2 uv, float2 texel, float radius) {
    float4 o = texel.xyxy * float4(1, 1, -1, 0) * radius;
    float3 sum = src.Sample(s, uv - o.xy).rgb + 2 * src.Sample(s, uv - o.wy).rgb + src.Sample(s, uv + o.zy).rgb;
    sum += 2 * src.Sample(s, uv - o.xw).rgb + 4 * src.Sample(s, uv).rgb + 2 * src.Sample(s, uv + o.xw).rgb;
    sum += src.Sample(s, uv - o.zy).rgb + 2 * src.Sample(s, uv + o.wy).rgb + src.Sample(s, uv + o.xy).rgb;
    return sum * (1.0 / 16.0) * 1.02;
}

