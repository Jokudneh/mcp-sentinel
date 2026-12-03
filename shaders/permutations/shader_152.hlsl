// permutations/shader_152.hlsl -- ath shader 41.30-beta
#include "/Engine/Global/common.ush"
#define MSAA_X4 0
#define USE_SSAO 0
#define QUALITY_HIGH 0
#define TILE_PixelCullShared 32
groupshared uint gMinZPixelCullShared, gMaxZPixelCullShared, gCountPixelCullShared;
groupshared uint gListPixelCullShared[128];
[numthreads(TILE_PixelCullShared, TILE_PixelCullShared, 1)]
void MainPixelCullShared(uint3 gid : SV_GroupID, uint3 tid : SV_GroupThreadID, uint gi : SV_GroupIndex) {
    if (gi == 0) { gMinZPixelCullShared = 0x7F7FFFFF; gMaxZPixelCullShared = 0; gCountPixelCullShared = 0; }
    GroupMemoryBarrierWithGroupSync();
    uint2 px = gid.xy * TILE_PixelCullShared + tid.xy;
    float z = gDepth.Load(int3(px, 0));
    InterlockedMin(gMinZPixelCullShared, asuint(z));
    InterlockedMax(gMaxZPixelCullShared, asuint(z));
    GroupMemoryBarrierWithGroupSync();
    float zmin = asfloat(gMinZPixelCullShared), zmax = asfloat(gMaxZPixelCullShared);
    for (uint i = gi; i < gLightCount; i += TILE_PixelCullShared * TILE_PixelCullShared) {
        Light l = gLights[i];
        float dz = l.viewPos.z;
        if (dz + l.radius < zmin || dz - l.radius > zmax) continue;
        uint slot;
        InterlockedAdd(gCountPixelCullShared, 1, slot);
        if (slot < 128) gListPixelCullShared[slot] = i;
    }
    GroupMemoryBarrierWithGroupSync();
    if (gi == 0) {
        uint tileIdx = gid.y * gTilesX + gid.x;
        gTileCounts[tileIdx] = min(gCountPixelCullShared, 128u);
    }
    for (uint j = gi; j < min(gCountPixelCullShared, 128u); j += TILE_PixelCullShared * TILE_PixelCullShared)
        gTileLights[(gid.y * gTilesX + gid.x) * 128 + j] = gListPixelCullShared[j];
}

struct VsOutShardPassLinear { float4 pos : SV_Position; float2 uv : TEXCOORD0; };
VsOutShardPassLinear FullscreenShardPassLinear(uint id : SV_VertexID) {
    VsOutShardPassLinear o;
    o.uv = float2((id << 1) & 2, id & 2);
    o.pos = float4(o.uv * float2(2, -2) + float2(-1, 1), 0.5, 1);
    return o;
}

