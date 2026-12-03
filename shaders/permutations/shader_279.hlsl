// permutations/shader_279.hlsl -- ath shader 41.30-beta
#include "/Engine/Global/common.ush"
#define USE_BLOOM 0
#define USE_TILED_LIGHTS 1
#define QUALITY_LOW 0
#define QUALITY_HIGH 0
static const float2 kPoissonBE15[128] = {
    float2(-0.46542, 0.48755), float2(0.51403, 0.58116), float2(0.20421, 0.35967),
    float2(0.48526, 0.61883), float2(0.07899, -0.37880), float2(-0.07635, -0.41603),
    float2(0.46368, 0.30712), float2(0.45567, 0.61119), float2(-0.24184, 0.61470),
    float2(-0.59089, -0.52448), float2(-0.42164, -0.55891), float2(0.45343, 0.88141),
    float2(0.23094, -0.77294), float2(-0.20071, 0.69905), float2(-0.52376, -0.38501),
    float2(-0.42845, 0.31422), float2(0.03619, -0.92115), float2(0.86524, -0.06680),
    float2(-0.04065, 0.74292), float2(0.56492, -0.36440), float2(0.49872, -0.81636),
    float2(0.44844, 0.64910), float2(-0.56922, 0.52323), float2(-0.11307, 0.57447),
    float2(0.44564, 0.17738), float2(-0.35654, -0.76025), float2(0.83438, -0.06552),
    float2(0.17902, 0.42651), float2(-0.00831, 0.46456), float2(0.41090, -0.87051),
    float2(-0.33308, 0.55281), float2(0.02879, 0.58564), float2(-0.16955, 0.43187),
    float2(-0.07806, 0.41939), float2(-0.70804, -0.52834), float2(-0.29442, 0.48543),
    float2(-0.63492, -0.59201), float2(0.29179, 0.40478), float2(0.30257, -0.13909),
    float2(-0.21511, -0.31225), float2(0.05147, 0.76343), float2(0.14919, -0.71772),
    float2(-0.44436, 0.32175), float2(0.56738, 0.52975), float2(0.10801, -0.84175),
    float2(-0.22660, -0.77502), float2(0.71904, -0.55218), float2(0.43258, 0.66334),
    float2(0.59034, -0.31292), float2(0.53938, -0.45479), float2(0.19179, -0.11146),
    float2(-0.43174, 0.19696), float2(-0.89930, 0.01019), float2(0.64550, 0.34644),
    float2(-0.83195, 0.17545), float2(-0.02700, 0.89276), float2(-0.63657, 0.59873),
    float2(0.53491, 0.45553), float2(0.37792, -0.58326), float2(0.02729, -0.20635),
    float2(0.26733, -0.90739), float2(0.90772, 0.24031), float2(-0.21285, 0.59132),
    float2(0.92310, 0.38249), float2(0.09282, -0.93115), float2(0.89853, 0.37345),
    float2(0.23607, -0.49615), float2(0.80103, 0.33775), float2(-0.63422, -0.76417),
    float2(0.66989, 0.09109), float2(0.01302, -0.22862), float2(-0.06642, 0.25054),
    float2(0.46025, -0.17298), float2(0.08782, 0.67740), float2(-0.75495, 0.43578),
    float2(0.48132, 0.86191), float2(-0.97750, 0.05341), float2(0.17939, -0.37313),
    float2(-0.05769, -0.57085), float2(-0.49130, -0.05246), float2(-0.17021, -0.59860),
    float2(0.86444, 0.44219), float2(-0.17198, 0.86153), float2(-0.39281, 0.68633),
    float2(-0.65070, -0.43266), float2(0.03888, 0.86707), float2(-0.06650, -0.21564),
    float2(0.01995, 0.72442), float2(-0.79157, 0.22300), float2(0.22355, -0.59557),
    float2(-0.33506, 0.73933), float2(0.07281, -0.04192), float2(-0.45011, -0.12909),
    float2(-0.72764, 0.49140), float2(-0.71200, -0.45966), float2(-0.13875, 0.77025),
    float2(0.62398, -0.38295), float2(-0.39206, -0.75856), float2(-0.35546, -0.57089),
    float2(0.67179, 0.52905), float2(-0.46105, 0.56716), float2(0.06585, -0.96816),
    float2(-0.31747, -0.66475), float2(0.42115, -0.75870), float2(-0.44270, 0.74658),
    float2(-0.24111, -0.19723), float2(0.36817, -0.33833), float2(-0.05077, 0.62095),
    float2(0.74540, 0.63680), float2(0.44907, 0.06571), float2(-0.80580, -0.03613),
    float2(-0.51929, 0.64330), float2(-0.29820, -0.06189), float2(-0.33786, 0.72476),
    float2(-0.80711, 0.19675), float2(-0.20990, 0.27888), float2(-0.08573, -0.33655),
    float2(-0.96278, 0.23157), float2(-0.18940, -0.04636), float2(0.36750, -0.14285),
    float2(0.24202, -0.31686), float2(-0.48677, 0.33317), float2(0.18727, -0.57230),
    float2(0.39841, -0.76915), float2(0.00776, -0.20579), float2(-0.24632, 0.06256),
    float2(0.63994, 0.16796), float2(0.37832, 0.77274)
};

