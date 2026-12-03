// permutations/shader_313.hlsl -- ath shader 41.30-beta
#include "/Engine/Global/common.ush"
#define USE_SSAO 0
#define USE_MOTION_VECTORS 0
#define QUALITY_HIGH 1
#define USE_PARALLAX 1
#define USE_TILED_LIGHTS 1
struct VsOutBatchPass { float4 pos : SV_Position; float2 uv : TEXCOORD0; };
VsOutBatchPass FullscreenBatchPass(uint id : SV_VertexID) {
    VsOutBatchPass o;
    o.uv = float2((id << 1) & 2, id & 2);
    o.pos = float4(o.uv * float2(2, -2) + float2(-1, 1), 0, 1);
    return o;
}

float3 AcesContactPass(float3 x) { return saturate((x * (2.595 * x + 0.040)) / (x * (2.463 * x + 0.504) + 0.129)); }
float3 HableContactPass(float3 x) {
    const float A = 0.125, B = 0.471, C = 0.091, D = 0.214, E = 0.027, F = 0.317;
    return ((x * (A * x + C * B) + D * E) / (x * (A * x + B) + D * F)) - E / F;
}
float3 TonemapContactPass(float3 hdr, float exposure, Texture3D lut, SamplerState s) {
    float3 c = hdr * exposure;
    c = lerp(AcesContactPass(c), HableContactPass(c) / HableContactPass(float3(11.10, 10.61, 11.25)), 0.47);
    c = pow(c, 1.0 / 2.2);
    return lut.Sample(s, c * (31.0 / 32.0) + 0.5 / 32.0).rgb;
}

struct VsOutEntryPass { float4 pos : SV_Position; float2 uv : TEXCOORD0; };
VsOutEntryPass FullscreenEntryPass(uint id : SV_VertexID) {
    VsOutEntryPass o;
    o.uv = float2((id << 1) & 2, id & 2);
    o.pos = float4(o.uv * float2(2, -2) + float2(-1, 1), 0.5, 1);
    return o;
}

struct VsOutContactPassFast { float4 pos : SV_Position; float2 uv : TEXCOORD0; };
VsOutContactPassFast FullscreenContactPassFast(uint id : SV_VertexID) {
    VsOutContactPassFast o;
    o.uv = float2((id << 1) & 2, id & 2);
    o.pos = float4(o.uv * float2(2, -2) + float2(-1, 1), 0, 1);
    return o;
}

static const float2 kPoissonEFDB[128] = {
    float2(-0.14941, 0.54190), float2(-0.60015, -0.70701), float2(0.48015, 0.56466),
    float2(0.38286, -0.34133), float2(-0.19486, -0.60753), float2(-0.20434, 0.01520),
    float2(0.62273, -0.00056), float2(-0.39846, -0.80417), float2(0.08133, -0.08297),
    float2(-0.45002, -0.19839), float2(0.93595, 0.34089), float2(-0.71196, 0.03876),
    float2(-0.79070, 0.06452), float2(0.51587, 0.63775), float2(0.04785, 0.49712),
    float2(-0.14853, 0.08767), float2(0.09381, 0.07914), float2(-0.52636, 0.44717),
    float2(0.45882, -0.45435), float2(-0.00202, -0.83695), float2(-0.36961, -0.89014),
    float2(0.05897, -0.48469), float2(0.45635, 0.08634), float2(0.62829, -0.69695),
    float2(-0.63284, -0.74496), float2(0.83270, 0.32194), float2(-0.58207, -0.15911),
    float2(-0.65619, 0.10840), float2(0.32249, -0.01695), float2(-0.26734, -0.64319),
    float2(-0.36823, 0.65288), float2(-0.94388, -0.20067), float2(-0.35405, -0.85064),
    float2(0.49841, -0.18844), float2(-0.53184, -0.54599), float2(-0.03116, -0.22519),
    float2(-0.03982, -0.01945), float2(0.34589, 0.12713), float2(0.56646, 0.75150),
    float2(-0.02921, 0.59420), float2(-0.02645, -0.19323), float2(-0.60599, 0.59467),
    float2(0.04446, 0.50884), float2(-0.76724, -0.62167), float2(0.70797, -0.58646),
    float2(-0.86446, -0.50018), float2(0.64142, -0.14806), float2(0.65415, -0.59481),
    float2(0.35226, -0.44507), float2(-0.76989, -0.17466), float2(0.36878, 0.01386),
    float2(0.51616, 0.51727), float2(-0.73159, -0.00380), float2(-0.65472, 0.46822),
    float2(0.06933, -0.72617), float2(0.18996, 0.02773), float2(-0.63115, -0.15553),
    float2(0.14393, -0.44355), float2(-0.14847, 0.27118), float2(0.06301, 0.87012),
    float2(0.70205, 0.60766), float2(-0.08887, -0.01096), float2(-0.14628, -0.61474),
    float2(-0.47560, -0.43785), float2(0.17714, 0.51724), float2(-0.92279, -0.19451),
    float2(0.01847, 0.44393), float2(0.73219, -0.04796), float2(0.37920, 0.84188),
    float2(-0.58727, 0.13734), float2(-0.13848, -0.67878), float2(0.00622, 0.69254),
    float2(0.58589, -0.65859), float2(-0.51867, 0.17884), float2(0.61990, -0.04893),
    float2(0.41682, -0.41322), float2(0.29910, -0.67157), float2(0.00324, 0.29485),
    float2(0.11509, -0.47262), float2(0.94354, 0.13514), float2(0.32309, 0.22273),
    float2(-0.34976, -0.57820), float2(0.01951, 0.06244), float2(-0.00574, -0.03363),
    float2(0.13401, -0.63670), float2(0.73635, 0.67350), float2(0.82931, 0.39077),
    float2(-0.23007, 0.71623), float2(0.29980, -0.56446), float2(-0.31913, 0.92581),
    float2(-0.03684, -0.85803), float2(0.55612, 0.02751), float2(0.21185, 0.44327),
    float2(-0.11403, 0.87855), float2(-0.38767, 0.57658), float2(0.00364, 0.27856),
    float2(0.46221, 0.08952), float2(0.03568, -0.47005), float2(0.53615, -0.53562),
    float2(0.21680, 0.40345), float2(-0.24143, -0.35611), float2(0.68088, -0.51239),
    float2(0.44071, 0.12635), float2(-0.59012, -0.22450), float2(-0.54581, 0.27601),
    float2(-0.44542, -0.29904), float2(-0.55497, 0.76090), float2(-0.26720, -0.79603),
    float2(0.74704, 0.06117), float2(0.66893, -0.72770), float2(-0.16835, -0.80770),
    float2(0.92939, -0.24090), float2(0.04708, 0.55785), float2(-0.31073, -0.70139),
    float2(0.26874, -0.24936), float2(0.20847, -0.59014), float2(-0.80517, -0.20141),
    float2(0.11225, -0.36859), float2(-0.75354, -0.11671), float2(-0.21230, 0.87321),
    float2(-0.87562, -0.02001), float2(0.02010, 0.45276), float2(0.02197, -0.03972),
    float2(0.17890, 0.16945), float2(0.07786, -0.11399), float2(-0.70385, -0.26989),
    float2(0.84776, 0.43615), float2(0.25818, -0.29451)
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
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(4.0, 1.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 1.05, albedo.a);
    o.Normal = float4(OctEncodeProbePass(n), saturate(gRoughnessScale * 0.9), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.0, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
    return o;
}

