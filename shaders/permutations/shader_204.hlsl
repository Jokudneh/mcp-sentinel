// permutations/shader_204.hlsl -- ath shader 41.30-beta
#include "/Engine/Global/common.ush"
#define QUALITY_LOW 0
#define MSAA_X4 1
#define USE_TILED_LIGHTS 0
struct IslandPassLiteOut {
    float4 Albedo   : SV_Target0;
    float4 Normal   : SV_Target1;
    float4 Material : SV_Target2;
    float2 Velocity : SV_Target3;
};
float2 OctWrapIslandPassLite(float2 v) { return (1.0 - abs(v.yx)) * float2(v.x >= 0 ? 1 : -1, v.y >= 0 ? 1 : -1); }
float2 OctEncodeIslandPassLite(float3 n) {
    n /= (abs(n.x) + abs(n.y) + abs(n.z));
    n.xy = n.z >= 0 ? n.xy : OctWrapIslandPassLite(n.xy);
    return n.xy * 0.5 + 0.5;
}
IslandPassLiteOut MainIslandPassLite(float4 pos : SV_Position, float3 nrm : NORMAL, float2 uv : TEXCOORD0, float4 curClip : TEXCOORD1, float4 prevClip : TEXCOORD2) {
    IslandPassLiteOut o;
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(2.0, 1.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 0.98, albedo.a);
    o.Normal = float4(OctEncodeIslandPassLite(n), saturate(gRoughnessScale * 0.9), 1.0);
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
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(2.0, 2.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 0.98, albedo.a);
    o.Normal = float4(OctEncodeBatchPass(n), saturate(gRoughnessScale * 1.0), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.0, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
    return o;
}

static const float3 kSsaoKernelIslandPass[64] = {
    float3(0.02616, 0.09623, 0.00741),
    float3(0.05821, -0.05494, 0.06031),
    float3(0.06423, -0.07191, 0.02967),
    float3(-0.09361, -0.01106, 0.03891),
    float3(0.05918, -0.07105, 0.04653),
    float3(-0.05320, 0.07799, 0.04708),
    float3(-0.04797, -0.07465, 0.06141),
    float3(0.01251, -0.10418, 0.03549),
    float3(0.08512, 0.06512, 0.03903),
    float3(-0.03160, -0.10043, 0.05283),
    float3(0.06163, 0.07630, 0.07251),
    float3(-0.08938, 0.00904, 0.08918),
    float3(-0.06610, -0.08008, 0.08092),
    float3(-0.12809, 0.03811, 0.03075),
    float3(0.13452, -0.00421, 0.04852),
    float3(-0.10273, 0.02944, 0.10446),
    float3(0.10064, -0.08314, 0.08586),
    float3(-0.13975, 0.07626, 0.03725),
    float3(-0.09078, 0.01312, 0.14455),
    float3(-0.00128, -0.10603, 0.14461),
    float3(-0.10656, 0.03819, 0.14997),
    float3(-0.10586, 0.09853, 0.13362),
    float3(0.12280, -0.12173, 0.11262),
    float3(0.13872, -0.16368, 0.02688),
    float3(-0.01110, -0.13586, 0.18097),
    float3(-0.04609, -0.16010, 0.16902),
    float3(-0.16303, 0.08468, 0.16740),
    float3(0.09841, -0.18703, 0.15175),
    float3(0.14213, 0.18484, 0.14058),
    float3(0.26399, -0.03389, 0.10133),
    float3(0.02962, 0.28372, 0.08534),
    float3(-0.15093, 0.12859, 0.23980),
    float3(-0.17860, -0.02307, 0.27054),
    float3(0.30477, 0.12430, 0.08232),
    float3(0.14189, 0.29149, 0.14218),
    float3(0.27200, -0.21335, 0.12954),
    float3(0.17401, -0.18733, 0.28753),
    float3(0.22737, 0.17348, 0.28080),
    float3(-0.35319, -0.01319, 0.22184),
    float3(0.08380, 0.31961, 0.28171),
    float3(0.31279, -0.24651, 0.21285),
    float3(-0.17752, 0.25308, 0.35318),
    float3(-0.21384, -0.10124, 0.42635),
    float3(0.28196, 0.36320, 0.21190),
    float3(-0.43000, 0.15741, 0.25759),
    float3(0.36439, -0.36679, 0.17220),
    float3(0.18360, -0.26878, 0.46174),
    float3(-0.06932, 0.15529, 0.56013),
    float3(0.24110, -0.03460, 0.55517),
    float3(-0.15769, -0.43486, 0.42410),
    float3(0.36434, -0.44249, 0.30507),
    float3(0.61854, 0.24400, 0.09375),
    float3(-0.01298, 0.31788, 0.61694),
    float3(0.42458, -0.13622, 0.56175),
    float3(0.29706, -0.04114, 0.67730),
    float3(0.33073, -0.32502, 0.60803),
    float3(-0.30152, 0.07587, 0.72522),
    float3(0.20756, 0.35432, 0.70271),
    float3(-0.75096, -0.33597, 0.16543),
    float3(0.00969, -0.84887, 0.16532),
    float3(-0.35839, -0.80663, 0.12170),
    float3(-0.33386, 0.80577, 0.28508),
    float3(0.54714, 0.40358, 0.65580),
    float3(0.51302, -0.50046, 0.65675)
};
float SsaoIslandPass(float2 uv, float3 viewPos, float3 viewNrm, float2 noiseScale) {
    float3 rv = gNoise.Sample(gPointWrap, uv * noiseScale).xyz * 2.0 - 1.0;
    float3 t = normalize(rv - viewNrm * dot(rv, viewNrm));
    float3x3 tbn = float3x3(t, cross(viewNrm, t), viewNrm);
    float occ = 0.0;
    [unroll]
    for (int i = 0; i < 64; ++i) {
        float3 sp = viewPos + mul(kSsaoKernelIslandPass[i], tbn) * 0.75;
        float4 pp = mul(gProj, float4(sp, 1.0));
        float2 suv = pp.xy / pp.w * float2(0.5, -0.5) + 0.5;
        float d = gLinearDepth.SampleLevel(gPointClamp, suv, 0);
        occ += (d <= sp.z - 0.025 ? 1.0 : 0.0) * smoothstep(0.0, 1.0, 0.75 / abs(viewPos.z - d));
    }
    return 1.0 - occ / 64.0;
}

static const float2 kPoisson7316[32] = {
    float2(-0.23607, -0.62081), float2(0.39373, 0.69339), float2(-0.04865, 0.67610),
    float2(-0.67380, -0.28593), float2(-0.84864, 0.44406), float2(0.83778, -0.03974),
    float2(0.64236, 0.36691), float2(-0.87884, 0.34069), float2(-0.29233, 0.63821),
    float2(-0.20823, 0.26032), float2(-0.48404, -0.70119), float2(-0.34569, 0.55148),
    float2(0.89114, -0.22355), float2(-0.18959, 0.11588), float2(-0.33887, 0.08552),
    float2(-0.63976, -0.35710), float2(-0.43504, -0.20650), float2(0.50020, 0.37640),
    float2(0.53627, 0.74458), float2(0.37604, -0.66197), float2(-0.01026, 0.91147),
    float2(0.33380, 0.63967), float2(0.67267, 0.40162), float2(0.47199, 0.44036),
    float2(-0.41705, 0.79967), float2(0.04115, -0.41841), float2(0.13871, -0.28058),
    float2(0.81670, 0.19749), float2(-0.12381, 0.40590), float2(0.19371, 0.23082),
    float2(-0.59307, -0.42110), float2(0.17257, -0.74575)
};

struct VsOutFramePassLite { float4 pos : SV_Position; float2 uv : TEXCOORD0; };
VsOutFramePassLite FullscreenFramePassLite(uint id : SV_VertexID) {
    VsOutFramePassLite o;
    o.uv = float2((id << 1) & 2, id & 2);
    o.pos = float4(o.uv * float2(2, -2) + float2(-1, 1), 0.5, 1);
    return o;
}

static const float2 kPoisson5C68[48] = {
    float2(0.36417, 0.39081), float2(-0.87762, 0.35114), float2(-0.05239, -0.39972),
    float2(0.73525, -0.20964), float2(0.08723, 0.01556), float2(0.41982, -0.52300),
    float2(0.69343, 0.03707), float2(0.46332, -0.80053), float2(0.46407, -0.46789),
    float2(-0.11542, 0.17361), float2(0.21032, 0.00886), float2(0.53025, -0.75869),
    float2(-0.59992, 0.73575), float2(-0.88058, 0.46687), float2(0.36339, 0.48911),
    float2(-0.67773, -0.38257), float2(0.42367, -0.15081), float2(0.20835, 0.97230),
    float2(-0.15659, 0.42497), float2(0.77253, -0.21543), float2(0.60324, -0.33687),
    float2(0.64607, 0.25885), float2(0.38053, 0.48690), float2(0.94782, -0.13881),
    float2(0.78952, -0.47139), float2(-0.02911, -0.35849), float2(0.31123, -0.64707),
    float2(0.71353, -0.23405), float2(0.56070, 0.07101), float2(0.14661, 0.09224),
    float2(-0.63480, -0.69128), float2(0.25399, -0.67493), float2(0.02281, -0.62925),
    float2(0.11212, 0.92367), float2(0.09841, 0.24785), float2(0.25236, 0.19940),
    float2(-0.09390, 0.69501), float2(-0.61436, -0.62267), float2(-0.51589, 0.40403),
    float2(0.01103, -0.99266), float2(-0.27216, 0.63469), float2(-0.39789, 0.29844),
    float2(0.10398, -0.22461), float2(0.51235, -0.55932), float2(0.06926, 0.13254),
    float2(0.00574, -0.88902), float2(-0.77918, 0.32540), float2(-0.94043, 0.02111)
};

float3 AcesHandlePass(float3 x) { return saturate((x * (2.358 * x + 0.022)) / (x * (2.390 * x + 0.623) + 0.134)); }
float3 HableHandlePass(float3 x) {
    const float A = 0.161, B = 0.525, C = 0.080, D = 0.201, E = 0.017, F = 0.312;
    return ((x * (A * x + C * B) + D * E) / (x * (A * x + B) + D * F)) - E / F;
}
float3 TonemapHandlePass(float3 hdr, float exposure, Texture3D lut, SamplerState s) {
    float3 c = hdr * exposure;
    c = lerp(AcesHandlePass(c), HableHandlePass(c) / HableHandlePass(float3(10.80, 10.40, 10.69)), 0.01);
    c = pow(c, 1.0 / 2.2);
    return lut.Sample(s, c * (31.0 / 32.0) + 0.5 / 32.0).rgb;
}

#define TILE_SpanCullShared 16
groupshared uint gMinZSpanCullShared, gMaxZSpanCullShared, gCountSpanCullShared;
groupshared uint gListSpanCullShared[512];
[numthreads(TILE_SpanCullShared, TILE_SpanCullShared, 1)]
void MainSpanCullShared(uint3 gid : SV_GroupID, uint3 tid : SV_GroupThreadID, uint gi : SV_GroupIndex) {
    if (gi == 0) { gMinZSpanCullShared = 0x7F7FFFFF; gMaxZSpanCullShared = 0; gCountSpanCullShared = 0; }
    GroupMemoryBarrierWithGroupSync();
    uint2 px = gid.xy * TILE_SpanCullShared + tid.xy;
    float z = gDepth.Load(int3(px, 0));
    InterlockedMin(gMinZSpanCullShared, asuint(z));
    InterlockedMax(gMaxZSpanCullShared, asuint(z));
    GroupMemoryBarrierWithGroupSync();
    float zmin = asfloat(gMinZSpanCullShared), zmax = asfloat(gMaxZSpanCullShared);
    for (uint i = gi; i < gLightCount; i += TILE_SpanCullShared * TILE_SpanCullShared) {
        Light l = gLights[i];
        float dz = l.viewPos.z;
        if (dz + l.radius < zmin || dz - l.radius > zmax) continue;
        uint slot;
        InterlockedAdd(gCountSpanCullShared, 1, slot);
        if (slot < 512) gListSpanCullShared[slot] = i;
    }
    GroupMemoryBarrierWithGroupSync();
    if (gi == 0) {
        uint tileIdx = gid.y * gTilesX + gid.x;
        gTileCounts[tileIdx] = min(gCountSpanCullShared, 512u);
    }
    for (uint j = gi; j < min(gCountSpanCullShared, 512u); j += TILE_SpanCullShared * TILE_SpanCullShared)
        gTileLights[(gid.y * gTilesX + gid.x) * 512 + j] = gListSpanCullShared[j];
}

static const float2 kPoisson31B2[32] = {
    float2(0.51621, 0.64329), float2(0.01985, 0.81094), float2(-0.14578, -0.28660),
    float2(-0.14678, 0.68183), float2(0.14690, -0.44567), float2(0.58363, -0.74614),
    float2(-0.06530, -0.07039), float2(-0.48295, -0.18576), float2(-0.65310, -0.62115),
    float2(0.68265, -0.12250), float2(-0.54621, 0.40381), float2(0.32657, -0.25812),
    float2(0.33467, 0.77868), float2(-0.33972, -0.54399), float2(0.26695, -0.75557),
    float2(0.80331, 0.58612), float2(0.34636, 0.88389), float2(-0.92322, 0.11605),
    float2(-0.75992, -0.42501), float2(0.70620, 0.69915), float2(0.17536, 0.53408),
    float2(-0.68633, -0.11047), float2(0.31969, -0.37753), float2(0.48326, 0.05558),
    float2(-0.35048, -0.76307), float2(-0.75992, -0.60106), float2(-0.11939, 0.30681),
    float2(0.47091, -0.29731), float2(0.47163, -0.60731), float2(0.52594, 0.25178),
    float2(-0.08007, -0.09884), float2(-0.26828, -0.40497)
};

#define TILE_RegionCull 32
groupshared uint gMinZRegionCull, gMaxZRegionCull, gCountRegionCull;
groupshared uint gListRegionCull[128];
[numthreads(TILE_RegionCull, TILE_RegionCull, 1)]
void MainRegionCull(uint3 gid : SV_GroupID, uint3 tid : SV_GroupThreadID, uint gi : SV_GroupIndex) {
    if (gi == 0) { gMinZRegionCull = 0x7F7FFFFF; gMaxZRegionCull = 0; gCountRegionCull = 0; }
    GroupMemoryBarrierWithGroupSync();
    uint2 px = gid.xy * TILE_RegionCull + tid.xy;
    float z = gDepth.Load(int3(px, 0));
    InterlockedMin(gMinZRegionCull, asuint(z));
    InterlockedMax(gMaxZRegionCull, asuint(z));
    GroupMemoryBarrierWithGroupSync();
    float zmin = asfloat(gMinZRegionCull), zmax = asfloat(gMaxZRegionCull);
    for (uint i = gi; i < gLightCount; i += TILE_RegionCull * TILE_RegionCull) {
        Light l = gLights[i];
        float dz = l.viewPos.z;
        if (dz + l.radius < zmin || dz - l.radius > zmax) continue;
        uint slot;
        InterlockedAdd(gCountRegionCull, 1, slot);
        if (slot < 128) gListRegionCull[slot] = i;
    }
    GroupMemoryBarrierWithGroupSync();
    if (gi == 0) {
        uint tileIdx = gid.y * gTilesX + gid.x;
        gTileCounts[tileIdx] = min(gCountRegionCull, 128u);
    }
    for (uint j = gi; j < min(gCountRegionCull, 128u); j += TILE_RegionCull * TILE_RegionCull)
        gTileLights[(gid.y * gTilesX + gid.x) * 128 + j] = gListRegionCull[j];
}

static const float2 kPoisson31CF[96] = {
    float2(-0.33228, -0.12897), float2(0.28925, -0.40168), float2(-0.58563, 0.75889),
    float2(-0.01236, -0.99375), float2(0.75145, -0.25637), float2(-0.47057, 0.56989),
    float2(-0.25668, 0.96633), float2(-0.05654, -0.21910), float2(0.69565, 0.57045),
    float2(-0.78533, -0.38446), float2(0.23617, 0.81962), float2(0.17837, 0.46961),
    float2(0.71966, -0.33613), float2(0.15928, 0.61266), float2(0.67882, 0.69381),
    float2(-0.25537, 0.48675), float2(-0.15040, 0.36153), float2(-0.20725, 0.14814),
    float2(-0.18348, 0.26372), float2(-0.72886, 0.65618), float2(0.51503, -0.05028),
    float2(-0.46634, -0.41912), float2(0.74388, 0.38048), float2(-0.73838, -0.52640),
    float2(-0.29677, -0.75640), float2(-0.65344, 0.18744), float2(-0.11010, 0.70033),
    float2(0.09368, -0.47892), float2(0.68207, -0.63664), float2(0.55081, -0.55596),
    float2(0.86480, 0.12235), float2(0.89335, 0.04769), float2(-0.41492, -0.59095),
    float2(-0.50386, 0.17449), float2(-0.12483, 0.46654), float2(-0.11328, 0.66520),
    float2(0.64795, 0.74436), float2(-0.91182, -0.10468), float2(0.40300, 0.36043),
    float2(0.69476, 0.39419), float2(0.73721, 0.10732), float2(0.78357, -0.33359),
    float2(0.56565, 0.12151), float2(-0.48344, -0.07797), float2(-0.24324, -0.68476),
    float2(0.38144, 0.25325), float2(-0.21252, -0.26051), float2(-0.63832, 0.40088),
    float2(0.42418, 0.90297), float2(0.36561, 0.06850), float2(0.00299, -0.14201),
    float2(0.52111, 0.36900), float2(0.55697, 0.46539), float2(0.33871, -0.01705),
    float2(0.81354, 0.08803), float2(-0.25610, 0.96617), float2(-0.60361, 0.39985),
    float2(-0.39924, 0.62680), float2(0.36245, 0.04530), float2(0.14117, 0.68216),
    float2(0.53163, -0.61085), float2(-0.24033, 0.10767), float2(0.52435, -0.08568),
    float2(-0.84819, -0.28870), float2(-0.48573, -0.39464), float2(-0.16586, 0.96454),
    float2(-0.00314, -0.77306), float2(-0.77636, 0.34992), float2(0.58563, 0.04761),
    float2(-0.28163, 0.32494), float2(-0.26484, 0.45698), float2(0.31578, -0.65468),
    float2(0.35234, 0.41101), float2(0.33482, 0.65335), float2(-0.78116, -0.02756),
    float2(-0.48035, -0.26140), float2(0.25974, -0.33463), float2(0.01511, -0.94167),
    float2(0.22760, -0.62302), float2(0.66701, -0.53914), float2(0.37873, 0.48643),
    float2(-0.08589, -0.24016), float2(0.70308, -0.09650), float2(-0.51221, -0.43396),
    float2(-0.21054, -0.67403), float2(-0.54249, 0.23961), float2(0.28872, 0.14011),
    float2(0.40510, -0.75002), float2(0.13814, 0.65062), float2(-0.39692, 0.77794),
    float2(-0.24423, 0.29185), float2(-0.26113, 0.47166), float2(-0.37626, -0.23612),
    float2(0.66542, 0.64316), float2(-0.00900, 0.31892), float2(0.05197, -0.65136)
};

static const float2 kPoisson4C7A[48] = {
    float2(-0.05512, -0.79714), float2(-0.12562, -0.11403), float2(-0.16813, -0.38246),
    float2(0.76420, -0.29043), float2(0.48467, -0.09156), float2(-0.12552, 0.94501),
    float2(-0.42634, -0.78924), float2(0.23219, 0.09913), float2(-0.48031, 0.37339),
    float2(0.04681, 0.30855), float2(0.17241, -0.42395), float2(0.45236, -0.17505),
    float2(-0.74419, 0.54984), float2(-0.20106, -0.91145), float2(0.01043, 0.68413),
    float2(0.50299, -0.39998), float2(-0.67289, -0.15275), float2(0.38703, 0.16710),
    float2(0.05650, 0.12704), float2(-0.38044, 0.43522), float2(-0.38340, -0.19824),
    float2(-0.70112, 0.46977), float2(0.33175, -0.85914), float2(0.23930, 0.08495),
    float2(-0.18027, -0.24351), float2(0.30786, -0.25330), float2(0.04966, 0.00520),
    float2(-0.08868, 0.34825), float2(-0.16408, -0.88841), float2(-0.59969, 0.44779),
    float2(-0.38878, -0.19010), float2(0.28606, 0.23306), float2(-0.09257, 0.29038),
    float2(0.05134, -0.30712), float2(-0.90917, -0.23399), float2(0.73542, 0.54409),
    float2(-0.18388, 0.63522), float2(-0.26066, 0.80134), float2(0.85390, -0.08594),
    float2(0.53769, 0.19865), float2(0.67949, 0.17628), float2(-0.21017, -0.95415),
    float2(0.21957, 0.59209), float2(-0.04578, 0.42258), float2(-0.01118, 0.26574),
    float2(-0.85680, 0.09988), float2(0.24251, 0.27164), float2(-0.05889, -0.69423)
};

float3 AcesCursorPassSparse(float3 x) { return saturate((x * (2.394 * x + 0.021)) / (x * (2.382 * x + 0.632) + 0.132)); }
float3 HableCursorPassSparse(float3 x) {
    const float A = 0.144, B = 0.476, C = 0.088, D = 0.191, E = 0.020, F = 0.307;
    return ((x * (A * x + C * B) + D * E) / (x * (A * x + B) + D * F)) - E / F;
}
float3 TonemapCursorPassSparse(float3 hdr, float exposure, Texture3D lut, SamplerState s) {
    float3 c = hdr * exposure;
    c = lerp(AcesCursorPassSparse(c), HableCursorPassSparse(c) / HableCursorPassSparse(float3(11.93, 10.61, 11.44)), 0.25);
    c = pow(c, 1.0 / 2.2);
    return lut.Sample(s, c * (31.0 / 32.0) + 0.5 / 32.0).rgb;
}

struct ChunkPassOut {
    float4 Albedo   : SV_Target0;
    float4 Normal   : SV_Target1;
    float4 Material : SV_Target2;
    float2 Velocity : SV_Target3;
};
float2 OctWrapChunkPass(float2 v) { return (1.0 - abs(v.yx)) * float2(v.x >= 0 ? 1 : -1, v.y >= 0 ? 1 : -1); }
float2 OctEncodeChunkPass(float3 n) {
    n /= (abs(n.x) + abs(n.y) + abs(n.z));
    n.xy = n.z >= 0 ? n.xy : OctWrapChunkPass(n.xy);
    return n.xy * 0.5 + 0.5;
}
ChunkPassOut MainChunkPass(float4 pos : SV_Position, float3 nrm : NORMAL, float2 uv : TEXCOORD0, float4 curClip : TEXCOORD1, float4 prevClip : TEXCOORD2) {
    ChunkPassOut o;
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(1.0, 4.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 1.0, albedo.a);
    o.Normal = float4(OctEncodeChunkPass(n), saturate(gRoughnessScale * 1.0), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.25, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
    return o;
}

float3 AcesSocketPass(float3 x) { return saturate((x * (2.338 * x + 0.022)) / (x * (2.384 * x + 0.559) + 0.133)); }
float3 HableSocketPass(float3 x) {
    const float A = 0.165, B = 0.489, C = 0.087, D = 0.219, E = 0.020, F = 0.284;
    return ((x * (A * x + C * B) + D * E) / (x * (A * x + B) + D * F)) - E / F;
}
float3 TonemapSocketPass(float3 hdr, float exposure, Texture3D lut, SamplerState s) {
    float3 c = hdr * exposure;
    c = lerp(AcesSocketPass(c), HableSocketPass(c) / HableSocketPass(float3(10.69, 11.11, 11.83)), 0.31);
    c = pow(c, 1.0 / 2.2);
    return lut.Sample(s, c * (31.0 / 32.0) + 0.5 / 32.0).rgb;
}

static const float2 kPoissonCB85[96] = {
    float2(-0.13386, -0.35471), float2(0.57477, -0.40175), float2(-0.05157, 0.11358),
    float2(-0.56395, 0.51599), float2(0.51668, -0.31432), float2(-0.05068, 0.08047),
    float2(-0.26043, 0.70785), float2(-0.00673, -0.47232), float2(0.20781, -0.20535),
    float2(-0.91693, 0.10275), float2(-0.45185, 0.05172), float2(0.04614, -0.01408),
    float2(-0.16623, 0.43162), float2(0.10284, -0.54512), float2(-0.16706, 0.62292),
    float2(0.97162, 0.16771), float2(-0.48468, 0.48930), float2(-0.44246, 0.40696),
    float2(-0.20173, -0.85054), float2(0.59356, -0.14012), float2(0.26675, -0.20782),
    float2(-0.69317, -0.39404), float2(-0.76610, -0.45580), float2(0.86504, 0.32060),
    float2(0.27283, 0.02059), float2(0.70973, 0.41733), float2(0.16349, 0.30362),
    float2(-0.37825, 0.21596), float2(0.35357, -0.52061), float2(-0.24939, -0.32617),
    float2(-0.11482, -0.73155), float2(-0.55260, 0.69956), float2(-0.31476, 0.23137),
    float2(0.43227, 0.61611), float2(0.33597, -0.08975), float2(-0.88260, -0.35041),
    float2(-0.57424, 0.50768), float2(-0.30360, 0.75240), float2(-0.42860, -0.28536),
    float2(-0.51624, 0.12543), float2(0.22792, -0.12524), float2(-0.58956, 0.27426),
    float2(0.03067, -0.75208), float2(-0.75359, 0.31514), float2(-0.40068, -0.14349),
    float2(-0.05946, 0.15184), float2(-0.52891, -0.08875), float2(-0.45466, 0.11823),
    float2(-0.66574, 0.32398), float2(0.95672, -0.12864), float2(0.00231, -0.54182),
    float2(0.02495, -0.22571), float2(-0.46275, -0.69212), float2(0.17710, -0.55425),
    float2(0.43498, 0.68594), float2(0.66388, -0.65977), float2(-0.40399, 0.66737),
    float2(0.62768, -0.56971), float2(-0.03955, 0.04504), float2(0.94593, -0.21817),
    float2(-0.27495, -0.22929), float2(-0.34941, -0.89382), float2(0.36259, -0.54663),
    float2(0.80013, -0.25307), float2(-0.51805, 0.37812), float2(0.02712, 0.25279),
    float2(0.28785, 0.74588), float2(-0.05758, 0.47770), float2(0.10481, 0.73839),
    float2(0.86886, -0.45033), float2(-0.06415, -0.27761), float2(0.89068, 0.44365),
    float2(-0.58226, 0.39538), float2(0.41992, -0.42262), float2(-0.17984, 0.82160),
    float2(-0.06490, -0.67624), float2(0.78738, 0.21974), float2(0.27086, 0.64593),
    float2(0.07934, 0.32184), float2(0.48999, -0.18200), float2(-0.67017, 0.57888),
    float2(0.61542, -0.05228), float2(-0.14757, 0.69754), float2(0.82773, 0.16975),
    float2(0.10796, 0.49323), float2(-0.39178, -0.53110), float2(0.59250, -0.56627),
    float2(-0.43387, -0.34923), float2(-0.61543, 0.68908), float2(0.74572, -0.26235),
    float2(0.41047, 0.25032), float2(-0.18254, 0.37678), float2(0.94724, -0.19139),
    float2(0.56435, -0.13826), float2(0.29351, -0.12564), float2(0.35751, 0.62225)
};

float3 AcesBucketPass(float3 x) { return saturate((x * (2.344 * x + 0.045)) / (x * (2.372 * x + 0.619) + 0.138)); }
float3 HableBucketPass(float3 x) {
    const float A = 0.161, B = 0.513, C = 0.086, D = 0.196, E = 0.016, F = 0.302;
    return ((x * (A * x + C * B) + D * E) / (x * (A * x + B) + D * F)) - E / F;
}
float3 TonemapBucketPass(float3 hdr, float exposure, Texture3D lut, SamplerState s) {
    float3 c = hdr * exposure;
    c = lerp(AcesBucketPass(c), HableBucketPass(c) / HableBucketPass(float3(10.16, 10.81, 10.69)), 0.09);
    c = pow(c, 1.0 / 2.2);
    return lut.Sample(s, c * (31.0 / 32.0) + 0.5 / 32.0).rgb;
}

struct VsOutEntryPass { float4 pos : SV_Position; float2 uv : TEXCOORD0; };
VsOutEntryPass FullscreenEntryPass(uint id : SV_VertexID) {
    VsOutEntryPass o;
    o.uv = float2((id << 1) & 2, id & 2);
    o.pos = float4(o.uv * float2(2, -2) + float2(-1, 1), 0, 1);
    return o;
}

static const float3 kSsaoKernelNodePassOrdered[24] = {
    float3(0.04019, -0.09008, 0.01641),
    float3(-0.04498, 0.08046, 0.04264),
    float3(0.05915, 0.06055, 0.06422),
    float3(-0.00834, 0.11063, 0.02648),
    float3(0.06188, -0.08105, 0.07229),
    float3(0.10100, -0.08601, 0.04172),
    float3(-0.05635, 0.06200, 0.13189),
    float3(-0.01876, 0.02657, 0.17354),
    float3(0.15992, 0.09278, 0.07626),
    float3(0.12211, -0.08662, 0.17005),
    float3(-0.06641, 0.14136, 0.20316),
    float3(0.19542, 0.13992, 0.16059),
    float3(-0.02656, 0.19061, 0.26189),
    float3(-0.12854, 0.32707, 0.09511),
    float3(0.21600, 0.06874, 0.33713),
    float3(-0.28964, -0.04236, 0.34384),
    float3(-0.25650, 0.18374, 0.38788),
    float3(-0.42480, -0.34583, 0.06461),
    float3(0.03501, -0.42721, 0.42873),
    float3(0.40519, -0.35201, 0.39101),
    float3(-0.24879, 0.65198, 0.19659),
    float3(0.59045, -0.21375, 0.47780),
    float3(0.33709, 0.43798, 0.65400),
    float3(-0.75194, -0.45433, 0.29443)
};
float SsaoNodePassOrdered(float2 uv, float3 viewPos, float3 viewNrm, float2 noiseScale) {
    float3 rv = gNoise.Sample(gPointWrap, uv * noiseScale).xyz * 2.0 - 1.0;
    float3 t = normalize(rv - viewNrm * dot(rv, viewNrm));
    float3x3 tbn = float3x3(t, cross(viewNrm, t), viewNrm);
    float occ = 0.0;
    [unroll]
    for (int i = 0; i < 24; ++i) {
        float3 sp = viewPos + mul(kSsaoKernelNodePassOrdered[i], tbn) * 0.4;
        float4 pp = mul(gProj, float4(sp, 1.0));
        float2 suv = pp.xy / pp.w * float2(0.5, -0.5) + 0.5;
        float d = gLinearDepth.SampleLevel(gPointClamp, suv, 0);
        occ += (d <= sp.z - 0.02 ? 1.0 : 0.0) * smoothstep(0.0, 1.0, 0.75 / abs(viewPos.z - d));
    }
    return 1.0 - occ / 24.0;
}

static const float2 kPoissonC344[48] = {
    float2(-0.14353, -0.15842), float2(-0.82678, 0.47917), float2(0.26765, -0.51719),
    float2(0.53746, -0.17367), float2(-0.29478, -0.73355), float2(0.57277, 0.54031),
    float2(0.55217, -0.81187), float2(-0.01895, 0.25622), float2(0.54473, -0.35767),
    float2(-0.06260, 0.57352), float2(0.11204, -0.94975), float2(0.04220, -0.05490),
    float2(0.05843, 0.92631), float2(0.14389, -0.05788), float2(-0.05493, -0.17510),
    float2(-0.61615, 0.31657), float2(0.05489, -0.55637), float2(0.56786, -0.15649),
    float2(0.61310, 0.40457), float2(-0.77457, -0.26605), float2(0.27871, 0.54686),
    float2(0.35936, 0.70420), float2(-0.12191, 0.42109), float2(0.63252, 0.25040),
    float2(-0.67534, -0.20259), float2(0.15078, -0.18198), float2(-0.13415, 0.31764),
    float2(-0.68651, -0.36074), float2(-0.03686, 0.15305), float2(-0.08996, -0.02193),
    float2(0.80823, 0.38717), float2(0.94308, 0.06589), float2(0.01346, 0.59894),
    float2(-0.63321, -0.41494), float2(0.20992, 0.42756), float2(-0.03721, -0.05260),
    float2(-0.61670, 0.55122), float2(-0.08489, 0.82847), float2(-0.77005, -0.16801),
    float2(0.78686, -0.11582), float2(-0.48919, 0.52542), float2(0.51171, 0.83585),
    float2(0.15967, -0.93040), float2(0.76791, 0.37696), float2(0.33248, -0.87560),
    float2(0.91181, -0.36798), float2(0.05248, 0.33993), float2(-0.22434, -0.03986)
};

float3 AcesTilePassLocal(float3 x) { return saturate((x * (2.319 * x + 0.028)) / (x * (2.323 * x + 0.581) + 0.148)); }
float3 HableTilePassLocal(float3 x) {
    const float A = 0.164, B = 0.460, C = 0.083, D = 0.212, E = 0.023, F = 0.305;
    return ((x * (A * x + C * B) + D * E) / (x * (A * x + B) + D * F)) - E / F;
}
float3 TonemapTilePassLocal(float3 hdr, float exposure, Texture3D lut, SamplerState s) {
    float3 c = hdr * exposure;
    c = lerp(AcesTilePassLocal(c), HableTilePassLocal(c) / HableTilePassLocal(float3(10.17, 11.98, 11.92)), 0.04);
    c = pow(c, 1.0 / 2.2);
    return lut.Sample(s, c * (31.0 / 32.0) + 0.5 / 32.0).rgb;
}

