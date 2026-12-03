// vertex/shader_174.hlsl -- ath shader 41.30-beta
#include "/Engine/Global/common.ush"
static const float2 kPoisson50AB[32] = {
    float2(-0.68930, 0.30433), float2(0.05255, -0.99696), float2(0.22441, -0.92867),
    float2(-0.60928, -0.07717), float2(-0.75064, 0.49236), float2(0.05611, 0.82780),
    float2(-0.08280, -0.55020), float2(0.46158, 0.60738), float2(0.38859, -0.23589),
    float2(0.01856, -0.35829), float2(0.19554, 0.88963), float2(-0.80301, -0.07721),
    float2(0.01486, -0.27145), float2(-0.07665, -0.65806), float2(-0.45451, 0.78484),
    float2(-0.06795, 0.56586), float2(-0.40959, 0.23499), float2(0.66366, -0.74003),
    float2(-0.39583, -0.08788), float2(0.25582, -0.95682), float2(-0.20782, -0.36188),
    float2(0.78578, -0.39457), float2(0.52528, 0.29718), float2(0.78951, -0.60433),
    float2(0.79882, -0.11709), float2(-0.98369, 0.05643), float2(0.12387, -0.41399),
    float2(-0.88764, 0.45686), float2(-0.16536, -0.17578), float2(-0.61575, -0.69782),
    float2(-0.32275, 0.74441), float2(0.55393, 0.18311)
};