static const float3 kSsaoKernelLanePass[32] = {
    float3(-0.05411, 0.07660, 0.03470),
    float3(-0.02543, 0.08852, 0.04116),
    float3(0.07802, 0.00608, 0.06776),
    float3(-0.01325, -0.03311, 0.10185),
    float3(-0.06718, 0.08663, 0.03151),
    float3(0.08935, 0.03538, 0.07512),
    float3(0.01469, -0.12235, 0.04631),
    float3(-0.06283, -0.09239, 0.08936),
    float3(0.02734, 0.06542, 0.13924),
    float3(-0.13477, -0.05618, 0.08937),
    float3(-0.00145, 0.18446, 0.03570),
    float3(0.05134, 0.07280, 0.18613),
    float3(-0.11288, -0.04255, 0.19178),
    float3(0.21119, -0.04583, 0.12275),
    float3(0.18296, -0.17530, 0.09960),
    float3(-0.20618, 0.02490, 0.21338),
    float3(-0.17290, -0.22870, 0.15306),
    float3(-0.21183, 0.20305, 0.19803),
    float3(-0.06275, 0.37303, 0.07041),
    float3(0.30461, -0.00816, 0.28508),
    float3(0.28724, 0.07836, 0.33950),
    float3(0.31214, -0.18519, 0.32562),
    float3(-0.40919, 0.30063, 0.13500),
    float3(0.54478, 0.09657, 0.11423),
    float3(-0.25370, -0.54814, 0.05208),
    float3(-0.53793, -0.27900, 0.23324),
    float3(0.35225, 0.10890, 0.58813),
    float3(0.31049, -0.00308, 0.67250),
    float3(0.49702, -0.17154, 0.58836),
    float3(-0.41147, -0.43223, 0.58997),
    float3(0.55582, -0.27714, 0.63888),
    float3(-0.63423, -0.67779, 0.17515)
};
float SsaoLanePass(float2 uv, float3 viewPos, float3 viewNrm, float2 noiseScale) {
    float3 rv = gNoise.Sample(gPointWrap, uv * noiseScale).xyz * 2.0 - 1.0;
    float3 t = normalize(rv - viewNrm * dot(rv, viewNrm));
    float3x3 tbn = float3x3(t, cross(viewNrm, t), viewNrm);
    float occ = 0.0;
    [unroll]
    for (int i = 0; i < 32; ++i) {
        float3 sp = viewPos + mul(kSsaoKernelLanePass[i], tbn) * 1.0;
        float4 pp = mul(gProj, float4(sp, 1.0));
        float2 suv = pp.xy / pp.w * float2(0.5, -0.5) + 0.5;
        float d = gLinearDepth.SampleLevel(gPointClamp, suv, 0);
        occ += (d <= sp.z - 0.025 ? 1.0 : 0.0) * smoothstep(0.0, 1.0, 1.0 / abs(viewPos.z - d));
    }
    return 1.0 - occ / 32.0;
}

#define TILE_PacketCullFast 32
groupshared uint gMinZPacketCullFast, gMaxZPacketCullFast, gCountPacketCullFast;
groupshared uint gListPacketCullFast[256];
[numthreads(TILE_PacketCullFast, TILE_PacketCullFast, 1)]
void MainPacketCullFast(uint3 gid : SV_GroupID, uint3 tid : SV_GroupThreadID, uint gi : SV_GroupIndex) {
    if (gi == 0) { gMinZPacketCullFast = 0x7F7FFFFF; gMaxZPacketCullFast = 0; gCountPacketCullFast = 0; }
    GroupMemoryBarrierWithGroupSync();
    uint2 px = gid.xy * TILE_PacketCullFast + tid.xy;
    float z = gDepth.Load(int3(px, 0));
    InterlockedMin(gMinZPacketCullFast, asuint(z));
    InterlockedMax(gMaxZPacketCullFast, asuint(z));
    GroupMemoryBarrierWithGroupSync();
    float zmin = asfloat(gMinZPacketCullFast), zmax = asfloat(gMaxZPacketCullFast);
    for (uint i = gi; i < gLightCount; i += TILE_PacketCullFast * TILE_PacketCullFast) {
        Light l = gLights[i];
        float dz = l.viewPos.z;
        if (dz + l.radius < zmin || dz - l.radius > zmax) continue;
        uint slot;
        InterlockedAdd(gCountPacketCullFast, 1, slot);
        if (slot < 256) gListPacketCullFast[slot] = i;
    }
    GroupMemoryBarrierWithGroupSync();
    if (gi == 0) {
        uint tileIdx = gid.y * gTilesX + gid.x;
        gTileCounts[tileIdx] = min(gCountPacketCullFast, 256u);
    }
    for (uint j = gi; j < min(gCountPacketCullFast, 256u); j += TILE_PacketCullFast * TILE_PacketCullFast)
        gTileLights[(gid.y * gTilesX + gid.x) * 256 + j] = gListPacketCullFast[j];
}

