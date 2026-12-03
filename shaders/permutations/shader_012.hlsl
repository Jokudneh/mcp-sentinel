// permutations/shader_012.hlsl -- ath shader 41.30-beta
#include "/Engine/Global/common.ush"
#define QUALITY_LOW 1
#define USE_PARALLAX 0
#define MSAA_X4 0
float3 KarisIslandPass(float3 c) { return c / (1.0 + dot(c, float3(0.2126, 0.7152, 0.0722))); }
float3 DownIslandPass(Texture2D src, SamplerState s, float2 uv, float2 texel) {
    float3 a = src.Sample(s, uv + texel * float2(-2, -2)).rgb, b = src.Sample(s, uv + texel * float2(0, -2)).rgb, c = src.Sample(s, uv + texel * float2(2, -2)).rgb;
    float3 d = src.Sample(s, uv + texel * float2(-1, -1)).rgb, e = src.Sample(s, uv + texel * float2(1, -1)).rgb;
    float3 f = src.Sample(s, uv + texel * float2(-2, 0)).rgb, g = src.Sample(s, uv).rgb, h = src.Sample(s, uv + texel * float2(2, 0)).rgb;
    float3 i = src.Sample(s, uv + texel * float2(-1, 1)).rgb, j = src.Sample(s, uv + texel * float2(1, 1)).rgb;
    float3 k = src.Sample(s, uv + texel * float2(-2, 2)).rgb, l = src.Sample(s, uv + texel * float2(0, 2)).rgb, m = src.Sample(s, uv + texel * float2(2, 2)).rgb;
    float3 g0 = KarisIslandPass((a + b + f + g) * 0.25), g1 = KarisIslandPass((b + c + g + h) * 0.25), g2 = KarisIslandPass((f + g + k + l) * 0.25), g3 = KarisIslandPass((g + h + l + m) * 0.25), g4 = KarisIslandPass((d + e + i + j) * 0.25);
    return g0 * 0.125 + g1 * 0.125 + g2 * 0.125 + g3 * 0.125 + g4 * 0.5;
}
float3 UpIslandPass(Texture2D src, SamplerState s, float2 uv, float2 texel, float radius) {
    float4 o = texel.xyxy * float4(1, 1, -1, 0) * radius;
    float3 sum = src.Sample(s, uv - o.xy).rgb + 2 * src.Sample(s, uv - o.wy).rgb + src.Sample(s, uv + o.zy).rgb;
    sum += 2 * src.Sample(s, uv - o.xw).rgb + 4 * src.Sample(s, uv).rgb + 2 * src.Sample(s, uv + o.xw).rgb;
    sum += src.Sample(s, uv - o.zy).rgb + 2 * src.Sample(s, uv + o.wy).rgb + src.Sample(s, uv + o.xy).rgb;
    return sum * 0.0625;
}

float3 KarisPacketPassLocal(float3 c) { return c / (1.0 + dot(c, float3(0.2126, 0.7152, 0.0722))); }
float3 DownPacketPassLocal(Texture2D src, SamplerState s, float2 uv, float2 texel) {
    float3 a = src.Sample(s, uv + texel * float2(-2, -2)).rgb, b = src.Sample(s, uv + texel * float2(0, -2)).rgb, c = src.Sample(s, uv + texel * float2(2, -2)).rgb;
    float3 d = src.Sample(s, uv + texel * float2(-1, -1)).rgb, e = src.Sample(s, uv + texel * float2(1, -1)).rgb;
    float3 f = src.Sample(s, uv + texel * float2(-2, 0)).rgb, g = src.Sample(s, uv).rgb, h = src.Sample(s, uv + texel * float2(2, 0)).rgb;
    float3 i = src.Sample(s, uv + texel * float2(-1, 1)).rgb, j = src.Sample(s, uv + texel * float2(1, 1)).rgb;
    float3 k = src.Sample(s, uv + texel * float2(-2, 2)).rgb, l = src.Sample(s, uv + texel * float2(0, 2)).rgb, m = src.Sample(s, uv + texel * float2(2, 2)).rgb;
    float3 g0 = KarisPacketPassLocal((a + b + f + g) * 0.25), g1 = KarisPacketPassLocal((b + c + g + h) * 0.25), g2 = KarisPacketPassLocal((f + g + k + l) * 0.25), g3 = KarisPacketPassLocal((g + h + l + m) * 0.25), g4 = KarisPacketPassLocal((d + e + i + j) * 0.25);
    return g0 * 0.125 + g1 * 0.125 + g2 * 0.125 + g3 * 0.125 + g4 * 0.5;
}
float3 UpPacketPassLocal(Texture2D src, SamplerState s, float2 uv, float2 texel, float radius) {
    float4 o = texel.xyxy * float4(1, 1, -1, 0) * radius;
    float3 sum = src.Sample(s, uv - o.xy).rgb + 2 * src.Sample(s, uv - o.wy).rgb + src.Sample(s, uv + o.zy).rgb;
    sum += 2 * src.Sample(s, uv - o.xw).rgb + 4 * src.Sample(s, uv).rgb + 2 * src.Sample(s, uv + o.xw).rgb;
    sum += src.Sample(s, uv - o.zy).rgb + 2 * src.Sample(s, uv + o.wy).rgb + src.Sample(s, uv + o.xy).rgb;
    return sum * (1.0 / 16.0) * 1.02;
}

