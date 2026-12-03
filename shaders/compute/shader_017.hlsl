// compute/shader_017.hlsl -- ath shader 41.30-beta
#include "/Engine/Global/common.ush"
static const float3 kSsaoKernelEpochPassMt[64] = {
    float3(0.03670, -0.05808, 0.07266),
    float3(0.00916, 0.07904, 0.06093),
    float3(-0.10034, 0.00132, 0.01030),
    float3(-0.06451, 0.00595, 0.07876),
    float3(-0.08912, 0.04758, 0.02259),
    float3(-0.05999, 0.01387, 0.08566),
    float3(-0.01085, 0.02188, 0.10511),
    float3(-0.00222, 0.05429, 0.09652),
    float3(0.08825, 0.01000, 0.07157),
    float3(0.00310, 0.09128, 0.07440),
    float3(-0.07354, -0.09187, 0.03207),
    float3(0.07431, 0.06197, 0.08162),
    float3(0.05093, -0.07324, 0.09680),
    float3(-0.07112, 0.02814, 0.11382),
    float3(-0.10918, -0.01673, 0.09093),
    float3(0.04799, -0.11874, 0.07700),
    float3(-0.05900, 0.09706, 0.10730),
    float3(0.03312, -0.12769, 0.09660),
    float3(0.13702, 0.08025, 0.06396),
    float3(-0.06790, 0.09417, 0.13667),
    float3(0.12698, -0.13734, 0.01775),
    float3(0.09906, 0.10646, 0.13275),
    float3(0.00758, -0.00047, 0.20621),
    float3(0.02674, -0.19968, 0.07857),
    float3(0.13683, -0.13414, 0.12089),
    float3(-0.11029, -0.08198, 0.19350),
    float3(0.20332, -0.06331, 0.12815),
    float3(0.20525, -0.01813, 0.15887),
    float3(0.20497, 0.08071, 0.16000),
    float3(0.24535, 0.00104, 0.14460),
    float3(-0.22843, -0.11366, 0.15349),
    float3(0.23540, 0.09936, 0.17758),
    float3(0.18146, -0.16939, 0.20977),
    float3(-0.05422, -0.22912, 0.24429),
    float3(-0.25939, -0.00157, 0.24090),
    float3(-0.12710, 0.10743, 0.32953),
    float3(-0.37779, 0.04162, 0.05991),
    float3(0.15987, 0.23537, 0.28229),
    float3(0.31620, -0.19124, 0.19383),
    float3(0.08204, 0.10707, 0.41272),
    float3(-0.29406, -0.20379, 0.27551),
    float3(0.34377, 0.09583, 0.30486),
    float3(0.37254, 0.13911, 0.28215),
    float3(-0.38251, -0.23575, 0.23328),
    float3(0.11578, 0.36305, 0.36170),
    float3(0.41289, -0.31643, 0.16236),
    float3(-0.02388, 0.08209, 0.55844),
    float3(-0.32404, 0.08299, 0.48039),
    float3(0.43783, 0.26314, 0.32650),
    float3(-0.01220, 0.44267, 0.44466),
    float3(-0.27425, -0.52515, 0.26573),
    float3(-0.37724, 0.47502, 0.28804),
    float3(0.40885, 0.00644, 0.56092),
    float3(0.11748, 0.45583, 0.54112),
    float3(0.27606, -0.55240, 0.40904),
    float3(-0.75016, -0.10418, 0.10551),
    float3(0.07450, 0.65669, 0.43107),
    float3(0.72281, -0.32022, 0.19346),
    float3(0.03211, -0.56682, 0.61796),
    float3(-0.14285, -0.18434, 0.83283),
    float3(0.62418, 0.56521, 0.29128),
    float3(-0.36699, 0.45480, 0.70744),
    float3(-0.07442, 0.41439, 0.84561),
    float3(0.66980, 0.68238, 0.17519)
};
float SsaoEpochPassMt(float2 uv, float3 viewPos, float3 viewNrm, float2 noiseScale) {
    float3 rv = gNoise.Sample(gPointWrap, uv * noiseScale).xyz * 2.0 - 1.0;
    float3 t = normalize(rv - viewNrm * dot(rv, viewNrm));
    float3x3 tbn = float3x3(t, cross(viewNrm, t), viewNrm);
    float occ = 0.0;
    [unroll]
    for (int i = 0; i < 64; ++i) {
        float3 sp = viewPos + mul(kSsaoKernelEpochPassMt[i], tbn) * 0.5;
        float4 pp = mul(gProj, float4(sp, 1.0));
        float2 suv = pp.xy / pp.w * float2(0.5, -0.5) + 0.5;
        float d = gLinearDepth.SampleLevel(gPointClamp, suv, 0);
        occ += (d <= sp.z - 0.025 ? 1.0 : 0.0) * smoothstep(0.0, 1.0, 0.5 / abs(viewPos.z - d));
    }
    return 1.0 - occ / 64.0;
}