struct VsOutEpochPass { float4 pos : SV_Position; float2 uv : TEXCOORD0; };
VsOutEpochPass FullscreenEpochPass(uint id : SV_VertexID) {
    VsOutEpochPass o;
    o.uv = float2((id << 1) & 2, id & 2);
    o.pos = float4(o.uv * float2(2, -2) + float2(-1, 1), 0, 1);
    return o;
}

static const float3 kSsaoKernelChunkPassMt[48] = {
    float3(-0.08482, -0.05173, 0.01139),
    float3(0.05661, -0.08207, 0.01179),
    float3(0.01484, -0.04684, 0.08889),
    float3(0.05042, -0.07450, 0.05121),
    float3(0.00146, -0.06823, 0.08143),
    float3(0.06175, 0.05307, 0.07362),
    float3(0.07177, -0.01894, 0.08661),
    float3(-0.08278, -0.05313, 0.06722),
    float3(-0.09205, 0.02277, 0.08145),
    float3(0.05461, -0.11185, 0.04285),
    float3(-0.06456, 0.06841, 0.10242),
    float3(-0.10349, -0.02840, 0.10085),
    float3(-0.00738, -0.15549, 0.01350),
    float3(-0.08831, -0.10894, 0.08885),
    float3(0.09830, -0.07379, 0.12675),
    float3(-0.13667, 0.05842, 0.11494),
    float3(0.14761, -0.08089, 0.10802),
    float3(0.00454, 0.18597, 0.10352),
    float3(-0.08306, -0.04606, 0.20569),
    float3(-0.22087, 0.01594, 0.09514),
    float3(-0.06981, 0.16247, 0.18545),
    float3(-0.04828, 0.20630, 0.17099),
    float3(-0.28702, 0.01915, 0.02846),
    float3(-0.13790, -0.23501, 0.14065),
    float3(-0.28839, -0.14703, 0.02895),
    float3(0.25726, 0.20048, 0.10980),
    float3(-0.22481, -0.14707, 0.24570),
    float3(-0.24837, -0.10589, 0.27412),
    float3(0.37660, 0.10153, 0.11359),
    float3(-0.23806, -0.32066, 0.15535),
    float3(-0.28205, 0.27972, 0.21474),
    float3(-0.28656, 0.07237, 0.37235),
    float3(0.11716, 0.48515, 0.03004),
    float3(-0.29710, 0.11603, 0.41750),
    float3(0.27117, 0.44330, 0.18486),
    float3(0.39652, -0.20697, 0.36690),
    float3(-0.17548, -0.43967, 0.37873),
    float3(-0.43398, 0.23545, 0.39894),
    float3(0.38506, 0.52976, 0.10981),
    float3(0.21850, 0.47303, 0.45861),
    float3(0.38303, -0.19507, 0.58383),
    float3(-0.16839, 0.73136, 0.09628),
    float3(0.57309, -0.31397, 0.44227),
    float3(0.63704, 0.42369, 0.30131),
    float3(0.62962, 0.07169, 0.57585),
    float3(-0.55895, 0.50363, 0.47732),
    float3(-0.03731, -0.88326, 0.27745),
    float3(0.93776, -0.10148, 0.19357)
};
float SsaoChunkPassMt(float2 uv, float3 viewPos, float3 viewNrm, float2 noiseScale) {
    float3 rv = gNoise.Sample(gPointWrap, uv * noiseScale).xyz * 2.0 - 1.0;
    float3 t = normalize(rv - viewNrm * dot(rv, viewNrm));
    float3x3 tbn = float3x3(t, cross(viewNrm, t), viewNrm);
    float occ = 0.0;
    [unroll]
    for (int i = 0; i < 48; ++i) {
        float3 sp = viewPos + mul(kSsaoKernelChunkPassMt[i], tbn) * 0.5;
        float4 pp = mul(gProj, float4(sp, 1.0));
        float2 suv = pp.xy / pp.w * float2(0.5, -0.5) + 0.5;
        float d = gLinearDepth.SampleLevel(gPointClamp, suv, 0);
        occ += (d <= sp.z - 0.02 ? 1.0 : 0.0) * smoothstep(0.0, 1.0, 0.75 / abs(viewPos.z - d));
    }
    return 1.0 - occ / 48.0;
}

