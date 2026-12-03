// permutations/shader_232.hlsl -- ath shader 41.30-beta
#include "/Engine/Global/common.ush"
#define MSAA_X4 1
#define USE_MOTION_VECTORS 0
float3 KarisFramePass(float3 c) { return c / (1.0 + dot(c, float3(0.2126, 0.7152, 0.0722))); }
float3 DownFramePass(Texture2D src, SamplerState s, float2 uv, float2 texel) {
    float3 a = src.Sample(s, uv + texel * float2(-2, -2)).rgb, b = src.Sample(s, uv + texel * float2(0, -2)).rgb, c = src.Sample(s, uv + texel * float2(2, -2)).rgb;
    float3 d = src.Sample(s, uv + texel * float2(-1, -1)).rgb, e = src.Sample(s, uv + texel * float2(1, -1)).rgb;
    float3 f = src.Sample(s, uv + texel * float2(-2, 0)).rgb, g = src.Sample(s, uv).rgb, h = src.Sample(s, uv + texel * float2(2, 0)).rgb;
    float3 i = src.Sample(s, uv + texel * float2(-1, 1)).rgb, j = src.Sample(s, uv + texel * float2(1, 1)).rgb;
    float3 k = src.Sample(s, uv + texel * float2(-2, 2)).rgb, l = src.Sample(s, uv + texel * float2(0, 2)).rgb, m = src.Sample(s, uv + texel * float2(2, 2)).rgb;
    float3 g0 = KarisFramePass((a + b + f + g) * 0.25), g1 = KarisFramePass((b + c + g + h) * 0.25), g2 = KarisFramePass((f + g + k + l) * 0.25), g3 = KarisFramePass((g + h + l + m) * 0.25), g4 = KarisFramePass((d + e + i + j) * 0.25);
    return g0 * 0.125 + g1 * 0.125 + g2 * 0.125 + g3 * 0.125 + g4 * 0.5;
}
float3 UpFramePass(Texture2D src, SamplerState s, float2 uv, float2 texel, float radius) {
    float4 o = texel.xyxy * float4(1, 1, -1, 0) * radius;
    float3 sum = src.Sample(s, uv - o.xy).rgb + 2 * src.Sample(s, uv - o.wy).rgb + src.Sample(s, uv + o.zy).rgb;
    sum += 2 * src.Sample(s, uv - o.xw).rgb + 4 * src.Sample(s, uv).rgb + 2 * src.Sample(s, uv + o.xw).rgb;
    sum += src.Sample(s, uv - o.zy).rgb + 2 * src.Sample(s, uv + o.wy).rgb + src.Sample(s, uv + o.xy).rgb;
    return sum * (1.0 / 16.0);
}

float3 KarisTilePassEx(float3 c) { return c / (1.0 + dot(c, float3(0.2126, 0.7152, 0.0722))); }
float3 DownTilePassEx(Texture2D src, SamplerState s, float2 uv, float2 texel) {
    float3 a = src.Sample(s, uv + texel * float2(-2, -2)).rgb, b = src.Sample(s, uv + texel * float2(0, -2)).rgb, c = src.Sample(s, uv + texel * float2(2, -2)).rgb;
    float3 d = src.Sample(s, uv + texel * float2(-1, -1)).rgb, e = src.Sample(s, uv + texel * float2(1, -1)).rgb;
    float3 f = src.Sample(s, uv + texel * float2(-2, 0)).rgb, g = src.Sample(s, uv).rgb, h = src.Sample(s, uv + texel * float2(2, 0)).rgb;
    float3 i = src.Sample(s, uv + texel * float2(-1, 1)).rgb, j = src.Sample(s, uv + texel * float2(1, 1)).rgb;
    float3 k = src.Sample(s, uv + texel * float2(-2, 2)).rgb, l = src.Sample(s, uv + texel * float2(0, 2)).rgb, m = src.Sample(s, uv + texel * float2(2, 2)).rgb;
    float3 g0 = KarisTilePassEx((a + b + f + g) * 0.25), g1 = KarisTilePassEx((b + c + g + h) * 0.25), g2 = KarisTilePassEx((f + g + k + l) * 0.25), g3 = KarisTilePassEx((g + h + l + m) * 0.25), g4 = KarisTilePassEx((d + e + i + j) * 0.25);
    return g0 * 0.125 + g1 * 0.125 + g2 * 0.125 + g3 * 0.125 + g4 * 0.5;
}
float3 UpTilePassEx(Texture2D src, SamplerState s, float2 uv, float2 texel, float radius) {
    float4 o = texel.xyxy * float4(1, 1, -1, 0) * radius;
    float3 sum = src.Sample(s, uv - o.xy).rgb + 2 * src.Sample(s, uv - o.wy).rgb + src.Sample(s, uv + o.zy).rgb;
    sum += 2 * src.Sample(s, uv - o.xw).rgb + 4 * src.Sample(s, uv).rgb + 2 * src.Sample(s, uv + o.xw).rgb;
    sum += src.Sample(s, uv - o.zy).rgb + 2 * src.Sample(s, uv + o.wy).rgb + src.Sample(s, uv + o.xy).rgb;
    return sum * (1.0 / 16.0);
}

