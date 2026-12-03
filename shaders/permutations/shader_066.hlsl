// permutations/shader_066.hlsl -- ath shader 41.30-beta
#include "/Engine/Global/common.ush"
#define QUALITY_LOW 1
#define QUALITY_HIGH 0
#define USE_MOTION_VECTORS 0
static const float2 kPoissonCBCC[48] = {
    float2(0.00807, -0.16393), float2(0.01474, 0.71586), float2(-0.08590, -0.49429),
    float2(0.03416, -0.83292), float2(0.59572, -0.54321), float2(-0.43044, -0.54675),
    float2(-0.70613, 0.59053), float2(0.16904, 0.60002), float2(-0.26446, -0.09370),
    float2(-0.70083, -0.59531), float2(0.04864, 0.29187), float2(0.16784, 0.88592),
    float2(-0.91778, 0.27823), float2(-0.87000, -0.29911), float2(-0.94089, 0.05280),
    float2(0.53683, 0.08694), float2(-0.54829, 0.54614), float2(-0.43305, -0.26772),
    float2(-0.96353, -0.03410), float2(-0.35534, -0.00399), float2(-0.66412, 0.43242),
    float2(-0.53814, -0.38165), float2(0.20021, 0.88000), float2(-0.66350, -0.03941),
    float2(0.30326, 0.61126), float2(0.02950, -0.15660), float2(0.51657, 0.29060),
    float2(0.90073, -0.10728), float2(-0.21482, -0.47443), float2(0.42885, 0.74017),
    float2(0.46188, -0.67896), float2(0.61033, 0.03299), float2(0.34685, -0.35438),
    float2(0.00246, 0.89644), float2(0.39917, 0.28341), float2(-0.17185, -0.52937),
    float2(-0.59066, -0.24284), float2(-0.17575, 0.08121), float2(0.72503, -0.31504),
    float2(-0.02046, -0.28127), float2(0.02333, 0.85355), float2(0.29306, 0.90817),
    float2(-0.14792, 0.36147), float2(-0.32809, -0.13185), float2(-0.27118, 0.35340),
    float2(-0.81633, 0.07643), float2(0.21421, 0.88639), float2(0.75262, 0.50940)
};