static const float2 kPoisson43F1[128] = {
    float2(-0.35768, 0.85667), float2(0.66450, -0.11759), float2(-0.15943, -0.53484),
    float2(-0.02806, 0.07435), float2(-0.36966, -0.34647), float2(0.48120, 0.59141),
    float2(0.71127, -0.38479), float2(-0.15198, 0.84837), float2(0.23219, -0.74592),
    float2(0.41662, -0.28894), float2(-0.62031, 0.10200), float2(-0.22400, -0.63871),
    float2(-0.20063, 0.16816), float2(0.07866, -0.77413), float2(0.06269, -0.68966),
    float2(0.77359, -0.05481), float2(0.16992, -0.21107), float2(-0.14713, 0.62560),
    float2(-0.07093, 0.37092), float2(0.11940, 0.88511), float2(-0.06513, 0.97551),
    float2(-0.07000, 0.82684), float2(0.11009, 0.17731), float2(0.49576, 0.54671),
    float2(-0.14594, -0.81342), float2(0.82826, 0.34703), float2(-0.18400, -0.48359),
    float2(0.79385, -0.55083), float2(-0.39057, -0.88635), float2(0.65605, -0.25437),
    float2(-0.89148, -0.27254), float2(0.70341, -0.68533), float2(0.06532, -0.81948),
    float2(-0.43482, -0.73705), float2(0.19527, 0.20547), float2(-0.67298, 0.73569),
    float2(0.38634, 0.12165), float2(-0.42157, -0.38350), float2(0.83410, 0.23005),
    float2(-0.38573, -0.68255), float2(0.19976, -0.87225), float2(-0.14769, 0.28830),
    float2(0.04549, -0.32117), float2(-0.61417, -0.23729), float2(-0.43661, 0.81741),
    float2(-0.14702, 0.09223), float2(0.53477, 0.04768), float2(-0.57389, 0.25197),
    float2(0.25228, -0.93075), float2(-0.11961, 0.33599), float2(0.12500, -0.28773),
    float2(-0.58774, 0.74370), float2(0.15237, 0.46507), float2(0.35732, 0.55537),
    float2(-0.42102, -0.39016), float2(0.63071, 0.23902), float2(-0.61081, -0.14282),
    float2(-0.66720, 0.48078), float2(-0.31409, 0.61189), float2(0.17972, 0.93614),
    float2(0.08036, 0.95350), float2(0.20580, 0.18463), float2(0.31519, -0.61434),
    float2(0.27438, -0.34349), float2(0.37969, -0.09961), float2(0.15126, 0.52803),
    float2(-0.49628, -0.10175), float2(-0.03863, -0.62338), float2(-0.48009, 0.32621),
    float2(-0.15976, 0.26048), float2(-0.30757, 0.47328), float2(-0.20393, -0.91855),
    float2(-0.77501, -0.62979), float2(-0.01442, 0.80777), float2(0.21076, 0.47491),
    float2(0.81874, -0.54772), float2(0.09767, -0.96483), float2(-0.50951, -0.77834),
    float2(-0.77475, -0.11464), float2(-0.91252, -0.29435), float2(0.58535, 0.76494),
    float2(0.00985, -0.63775), float2(-0.40361, -0.57065), float2(0.04518, 0.76383),
    float2(-0.64096, -0.47701), float2(0.05729, 0.53882), float2(0.19986, -0.65718),
    float2(-0.34561, -0.40626), float2(-0.04345, 0.53155), float2(0.91920, -0.07315),
    float2(0.77262, -0.12644), float2(0.76547, -0.42581), float2(-0.96776, -0.07372),
    float2(-0.36623, -0.16434), float2(-0.50078, 0.12007), float2(-0.73720, 0.57722),
    float2(-0.30511, -0.19918), float2(0.65616, -0.10386), float2(-0.09065, -0.57611),
    float2(-0.12258, 0.97520), float2(0.92779, 0.35181), float2(-0.46086, 0.38728),
    float2(0.21884, -0.39608), float2(0.89959, -0.18237), float2(0.53496, 0.33309),
    float2(0.68562, -0.71426), float2(0.24286, -0.04433), float2(-0.01592, -0.04961),
    float2(-0.92300, 0.38224), float2(0.06738, -0.45525), float2(0.71605, -0.34737),
    float2(0.71534, -0.33494), float2(-0.05442, -0.03158), float2(-0.36699, -0.34334),
    float2(0.78749, 0.29732), float2(0.18018, 0.68145), float2(0.43608, -0.34205),
    float2(0.41377, 0.62897), float2(-0.93979, 0.02130), float2(-0.41623, 0.67490),
    float2(0.30545, 0.44783), float2(0.48356, -0.64812), float2(0.20049, -0.88168),
    float2(-0.08827, -0.17788), float2(-0.20394, -0.22634), float2(0.17666, -0.67359),
    float2(-0.18407, -0.01628), float2(-0.17753, -0.20692)
};