static const float2 kPoisson6FDF[16] = {
    float2(0.43508, -0.82478), float2(0.64681, -0.40131), float2(0.19832, -0.58234),
    float2(-0.22209, -0.55849), float2(0.47649, 0.82526), float2(0.12758, -0.67034),
    float2(0.04898, -0.18136), float2(-0.47827, 0.08867), float2(0.15002, 0.22190),
    float2(0.14127, -0.72682), float2(0.61862, -0.05027), float2(0.62262, -0.61682),
    float2(0.37846, 0.21592), float2(-0.28711, -0.27812), float2(0.04028, 0.27937),
    float2(-0.65644, -0.57953)
};

static const float3 kSsaoKernelSlotPassLocal[64] = {
    float3(-0.07465, 0.01486, 0.06485),
    float3(-0.00596, 0.07671, 0.06422),
    float3(0.05381, -0.00670, 0.08506),
    float3(0.03752, 0.05349, 0.07830),
    float3(-0.06539, -0.00019, 0.08024),
    float3(-0.01857, -0.08401, 0.06104),
    float3(0.02665, 0.09525, 0.04315),
    float3(-0.08185, -0.03430, 0.06628),
    float3(0.03842, -0.07167, 0.07999),
    float3(-0.08166, -0.08464, 0.00657),
    float3(0.05179, 0.06226, 0.09121),
    float3(0.06464, -0.10644, 0.02273),
    float3(0.01268, 0.03985, 0.12482),
    float3(-0.10283, 0.08737, 0.02446),
    float3(-0.12545, 0.06627, 0.01842),
    float3(-0.11842, 0.06768, 0.06105),
    float3(0.10039, -0.10110, 0.06414),
    float3(0.00116, 0.13803, 0.08763),
    float3(-0.11773, -0.10724, 0.06281),
    float3(-0.16559, -0.04762, 0.04969),
    float3(-0.05510, 0.16908, 0.06065),
    float3(-0.02710, -0.10903, 0.16170),
    float3(-0.07320, 0.18722, 0.04657),
    float3(0.04987, 0.19310, 0.08357),
    float3(0.01901, -0.18870, 0.12395),
    float3(-0.05573, 0.04878, 0.22548),
    float3(-0.24592, 0.00262, 0.03589),
    float3(0.18783, -0.17917, 0.01762),
    float3(0.03549, -0.15752, 0.21922),
    float3(0.06151, -0.04144, 0.27496),
    float3(0.05016, -0.20932, 0.20574),
    float3(0.08914, -0.27409, 0.11725),
    float3(0.08220, -0.08860, 0.30169),
    float3(0.15056, -0.16250, 0.25698),
    float3(-0.03321, 0.28275, 0.21040),
    float3(-0.26940, -0.23825, 0.08330),
    float3(0.09423, -0.36840, 0.05868),
    float3(-0.04986, 0.31566, 0.24190),
    float3(0.11056, 0.39734, 0.06344),
    float3(-0.21477, 0.16450, 0.33962),
    float3(0.01599, -0.14453, 0.42751),
    float3(-0.18989, -0.32453, 0.28093),
    float3(0.35770, -0.03376, 0.32964),
    float3(0.49316, 0.03565, 0.10879),
    float3(0.06347, 0.51326, 0.09259),
    float3(-0.09941, 0.43604, 0.31138),
    float3(0.33599, -0.33349, 0.30831),
    float3(-0.19493, 0.35306, 0.42428),
    float3(0.32174, 0.26763, 0.43863),
    float3(-0.37433, 0.35061, 0.36164),
    float3(-0.03858, -0.62047, 0.18744),
    float3(-0.51203, -0.18990, 0.39075),
    float3(0.43247, 0.16144, 0.51840),
    float3(-0.57214, -0.31946, 0.29153),
    float3(0.14546, -0.50391, 0.52305),
    float3(0.42023, 0.49352, 0.40567),
    float3(-0.45859, 0.45218, 0.45590),
    float3(0.18028, -0.19072, 0.77042),
    float3(0.81685, 0.04736, 0.18627),
    float3(-0.15448, -0.80441, 0.27759),
    float3(0.45256, 0.54800, 0.53739),
    float3(0.68997, 0.06339, 0.60160),
    float3(0.61765, 0.47592, 0.53322),
    float3(-0.61475, 0.73846, 0.14742)
};
float SsaoSlotPassLocal(float2 uv, float3 viewPos, float3 viewNrm, float2 noiseScale) {
    float3 rv = gNoise.Sample(gPointWrap, uv * noiseScale).xyz * 2.0 - 1.0;
    float3 t = normalize(rv - viewNrm * dot(rv, viewNrm));
    float3x3 tbn = float3x3(t, cross(viewNrm, t), viewNrm);
    float occ = 0.0;
    [unroll]
    for (int i = 0; i < 64; ++i) {
        float3 sp = viewPos + mul(kSsaoKernelSlotPassLocal[i], tbn) * 0.75;
        float4 pp = mul(gProj, float4(sp, 1.0));
        float2 suv = pp.xy / pp.w * float2(0.5, -0.5) + 0.5;
        float d = gLinearDepth.SampleLevel(gPointClamp, suv, 0);
        occ += (d <= sp.z - 0.04 ? 1.0 : 0.0) * smoothstep(0.0, 1.0, 0.5 / abs(viewPos.z - d));
    }
    return 1.0 - occ / 64.0;
}

