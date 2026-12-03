// permutations/shader_180.hlsl -- ath shader 41.30-beta
#include "/Engine/Global/common.ush"
#define USE_PARALLAX 0
#define USE_ALPHA_TEST 0
#define QUALITY_LOW 0
#define USE_TILED_LIGHTS 0
#define TILE_EntryCull 8
groupshared uint gMinZEntryCull, gMaxZEntryCull, gCountEntryCull;
groupshared uint gListEntryCull[128];
[numthreads(TILE_EntryCull, TILE_EntryCull, 1)]
void MainEntryCull(uint3 gid : SV_GroupID, uint3 tid : SV_GroupThreadID, uint gi : SV_GroupIndex) {
    if (gi == 0) { gMinZEntryCull = 0x7F7FFFFF; gMaxZEntryCull = 0; gCountEntryCull = 0; }
    GroupMemoryBarrierWithGroupSync();
    uint2 px = gid.xy * TILE_EntryCull + tid.xy;
    float z = gDepth.Load(int3(px, 0));
    InterlockedMin(gMinZEntryCull, asuint(z));
    InterlockedMax(gMaxZEntryCull, asuint(z));
    GroupMemoryBarrierWithGroupSync();
    float zmin = asfloat(gMinZEntryCull), zmax = asfloat(gMaxZEntryCull);
    for (uint i = gi; i < gLightCount; i += TILE_EntryCull * TILE_EntryCull) {
        Light l = gLights[i];
        float dz = l.viewPos.z;
        if (dz + l.radius < zmin || dz - l.radius > zmax) continue;
        uint slot;
        InterlockedAdd(gCountEntryCull, 1, slot);
        if (slot < 128) gListEntryCull[slot] = i;
    }
    GroupMemoryBarrierWithGroupSync();
    if (gi == 0) {
        uint tileIdx = gid.y * gTilesX + gid.x;
        gTileCounts[tileIdx] = min(gCountEntryCull, 128u);
    }
    for (uint j = gi; j < min(gCountEntryCull, 128u); j += TILE_EntryCull * TILE_EntryCull)
        gTileLights[(gid.y * gTilesX + gid.x) * 128 + j] = gListEntryCull[j];
}