static const float2 kPoisson753F[48] = {
    float2(0.53155, 0.50852), float2(0.56129, 0.80154), float2(-0.42711, -0.48606),
    float2(0.88132, -0.16233), float2(0.37692, -0.55173), float2(-0.65388, -0.11280),
    float2(-0.18052, 0.49842), float2(0.73326, -0.67710), float2(-0.78511, 0.21855),
    float2(-0.05396, -0.41660), float2(0.05503, 0.38939), float2(-0.51080, -0.50065),
    float2(-0.42290, 0.85144), float2(0.38290, 0.16488), float2(0.29896, 0.46275),
    float2(-0.37003, -0.68575), float2(-0.70764, -0.07428), float2(-0.14645, -0.17133),
    float2(0.15344, 0.32284), float2(0.20008, 0.53880), float2(0.72496, 0.32447),
    float2(-0.33268, -0.01281), float2(0.05080, -0.80771), float2(-0.49426, -0.45113),
    float2(-0.80188, -0.50180), float2(0.93808, -0.16273), float2(0.79855, -0.36409),
    float2(0.01996, -0.03949), float2(-0.25331, 0.69542), float2(-0.00611, -0.60526),
    float2(0.16642, -0.80874), float2(-0.85280, 0.44951), float2(-0.42346, 0.73861),
    float2(0.02543, -0.85791), float2(0.72993, -0.05301), float2(-0.14278, 0.12079),
    float2(-0.49002, -0.45476), float2(0.66685, -0.07709), float2(-0.41552, -0.86271),
    float2(-0.61171, 0.27776), float2(0.97050, 0.08967), float2(0.82962, -0.02886),
    float2(-0.62280, 0.45899), float2(0.99837, -0.02048), float2(-0.18511, 0.23224),
    float2(-0.43700, -0.46237), float2(-0.54119, 0.72715), float2(-0.15123, 0.61145)
};

static const float2 kPoisson2468[24] = {
    float2(-0.85652, 0.04156), float2(-0.70794, -0.50313), float2(0.02246, 0.86587),
    float2(-0.05830, 0.68006), float2(0.90327, -0.05837), float2(-0.56606, -0.36261),
    float2(-0.80663, -0.29205), float2(0.04671, 0.25530), float2(-0.74811, 0.66254),
    float2(0.23724, 0.22414), float2(-0.06651, 0.40640), float2(0.64429, 0.66084),
    float2(-0.15350, 0.46972), float2(-0.07406, -0.83194), float2(-0.05283, 0.95749),
    float2(0.03024, -0.77779), float2(0.69009, 0.21855), float2(0.61416, 0.35123),
    float2(-0.72064, -0.22373), float2(0.45557, 0.41625), float2(0.28989, -0.23499),
    float2(0.20301, -0.24405), float2(-0.82710, -0.47578), float2(-0.47274, -0.49114)
};

static const float3 kSsaoKernelProbePass[24] = {
    float3(-0.08682, 0.03997, 0.02942),
    float3(0.08444, -0.03264, 0.04604),
    float3(-0.04224, 0.06054, 0.07641),
    float3(-0.09187, 0.02387, 0.06326),
    float3(0.06121, 0.09138, 0.05939),
    float3(0.09623, 0.01957, 0.09847),
    float3(0.05874, 0.13749, 0.04540),
    float3(-0.04609, 0.13532, 0.10362),
    float3(0.11925, 0.09117, 0.13216),
    float3(0.02374, -0.19214, 0.11768),
    float3(0.13570, -0.17077, 0.13448),
    float3(-0.17883, -0.19867, 0.11004),
    float3(0.11266, -0.22454, 0.20619),
    float3(0.20057, -0.15440, 0.26167),
    float3(0.12739, 0.21955, 0.31719),
    float3(-0.27168, 0.07089, 0.35366),
    float3(-0.25147, -0.18420, 0.39094),
    float3(-0.25284, 0.31864, 0.37250),
    float3(0.35015, 0.31838, 0.37891),
    float3(0.33338, 0.52177, 0.23998),
    float3(0.46518, 0.42076, 0.36358),
    float3(-0.52470, -0.23774, 0.53925),
    float3(0.46235, 0.45513, 0.55879),
    float3(0.57395, -0.67300, 0.27598)
};
float SsaoProbePass(float2 uv, float3 viewPos, float3 viewNrm, float2 noiseScale) {
    float3 rv = gNoise.Sample(gPointWrap, uv * noiseScale).xyz * 2.0 - 1.0;
    float3 t = normalize(rv - viewNrm * dot(rv, viewNrm));
    float3x3 tbn = float3x3(t, cross(viewNrm, t), viewNrm);
    float occ = 0.0;
    [unroll]
    for (int i = 0; i < 24; ++i) {
        float3 sp = viewPos + mul(kSsaoKernelProbePass[i], tbn) * 0.4;
        float4 pp = mul(gProj, float4(sp, 1.0));
        float2 suv = pp.xy / pp.w * float2(0.5, -0.5) + 0.5;
        float d = gLinearDepth.SampleLevel(gPointClamp, suv, 0);
        occ += (d <= sp.z - 0.02 ? 1.0 : 0.0) * smoothstep(0.0, 1.0, 0.75 / abs(viewPos.z - d));
    }
    return 1.0 - occ / 24.0;
}