#define TILE_BoneCullMt 8
groupshared uint gMinZBoneCullMt, gMaxZBoneCullMt, gCountBoneCullMt;
groupshared uint gListBoneCullMt[128];
[numthreads(TILE_BoneCullMt, TILE_BoneCullMt, 1)]
void MainBoneCullMt(uint3 gid : SV_GroupID, uint3 tid : SV_GroupThreadID, uint gi : SV_GroupIndex) {
    if (gi == 0) { gMinZBoneCullMt = 0x7F7FFFFF; gMaxZBoneCullMt = 0; gCountBoneCullMt = 0; }
    GroupMemoryBarrierWithGroupSync();
    uint2 px = gid.xy * TILE_BoneCullMt + tid.xy;
    float z = gDepth.Load(int3(px, 0));
    InterlockedMin(gMinZBoneCullMt, asuint(z));
    InterlockedMax(gMaxZBoneCullMt, asuint(z));
    GroupMemoryBarrierWithGroupSync();
    float zmin = asfloat(gMinZBoneCullMt), zmax = asfloat(gMaxZBoneCullMt);
    for (uint i = gi; i < gLightCount; i += TILE_BoneCullMt * TILE_BoneCullMt) {
        Light l = gLights[i];
        float dz = l.viewPos.z;
        if (dz + l.radius < zmin || dz - l.radius > zmax) continue;
        uint slot;
        InterlockedAdd(gCountBoneCullMt, 1, slot);
        if (slot < 128) gListBoneCullMt[slot] = i;
    }
    GroupMemoryBarrierWithGroupSync();
    if (gi == 0) {
        uint tileIdx = gid.y * gTilesX + gid.x;
        gTileCounts[tileIdx] = min(gCountBoneCullMt, 128u);
    }
    for (uint j = gi; j < min(gCountBoneCullMt, 128u); j += TILE_BoneCullMt * TILE_BoneCullMt)
        gTileLights[(gid.y * gTilesX + gid.x) * 128 + j] = gListBoneCullMt[j];
}