static const float2 kPoisson664B[128] = {
    float2(0.48373, 0.53700), float2(-0.09140, 0.73011), float2(-0.45420, 0.39291),
    float2(0.41375, 0.03829), float2(-0.07698, 0.43671), float2(-0.42769, 0.38216),
    float2(-0.76627, 0.49278), float2(0.78308, -0.45225), float2(0.59628, 0.03116),
    float2(-0.14368, -0.22969), float2(0.13382, 0.97625), float2(-0.08055, -0.09292),
    float2(-0.83984, 0.16119), float2(-0.09364, 0.41367), float2(-0.27087, 0.34005),
    float2(-0.46398, -0.05837), float2(0.58902, 0.08335), float2(-0.58028, -0.74991),
    float2(0.70953, 0.28148), float2(-0.08185, -0.53636), float2(-0.17137, 0.10468),
    float2(-0.88024, -0.21729), float2(-0.00644, -0.69632), float2(-0.58108, 0.19695),
    float2(-0.39878, -0.54448), float2(0.43179, 0.37173), float2(0.90176, 0.24596),
    float2(-0.61988, -0.05909), float2(0.34094, 0.12345), float2(-0.57941, 0.72574),
    float2(0.47565, 0.03132), float2(-0.72464, 0.05534), float2(-0.07748, 0.82739),
    float2(-0.04028, 0.89595), float2(-0.52750, 0.34539), float2(-0.73982, -0.11890),
    float2(-0.21430, 0.94314), float2(-0.65074, 0.36599), float2(0.49804, 0.25071),
    float2(0.09071, -0.70081), float2(0.30486, -0.66578), float2(-0.77298, -0.41484),
    float2(0.48526, -0.85705), float2(0.82202, -0.20327), float2(-0.13265, 0.53701),
    float2(-0.03500, -0.70169), float2(0.80533, 0.35048), float2(0.62357, 0.76571),
    float2(-0.14343, -0.88453), float2(0.67136, 0.42171), float2(0.59667, 0.62343),
    float2(-0.07228, -0.34708), float2(-0.03445, -0.51599), float2(-0.00094, -0.65532),
    float2(0.48708, 0.32255), float2(0.83408, -0.24220), float2(-0.02353, 0.01200),
    float2(0.57282, 0.54688), float2(0.11427, 0.40813), float2(-0.82075, -0.34012),
    float2(-0.83536, 0.05510), float2(0.92865, 0.27733), float2(0.83861, -0.07953),
    float2(0.90000, -0.18195), float2(0.39034, -0.32413), float2(-0.13366, -0.66007),
    float2(-0.63971, -0.17327), float2(0.05327, -0.99306), float2(-0.88350, -0.43305),
    float2(-0.80030, 0.13940), float2(0.43131, 0.18131), float2(0.67164, -0.44805),
    float2(0.42283, -0.22298), float2(0.38988, 0.32828), float2(0.20709, -0.22772),
    float2(0.63966, -0.76332), float2(-0.43096, 0.32948), float2(-0.51817, -0.33738),
    float2(-0.43337, 0.11899), float2(0.18591, -0.48551), float2(-0.56558, -0.35246),
    float2(0.50922, -0.17563), float2(0.27691, -0.52540), float2(0.35565, -0.19762),
    float2(0.16439, -0.33996), float2(0.01344, -0.64575), float2(0.56636, -0.79453),
    float2(-0.45941, 0.45696), float2(-0.30019, -0.67608), float2(0.25328, -0.54653),
    float2(0.01772, 0.28148), float2(-0.70962, -0.39971), float2(-0.10168, 0.93053),
    float2(0.86942, 0.30738), float2(-0.45509, 0.54159), float2(-0.07329, 0.92109),
    float2(0.61116, -0.05680), float2(0.18761, -0.08418), float2(-0.35117, -0.03519),
    float2(-0.39450, 0.23641), float2(0.84922, 0.41895), float2(-0.42363, 0.83873),
    float2(0.48446, 0.11245), float2(0.35367, 0.83342), float2(0.71031, -0.45438),
    float2(0.25886, 0.79979), float2(0.18561, -0.24266), float2(-0.31203, -0.76963),
    float2(0.28496, 0.50983), float2(0.64232, -0.42220), float2(-0.06975, -0.13549),
    float2(-0.93583, -0.05113), float2(0.85952, -0.50424), float2(0.62751, 0.23794),
    float2(-0.04985, -0.70021), float2(0.19825, 0.95109), float2(0.69854, 0.56385),
    float2(0.27984, -0.23695), float2(0.42065, -0.54023), float2(0.64926, 0.59896),
    float2(0.58242, -0.03566), float2(-0.68477, -0.00598), float2(-0.58370, 0.58736),
    float2(0.29568, 0.56219), float2(-0.60558, 0.49554), float2(0.05371, -0.38975),
    float2(0.21449, -0.65506), float2(0.63694, 0.29664)
};