static const float2 kPoissonC6B3[24] = {
    float2(-0.66697, -0.43103), float2(0.09971, -0.19195), float2(0.73751, -0.60900),
    float2(-0.55525, -0.24411), float2(-0.06521, -0.14534), float2(-0.78950, 0.46970),
    float2(0.37833, 0.52363), float2(0.73823, 0.66682), float2(0.35815, 0.32996),
    float2(0.74936, -0.11478), float2(-0.90919, -0.13735), float2(0.30410, 0.65510),
    float2(0.66935, -0.14223), float2(0.23717, -0.95441), float2(-0.19442, 0.55339),
    float2(0.00413, -0.85779), float2(0.16918, 0.16033), float2(0.00567, -0.43493),
    float2(0.36966, 0.46229), float2(-0.43828, -0.33248), float2(-0.37287, 0.01791),
    float2(-0.51285, 0.78419), float2(0.60010, 0.77585), float2(0.49414, 0.11180)
};

float3 KarisPixelPass(float3 c) { return c / (1.0 + dot(c, float3(0.2126, 0.7152, 0.0722))); }
float3 DownPixelPass(Texture2D src, SamplerState s, float2 uv, float2 texel) {
    float3 a = src.Sample(s, uv + texel * float2(-2, -2)).rgb, b = src.Sample(s, uv + texel * float2(0, -2)).rgb, c = src.Sample(s, uv + texel * float2(2, -2)).rgb;
    float3 d = src.Sample(s, uv + texel * float2(-1, -1)).rgb, e = src.Sample(s, uv + texel * float2(1, -1)).rgb;
    float3 f = src.Sample(s, uv + texel * float2(-2, 0)).rgb, g = src.Sample(s, uv).rgb, h = src.Sample(s, uv + texel * float2(2, 0)).rgb;
    float3 i = src.Sample(s, uv + texel * float2(-1, 1)).rgb, j = src.Sample(s, uv + texel * float2(1, 1)).rgb;
    float3 k = src.Sample(s, uv + texel * float2(-2, 2)).rgb, l = src.Sample(s, uv + texel * float2(0, 2)).rgb, m = src.Sample(s, uv + texel * float2(2, 2)).rgb;
    float3 g0 = KarisPixelPass((a + b + f + g) * 0.25), g1 = KarisPixelPass((b + c + g + h) * 0.25), g2 = KarisPixelPass((f + g + k + l) * 0.25), g3 = KarisPixelPass((g + h + l + m) * 0.25), g4 = KarisPixelPass((d + e + i + j) * 0.25);
    return g0 * 0.125 + g1 * 0.125 + g2 * 0.125 + g3 * 0.125 + g4 * 0.5;
}
float3 UpPixelPass(Texture2D src, SamplerState s, float2 uv, float2 texel, float radius) {
    float4 o = texel.xyxy * float4(1, 1, -1, 0) * radius;
    float3 sum = src.Sample(s, uv - o.xy).rgb + 2 * src.Sample(s, uv - o.wy).rgb + src.Sample(s, uv + o.zy).rgb;
    sum += 2 * src.Sample(s, uv - o.xw).rgb + 4 * src.Sample(s, uv).rgb + 2 * src.Sample(s, uv + o.xw).rgb;
    sum += src.Sample(s, uv - o.zy).rgb + 2 * src.Sample(s, uv + o.wy).rgb + src.Sample(s, uv + o.xy).rgb;
    return sum * (1.0 / 16.0) * 1.02;
}

#define TILE_PacketCull 32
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

float3 KarisBucketPass(float3 c) { return c / (1.0 + dot(c, float3(0.2126, 0.7152, 0.0722))); }
float3 DownBucketPass(Texture2D src, SamplerState s, float2 uv, float2 texel) {
    float3 a = src.Sample(s, uv + texel * float2(-2, -2)).rgb, b = src.Sample(s, uv + texel * float2(0, -2)).rgb, c = src.Sample(s, uv + texel * float2(2, -2)).rgb;
    float3 d = src.Sample(s, uv + texel * float2(-1, -1)).rgb, e = src.Sample(s, uv + texel * float2(1, -1)).rgb;
    float3 f = src.Sample(s, uv + texel * float2(-2, 0)).rgb, g = src.Sample(s, uv).rgb, h = src.Sample(s, uv + texel * float2(2, 0)).rgb;
    float3 i = src.Sample(s, uv + texel * float2(-1, 1)).rgb, j = src.Sample(s, uv + texel * float2(1, 1)).rgb;
    float3 k = src.Sample(s, uv + texel * float2(-2, 2)).rgb, l = src.Sample(s, uv + texel * float2(0, 2)).rgb, m = src.Sample(s, uv + texel * float2(2, 2)).rgb;
    float3 g0 = KarisBucketPass((a + b + f + g) * 0.25), g1 = KarisBucketPass((b + c + g + h) * 0.25), g2 = KarisBucketPass((f + g + k + l) * 0.25), g3 = KarisBucketPass((g + h + l + m) * 0.25), g4 = KarisBucketPass((d + e + i + j) * 0.25);
    return g0 * 0.125 + g1 * 0.125 + g2 * 0.125 + g3 * 0.125 + g4 * 0.5;
}
float3 UpBucketPass(Texture2D src, SamplerState s, float2 uv, float2 texel, float radius) {
    float4 o = texel.xyxy * float4(1, 1, -1, 0) * radius;
    float3 sum = src.Sample(s, uv - o.xy).rgb + 2 * src.Sample(s, uv - o.wy).rgb + src.Sample(s, uv + o.zy).rgb;
    sum += 2 * src.Sample(s, uv - o.xw).rgb + 4 * src.Sample(s, uv).rgb + 2 * src.Sample(s, uv + o.xw).rgb;
    sum += src.Sample(s, uv - o.zy).rgb + 2 * src.Sample(s, uv + o.wy).rgb + src.Sample(s, uv + o.xy).rgb;
    return sum * (1.0 / 16.0) * 1.02;
}