#define TILE_ShardCull 32
groupshared uint gMinZShardCull, gMaxZShardCull, gCountShardCull;
groupshared uint gListShardCull[256];
[numthreads(TILE_ShardCull, TILE_ShardCull, 1)]
void MainShardCull(uint3 gid : SV_GroupID, uint3 tid : SV_GroupThreadID, uint gi : SV_GroupIndex) {
    if (gi == 0) { gMinZShardCull = 0x7F7FFFFF; gMaxZShardCull = 0; gCountShardCull = 0; }
    GroupMemoryBarrierWithGroupSync();
    uint2 px = gid.xy * TILE_ShardCull + tid.xy;
    float z = gDepth.Load(int3(px, 0));
    InterlockedMin(gMinZShardCull, asuint(z));
    InterlockedMax(gMaxZShardCull, asuint(z));
    GroupMemoryBarrierWithGroupSync();
    float zmin = asfloat(gMinZShardCull), zmax = asfloat(gMaxZShardCull);
    for (uint i = gi; i < gLightCount; i += TILE_ShardCull * TILE_ShardCull) {
        Light l = gLights[i];
        float dz = l.viewPos.z;
        if (dz + l.radius < zmin || dz - l.radius > zmax) continue;
        uint slot;
        InterlockedAdd(gCountShardCull, 1, slot);
        if (slot < 256) gListShardCull[slot] = i;
    }
    GroupMemoryBarrierWithGroupSync();
    if (gi == 0) {
        uint tileIdx = gid.y * gTilesX + gid.x;
        gTileCounts[tileIdx] = min(gCountShardCull, 256u);
    }
    for (uint j = gi; j < min(gCountShardCull, 256u); j += TILE_ShardCull * TILE_ShardCull)
        gTileLights[(gid.y * gTilesX + gid.x) * 256 + j] = gListShardCull[j];
}

float3 AcesPixelPassOrdered(float3 x) { return saturate((x * (2.316 * x + 0.022)) / (x * (2.340 * x + 0.535) + 0.159)); }
float3 HablePixelPassOrdered(float3 x) {
    const float A = 0.130, B = 0.497, C = 0.088, D = 0.215, E = 0.019, F = 0.302;
    return ((x * (A * x + C * B) + D * E) / (x * (A * x + B) + D * F)) - E / F;
}
float3 TonemapPixelPassOrdered(float3 hdr, float exposure, Texture3D lut, SamplerState s) {
    float3 c = hdr * exposure;
    c = lerp(AcesPixelPassOrdered(c), HablePixelPassOrdered(c) / HablePixelPassOrdered(float3(11.67, 11.76, 10.68)), 0.01);
    c = pow(c, 1.0 / 2.2);
    return lut.Sample(s, c * (31.0 / 32.0) + 0.5 / 32.0).rgb;
}

struct VsOutShardPassOrdered { float4 pos : SV_Position; float2 uv : TEXCOORD0; };
VsOutShardPassOrdered FullscreenShardPassOrdered(uint id : SV_VertexID) {
    VsOutShardPassOrdered o;
    o.uv = float2((id << 1) & 2, id & 2);
    o.pos = float4(o.uv * float2(2, -2) + float2(-1, 1), 1, 1);
    return o;
}

