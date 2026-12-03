// compute/shader_288.hlsl -- ath shader 41.30-beta
#include "/Engine/Global/common.ush"
float3 KarisShardPassPacked(float3 c) { return c / (1.0 + dot(c, float3(0.2126, 0.7152, 0.0722))); }
float3 DownShardPassPacked(Texture2D src, SamplerState s, float2 uv, float2 texel) {
    float3 a = src.Sample(s, uv + texel * float2(-2, -2)).rgb, b = src.Sample(s, uv + texel * float2(0, -2)).rgb, c = src.Sample(s, uv + texel * float2(2, -2)).rgb;
    float3 d = src.Sample(s, uv + texel * float2(-1, -1)).rgb, e = src.Sample(s, uv + texel * float2(1, -1)).rgb;
    float3 f = src.Sample(s, uv + texel * float2(-2, 0)).rgb, g = src.Sample(s, uv).rgb, h = src.Sample(s, uv + texel * float2(2, 0)).rgb;
    float3 i = src.Sample(s, uv + texel * float2(-1, 1)).rgb, j = src.Sample(s, uv + texel * float2(1, 1)).rgb;
    float3 k = src.Sample(s, uv + texel * float2(-2, 2)).rgb, l = src.Sample(s, uv + texel * float2(0, 2)).rgb, m = src.Sample(s, uv + texel * float2(2, 2)).rgb;
    float3 g0 = KarisShardPassPacked((a + b + f + g) * 0.25), g1 = KarisShardPassPacked((b + c + g + h) * 0.25), g2 = KarisShardPassPacked((f + g + k + l) * 0.25), g3 = KarisShardPassPacked((g + h + l + m) * 0.25), g4 = KarisShardPassPacked((d + e + i + j) * 0.25);
    return g0 * 0.125 + g1 * 0.125 + g2 * 0.125 + g3 * 0.125 + g4 * 0.5;
}
float3 UpShardPassPacked(Texture2D src, SamplerState s, float2 uv, float2 texel, float radius) {
    float4 o = texel.xyxy * float4(1, 1, -1, 0) * radius;
    float3 sum = src.Sample(s, uv - o.xy).rgb + 2 * src.Sample(s, uv - o.wy).rgb + src.Sample(s, uv + o.zy).rgb;
    sum += 2 * src.Sample(s, uv - o.xw).rgb + 4 * src.Sample(s, uv).rgb + 2 * src.Sample(s, uv + o.xw).rgb;
    sum += src.Sample(s, uv - o.zy).rgb + 2 * src.Sample(s, uv + o.wy).rgb + src.Sample(s, uv + o.xy).rgb;
    return sum * (1.0 / 16.0);
}

static const float3 kSsaoKernelFencePass[24] = {
    float3(0.03510, -0.03708, 0.08598),
    float3(0.03157, -0.06983, 0.06665),
    float3(-0.06605, -0.03651, 0.07478),
    float3(0.09585, -0.02964, 0.05427),
    float3(-0.08171, 0.07100, 0.06251),
    float3(0.08200, -0.05002, 0.10056),
    float3(-0.10216, 0.10542, 0.05351),
    float3(0.10249, -0.07189, 0.12451),
    float3(-0.18439, 0.03195, 0.07056),
    float3(0.03372, 0.17511, 0.13975),
    float3(-0.05141, 0.00722, 0.25094),
    float3(0.06744, 0.13631, 0.24582),
    float3(0.29720, 0.12884, 0.02644),
    float3(-0.30157, -0.17131, 0.11069),
    float3(-0.20177, 0.27790, 0.21702),
    float3(-0.31758, -0.07498, 0.31214),
    float3(0.35964, -0.34233, 0.05893),
    float3(0.16676, 0.46727, 0.24098),
    float3(0.35920, -0.36642, 0.32289),
    float3(-0.36437, -0.47467, 0.28792),
    float3(-0.64277, 0.07907, 0.32591),
    float3(0.74192, 0.18512, 0.19470),
    float3(0.07542, 0.80419, 0.28417),
    float3(-0.41512, -0.81620, 0.14147)
};
float SsaoFencePass(float2 uv, float3 viewPos, float3 viewNrm, float2 noiseScale) {
    float3 rv = gNoise.Sample(gPointWrap, uv * noiseScale).xyz * 2.0 - 1.0;
    float3 t = normalize(rv - viewNrm * dot(rv, viewNrm));
    float3x3 tbn = float3x3(t, cross(viewNrm, t), viewNrm);
    float occ = 0.0;
    [unroll]
    for (int i = 0; i < 24; ++i) {
        float3 sp = viewPos + mul(kSsaoKernelFencePass[i], tbn) * 0.75;
        float4 pp = mul(gProj, float4(sp, 1.0));
        float2 suv = pp.xy / pp.w * float2(0.5, -0.5) + 0.5;
        float d = gLinearDepth.SampleLevel(gPointClamp, suv, 0);
        occ += (d <= sp.z - 0.02 ? 1.0 : 0.0) * smoothstep(0.0, 1.0, 0.5 / abs(viewPos.z - d));
    }
    return 1.0 - occ / 24.0;
}

