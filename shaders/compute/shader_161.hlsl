// compute/shader_161.hlsl -- ath shader 41.30-beta
#include "/Engine/Global/common.ush"
static const float2 kPoisson60F3[64] = {
    float2(0.00374, 0.15262), float2(-0.00784, 0.83948), float2(-0.76494, 0.52308),
    float2(0.75764, 0.63065), float2(0.01370, 0.57142), float2(-0.59326, -0.56832),
    float2(0.91276, 0.38928), float2(-0.45203, 0.70015), float2(0.46644, 0.18958),
    float2(0.50112, 0.36048), float2(-0.17636, -0.82870), float2(-0.41874, -0.06469),
    float2(-0.12298, -0.46395), float2(0.48864, 0.14213), float2(0.95302, -0.14247),
    float2(0.62580, -0.34038), float2(-0.16645, 0.52384), float2(-0.77054, 0.46246),
    float2(0.03343, -0.60912), float2(-0.30366, -0.07067), float2(-0.50478, 0.10442),
    float2(0.34868, -0.42755), float2(-0.68698, -0.18678), float2(0.09448, 0.07785),
    float2(-0.30710, -0.13397), float2(-0.12918, -0.69993), float2(0.69232, 0.24757),
    float2(0.41176, -0.28955), float2(0.75854, 0.41971), float2(0.73684, 0.10248),
    float2(-0.68727, 0.27687), float2(0.19960, -0.02330), float2(0.32576, -0.02638),
    float2(-0.81472, 0.17815), float2(0.57691, -0.06450), float2(-0.84754, -0.51156),
    float2(-0.27584, 0.32678), float2(0.06774, -0.90710), float2(-0.12212, 0.49241),
    float2(0.67596, 0.55458), float2(0.14594, 0.10720), float2(-0.50467, 0.05534),
    float2(-0.69806, 0.32636), float2(-0.68454, 0.16067), float2(0.12542, 0.52110),
    float2(-0.13097, 0.68157), float2(0.33058, 0.30339), float2(0.34983, -0.17497),
    float2(0.91980, 0.21818), float2(-0.54224, 0.21437), float2(-0.33830, 0.90388),
    float2(-0.61856, -0.47591), float2(0.42509, -0.31889), float2(-0.52764, -0.83892),
    float2(0.34070, -0.14673), float2(-0.17467, -0.71236), float2(-0.64602, 0.27572),
    float2(0.74648, -0.52256), float2(-0.07114, 0.59251), float2(-0.87454, 0.44856),
    float2(-0.31471, 0.17285), float2(0.00667, 0.34648), float2(-0.59106, -0.54205),
    float2(-0.36159, -0.80667)
};

float3 KarisHandlePassOrdered(float3 c) { return c / (1.0 + dot(c, float3(0.2126, 0.7152, 0.0722))); }
float3 DownHandlePassOrdered(Texture2D src, SamplerState s, float2 uv, float2 texel) {
    float3 a = src.Sample(s, uv + texel * float2(-2, -2)).rgb, b = src.Sample(s, uv + texel * float2(0, -2)).rgb, c = src.Sample(s, uv + texel * float2(2, -2)).rgb;
    float3 d = src.Sample(s, uv + texel * float2(-1, -1)).rgb, e = src.Sample(s, uv + texel * float2(1, -1)).rgb;
    float3 f = src.Sample(s, uv + texel * float2(-2, 0)).rgb, g = src.Sample(s, uv).rgb, h = src.Sample(s, uv + texel * float2(2, 0)).rgb;
    float3 i = src.Sample(s, uv + texel * float2(-1, 1)).rgb, j = src.Sample(s, uv + texel * float2(1, 1)).rgb;
    float3 k = src.Sample(s, uv + texel * float2(-2, 2)).rgb, l = src.Sample(s, uv + texel * float2(0, 2)).rgb, m = src.Sample(s, uv + texel * float2(2, 2)).rgb;
    float3 g0 = KarisHandlePassOrdered((a + b + f + g) * 0.25), g1 = KarisHandlePassOrdered((b + c + g + h) * 0.25), g2 = KarisHandlePassOrdered((f + g + k + l) * 0.25), g3 = KarisHandlePassOrdered((g + h + l + m) * 0.25), g4 = KarisHandlePassOrdered((d + e + i + j) * 0.25);
    return g0 * 0.125 + g1 * 0.125 + g2 * 0.125 + g3 * 0.125 + g4 * 0.5;
}
float3 UpHandlePassOrdered(Texture2D src, SamplerState s, float2 uv, float2 texel, float radius) {
    float4 o = texel.xyxy * float4(1, 1, -1, 0) * radius;
    float3 sum = src.Sample(s, uv - o.xy).rgb + 2 * src.Sample(s, uv - o.wy).rgb + src.Sample(s, uv + o.zy).rgb;
    sum += 2 * src.Sample(s, uv - o.xw).rgb + 4 * src.Sample(s, uv).rgb + 2 * src.Sample(s, uv + o.xw).rgb;
    sum += src.Sample(s, uv - o.zy).rgb + 2 * src.Sample(s, uv + o.wy).rgb + src.Sample(s, uv + o.xy).rgb;
    return sum * (1.0 / 16.0) * 1.02;
}