struct PacketPassOut {
    float4 Albedo   : SV_Target0;
    float4 Normal   : SV_Target1;
    float4 Material : SV_Target2;
    float2 Velocity : SV_Target3;
};
float2 OctWrapPacketPass(float2 v) { return (1.0 - abs(v.yx)) * float2(v.x >= 0 ? 1 : -1, v.y >= 0 ? 1 : -1); }
float2 OctEncodePacketPass(float3 n) {
    n /= (abs(n.x) + abs(n.y) + abs(n.z));
    n.xy = n.z >= 0 ? n.xy : OctWrapPacketPass(n.xy);
    return n.xy * 0.5 + 0.5;
}
PacketPassOut MainPacketPass(float4 pos : SV_Position, float3 nrm : NORMAL, float2 uv : TEXCOORD0, float4 curClip : TEXCOORD1, float4 prevClip : TEXCOORD2) {
    PacketPassOut o;
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(4.0, 2.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 1.05, albedo.a);
    o.Normal = float4(OctEncodePacketPass(n), saturate(gRoughnessScale * 1.1), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.25, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
    return o;
}

static const float2 kPoisson322F[128] = {
    float2(-0.90024, -0.35570), float2(-0.29518, 0.78778), float2(-0.51294, -0.24757),
    float2(-0.25724, 0.87639), float2(-0.55368, -0.59974), float2(0.25624, 0.50827),
    float2(-0.23612, 0.63971), float2(0.12058, -0.39517), float2(-0.14345, 0.12775),
    float2(-0.28307, 0.04595), float2(-0.99415, -0.02015), float2(-0.10984, 0.79326),
    float2(0.74639, 0.52792), float2(0.99008, -0.06254), float2(0.61611, 0.54083),
    float2(0.15997, -0.69406), float2(0.31854, -0.74110), float2(-0.63091, 0.17494),
    float2(-0.33453, 0.01118), float2(0.28292, 0.01992), float2(0.97819, 0.16316),
    float2(-0.06486, 0.95535), float2(0.26712, -0.67200), float2(-0.83405, -0.32535),
    float2(0.42066, 0.13055), float2(-0.48166, 0.07363), float2(-0.10930, 0.09711),
    float2(-0.40137, -0.71892), float2(-0.35723, -0.81147), float2(0.70449, -0.27672),
    float2(-0.31350, 0.63844), float2(0.51943, 0.25033), float2(0.32990, 0.67892),
    float2(-0.58588, 0.52304), float2(0.29707, -0.58391), float2(-0.71666, 0.47090),
    float2(-0.49650, -0.06796), float2(0.36363, 0.74856), float2(-0.27887, 0.12042),
    float2(0.25893, 0.50814), float2(0.07475, -0.45416), float2(0.63852, -0.03164),
    float2(0.65633, 0.19567), float2(0.59271, 0.36323), float2(-0.05002, -0.79733),
    float2(0.28589, 0.15685), float2(0.52864, -0.17362), float2(-0.00252, -0.32257),
    float2(-0.74022, 0.13273), float2(-0.40777, -0.53118), float2(0.13761, -0.76716),
    float2(0.43686, -0.77407), float2(0.75054, -0.05823), float2(0.16270, 0.75365),
    float2(-0.27336, -0.81734), float2(-0.31452, 0.85194), float2(-0.22766, -0.78579),
    float2(0.41552, 0.48932), float2(0.59124, -0.75774), float2(0.14956, 0.44016),
    float2(-0.26155, 0.14088), float2(0.01945, -0.84211), float2(0.40317, -0.21534),
    float2(-0.72972, 0.63169), float2(-0.39327, 0.54855), float2(-0.33425, -0.52687),
    float2(-0.01781, 0.83239), float2(0.16142, 0.67271), float2(0.31609, 0.32983),
    float2(0.20773, 0.15362), float2(-0.57974, 0.77786), float2(0.59901, -0.37657),
    float2(0.57713, 0.44312), float2(0.60544, -0.51515), float2(0.94668, 0.07959),
    float2(0.30128, 0.02303), float2(0.60172, -0.77896), float2(-0.56251, -0.61050),
    float2(-0.03332, 0.69648), float2(0.02254, -0.87736), float2(0.40481, 0.37470),
    float2(-0.16442, 0.41435), float2(-0.50901, -0.24844), float2(-0.38276, 0.43170),
    float2(0.55099, -0.59406), float2(-0.16242, 0.42472), float2(-0.40118, 0.82568),
    float2(0.74138, -0.52831), float2(0.38427, 0.33180), float2(-0.33949, 0.56380),
    float2(0.20775, -0.61913), float2(0.32612, -0.57011), float2(-0.22363, -0.45406),
    float2(0.67582, 0.61672), float2(0.37473, 0.77598), float2(-0.39814, 0.22190),
    float2(0.04864, 0.98778), float2(0.27827, 0.23796), float2(0.69558, 0.04788),
    float2(-0.22846, 0.58014), float2(-0.88992, -0.07854), float2(-0.58908, 0.34270),
    float2(0.99023, -0.05566), float2(-0.02967, 0.91996), float2(0.82701, 0.17551),
    float2(0.58513, 0.53957), float2(0.91757, 0.12571), float2(0.32494, -0.00980),
    float2(-0.81332, 0.46834), float2(-0.70730, 0.58179), float2(-0.07632, 0.41514),
    float2(-0.82978, -0.15065), float2(-0.25611, 0.91761), float2(0.10328, -0.48832),
    float2(-0.77224, 0.44334), float2(0.80892, -0.53936), float2(-0.64409, -0.54184),
    float2(-0.24351, 0.41320), float2(0.53977, -0.69034), float2(-0.65882, -0.09619),
    float2(-0.04319, 0.83612), float2(0.88416, 0.07360), float2(0.70595, 0.54335),
    float2(-0.82854, -0.02656), float2(0.71198, 0.00232), float2(-0.27401, -0.25275),
    float2(0.60911, 0.37871), float2(0.53165, 0.52365)
};

#define TILE_FenceCull 16
groupshared uint gMinZFenceCull, gMaxZFenceCull, gCountFenceCull;
groupshared uint gListFenceCull[128];
[numthreads(TILE_FenceCull, TILE_FenceCull, 1)]
void MainFenceCull(uint3 gid : SV_GroupID, uint3 tid : SV_GroupThreadID, uint gi : SV_GroupIndex) {
    if (gi == 0) { gMinZFenceCull = 0x7F7FFFFF; gMaxZFenceCull = 0; gCountFenceCull = 0; }
    GroupMemoryBarrierWithGroupSync();
    uint2 px = gid.xy * TILE_FenceCull + tid.xy;
    float z = gDepth.Load(int3(px, 0));
    InterlockedMin(gMinZFenceCull, asuint(z));
    InterlockedMax(gMaxZFenceCull, asuint(z));
    GroupMemoryBarrierWithGroupSync();
    float zmin = asfloat(gMinZFenceCull), zmax = asfloat(gMaxZFenceCull);
    for (uint i = gi; i < gLightCount; i += TILE_FenceCull * TILE_FenceCull) {
        Light l = gLights[i];
        float dz = l.viewPos.z;
        if (dz + l.radius < zmin || dz - l.radius > zmax) continue;
        uint slot;
        InterlockedAdd(gCountFenceCull, 1, slot);
        if (slot < 128) gListFenceCull[slot] = i;
    }
    GroupMemoryBarrierWithGroupSync();
    if (gi == 0) {
        uint tileIdx = gid.y * gTilesX + gid.x;
        gTileCounts[tileIdx] = min(gCountFenceCull, 128u);
    }
    for (uint j = gi; j < min(gCountFenceCull, 128u); j += TILE_FenceCull * TILE_FenceCull)
        gTileLights[(gid.y * gTilesX + gid.x) * 128 + j] = gListFenceCull[j];
}

struct SocketPassOut {
    float4 Albedo   : SV_Target0;
    float4 Normal   : SV_Target1;
    float4 Material : SV_Target2;
    float2 Velocity : SV_Target3;
};
float2 OctWrapSocketPass(float2 v) { return (1.0 - abs(v.yx)) * float2(v.x >= 0 ? 1 : -1, v.y >= 0 ? 1 : -1); }
float2 OctEncodeSocketPass(float3 n) {
    n /= (abs(n.x) + abs(n.y) + abs(n.z));
    n.xy = n.z >= 0 ? n.xy : OctWrapSocketPass(n.xy);
    return n.xy * 0.5 + 0.5;
}
SocketPassOut MainSocketPass(float4 pos : SV_Position, float3 nrm : NORMAL, float2 uv : TEXCOORD0, float4 curClip : TEXCOORD1, float4 prevClip : TEXCOORD2) {
    SocketPassOut o;
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(2.0, 1.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 0.98, albedo.a);
    o.Normal = float4(OctEncodeSocketPass(n), saturate(gRoughnessScale * 0.9), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.25, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
    return o;
}

static const float2 kPoisson0354[128] = {
    float2(0.70641, 0.14291), float2(0.61838, 0.01629), float2(0.91082, -0.06416),
    float2(0.40071, -0.30102), float2(0.11932, -0.21825), float2(0.23200, 0.84678),
    float2(0.11084, 0.90769), float2(-0.94835, -0.23016), float2(0.34816, -0.05817),
    float2(-0.30234, 0.29970), float2(0.36187, -0.12389), float2(-0.40992, 0.89967),
    float2(0.95717, -0.13313), float2(-0.23127, 0.39243), float2(0.68670, 0.70952),
    float2(-0.86289, 0.24479), float2(-0.47007, 0.09010), float2(0.33588, -0.44386),
    float2(-0.06770, -0.28454), float2(-0.13892, 0.74572), float2(0.41147, -0.32951),
    float2(-0.59186, 0.13167), float2(0.39067, 0.15410), float2(0.36315, 0.24891),
    float2(0.27290, 0.93295), float2(-0.57582, 0.59774), float2(-0.38344, -0.34547),
    float2(-0.13315, 0.54328), float2(0.67033, 0.61263), float2(0.65815, 0.56824),
    float2(0.07921, 0.72437), float2(-0.11376, 0.95090), float2(0.30986, -0.70174),
    float2(-0.21478, -0.32356), float2(0.14427, 0.90607), float2(-0.24238, -0.40689),
    float2(0.37764, -0.08453), float2(0.86730, -0.12294), float2(-0.11340, -0.54126),
    float2(-0.44428, 0.74124), float2(0.56538, 0.70022), float2(-0.60152, -0.18231),
    float2(-0.27819, 0.17134), float2(0.33104, -0.36385), float2(0.20604, 0.07313),
    float2(0.37157, 0.55722), float2(-0.32617, -0.29976), float2(-0.41382, 0.72379),
    float2(0.88033, -0.21705), float2(0.07332, 0.11827), float2(0.04032, 0.26914),
    float2(0.46859, 0.46619), float2(-0.47128, 0.56544), float2(0.78160, -0.16695),
    float2(0.03956, -0.67029), float2(0.43360, -0.65397), float2(0.31636, -0.49298),
    float2(-0.35839, -0.56982), float2(0.86504, -0.29523), float2(0.72167, -0.51337),
    float2(0.02421, -0.68437), float2(-0.75322, 0.53702), float2(-0.41288, -0.13769),
    float2(0.26332, 0.47815), float2(-0.33355, -0.02844), float2(-0.76783, 0.08530),
    float2(0.42820, -0.69887), float2(0.49308, 0.39517), float2(-0.42230, 0.53206),
    float2(-0.31344, 0.35359), float2(-0.31185, 0.47690), float2(-0.75731, 0.51494),
    float2(0.18223, -0.15642), float2(-0.44896, 0.68550), float2(-0.19415, 0.12094),
    float2(-0.74453, -0.43219), float2(-0.66858, 0.69476), float2(-0.29166, 0.80303),
    float2(-0.27507, 0.85177), float2(0.17205, 0.75706), float2(-0.18764, -0.87807),
    float2(-0.51163, 0.85344), float2(0.08447, -0.36242), float2(-0.35821, -0.73086),
    float2(0.57400, 0.28966), float2(0.41012, 0.69635), float2(0.30231, 0.52640),
    float2(-0.49716, 0.57673), float2(-0.62187, 0.72638), float2(0.47992, 0.55840),
    float2(-0.24797, 0.52211), float2(-0.59602, 0.31138), float2(-0.76568, -0.10523),
    float2(0.57317, 0.09230), float2(0.33420, 0.88940), float2(-0.41681, -0.87834),
    float2(-0.07268, -0.84192), float2(0.32786, 0.11308), float2(-0.56726, -0.63422),
    float2(0.34359, -0.26204), float2(-0.04307, -0.23911), float2(0.85814, -0.48275),
    float2(-0.65263, -0.67806), float2(0.59650, 0.39267), float2(0.39107, 0.69632),
    float2(0.81489, -0.41145), float2(-0.61701, 0.06309), float2(0.32095, 0.39038),
    float2(0.30720, -0.64390), float2(0.67069, -0.60358), float2(-0.77437, 0.10733),
    float2(0.45798, 0.80707), float2(0.83413, 0.40172), float2(-0.66862, 0.27866),
    float2(-0.47721, 0.78596), float2(0.08064, -0.22688), float2(-0.20462, 0.23992),
    float2(-0.51959, 0.28437), float2(0.80675, 0.24010), float2(-0.37529, 0.22886),
    float2(-0.59810, 0.19463), float2(-0.65429, -0.14672), float2(-0.24855, 0.08011),
    float2(-0.56739, 0.62373), float2(0.83951, 0.41165), float2(0.41309, 0.23839),
    float2(-0.05767, -0.68540), float2(-0.10771, -0.21343)
};

static const float2 kPoissonB661[64] = {
    float2(0.87728, 0.44309), float2(-0.33233, -0.22695), float2(-0.32701, -0.72414),
    float2(0.59236, 0.59716), float2(-0.53095, -0.19339), float2(-0.00701, -0.41814),
    float2(0.14537, 0.62341), float2(0.84609, 0.40512), float2(0.54090, -0.42484),
    float2(0.03111, -0.18660), float2(-0.19922, -0.48748), float2(-0.08785, 0.16467),
    float2(0.12456, -0.87498), float2(0.63031, -0.24897), float2(0.78530, -0.29615),
    float2(0.53963, -0.32520), float2(0.70849, 0.31837), float2(0.36493, 0.62967),
    float2(0.43286, 0.22526), float2(0.23869, -0.63866), float2(-0.80377, -0.37514),
    float2(-0.66244, -0.16576), float2(-0.21801, -0.16934), float2(-0.51927, 0.34739),
    float2(0.56036, 0.43112), float2(-0.74398, 0.29731), float2(-0.09630, -0.89018),
    float2(0.46953, 0.16495), float2(-0.41098, -0.24378), float2(-0.12968, 0.53773),
    float2(0.46698, 0.75930), float2(0.94377, 0.31136), float2(-0.61001, 0.15969),
    float2(0.22974, 0.05236), float2(-0.83955, -0.24406), float2(0.23187, -0.92065),
    float2(-0.26828, -0.43275), float2(0.89857, -0.15467), float2(-0.12192, 0.00098),
    float2(0.66645, 0.52775), float2(-0.54227, 0.33806), float2(0.51804, -0.71206),
    float2(0.22914, -0.79240), float2(-0.21549, 0.46093), float2(0.21163, -0.08270),
    float2(0.80278, 0.45411), float2(0.37901, 0.50523), float2(0.43478, -0.01197),
    float2(0.32782, 0.27524), float2(-0.25740, 0.42109), float2(-0.49644, 0.73111),
    float2(0.44665, -0.24849), float2(0.39368, -0.33260), float2(0.28701, 0.52497),
    float2(-0.53018, -0.00195), float2(0.28792, -0.28856), float2(-0.62507, 0.53691),
    float2(0.60019, 0.21065), float2(0.22053, 0.96108), float2(0.53811, 0.62925),
    float2(-0.93113, 0.30380), float2(0.34878, 0.21147), float2(0.45973, -0.44949),
    float2(0.45218, -0.09553)
};

struct NodePassOut {
    float4 Albedo   : SV_Target0;
    float4 Normal   : SV_Target1;
    float4 Material : SV_Target2;
    float2 Velocity : SV_Target3;
};
float2 OctWrapNodePass(float2 v) { return (1.0 - abs(v.yx)) * float2(v.x >= 0 ? 1 : -1, v.y >= 0 ? 1 : -1); }
float2 OctEncodeNodePass(float3 n) {
    n /= (abs(n.x) + abs(n.y) + abs(n.z));
    n.xy = n.z >= 0 ? n.xy : OctWrapNodePass(n.xy);
    return n.xy * 0.5 + 0.5;
}
NodePassOut MainNodePass(float4 pos : SV_Position, float3 nrm : NORMAL, float2 uv : TEXCOORD0, float4 curClip : TEXCOORD1, float4 prevClip : TEXCOORD2) {
    NodePassOut o;
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(2.0, 4.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 1.0, albedo.a);
    o.Normal = float4(OctEncodeNodePass(n), saturate(gRoughnessScale * 1.0), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.0, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
    return o;
}

struct TicketPassOut {
    float4 Albedo   : SV_Target0;
    float4 Normal   : SV_Target1;
    float4 Material : SV_Target2;
    float2 Velocity : SV_Target3;
};
float2 OctWrapTicketPass(float2 v) { return (1.0 - abs(v.yx)) * float2(v.x >= 0 ? 1 : -1, v.y >= 0 ? 1 : -1); }
float2 OctEncodeTicketPass(float3 n) {
    n /= (abs(n.x) + abs(n.y) + abs(n.z));
    n.xy = n.z >= 0 ? n.xy : OctWrapTicketPass(n.xy);
    return n.xy * 0.5 + 0.5;
}
TicketPassOut MainTicketPass(float4 pos : SV_Position, float3 nrm : NORMAL, float2 uv : TEXCOORD0, float4 curClip : TEXCOORD1, float4 prevClip : TEXCOORD2) {
    TicketPassOut o;
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(4.0, 2.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 1.05, albedo.a);
    o.Normal = float4(OctEncodeTicketPass(n), saturate(gRoughnessScale * 1.1), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.25, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
    return o;
}

float3 AcesBucketPass(float3 x) { return saturate((x * (2.312 * x + 0.027)) / (x * (2.419 * x + 0.635) + 0.121)); }
float3 HableBucketPass(float3 x) {
    const float A = 0.123, B = 0.497, C = 0.105, D = 0.185, E = 0.021, F = 0.299;
    return ((x * (A * x + C * B) + D * E) / (x * (A * x + B) + D * F)) - E / F;
}
float3 TonemapBucketPass(float3 hdr, float exposure, Texture3D lut, SamplerState s) {
    float3 c = hdr * exposure;
    c = lerp(AcesBucketPass(c), HableBucketPass(c) / HableBucketPass(float3(10.60, 10.14, 10.74)), 0.27);
    c = pow(c, 1.0 / 2.2);
    return lut.Sample(s, c * (31.0 / 32.0) + 0.5 / 32.0).rgb;
}

struct LayerPassExOut {
    float4 Albedo   : SV_Target0;
    float4 Normal   : SV_Target1;
    float4 Material : SV_Target2;
    float2 Velocity : SV_Target3;
};
float2 OctWrapLayerPassEx(float2 v) { return (1.0 - abs(v.yx)) * float2(v.x >= 0 ? 1 : -1, v.y >= 0 ? 1 : -1); }
float2 OctEncodeLayerPassEx(float3 n) {
    n /= (abs(n.x) + abs(n.y) + abs(n.z));
    n.xy = n.z >= 0 ? n.xy : OctWrapLayerPassEx(n.xy);
    return n.xy * 0.5 + 0.5;
}
LayerPassExOut MainLayerPassEx(float4 pos : SV_Position, float3 nrm : NORMAL, float2 uv : TEXCOORD0, float4 curClip : TEXCOORD1, float4 prevClip : TEXCOORD2) {
    LayerPassExOut o;
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(4.0, 4.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 0.98, albedo.a);
    o.Normal = float4(OctEncodeLayerPassEx(n), saturate(gRoughnessScale * 1.1), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.0, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
    return o;
}

#define TILE_CellCull 16
groupshared uint gMinZCellCull, gMaxZCellCull, gCountCellCull;
groupshared uint gListCellCull[256];
[numthreads(TILE_CellCull, TILE_CellCull, 1)]
void MainCellCull(uint3 gid : SV_GroupID, uint3 tid : SV_GroupThreadID, uint gi : SV_GroupIndex) {
    if (gi == 0) { gMinZCellCull = 0x7F7FFFFF; gMaxZCellCull = 0; gCountCellCull = 0; }
    GroupMemoryBarrierWithGroupSync();
    uint2 px = gid.xy * TILE_CellCull + tid.xy;
    float z = gDepth.Load(int3(px, 0));
    InterlockedMin(gMinZCellCull, asuint(z));
    InterlockedMax(gMaxZCellCull, asuint(z));
    GroupMemoryBarrierWithGroupSync();
    float zmin = asfloat(gMinZCellCull), zmax = asfloat(gMaxZCellCull);
    for (uint i = gi; i < gLightCount; i += TILE_CellCull * TILE_CellCull) {
        Light l = gLights[i];
        float dz = l.viewPos.z;
        if (dz + l.radius < zmin || dz - l.radius > zmax) continue;
        uint slot;
        InterlockedAdd(gCountCellCull, 1, slot);
        if (slot < 256) gListCellCull[slot] = i;
    }
    GroupMemoryBarrierWithGroupSync();
    if (gi == 0) {
        uint tileIdx = gid.y * gTilesX + gid.x;
        gTileCounts[tileIdx] = min(gCountCellCull, 256u);
    }
    for (uint j = gi; j < min(gCountCellCull, 256u); j += TILE_CellCull * TILE_CellCull)
        gTileLights[(gid.y * gTilesX + gid.x) * 256 + j] = gListCellCull[j];
}

struct VsOutBucketPassLite { float4 pos : SV_Position; float2 uv : TEXCOORD0; };
VsOutBucketPassLite FullscreenBucketPassLite(uint id : SV_VertexID) {
    VsOutBucketPassLite o;
    o.uv = float2((id << 1) & 2, id & 2);
    o.pos = float4(o.uv * float2(2, -2) + float2(-1, 1), 0.5, 1);
    return o;
}

static const float2 kPoissonC534[128] = {
    float2(0.72205, 0.33105), float2(0.68577, 0.39626), float2(-0.34485, 0.32443),
    float2(-0.78526, 0.49471), float2(-0.29860, 0.84201), float2(-0.04281, 0.14401),
    float2(0.56841, -0.74251), float2(0.07270, 0.66579), float2(-0.41174, 0.30950),
    float2(-0.13976, -0.74047), float2(-0.39886, -0.30384), float2(0.18274, -0.55969),
    float2(0.72806, -0.35600), float2(0.60650, -0.38202), float2(-0.75036, 0.00671),
    float2(-0.03738, 0.79943), float2(-0.13640, 0.17172), float2(-0.36316, 0.89594),
    float2(0.45790, -0.22537), float2(0.68993, 0.47888), float2(0.75943, -0.63557),
    float2(-0.18996, 0.36557), float2(0.45780, -0.35656), float2(-0.00779, -0.08408),
    float2(0.21632, -0.10739), float2(0.22957, -0.60471), float2(0.40385, -0.64160),
    float2(-0.14411, -0.81880), float2(-0.04343, -0.53194), float2(0.55571, 0.25886),
    float2(-0.46226, 0.66367), float2(0.60893, 0.28764), float2(-0.22038, -0.32686),
    float2(-0.80183, 0.27571), float2(0.50029, -0.51447), float2(0.18519, -0.14565),
    float2(-0.44289, 0.15982), float2(0.41831, 0.41184), float2(-0.07023, -0.78138),
    float2(0.45902, 0.13270), float2(0.63332, -0.69321), float2(0.41620, -0.56788),
    float2(-0.83004, -0.43129), float2(-0.89138, 0.16406), float2(0.76003, 0.58800),
    float2(0.40402, 0.53035), float2(0.39372, 0.68382), float2(0.56578, -0.73318),
    float2(0.07271, -0.78304), float2(0.05235, -0.37201), float2(0.65471, 0.25520),
    float2(-0.53840, 0.81781), float2(-0.70738, 0.56310), float2(0.07965, 0.99041),
    float2(0.53575, 0.54250), float2(-0.03373, -0.41452), float2(0.57960, -0.01674),
    float2(0.80998, 0.58438), float2(-0.47177, -0.51854), float2(0.23963, -0.58693),
    float2(0.35988, 0.07650), float2(0.32761, 0.79909), float2(-0.84871, 0.01721),
    float2(0.09668, -0.42064), float2(0.62637, 0.00795), float2(0.45501, 0.47248),
    float2(0.43266, -0.40830), float2(0.24943, 0.01871), float2(-0.92067, -0.32808),
    float2(-0.10404, 0.25386), float2(-0.85593, -0.48090), float2(-0.22886, -0.88418),
    float2(-0.05329, -0.42917), float2(-0.55832, 0.12856), float2(0.80478, 0.10544),
    float2(0.25332, 0.75539), float2(0.05991, 0.99511), float2(0.00198, -0.19881),
    float2(-0.63166, 0.20161), float2(-0.65535, -0.04712), float2(-0.46350, -0.72830),
    float2(0.28793, 0.20667), float2(-0.58792, -0.42146), float2(-0.35750, -0.24489),
    float2(-0.39791, 0.75092), float2(0.15682, -0.03883), float2(-0.30148, -0.23518),
    float2(-0.39100, -0.20665), float2(0.18466, -0.79772), float2(-0.37371, 0.81435),
    float2(0.13920, 0.88150), float2(-0.49013, 0.28864), float2(-0.36619, 0.76523),
    float2(0.23281, 0.20513), float2(-0.87730, 0.02991), float2(0.01582, -0.39631),
    float2(0.10644, -0.83222), float2(-0.67238, 0.44738), float2(0.24341, -0.01999),
    float2(-0.92417, 0.23699), float2(0.39496, -0.37017), float2(0.39231, -0.13474),
    float2(-0.51208, 0.28372), float2(0.85820, -0.30926), float2(0.51403, 0.63839),
    float2(-0.10932, 0.17485), float2(0.56853, -0.44416), float2(0.21565, 0.03983),
    float2(-0.28089, -0.37535), float2(0.78951, 0.02316), float2(0.62527, 0.11159),
    float2(-0.46218, 0.74138), float2(-0.51663, -0.45688), float2(0.21720, -0.78539),
    float2(-0.09699, 0.68177), float2(0.19847, -0.19486), float2(0.48591, 0.25783),
    float2(0.05242, -0.67945), float2(0.45939, 0.57875), float2(-0.51108, 0.52587),
    float2(-0.32127, -0.77849), float2(0.84913, 0.12013), float2(-0.02764, -0.92364),
    float2(-0.24391, -0.63524), float2(0.15458, -0.80015), float2(0.77363, -0.57688),
    float2(0.02483, 0.67227), float2(0.14533, -0.84679)
};

static const float2 kPoisson3FC0[64] = {
    float2(0.58562, 0.18035), float2(0.78153, 0.43417), float2(-0.07306, -0.41428),
    float2(-0.22744, -0.49502), float2(-0.87952, 0.41326), float2(-0.71441, 0.52053),
    float2(0.19471, -0.19566), float2(0.27867, -0.30332), float2(0.63907, -0.45639),
    float2(-0.83192, -0.20056), float2(0.38478, -0.17419), float2(-0.69594, -0.34975),
    float2(0.50251, -0.25342), float2(-0.24713, 0.00897), float2(0.66313, 0.61265),
    float2(0.35040, -0.63594), float2(0.48402, -0.11551), float2(0.05293, -0.79390),
    float2(0.06124, 0.02074), float2(0.80563, -0.02825), float2(-0.29282, 0.38238),
    float2(0.21906, -0.65281), float2(0.06054, 0.12075), float2(-0.03941, 0.13607),
    float2(-0.28941, -0.87196), float2(-0.34892, 0.52203), float2(-0.33517, 0.34150),
    float2(0.14334, -0.13957), float2(-0.25425, -0.62030), float2(0.78218, -0.17815),
    float2(0.01217, 0.24440), float2(0.14640, -0.95283), float2(0.05041, -0.92180),
    float2(0.14922, 0.55630), float2(0.42172, 0.61829), float2(0.33004, 0.13535),
    float2(0.77842, 0.25725), float2(-0.04275, -0.72562), float2(-0.32543, -0.57230),
    float2(0.34215, 0.05677), float2(0.03210, 0.10082), float2(0.75851, -0.47663),
    float2(0.55421, 0.60539), float2(-0.30815, -0.45631), float2(-0.70547, -0.49785),
    float2(-0.87395, -0.07015), float2(-0.56179, 0.05029), float2(0.05300, -0.83775),
    float2(-0.63940, 0.16300), float2(0.07336, -0.60727), float2(0.33744, -0.06640),
    float2(0.46355, 0.69356), float2(-0.39740, -0.59358), float2(0.29913, 0.33922),
    float2(-0.79131, -0.04113), float2(-0.21185, 0.87329), float2(0.16946, 0.88444),
    float2(-0.59561, -0.11393), float2(-0.69357, -0.45007), float2(-0.26339, 0.22985),
    float2(-0.94803, -0.08848), float2(-0.71660, 0.11205), float2(-0.25450, -0.81481),
    float2(0.76599, -0.32603)
};

