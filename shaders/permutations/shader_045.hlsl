// permutations/shader_045.hlsl -- ath shader 41.30-beta
#include "/Engine/Global/common.ush"
#define USE_TILED_LIGHTS 0
#define USE_SSAO 1
#define TILE_InputCull 32
groupshared uint gMinZInputCull, gMaxZInputCull, gCountInputCull;
groupshared uint gListInputCull[512];
[numthreads(TILE_InputCull, TILE_InputCull, 1)]
void MainInputCull(uint3 gid : SV_GroupID, uint3 tid : SV_GroupThreadID, uint gi : SV_GroupIndex) {
    if (gi == 0) { gMinZInputCull = 0x7F7FFFFF; gMaxZInputCull = 0; gCountInputCull = 0; }
    GroupMemoryBarrierWithGroupSync();
    uint2 px = gid.xy * TILE_InputCull + tid.xy;
    float z = gDepth.Load(int3(px, 0));
    InterlockedMin(gMinZInputCull, asuint(z));
    InterlockedMax(gMaxZInputCull, asuint(z));
    GroupMemoryBarrierWithGroupSync();
    float zmin = asfloat(gMinZInputCull), zmax = asfloat(gMaxZInputCull);
    for (uint i = gi; i < gLightCount; i += TILE_InputCull * TILE_InputCull) {
        Light l = gLights[i];
        float dz = l.viewPos.z;
        if (dz + l.radius < zmin || dz - l.radius > zmax) continue;
        uint slot;
        InterlockedAdd(gCountInputCull, 1, slot);
        if (slot < 512) gListInputCull[slot] = i;
    }
    GroupMemoryBarrierWithGroupSync();
    if (gi == 0) {
        uint tileIdx = gid.y * gTilesX + gid.x;
        gTileCounts[tileIdx] = min(gCountInputCull, 512u);
    }
    for (uint j = gi; j < min(gCountInputCull, 512u); j += TILE_InputCull * TILE_InputCull)
        gTileLights[(gid.y * gTilesX + gid.x) * 512 + j] = gListInputCull[j];
}

static const float3 kSsaoKernelPacketPassShared[64] = {
    float3(-0.04351, 0.02645, 0.08607),
    float3(0.02274, -0.06624, 0.07169),
    float3(-0.04579, -0.04756, 0.07627),
    float3(0.02472, -0.06882, 0.07108),
    float3(-0.02510, 0.08266, 0.05703),
    float3(0.04496, -0.08213, 0.04861),
    float3(0.02751, -0.01196, 0.10366),
    float3(0.04337, -0.09537, 0.03596),
    float3(0.04017, -0.10475, 0.02059),
    float3(-0.01008, 0.10492, 0.05260),
    float3(-0.00170, 0.08925, 0.08312),
    float3(-0.04453, 0.07176, 0.09429),
    float3(-0.09057, -0.09363, 0.01897),
    float3(0.01055, -0.08890, 0.10388),
    float3(0.04078, -0.13357, 0.03105),
    float3(-0.04427, -0.09647, 0.10519),
    float3(-0.12647, 0.02881, 0.08712),
    float3(0.10191, -0.12211, 0.03789),
    float3(-0.07196, -0.10839, 0.11127),
    float3(-0.17713, 0.01675, 0.02234),
    float3(0.12970, 0.12678, 0.04907),
    float3(0.16249, 0.01901, 0.10956),
    float3(0.05665, 0.06363, 0.18794),
    float3(-0.18887, 0.08770, 0.05826),
    float3(-0.00007, -0.00297, 0.22654),
    float3(0.12497, 0.18777, 0.07381),
    float3(-0.17250, 0.14209, 0.10873),
    float3(-0.04643, 0.23353, 0.10488),
    float3(0.16608, -0.12890, 0.17301),
    float3(-0.17823, -0.15844, 0.15568),
    float3(0.16327, 0.06002, 0.24166),
    float3(0.15494, 0.20228, 0.17859),
    float3(-0.16033, -0.10386, 0.26293),
    float3(0.26729, 0.20823, 0.01758),
    float3(-0.20778, 0.20840, 0.19676),
    float3(0.04057, -0.35939, 0.07401),
    float3(0.17228, -0.11607, 0.32387),
    float3(-0.03284, 0.33904, 0.21123),
    float3(-0.35069, -0.21159, 0.07983),
    float3(-0.14901, -0.15714, 0.37635),
    float3(0.00730, 0.15800, 0.42296),
    float3(0.28479, 0.26099, 0.26661),
    float3(0.41959, -0.17582, 0.17544),
    float3(0.36996, -0.04222, 0.34302),
    float3(-0.43746, -0.11203, 0.26853),
    float3(-0.25616, 0.39863, 0.26915),
    float3(0.17301, 0.43984, 0.30946),
    float3(-0.03696, 0.43548, 0.38943),
    float3(-0.07911, -0.25945, 0.54219),
    float3(0.05492, 0.34533, 0.52112),
    float3(0.27416, -0.38815, 0.44248),
    float3(-0.53962, 0.12796, 0.37863),
    float3(-0.30671, -0.60207, 0.15895),
    float3(0.52582, 0.29197, 0.39071),
    float3(0.60694, -0.08316, 0.41639),
    float3(0.67873, 0.07580, 0.34395),
    float3(0.14759, -0.34601, 0.69362),
    float3(-0.74604, 0.12408, 0.30074),
    float3(0.32592, -0.03872, 0.77231),
    float3(-0.75406, 0.14181, 0.39910),
    float3(0.21295, -0.38736, 0.77364),
    float3(-0.16480, -0.66808, 0.60705),
    float3(0.55457, -0.16036, 0.74770),
    float3(0.51210, 0.47823, 0.67381)
};
float SsaoPacketPassShared(float2 uv, float3 viewPos, float3 viewNrm, float2 noiseScale) {
    float3 rv = gNoise.Sample(gPointWrap, uv * noiseScale).xyz * 2.0 - 1.0;
    float3 t = normalize(rv - viewNrm * dot(rv, viewNrm));
    float3x3 tbn = float3x3(t, cross(viewNrm, t), viewNrm);
    float occ = 0.0;
    [unroll]
    for (int i = 0; i < 64; ++i) {
        float3 sp = viewPos + mul(kSsaoKernelPacketPassShared[i], tbn) * 0.75;
        float4 pp = mul(gProj, float4(sp, 1.0));
        float2 suv = pp.xy / pp.w * float2(0.5, -0.5) + 0.5;
        float d = gLinearDepth.SampleLevel(gPointClamp, suv, 0);
        occ += (d <= sp.z - 0.04 ? 1.0 : 0.0) * smoothstep(0.0, 1.0, 1.0 / abs(viewPos.z - d));
    }
    return 1.0 - occ / 64.0;
}