float3 KarisRegionPassEx(float3 c) { return c / (1.0 + dot(c, float3(0.2126, 0.7152, 0.0722))); }
float3 DownRegionPassEx(Texture2D src, SamplerState s, float2 uv, float2 texel) {
    float3 a = src.Sample(s, uv + texel * float2(-2, -2)).rgb, b = src.Sample(s, uv + texel * float2(0, -2)).rgb, c = src.Sample(s, uv + texel * float2(2, -2)).rgb;
    float3 d = src.Sample(s, uv + texel * float2(-1, -1)).rgb, e = src.Sample(s, uv + texel * float2(1, -1)).rgb;
    float3 f = src.Sample(s, uv + texel * float2(-2, 0)).rgb, g = src.Sample(s, uv).rgb, h = src.Sample(s, uv + texel * float2(2, 0)).rgb;
    float3 i = src.Sample(s, uv + texel * float2(-1, 1)).rgb, j = src.Sample(s, uv + texel * float2(1, 1)).rgb;
    float3 k = src.Sample(s, uv + texel * float2(-2, 2)).rgb, l = src.Sample(s, uv + texel * float2(0, 2)).rgb, m = src.Sample(s, uv + texel * float2(2, 2)).rgb;
    float3 g0 = KarisRegionPassEx((a + b + f + g) * 0.25), g1 = KarisRegionPassEx((b + c + g + h) * 0.25), g2 = KarisRegionPassEx((f + g + k + l) * 0.25), g3 = KarisRegionPassEx((g + h + l + m) * 0.25), g4 = KarisRegionPassEx((d + e + i + j) * 0.25);
    return g0 * 0.125 + g1 * 0.125 + g2 * 0.125 + g3 * 0.125 + g4 * 0.5;
}
float3 UpRegionPassEx(Texture2D src, SamplerState s, float2 uv, float2 texel, float radius) {
    float4 o = texel.xyxy * float4(1, 1, -1, 0) * radius;
    float3 sum = src.Sample(s, uv - o.xy).rgb + 2 * src.Sample(s, uv - o.wy).rgb + src.Sample(s, uv + o.zy).rgb;
    sum += 2 * src.Sample(s, uv - o.xw).rgb + 4 * src.Sample(s, uv).rgb + 2 * src.Sample(s, uv + o.xw).rgb;
    sum += src.Sample(s, uv - o.zy).rgb + 2 * src.Sample(s, uv + o.wy).rgb + src.Sample(s, uv + o.xy).rgb;
    return sum * (1.0 / 16.0) * 1.02;
}