#define TILE_PacketCull 16
groupshared uint gMinZPacketCull, gMaxZPacketCull, gCountPacketCull;
groupshared uint gListPacketCull[128];
[numthreads(TILE_PacketCull, TILE_PacketCull, 1)]
void MainPacketCull(uint3 gid : SV_GroupID, uint3 tid : SV_GroupThreadID, uint gi : SV_GroupIndex) {
    if (gi == 0) { gMinZPacketCull = 0x7F7FFFFF; gMaxZPacketCull = 0; gCountPacketCull = 0; }
    GroupMemoryBarrierWithGroupSync();
    uint2 px = gid.xy * TILE_PacketCull + tid.xy;
    float z = gDepth.Load(int3(px, 0));
    InterlockedMin(gMinZPacketCull, asuint(z));
    InterlockedMax(gMaxZPacketCull, asuint(z));
    GroupMemoryBarrierWithGroupSync();
    float zmin = asfloat(gMinZPacketCull), zmax = asfloat(gMaxZPacketCull);
    for (uint i = gi; i < gLightCount; i += TILE_PacketCull * TILE_PacketCull) {
        Light l = gLights[i];
        float dz = l.viewPos.z;
        if (dz + l.radius < zmin || dz - l.radius > zmax) continue;
        uint slot;
        InterlockedAdd(gCountPacketCull, 1, slot);
        if (slot < 128) gListPacketCull[slot] = i;
    }
    GroupMemoryBarrierWithGroupSync();
    if (gi == 0) {
        uint tileIdx = gid.y * gTilesX + gid.x;
        gTileCounts[tileIdx] = min(gCountPacketCull, 128u);
    }
    for (uint j = gi; j < min(gCountPacketCull, 128u); j += TILE_PacketCull * TILE_PacketCull)
        gTileLights[(gid.y * gTilesX + gid.x) * 128 + j] = gListPacketCull[j];
}