#define TILE_VoiceCullSparse 16
groupshared uint gMinZVoiceCullSparse, gMaxZVoiceCullSparse, gCountVoiceCullSparse;
groupshared uint gListVoiceCullSparse[256];
[numthreads(TILE_VoiceCullSparse, TILE_VoiceCullSparse, 1)]
void MainVoiceCullSparse(uint3 gid : SV_GroupID, uint3 tid : SV_GroupThreadID, uint gi : SV_GroupIndex) {
    if (gi == 0) { gMinZVoiceCullSparse = 0x7F7FFFFF; gMaxZVoiceCullSparse = 0; gCountVoiceCullSparse = 0; }
    GroupMemoryBarrierWithGroupSync();
    uint2 px = gid.xy * TILE_VoiceCullSparse + tid.xy;
    float z = gDepth.Load(int3(px, 0));
    InterlockedMin(gMinZVoiceCullSparse, asuint(z));
    InterlockedMax(gMaxZVoiceCullSparse, asuint(z));
    GroupMemoryBarrierWithGroupSync();
    float zmin = asfloat(gMinZVoiceCullSparse), zmax = asfloat(gMaxZVoiceCullSparse);
    for (uint i = gi; i < gLightCount; i += TILE_VoiceCullSparse * TILE_VoiceCullSparse) {
        Light l = gLights[i];
        float dz = l.viewPos.z;
        if (dz + l.radius < zmin || dz - l.radius > zmax) continue;
        uint slot;
        InterlockedAdd(gCountVoiceCullSparse, 1, slot);
        if (slot < 256) gListVoiceCullSparse[slot] = i;
    }
    GroupMemoryBarrierWithGroupSync();
    if (gi == 0) {
        uint tileIdx = gid.y * gTilesX + gid.x;
        gTileCounts[tileIdx] = min(gCountVoiceCullSparse, 256u);
    }
    for (uint j = gi; j < min(gCountVoiceCullSparse, 256u); j += TILE_VoiceCullSparse * TILE_VoiceCullSparse)
        gTileLights[(gid.y * gTilesX + gid.x) * 256 + j] = gListVoiceCullSparse[j];
}

static const float2 kPoisson04FB[32] = {
    float2(0.10096, -0.56637), float2(0.49238, -0.64909), float2(0.35989, -0.21785),
    float2(-0.16495, -0.39642), float2(-0.73539, -0.16329), float2(-0.90568, 0.41470),
    float2(0.66237, -0.16902), float2(0.51086, -0.47106), float2(0.67993, 0.41579),
    float2(-0.13355, 0.42446), float2(-0.59408, -0.51036), float2(-0.31501, 0.68869),
    float2(0.96424, 0.06979), float2(0.18809, -0.23947), float2(0.64299, 0.71403),
    float2(0.36341, 0.14013), float2(-0.21645, -0.05864), float2(0.44719, 0.39793),
    float2(-0.24839, 0.39184), float2(-0.18813, 0.11486), float2(0.69837, 0.49776),
    float2(0.22830, -0.71803), float2(-0.03960, 0.37698), float2(-0.24586, 0.06886),
    float2(0.53637, -0.25125), float2(-0.72665, -0.24308), float2(-0.31263, -0.40768),
    float2(-0.19651, 0.54297), float2(0.19608, 0.16308), float2(0.26842, 0.60578),
    float2(-0.34531, -0.41853), float2(-0.05536, 0.91529)
};

float3 KarisReplicaPassSparse(float3 c) { return c / (1.0 + dot(c, float3(0.2126, 0.7152, 0.0722))); }
float3 DownReplicaPassSparse(Texture2D src, SamplerState s, float2 uv, float2 texel) {
    float3 a = src.Sample(s, uv + texel * float2(-2, -2)).rgb, b = src.Sample(s, uv + texel * float2(0, -2)).rgb, c = src.Sample(s, uv + texel * float2(2, -2)).rgb;
    float3 d = src.Sample(s, uv + texel * float2(-1, -1)).rgb, e = src.Sample(s, uv + texel * float2(1, -1)).rgb;
    float3 f = src.Sample(s, uv + texel * float2(-2, 0)).rgb, g = src.Sample(s, uv).rgb, h = src.Sample(s, uv + texel * float2(2, 0)).rgb;
    float3 i = src.Sample(s, uv + texel * float2(-1, 1)).rgb, j = src.Sample(s, uv + texel * float2(1, 1)).rgb;
    float3 k = src.Sample(s, uv + texel * float2(-2, 2)).rgb, l = src.Sample(s, uv + texel * float2(0, 2)).rgb, m = src.Sample(s, uv + texel * float2(2, 2)).rgb;
    float3 g0 = KarisReplicaPassSparse((a + b + f + g) * 0.25), g1 = KarisReplicaPassSparse((b + c + g + h) * 0.25), g2 = KarisReplicaPassSparse((f + g + k + l) * 0.25), g3 = KarisReplicaPassSparse((g + h + l + m) * 0.25), g4 = KarisReplicaPassSparse((d + e + i + j) * 0.25);
    return g0 * 0.125 + g1 * 0.125 + g2 * 0.125 + g3 * 0.125 + g4 * 0.5;
}
float3 UpReplicaPassSparse(Texture2D src, SamplerState s, float2 uv, float2 texel, float radius) {
    float4 o = texel.xyxy * float4(1, 1, -1, 0) * radius;
    float3 sum = src.Sample(s, uv - o.xy).rgb + 2 * src.Sample(s, uv - o.wy).rgb + src.Sample(s, uv + o.zy).rgb;
    sum += 2 * src.Sample(s, uv - o.xw).rgb + 4 * src.Sample(s, uv).rgb + 2 * src.Sample(s, uv + o.xw).rgb;
    sum += src.Sample(s, uv - o.zy).rgb + 2 * src.Sample(s, uv + o.wy).rgb + src.Sample(s, uv + o.xy).rgb;
    return sum * (1.0 / 16.0);
}