struct VsOutTokenPassLinear { float4 pos : SV_Position; float2 uv : TEXCOORD0; };
VsOutTokenPassLinear FullscreenTokenPassLinear(uint id : SV_VertexID) {
    VsOutTokenPassLinear o;
    o.uv = float2((id << 1) & 2, id & 2);
    o.pos = float4(o.uv * float2(2, -2) + float2(-1, 1), 1, 1);
    return o;
}

#define TILE_NodeCull 8
groupshared uint gMinZNodeCull, gMaxZNodeCull, gCountNodeCull;
groupshared uint gListNodeCull[512];
[numthreads(TILE_NodeCull, TILE_NodeCull, 1)]
void MainNodeCull(uint3 gid : SV_GroupID, uint3 tid : SV_GroupThreadID, uint gi : SV_GroupIndex) {
    if (gi == 0) { gMinZNodeCull = 0x7F7FFFFF; gMaxZNodeCull = 0; gCountNodeCull = 0; }
    GroupMemoryBarrierWithGroupSync();
    uint2 px = gid.xy * TILE_NodeCull + tid.xy;
    float z = gDepth.Load(int3(px, 0));
    InterlockedMin(gMinZNodeCull, asuint(z));
    InterlockedMax(gMaxZNodeCull, asuint(z));
    GroupMemoryBarrierWithGroupSync();
    float zmin = asfloat(gMinZNodeCull), zmax = asfloat(gMaxZNodeCull);
    for (uint i = gi; i < gLightCount; i += TILE_NodeCull * TILE_NodeCull) {
        Light l = gLights[i];
        float dz = l.viewPos.z;
        if (dz + l.radius < zmin || dz - l.radius > zmax) continue;
        uint slot;
        InterlockedAdd(gCountNodeCull, 1, slot);
        if (slot < 512) gListNodeCull[slot] = i;
    }
    GroupMemoryBarrierWithGroupSync();
    if (gi == 0) {
        uint tileIdx = gid.y * gTilesX + gid.x;
        gTileCounts[tileIdx] = min(gCountNodeCull, 512u);
    }
    for (uint j = gi; j < min(gCountNodeCull, 512u); j += TILE_NodeCull * TILE_NodeCull)
        gTileLights[(gid.y * gTilesX + gid.x) * 512 + j] = gListNodeCull[j];
}