#define TILE_CursorCullPacked 32
groupshared uint gMinZCursorCullPacked, gMaxZCursorCullPacked, gCountCursorCullPacked;
groupshared uint gListCursorCullPacked[512];
[numthreads(TILE_CursorCullPacked, TILE_CursorCullPacked, 1)]
void MainCursorCullPacked(uint3 gid : SV_GroupID, uint3 tid : SV_GroupThreadID, uint gi : SV_GroupIndex) {
    if (gi == 0) { gMinZCursorCullPacked = 0x7F7FFFFF; gMaxZCursorCullPacked = 0; gCountCursorCullPacked = 0; }
    GroupMemoryBarrierWithGroupSync();
    uint2 px = gid.xy * TILE_CursorCullPacked + tid.xy;
    float z = gDepth.Load(int3(px, 0));
    InterlockedMin(gMinZCursorCullPacked, asuint(z));
    InterlockedMax(gMaxZCursorCullPacked, asuint(z));
    GroupMemoryBarrierWithGroupSync();
    float zmin = asfloat(gMinZCursorCullPacked), zmax = asfloat(gMaxZCursorCullPacked);
    for (uint i = gi; i < gLightCount; i += TILE_CursorCullPacked * TILE_CursorCullPacked) {
        Light l = gLights[i];
        float dz = l.viewPos.z;
        if (dz + l.radius < zmin || dz - l.radius > zmax) continue;
        uint slot;
        InterlockedAdd(gCountCursorCullPacked, 1, slot);
        if (slot < 512) gListCursorCullPacked[slot] = i;
    }
    GroupMemoryBarrierWithGroupSync();
    if (gi == 0) {
        uint tileIdx = gid.y * gTilesX + gid.x;
        gTileCounts[tileIdx] = min(gCountCursorCullPacked, 512u);
    }
    for (uint j = gi; j < min(gCountCursorCullPacked, 512u); j += TILE_CursorCullPacked * TILE_CursorCullPacked)
        gTileLights[(gid.y * gTilesX + gid.x) * 512 + j] = gListCursorCullPacked[j];
}

float3 KarisFramePassOrdered(float3 c) { return c / (1.0 + dot(c, float3(0.2126, 0.7152, 0.0722))); }
float3 DownFramePassOrdered(Texture2D src, SamplerState s, float2 uv, float2 texel) {
    float3 a = src.Sample(s, uv + texel * float2(-2, -2)).rgb, b = src.Sample(s, uv + texel * float2(0, -2)).rgb, c = src.Sample(s, uv + texel * float2(2, -2)).rgb;
    float3 d = src.Sample(s, uv + texel * float2(-1, -1)).rgb, e = src.Sample(s, uv + texel * float2(1, -1)).rgb;
    float3 f = src.Sample(s, uv + texel * float2(-2, 0)).rgb, g = src.Sample(s, uv).rgb, h = src.Sample(s, uv + texel * float2(2, 0)).rgb;
    float3 i = src.Sample(s, uv + texel * float2(-1, 1)).rgb, j = src.Sample(s, uv + texel * float2(1, 1)).rgb;
    float3 k = src.Sample(s, uv + texel * float2(-2, 2)).rgb, l = src.Sample(s, uv + texel * float2(0, 2)).rgb, m = src.Sample(s, uv + texel * float2(2, 2)).rgb;
    float3 g0 = KarisFramePassOrdered((a + b + f + g) * 0.25), g1 = KarisFramePassOrdered((b + c + g + h) * 0.25), g2 = KarisFramePassOrdered((f + g + k + l) * 0.25), g3 = KarisFramePassOrdered((g + h + l + m) * 0.25), g4 = KarisFramePassOrdered((d + e + i + j) * 0.25);
    return g0 * 0.125 + g1 * 0.125 + g2 * 0.125 + g3 * 0.125 + g4 * 0.5;
}
float3 UpFramePassOrdered(Texture2D src, SamplerState s, float2 uv, float2 texel, float radius) {
    float4 o = texel.xyxy * float4(1, 1, -1, 0) * radius;
    float3 sum = src.Sample(s, uv - o.xy).rgb + 2 * src.Sample(s, uv - o.wy).rgb + src.Sample(s, uv + o.zy).rgb;
    sum += 2 * src.Sample(s, uv - o.xw).rgb + 4 * src.Sample(s, uv).rgb + 2 * src.Sample(s, uv + o.xw).rgb;
    sum += src.Sample(s, uv - o.zy).rgb + 2 * src.Sample(s, uv + o.wy).rgb + src.Sample(s, uv + o.xy).rgb;
    return sum * 0.0625;
}