#define TILE_BatchCullSparse 32
groupshared uint gMinZBatchCullSparse, gMaxZBatchCullSparse, gCountBatchCullSparse;
groupshared uint gListBatchCullSparse[256];
[numthreads(TILE_BatchCullSparse, TILE_BatchCullSparse, 1)]
void MainBatchCullSparse(uint3 gid : SV_GroupID, uint3 tid : SV_GroupThreadID, uint gi : SV_GroupIndex) {
    if (gi == 0) { gMinZBatchCullSparse = 0x7F7FFFFF; gMaxZBatchCullSparse = 0; gCountBatchCullSparse = 0; }
    GroupMemoryBarrierWithGroupSync();
    uint2 px = gid.xy * TILE_BatchCullSparse + tid.xy;
    float z = gDepth.Load(int3(px, 0));
    InterlockedMin(gMinZBatchCullSparse, asuint(z));
    InterlockedMax(gMaxZBatchCullSparse, asuint(z));
    GroupMemoryBarrierWithGroupSync();
    float zmin = asfloat(gMinZBatchCullSparse), zmax = asfloat(gMaxZBatchCullSparse);
    for (uint i = gi; i < gLightCount; i += TILE_BatchCullSparse * TILE_BatchCullSparse) {
        Light l = gLights[i];
        float dz = l.viewPos.z;
        if (dz + l.radius < zmin || dz - l.radius > zmax) continue;
        uint slot;
        InterlockedAdd(gCountBatchCullSparse, 1, slot);
        if (slot < 256) gListBatchCullSparse[slot] = i;
    }
    GroupMemoryBarrierWithGroupSync();
    if (gi == 0) {
        uint tileIdx = gid.y * gTilesX + gid.x;
        gTileCounts[tileIdx] = min(gCountBatchCullSparse, 256u);
    }
    for (uint j = gi; j < min(gCountBatchCullSparse, 256u); j += TILE_BatchCullSparse * TILE_BatchCullSparse)
        gTileLights[(gid.y * gTilesX + gid.x) * 256 + j] = gListBatchCullSparse[j];
}

struct VsOutCursorPassDense { float4 pos : SV_Position; float2 uv : TEXCOORD0; };
VsOutCursorPassDense FullscreenCursorPassDense(uint id : SV_VertexID) {
    VsOutCursorPassDense o;
    o.uv = float2((id << 1) & 2, id & 2);
    o.pos = float4(o.uv * float2(2, -2) + float2(-1, 1), 1, 1);
    return o;
}