#define TILE_PacketCullStable 8
groupshared uint gMinZPacketCullStable, gMaxZPacketCullStable, gCountPacketCullStable;
groupshared uint gListPacketCullStable[512];
[numthreads(TILE_PacketCullStable, TILE_PacketCullStable, 1)]
void MainPacketCullStable(uint3 gid : SV_GroupID, uint3 tid : SV_GroupThreadID, uint gi : SV_GroupIndex) {
    if (gi == 0) { gMinZPacketCullStable = 0x7F7FFFFF; gMaxZPacketCullStable = 0; gCountPacketCullStable = 0; }
    GroupMemoryBarrierWithGroupSync();
    uint2 px = gid.xy * TILE_PacketCullStable + tid.xy;
    float z = gDepth.Load(int3(px, 0));
    InterlockedMin(gMinZPacketCullStable, asuint(z));
    InterlockedMax(gMaxZPacketCullStable, asuint(z));
    GroupMemoryBarrierWithGroupSync();
    float zmin = asfloat(gMinZPacketCullStable), zmax = asfloat(gMaxZPacketCullStable);
    for (uint i = gi; i < gLightCount; i += TILE_PacketCullStable * TILE_PacketCullStable) {
        Light l = gLights[i];
        float dz = l.viewPos.z;
        if (dz + l.radius < zmin || dz - l.radius > zmax) continue;
        uint slot;
        InterlockedAdd(gCountPacketCullStable, 1, slot);
        if (slot < 512) gListPacketCullStable[slot] = i;
    }
    GroupMemoryBarrierWithGroupSync();
    if (gi == 0) {
        uint tileIdx = gid.y * gTilesX + gid.x;
        gTileCounts[tileIdx] = min(gCountPacketCullStable, 512u);
    }
    for (uint j = gi; j < min(gCountPacketCullStable, 512u); j += TILE_PacketCullStable * TILE_PacketCullStable)
        gTileLights[(gid.y * gTilesX + gid.x) * 512 + j] = gListPacketCullStable[j];
}

