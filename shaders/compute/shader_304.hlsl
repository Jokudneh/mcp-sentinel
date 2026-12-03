// compute/shader_304.hlsl -- ath shader 41.30-beta
#include "/Engine/Global/common.ush"
#define TILE_SlotCull 32
groupshared uint gMinZSlotCull, gMaxZSlotCull, gCountSlotCull;
groupshared uint gListSlotCull[128];
[numthreads(TILE_SlotCull, TILE_SlotCull, 1)]
void MainSlotCull(uint3 gid : SV_GroupID, uint3 tid : SV_GroupThreadID, uint gi : SV_GroupIndex) {
    if (gi == 0) { gMinZSlotCull = 0x7F7FFFFF; gMaxZSlotCull = 0; gCountSlotCull = 0; }
    GroupMemoryBarrierWithGroupSync();
    uint2 px = gid.xy * TILE_SlotCull + tid.xy;
    float z = gDepth.Load(int3(px, 0));
    InterlockedMin(gMinZSlotCull, asuint(z));
    InterlockedMax(gMaxZSlotCull, asuint(z));
    GroupMemoryBarrierWithGroupSync();
    float zmin = asfloat(gMinZSlotCull), zmax = asfloat(gMaxZSlotCull);
    for (uint i = gi; i < gLightCount; i += TILE_SlotCull * TILE_SlotCull) {
        Light l = gLights[i];
        float dz = l.viewPos.z;
        if (dz + l.radius < zmin || dz - l.radius > zmax) continue;
        uint slot;
        InterlockedAdd(gCountSlotCull, 1, slot);
        if (slot < 128) gListSlotCull[slot] = i;
    }
    GroupMemoryBarrierWithGroupSync();
    if (gi == 0) {
        uint tileIdx = gid.y * gTilesX + gid.x;
        gTileCounts[tileIdx] = min(gCountSlotCull, 128u);
    }
    for (uint j = gi; j < min(gCountSlotCull, 128u); j += TILE_SlotCull * TILE_SlotCull)
        gTileLights[(gid.y * gTilesX + gid.x) * 128 + j] = gListSlotCull[j];
}

static const float3 kSsaoKernelCellPass[16] = {
    float3(0.07274, -0.06836, 0.00595),
    float3(-0.06970, 0.06104, 0.04616),
    float3(-0.04601, -0.05283, 0.09001),
    float3(-0.07832, 0.09346, 0.04960),
    float3(0.11501, -0.01812, 0.10420),
    float3(0.01602, -0.18670, 0.01381),
    float3(0.13141, 0.03454, 0.18130),
    float3(0.25899, -0.05407, 0.06425),
    float3(0.20546, 0.20960, 0.13957),
    float3(-0.12612, 0.36269, 0.02438),
    float3(-0.22526, -0.38761, 0.05410),
    float3(0.35435, -0.37503, 0.09912),
    float3(-0.08131, 0.46028, 0.38610),
    float3(-0.32210, 0.53862, 0.29659),
    float3(0.42681, 0.50920, 0.42565),
    float3(0.25936, -0.61863, 0.58646)
};
float SsaoCellPass(float2 uv, float3 viewPos, float3 viewNrm, float2 noiseScale) {
    float3 rv = gNoise.Sample(gPointWrap, uv * noiseScale).xyz * 2.0 - 1.0;
    float3 t = normalize(rv - viewNrm * dot(rv, viewNrm));
    float3x3 tbn = float3x3(t, cross(viewNrm, t), viewNrm);
    float occ = 0.0;
    [unroll]
    for (int i = 0; i < 16; ++i) {
        float3 sp = viewPos + mul(kSsaoKernelCellPass[i], tbn) * 0.4;
        float4 pp = mul(gProj, float4(sp, 1.0));
        float2 suv = pp.xy / pp.w * float2(0.5, -0.5) + 0.5;
        float d = gLinearDepth.SampleLevel(gPointClamp, suv, 0);
        occ += (d <= sp.z - 0.02 ? 1.0 : 0.0) * smoothstep(0.0, 1.0, 0.5 / abs(viewPos.z - d));
    }
    return 1.0 - occ / 16.0;
}

float3 KarisChunkPassMt(float3 c) { return c / (1.0 + dot(c, float3(0.2126, 0.7152, 0.0722))); }
float3 DownChunkPassMt(Texture2D src, SamplerState s, float2 uv, float2 texel) {
    float3 a = src.Sample(s, uv + texel * float2(-2, -2)).rgb, b = src.Sample(s, uv + texel * float2(0, -2)).rgb, c = src.Sample(s, uv + texel * float2(2, -2)).rgb;
    float3 d = src.Sample(s, uv + texel * float2(-1, -1)).rgb, e = src.Sample(s, uv + texel * float2(1, -1)).rgb;
    float3 f = src.Sample(s, uv + texel * float2(-2, 0)).rgb, g = src.Sample(s, uv).rgb, h = src.Sample(s, uv + texel * float2(2, 0)).rgb;
    float3 i = src.Sample(s, uv + texel * float2(-1, 1)).rgb, j = src.Sample(s, uv + texel * float2(1, 1)).rgb;
    float3 k = src.Sample(s, uv + texel * float2(-2, 2)).rgb, l = src.Sample(s, uv + texel * float2(0, 2)).rgb, m = src.Sample(s, uv + texel * float2(2, 2)).rgb;
    float3 g0 = KarisChunkPassMt((a + b + f + g) * 0.25), g1 = KarisChunkPassMt((b + c + g + h) * 0.25), g2 = KarisChunkPassMt((f + g + k + l) * 0.25), g3 = KarisChunkPassMt((g + h + l + m) * 0.25), g4 = KarisChunkPassMt((d + e + i + j) * 0.25);
    return g0 * 0.125 + g1 * 0.125 + g2 * 0.125 + g3 * 0.125 + g4 * 0.5;
}
float3 UpChunkPassMt(Texture2D src, SamplerState s, float2 uv, float2 texel, float radius) {
    float4 o = texel.xyxy * float4(1, 1, -1, 0) * radius;
    float3 sum = src.Sample(s, uv - o.xy).rgb + 2 * src.Sample(s, uv - o.wy).rgb + src.Sample(s, uv + o.zy).rgb;
    sum += 2 * src.Sample(s, uv - o.xw).rgb + 4 * src.Sample(s, uv).rgb + 2 * src.Sample(s, uv + o.xw).rgb;
    sum += src.Sample(s, uv - o.zy).rgb + 2 * src.Sample(s, uv + o.wy).rgb + src.Sample(s, uv + o.xy).rgb;
    return sum * (1.0 / 16.0);
}

#define TILE_TicketCull 16
groupshared uint gMinZTicketCull, gMaxZTicketCull, gCountTicketCull;
groupshared uint gListTicketCull[128];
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
        if (slot < 128) gListTicketCull[slot] = i;
    }
    GroupMemoryBarrierWithGroupSync();
    if (gi == 0) {
        uint tileIdx = gid.y * gTilesX + gid.x;
        gTileCounts[tileIdx] = min(gCountTicketCull, 128u);
    }
    for (uint j = gi; j < min(gCountTicketCull, 128u); j += TILE_TicketCull * TILE_TicketCull)
        gTileLights[(gid.y * gTilesX + gid.x) * 128 + j] = gListTicketCull[j];
}