float3 KarisFencePassOrdered(float3 c) { return c / (1.0 + dot(c, float3(0.2126, 0.7152, 0.0722))); }
float3 DownFencePassOrdered(Texture2D src, SamplerState s, float2 uv, float2 texel) {
    float3 a = src.Sample(s, uv + texel * float2(-2, -2)).rgb, b = src.Sample(s, uv + texel * float2(0, -2)).rgb, c = src.Sample(s, uv + texel * float2(2, -2)).rgb;
    float3 d = src.Sample(s, uv + texel * float2(-1, -1)).rgb, e = src.Sample(s, uv + texel * float2(1, -1)).rgb;
    float3 f = src.Sample(s, uv + texel * float2(-2, 0)).rgb, g = src.Sample(s, uv).rgb, h = src.Sample(s, uv + texel * float2(2, 0)).rgb;
    float3 i = src.Sample(s, uv + texel * float2(-1, 1)).rgb, j = src.Sample(s, uv + texel * float2(1, 1)).rgb;
    float3 k = src.Sample(s, uv + texel * float2(-2, 2)).rgb, l = src.Sample(s, uv + texel * float2(0, 2)).rgb, m = src.Sample(s, uv + texel * float2(2, 2)).rgb;
    float3 g0 = KarisFencePassOrdered((a + b + f + g) * 0.25), g1 = KarisFencePassOrdered((b + c + g + h) * 0.25), g2 = KarisFencePassOrdered((f + g + k + l) * 0.25), g3 = KarisFencePassOrdered((g + h + l + m) * 0.25), g4 = KarisFencePassOrdered((d + e + i + j) * 0.25);
    return g0 * 0.125 + g1 * 0.125 + g2 * 0.125 + g3 * 0.125 + g4 * 0.5;
}
float3 UpFencePassOrdered(Texture2D src, SamplerState s, float2 uv, float2 texel, float radius) {
    float4 o = texel.xyxy * float4(1, 1, -1, 0) * radius;
    float3 sum = src.Sample(s, uv - o.xy).rgb + 2 * src.Sample(s, uv - o.wy).rgb + src.Sample(s, uv + o.zy).rgb;
    sum += 2 * src.Sample(s, uv - o.xw).rgb + 4 * src.Sample(s, uv).rgb + 2 * src.Sample(s, uv + o.xw).rgb;
    sum += src.Sample(s, uv - o.zy).rgb + 2 * src.Sample(s, uv + o.wy).rgb + src.Sample(s, uv + o.xy).rgb;
    return sum * (1.0 / 16.0) * 1.02;
}

static const float3 kSsaoKernelBatchPass[32] = {
    float3(0.04556, -0.07789, 0.04309),
    float3(-0.09145, 0.02859, 0.03155),
    float3(0.06870, -0.02602, 0.07293),
    float3(-0.07120, -0.06046, 0.05404),
    float3(-0.03728, 0.08429, 0.06720),
    float3(0.07730, 0.09341, 0.01328),
    float3(0.01121, -0.09198, 0.09350),
    float3(-0.12685, -0.02225, 0.06230),
    float3(-0.08730, -0.10197, 0.07997),
    float3(0.08747, 0.06032, 0.13423),
    float3(0.16108, -0.09391, 0.02314),
    float3(0.18572, -0.08310, 0.03439),
    float3(0.12866, 0.05638, 0.17776),
    float3(0.05733, 0.16198, 0.17957),
    float3(-0.24747, 0.05386, 0.09992),
    float3(0.13569, 0.18690, 0.18792),
    float3(-0.24327, 0.09139, 0.19517),
    float3(-0.09298, -0.32346, 0.10975),
    float3(-0.22152, 0.31305, 0.03117),
    float3(-0.13713, 0.25419, 0.30119),
    float3(0.23587, 0.35359, 0.15246),
    float3(-0.27916, 0.38619, 0.10335),
    float3(0.14871, -0.48226, 0.14609),
    float3(-0.52718, 0.10563, 0.17345),
    float3(0.34263, 0.44949, 0.21933),
    float3(-0.40398, 0.17332, 0.47788),
    float3(-0.48340, -0.38192, 0.31983),
    float3(-0.15213, -0.44241, 0.57428),
    float3(-0.10703, 0.77836, 0.07300),
    float3(-0.00928, 0.78749, 0.28977),
    float3(0.72008, -0.18758, 0.49011),
    float3(0.12287, 0.74779, 0.56394)
};
float SsaoBatchPass(float2 uv, float3 viewPos, float3 viewNrm, float2 noiseScale) {
    float3 rv = gNoise.Sample(gPointWrap, uv * noiseScale).xyz * 2.0 - 1.0;
    float3 t = normalize(rv - viewNrm * dot(rv, viewNrm));
    float3x3 tbn = float3x3(t, cross(viewNrm, t), viewNrm);
    float occ = 0.0;
    [unroll]
    for (int i = 0; i < 32; ++i) {
        float3 sp = viewPos + mul(kSsaoKernelBatchPass[i], tbn) * 1.0;
        float4 pp = mul(gProj, float4(sp, 1.0));
        float2 suv = pp.xy / pp.w * float2(0.5, -0.5) + 0.5;
        float d = gLinearDepth.SampleLevel(gPointClamp, suv, 0);
        occ += (d <= sp.z - 0.025 ? 1.0 : 0.0) * smoothstep(0.0, 1.0, 1.0 / abs(viewPos.z - d));
    }
    return 1.0 - occ / 32.0;
}

