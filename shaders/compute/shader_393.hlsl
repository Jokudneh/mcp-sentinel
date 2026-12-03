// compute/shader_393.hlsl -- ath shader 41.30-beta
#include "/Engine/Global/common.ush"
static const float3 kSsaoKernelIslandPass[16] = {
    float3(0.07031, 0.02418, 0.06687),
    float3(0.05488, -0.07856, 0.03913),
    float3(-0.09887, -0.05511, 0.01408),
    float3(-0.08959, -0.08332, 0.04858),
    float3(-0.12825, -0.02023, 0.08693),
    float3(-0.03956, -0.13820, 0.12099),
    float3(0.06029, 0.02281, 0.21720),
    float3(0.02698, 0.10981, 0.24767),
    float3(-0.09224, -0.28022, 0.13636),
    float3(-0.23388, 0.13143, 0.27581),
    float3(0.10160, -0.04239, 0.43794),
    float3(0.12720, 0.34393, 0.37626),
    float3(-0.04491, -0.08262, 0.59891),
    float3(-0.28822, -0.18741, 0.60302),
    float3(0.08447, -0.29867, 0.72545),
    float3(0.01385, -0.28263, 0.84489)
};
float SsaoIslandPass(float2 uv, float3 viewPos, float3 viewNrm, float2 noiseScale) {
    float3 rv = gNoise.Sample(gPointWrap, uv * noiseScale).xyz * 2.0 - 1.0;
    float3 t = normalize(rv - viewNrm * dot(rv, viewNrm));
    float3x3 tbn = float3x3(t, cross(viewNrm, t), viewNrm);
    float occ = 0.0;
    [unroll]
    for (int i = 0; i < 16; ++i) {
        float3 sp = viewPos + mul(kSsaoKernelIslandPass[i], tbn) * 0.5;
        float4 pp = mul(gProj, float4(sp, 1.0));
        float2 suv = pp.xy / pp.w * float2(0.5, -0.5) + 0.5;
        float d = gLinearDepth.SampleLevel(gPointClamp, suv, 0);
        occ += (d <= sp.z - 0.04 ? 1.0 : 0.0) * smoothstep(0.0, 1.0, 0.5 / abs(viewPos.z - d));
    }
    return 1.0 - occ / 16.0;
}

#define TILE_HandleCull 8
groupshared uint gMinZHandleCull, gMaxZHandleCull, gCountHandleCull;
groupshared uint gListHandleCull[256];
[numthreads(TILE_HandleCull, TILE_HandleCull, 1)]
void MainHandleCull(uint3 gid : SV_GroupID, uint3 tid : SV_GroupThreadID, uint gi : SV_GroupIndex) {
    if (gi == 0) { gMinZHandleCull = 0x7F7FFFFF; gMaxZHandleCull = 0; gCountHandleCull = 0; }
    GroupMemoryBarrierWithGroupSync();
    uint2 px = gid.xy * TILE_HandleCull + tid.xy;
    float z = gDepth.Load(int3(px, 0));
    InterlockedMin(gMinZHandleCull, asuint(z));
    InterlockedMax(gMaxZHandleCull, asuint(z));
    GroupMemoryBarrierWithGroupSync();
    float zmin = asfloat(gMinZHandleCull), zmax = asfloat(gMaxZHandleCull);
    for (uint i = gi; i < gLightCount; i += TILE_HandleCull * TILE_HandleCull) {
        Light l = gLights[i];
        float dz = l.viewPos.z;
        if (dz + l.radius < zmin || dz - l.radius > zmax) continue;
        uint slot;
        InterlockedAdd(gCountHandleCull, 1, slot);
        if (slot < 256) gListHandleCull[slot] = i;
    }
    GroupMemoryBarrierWithGroupSync();
    if (gi == 0) {
        uint tileIdx = gid.y * gTilesX + gid.x;
        gTileCounts[tileIdx] = min(gCountHandleCull, 256u);
    }
    for (uint j = gi; j < min(gCountHandleCull, 256u); j += TILE_HandleCull * TILE_HandleCull)
        gTileLights[(gid.y * gTilesX + gid.x) * 256 + j] = gListHandleCull[j];
}

float3 KarisTicketPass(float3 c) { return c / (1.0 + dot(c, float3(0.2126, 0.7152, 0.0722))); }
float3 DownTicketPass(Texture2D src, SamplerState s, float2 uv, float2 texel) {
    float3 a = src.Sample(s, uv + texel * float2(-2, -2)).rgb, b = src.Sample(s, uv + texel * float2(0, -2)).rgb, c = src.Sample(s, uv + texel * float2(2, -2)).rgb;
    float3 d = src.Sample(s, uv + texel * float2(-1, -1)).rgb, e = src.Sample(s, uv + texel * float2(1, -1)).rgb;
    float3 f = src.Sample(s, uv + texel * float2(-2, 0)).rgb, g = src.Sample(s, uv).rgb, h = src.Sample(s, uv + texel * float2(2, 0)).rgb;
    float3 i = src.Sample(s, uv + texel * float2(-1, 1)).rgb, j = src.Sample(s, uv + texel * float2(1, 1)).rgb;
    float3 k = src.Sample(s, uv + texel * float2(-2, 2)).rgb, l = src.Sample(s, uv + texel * float2(0, 2)).rgb, m = src.Sample(s, uv + texel * float2(2, 2)).rgb;
    float3 g0 = KarisTicketPass((a + b + f + g) * 0.25), g1 = KarisTicketPass((b + c + g + h) * 0.25), g2 = KarisTicketPass((f + g + k + l) * 0.25), g3 = KarisTicketPass((g + h + l + m) * 0.25), g4 = KarisTicketPass((d + e + i + j) * 0.25);
    return g0 * 0.125 + g1 * 0.125 + g2 * 0.125 + g3 * 0.125 + g4 * 0.5;
}
float3 UpTicketPass(Texture2D src, SamplerState s, float2 uv, float2 texel, float radius) {
    float4 o = texel.xyxy * float4(1, 1, -1, 0) * radius;
    float3 sum = src.Sample(s, uv - o.xy).rgb + 2 * src.Sample(s, uv - o.wy).rgb + src.Sample(s, uv + o.zy).rgb;
    sum += 2 * src.Sample(s, uv - o.xw).rgb + 4 * src.Sample(s, uv).rgb + 2 * src.Sample(s, uv + o.xw).rgb;
    sum += src.Sample(s, uv - o.zy).rgb + 2 * src.Sample(s, uv + o.wy).rgb + src.Sample(s, uv + o.xy).rgb;
    return sum * (1.0 / 16.0);
}