float3 KarisBucketPassEx(float3 c) { return c / (1.0 + dot(c, float3(0.2126, 0.7152, 0.0722))); }
float3 DownBucketPassEx(Texture2D src, SamplerState s, float2 uv, float2 texel) {
    float3 a = src.Sample(s, uv + texel * float2(-2, -2)).rgb, b = src.Sample(s, uv + texel * float2(0, -2)).rgb, c = src.Sample(s, uv + texel * float2(2, -2)).rgb;
    float3 d = src.Sample(s, uv + texel * float2(-1, -1)).rgb, e = src.Sample(s, uv + texel * float2(1, -1)).rgb;
    float3 f = src.Sample(s, uv + texel * float2(-2, 0)).rgb, g = src.Sample(s, uv).rgb, h = src.Sample(s, uv + texel * float2(2, 0)).rgb;
    float3 i = src.Sample(s, uv + texel * float2(-1, 1)).rgb, j = src.Sample(s, uv + texel * float2(1, 1)).rgb;
    float3 k = src.Sample(s, uv + texel * float2(-2, 2)).rgb, l = src.Sample(s, uv + texel * float2(0, 2)).rgb, m = src.Sample(s, uv + texel * float2(2, 2)).rgb;
    float3 g0 = KarisBucketPassEx((a + b + f + g) * 0.25), g1 = KarisBucketPassEx((b + c + g + h) * 0.25), g2 = KarisBucketPassEx((f + g + k + l) * 0.25), g3 = KarisBucketPassEx((g + h + l + m) * 0.25), g4 = KarisBucketPassEx((d + e + i + j) * 0.25);
    return g0 * 0.125 + g1 * 0.125 + g2 * 0.125 + g3 * 0.125 + g4 * 0.5;
}
float3 UpBucketPassEx(Texture2D src, SamplerState s, float2 uv, float2 texel, float radius) {
    float4 o = texel.xyxy * float4(1, 1, -1, 0) * radius;
    float3 sum = src.Sample(s, uv - o.xy).rgb + 2 * src.Sample(s, uv - o.wy).rgb + src.Sample(s, uv + o.zy).rgb;
    sum += 2 * src.Sample(s, uv - o.xw).rgb + 4 * src.Sample(s, uv).rgb + 2 * src.Sample(s, uv + o.xw).rgb;
    sum += src.Sample(s, uv - o.zy).rgb + 2 * src.Sample(s, uv + o.wy).rgb + src.Sample(s, uv + o.xy).rgb;
    return sum * (1.0 / 16.0) * 1.02;
}

static const float2 kPoissonAACB[48] = {
    float2(0.16591, 0.17227), float2(0.22620, -0.70077), float2(-0.20607, 0.08161),
    float2(-0.06993, -0.24786), float2(0.96171, 0.02388), float2(0.13149, 0.73525),
    float2(-0.55617, 0.62906), float2(0.44831, -0.38219), float2(0.25088, -0.52295),
    float2(-0.25186, -0.08206), float2(-0.68785, -0.26415), float2(0.69096, -0.72034),
    float2(-0.66034, -0.30534), float2(-0.75264, -0.06094), float2(0.07429, -0.95780),
    float2(0.33307, 0.67373), float2(0.78378, -0.58506), float2(-0.45317, 0.45323),
    float2(-0.63651, -0.58993), float2(-0.81180, 0.02552), float2(-0.87499, -0.02300),
    float2(-0.80943, -0.23803), float2(0.17895, -0.55348), float2(0.87982, -0.47093),
    float2(0.34657, -0.33095), float2(0.32021, -0.37053), float2(0.07727, 0.06031),
    float2(0.50178, -0.81736), float2(-0.23549, 0.45087), float2(0.11098, -0.90609),
    float2(0.00644, -0.13108), float2(-0.57848, 0.78178), float2(0.08214, 0.71425),
    float2(-0.07456, -0.02615), float2(0.43080, 0.67003), float2(0.23983, -0.41731),
    float2(-0.48147, 0.64972), float2(0.06432, 0.34335), float2(0.38228, 0.03784),
    float2(-0.02957, -0.89300), float2(-0.32002, -0.72974), float2(-0.33975, 0.11829),
    float2(-0.70096, -0.67190), float2(0.89706, -0.42477), float2(0.38054, 0.68063),
    float2(-0.32416, -0.03058), float2(0.02057, 0.45521), float2(0.39239, 0.71115)
};