#define TILE_TokenCullSparse 8
groupshared uint gMinZTokenCullSparse, gMaxZTokenCullSparse, gCountTokenCullSparse;
groupshared uint gListTokenCullSparse[256];
[numthreads(TILE_TokenCullSparse, TILE_TokenCullSparse, 1)]
void MainTokenCullSparse(uint3 gid : SV_GroupID, uint3 tid : SV_GroupThreadID, uint gi : SV_GroupIndex) {
    if (gi == 0) { gMinZTokenCullSparse = 0x7F7FFFFF; gMaxZTokenCullSparse = 0; gCountTokenCullSparse = 0; }
    GroupMemoryBarrierWithGroupSync();
    uint2 px = gid.xy * TILE_TokenCullSparse + tid.xy;
    float z = gDepth.Load(int3(px, 0));
    InterlockedMin(gMinZTokenCullSparse, asuint(z));
    InterlockedMax(gMaxZTokenCullSparse, asuint(z));
    GroupMemoryBarrierWithGroupSync();
    float zmin = asfloat(gMinZTokenCullSparse), zmax = asfloat(gMaxZTokenCullSparse);
    for (uint i = gi; i < gLightCount; i += TILE_TokenCullSparse * TILE_TokenCullSparse) {
        Light l = gLights[i];
        float dz = l.viewPos.z;
        if (dz + l.radius < zmin || dz - l.radius > zmax) continue;
        uint slot;
        InterlockedAdd(gCountTokenCullSparse, 1, slot);
        if (slot < 256) gListTokenCullSparse[slot] = i;
    }
    GroupMemoryBarrierWithGroupSync();
    if (gi == 0) {
        uint tileIdx = gid.y * gTilesX + gid.x;
        gTileCounts[tileIdx] = min(gCountTokenCullSparse, 256u);
    }
    for (uint j = gi; j < min(gCountTokenCullSparse, 256u); j += TILE_TokenCullSparse * TILE_TokenCullSparse)
        gTileLights[(gid.y * gTilesX + gid.x) * 256 + j] = gListTokenCullSparse[j];
}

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
    return sum * 0.0625;
}

#define TILE_ContactCullFast 32
groupshared uint gMinZContactCullFast, gMaxZContactCullFast, gCountContactCullFast;
groupshared uint gListContactCullFast[512];
[numthreads(TILE_ContactCullFast, TILE_ContactCullFast, 1)]
void MainContactCullFast(uint3 gid : SV_GroupID, uint3 tid : SV_GroupThreadID, uint gi : SV_GroupIndex) {
    if (gi == 0) { gMinZContactCullFast = 0x7F7FFFFF; gMaxZContactCullFast = 0; gCountContactCullFast = 0; }
    GroupMemoryBarrierWithGroupSync();
    uint2 px = gid.xy * TILE_ContactCullFast + tid.xy;
    float z = gDepth.Load(int3(px, 0));
    InterlockedMin(gMinZContactCullFast, asuint(z));
    InterlockedMax(gMaxZContactCullFast, asuint(z));
    GroupMemoryBarrierWithGroupSync();
    float zmin = asfloat(gMinZContactCullFast), zmax = asfloat(gMaxZContactCullFast);
    for (uint i = gi; i < gLightCount; i += TILE_ContactCullFast * TILE_ContactCullFast) {
        Light l = gLights[i];
        float dz = l.viewPos.z;
        if (dz + l.radius < zmin || dz - l.radius > zmax) continue;
        uint slot;
        InterlockedAdd(gCountContactCullFast, 1, slot);
        if (slot < 512) gListContactCullFast[slot] = i;
    }
    GroupMemoryBarrierWithGroupSync();
    if (gi == 0) {
        uint tileIdx = gid.y * gTilesX + gid.x;
        gTileCounts[tileIdx] = min(gCountContactCullFast, 512u);
    }
    for (uint j = gi; j < min(gCountContactCullFast, 512u); j += TILE_ContactCullFast * TILE_ContactCullFast)
        gTileLights[(gid.y * gTilesX + gid.x) * 512 + j] = gListContactCullFast[j];
}

