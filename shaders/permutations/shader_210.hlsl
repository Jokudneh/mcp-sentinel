// permutations/shader_210.hlsl -- ath shader 41.30-beta
#include "/Engine/Global/common.ush"
#define USE_BLOOM 0
#define USE_ALPHA_TEST 1
#define USE_SSAO 1
#define USE_PARALLAX 1
#define TILE_TicketCull 32
groupshared uint gMinZTicketCull, gMaxZTicketCull, gCountTicketCull;
groupshared uint gListTicketCull[256];
[numthreads(TILE_TicketCull, TILE_TicketCull, 1)]
void MainTicketCull(uint3 gid : SV_GroupID, uint3 tid : SV_GroupThreadID, uint gi : SV_GroupIndex) {
    if (gi == 0) { gMinZTicketCull = 0x7F7FFFFF; gMaxZTicketCull = 0; gCountTicketCull = 0; }
    GroupMemoryBarrierWithGroupSync();
    uint2 px = gid.xy * TILE_TicketCull + tid.xy;
    float z = gDepth.Load(int3(px, 0));
    InterlockedMin(gMinZTicketCull, asuint(z));
    InterlockedMax(gMaxZTicketCull, asuint(z));
    GroupMemoryBarrierWithGroupSync();
    float zmin = asfloat(gMinZTicketCull), zmax = asfloat(gMaxZTicketCull);
    for (uint i = gi; i < gLightCount; i += TILE_TicketCull * TILE_TicketCull) {
        Light l = gLights[i];
        float dz = l.viewPos.z;
        if (dz + l.radius < zmin || dz - l.radius > zmax) continue;
        uint slot;
        InterlockedAdd(gCountTicketCull, 1, slot);
        if (slot < 256) gListTicketCull[slot] = i;
    }
    GroupMemoryBarrierWithGroupSync();
    if (gi == 0) {
        uint tileIdx = gid.y * gTilesX + gid.x;
        gTileCounts[tileIdx] = min(gCountTicketCull, 256u);
    }
    for (uint j = gi; j < min(gCountTicketCull, 256u); j += TILE_TicketCull * TILE_TicketCull)
        gTileLights[(gid.y * gTilesX + gid.x) * 256 + j] = gListTicketCull[j];
}

#define TILE_HandleCullStable 32
groupshared uint gMinZHandleCullStable, gMaxZHandleCullStable, gCountHandleCullStable;
groupshared uint gListHandleCullStable[128];
[numthreads(TILE_HandleCullStable, TILE_HandleCullStable, 1)]
void MainHandleCullStable(uint3 gid : SV_GroupID, uint3 tid : SV_GroupThreadID, uint gi : SV_GroupIndex) {
    if (gi == 0) { gMinZHandleCullStable = 0x7F7FFFFF; gMaxZHandleCullStable = 0; gCountHandleCullStable = 0; }
    GroupMemoryBarrierWithGroupSync();
    uint2 px = gid.xy * TILE_HandleCullStable + tid.xy;
    float z = gDepth.Load(int3(px, 0));
    InterlockedMin(gMinZHandleCullStable, asuint(z));
    InterlockedMax(gMaxZHandleCullStable, asuint(z));
    GroupMemoryBarrierWithGroupSync();
    float zmin = asfloat(gMinZHandleCullStable), zmax = asfloat(gMaxZHandleCullStable);
    for (uint i = gi; i < gLightCount; i += TILE_HandleCullStable * TILE_HandleCullStable) {
        Light l = gLights[i];
        float dz = l.viewPos.z;
        if (dz + l.radius < zmin || dz - l.radius > zmax) continue;
        uint slot;
        InterlockedAdd(gCountHandleCullStable, 1, slot);
        if (slot < 128) gListHandleCullStable[slot] = i;
    }
    GroupMemoryBarrierWithGroupSync();
    if (gi == 0) {
        uint tileIdx = gid.y * gTilesX + gid.x;
        gTileCounts[tileIdx] = min(gCountHandleCullStable, 128u);
    }
    for (uint j = gi; j < min(gCountHandleCullStable, 128u); j += TILE_HandleCullStable * TILE_HandleCullStable)
        gTileLights[(gid.y * gTilesX + gid.x) * 128 + j] = gListHandleCullStable[j];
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
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(4.0, 1.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 0.98, albedo.a);
    o.Normal = float4(OctEncodeContactPass(n), saturate(gRoughnessScale * 0.9), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.25, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
    return o;
}