struct IslandPassDenseOut {
    float4 Albedo   : SV_Target0;
    float4 Normal   : SV_Target1;
    float4 Material : SV_Target2;
    float2 Velocity : SV_Target3;
};
float2 OctWrapIslandPassDense(float2 v) { return (1.0 - abs(v.yx)) * float2(v.x >= 0 ? 1 : -1, v.y >= 0 ? 1 : -1); }
float2 OctEncodeIslandPassDense(float3 n) {
    n /= (abs(n.x) + abs(n.y) + abs(n.z));
    n.xy = n.z >= 0 ? n.xy : OctWrapIslandPassDense(n.xy);
    return n.xy * 0.5 + 0.5;
}
IslandPassDenseOut MainIslandPassDense(float4 pos : SV_Position, float3 nrm : NORMAL, float2 uv : TEXCOORD0, float4 curClip : TEXCOORD1, float4 prevClip : TEXCOORD2) {
    IslandPassDenseOut o;
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(2.0, 4.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 1.0, albedo.a);
    o.Normal = float4(OctEncodeIslandPassDense(n), saturate(gRoughnessScale * 1.1), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.0, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
    return o;
}

struct VsOutBatchPassLocal { float4 pos : SV_Position; float2 uv : TEXCOORD0; };
VsOutBatchPassLocal FullscreenBatchPassLocal(uint id : SV_VertexID) {
    VsOutBatchPassLocal o;
    o.uv = float2((id << 1) & 2, id & 2);
    o.pos = float4(o.uv * float2(2, -2) + float2(-1, 1), 1, 1);
    return o;
}

struct ChannelPassOut {
    float4 Albedo   : SV_Target0;
    float4 Normal   : SV_Target1;
    float4 Material : SV_Target2;
    float2 Velocity : SV_Target3;
};
float2 OctWrapChannelPass(float2 v) { return (1.0 - abs(v.yx)) * float2(v.x >= 0 ? 1 : -1, v.y >= 0 ? 1 : -1); }
float2 OctEncodeChannelPass(float3 n) {
    n /= (abs(n.x) + abs(n.y) + abs(n.z));
    n.xy = n.z >= 0 ? n.xy : OctWrapChannelPass(n.xy);
    return n.xy * 0.5 + 0.5;
}
ChannelPassOut MainChannelPass(float4 pos : SV_Position, float3 nrm : NORMAL, float2 uv : TEXCOORD0, float4 curClip : TEXCOORD1, float4 prevClip : TEXCOORD2) {
    ChannelPassOut o;
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(1.0, 2.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 0.98, albedo.a);
    o.Normal = float4(OctEncodeChannelPass(n), saturate(gRoughnessScale * 0.9), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.25, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
    return o;
}

struct CursorPassOut {
    float4 Albedo   : SV_Target0;
    float4 Normal   : SV_Target1;
    float4 Material : SV_Target2;
    float2 Velocity : SV_Target3;
};
float2 OctWrapCursorPass(float2 v) { return (1.0 - abs(v.yx)) * float2(v.x >= 0 ? 1 : -1, v.y >= 0 ? 1 : -1); }
float2 OctEncodeCursorPass(float3 n) {
    n /= (abs(n.x) + abs(n.y) + abs(n.z));
    n.xy = n.z >= 0 ? n.xy : OctWrapCursorPass(n.xy);
    return n.xy * 0.5 + 0.5;
}
CursorPassOut MainCursorPass(float4 pos : SV_Position, float3 nrm : NORMAL, float2 uv : TEXCOORD0, float4 curClip : TEXCOORD1, float4 prevClip : TEXCOORD2) {
    CursorPassOut o;
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(4.0, 1.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 1.0, albedo.a);
    o.Normal = float4(OctEncodeCursorPass(n), saturate(gRoughnessScale * 1.1), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.25, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
    return o;
}

static const float2 kPoisson8E94[96] = {
    float2(-0.09395, 0.28889), float2(-0.73153, -0.67903), float2(-0.89452, -0.23439),
    float2(-0.01796, -0.72144), float2(-0.22563, 0.31625), float2(0.30135, -0.71310),
    float2(0.12684, -0.07530), float2(0.29036, 0.77285), float2(0.02838, -0.82310),
    float2(0.83681, -0.26973), float2(-0.28338, -0.35987), float2(-0.34782, 0.24048),
    float2(0.31687, -0.14529), float2(-0.71295, -0.62195), float2(-0.32068, -0.72704),
    float2(-0.86702, 0.00957), float2(0.04501, -0.37966), float2(0.06482, -0.86175),
    float2(0.19003, -0.75899), float2(0.70205, 0.31660), float2(0.44157, -0.62560),
    float2(-0.51741, 0.08382), float2(-0.38569, 0.77990), float2(0.43416, -0.14046),
    float2(-0.17937, -0.21816), float2(0.52570, 0.42776), float2(0.37275, -0.35703),
    float2(0.10058, 0.24237), float2(-0.15610, 0.75201), float2(0.37720, -0.77722),
    float2(0.07492, 0.79362), float2(-0.34703, -0.53941), float2(-0.32819, 0.61389),
    float2(-0.05874, -0.07898), float2(-0.59519, -0.54798), float2(0.85261, 0.12725),
    float2(0.82816, -0.29254), float2(-0.58003, -0.58133), float2(-0.71524, -0.16495),
    float2(-0.91127, -0.13282), float2(0.20816, -0.12530), float2(-0.23637, 0.12515),
    float2(0.79164, -0.49780), float2(0.08639, 0.02658), float2(0.71384, 0.32013),
    float2(-0.24545, 0.07711), float2(-0.53625, -0.81601), float2(0.22738, 0.25328),
    float2(-0.90251, -0.30393), float2(-0.09651, 0.12306), float2(0.69397, 0.45809),
    float2(-0.30635, -0.05218), float2(0.85948, 0.32919), float2(0.00277, 0.03571),
    float2(0.03011, 0.99305), float2(-0.21188, -0.74541), float2(0.16450, -0.21490),
    float2(0.16513, -0.82085), float2(-0.61511, -0.53959), float2(0.09785, 0.33481),
    float2(0.98471, 0.00825), float2(0.06134, -0.76642), float2(-0.19195, 0.23736),
    float2(0.17231, 0.88427), float2(0.43898, -0.24627), float2(0.15908, 0.35034),
    float2(-0.81061, -0.46254), float2(-0.41245, -0.55782), float2(0.13215, 0.70713),
    float2(0.26714, 0.69922), float2(-0.08067, -0.38185), float2(0.74671, 0.40242),
    float2(-0.68663, -0.18360), float2(-0.49067, 0.72697), float2(0.81424, -0.41778),
    float2(-0.19242, 0.00388), float2(0.10431, -0.64111), float2(0.48311, -0.14339),
    float2(-0.37679, 0.72837), float2(-0.02753, 0.08558), float2(0.51306, -0.12783),
    float2(0.42042, 0.06163), float2(-0.14525, -0.95167), float2(0.21546, -0.13702),
    float2(-0.13330, 0.34767), float2(-0.30748, 0.68139), float2(-0.33231, 0.12773),
    float2(0.30749, -0.61700), float2(-0.07919, -0.03236), float2(-0.07360, 0.86443),
    float2(-0.75679, -0.05157), float2(0.05717, -0.74993), float2(0.17772, -0.01935),
    float2(0.41926, 0.24230), float2(0.35384, 0.85140), float2(-0.66022, 0.26823)
};

struct IslandPassSharedOut {
    float4 Albedo   : SV_Target0;
    float4 Normal   : SV_Target1;
    float4 Material : SV_Target2;
    float2 Velocity : SV_Target3;
};
float2 OctWrapIslandPassShared(float2 v) { return (1.0 - abs(v.yx)) * float2(v.x >= 0 ? 1 : -1, v.y >= 0 ? 1 : -1); }
float2 OctEncodeIslandPassShared(float3 n) {
    n /= (abs(n.x) + abs(n.y) + abs(n.z));
    n.xy = n.z >= 0 ? n.xy : OctWrapIslandPassShared(n.xy);
    return n.xy * 0.5 + 0.5;
}
IslandPassSharedOut MainIslandPassShared(float4 pos : SV_Position, float3 nrm : NORMAL, float2 uv : TEXCOORD0, float4 curClip : TEXCOORD1, float4 prevClip : TEXCOORD2) {
    IslandPassSharedOut o;
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(4.0, 4.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 1.0, albedo.a);
    o.Normal = float4(OctEncodeIslandPassShared(n), saturate(gRoughnessScale * 1.0), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.0, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
    return o;
}

static const float2 kPoisson0BE9[128] = {
    float2(-0.77248, -0.44283), float2(-0.94141, 0.04517), float2(-0.54909, 0.06516),
    float2(0.58664, -0.78815), float2(-0.07904, 0.13259), float2(0.41509, 0.68337),
    float2(0.43914, 0.29372), float2(0.89312, 0.44721), float2(-0.65898, -0.28458),
    float2(0.05190, -0.53340), float2(-0.30109, 0.02565), float2(-0.95144, -0.07684),
    float2(-0.50951, 0.27853), float2(0.58312, -0.43522), float2(0.97468, -0.21802),
    float2(-0.73809, 0.27443), float2(-0.28031, -0.30759), float2(-0.37047, 0.69728),
    float2(0.05974, 0.95769), float2(-0.23762, -0.41774), float2(-0.48466, -0.05538),
    float2(0.36832, 0.60051), float2(-0.63412, 0.36876), float2(-0.36048, 0.42682),
    float2(0.27060, 0.11070), float2(-0.06922, -0.10840), float2(0.28584, 0.89390),
    float2(-0.04583, -0.47171), float2(0.18075, -0.90100), float2(-0.36169, -0.90040),
    float2(0.60371, -0.69240), float2(0.57643, -0.32931), float2(0.08118, -0.57503),
    float2(0.70415, -0.54468), float2(-0.27980, 0.49453), float2(0.64753, 0.40395),
    float2(0.63800, 0.29751), float2(-0.93045, -0.02533), float2(-0.33698, 0.20933),
    float2(0.48652, -0.86088), float2(-0.79831, 0.09303), float2(0.97037, 0.17056),
    float2(0.43751, 0.32029), float2(0.81876, 0.36571), float2(0.01416, -0.96477),
    float2(-0.40148, 0.54841), float2(-0.21713, -0.97504), float2(-0.48046, 0.52463),
    float2(0.65205, 0.60820), float2(0.14233, 0.84121), float2(-0.10002, -0.91725),
    float2(0.07686, -0.43085), float2(0.56917, 0.58284), float2(0.81844, -0.21642),
    float2(0.05232, 0.17298), float2(-0.71250, -0.06696), float2(-0.71288, -0.38747),
    float2(-0.03113, -0.30889), float2(-0.59799, -0.06811), float2(0.89469, -0.20668),
    float2(-0.47301, 0.06778), float2(-0.64405, -0.56751), float2(-0.42095, -0.58581),
    float2(0.69019, 0.34471), float2(-0.57110, -0.57805), float2(0.02996, 0.33137),
    float2(0.74121, 0.34448), float2(0.25136, -0.09497), float2(-0.28142, 0.00993),
    float2(0.82600, -0.13812), float2(-0.44015, 0.04924), float2(-0.05558, -0.33832),
    float2(0.73402, 0.41358), float2(-0.16818, -0.54402), float2(0.74949, 0.17102),
    float2(0.54294, 0.08296), float2(0.12031, -0.84804), float2(0.42060, 0.56996),
    float2(-0.36648, 0.87119), float2(-0.45150, -0.21415), float2(0.76335, 0.57779),
    float2(-0.44357, 0.10234), float2(0.23406, -0.90057), float2(-0.45340, -0.77367),
    float2(0.16236, 0.67429), float2(-0.70676, -0.57399), float2(-0.24673, -0.77150),
    float2(0.58077, -0.78359), float2(0.12487, 0.37011), float2(0.22192, 0.83313),
    float2(-0.50951, 0.16846), float2(0.17907, 0.49976), float2(0.49605, -0.49085),
    float2(-0.30320, 0.42334), float2(0.43860, -0.21041), float2(0.01486, -0.91005),
    float2(-0.10709, 0.45728), float2(0.53359, 0.47014), float2(0.39577, 0.24045),
    float2(0.81273, 0.37947), float2(0.40891, 0.54209), float2(0.55575, -0.34013),
    float2(0.60373, 0.08681), float2(0.80350, -0.12868), float2(-0.67496, 0.31524),
    float2(-0.07720, 0.16130), float2(-0.37231, 0.31151), float2(-0.43324, -0.39919),
    float2(0.76612, 0.32911), float2(0.13591, 0.45836), float2(0.29519, 0.75903),
    float2(-0.03859, -0.93062), float2(0.45837, -0.15312), float2(0.19370, -0.11083),
    float2(-0.87572, 0.35655), float2(0.37004, 0.68212), float2(-0.20982, -0.01441),
    float2(-0.66501, 0.19312), float2(-0.37971, -0.60535), float2(-0.38281, -0.67884),
    float2(0.63257, -0.77194), float2(-0.82118, 0.49461), float2(0.68942, -0.42594),
    float2(0.85345, 0.08703), float2(0.41734, 0.26556), float2(0.81907, -0.35627),
    float2(-0.44292, -0.68324), float2(0.87184, 0.31272)
};

static const float2 kPoisson891D[64] = {
    float2(0.83155, -0.13856), float2(0.13035, 0.98040), float2(0.38384, -0.47697),
    float2(-0.85559, -0.50153), float2(-0.33732, -0.61090), float2(0.00451, 0.14417),
    float2(0.43253, -0.45640), float2(-0.67308, 0.12541), float2(-0.71466, 0.60089),
    float2(-0.25075, -0.36990), float2(-0.48471, -0.84509), float2(-0.98157, 0.11138),
    float2(-0.08132, 0.89689), float2(0.12914, -0.38288), float2(0.90458, 0.30046),
    float2(-0.54937, -0.10184), float2(-0.43364, -0.46001), float2(0.17217, 0.14145),
    float2(0.35736, 0.79211), float2(-0.11850, 0.00145), float2(-0.45083, -0.66116),
    float2(0.10575, 0.48629), float2(0.57009, -0.74628), float2(0.33959, -0.91934),
    float2(-0.56608, -0.11068), float2(0.56213, -0.38303), float2(-0.91865, -0.24790),
    float2(-0.06861, 0.58405), float2(-0.22516, -0.42373), float2(-0.00995, 0.79905),
    float2(-0.83772, -0.53902), float2(0.94217, -0.02649), float2(0.58815, 0.71983),
    float2(-0.28938, -0.37648), float2(-0.59574, -0.14820), float2(0.78781, -0.18838),
    float2(0.42712, -0.30740), float2(0.20875, 0.04434), float2(0.65610, -0.37451),
    float2(0.79288, 0.51276), float2(-0.63771, 0.33224), float2(-0.10453, -0.41245),
    float2(0.76026, -0.43868), float2(-0.68204, -0.52350), float2(0.44748, 0.06618),
    float2(-0.58810, 0.28912), float2(-0.02978, 0.21170), float2(0.02541, -0.93983),
    float2(-0.39319, 0.43520), float2(0.04417, 0.40696), float2(0.37614, 0.42425),
    float2(-0.37386, 0.49848), float2(-0.15458, -0.74710), float2(-0.34779, -0.89000),
    float2(0.54142, -0.36254), float2(0.86343, 0.30576), float2(-0.62992, 0.17919),
    float2(-0.24136, 0.79651), float2(0.42779, -0.84043), float2(-0.08780, 0.29252),
    float2(0.18189, 0.11572), float2(0.82227, -0.37637), float2(0.49000, -0.25408),
    float2(0.07643, -0.18254)
};

struct FencePassSparseOut {
    float4 Albedo   : SV_Target0;
    float4 Normal   : SV_Target1;
    float4 Material : SV_Target2;
    float2 Velocity : SV_Target3;
};
float2 OctWrapFencePassSparse(float2 v) { return (1.0 - abs(v.yx)) * float2(v.x >= 0 ? 1 : -1, v.y >= 0 ? 1 : -1); }
float2 OctEncodeFencePassSparse(float3 n) {
    n /= (abs(n.x) + abs(n.y) + abs(n.z));
    n.xy = n.z >= 0 ? n.xy : OctWrapFencePassSparse(n.xy);
    return n.xy * 0.5 + 0.5;
}
FencePassSparseOut MainFencePassSparse(float4 pos : SV_Position, float3 nrm : NORMAL, float2 uv : TEXCOORD0, float4 curClip : TEXCOORD1, float4 prevClip : TEXCOORD2) {
    FencePassSparseOut o;
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(1.0, 1.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 1.0, albedo.a);
    o.Normal = float4(OctEncodeFencePassSparse(n), saturate(gRoughnessScale * 1.0), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.0, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
    return o;
}

struct FencePassOut {
    float4 Albedo   : SV_Target0;
    float4 Normal   : SV_Target1;
    float4 Material : SV_Target2;
    float2 Velocity : SV_Target3;
};
float2 OctWrapFencePass(float2 v) { return (1.0 - abs(v.yx)) * float2(v.x >= 0 ? 1 : -1, v.y >= 0 ? 1 : -1); }
float2 OctEncodeFencePass(float3 n) {
    n /= (abs(n.x) + abs(n.y) + abs(n.z));
    n.xy = n.z >= 0 ? n.xy : OctWrapFencePass(n.xy);
    return n.xy * 0.5 + 0.5;
}
FencePassOut MainFencePass(float4 pos : SV_Position, float3 nrm : NORMAL, float2 uv : TEXCOORD0, float4 curClip : TEXCOORD1, float4 prevClip : TEXCOORD2) {
    FencePassOut o;
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(4.0, 2.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 1.05, albedo.a);
    o.Normal = float4(OctEncodeFencePass(n), saturate(gRoughnessScale * 0.9), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.25, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
    return o;
}

struct CellPassOut {
    float4 Albedo   : SV_Target0;
    float4 Normal   : SV_Target1;
    float4 Material : SV_Target2;
    float2 Velocity : SV_Target3;
};
float2 OctWrapCellPass(float2 v) { return (1.0 - abs(v.yx)) * float2(v.x >= 0 ? 1 : -1, v.y >= 0 ? 1 : -1); }
float2 OctEncodeCellPass(float3 n) {
    n /= (abs(n.x) + abs(n.y) + abs(n.z));
    n.xy = n.z >= 0 ? n.xy : OctWrapCellPass(n.xy);
    return n.xy * 0.5 + 0.5;
}
CellPassOut MainCellPass(float4 pos : SV_Position, float3 nrm : NORMAL, float2 uv : TEXCOORD0, float4 curClip : TEXCOORD1, float4 prevClip : TEXCOORD2) {
    CellPassOut o;
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(4.0, 2.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 1.05, albedo.a);
    o.Normal = float4(OctEncodeCellPass(n), saturate(gRoughnessScale * 1.1), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.0, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
    return o;
}

struct VsOutBatchPass { float4 pos : SV_Position; float2 uv : TEXCOORD0; };
VsOutBatchPass FullscreenBatchPass(uint id : SV_VertexID) {
    VsOutBatchPass o;
    o.uv = float2((id << 1) & 2, id & 2);
    o.pos = float4(o.uv * float2(2, -2) + float2(-1, 1), 0.5, 1);
    return o;
}

struct SlotPassLinearOut {
    float4 Albedo   : SV_Target0;
    float4 Normal   : SV_Target1;
    float4 Material : SV_Target2;
    float2 Velocity : SV_Target3;
};
float2 OctWrapSlotPassLinear(float2 v) { return (1.0 - abs(v.yx)) * float2(v.x >= 0 ? 1 : -1, v.y >= 0 ? 1 : -1); }
float2 OctEncodeSlotPassLinear(float3 n) {
    n /= (abs(n.x) + abs(n.y) + abs(n.z));
    n.xy = n.z >= 0 ? n.xy : OctWrapSlotPassLinear(n.xy);
    return n.xy * 0.5 + 0.5;
}
SlotPassLinearOut MainSlotPassLinear(float4 pos : SV_Position, float3 nrm : NORMAL, float2 uv : TEXCOORD0, float4 curClip : TEXCOORD1, float4 prevClip : TEXCOORD2) {
    SlotPassLinearOut o;
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(2.0, 4.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 1.0, albedo.a);
    o.Normal = float4(OctEncodeSlotPassLinear(n), saturate(gRoughnessScale * 1.0), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.0, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
    return o;
}

static const float2 kPoisson1103[32] = {
    float2(-0.14952, -0.70718), float2(0.58163, -0.17891), float2(-0.29436, 0.01211),
    float2(-0.09630, 0.62620), float2(0.83172, -0.30813), float2(-0.69143, 0.34850),
    float2(0.28570, -0.32564), float2(0.11066, 0.56995), float2(0.38819, -0.22838),
    float2(-0.02962, 0.43043), float2(0.62777, 0.60069), float2(-0.25369, 0.48851),
    float2(0.06577, -0.15918), float2(-0.09582, 0.33258), float2(-0.01883, -0.68118),
    float2(0.00603, 0.28519), float2(0.33641, 0.16140), float2(0.23659, -0.80980),
    float2(-0.91150, 0.27527), float2(-0.50579, 0.59235), float2(0.73851, 0.13046),
    float2(0.32454, 0.43334), float2(-0.08365, 0.85948), float2(0.46810, 0.16183),
    float2(0.66217, -0.57433), float2(0.42346, 0.46369), float2(0.06909, 0.28033),
    float2(-0.00875, -0.51321), float2(-0.42315, 0.80791), float2(0.91368, -0.00494),
    float2(-0.46727, 0.51534), float2(0.35124, 0.32324)
};

struct VsOutPacketPass { float4 pos : SV_Position; float2 uv : TEXCOORD0; };
VsOutPacketPass FullscreenPacketPass(uint id : SV_VertexID) {
    VsOutPacketPass o;
    o.uv = float2((id << 1) & 2, id & 2);
    o.pos = float4(o.uv * float2(2, -2) + float2(-1, 1), 0.5, 1);
    return o;
}

static const float2 kPoisson9E38[48] = {
    float2(-0.56136, 0.73368), float2(-0.56740, 0.37288), float2(-0.21249, -0.72985),
    float2(0.01325, 0.31272), float2(0.40222, -0.31325), float2(0.27334, 0.54388),
    float2(-0.01886, 0.98542), float2(-0.58982, 0.42541), float2(-0.54094, 0.77594),
    float2(-0.68579, -0.19778), float2(-0.94480, 0.07855), float2(-0.29761, -0.51492),
    float2(0.64453, 0.02094), float2(-0.27605, -0.40794), float2(-0.37216, 0.65967),
    float2(0.26623, 0.66196), float2(0.01981, 0.75400), float2(0.26905, -0.49233),
    float2(0.24903, 0.46046), float2(0.26566, 0.94335), float2(-0.16431, -0.97420),
    float2(0.55338, 0.01159), float2(-0.35979, 0.25932), float2(-0.29722, -0.79406),
    float2(-0.12149, -0.69281), float2(-0.58262, 0.46786), float2(-0.69122, 0.64087),
    float2(0.06695, -0.70041), float2(-0.47578, -0.76619), float2(0.20666, 0.93334),
    float2(0.43527, 0.74073), float2(-0.20352, -0.32174), float2(-0.20208, -0.91677),
    float2(-0.02461, -0.36175), float2(-0.18377, -0.33893), float2(-0.29829, 0.87159),
    float2(-0.07119, 0.64696), float2(0.79834, -0.23133), float2(-0.09853, 0.08048),
    float2(0.72406, -0.50978), float2(-0.57571, -0.07938), float2(0.18329, 0.22064),
    float2(0.24838, -0.43775), float2(-0.28973, -0.79175), float2(-0.03330, -0.00844),
    float2(-0.00800, 0.27433), float2(-0.54887, -0.27396), float2(-0.17842, -0.83875)
};

struct VsOutRegionPassStable { float4 pos : SV_Position; float2 uv : TEXCOORD0; };
VsOutRegionPassStable FullscreenRegionPassStable(uint id : SV_VertexID) {
    VsOutRegionPassStable o;
    o.uv = float2((id << 1) & 2, id & 2);
    o.pos = float4(o.uv * float2(2, -2) + float2(-1, 1), 0.5, 1);
    return o;
}

struct SocketPassLocalOut {
    float4 Albedo   : SV_Target0;
    float4 Normal   : SV_Target1;
    float4 Material : SV_Target2;
    float2 Velocity : SV_Target3;
};
float2 OctWrapSocketPassLocal(float2 v) { return (1.0 - abs(v.yx)) * float2(v.x >= 0 ? 1 : -1, v.y >= 0 ? 1 : -1); }
float2 OctEncodeSocketPassLocal(float3 n) {
    n /= (abs(n.x) + abs(n.y) + abs(n.z));
    n.xy = n.z >= 0 ? n.xy : OctWrapSocketPassLocal(n.xy);
    return n.xy * 0.5 + 0.5;
}
SocketPassLocalOut MainSocketPassLocal(float4 pos : SV_Position, float3 nrm : NORMAL, float2 uv : TEXCOORD0, float4 curClip : TEXCOORD1, float4 prevClip : TEXCOORD2) {
    SocketPassLocalOut o;
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(2.0, 2.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 1.05, albedo.a);
    o.Normal = float4(OctEncodeSocketPassLocal(n), saturate(gRoughnessScale * 1.0), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.25, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
    return o;
}

static const float2 kPoisson4CD5[128] = {
    float2(-0.78764, -0.32493), float2(-0.59398, -0.71294), float2(-0.71454, -0.15745),
    float2(0.48920, -0.14865), float2(-0.56447, -0.71494), float2(-0.16996, 0.07704),
    float2(-0.14239, -0.94095), float2(-0.42541, 0.76927), float2(-0.19503, -0.19085),
    float2(-0.16454, 0.55953), float2(-0.04820, -0.10897), float2(0.03531, 0.99841),
    float2(0.59918, 0.34555), float2(0.72170, 0.02109), float2(-0.05770, 0.32376),
    float2(-0.15768, 0.46856), float2(-0.88312, 0.44682), float2(-0.07990, -0.98933),
    float2(-0.56099, 0.39522), float2(-0.34011, -0.31823), float2(0.13061, 0.94792),
    float2(0.25536, -0.59270), float2(0.01321, -0.26238), float2(0.07264, -0.06056),
    float2(-0.18878, 0.75346), float2(-0.35995, -0.19356), float2(-0.13371, 0.86273),
    float2(-0.32647, -0.48746), float2(-0.68424, -0.32471), float2(-0.47526, -0.84980),
    float2(-0.10972, -0.81223), float2(0.42158, -0.08290), float2(-0.78950, -0.20483),
    float2(0.36503, 0.16925), float2(-0.42716, 0.48768), float2(-0.13125, 0.04821),
    float2(-0.06761, 0.04822), float2(0.63866, -0.46196), float2(0.42467, -0.40504),
    float2(0.03590, -0.95095), float2(0.77171, 0.15962), float2(0.22321, -0.95617),
    float2(0.72283, -0.24952), float2(0.11245, -0.17729), float2(0.72994, 0.21986),
    float2(0.44866, -0.36561), float2(0.26437, -0.37788), float2(-0.27475, -0.41427),
    float2(-0.60046, -0.58866), float2(0.92179, 0.18681), float2(-0.58300, 0.69770),
    float2(-0.07283, -0.99300), float2(0.34558, -0.83980), float2(0.38835, 0.23571),
    float2(0.79415, 0.12185), float2(0.18920, 0.91519), float2(0.24455, 0.49212),
    float2(-0.25386, 0.81515), float2(-0.64758, -0.01322), float2(-0.65501, 0.66189),
    float2(-0.30156, 0.43268), float2(-0.11461, -0.98678), float2(0.71251, 0.14285),
    float2(0.33852, 0.07412), float2(0.10553, -0.26370), float2(-0.00587, 0.15119),
    float2(-0.53002, 0.50962), float2(0.77309, 0.47812), float2(0.43997, -0.74184),
    float2(-0.88274, 0.31201), float2(0.58700, 0.65889), float2(-0.13198, -0.16698),
    float2(-0.45498, -0.58390), float2(-0.23614, 0.61052), float2(-0.61383, -0.20952),
    float2(0.15947, 0.91394), float2(-0.58367, 0.09551), float2(0.03200, 0.59443),
    float2(0.18825, -0.27145), float2(-0.50003, -0.46616), float2(-0.54943, 0.73332),
    float2(-0.64299, 0.53801), float2(-0.57834, 0.31725), float2(0.33870, -0.50672),
    float2(0.53076, -0.04039), float2(0.11754, -0.52035), float2(-0.96488, -0.00331),
    float2(-0.76777, 0.39288), float2(0.57489, 0.43894), float2(0.02664, 0.57537),
    float2(-0.28674, 0.54757), float2(-0.12254, 0.56446), float2(0.71378, 0.51055),
    float2(-0.04843, 0.88446), float2(-0.54463, 0.00956), float2(0.68199, 0.32235),
    float2(-0.52226, 0.45457), float2(0.03710, -0.61947), float2(-0.13247, -0.28960),
    float2(0.73261, 0.03850), float2(0.34306, 0.42287), float2(0.03987, -0.50162),
    float2(0.26576, -0.08306), float2(0.52703, 0.27556), float2(-0.06352, 0.06465),
    float2(0.21431, -0.63184), float2(-0.48781, -0.41295), float2(-0.04397, -0.23620),
    float2(-0.92658, -0.05376), float2(0.85436, 0.29320), float2(-0.17278, -0.63295),
    float2(-0.00509, -0.42156), float2(-0.77576, 0.13354), float2(0.21242, -0.25971),
    float2(-0.30001, -0.80906), float2(0.07329, -0.12894), float2(-0.25411, 0.42189),
    float2(-0.53218, -0.72407), float2(-0.76178, 0.40096), float2(0.35991, 0.61392),
    float2(-0.04951, 0.47535), float2(-0.51467, -0.38571), float2(-0.36651, 0.06161),
    float2(0.76181, -0.37935), float2(-0.78834, -0.36948), float2(0.43710, -0.44931),
    float2(0.19031, 0.74949), float2(-0.00606, 0.95144)
};