static const float2 kPoissonF2DE[24] = {
    float2(-0.50825, 0.79366), float2(-0.63376, -0.23794), float2(-0.91826, 0.25616),
    float2(-0.12201, -0.00997), float2(-0.06510, 0.45876), float2(0.12652, -0.89021),
    float2(-0.38344, 0.83555), float2(-0.54052, 0.76819), float2(0.66359, -0.27943),
    float2(-0.37217, -0.36535), float2(-0.52857, 0.15589), float2(-0.30484, 0.41615),
    float2(-0.46306, -0.51480), float2(0.34983, 0.36619), float2(-0.41927, 0.58802),
    float2(0.44396, 0.16876), float2(-0.49342, 0.37517), float2(0.28342, 0.06598),
    float2(-0.27421, 0.36372), float2(0.62420, -0.34361), float2(-0.31463, 0.43755),
    float2(0.01481, -0.90086), float2(0.18435, -0.30643), float2(-0.04820, 0.64834)
};

static const float3 kSsaoKernelTicketPass[64] = {
    float3(-0.08327, -0.04591, 0.03097),
    float3(-0.04446, 0.02960, 0.08480),
    float3(0.08036, -0.04751, 0.03822),
    float3(0.07593, -0.01441, 0.06653),
    float3(0.02467, -0.07958, 0.06143),
    float3(0.05422, -0.05800, 0.06946),
    float3(0.04150, 0.05711, 0.08161),
    float3(-0.08928, 0.03557, 0.05507),
    float3(-0.06672, -0.08080, 0.04507),
    float3(-0.08912, -0.01446, 0.07566),
    float3(0.03240, 0.07843, 0.08762),
    float3(-0.08837, -0.03016, 0.08548),
    float3(0.03102, 0.10462, 0.07363),
    float3(-0.10382, -0.05774, 0.06850),
    float3(-0.04549, 0.10267, 0.08864),
    float3(0.09418, 0.11392, 0.02203),
    float3(0.10589, -0.10320, 0.05051),
    float3(-0.03111, 0.12622, 0.09917),
    float3(-0.06985, 0.05601, 0.14591),
    float3(-0.14174, 0.10753, 0.02245),
    float3(0.13678, -0.12519, 0.03040),
    float3(0.09526, 0.09849, 0.14140),
    float3(-0.12172, -0.15441, 0.06262),
    float3(-0.12792, 0.17198, 0.02858),
    float3(0.21510, 0.05344, 0.04699),
    float3(0.13549, 0.14125, 0.13422),
    float3(0.02627, 0.07088, 0.23676),
    float3(0.12301, -0.14790, 0.17519),
    float3(0.26687, 0.03714, 0.03909),
    float3(0.08759, 0.17006, 0.21098),
    float3(-0.01058, -0.21003, 0.21080),
    float3(0.25022, -0.04563, 0.17924),
    float3(-0.11633, -0.10226, 0.28572),
    float3(-0.17633, -0.13039, 0.25888),
    float3(-0.07194, -0.21053, 0.27535),
    float3(-0.07086, -0.08733, 0.35162),
    float3(-0.04569, -0.22991, 0.30512),
    float3(0.13943, 0.07175, 0.36886),
    float3(0.12879, 0.06311, 0.39186),
    float3(0.14977, 0.29693, 0.27917),
    float3(-0.06565, -0.27809, 0.34966),
    float3(0.11403, -0.30768, 0.33560),
    float3(-0.19804, 0.40248, 0.19115),
    float3(0.41714, 0.16418, 0.23528),
    float3(0.25677, -0.45474, 0.05762),
    float3(-0.14839, 0.32197, 0.41386),
    float3(-0.38536, 0.24647, 0.33152),
    float3(0.36480, 0.35555, 0.28840),
    float3(0.21241, 0.51090, 0.24780),
    float3(-0.25389, -0.13092, 0.55878),
    float3(-0.33879, 0.51386, 0.20684),
    float3(0.27920, 0.23108, 0.56531),
    float3(-0.12016, -0.31773, 0.60534),
    float3(0.61550, 0.09777, 0.35495),
    float3(-0.16673, 0.17136, 0.70108),
    float3(0.00634, 0.44291, 0.62331),
    float3(0.27067, 0.53164, 0.51645),
    float3(0.28438, -0.35040, 0.67733),
    float3(0.39272, 0.40250, 0.62286),
    float3(-0.63743, 0.48961, 0.31931),
    float3(-0.73089, 0.05339, 0.50682),
    float3(-0.57932, 0.07211, 0.70794),
    float3(0.00806, 0.85583, 0.39977),
    float3(-0.75451, 0.41739, 0.44886)
};
float SsaoTicketPass(float2 uv, float3 viewPos, float3 viewNrm, float2 noiseScale) {
    float3 rv = gNoise.Sample(gPointWrap, uv * noiseScale).xyz * 2.0 - 1.0;
    float3 t = normalize(rv - viewNrm * dot(rv, viewNrm));
    float3x3 tbn = float3x3(t, cross(viewNrm, t), viewNrm);
    float occ = 0.0;
    [unroll]
    for (int i = 0; i < 64; ++i) {
        float3 sp = viewPos + mul(kSsaoKernelTicketPass[i], tbn) * 1.0;
        float4 pp = mul(gProj, float4(sp, 1.0));
        float2 suv = pp.xy / pp.w * float2(0.5, -0.5) + 0.5;
        float d = gLinearDepth.SampleLevel(gPointClamp, suv, 0);
        occ += (d <= sp.z - 0.02 ? 1.0 : 0.0) * smoothstep(0.0, 1.0, 0.75 / abs(viewPos.z - d));
    }
    return 1.0 - occ / 64.0;
}