struct PacketPassSparseOut {
    float4 Albedo   : SV_Target0;
    float4 Normal   : SV_Target1;
    float4 Material : SV_Target2;
    float2 Velocity : SV_Target3;
};
float2 OctWrapPacketPassSparse(float2 v) { return (1.0 - abs(v.yx)) * float2(v.x >= 0 ? 1 : -1, v.y >= 0 ? 1 : -1); }
float2 OctEncodePacketPassSparse(float3 n) {
    n /= (abs(n.x) + abs(n.y) + abs(n.z));
    n.xy = n.z >= 0 ? n.xy : OctWrapPacketPassSparse(n.xy);
    return n.xy * 0.5 + 0.5;
}
PacketPassSparseOut MainPacketPassSparse(float4 pos : SV_Position, float3 nrm : NORMAL, float2 uv : TEXCOORD0, float4 curClip : TEXCOORD1, float4 prevClip : TEXCOORD2) {
    PacketPassSparseOut o;
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(4.0, 4.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 0.98, albedo.a);
    o.Normal = float4(OctEncodePacketPassSparse(n), saturate(gRoughnessScale * 1.0), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.0, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
    return o;
}

static const float2 kPoisson412B[96] = {
    float2(0.10173, 0.33048), float2(-0.38239, -0.91193), float2(0.54483, -0.68890),
    float2(-0.32671, -0.93787), float2(-0.29267, 0.30965), float2(-0.81905, 0.16419),
    float2(0.25623, 0.25311), float2(-0.95093, -0.16931), float2(-0.72934, 0.00622),
    float2(-0.51049, 0.69481), float2(-0.53987, -0.00989), float2(0.33212, 0.63531),
    float2(0.44629, 0.59769), float2(0.72531, -0.49887), float2(-0.85577, -0.39775),
    float2(-0.01133, -0.37039), float2(-0.13284, 0.28211), float2(-0.35923, 0.80592),
    float2(-0.08224, -0.94634), float2(-0.39889, 0.19575), float2(0.80242, -0.14436),
    float2(0.58528, 0.67448), float2(0.45103, 0.68239), float2(-0.97912, -0.04101),
    float2(-0.35264, -0.16427), float2(0.28216, -0.07313), float2(0.44467, -0.06265),
    float2(-0.44904, -0.05171), float2(-0.35608, -0.53665), float2(0.06170, -0.45533),
    float2(-0.67289, 0.41411), float2(-0.61167, -0.65722), float2(-0.97064, -0.09329),
    float2(-0.02699, 0.37835), float2(0.16729, 0.14526), float2(-0.00169, 0.28434),
    float2(0.67709, 0.02432), float2(0.36142, -0.66870), float2(-0.14095, 0.97114),
    float2(0.29105, -0.29660), float2(0.18977, -0.74816), float2(-0.38954, 0.86148),
    float2(-0.19773, -0.24580), float2(0.46768, -0.18003), float2(0.30666, -0.39007),
    float2(0.55149, -0.44469), float2(-0.64237, -0.57955), float2(-0.24049, -0.19837),
    float2(-0.03430, -0.62625), float2(0.01239, 0.72372), float2(-0.06795, -0.69523),
    float2(-0.30227, -0.93336), float2(0.05519, 0.22512), float2(0.31786, 0.48406),
    float2(0.45650, 0.28954), float2(-0.00127, 0.68542), float2(-0.23768, -0.39075),
    float2(0.92375, -0.35939), float2(0.12780, 0.34429), float2(-0.15485, -0.95384),
    float2(-0.16500, -0.88934), float2(-0.43077, -0.24354), float2(-0.19321, -0.64253),
    float2(0.58561, 0.69547), float2(0.61333, -0.27397), float2(0.39685, 0.49174),
    float2(0.04628, -0.13278), float2(-0.21296, 0.65660), float2(-0.64570, -0.66071),
    float2(0.71760, 0.23413), float2(-0.90927, -0.21100), float2(-0.17560, 0.27083),
    float2(-0.06054, -0.00622), float2(-0.24637, 0.20581), float2(-0.42600, -0.28121),
    float2(0.95689, -0.03660), float2(-0.65895, -0.45477), float2(-0.54285, -0.13496),
    float2(-0.81259, 0.50050), float2(0.35268, 0.46408), float2(0.30379, -0.08222),
    float2(-0.62179, 0.43959), float2(0.69293, -0.22324), float2(-0.52873, -0.69496),
    float2(0.20070, -0.79079), float2(0.35275, -0.73932), float2(0.10272, -0.96125),
    float2(0.27837, 0.25762), float2(0.84737, -0.06945), float2(-0.72259, -0.52312),
    float2(0.45376, -0.10728), float2(0.43866, 0.22333), float2(0.75227, -0.18267),
    float2(0.53109, -0.48451), float2(0.49898, -0.72558), float2(-0.25039, -0.70366)
};

float3 KarisContactPassFast(float3 c) { return c / (1.0 + dot(c, float3(0.2126, 0.7152, 0.0722))); }
float3 DownContactPassFast(Texture2D src, SamplerState s, float2 uv, float2 texel) {
    float3 a = src.Sample(s, uv + texel * float2(-2, -2)).rgb, b = src.Sample(s, uv + texel * float2(0, -2)).rgb, c = src.Sample(s, uv + texel * float2(2, -2)).rgb;
    float3 d = src.Sample(s, uv + texel * float2(-1, -1)).rgb, e = src.Sample(s, uv + texel * float2(1, -1)).rgb;
    float3 f = src.Sample(s, uv + texel * float2(-2, 0)).rgb, g = src.Sample(s, uv).rgb, h = src.Sample(s, uv + texel * float2(2, 0)).rgb;
    float3 i = src.Sample(s, uv + texel * float2(-1, 1)).rgb, j = src.Sample(s, uv + texel * float2(1, 1)).rgb;
    float3 k = src.Sample(s, uv + texel * float2(-2, 2)).rgb, l = src.Sample(s, uv + texel * float2(0, 2)).rgb, m = src.Sample(s, uv + texel * float2(2, 2)).rgb;
    float3 g0 = KarisContactPassFast((a + b + f + g) * 0.25), g1 = KarisContactPassFast((b + c + g + h) * 0.25), g2 = KarisContactPassFast((f + g + k + l) * 0.25), g3 = KarisContactPassFast((g + h + l + m) * 0.25), g4 = KarisContactPassFast((d + e + i + j) * 0.25);
    return g0 * 0.125 + g1 * 0.125 + g2 * 0.125 + g3 * 0.125 + g4 * 0.5;
}
float3 UpContactPassFast(Texture2D src, SamplerState s, float2 uv, float2 texel, float radius) {
    float4 o = texel.xyxy * float4(1, 1, -1, 0) * radius;
    float3 sum = src.Sample(s, uv - o.xy).rgb + 2 * src.Sample(s, uv - o.wy).rgb + src.Sample(s, uv + o.zy).rgb;
    sum += 2 * src.Sample(s, uv - o.xw).rgb + 4 * src.Sample(s, uv).rgb + 2 * src.Sample(s, uv + o.xw).rgb;
    sum += src.Sample(s, uv - o.zy).rgb + 2 * src.Sample(s, uv + o.wy).rgb + src.Sample(s, uv + o.xy).rgb;
    return sum * 0.0625;
}

static const float3 kSsaoKernelLanePass[64] = {
    float3(-0.08925, 0.00983, 0.04402),
    float3(0.09181, -0.01181, 0.03840),
    float3(0.01160, -0.05848, 0.08138),
    float3(-0.05974, 0.06468, 0.05144),
    float3(0.02092, 0.09785, 0.02653),
    float3(0.03886, -0.07477, 0.06346),
    float3(-0.02009, 0.09604, 0.04491),
    float3(-0.06451, -0.01228, 0.08920),
    float3(-0.02030, 0.07902, 0.07971),
    float3(-0.06215, -0.07114, 0.07037),
    float3(-0.07031, -0.04237, 0.09022),
    float3(-0.05123, 0.11358, 0.02237),
    float3(-0.00517, -0.09137, 0.09463),
    float3(0.02987, 0.12753, 0.04061),
    float3(0.10375, 0.07559, 0.06317),
    float3(-0.13881, 0.01606, 0.05297),
    float3(0.04295, -0.00996, 0.14990),
    float3(0.02177, -0.03117, 0.15902),
    float3(-0.08684, 0.13919, 0.04890),
    float3(0.12953, -0.11676, 0.04177),
    float3(0.11303, -0.14005, 0.05396),
    float3(-0.12085, -0.12228, 0.09598),
    float3(0.09194, 0.13922, 0.12143),
    float3(-0.00077, -0.14450, 0.16086),
    float3(0.05156, -0.16688, 0.14430),
    float3(-0.11442, 0.14273, 0.15120),
    float3(0.13628, -0.13387, 0.15899),
    float3(-0.22717, -0.05088, 0.11620),
    float3(-0.13032, 0.23398, 0.04901),
    float3(-0.08661, 0.07591, 0.26047),
    float3(0.17733, -0.08904, 0.22200),
    float3(0.16758, -0.22219, 0.13916),
    float3(-0.15628, -0.17802, 0.22251),
    float3(-0.23477, -0.17633, 0.17001),
    float3(0.11995, -0.07566, 0.32436),
    float3(0.13075, -0.29217, 0.18392),
    float3(0.07063, -0.25753, 0.27701),
    float3(-0.15296, 0.22530, 0.29409),
    float3(-0.33654, -0.22274, 0.10608),
    float3(0.38645, 0.10169, 0.16986),
    float3(-0.15973, -0.29234, 0.30485),
    float3(-0.20754, 0.15545, 0.39123),
    float3(-0.10644, -0.34776, 0.32478),
    float3(0.47292, 0.17604, 0.04087),
    float3(-0.45571, -0.21713, 0.14566),
    float3(-0.30340, -0.05109, 0.44978),
    float3(-0.22488, -0.43053, 0.28850),
    float3(0.41386, -0.28716, 0.29820),
    float3(-0.40123, -0.44959, 0.06648),
    float3(0.01663, 0.20484, 0.59296),
    float3(-0.14153, 0.51679, 0.36675),
    float3(-0.37875, -0.43296, 0.34644),
    float3(-0.22994, -0.01947, 0.65466),
    float3(-0.43867, 0.42911, 0.37125),
    float3(-0.28082, 0.62293, 0.28595),
    float3(0.69272, 0.02373, 0.32296),
    float3(-0.41321, -0.27600, 0.61294),
    float3(0.54904, -0.35223, 0.48673),
    float3(-0.65731, -0.19230, 0.48493),
    float3(0.43310, -0.42934, 0.61326),
    float3(-0.50941, -0.42799, 0.59265),
    float3(-0.08117, -0.81715, 0.40949),
    float3(-0.67609, 0.63308, 0.18558),
    float3(-0.44856, -0.83367, 0.22081)
};
float SsaoLanePass(float2 uv, float3 viewPos, float3 viewNrm, float2 noiseScale) {
    float3 rv = gNoise.Sample(gPointWrap, uv * noiseScale).xyz * 2.0 - 1.0;
    float3 t = normalize(rv - viewNrm * dot(rv, viewNrm));
    float3x3 tbn = float3x3(t, cross(viewNrm, t), viewNrm);
    float occ = 0.0;
    [unroll]
    for (int i = 0; i < 64; ++i) {
        float3 sp = viewPos + mul(kSsaoKernelLanePass[i], tbn) * 0.75;
        float4 pp = mul(gProj, float4(sp, 1.0));
        float2 suv = pp.xy / pp.w * float2(0.5, -0.5) + 0.5;
        float d = gLinearDepth.SampleLevel(gPointClamp, suv, 0);
        occ += (d <= sp.z - 0.02 ? 1.0 : 0.0) * smoothstep(0.0, 1.0, 0.75 / abs(viewPos.z - d));
    }
    return 1.0 - occ / 64.0;
}

struct ChunkPassDenseOut {
    float4 Albedo   : SV_Target0;
    float4 Normal   : SV_Target1;
    float4 Material : SV_Target2;
    float2 Velocity : SV_Target3;
};
float2 OctWrapChunkPassDense(float2 v) { return (1.0 - abs(v.yx)) * float2(v.x >= 0 ? 1 : -1, v.y >= 0 ? 1 : -1); }
float2 OctEncodeChunkPassDense(float3 n) {
    n /= (abs(n.x) + abs(n.y) + abs(n.z));
    n.xy = n.z >= 0 ? n.xy : OctWrapChunkPassDense(n.xy);
    return n.xy * 0.5 + 0.5;
}
ChunkPassDenseOut MainChunkPassDense(float4 pos : SV_Position, float3 nrm : NORMAL, float2 uv : TEXCOORD0, float4 curClip : TEXCOORD1, float4 prevClip : TEXCOORD2) {
    ChunkPassDenseOut o;
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(4.0, 4.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 0.98, albedo.a);
    o.Normal = float4(OctEncodeChunkPassDense(n), saturate(gRoughnessScale * 1.0), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.0, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
    return o;
}

#define TILE_BatchCullPacked 16
groupshared uint gMinZBatchCullPacked, gMaxZBatchCullPacked, gCountBatchCullPacked;
groupshared uint gListBatchCullPacked[128];
[numthreads(TILE_BatchCullPacked, TILE_BatchCullPacked, 1)]
void MainBatchCullPacked(uint3 gid : SV_GroupID, uint3 tid : SV_GroupThreadID, uint gi : SV_GroupIndex) {
    if (gi == 0) { gMinZBatchCullPacked = 0x7F7FFFFF; gMaxZBatchCullPacked = 0; gCountBatchCullPacked = 0; }
    GroupMemoryBarrierWithGroupSync();
    uint2 px = gid.xy * TILE_BatchCullPacked + tid.xy;
    float z = gDepth.Load(int3(px, 0));
    InterlockedMin(gMinZBatchCullPacked, asuint(z));
    InterlockedMax(gMaxZBatchCullPacked, asuint(z));
    GroupMemoryBarrierWithGroupSync();
    float zmin = asfloat(gMinZBatchCullPacked), zmax = asfloat(gMaxZBatchCullPacked);
    for (uint i = gi; i < gLightCount; i += TILE_BatchCullPacked * TILE_BatchCullPacked) {
        Light l = gLights[i];
        float dz = l.viewPos.z;
        if (dz + l.radius < zmin || dz - l.radius > zmax) continue;
        uint slot;
        InterlockedAdd(gCountBatchCullPacked, 1, slot);
        if (slot < 128) gListBatchCullPacked[slot] = i;
    }
    GroupMemoryBarrierWithGroupSync();
    if (gi == 0) {
        uint tileIdx = gid.y * gTilesX + gid.x;
        gTileCounts[tileIdx] = min(gCountBatchCullPacked, 128u);
    }
    for (uint j = gi; j < min(gCountBatchCullPacked, 128u); j += TILE_BatchCullPacked * TILE_BatchCullPacked)
        gTileLights[(gid.y * gTilesX + gid.x) * 128 + j] = gListBatchCullPacked[j];
}

static const float2 kPoisson8389[24] = {
    float2(-0.00266, -0.52669), float2(0.74093, 0.15475), float2(0.01253, 0.84331),
    float2(-0.08214, -0.51768), float2(-0.08792, 0.75712), float2(0.64942, -0.10266),
    float2(-0.59956, -0.44799), float2(-0.46772, -0.53139), float2(0.44401, 0.81541),
    float2(0.29042, 0.33268), float2(0.56772, 0.21389), float2(0.29625, -0.57175),
    float2(-0.04427, 0.16916), float2(-0.03462, -0.38264), float2(0.28197, 0.94541),
    float2(0.79887, -0.38483), float2(-0.73045, 0.19563), float2(0.44331, 0.84699),
    float2(-0.24350, -0.64547), float2(-0.65001, -0.60870), float2(0.30795, 0.60823),
    float2(0.33270, 0.90382), float2(-0.03062, -0.10289), float2(0.43705, -0.00343)
};

struct HandlePassOut {
    float4 Albedo   : SV_Target0;
    float4 Normal   : SV_Target1;
    float4 Material : SV_Target2;
    float2 Velocity : SV_Target3;
};
float2 OctWrapHandlePass(float2 v) { return (1.0 - abs(v.yx)) * float2(v.x >= 0 ? 1 : -1, v.y >= 0 ? 1 : -1); }
float2 OctEncodeHandlePass(float3 n) {
    n /= (abs(n.x) + abs(n.y) + abs(n.z));
    n.xy = n.z >= 0 ? n.xy : OctWrapHandlePass(n.xy);
    return n.xy * 0.5 + 0.5;
}
HandlePassOut MainHandlePass(float4 pos : SV_Position, float3 nrm : NORMAL, float2 uv : TEXCOORD0, float4 curClip : TEXCOORD1, float4 prevClip : TEXCOORD2) {
    HandlePassOut o;
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(1.0, 2.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 0.98, albedo.a);
    o.Normal = float4(OctEncodeHandlePass(n), saturate(gRoughnessScale * 0.9), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.0, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
    return o;
}

static const float2 kPoissonE152[96] = {
    float2(0.50991, -0.78002), float2(0.76839, 0.51096), float2(0.86287, -0.13867),
    float2(-0.11646, 0.59583), float2(-0.12787, -0.77652), float2(0.39397, 0.00060),
    float2(0.49509, -0.60256), float2(0.10860, -0.82562), float2(0.43291, -0.33754),
    float2(-0.12317, 0.78268), float2(0.07724, -0.11443), float2(0.69866, 0.04319),
    float2(0.59788, 0.72040), float2(-0.20493, -0.72895), float2(-0.20858, 0.23303),
    float2(-0.11123, 0.67458), float2(0.74127, -0.24274), float2(0.49538, -0.57385),
    float2(-0.64358, -0.54318), float2(-0.12898, -0.58725), float2(-0.23591, -0.22604),
    float2(-0.95948, 0.26501), float2(0.08748, -0.19078), float2(-0.22008, 0.73056),
    float2(-0.77036, -0.43197), float2(-0.05817, -0.69831), float2(0.42244, -0.10504),
    float2(0.34792, -0.43897), float2(-0.93434, 0.00582), float2(-0.89599, -0.01694),
    float2(-0.15514, 0.00910), float2(-0.37536, 0.72214), float2(0.79057, 0.04992),
    float2(0.35523, 0.84412), float2(-0.16887, 0.66192), float2(0.18284, 0.06386),
    float2(-0.12809, -0.52008), float2(0.63630, -0.53405), float2(0.69117, -0.68047),
    float2(-0.05693, -0.93044), float2(-0.61232, 0.31275), float2(0.42057, 0.72570),
    float2(0.56483, 0.45742), float2(0.29220, -0.07747), float2(0.18131, 0.84388),
    float2(-0.20925, -0.80452), float2(-0.55288, -0.45880), float2(0.51326, -0.35934),
    float2(-0.25688, 0.34124), float2(0.95758, -0.05595), float2(0.43738, -0.48561),
    float2(0.23153, -0.26977), float2(0.22503, -0.91146), float2(-0.50896, 0.36008),
    float2(-0.06486, -0.64720), float2(-0.19094, -0.52072), float2(-0.08889, 0.75591),
    float2(0.26606, 0.89143), float2(0.25540, 0.07421), float2(0.13802, -0.39692),
    float2(0.75513, 0.38257), float2(0.51597, 0.18408), float2(0.23843, -0.51778),
    float2(-0.80092, -0.56820), float2(0.13869, 0.91496), float2(0.71841, 0.18799),
    float2(0.00298, -0.63466), float2(0.49027, 0.24180), float2(-0.50374, 0.74781),
    float2(0.47006, 0.62203), float2(0.21335, 0.02353), float2(-0.17482, 0.92486),
    float2(-0.74640, -0.00361), float2(0.18834, 0.21616), float2(0.53193, -0.61802),
    float2(-0.39758, 0.32782), float2(0.03875, -0.89768), float2(-0.73463, -0.30009),
    float2(-0.50809, -0.32868), float2(0.69924, -0.59816), float2(0.51002, -0.00352),
    float2(0.08584, -0.82970), float2(0.00639, 0.10360), float2(-0.33460, 0.24660),
    float2(0.20445, 0.59505), float2(-0.04006, 0.67125), float2(-0.64893, -0.69979),
    float2(-0.28663, -0.28304), float2(0.04897, 0.15537), float2(0.16019, -0.13677),
    float2(0.03482, -0.89545), float2(0.35596, 0.07226), float2(0.17287, -0.94288),
    float2(0.80273, -0.01352), float2(0.44045, -0.38243), float2(0.89852, -0.32887)
};