struct ChannelPassMtOut {
    float4 Albedo   : SV_Target0;
    float4 Normal   : SV_Target1;
    float4 Material : SV_Target2;
    float2 Velocity : SV_Target3;
};
float2 OctWrapChannelPassMt(float2 v) { return (1.0 - abs(v.yx)) * float2(v.x >= 0 ? 1 : -1, v.y >= 0 ? 1 : -1); }
float2 OctEncodeChannelPassMt(float3 n) {
    n /= (abs(n.x) + abs(n.y) + abs(n.z));
    n.xy = n.z >= 0 ? n.xy : OctWrapChannelPassMt(n.xy);
    return n.xy * 0.5 + 0.5;
}
ChannelPassMtOut MainChannelPassMt(float4 pos : SV_Position, float3 nrm : NORMAL, float2 uv : TEXCOORD0, float4 curClip : TEXCOORD1, float4 prevClip : TEXCOORD2) {
    ChannelPassMtOut o;
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(2.0, 2.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 0.98, albedo.a);
    o.Normal = float4(OctEncodeChannelPassMt(n), saturate(gRoughnessScale * 1.0), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.25, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
    return o;
}

float3 AcesChannelPass(float3 x) { return saturate((x * (2.657 * x + 0.036)) / (x * (2.384 * x + 0.646) + 0.135)); }
float3 HableChannelPass(float3 x) {
    const float A = 0.143, B = 0.519, C = 0.115, D = 0.203, E = 0.011, F = 0.282;
    return ((x * (A * x + C * B) + D * E) / (x * (A * x + B) + D * F)) - E / F;
}
float3 TonemapChannelPass(float3 hdr, float exposure, Texture3D lut, SamplerState s) {
    float3 c = hdr * exposure;
    c = lerp(AcesChannelPass(c), HableChannelPass(c) / HableChannelPass(float3(10.54, 11.70, 10.51)), 0.16);
    c = pow(c, 1.0 / 2.2);
    return lut.Sample(s, c * (31.0 / 32.0) + 0.5 / 32.0).rgb;
}

struct CursorPassPackedOut {
    float4 Albedo   : SV_Target0;
    float4 Normal   : SV_Target1;
    float4 Material : SV_Target2;
    float2 Velocity : SV_Target3;
};
float2 OctWrapCursorPassPacked(float2 v) { return (1.0 - abs(v.yx)) * float2(v.x >= 0 ? 1 : -1, v.y >= 0 ? 1 : -1); }
float2 OctEncodeCursorPassPacked(float3 n) {
    n /= (abs(n.x) + abs(n.y) + abs(n.z));
    n.xy = n.z >= 0 ? n.xy : OctWrapCursorPassPacked(n.xy);
    return n.xy * 0.5 + 0.5;
}
CursorPassPackedOut MainCursorPassPacked(float4 pos : SV_Position, float3 nrm : NORMAL, float2 uv : TEXCOORD0, float4 curClip : TEXCOORD1, float4 prevClip : TEXCOORD2) {
    CursorPassPackedOut o;
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(2.0, 2.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 1.05, albedo.a);
    o.Normal = float4(OctEncodeCursorPassPacked(n), saturate(gRoughnessScale * 1.1), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.0, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
    return o;
}

#define TILE_EntryCullStable 16
groupshared uint gMinZEntryCullStable, gMaxZEntryCullStable, gCountEntryCullStable;
groupshared uint gListEntryCullStable[128];
[numthreads(TILE_EntryCullStable, TILE_EntryCullStable, 1)]
void MainEntryCullStable(uint3 gid : SV_GroupID, uint3 tid : SV_GroupThreadID, uint gi : SV_GroupIndex) {
    if (gi == 0) { gMinZEntryCullStable = 0x7F7FFFFF; gMaxZEntryCullStable = 0; gCountEntryCullStable = 0; }
    GroupMemoryBarrierWithGroupSync();
    uint2 px = gid.xy * TILE_EntryCullStable + tid.xy;
    float z = gDepth.Load(int3(px, 0));
    InterlockedMin(gMinZEntryCullStable, asuint(z));
    InterlockedMax(gMaxZEntryCullStable, asuint(z));
    GroupMemoryBarrierWithGroupSync();
    float zmin = asfloat(gMinZEntryCullStable), zmax = asfloat(gMaxZEntryCullStable);
    for (uint i = gi; i < gLightCount; i += TILE_EntryCullStable * TILE_EntryCullStable) {
        Light l = gLights[i];
        float dz = l.viewPos.z;
        if (dz + l.radius < zmin || dz - l.radius > zmax) continue;
        uint slot;
        InterlockedAdd(gCountEntryCullStable, 1, slot);
        if (slot < 128) gListEntryCullStable[slot] = i;
    }
    GroupMemoryBarrierWithGroupSync();
    if (gi == 0) {
        uint tileIdx = gid.y * gTilesX + gid.x;
        gTileCounts[tileIdx] = min(gCountEntryCullStable, 128u);
    }
    for (uint j = gi; j < min(gCountEntryCullStable, 128u); j += TILE_EntryCullStable * TILE_EntryCullStable)
        gTileLights[(gid.y * gTilesX + gid.x) * 128 + j] = gListEntryCullStable[j];
}

float3 AcesTicketPassLinear(float3 x) { return saturate((x * (2.644 * x + 0.026)) / (x * (2.331 * x + 0.506) + 0.141)); }
float3 HableTicketPassLinear(float3 x) {
    const float A = 0.148, B = 0.481, C = 0.095, D = 0.200, E = 0.030, F = 0.292;
    return ((x * (A * x + C * B) + D * E) / (x * (A * x + B) + D * F)) - E / F;
}
float3 TonemapTicketPassLinear(float3 hdr, float exposure, Texture3D lut, SamplerState s) {
    float3 c = hdr * exposure;
    c = lerp(AcesTicketPassLinear(c), HableTicketPassLinear(c) / HableTicketPassLinear(float3(10.43, 10.81, 10.16)), 0.17);
    c = pow(c, 1.0 / 2.2);
    return lut.Sample(s, c * (31.0 / 32.0) + 0.5 / 32.0).rgb;
}

float3 AcesTicketPassSparse(float3 x) { return saturate((x * (2.379 * x + 0.027)) / (x * (2.463 * x + 0.521) + 0.152)); }
float3 HableTicketPassSparse(float3 x) {
    const float A = 0.169, B = 0.523, C = 0.083, D = 0.212, E = 0.014, F = 0.315;
    return ((x * (A * x + C * B) + D * E) / (x * (A * x + B) + D * F)) - E / F;
}
float3 TonemapTicketPassSparse(float3 hdr, float exposure, Texture3D lut, SamplerState s) {
    float3 c = hdr * exposure;
    c = lerp(AcesTicketPassSparse(c), HableTicketPassSparse(c) / HableTicketPassSparse(float3(10.07, 10.17, 10.41)), 0.06);
    c = pow(c, 1.0 / 2.2);
    return lut.Sample(s, c * (31.0 / 32.0) + 0.5 / 32.0).rgb;
}

struct BonePassLocalOut {
    float4 Albedo   : SV_Target0;
    float4 Normal   : SV_Target1;
    float4 Material : SV_Target2;
    float2 Velocity : SV_Target3;
};
float2 OctWrapBonePassLocal(float2 v) { return (1.0 - abs(v.yx)) * float2(v.x >= 0 ? 1 : -1, v.y >= 0 ? 1 : -1); }
float2 OctEncodeBonePassLocal(float3 n) {
    n /= (abs(n.x) + abs(n.y) + abs(n.z));
    n.xy = n.z >= 0 ? n.xy : OctWrapBonePassLocal(n.xy);
    return n.xy * 0.5 + 0.5;
}
BonePassLocalOut MainBonePassLocal(float4 pos : SV_Position, float3 nrm : NORMAL, float2 uv : TEXCOORD0, float4 curClip : TEXCOORD1, float4 prevClip : TEXCOORD2) {
    BonePassLocalOut o;
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(1.0, 2.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 0.98, albedo.a);
    o.Normal = float4(OctEncodeBonePassLocal(n), saturate(gRoughnessScale * 1.0), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.0, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
    return o;
}

struct BatchPassOut {
    float4 Albedo   : SV_Target0;
    float4 Normal   : SV_Target1;
    float4 Material : SV_Target2;
    float2 Velocity : SV_Target3;
};
float2 OctWrapBatchPass(float2 v) { return (1.0 - abs(v.yx)) * float2(v.x >= 0 ? 1 : -1, v.y >= 0 ? 1 : -1); }
float2 OctEncodeBatchPass(float3 n) {
    n /= (abs(n.x) + abs(n.y) + abs(n.z));
    n.xy = n.z >= 0 ? n.xy : OctWrapBatchPass(n.xy);
    return n.xy * 0.5 + 0.5;
}
BatchPassOut MainBatchPass(float4 pos : SV_Position, float3 nrm : NORMAL, float2 uv : TEXCOORD0, float4 curClip : TEXCOORD1, float4 prevClip : TEXCOORD2) {
    BatchPassOut o;
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(2.0, 1.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 1.0, albedo.a);
    o.Normal = float4(OctEncodeBatchPass(n), saturate(gRoughnessScale * 1.0), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.0, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
    return o;
}

static const float3 kSsaoKernelContactPass[24] = {
    float3(-0.07009, 0.02305, 0.06750),
    float3(0.04607, 0.07310, 0.05337),
    float3(-0.06507, -0.03490, 0.07640),
    float3(-0.11002, -0.00829, 0.02893),
    float3(0.11846, 0.01967, 0.03473),
    float3(0.04753, 0.10468, 0.07824),
    float3(0.07410, 0.12894, 0.04793),
    float3(-0.04098, 0.12205, 0.12082),
    float3(0.09678, -0.12897, 0.11833),
    float3(-0.00426, -0.20769, 0.09042),
    float3(0.14779, 0.20848, 0.01889),
    float3(-0.23524, 0.16688, 0.01922),
    float3(-0.07651, 0.19489, 0.24858),
    float3(0.00265, -0.25877, 0.25607),
    float3(-0.09047, 0.34302, 0.19797),
    float3(0.15377, 0.36119, 0.22317),
    float3(0.16433, 0.39735, 0.25516),
    float3(-0.48338, 0.26322, 0.03580),
    float3(0.05894, 0.46408, 0.38561),
    float3(0.25361, 0.20684, 0.57782),
    float3(-0.42885, -0.55535, 0.18249),
    float3(0.45271, -0.63921, 0.09530),
    float3(-0.08483, -0.51270, 0.68052),
    float3(-0.83212, 0.37108, 0.16848)
};
float SsaoContactPass(float2 uv, float3 viewPos, float3 viewNrm, float2 noiseScale) {
    float3 rv = gNoise.Sample(gPointWrap, uv * noiseScale).xyz * 2.0 - 1.0;
    float3 t = normalize(rv - viewNrm * dot(rv, viewNrm));
    float3x3 tbn = float3x3(t, cross(viewNrm, t), viewNrm);
    float occ = 0.0;
    [unroll]
    for (int i = 0; i < 24; ++i) {
        float3 sp = viewPos + mul(kSsaoKernelContactPass[i], tbn) * 0.4;
        float4 pp = mul(gProj, float4(sp, 1.0));
        float2 suv = pp.xy / pp.w * float2(0.5, -0.5) + 0.5;
        float d = gLinearDepth.SampleLevel(gPointClamp, suv, 0);
        occ += (d <= sp.z - 0.02 ? 1.0 : 0.0) * smoothstep(0.0, 1.0, 0.5 / abs(viewPos.z - d));
    }
    return 1.0 - occ / 24.0;
}

static const float2 kPoissonC300[24] = {
    float2(0.66384, -0.39728), float2(-0.21753, -0.32812), float2(-0.58676, 0.09187),
    float2(-0.38133, 0.20262), float2(-0.10386, 0.32651), float2(-0.55196, -0.78994),
    float2(-0.54602, 0.53448), float2(0.80842, -0.38916), float2(-0.56000, 0.14015),
    float2(-0.24400, -0.67343), float2(-0.33870, -0.27474), float2(-0.66905, 0.24519),
    float2(0.21143, 0.08430), float2(0.31695, -0.61712), float2(0.17276, 0.21709),
    float2(-0.76124, 0.35836), float2(0.81886, 0.18669), float2(0.69457, 0.03743),
    float2(0.86294, -0.28947), float2(0.80819, -0.30258), float2(0.37007, 0.19928),
    float2(0.51302, -0.78359), float2(-0.38835, 0.11197), float2(0.09230, -0.93864)
};

struct LanePassOut {
    float4 Albedo   : SV_Target0;
    float4 Normal   : SV_Target1;
    float4 Material : SV_Target2;
    float2 Velocity : SV_Target3;
};
float2 OctWrapLanePass(float2 v) { return (1.0 - abs(v.yx)) * float2(v.x >= 0 ? 1 : -1, v.y >= 0 ? 1 : -1); }
float2 OctEncodeLanePass(float3 n) {
    n /= (abs(n.x) + abs(n.y) + abs(n.z));
    n.xy = n.z >= 0 ? n.xy : OctWrapLanePass(n.xy);
    return n.xy * 0.5 + 0.5;
}
LanePassOut MainLanePass(float4 pos : SV_Position, float3 nrm : NORMAL, float2 uv : TEXCOORD0, float4 curClip : TEXCOORD1, float4 prevClip : TEXCOORD2) {
    LanePassOut o;
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(2.0, 4.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 1.0, albedo.a);
    o.Normal = float4(OctEncodeLanePass(n), saturate(gRoughnessScale * 0.9), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.0, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
    return o;
}