static const float3 kSsaoKernelAnchorPass[64] = {
    float3(0.05540, 0.06517, 0.05181),
    float3(-0.01227, -0.09679, 0.02292),
    float3(-0.04391, -0.04969, 0.07602),
    float3(0.06427, 0.01978, 0.07666),
    float3(0.05422, 0.05721, 0.06710),
    float3(-0.05397, 0.06284, 0.06532),
    float3(-0.05689, 0.01568, 0.09034),
    float3(-0.07914, 0.07243, 0.02758),
    float3(-0.05173, 0.06603, 0.07729),
    float3(-0.04244, 0.10826, 0.01881),
    float3(0.03355, -0.09839, 0.06381),
    float3(0.08586, 0.02191, 0.09040),
    float3(-0.06982, -0.02935, 0.10767),
    float3(0.01263, -0.06190, 0.12172),
    float3(-0.00639, -0.11067, 0.09044),
    float3(0.00920, 0.12386, 0.08310),
    float3(0.11894, 0.05262, 0.08660),
    float3(-0.12719, 0.08706, 0.05455),
    float3(0.10822, -0.11194, 0.07115),
    float3(-0.08560, -0.14876, 0.05194),
    float3(-0.11548, 0.00654, 0.14807),
    float3(-0.01653, -0.15372, 0.12192),
    float3(0.10246, 0.01167, 0.17873),
    float3(0.10772, -0.08425, 0.16750),
    float3(-0.01668, 0.13994, 0.17739),
    float3(0.21008, 0.09864, 0.04960),
    float3(0.16787, -0.17375, 0.05831),
    float3(-0.23342, -0.09981, 0.05699),
    float3(-0.22371, 0.15384, 0.02041),
    float3(0.06868, -0.26782, 0.06828),
    float3(0.22217, -0.09595, 0.17347),
    float3(0.27517, -0.13174, 0.06120),
    float3(-0.15680, 0.20421, 0.19834),
    float3(-0.27313, 0.04520, 0.19614),
    float3(-0.04825, -0.34984, 0.02450),
    float3(0.21202, -0.21248, 0.21490),
    float3(-0.11188, -0.31745, 0.18642),
    float3(-0.08404, 0.27428, 0.27992),
    float3(0.26885, -0.17558, 0.26649),
    float3(-0.22134, 0.05718, 0.36915),
    float3(-0.41088, 0.03145, 0.18466),
    float3(0.17663, -0.29137, 0.32281),
    float3(-0.30252, -0.29148, 0.24753),
    float3(-0.36155, -0.18630, 0.30148),
    float3(-0.28402, -0.43318, 0.08790),
    float3(0.33627, -0.35031, 0.24734),
    float3(0.39527, 0.14924, 0.37503),
    float3(-0.02006, 0.35144, 0.46771),
    float3(-0.13365, 0.45986, 0.37176),
    float3(-0.37183, -0.31583, 0.39475),
    float3(-0.47627, -0.31529, 0.30881),
    float3(-0.19649, 0.62511, 0.14679),
    float3(-0.23518, -0.36613, 0.54081),
    float3(0.57071, 0.31882, 0.29503),
    float3(0.38128, 0.25087, 0.58341),
    float3(0.38454, 0.04350, 0.65952),
    float3(0.55428, 0.55844, 0.05949),
    float3(-0.21885, -0.23491, 0.74789),
    float3(0.36306, -0.31458, 0.68805),
    float3(-0.27210, 0.16141, 0.80493),
    float3(0.73786, 0.42017, 0.27005),
    float3(-0.62343, 0.61812, 0.26694),
    float3(-0.61257, -0.55073, 0.46236),
    float3(0.28765, 0.92364, 0.09544)
};
float SsaoAnchorPass(float2 uv, float3 viewPos, float3 viewNrm, float2 noiseScale) {
    float3 rv = gNoise.Sample(gPointWrap, uv * noiseScale).xyz * 2.0 - 1.0;
    float3 t = normalize(rv - viewNrm * dot(rv, viewNrm));
    float3x3 tbn = float3x3(t, cross(viewNrm, t), viewNrm);
    float occ = 0.0;
    [unroll]
    for (int i = 0; i < 64; ++i) {
        float3 sp = viewPos + mul(kSsaoKernelAnchorPass[i], tbn) * 0.4;
        float4 pp = mul(gProj, float4(sp, 1.0));
        float2 suv = pp.xy / pp.w * float2(0.5, -0.5) + 0.5;
        float d = gLinearDepth.SampleLevel(gPointClamp, suv, 0);
        occ += (d <= sp.z - 0.04 ? 1.0 : 0.0) * smoothstep(0.0, 1.0, 0.75 / abs(viewPos.z - d));
    }
    return 1.0 - occ / 64.0;
}