static const float2 kPoissonCF82[128] = {
    float2(0.86308, 0.39315), float2(0.53755, -0.12198), float2(-0.35752, 0.82436),
    float2(0.07839, -0.88988), float2(-0.09922, -0.47221), float2(0.10194, 0.67493),
    float2(-0.09141, 0.35405), float2(0.05772, 0.13263), float2(-0.75646, -0.16831),
    float2(0.74085, -0.22186), float2(0.21521, -0.08628), float2(-0.96121, 0.03457),
    float2(-0.91820, 0.37745), float2(0.63459, -0.73365), float2(-0.70213, -0.43103),
    float2(0.02561, -0.68776), float2(-0.62222, -0.32498), float2(-0.04787, 0.35768),
    float2(0.42635, 0.57993), float2(0.39291, -0.90403), float2(0.79815, 0.03378),
    float2(0.79613, -0.31722), float2(-0.26512, -0.65846), float2(-0.64841, 0.65526),
    float2(0.15542, 0.30047), float2(-0.84270, -0.02957), float2(-0.43571, 0.44659),
    float2(-0.03360, -0.55295), float2(-0.77377, 0.53409), float2(0.37346, 0.57824),
    float2(-0.95492, 0.07147), float2(-0.62437, 0.39603), float2(0.40857, 0.04805),
    float2(-0.30710, 0.42088), float2(0.57908, 0.28784), float2(-0.37179, 0.65439),
    float2(-0.02529, -0.87941), float2(-0.38392, 0.17848), float2(-0.16142, -0.25022),
    float2(0.75330, -0.16562), float2(0.12662, -0.34157), float2(-0.92649, -0.06264),
    float2(-0.55811, -0.19895), float2(-0.42679, -0.66280), float2(-0.06088, 0.94650),
    float2(-0.68230, -0.34064), float2(0.35111, -0.63689), float2(0.30862, 0.03210),
    float2(0.61596, 0.07499), float2(-0.06273, 0.14554), float2(-0.52607, 0.59361),
    float2(-0.50362, -0.05081), float2(-0.46041, 0.05819), float2(0.20717, 0.46035),
    float2(-0.10401, 0.88202), float2(0.57719, 0.47752), float2(0.02248, -0.69590),
    float2(-0.20411, 0.90404), float2(0.85817, 0.19031), float2(0.48346, 0.58125),
    float2(0.15573, -0.75144), float2(-0.12693, -0.24081), float2(0.19624, 0.14773),
    float2(-0.41304, 0.72666), float2(0.23503, -0.78297), float2(-0.69079, 0.20425),
    float2(0.08508, 0.79793), float2(0.69218, -0.63041), float2(0.45594, -0.36277),
    float2(-0.51236, 0.04140), float2(0.96314, -0.09999), float2(0.28673, 0.45648),
    float2(-0.11441, 0.35367), float2(0.72187, -0.26365), float2(0.98068, 0.03730),
    float2(-0.05771, -0.90320), float2(0.49003, -0.78709), float2(-0.24665, -0.86055),
    float2(0.19861, -0.97342), float2(-0.13816, 0.87816), float2(-0.69473, -0.00468),
    float2(-0.53695, -0.14619), float2(-0.80440, 0.36247), float2(-0.42123, 0.60863),
    float2(-0.54708, 0.53502), float2(0.07667, -0.47431), float2(-0.31728, 0.16689),
    float2(-0.36892, -0.13267), float2(-0.04171, -0.45863), float2(0.32082, 0.78828),
    float2(-0.23104, 0.06996), float2(-0.52566, -0.55781), float2(0.51036, -0.34620),
    float2(-0.20058, -0.58845), float2(-0.54855, 0.45966), float2(-0.37185, -0.27104),
    float2(-0.62729, 0.06286), float2(-0.35934, 0.71288), float2(0.16534, 0.35778),
    float2(-0.81511, 0.23710), float2(-0.35456, -0.84306), float2(0.06976, 0.33023),
    float2(-0.46606, -0.67598), float2(0.01352, -0.63476), float2(0.36528, 0.20388),
    float2(-0.23416, -0.67132), float2(-0.72823, -0.10248), float2(0.10255, -0.93807),
    float2(0.43092, 0.57422), float2(0.60792, -0.04426), float2(-0.14510, -0.33876),
    float2(0.12076, -0.21145), float2(-0.14152, 0.07884), float2(0.71366, -0.39310),
    float2(0.45357, -0.81930), float2(-0.91573, 0.12747), float2(0.32071, -0.42370),
    float2(0.35020, 0.62622), float2(0.12395, 0.45140), float2(-0.03187, -0.71983),
    float2(0.61194, -0.43360), float2(0.14551, 0.30838), float2(0.23048, -0.03378),
    float2(0.62366, 0.60509), float2(0.30257, 0.19329), float2(0.51670, -0.32375),
    float2(0.25723, 0.66095), float2(0.58923, 0.05915)
};