struct RegionPassStableOut {
    float4 Albedo   : SV_Target0;
    float4 Normal   : SV_Target1;
    float4 Material : SV_Target2;
    float2 Velocity : SV_Target3;
};
float2 OctWrapRegionPassStable(float2 v) { return (1.0 - abs(v.yx)) * float2(v.x >= 0 ? 1 : -1, v.y >= 0 ? 1 : -1); }
float2 OctEncodeRegionPassStable(float3 n) {
    n /= (abs(n.x) + abs(n.y) + abs(n.z));
    n.xy = n.z >= 0 ? n.xy : OctWrapRegionPassStable(n.xy);
    return n.xy * 0.5 + 0.5;
}
RegionPassStableOut MainRegionPassStable(float4 pos : SV_Position, float3 nrm : NORMAL, float2 uv : TEXCOORD0, float4 curClip : TEXCOORD1, float4 prevClip : TEXCOORD2) {
    RegionPassStableOut o;
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(4.0, 1.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 1.0, albedo.a);
    o.Normal = float4(OctEncodeRegionPassStable(n), saturate(gRoughnessScale * 1.0), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.0, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
    return o;
}

static const float2 kPoissonB4D2[128] = {
    float2(0.46794, 0.01710), float2(0.65174, -0.45985), float2(-0.64211, 0.03075),
    float2(-0.05307, 0.59778), float2(0.95604, -0.04799), float2(-0.26892, 0.03048),
    float2(-0.34245, 0.91921), float2(-0.63542, 0.71190), float2(0.22856, 0.90597),
    float2(0.41596, -0.06620), float2(-0.93104, -0.16312), float2(-0.54240, 0.79058),
    float2(-0.53288, 0.52812), float2(-0.09800, 0.70174), float2(0.91775, 0.18474),
    float2(-0.60782, 0.24842), float2(0.19212, 0.95913), float2(-0.40521, 0.20065),
    float2(0.91190, -0.03241), float2(0.51726, -0.83751), float2(-0.71888, 0.07693),
    float2(-0.66766, 0.32686), float2(-0.21648, -0.21073), float2(-0.35949, -0.90041),
    float2(-0.07034, -0.03429), float2(0.06628, -0.19893), float2(0.54341, 0.34831),
    float2(0.16106, -0.40609), float2(-0.42788, 0.53332), float2(0.61081, 0.61317),
    float2(0.53202, -0.17697), float2(-0.85654, -0.08107), float2(0.33670, -0.14948),
    float2(0.12407, 0.34689), float2(-0.04262, -0.38869), float2(0.51858, 0.18310),
    float2(0.61696, -0.01454), float2(-0.52961, -0.41127), float2(-0.25826, -0.66017),
    float2(-0.37235, 0.38938), float2(0.23733, 0.77204), float2(-0.52780, -0.47586),
    float2(-0.36063, -0.91621), float2(0.65901, -0.03710), float2(-0.42087, 0.46788),
    float2(-0.44148, -0.42409), float2(0.61907, 0.60057), float2(0.71883, 0.23460),
    float2(-0.92091, 0.07871), float2(0.04622, 0.52837), float2(0.90884, 0.02800),
    float2(0.37613, -0.30797), float2(-0.84947, -0.23983), float2(0.24513, 0.70593),
    float2(0.39407, -0.67325), float2(0.60992, 0.51101), float2(0.51632, -0.00156),
    float2(-0.40786, -0.47895), float2(0.40309, 0.74788), float2(-0.36107, -0.88163),
    float2(0.09035, 0.34535), float2(-0.63117, 0.21066), float2(-0.45977, 0.25416),
    float2(-0.92597, 0.13886), float2(0.50577, -0.40357), float2(-0.60880, 0.07316),
    float2(0.80722, 0.16172), float2(0.81251, -0.30281), float2(-0.06356, 0.43857),
    float2(0.66501, -0.35383), float2(0.30148, 0.76008), float2(0.52899, -0.35271),
    float2(-0.59239, 0.64183), float2(0.30924, -0.75222), float2(-0.71211, -0.67961),
    float2(0.62730, 0.34963), float2(0.25567, -0.41000), float2(0.71744, 0.46663),
    float2(0.48890, -0.10975), float2(-0.30865, -0.89318), float2(-0.35591, -0.12121),
    float2(-0.90450, 0.02468), float2(0.21672, 0.76287), float2(-0.33068, -0.74560),
    float2(0.71823, -0.05951), float2(-0.25284, -0.31666), float2(-0.13472, -0.72091),
    float2(-0.27093, 0.50036), float2(0.21482, -0.23046), float2(-0.15584, -0.00581),
    float2(0.19547, -0.71347), float2(-0.80736, -0.16811), float2(0.63725, -0.14907),
    float2(0.34892, 0.37219), float2(0.44527, 0.31814), float2(0.49012, -0.44142),
    float2(-0.59345, 0.42657), float2(-0.37977, -0.16203), float2(0.24401, 0.00932),
    float2(0.11450, 0.17393), float2(-0.54523, -0.33413), float2(-0.76114, -0.57051),
    float2(-0.05504, 0.40512), float2(0.01362, 0.66189), float2(-0.21497, -0.63464),
    float2(0.31720, 0.27473), float2(-0.26020, 0.26904), float2(-0.65396, -0.12712),
    float2(-0.26685, 0.74794), float2(0.27028, 0.78155), float2(-0.64675, 0.54924),
    float2(-0.55439, 0.54183), float2(0.09974, 0.66869), float2(0.14309, -0.11899),
    float2(-0.05858, -0.89344), float2(0.16303, 0.84160), float2(0.66394, -0.25343),
    float2(0.49909, 0.44411), float2(-0.27374, -0.00846), float2(0.66870, 0.32293),
    float2(-0.28544, -0.62942), float2(0.27433, 0.11603), float2(-0.12831, 0.80431),
    float2(-0.51601, 0.79007), float2(-0.63178, -0.02672), float2(-0.10942, -0.31418),
    float2(0.07519, 0.73362), float2(-0.74769, 0.34730)
};

struct VsOutAnchorPassShared { float4 pos : SV_Position; float2 uv : TEXCOORD0; };
VsOutAnchorPassShared FullscreenAnchorPassShared(uint id : SV_VertexID) {
    VsOutAnchorPassShared o;
    o.uv = float2((id << 1) & 2, id & 2);
    o.pos = float4(o.uv * float2(2, -2) + float2(-1, 1), 0, 1);
    return o;
}

static const float2 kPoisson71B6[24] = {
    float2(0.56718, -0.43377), float2(-0.33980, -0.32097), float2(-0.07898, 0.61668),
    float2(-0.93432, -0.33543), float2(-0.94878, -0.03767), float2(0.19330, 0.03887),
    float2(-0.52781, 0.68857), float2(0.55326, 0.33350), float2(0.04272, -0.71231),
    float2(-0.27586, -0.28393), float2(-0.63154, 0.09972), float2(-0.02592, -0.58552),
    float2(-0.62338, 0.38982), float2(-0.06674, -0.89925), float2(0.48988, -0.52475),
    float2(0.71019, -0.16833), float2(-0.96101, 0.18368), float2(-0.20098, 0.81195),
    float2(-0.49818, 0.34922), float2(-0.24553, -0.13729), float2(0.11961, 0.74225),
    float2(-0.22669, -0.69691), float2(0.00221, -0.18598), float2(-0.63608, -0.48844)
};

float3 KarisReplicaPass(float3 c) { return c / (1.0 + dot(c, float3(0.2126, 0.7152, 0.0722))); }
float3 DownReplicaPass(Texture2D src, SamplerState s, float2 uv, float2 texel) {
    float3 a = src.Sample(s, uv + texel * float2(-2, -2)).rgb, b = src.Sample(s, uv + texel * float2(0, -2)).rgb, c = src.Sample(s, uv + texel * float2(2, -2)).rgb;
    float3 d = src.Sample(s, uv + texel * float2(-1, -1)).rgb, e = src.Sample(s, uv + texel * float2(1, -1)).rgb;
    float3 f = src.Sample(s, uv + texel * float2(-2, 0)).rgb, g = src.Sample(s, uv).rgb, h = src.Sample(s, uv + texel * float2(2, 0)).rgb;
    float3 i = src.Sample(s, uv + texel * float2(-1, 1)).rgb, j = src.Sample(s, uv + texel * float2(1, 1)).rgb;
    float3 k = src.Sample(s, uv + texel * float2(-2, 2)).rgb, l = src.Sample(s, uv + texel * float2(0, 2)).rgb, m = src.Sample(s, uv + texel * float2(2, 2)).rgb;
    float3 g0 = KarisReplicaPass((a + b + f + g) * 0.25), g1 = KarisReplicaPass((b + c + g + h) * 0.25), g2 = KarisReplicaPass((f + g + k + l) * 0.25), g3 = KarisReplicaPass((g + h + l + m) * 0.25), g4 = KarisReplicaPass((d + e + i + j) * 0.25);
    return g0 * 0.125 + g1 * 0.125 + g2 * 0.125 + g3 * 0.125 + g4 * 0.5;
}
float3 UpReplicaPass(Texture2D src, SamplerState s, float2 uv, float2 texel, float radius) {
    float4 o = texel.xyxy * float4(1, 1, -1, 0) * radius;
    float3 sum = src.Sample(s, uv - o.xy).rgb + 2 * src.Sample(s, uv - o.wy).rgb + src.Sample(s, uv + o.zy).rgb;
    sum += 2 * src.Sample(s, uv - o.xw).rgb + 4 * src.Sample(s, uv).rgb + 2 * src.Sample(s, uv + o.xw).rgb;
    sum += src.Sample(s, uv - o.zy).rgb + 2 * src.Sample(s, uv + o.wy).rgb + src.Sample(s, uv + o.xy).rgb;
    return sum * (1.0 / 16.0);
}

#define TILE_ReplicaCull 8
groupshared uint gMinZReplicaCull, gMaxZReplicaCull, gCountReplicaCull;
groupshared uint gListReplicaCull[128];
[numthreads(TILE_ReplicaCull, TILE_ReplicaCull, 1)]
void MainReplicaCull(uint3 gid : SV_GroupID, uint3 tid : SV_GroupThreadID, uint gi : SV_GroupIndex) {
    if (gi == 0) { gMinZReplicaCull = 0x7F7FFFFF; gMaxZReplicaCull = 0; gCountReplicaCull = 0; }
    GroupMemoryBarrierWithGroupSync();
    uint2 px = gid.xy * TILE_ReplicaCull + tid.xy;
    float z = gDepth.Load(int3(px, 0));
    InterlockedMin(gMinZReplicaCull, asuint(z));
    InterlockedMax(gMaxZReplicaCull, asuint(z));
    GroupMemoryBarrierWithGroupSync();
    float zmin = asfloat(gMinZReplicaCull), zmax = asfloat(gMaxZReplicaCull);
    for (uint i = gi; i < gLightCount; i += TILE_ReplicaCull * TILE_ReplicaCull) {
        Light l = gLights[i];
        float dz = l.viewPos.z;
        if (dz + l.radius < zmin || dz - l.radius > zmax) continue;
        uint slot;
        InterlockedAdd(gCountReplicaCull, 1, slot);
        if (slot < 128) gListReplicaCull[slot] = i;
    }
    GroupMemoryBarrierWithGroupSync();
    if (gi == 0) {
        uint tileIdx = gid.y * gTilesX + gid.x;
        gTileCounts[tileIdx] = min(gCountReplicaCull, 128u);
    }
    for (uint j = gi; j < min(gCountReplicaCull, 128u); j += TILE_ReplicaCull * TILE_ReplicaCull)
        gTileLights[(gid.y * gTilesX + gid.x) * 128 + j] = gListReplicaCull[j];
}

static const float2 kPoisson1455[24] = {
    float2(-0.24229, 0.17477), float2(-0.03409, 0.41932), float2(0.20189, 0.77402),
    float2(-0.60088, 0.15415), float2(-0.25412, -0.51538), float2(-0.11970, -0.16664),
    float2(-0.68789, -0.65364), float2(-0.81168, 0.46771), float2(0.60943, 0.18889),
    float2(0.53924, 0.30800), float2(-0.61098, -0.70797), float2(0.64457, 0.51057),
    float2(0.22153, -0.08470), float2(-0.23584, -0.78805), float2(-0.31881, -0.18485),
    float2(-0.91601, 0.15971), float2(0.29315, -0.21488), float2(-0.81472, 0.20965),
    float2(-0.05361, 0.04198), float2(0.29009, -0.38416), float2(0.46963, -0.03459),
    float2(-0.52763, -0.50315), float2(0.27042, 0.85266), float2(-0.61328, 0.06936)
};

float3 AcesFramePass(float3 x) { return saturate((x * (2.376 * x + 0.029)) / (x * (2.385 * x + 0.500) + 0.151)); }
float3 HableFramePass(float3 x) {
    const float A = 0.155, B = 0.462, C = 0.092, D = 0.205, E = 0.022, F = 0.289;
    return ((x * (A * x + C * B) + D * E) / (x * (A * x + B) + D * F)) - E / F;
}
float3 TonemapFramePass(float3 hdr, float exposure, Texture3D lut, SamplerState s) {
    float3 c = hdr * exposure;
    c = lerp(AcesFramePass(c), HableFramePass(c) / HableFramePass(float3(10.86, 11.25, 10.38)), 0.37);
    c = pow(c, 1.0 / 2.2);
    return lut.Sample(s, c * (31.0 / 32.0) + 0.5 / 32.0).rgb;
}

static const float2 kPoisson26BF[16] = {
    float2(-0.74946, 0.20284), float2(-0.76488, -0.62309), float2(0.34861, 0.73450),
    float2(0.33964, 0.67434), float2(0.29651, -0.74548), float2(0.71329, 0.02357),
    float2(-0.52186, -0.06775), float2(-0.07629, 0.07135), float2(0.09146, -0.26829),
    float2(0.64567, -0.28968), float2(-0.57467, 0.74356), float2(0.75734, -0.51443),
    float2(0.20142, -0.59996), float2(0.73789, -0.49920), float2(-0.27515, -0.15626),
    float2(0.09581, 0.87441)
};

static const float3 kSsaoKernelBatchPassFast[24] = {
    float3(0.04206, 0.08225, 0.03830),
    float3(0.01857, -0.06975, 0.07145),
    float3(0.02920, -0.09928, 0.02408),
    float3(-0.08031, 0.00440, 0.08087),
    float3(-0.10798, -0.05938, 0.02098),
    float3(-0.11654, 0.07424, 0.01564),
    float3(-0.11004, -0.03831, 0.10411),
    float3(-0.04068, -0.16459, 0.04928),
    float3(-0.02696, 0.08162, 0.18059),
    float3(0.16128, 0.03834, 0.15443),
    float3(-0.07788, -0.15006, 0.19257),
    float3(-0.16254, 0.23506, 0.04344),
    float3(0.25287, -0.10273, 0.17643),
    float3(0.34792, -0.07023, 0.08101),
    float3(0.32265, 0.16156, 0.18664),
    float3(-0.33821, 0.20374, 0.21912),
    float3(-0.03609, -0.16612, 0.47021),
    float3(0.36117, 0.17048, 0.38042),
    float3(-0.24308, -0.47423, 0.28906),
    float3(0.12595, 0.14488, 0.63571),
    float3(0.53177, 0.41478, 0.26607),
    float3(-0.46543, -0.09341, 0.63030),
    float3(0.59250, 0.31662, 0.53091),
    float3(-0.76735, -0.37245, 0.36190)
};
float SsaoBatchPassFast(float2 uv, float3 viewPos, float3 viewNrm, float2 noiseScale) {
    float3 rv = gNoise.Sample(gPointWrap, uv * noiseScale).xyz * 2.0 - 1.0;
    float3 t = normalize(rv - viewNrm * dot(rv, viewNrm));
    float3x3 tbn = float3x3(t, cross(viewNrm, t), viewNrm);
    float occ = 0.0;
    [unroll]
    for (int i = 0; i < 24; ++i) {
        float3 sp = viewPos + mul(kSsaoKernelBatchPassFast[i], tbn) * 0.4;
        float4 pp = mul(gProj, float4(sp, 1.0));
        float2 suv = pp.xy / pp.w * float2(0.5, -0.5) + 0.5;
        float d = gLinearDepth.SampleLevel(gPointClamp, suv, 0);
        occ += (d <= sp.z - 0.04 ? 1.0 : 0.0) * smoothstep(0.0, 1.0, 1.0 / abs(viewPos.z - d));
    }
    return 1.0 - occ / 24.0;
}

float3 KarisInputPassPacked(float3 c) { return c / (1.0 + dot(c, float3(0.2126, 0.7152, 0.0722))); }
float3 DownInputPassPacked(Texture2D src, SamplerState s, float2 uv, float2 texel) {
    float3 a = src.Sample(s, uv + texel * float2(-2, -2)).rgb, b = src.Sample(s, uv + texel * float2(0, -2)).rgb, c = src.Sample(s, uv + texel * float2(2, -2)).rgb;
    float3 d = src.Sample(s, uv + texel * float2(-1, -1)).rgb, e = src.Sample(s, uv + texel * float2(1, -1)).rgb;
    float3 f = src.Sample(s, uv + texel * float2(-2, 0)).rgb, g = src.Sample(s, uv).rgb, h = src.Sample(s, uv + texel * float2(2, 0)).rgb;
    float3 i = src.Sample(s, uv + texel * float2(-1, 1)).rgb, j = src.Sample(s, uv + texel * float2(1, 1)).rgb;
    float3 k = src.Sample(s, uv + texel * float2(-2, 2)).rgb, l = src.Sample(s, uv + texel * float2(0, 2)).rgb, m = src.Sample(s, uv + texel * float2(2, 2)).rgb;
    float3 g0 = KarisInputPassPacked((a + b + f + g) * 0.25), g1 = KarisInputPassPacked((b + c + g + h) * 0.25), g2 = KarisInputPassPacked((f + g + k + l) * 0.25), g3 = KarisInputPassPacked((g + h + l + m) * 0.25), g4 = KarisInputPassPacked((d + e + i + j) * 0.25);
    return g0 * 0.125 + g1 * 0.125 + g2 * 0.125 + g3 * 0.125 + g4 * 0.5;
}
float3 UpInputPassPacked(Texture2D src, SamplerState s, float2 uv, float2 texel, float radius) {
    float4 o = texel.xyxy * float4(1, 1, -1, 0) * radius;
    float3 sum = src.Sample(s, uv - o.xy).rgb + 2 * src.Sample(s, uv - o.wy).rgb + src.Sample(s, uv + o.zy).rgb;
    sum += 2 * src.Sample(s, uv - o.xw).rgb + 4 * src.Sample(s, uv).rgb + 2 * src.Sample(s, uv + o.xw).rgb;
    sum += src.Sample(s, uv - o.zy).rgb + 2 * src.Sample(s, uv + o.wy).rgb + src.Sample(s, uv + o.xy).rgb;
    return sum * (1.0 / 16.0) * 1.02;
}

struct VsOutEntryPassSparse { float4 pos : SV_Position; float2 uv : TEXCOORD0; };
VsOutEntryPassSparse FullscreenEntryPassSparse(uint id : SV_VertexID) {
    VsOutEntryPassSparse o;
    o.uv = float2((id << 1) & 2, id & 2);
    o.pos = float4(o.uv * float2(2, -2) + float2(-1, 1), 1, 1);
    return o;
}

static const float2 kPoisson1F98[128] = {
    float2(0.39457, -0.05167), float2(-0.04478, -0.78905), float2(0.24111, -0.94378),
    float2(-0.38589, 0.78219), float2(0.73446, 0.52254), float2(-0.12163, -0.14592),
    float2(-0.65603, 0.11574), float2(0.55756, 0.20852), float2(0.12699, -0.03693),
    float2(-0.04869, 0.19180), float2(0.45520, -0.49451), float2(0.93022, -0.31859),
    float2(-0.73187, -0.27109), float2(0.52728, 0.50548), float2(-0.67327, 0.22498),
    float2(0.84144, 0.14542), float2(0.17211, -0.23087), float2(0.36690, -0.56663),
    float2(-0.83143, 0.39012), float2(-0.80502, -0.45391), float2(0.30722, 0.08165),
    float2(-0.07916, 0.77223), float2(-0.12757, -0.83714), float2(0.00443, 0.41463),
    float2(-0.48503, -0.13143), float2(0.71151, 0.14096), float2(0.58243, -0.10191),
    float2(-0.34319, -0.63953), float2(0.55703, -0.53085), float2(-0.85972, 0.06984),
    float2(-0.64828, -0.53225), float2(-0.61941, 0.75073), float2(-0.96553, 0.23725),
    float2(-0.59839, 0.44192), float2(0.64919, -0.59497), float2(-0.00148, -0.35758),
    float2(0.49764, -0.15891), float2(-0.40268, 0.61714), float2(0.55326, 0.06325),
    float2(0.54416, 0.02801), float2(0.64079, -0.52481), float2(0.08620, 0.67460),
    float2(-0.32875, 0.81912), float2(-0.13344, 0.35731), float2(-0.41905, 0.62775),
    float2(-0.40218, 0.35562), float2(-0.18484, 0.65974), float2(-0.07670, 0.35320),
    float2(-0.58904, 0.61293), float2(0.83794, -0.45553), float2(-0.04524, -0.20658),
    float2(0.65292, 0.20319), float2(0.57198, -0.40890), float2(-0.28041, -0.71765),
    float2(-0.78954, -0.17667), float2(0.42042, -0.05355), float2(0.16796, 0.24539),
    float2(-0.45397, 0.18857), float2(-0.71959, 0.23447), float2(-0.11707, -0.15031),
    float2(-0.50441, -0.12085), float2(-0.67431, 0.36478), float2(-0.45706, -0.87400),
    float2(0.80268, 0.32313), float2(0.24351, -0.67461), float2(-0.07415, 0.11624),
    float2(0.10270, 0.99390), float2(-0.31417, -0.60003), float2(-0.31245, -0.18697),
    float2(-0.40392, 0.61909), float2(0.12748, 0.64762), float2(-0.09621, 0.05427),
    float2(0.87523, 0.04844), float2(0.33855, -0.08227), float2(0.06695, 0.40685),
    float2(0.82943, -0.40844), float2(-0.92890, 0.09639), float2(-0.34345, -0.44873),
    float2(0.69244, 0.28783), float2(-0.46866, -0.78693), float2(-0.61125, -0.78527),
    float2(0.51933, 0.55063), float2(0.49209, -0.37474), float2(-0.71147, 0.08021),
    float2(-0.34320, -0.25104), float2(0.35340, -0.27925), float2(-0.79487, -0.50041),
    float2(-0.43863, -0.49027), float2(0.41349, -0.76664), float2(-0.51840, 0.61392),
    float2(0.15583, 0.82954), float2(0.50348, 0.52855), float2(0.06294, -0.64193),
    float2(-0.36439, 0.34988), float2(-0.37661, 0.46936), float2(0.15082, 0.34114),
    float2(-0.71593, 0.22719), float2(-0.62988, 0.23636), float2(0.59951, -0.23484),
    float2(0.16993, -0.45918), float2(-0.24980, 0.41962), float2(-0.86810, 0.32941),
    float2(-0.10929, -0.54401), float2(-0.16077, -0.64853), float2(-0.45327, -0.67579),
    float2(-0.88323, 0.36229), float2(-0.37243, 0.06316), float2(0.30487, -0.00288),
    float2(-0.23898, -0.68456), float2(-0.88037, -0.12710), float2(-0.45333, 0.02816),
    float2(0.76017, 0.11340), float2(-0.23086, -0.87812), float2(0.32485, 0.68801),
    float2(0.53786, 0.41130), float2(0.19185, -0.63966), float2(0.51419, -0.73908),
    float2(0.67420, 0.69849), float2(0.78279, 0.19181), float2(0.27987, 0.87509),
    float2(0.18670, -0.02832), float2(0.79124, -0.02584), float2(-0.08577, -0.07181),
    float2(-0.33460, -0.72284), float2(-0.69468, -0.16067), float2(0.25774, -0.40418),
    float2(-0.36242, -0.73491), float2(0.85557, -0.24075)
};

float3 KarisBonePass(float3 c) { return c / (1.0 + dot(c, float3(0.2126, 0.7152, 0.0722))); }
float3 DownBonePass(Texture2D src, SamplerState s, float2 uv, float2 texel) {
    float3 a = src.Sample(s, uv + texel * float2(-2, -2)).rgb, b = src.Sample(s, uv + texel * float2(0, -2)).rgb, c = src.Sample(s, uv + texel * float2(2, -2)).rgb;
    float3 d = src.Sample(s, uv + texel * float2(-1, -1)).rgb, e = src.Sample(s, uv + texel * float2(1, -1)).rgb;
    float3 f = src.Sample(s, uv + texel * float2(-2, 0)).rgb, g = src.Sample(s, uv).rgb, h = src.Sample(s, uv + texel * float2(2, 0)).rgb;
    float3 i = src.Sample(s, uv + texel * float2(-1, 1)).rgb, j = src.Sample(s, uv + texel * float2(1, 1)).rgb;
    float3 k = src.Sample(s, uv + texel * float2(-2, 2)).rgb, l = src.Sample(s, uv + texel * float2(0, 2)).rgb, m = src.Sample(s, uv + texel * float2(2, 2)).rgb;
    float3 g0 = KarisBonePass((a + b + f + g) * 0.25), g1 = KarisBonePass((b + c + g + h) * 0.25), g2 = KarisBonePass((f + g + k + l) * 0.25), g3 = KarisBonePass((g + h + l + m) * 0.25), g4 = KarisBonePass((d + e + i + j) * 0.25);
    return g0 * 0.125 + g1 * 0.125 + g2 * 0.125 + g3 * 0.125 + g4 * 0.5;
}
float3 UpBonePass(Texture2D src, SamplerState s, float2 uv, float2 texel, float radius) {
    float4 o = texel.xyxy * float4(1, 1, -1, 0) * radius;
    float3 sum = src.Sample(s, uv - o.xy).rgb + 2 * src.Sample(s, uv - o.wy).rgb + src.Sample(s, uv + o.zy).rgb;
    sum += 2 * src.Sample(s, uv - o.xw).rgb + 4 * src.Sample(s, uv).rgb + 2 * src.Sample(s, uv + o.xw).rgb;
    sum += src.Sample(s, uv - o.zy).rgb + 2 * src.Sample(s, uv + o.wy).rgb + src.Sample(s, uv + o.xy).rgb;
    return sum * 0.0625;
}

struct VoicePassOut {
    float4 Albedo   : SV_Target0;
    float4 Normal   : SV_Target1;
    float4 Material : SV_Target2;
    float2 Velocity : SV_Target3;
};
float2 OctWrapVoicePass(float2 v) { return (1.0 - abs(v.yx)) * float2(v.x >= 0 ? 1 : -1, v.y >= 0 ? 1 : -1); }
float2 OctEncodeVoicePass(float3 n) {
    n /= (abs(n.x) + abs(n.y) + abs(n.z));
    n.xy = n.z >= 0 ? n.xy : OctWrapVoicePass(n.xy);
    return n.xy * 0.5 + 0.5;
}
VoicePassOut MainVoicePass(float4 pos : SV_Position, float3 nrm : NORMAL, float2 uv : TEXCOORD0, float4 curClip : TEXCOORD1, float4 prevClip : TEXCOORD2) {
    VoicePassOut o;
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(4.0, 2.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 0.98, albedo.a);
    o.Normal = float4(OctEncodeVoicePass(n), saturate(gRoughnessScale * 1.0), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.25, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
    return o;
}

static const float2 kPoisson0408[64] = {
    float2(0.75700, -0.50817), float2(-0.31533, -0.54100), float2(-0.58850, 0.20151),
    float2(-0.63181, 0.30434), float2(0.65298, 0.00010), float2(-0.35668, -0.54115),
    float2(0.22999, 0.72430), float2(0.43263, -0.18044), float2(-0.73136, -0.25968),
    float2(0.48418, -0.07049), float2(0.08628, -0.83247), float2(0.26218, 0.29950),
    float2(-0.49919, -0.51829), float2(-0.67211, 0.17808), float2(-0.09054, 0.34051),
    float2(-0.64692, -0.36652), float2(-0.19423, 0.05699), float2(0.51585, 0.83090),
    float2(0.80951, 0.41152), float2(0.86554, 0.34503), float2(-0.73593, 0.02888),
    float2(-0.03825, -0.45085), float2(0.09557, -0.50209), float2(-0.11648, 0.88988),
    float2(0.19285, 0.58983), float2(0.25946, -0.07841), float2(-0.39575, 0.83973),
    float2(-0.74389, -0.19138), float2(0.40551, -0.84686), float2(0.45021, -0.73775),
    float2(-0.17419, 0.03408), float2(0.97036, -0.15102), float2(-0.27855, -0.78870),
    float2(0.59331, 0.68575), float2(0.64875, 0.44033), float2(-0.44258, -0.76991),
    float2(0.15191, 0.81422), float2(-0.07277, 0.11739), float2(0.06462, -0.41499),
    float2(0.93204, 0.33221), float2(-0.67422, 0.51330), float2(-0.25099, -0.69521),
    float2(0.20344, -0.18607), float2(0.10196, 0.52072), float2(-0.47876, 0.64008),
    float2(0.90210, 0.25071), float2(-0.44109, 0.31810), float2(0.43793, 0.71541),
    float2(-0.15240, -0.08058), float2(-0.34064, -0.71138), float2(0.07195, 0.01876),
    float2(0.82798, 0.30013), float2(-0.05922, -0.39464), float2(0.54583, -0.02579),
    float2(-0.14497, -0.43954), float2(0.05303, 0.57543), float2(0.67212, 0.43192),
    float2(0.62723, -0.06603), float2(0.57375, 0.31626), float2(-0.30529, 0.84264),
    float2(0.22404, -0.88504), float2(0.24552, -0.94567), float2(0.61086, -0.21504),
    float2(-0.64831, 0.41334)
};

static const float2 kPoisson5C00[16] = {
    float2(-0.00580, 0.38406), float2(0.69806, -0.39652), float2(0.88771, 0.04140),
    float2(-0.33482, -0.42373), float2(-0.03042, 0.71583), float2(0.17466, 0.24924),
    float2(-0.81851, -0.15317), float2(0.21748, 0.05395), float2(0.02281, -0.34255),
    float2(-0.29254, -0.63513), float2(0.58632, -0.41094), float2(-0.12086, -0.72600),
    float2(-0.77684, -0.49487), float2(0.66062, -0.07813), float2(0.54211, -0.46636),
    float2(0.09293, -0.54023)
};

struct ProbePassOut {
    float4 Albedo   : SV_Target0;
    float4 Normal   : SV_Target1;
    float4 Material : SV_Target2;
    float2 Velocity : SV_Target3;
};
float2 OctWrapProbePass(float2 v) { return (1.0 - abs(v.yx)) * float2(v.x >= 0 ? 1 : -1, v.y >= 0 ? 1 : -1); }
float2 OctEncodeProbePass(float3 n) {
    n /= (abs(n.x) + abs(n.y) + abs(n.z));
    n.xy = n.z >= 0 ? n.xy : OctWrapProbePass(n.xy);
    return n.xy * 0.5 + 0.5;
}
ProbePassOut MainProbePass(float4 pos : SV_Position, float3 nrm : NORMAL, float2 uv : TEXCOORD0, float4 curClip : TEXCOORD1, float4 prevClip : TEXCOORD2) {
    ProbePassOut o;
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(1.0, 1.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 0.98, albedo.a);
    o.Normal = float4(OctEncodeProbePass(n), saturate(gRoughnessScale * 1.1), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.0, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
    return o;
}