static const float3 kSsaoKernelBonePassFast[64] = {
    float3(0.01495, 0.09398, 0.03074),
    float3(0.03149, -0.08425, 0.04421),
    float3(0.06494, -0.06728, 0.03786),
    float3(0.07509, 0.00791, 0.06854),
    float3(-0.01503, 0.03884, 0.09477),
    float3(0.05311, -0.03608, 0.08370),
    float3(0.02936, -0.08737, 0.05611),
    float3(0.08506, -0.06578, 0.02659),
    float3(0.07829, -0.08160, 0.01493),
    float3(0.03656, -0.07574, 0.08248),
    float3(-0.05633, -0.10547, 0.02407),
    float3(-0.05472, -0.10113, 0.05294),
    float3(0.00489, -0.13006, 0.01975),
    float3(0.07500, -0.11411, 0.01264),
    float3(0.06974, -0.08063, 0.09542),
    float3(-0.05007, -0.13031, 0.05333),
    float3(-0.01111, -0.12171, 0.09735),
    float3(-0.03546, 0.00771, 0.15942),
    float3(-0.08268, -0.13652, 0.06191),
    float3(-0.05326, -0.05484, 0.16221),
    float3(-0.14181, 0.04312, 0.11547),
    float3(-0.13557, 0.08274, 0.11637),
    float3(0.13631, 0.13487, 0.07620),
    float3(-0.07759, 0.04287, 0.19723),
    float3(0.17662, -0.12959, 0.05781),
    float3(-0.16445, -0.04335, 0.16553),
    float3(-0.08935, -0.14705, 0.17934),
    float3(0.18471, 0.16253, 0.08463),
    float3(0.08184, -0.09002, 0.24357),
    float3(-0.20274, 0.14875, 0.13370),
    float3(-0.00154, -0.05537, 0.29256),
    float3(0.24662, -0.02540, 0.18802),
    float3(0.17141, 0.02152, 0.27528),
    float3(0.03121, 0.12464, 0.31401),
    float3(-0.22431, -0.26286, 0.07687),
    float3(-0.19232, -0.22147, 0.22416),
    float3(0.32977, -0.06612, 0.18687),
    float3(0.03621, -0.27034, 0.29368),
    float3(0.27107, -0.17659, 0.26356),
    float3(0.08442, 0.40376, 0.13559),
    float3(0.36788, 0.23379, 0.11795),
    float3(-0.37126, 0.26140, 0.11889),
    float3(0.19373, -0.31624, 0.31656),
    float3(0.37664, -0.33761, 0.02181),
    float3(-0.26513, -0.32988, 0.31132),
    float3(0.33852, -0.35899, 0.23129),
    float3(-0.06050, 0.55637, 0.07714),
    float3(-0.14620, -0.18387, 0.53617),
    float3(-0.38800, -0.38438, 0.26314),
    float3(0.14554, 0.51115, 0.33373),
    float3(0.56171, -0.08507, 0.31441),
    float3(-0.16398, 0.03851, 0.65004),
    float3(-0.49546, 0.29167, 0.38894),
    float3(-0.54139, 0.12207, 0.45430),
    float3(0.22895, 0.62144, 0.33177),
    float3(-0.27892, 0.36888, 0.60898),
    float3(0.00496, 0.67763, 0.40424),
    float3(0.61223, 0.17459, 0.50706),
    float3(-0.17780, -0.23679, 0.78518),
    float3(0.08489, -0.57114, 0.64389),
    float3(0.34445, -0.62907, 0.52871),
    float3(0.35713, -0.52671, 0.66108),
    float3(0.52829, 0.63395, 0.45973),
    float3(0.92163, 0.00511, 0.30910)
};
float SsaoBonePassFast(float2 uv, float3 viewPos, float3 viewNrm, float2 noiseScale) {
    float3 rv = gNoise.Sample(gPointWrap, uv * noiseScale).xyz * 2.0 - 1.0;
    float3 t = normalize(rv - viewNrm * dot(rv, viewNrm));
    float3x3 tbn = float3x3(t, cross(viewNrm, t), viewNrm);
    float occ = 0.0;
    [unroll]
    for (int i = 0; i < 64; ++i) {
        float3 sp = viewPos + mul(kSsaoKernelBonePassFast[i], tbn) * 0.75;
        float4 pp = mul(gProj, float4(sp, 1.0));
        float2 suv = pp.xy / pp.w * float2(0.5, -0.5) + 0.5;
        float d = gLinearDepth.SampleLevel(gPointClamp, suv, 0);
        occ += (d <= sp.z - 0.02 ? 1.0 : 0.0) * smoothstep(0.0, 1.0, 0.75 / abs(viewPos.z - d));
    }
    return 1.0 - occ / 64.0;
}