struct AnchorPassSparseOut {
    float4 Albedo   : SV_Target0;
    float4 Normal   : SV_Target1;
    float4 Material : SV_Target2;
    float2 Velocity : SV_Target3;
};
float2 OctWrapAnchorPassSparse(float2 v) { return (1.0 - abs(v.yx)) * float2(v.x >= 0 ? 1 : -1, v.y >= 0 ? 1 : -1); }
float2 OctEncodeAnchorPassSparse(float3 n) {
    n /= (abs(n.x) + abs(n.y) + abs(n.z));
    n.xy = n.z >= 0 ? n.xy : OctWrapAnchorPassSparse(n.xy);
    return n.xy * 0.5 + 0.5;
}
AnchorPassSparseOut MainAnchorPassSparse(float4 pos : SV_Position, float3 nrm : NORMAL, float2 uv : TEXCOORD0, float4 curClip : TEXCOORD1, float4 prevClip : TEXCOORD2) {
    AnchorPassSparseOut o;
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(1.0, 4.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 1.05, albedo.a);
    o.Normal = float4(OctEncodeAnchorPassSparse(n), saturate(gRoughnessScale * 0.9), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.0, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
    return o;
}

#define TILE_NodeCullOrdered 16
groupshared uint gMinZNodeCullOrdered, gMaxZNodeCullOrdered, gCountNodeCullOrdered;
groupshared uint gListNodeCullOrdered[256];
[numthreads(TILE_NodeCullOrdered, TILE_NodeCullOrdered, 1)]
void MainNodeCullOrdered(uint3 gid : SV_GroupID, uint3 tid : SV_GroupThreadID, uint gi : SV_GroupIndex) {
    if (gi == 0) { gMinZNodeCullOrdered = 0x7F7FFFFF; gMaxZNodeCullOrdered = 0; gCountNodeCullOrdered = 0; }
    GroupMemoryBarrierWithGroupSync();
    uint2 px = gid.xy * TILE_NodeCullOrdered + tid.xy;
    float z = gDepth.Load(int3(px, 0));
    InterlockedMin(gMinZNodeCullOrdered, asuint(z));
    InterlockedMax(gMaxZNodeCullOrdered, asuint(z));
    GroupMemoryBarrierWithGroupSync();
    float zmin = asfloat(gMinZNodeCullOrdered), zmax = asfloat(gMaxZNodeCullOrdered);
    for (uint i = gi; i < gLightCount; i += TILE_NodeCullOrdered * TILE_NodeCullOrdered) {
        Light l = gLights[i];
        float dz = l.viewPos.z;
        if (dz + l.radius < zmin || dz - l.radius > zmax) continue;
        uint slot;
        InterlockedAdd(gCountNodeCullOrdered, 1, slot);
        if (slot < 256) gListNodeCullOrdered[slot] = i;
    }
    GroupMemoryBarrierWithGroupSync();
    if (gi == 0) {
        uint tileIdx = gid.y * gTilesX + gid.x;
        gTileCounts[tileIdx] = min(gCountNodeCullOrdered, 256u);
    }
    for (uint j = gi; j < min(gCountNodeCullOrdered, 256u); j += TILE_NodeCullOrdered * TILE_NodeCullOrdered)
        gTileLights[(gid.y * gTilesX + gid.x) * 256 + j] = gListNodeCullOrdered[j];
}

struct VsOutNodePass { float4 pos : SV_Position; float2 uv : TEXCOORD0; };
VsOutNodePass FullscreenNodePass(uint id : SV_VertexID) {
    VsOutNodePass o;
    o.uv = float2((id << 1) & 2, id & 2);
    o.pos = float4(o.uv * float2(2, -2) + float2(-1, 1), 0.5, 1);
    return o;
}

#define TILE_FenceCullPacked 8
groupshared uint gMinZFenceCullPacked, gMaxZFenceCullPacked, gCountFenceCullPacked;
groupshared uint gListFenceCullPacked[256];
[numthreads(TILE_FenceCullPacked, TILE_FenceCullPacked, 1)]
void MainFenceCullPacked(uint3 gid : SV_GroupID, uint3 tid : SV_GroupThreadID, uint gi : SV_GroupIndex) {
    if (gi == 0) { gMinZFenceCullPacked = 0x7F7FFFFF; gMaxZFenceCullPacked = 0; gCountFenceCullPacked = 0; }
    GroupMemoryBarrierWithGroupSync();
    uint2 px = gid.xy * TILE_FenceCullPacked + tid.xy;
    float z = gDepth.Load(int3(px, 0));
    InterlockedMin(gMinZFenceCullPacked, asuint(z));
    InterlockedMax(gMaxZFenceCullPacked, asuint(z));
    GroupMemoryBarrierWithGroupSync();
    float zmin = asfloat(gMinZFenceCullPacked), zmax = asfloat(gMaxZFenceCullPacked);
    for (uint i = gi; i < gLightCount; i += TILE_FenceCullPacked * TILE_FenceCullPacked) {
        Light l = gLights[i];
        float dz = l.viewPos.z;
        if (dz + l.radius < zmin || dz - l.radius > zmax) continue;
        uint slot;
        InterlockedAdd(gCountFenceCullPacked, 1, slot);
        if (slot < 256) gListFenceCullPacked[slot] = i;
    }
    GroupMemoryBarrierWithGroupSync();
    if (gi == 0) {
        uint tileIdx = gid.y * gTilesX + gid.x;
        gTileCounts[tileIdx] = min(gCountFenceCullPacked, 256u);
    }
    for (uint j = gi; j < min(gCountFenceCullPacked, 256u); j += TILE_FenceCullPacked * TILE_FenceCullPacked)
        gTileLights[(gid.y * gTilesX + gid.x) * 256 + j] = gListFenceCullPacked[j];
}

static const float3 kSsaoKernelBatchPass[32] = {
    float3(0.09129, -0.01870, 0.03629),
    float3(0.08707, -0.04948, 0.01209),
    float3(-0.04111, 0.01865, 0.09315),
    float3(-0.10336, -0.01868, 0.02474),
    float3(-0.00200, -0.05382, 0.10055),
    float3(0.03708, -0.00026, 0.11620),
    float3(-0.01455, -0.10559, 0.07725),
    float3(-0.04773, 0.07803, 0.11000),
    float3(-0.06759, 0.04310, 0.13412),
    float3(-0.08801, -0.08643, 0.11870),
    float3(-0.12653, 0.04646, 0.13089),
    float3(-0.00671, 0.09590, 0.18259),
    float3(0.05533, -0.02451, 0.21833),
    float3(0.02414, -0.21332, 0.12522),
    float3(-0.17511, 0.19677, 0.06890),
    float3(0.27809, 0.09223, 0.05309),
    float3(-0.20632, -0.18855, 0.16585),
    float3(-0.18876, -0.28761, 0.08349),
    float3(-0.25370, -0.24694, 0.15067),
    float3(-0.16076, 0.34031, 0.18021),
    float3(0.42092, -0.12286, 0.10789),
    float3(-0.31487, 0.12058, 0.35223),
    float3(0.23069, 0.46969, 0.04703),
    float3(0.56207, -0.02368, 0.05173),
    float3(-0.24418, 0.50012, 0.24040),
    float3(0.32663, 0.33777, 0.44815),
    float3(-0.22989, -0.57744, 0.30911),
    float3(0.00165, -0.35645, 0.64931),
    float3(-0.46092, -0.11860, 0.62937),
    float3(0.48865, 0.02983, 0.68156),
    float3(-0.46702, -0.68473, 0.32703),
    float3(0.49112, 0.75273, 0.29073)
};
float SsaoBatchPass(float2 uv, float3 viewPos, float3 viewNrm, float2 noiseScale) {
    float3 rv = gNoise.Sample(gPointWrap, uv * noiseScale).xyz * 2.0 - 1.0;
    float3 t = normalize(rv - viewNrm * dot(rv, viewNrm));
    float3x3 tbn = float3x3(t, cross(viewNrm, t), viewNrm);
    float occ = 0.0;
    [unroll]
    for (int i = 0; i < 32; ++i) {
        float3 sp = viewPos + mul(kSsaoKernelBatchPass[i], tbn) * 0.5;
        float4 pp = mul(gProj, float4(sp, 1.0));
        float2 suv = pp.xy / pp.w * float2(0.5, -0.5) + 0.5;
        float d = gLinearDepth.SampleLevel(gPointClamp, suv, 0);
        occ += (d <= sp.z - 0.025 ? 1.0 : 0.0) * smoothstep(0.0, 1.0, 0.5 / abs(viewPos.z - d));
    }
    return 1.0 - occ / 32.0;
}

static const float2 kPoisson52F1[32] = {
    float2(0.18919, 0.75187), float2(0.77521, -0.18996), float2(-0.22625, 0.09479),
    float2(0.20770, 0.35659), float2(0.23157, -0.92106), float2(0.96480, -0.19503),
    float2(-0.32083, -0.03440), float2(0.48267, 0.30338), float2(-0.01906, 0.87087),
    float2(-0.09959, 0.84092), float2(0.71472, 0.34161), float2(0.24239, 0.74051),
    float2(0.40836, 0.63215), float2(-0.24377, 0.45458), float2(0.12639, -0.07885),
    float2(-0.88522, 0.36064), float2(-0.34784, -0.60729), float2(0.18450, 0.03599),
    float2(0.64814, 0.00049), float2(-0.23778, 0.51091), float2(-0.30826, -0.91418),
    float2(-0.48283, -0.62494), float2(-0.87735, -0.21609), float2(0.58637, 0.41285),
    float2(-0.69708, -0.28193), float2(-0.73606, -0.09083), float2(0.69879, -0.61616),
    float2(0.19246, 0.93293), float2(0.24309, 0.24524), float2(0.02549, -0.38080),
    float2(-0.56786, -0.61726), float2(-0.59328, 0.23874)
};

static const float2 kPoisson7CCC[24] = {
    float2(0.25155, -0.29755), float2(-0.51954, 0.25865), float2(-0.77704, 0.18421),
    float2(0.38403, -0.87002), float2(-0.35691, 0.79089), float2(0.93733, -0.11664),
    float2(0.11624, -0.02414), float2(0.57591, -0.05586), float2(0.03231, 0.93533),
    float2(-0.78738, -0.41371), float2(0.27777, -0.13184), float2(0.18658, -0.56867),
    float2(-0.94908, 0.19735), float2(0.66654, -0.30641), float2(-0.43660, 0.83245),
    float2(0.11770, 0.48933), float2(0.13866, 0.58918), float2(-0.19346, 0.40748),
    float2(-0.52424, 0.00641), float2(-0.37434, -0.30959), float2(0.23590, -0.44562),
    float2(-0.89249, 0.42603), float2(0.33465, -0.03697), float2(-0.45204, 0.31183)
};

static const float2 kPoissonF477[96] = {
    float2(0.87104, -0.06174), float2(0.21498, -0.82935), float2(0.34245, 0.32187),
    float2(0.58135, -0.57694), float2(-0.20844, 0.13102), float2(0.07759, 0.15038),
    float2(-0.28219, -0.83955), float2(0.19978, -0.24488), float2(-0.66122, -0.65900),
    float2(-0.50863, -0.63037), float2(-0.13144, -0.46227), float2(-0.29487, -0.55335),
    float2(-0.54674, -0.04770), float2(0.46070, 0.25815), float2(0.77268, -0.38475),
    float2(-0.46585, 0.04243), float2(-0.78827, -0.38625), float2(-0.49328, 0.35387),
    float2(-0.00265, -0.60088), float2(0.31310, 0.28464), float2(-0.92275, 0.31204),
    float2(-0.86089, 0.43166), float2(-0.27758, -0.74136), float2(0.51110, -0.03337),
    float2(-0.27215, 0.44141), float2(-0.66199, 0.63241), float2(0.73231, -0.02936),
    float2(-0.73646, -0.01565), float2(-0.52747, -0.07322), float2(0.23150, 0.87730),
    float2(-0.52262, 0.02243), float2(0.84036, -0.05799), float2(0.37099, 0.49148),
    float2(0.21277, -0.29356), float2(-0.22273, -0.04921), float2(0.78204, 0.04046),
    float2(-0.09295, 0.89483), float2(-0.66373, 0.39257), float2(-0.19914, -0.26880),
    float2(-0.61312, 0.65968), float2(0.42475, -0.27433), float2(0.01587, -0.87724),
    float2(0.76998, 0.19016), float2(0.33557, 0.83099), float2(0.10992, -0.68559),
    float2(-0.87933, 0.13292), float2(-0.21515, -0.87958), float2(-0.85578, 0.13345),
    float2(0.54395, 0.13090), float2(0.06900, 0.91799), float2(0.31255, -0.81151),
    float2(0.78247, 0.00360), float2(-0.84863, -0.48558), float2(-0.72803, -0.47664),
    float2(-0.77485, 0.14213), float2(-0.01927, 0.78249), float2(0.25153, 0.19762),
    float2(0.82431, 0.04714), float2(-0.01256, 0.61767), float2(0.59275, 0.26181),
    float2(0.47771, -0.23447), float2(-0.48793, -0.05971), float2(0.66256, -0.52065),
    float2(0.16837, -0.41379), float2(0.31967, 0.60292), float2(0.60446, 0.74728),
    float2(-0.01953, 0.06821), float2(0.50244, 0.35889), float2(-0.33226, -0.07452),
    float2(0.90471, 0.07602), float2(0.17905, 0.44765), float2(0.19579, -0.76743),
    float2(-0.12393, 0.03057), float2(0.79964, 0.26521), float2(-0.40791, -0.26557),
    float2(0.68423, 0.49351), float2(-0.60622, 0.10264), float2(-0.69366, -0.32828),
    float2(-0.47862, 0.70555), float2(-0.24355, 0.71095), float2(-0.03213, -0.90246),
    float2(0.34728, -0.68715), float2(0.62865, -0.31314), float2(-0.11855, 0.24665),
    float2(-0.50482, 0.62766), float2(-0.43241, -0.50742), float2(0.81598, 0.57265),
    float2(-0.62107, 0.67239), float2(-0.12049, 0.92664), float2(-0.09189, -0.08197),
    float2(0.82724, 0.12850), float2(0.10469, -0.30529), float2(-0.02394, 0.87669),
    float2(0.15182, -0.29302), float2(-0.62395, -0.64357), float2(-0.09007, 0.13910)
};

struct VsOutContactPassSparse { float4 pos : SV_Position; float2 uv : TEXCOORD0; };
VsOutContactPassSparse FullscreenContactPassSparse(uint id : SV_VertexID) {
    VsOutContactPassSparse o;
    o.uv = float2((id << 1) & 2, id & 2);
    o.pos = float4(o.uv * float2(2, -2) + float2(-1, 1), 1, 1);
    return o;
}

static const float2 kPoissonCDD1[48] = {
    float2(0.74630, 0.45232), float2(-0.82092, 0.33750), float2(0.53211, 0.04062),
    float2(0.58577, 0.21437), float2(0.27246, -0.13837), float2(-0.01527, 0.35987),
    float2(-0.23395, 0.46016), float2(-0.11151, 0.06544), float2(-0.30773, 0.92155),
    float2(-0.57770, 0.08570), float2(0.85198, -0.24396), float2(0.51586, 0.15096),
    float2(-0.35052, -0.86662), float2(0.28341, -0.77909), float2(-0.96799, -0.07901),
    float2(0.45532, 0.10451), float2(0.00605, 0.58124), float2(-0.92877, -0.05588),
    float2(-0.65092, -0.64961), float2(-0.40887, 0.42810), float2(-0.80117, 0.08140),
    float2(0.84977, 0.46666), float2(-0.25547, 0.92018), float2(0.98000, 0.04754),
    float2(-0.35370, -0.22606), float2(-0.46922, -0.53857), float2(-0.47978, 0.01316),
    float2(0.86876, -0.45129), float2(0.17338, -0.63716), float2(0.52743, 0.84361),
    float2(0.71544, -0.61803), float2(-0.43588, -0.17997), float2(-0.39082, -0.22991),
    float2(0.48244, 0.51836), float2(0.59541, 0.62241), float2(-0.22702, -0.62439),
    float2(-0.09837, -0.68435), float2(0.73954, -0.40825), float2(-0.37370, 0.05353),
    float2(0.32674, 0.80636), float2(-0.10088, -0.04117), float2(-0.54926, 0.46822),
    float2(0.91656, -0.11108), float2(-0.00783, -0.53958), float2(-0.23266, 0.29475),
    float2(-0.51095, -0.32173), float2(-0.19902, -0.25780), float2(0.96639, 0.24895)
};

struct FencePassExOut {
    float4 Albedo   : SV_Target0;
    float4 Normal   : SV_Target1;
    float4 Material : SV_Target2;
    float2 Velocity : SV_Target3;
};
float2 OctWrapFencePassEx(float2 v) { return (1.0 - abs(v.yx)) * float2(v.x >= 0 ? 1 : -1, v.y >= 0 ? 1 : -1); }
float2 OctEncodeFencePassEx(float3 n) {
    n /= (abs(n.x) + abs(n.y) + abs(n.z));
    n.xy = n.z >= 0 ? n.xy : OctWrapFencePassEx(n.xy);
    return n.xy * 0.5 + 0.5;
}
FencePassExOut MainFencePassEx(float4 pos : SV_Position, float3 nrm : NORMAL, float2 uv : TEXCOORD0, float4 curClip : TEXCOORD1, float4 prevClip : TEXCOORD2) {
    FencePassExOut o;
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(2.0, 1.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 1.0, albedo.a);
    o.Normal = float4(OctEncodeFencePassEx(n), saturate(gRoughnessScale * 1.1), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.0, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
    return o;
}

struct TokenPassLiteOut {
    float4 Albedo   : SV_Target0;
    float4 Normal   : SV_Target1;
    float4 Material : SV_Target2;
    float2 Velocity : SV_Target3;
};
float2 OctWrapTokenPassLite(float2 v) { return (1.0 - abs(v.yx)) * float2(v.x >= 0 ? 1 : -1, v.y >= 0 ? 1 : -1); }
float2 OctEncodeTokenPassLite(float3 n) {
    n /= (abs(n.x) + abs(n.y) + abs(n.z));
    n.xy = n.z >= 0 ? n.xy : OctWrapTokenPassLite(n.xy);
    return n.xy * 0.5 + 0.5;
}
TokenPassLiteOut MainTokenPassLite(float4 pos : SV_Position, float3 nrm : NORMAL, float2 uv : TEXCOORD0, float4 curClip : TEXCOORD1, float4 prevClip : TEXCOORD2) {
    TokenPassLiteOut o;
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(4.0, 2.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 1.05, albedo.a);
    o.Normal = float4(OctEncodeTokenPassLite(n), saturate(gRoughnessScale * 0.9), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.0, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
    return o;
}

static const float2 kPoisson03AD[24] = {
    float2(0.01776, -0.88829), float2(0.91240, -0.28239), float2(0.34030, 0.47675),
    float2(-0.56255, 0.18568), float2(-0.46059, 0.32124), float2(0.33173, -0.78484),
    float2(0.08432, 0.70302), float2(0.30936, -0.69452), float2(0.28850, -0.44869),
    float2(-0.27676, -0.44957), float2(-0.47116, 0.86589), float2(-0.75853, 0.35982),
    float2(-0.09818, 0.09011), float2(-0.01663, -0.11547), float2(-0.05661, -0.62594),
    float2(0.39482, -0.15597), float2(0.51656, 0.08534), float2(0.78913, 0.45066),
    float2(-0.86171, 0.40046), float2(0.97265, 0.04012), float2(0.35928, 0.42479),
    float2(0.23886, 0.53579), float2(-0.23480, -0.48240), float2(0.39420, 0.58912)
};

float3 AcesSocketPassShared(float3 x) { return saturate((x * (2.570 * x + 0.044)) / (x * (2.411 * x + 0.539) + 0.124)); }
float3 HableSocketPassShared(float3 x) {
    const float A = 0.147, B = 0.460, C = 0.094, D = 0.187, E = 0.025, F = 0.318;
    return ((x * (A * x + C * B) + D * E) / (x * (A * x + B) + D * F)) - E / F;
}
float3 TonemapSocketPassShared(float3 hdr, float exposure, Texture3D lut, SamplerState s) {
    float3 c = hdr * exposure;
    c = lerp(AcesSocketPassShared(c), HableSocketPassShared(c) / HableSocketPassShared(float3(11.50, 11.89, 11.45)), 0.46);
    c = pow(c, 1.0 / 2.2);
    return lut.Sample(s, c * (31.0 / 32.0) + 0.5 / 32.0).rgb;
}

static const float2 kPoisson28DD[16] = {
    float2(-0.01034, 0.44557), float2(-0.76088, -0.18618), float2(-0.85540, -0.21649),
    float2(-0.31784, 0.34865), float2(0.57392, 0.36350), float2(-0.19680, 0.80837),
    float2(0.69093, 0.53584), float2(-0.52075, 0.80130), float2(0.68721, -0.37133),
    float2(-0.08576, -0.68125), float2(-0.41732, -0.86040), float2(-0.40096, 0.61804),
    float2(-0.93416, 0.15863), float2(0.04813, 0.64802), float2(0.04466, 0.02146),
    float2(0.66497, 0.15481)
};

#define TILE_VoiceCull 16
groupshared uint gMinZVoiceCull, gMaxZVoiceCull, gCountVoiceCull;
groupshared uint gListVoiceCull[512];
[numthreads(TILE_VoiceCull, TILE_VoiceCull, 1)]
void MainVoiceCull(uint3 gid : SV_GroupID, uint3 tid : SV_GroupThreadID, uint gi : SV_GroupIndex) {
    if (gi == 0) { gMinZVoiceCull = 0x7F7FFFFF; gMaxZVoiceCull = 0; gCountVoiceCull = 0; }
    GroupMemoryBarrierWithGroupSync();
    uint2 px = gid.xy * TILE_VoiceCull + tid.xy;
    float z = gDepth.Load(int3(px, 0));
    InterlockedMin(gMinZVoiceCull, asuint(z));
    InterlockedMax(gMaxZVoiceCull, asuint(z));
    GroupMemoryBarrierWithGroupSync();
    float zmin = asfloat(gMinZVoiceCull), zmax = asfloat(gMaxZVoiceCull);
    for (uint i = gi; i < gLightCount; i += TILE_VoiceCull * TILE_VoiceCull) {
        Light l = gLights[i];
        float dz = l.viewPos.z;
        if (dz + l.radius < zmin || dz - l.radius > zmax) continue;
        uint slot;
        InterlockedAdd(gCountVoiceCull, 1, slot);
        if (slot < 512) gListVoiceCull[slot] = i;
    }
    GroupMemoryBarrierWithGroupSync();
    if (gi == 0) {
        uint tileIdx = gid.y * gTilesX + gid.x;
        gTileCounts[tileIdx] = min(gCountVoiceCull, 512u);
    }
    for (uint j = gi; j < min(gCountVoiceCull, 512u); j += TILE_VoiceCull * TILE_VoiceCull)
        gTileLights[(gid.y * gTilesX + gid.x) * 512 + j] = gListVoiceCull[j];
}

struct RegionPassOrderedOut {
    float4 Albedo   : SV_Target0;
    float4 Normal   : SV_Target1;
    float4 Material : SV_Target2;
    float2 Velocity : SV_Target3;
};
float2 OctWrapRegionPassOrdered(float2 v) { return (1.0 - abs(v.yx)) * float2(v.x >= 0 ? 1 : -1, v.y >= 0 ? 1 : -1); }
float2 OctEncodeRegionPassOrdered(float3 n) {
    n /= (abs(n.x) + abs(n.y) + abs(n.z));
    n.xy = n.z >= 0 ? n.xy : OctWrapRegionPassOrdered(n.xy);
    return n.xy * 0.5 + 0.5;
}
RegionPassOrderedOut MainRegionPassOrdered(float4 pos : SV_Position, float3 nrm : NORMAL, float2 uv : TEXCOORD0, float4 curClip : TEXCOORD1, float4 prevClip : TEXCOORD2) {
    RegionPassOrderedOut o;
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(2.0, 4.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 1.05, albedo.a);
    o.Normal = float4(OctEncodeRegionPassOrdered(n), saturate(gRoughnessScale * 0.9), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.0, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
    return o;
}