static const float2 kPoissonC983[32] = {
    float2(0.68075, -0.63245), float2(0.71535, -0.34998), float2(-0.47301, 0.53274),
    float2(0.39292, -0.28007), float2(0.72213, 0.66461), float2(-0.72106, 0.52126),
    float2(-0.21477, -0.01161), float2(-0.08887, 0.34207), float2(0.06300, -0.89022),
    float2(-0.74012, -0.41234), float2(-0.48504, -0.75117), float2(0.92911, 0.01237),
    float2(-0.26873, 0.56913), float2(-0.60143, 0.30747), float2(-0.01036, 0.92148),
    float2(-0.39004, -0.17651), float2(-0.11975, 0.65252), float2(0.33711, -0.39568),
    float2(-0.18061, 0.18216), float2(-0.51533, -0.22036), float2(0.89955, 0.32601),
    float2(0.46877, 0.33497), float2(-0.22167, -0.22359), float2(-0.30396, -0.31412),
    float2(0.42349, -0.85088), float2(-0.60300, 0.37933), float2(-0.50081, -0.44127),
    float2(0.13512, 0.58248), float2(-0.23882, -0.14343), float2(-0.37669, -0.92482),
    float2(-0.34050, 0.49292), float2(0.28808, 0.18308)
};

float3 KarisTokenPass(float3 c) { return c / (1.0 + dot(c, float3(0.2126, 0.7152, 0.0722))); }
float3 DownTokenPass(Texture2D src, SamplerState s, float2 uv, float2 texel) {
    float3 a = src.Sample(s, uv + texel * float2(-2, -2)).rgb, b = src.Sample(s, uv + texel * float2(0, -2)).rgb, c = src.Sample(s, uv + texel * float2(2, -2)).rgb;
    float3 d = src.Sample(s, uv + texel * float2(-1, -1)).rgb, e = src.Sample(s, uv + texel * float2(1, -1)).rgb;
    float3 f = src.Sample(s, uv + texel * float2(-2, 0)).rgb, g = src.Sample(s, uv).rgb, h = src.Sample(s, uv + texel * float2(2, 0)).rgb;
    float3 i = src.Sample(s, uv + texel * float2(-1, 1)).rgb, j = src.Sample(s, uv + texel * float2(1, 1)).rgb;
    float3 k = src.Sample(s, uv + texel * float2(-2, 2)).rgb, l = src.Sample(s, uv + texel * float2(0, 2)).rgb, m = src.Sample(s, uv + texel * float2(2, 2)).rgb;
    float3 g0 = KarisTokenPass((a + b + f + g) * 0.25), g1 = KarisTokenPass((b + c + g + h) * 0.25), g2 = KarisTokenPass((f + g + k + l) * 0.25), g3 = KarisTokenPass((g + h + l + m) * 0.25), g4 = KarisTokenPass((d + e + i + j) * 0.25);
    return g0 * 0.125 + g1 * 0.125 + g2 * 0.125 + g3 * 0.125 + g4 * 0.5;
}
float3 UpTokenPass(Texture2D src, SamplerState s, float2 uv, float2 texel, float radius) {
    float4 o = texel.xyxy * float4(1, 1, -1, 0) * radius;
    float3 sum = src.Sample(s, uv - o.xy).rgb + 2 * src.Sample(s, uv - o.wy).rgb + src.Sample(s, uv + o.zy).rgb;
    sum += 2 * src.Sample(s, uv - o.xw).rgb + 4 * src.Sample(s, uv).rgb + 2 * src.Sample(s, uv + o.xw).rgb;
    sum += src.Sample(s, uv - o.zy).rgb + 2 * src.Sample(s, uv + o.wy).rgb + src.Sample(s, uv + o.xy).rgb;
    return sum * 0.0625;
}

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
    return sum * 0.0625;
}