struct ShardPassOut {
    float4 Albedo   : SV_Target0;
    float4 Normal   : SV_Target1;
    float4 Material : SV_Target2;
    float2 Velocity : SV_Target3;
};
float2 OctWrapShardPass(float2 v) { return (1.0 - abs(v.yx)) * float2(v.x >= 0 ? 1 : -1, v.y >= 0 ? 1 : -1); }
float2 OctEncodeShardPass(float3 n) {
    n /= (abs(n.x) + abs(n.y) + abs(n.z));
    n.xy = n.z >= 0 ? n.xy : OctWrapShardPass(n.xy);
    return n.xy * 0.5 + 0.5;
}
ShardPassOut MainShardPass(float4 pos : SV_Position, float3 nrm : NORMAL, float2 uv : TEXCOORD0, float4 curClip : TEXCOORD1, float4 prevClip : TEXCOORD2) {
    ShardPassOut o;
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(4.0, 4.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 1.0, albedo.a);
    o.Normal = float4(OctEncodeShardPass(n), saturate(gRoughnessScale * 1.1), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.0, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
    return o;
}

static const float2 kPoisson2C08[128] = {
    float2(-0.74605, 0.22637), float2(0.68411, 0.31367), float2(0.02391, 0.79976),
    float2(-0.12538, 0.79393), float2(-0.16566, 0.89506), float2(0.35585, -0.26028),
    float2(-0.81058, -0.31640), float2(-0.03859, 0.05152), float2(-0.38276, 0.76245),
    float2(-0.14153, 0.67900), float2(0.44277, -0.65232), float2(0.81301, 0.26165),
    float2(-0.08890, 0.80603), float2(-0.19499, 0.94436), float2(0.67231, 0.17583),
    float2(-0.59924, 0.17748), float2(0.53032, -0.38738), float2(-0.93098, -0.19029),
    float2(-0.45632, -0.62348), float2(0.13788, -0.11696), float2(-0.13702, 0.52520),
    float2(-0.18108, 0.10452), float2(-0.84529, -0.17980), float2(0.38923, 0.45334),
    float2(-0.67840, 0.52933), float2(-0.34349, 0.25953), float2(-0.68022, -0.01118),
    float2(0.39681, 0.46977), float2(0.08727, 0.38866), float2(0.83996, 0.13777),
    float2(0.22479, -0.80221), float2(-0.04446, 0.97129), float2(-0.89456, -0.03734),
    float2(-0.04183, -0.57842), float2(0.83380, -0.01716), float2(-0.16083, -0.18855),
    float2(-0.44176, 0.06707), float2(0.40195, 0.76457), float2(0.48742, 0.25211),
    float2(0.13429, 0.07267), float2(0.06031, 0.56803), float2(0.01916, 0.65057),
    float2(-0.57309, 0.38277), float2(-0.07758, -0.37752), float2(0.25706, -0.18808),
    float2(-0.34518, -0.59953), float2(0.69659, -0.05155), float2(0.18955, 0.73824),
    float2(0.09221, 0.76452), float2(-0.44014, -0.49910), float2(-0.47565, 0.13894),
    float2(0.74360, 0.53737), float2(0.39233, 0.12320), float2(-0.69021, -0.27567),
    float2(-0.43721, 0.21621), float2(0.64084, 0.01241), float2(0.26624, 0.11314),
    float2(0.73487, -0.02838), float2(-0.55720, -0.54087), float2(-0.86670, -0.23920),
    float2(0.54875, 0.48497), float2(0.14116, -0.32022), float2(0.73287, 0.04658),
    float2(-0.82553, 0.05416), float2(0.11379, 0.55645), float2(-0.30703, -0.06095),
    float2(0.01839, 0.82162), float2(0.22545, -0.58054), float2(0.17207, -0.28773),
    float2(0.80003, 0.58905), float2(-0.09095, -0.18495), float2(0.61313, -0.08359),
    float2(-0.57445, 0.81480), float2(0.35977, 0.79430), float2(-0.42239, -0.89153),
    float2(-0.00932, -0.83613), float2(0.83978, -0.03659), float2(-0.06405, 0.41250),
    float2(0.57868, -0.24835), float2(0.17311, -0.20069), float2(0.68164, -0.51681),
    float2(0.83616, -0.10587), float2(0.53818, -0.74290), float2(-0.12836, 0.44619),
    float2(0.07868, 0.71830), float2(0.64887, -0.27113), float2(-0.58532, 0.23959),
    float2(-0.76044, -0.49946), float2(0.63842, 0.52460), float2(0.37170, 0.31578),
    float2(0.15833, 0.02130), float2(0.09304, 0.46878), float2(-0.13679, -0.10414),
    float2(0.19706, -0.20291), float2(-0.71205, -0.53917), float2(-0.05855, -0.31532),
    float2(-0.75429, 0.05939), float2(0.34525, 0.71545), float2(-0.58473, 0.33248),
    float2(-0.18802, -0.86956), float2(0.15127, -0.18467), float2(0.40358, 0.62036),
    float2(0.74109, -0.47983), float2(-0.28155, 0.79759), float2(0.36695, 0.84198),
    float2(0.61835, -0.34378), float2(0.12882, -0.20993), float2(-0.55152, -0.78188),
    float2(0.50209, 0.48764), float2(0.54678, 0.29727), float2(-0.22431, -0.24063),
    float2(0.33862, 0.18246), float2(0.11370, -0.73407), float2(-0.51572, -0.84771),
    float2(0.84947, 0.05251), float2(0.31762, 0.18895), float2(0.27247, 0.35227),
    float2(-0.04511, -0.42786), float2(0.46709, -0.32012), float2(0.21604, -0.23563),
    float2(-0.28744, -0.14098), float2(-0.46339, -0.87679), float2(0.92111, -0.36461),
    float2(-0.28994, 0.18264), float2(0.38990, -0.66012), float2(0.23353, -0.72585),
    float2(0.29241, 0.20052), float2(0.46445, 0.68115)
};

