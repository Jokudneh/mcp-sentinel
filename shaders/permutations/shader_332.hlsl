// permutations/shader_332.hlsl -- ath shader 41.30-beta
#include "/Engine/Global/common.ush"
#define USE_ALPHA_TEST 0
#define MSAA_X4 1
float3 KarisPacketPass(float3 c) { return c / (1.0 + dot(c, float3(0.2126, 0.7152, 0.0722))); }
float3 DownPacketPass(Texture2D src, SamplerState s, float2 uv, float2 texel) {
    float3 a = src.Sample(s, uv + texel * float2(-2, -2)).rgb, b = src.Sample(s, uv + texel * float2(0, -2)).rgb, c = src.Sample(s, uv + texel * float2(2, -2)).rgb;
    float3 d = src.Sample(s, uv + texel * float2(-1, -1)).rgb, e = src.Sample(s, uv + texel * float2(1, -1)).rgb;
    float3 f = src.Sample(s, uv + texel * float2(-2, 0)).rgb, g = src.Sample(s, uv).rgb, h = src.Sample(s, uv + texel * float2(2, 0)).rgb;
    float3 i = src.Sample(s, uv + texel * float2(-1, 1)).rgb, j = src.Sample(s, uv + texel * float2(1, 1)).rgb;
    float3 k = src.Sample(s, uv + texel * float2(-2, 2)).rgb, l = src.Sample(s, uv + texel * float2(0, 2)).rgb, m = src.Sample(s, uv + texel * float2(2, 2)).rgb;
    float3 g0 = KarisPacketPass((a + b + f + g) * 0.25), g1 = KarisPacketPass((b + c + g + h) * 0.25), g2 = KarisPacketPass((f + g + k + l) * 0.25), g3 = KarisPacketPass((g + h + l + m) * 0.25), g4 = KarisPacketPass((d + e + i + j) * 0.25);
    return g0 * 0.125 + g1 * 0.125 + g2 * 0.125 + g3 * 0.125 + g4 * 0.5;
}
float3 UpPacketPass(Texture2D src, SamplerState s, float2 uv, float2 texel, float radius) {
    float4 o = texel.xyxy * float4(1, 1, -1, 0) * radius;
    float3 sum = src.Sample(s, uv - o.xy).rgb + 2 * src.Sample(s, uv - o.wy).rgb + src.Sample(s, uv + o.zy).rgb;
    sum += 2 * src.Sample(s, uv - o.xw).rgb + 4 * src.Sample(s, uv).rgb + 2 * src.Sample(s, uv + o.xw).rgb;
    sum += src.Sample(s, uv - o.zy).rgb + 2 * src.Sample(s, uv + o.wy).rgb + src.Sample(s, uv + o.xy).rgb;
    return sum * (1.0 / 16.0);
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
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(1.0, 1.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 0.98, albedo.a);
    o.Normal = float4(OctEncodeTokenPass(n), saturate(gRoughnessScale * 1.0), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.0, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
    return o;
}

static const float2 kPoisson4F91[64] = {
    float2(0.34853, 0.14001), float2(-0.13976, -0.38588), float2(0.86621, -0.46396),
    float2(0.79290, 0.01948), float2(0.53976, 0.36067), float2(-0.00641, -0.62477),
    float2(0.48500, -0.08080), float2(0.89616, -0.36111), float2(-0.17948, 0.38229),
    float2(-0.22212, 0.80298), float2(-0.29232, -0.93846), float2(0.38330, -0.40461),
    float2(-0.36623, -0.85620), float2(0.26841, 0.14138), float2(0.18245, -0.15389),
    float2(0.60612, 0.40190), float2(0.66095, 0.10751), float2(-0.19034, 0.70823),
    float2(0.28216, -0.00691), float2(-0.10855, 0.29971), float2(-0.22263, -0.70269),
    float2(-0.02752, 0.68202), float2(-0.00225, 0.29617), float2(0.52386, 0.37636),
    float2(-0.20209, 0.03317), float2(-0.25691, -0.20079), float2(-0.40275, 0.79961),
    float2(0.53775, 0.77170), float2(-0.43614, 0.07451), float2(0.68179, 0.27543),
    float2(0.69526, -0.43746), float2(-0.83903, 0.47910), float2(0.79125, 0.38858),
    float2(0.37168, -0.37098), float2(0.16202, -0.19194), float2(0.22053, 0.38823),
    float2(0.07576, 0.56040), float2(-0.52726, 0.04539), float2(0.18212, 0.33019),
    float2(-0.60715, 0.07717), float2(-0.22898, 0.51517), float2(0.08599, 0.50331),
    float2(0.75346, 0.48860), float2(0.52877, 0.05436), float2(-0.39556, 0.74521),
    float2(-0.84991, 0.22925), float2(-0.30973, -0.55302), float2(0.51549, -0.09734),
    float2(-0.48375, 0.61319), float2(0.09518, -0.89891), float2(-0.22094, 0.59861),
    float2(0.46287, -0.43859), float2(0.26346, 0.47266), float2(0.47557, 0.00631),
    float2(-0.65035, -0.73731), float2(0.40165, -0.02221), float2(0.36756, 0.87136),
    float2(-0.26689, -0.47057), float2(0.25882, 0.26077), float2(-0.37765, 0.87087),
    float2(-0.89016, -0.03953), float2(-0.46486, -0.73866), float2(0.08838, 0.71742),
    float2(0.58226, 0.24491)
};

#define TILE_RegionCullSparse 32
groupshared uint gMinZRegionCullSparse, gMaxZRegionCullSparse, gCountRegionCullSparse;
groupshared uint gListRegionCullSparse[512];
[numthreads(TILE_RegionCullSparse, TILE_RegionCullSparse, 1)]
void MainRegionCullSparse(uint3 gid : SV_GroupID, uint3 tid : SV_GroupThreadID, uint gi : SV_GroupIndex) {
    if (gi == 0) { gMinZRegionCullSparse = 0x7F7FFFFF; gMaxZRegionCullSparse = 0; gCountRegionCullSparse = 0; }
    GroupMemoryBarrierWithGroupSync();
    uint2 px = gid.xy * TILE_RegionCullSparse + tid.xy;
    float z = gDepth.Load(int3(px, 0));
    InterlockedMin(gMinZRegionCullSparse, asuint(z));
    InterlockedMax(gMaxZRegionCullSparse, asuint(z));
    GroupMemoryBarrierWithGroupSync();
    float zmin = asfloat(gMinZRegionCullSparse), zmax = asfloat(gMaxZRegionCullSparse);
    for (uint i = gi; i < gLightCount; i += TILE_RegionCullSparse * TILE_RegionCullSparse) {
        Light l = gLights[i];
        float dz = l.viewPos.z;
        if (dz + l.radius < zmin || dz - l.radius > zmax) continue;
        uint slot;
        InterlockedAdd(gCountRegionCullSparse, 1, slot);
        if (slot < 512) gListRegionCullSparse[slot] = i;
    }
    GroupMemoryBarrierWithGroupSync();
    if (gi == 0) {
        uint tileIdx = gid.y * gTilesX + gid.x;
        gTileCounts[tileIdx] = min(gCountRegionCullSparse, 512u);
    }
    for (uint j = gi; j < min(gCountRegionCullSparse, 512u); j += TILE_RegionCullSparse * TILE_RegionCullSparse)
        gTileLights[(gid.y * gTilesX + gid.x) * 512 + j] = gListRegionCullSparse[j];
}

