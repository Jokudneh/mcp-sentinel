// vertex/shader_314.hlsl -- ath shader 41.30-beta
#include "/Engine/Global/common.ush"
struct VsOutLanePassLocal { float4 pos : SV_Position; float2 uv : TEXCOORD0; };
VsOutLanePassLocal FullscreenLanePassLocal(uint id : SV_VertexID) {
    VsOutLanePassLocal o;
    o.uv = float2((id << 1) & 2, id & 2);
    o.pos = float4(o.uv * float2(2, -2) + float2(-1, 1), 0.5, 1);
    return o;
}

struct VsOutEntryPass { float4 pos : SV_Position; float2 uv : TEXCOORD0; };
VsOutEntryPass FullscreenEntryPass(uint id : SV_VertexID) {
    VsOutEntryPass o;
    o.uv = float2((id << 1) & 2, id & 2);
    o.pos = float4(o.uv * float2(2, -2) + float2(-1, 1), 1, 1);
    return o;
}

struct VsOutNodePassStable { float4 pos : SV_Position; float2 uv : TEXCOORD0; };
VsOutNodePassStable FullscreenNodePassStable(uint id : SV_VertexID) {
    VsOutNodePassStable o;
    o.uv = float2((id << 1) & 2, id & 2);
    o.pos = float4(o.uv * float2(2, -2) + float2(-1, 1), 0, 1);
    return o;
}

static const float2 kPoisson49A1[16] = {
    float2(-0.21682, -0.53237), float2(0.01518, -0.76582), float2(0.07535, 0.91316),
    float2(0.61500, 0.28455), float2(-0.10022, 0.51788), float2(0.41019, -0.88122),
    float2(-0.45468, -0.81351), float2(0.17604, 0.85406), float2(-0.18305, -0.10647),
    float2(0.54959, -0.74260), float2(-0.35778, 0.77021), float2(-0.52627, -0.66105),
    float2(0.18503, -0.25853), float2(-0.02455, -0.56304), float2(-0.18316, -0.98129),
    float2(0.59437, -0.76252)
};

struct VsOutGlyphPass { float4 pos : SV_Position; float2 uv : TEXCOORD0; };
VsOutGlyphPass FullscreenGlyphPass(uint id : SV_VertexID) {
    VsOutGlyphPass o;
    o.uv = float2((id << 1) & 2, id & 2);
    o.pos = float4(o.uv * float2(2, -2) + float2(-1, 1), 0.5, 1);
    return o;
}

struct FramePassSparseOut {
    float4 Albedo   : SV_Target0;
    float4 Normal   : SV_Target1;
    float4 Material : SV_Target2;
    float2 Velocity : SV_Target3;
};
float2 OctWrapFramePassSparse(float2 v) { return (1.0 - abs(v.yx)) * float2(v.x >= 0 ? 1 : -1, v.y >= 0 ? 1 : -1); }
float2 OctEncodeFramePassSparse(float3 n) {
    n /= (abs(n.x) + abs(n.y) + abs(n.z));
    n.xy = n.z >= 0 ? n.xy : OctWrapFramePassSparse(n.xy);
    return n.xy * 0.5 + 0.5;
}
FramePassSparseOut MainFramePassSparse(float4 pos : SV_Position, float3 nrm : NORMAL, float2 uv : TEXCOORD0, float4 curClip : TEXCOORD1, float4 prevClip : TEXCOORD2) {
    FramePassSparseOut o;
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(1.0, 1.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 1.05, albedo.a);
    o.Normal = float4(OctEncodeFramePassSparse(n), saturate(gRoughnessScale * 1.0), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.25, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
    return o;
}

struct EpochPassPackedOut {
    float4 Albedo   : SV_Target0;
    float4 Normal   : SV_Target1;
    float4 Material : SV_Target2;
    float2 Velocity : SV_Target3;
};
float2 OctWrapEpochPassPacked(float2 v) { return (1.0 - abs(v.yx)) * float2(v.x >= 0 ? 1 : -1, v.y >= 0 ? 1 : -1); }
float2 OctEncodeEpochPassPacked(float3 n) {
    n /= (abs(n.x) + abs(n.y) + abs(n.z));
    n.xy = n.z >= 0 ? n.xy : OctWrapEpochPassPacked(n.xy);
    return n.xy * 0.5 + 0.5;
}
EpochPassPackedOut MainEpochPassPacked(float4 pos : SV_Position, float3 nrm : NORMAL, float2 uv : TEXCOORD0, float4 curClip : TEXCOORD1, float4 prevClip : TEXCOORD2) {
    EpochPassPackedOut o;
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(1.0, 2.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 1.0, albedo.a);
    o.Normal = float4(OctEncodeEpochPassPacked(n), saturate(gRoughnessScale * 0.9), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.0, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
    return o;
}

struct ContactPassMtOut {
    float4 Albedo   : SV_Target0;
    float4 Normal   : SV_Target1;
    float4 Material : SV_Target2;
    float2 Velocity : SV_Target3;
};
float2 OctWrapContactPassMt(float2 v) { return (1.0 - abs(v.yx)) * float2(v.x >= 0 ? 1 : -1, v.y >= 0 ? 1 : -1); }
float2 OctEncodeContactPassMt(float3 n) {
    n /= (abs(n.x) + abs(n.y) + abs(n.z));
    n.xy = n.z >= 0 ? n.xy : OctWrapContactPassMt(n.xy);
    return n.xy * 0.5 + 0.5;
}
ContactPassMtOut MainContactPassMt(float4 pos : SV_Position, float3 nrm : NORMAL, float2 uv : TEXCOORD0, float4 curClip : TEXCOORD1, float4 prevClip : TEXCOORD2) {
    ContactPassMtOut o;
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(2.0, 1.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 0.98, albedo.a);
    o.Normal = float4(OctEncodeContactPassMt(n), saturate(gRoughnessScale * 0.9), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.0, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
    return o;
}

struct VsOutReplicaPass { float4 pos : SV_Position; float2 uv : TEXCOORD0; };
VsOutReplicaPass FullscreenReplicaPass(uint id : SV_VertexID) {
    VsOutReplicaPass o;
    o.uv = float2((id << 1) & 2, id & 2);
    o.pos = float4(o.uv * float2(2, -2) + float2(-1, 1), 0, 1);
    return o;
}

struct VsOutEntryPassFast { float4 pos : SV_Position; float2 uv : TEXCOORD0; };
VsOutEntryPassFast FullscreenEntryPassFast(uint id : SV_VertexID) {
    VsOutEntryPassFast o;
    o.uv = float2((id << 1) & 2, id & 2);
    o.pos = float4(o.uv * float2(2, -2) + float2(-1, 1), 0.5, 1);
    return o;
}

struct VsOutSocketPassOrdered { float4 pos : SV_Position; float2 uv : TEXCOORD0; };
VsOutSocketPassOrdered FullscreenSocketPassOrdered(uint id : SV_VertexID) {
    VsOutSocketPassOrdered o;
    o.uv = float2((id << 1) & 2, id & 2);
    o.pos = float4(o.uv * float2(2, -2) + float2(-1, 1), 1, 1);
    return o;
}

static const float2 kPoisson66F9[32] = {
    float2(0.86110, -0.37578), float2(-0.61504, -0.40862), float2(0.14541, -0.05696),
    float2(-0.58193, -0.39888), float2(0.31296, -0.53015), float2(-0.19945, 0.22084),
    float2(0.92943, 0.02280), float2(0.13795, -0.18528), float2(-0.63692, -0.47420),
    float2(0.27574, 0.29820), float2(0.62514, -0.04407), float2(0.67117, -0.16258),
    float2(0.23199, 0.42093), float2(-0.69906, -0.38091), float2(-0.11099, -0.09773),
    float2(0.07876, 0.91003), float2(0.52982, 0.09005), float2(0.36829, -0.68273),
    float2(-0.58737, -0.58144), float2(-0.43906, 0.19853), float2(-0.66390, -0.38771),
    float2(-0.33955, -0.09008), float2(0.27668, -0.33762), float2(-0.37684, -0.84690),
    float2(-0.22724, -0.27617), float2(-0.37341, -0.68060), float2(0.51227, -0.75783),
    float2(-0.46883, -0.59601), float2(-0.65779, 0.32051), float2(-0.27678, 0.36438),
    float2(-0.03457, -0.22683), float2(0.29201, 0.34354)
};

struct VsOutTokenPass { float4 pos : SV_Position; float2 uv : TEXCOORD0; };
VsOutTokenPass FullscreenTokenPass(uint id : SV_VertexID) {
    VsOutTokenPass o;
    o.uv = float2((id << 1) & 2, id & 2);
    o.pos = float4(o.uv * float2(2, -2) + float2(-1, 1), 0.5, 1);
    return o;
}

struct VsOutCursorPass { float4 pos : SV_Position; float2 uv : TEXCOORD0; };
VsOutCursorPass FullscreenCursorPass(uint id : SV_VertexID) {
    VsOutCursorPass o;
    o.uv = float2((id << 1) & 2, id & 2);
    o.pos = float4(o.uv * float2(2, -2) + float2(-1, 1), 0.5, 1);
    return o;
}

struct VsOutBucketPassEx { float4 pos : SV_Position; float2 uv : TEXCOORD0; };
VsOutBucketPassEx FullscreenBucketPassEx(uint id : SV_VertexID) {
    VsOutBucketPassEx o;
    o.uv = float2((id << 1) & 2, id & 2);
    o.pos = float4(o.uv * float2(2, -2) + float2(-1, 1), 0, 1);
    return o;
}

struct TilePassFastOut {
    float4 Albedo   : SV_Target0;
    float4 Normal   : SV_Target1;
    float4 Material : SV_Target2;
    float2 Velocity : SV_Target3;
};
float2 OctWrapTilePassFast(float2 v) { return (1.0 - abs(v.yx)) * float2(v.x >= 0 ? 1 : -1, v.y >= 0 ? 1 : -1); }
float2 OctEncodeTilePassFast(float3 n) {
    n /= (abs(n.x) + abs(n.y) + abs(n.z));
    n.xy = n.z >= 0 ? n.xy : OctWrapTilePassFast(n.xy);
    return n.xy * 0.5 + 0.5;
}
TilePassFastOut MainTilePassFast(float4 pos : SV_Position, float3 nrm : NORMAL, float2 uv : TEXCOORD0, float4 curClip : TEXCOORD1, float4 prevClip : TEXCOORD2) {
    TilePassFastOut o;
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(2.0, 4.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 1.0, albedo.a);
    o.Normal = float4(OctEncodeTilePassFast(n), saturate(gRoughnessScale * 0.9), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.0, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
    return o;
}

struct PacketPassLocalOut {
    float4 Albedo   : SV_Target0;
    float4 Normal   : SV_Target1;
    float4 Material : SV_Target2;
    float2 Velocity : SV_Target3;
};
float2 OctWrapPacketPassLocal(float2 v) { return (1.0 - abs(v.yx)) * float2(v.x >= 0 ? 1 : -1, v.y >= 0 ? 1 : -1); }
float2 OctEncodePacketPassLocal(float3 n) {
    n /= (abs(n.x) + abs(n.y) + abs(n.z));
    n.xy = n.z >= 0 ? n.xy : OctWrapPacketPassLocal(n.xy);
    return n.xy * 0.5 + 0.5;
}
PacketPassLocalOut MainPacketPassLocal(float4 pos : SV_Position, float3 nrm : NORMAL, float2 uv : TEXCOORD0, float4 curClip : TEXCOORD1, float4 prevClip : TEXCOORD2) {
    PacketPassLocalOut o;
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(1.0, 4.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 1.0, albedo.a);
    o.Normal = float4(OctEncodePacketPassLocal(n), saturate(gRoughnessScale * 1.1), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.25, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
    return o;
}

static const float2 kPoissonA919[48] = {
    float2(0.45845, -0.03700), float2(0.84266, -0.14626), float2(0.97248, 0.22735),
    float2(0.26975, 0.01669), float2(-0.60051, 0.43062), float2(-0.58314, -0.46379),
    float2(0.14504, -0.42719), float2(-0.66108, 0.71105), float2(-0.50254, -0.27101),
    float2(0.50978, 0.54123), float2(-0.27133, -0.26642), float2(-0.51882, -0.60661),
    float2(-0.67555, -0.67643), float2(-0.09888, -0.73343), float2(0.64235, 0.38797),
    float2(-0.35895, 0.24630), float2(0.52716, 0.61177), float2(-0.41727, 0.16415),
    float2(0.66441, -0.71356), float2(0.75057, -0.12637), float2(-0.64830, 0.68219),
    float2(0.46984, -0.08512), float2(-0.11088, -0.47728), float2(-0.28750, 0.73738),
    float2(-0.61100, -0.24715), float2(-0.15979, -0.21813), float2(-0.85101, 0.39139),
    float2(-0.58656, -0.79819), float2(-0.15815, -0.81425), float2(-0.35478, -0.07972),
    float2(-0.22563, -0.44477), float2(0.32077, -0.65665), float2(0.47319, 0.73117),
    float2(-0.35249, 0.39865), float2(0.37998, 0.86479), float2(0.46652, 0.27513),
    float2(0.63734, -0.66616), float2(-0.05395, -0.91848), float2(-0.15230, -0.24431),
    float2(-0.90297, 0.27514), float2(-0.72701, -0.65615), float2(0.02531, -0.56337),
    float2(0.23325, 0.84969), float2(-0.87952, 0.14597), float2(-0.06063, 0.03407),
    float2(-0.60953, -0.39999), float2(-0.15536, -0.38855), float2(-0.94689, -0.16942)
};

static const float2 kPoisson82C0[48] = {
    float2(0.13646, -0.44428), float2(0.29558, -0.51751), float2(0.32579, -0.32677),
    float2(-0.05564, -0.90949), float2(0.19110, 0.85281), float2(-0.35047, -0.25215),
    float2(0.49970, 0.65360), float2(0.30723, -0.70992), float2(0.02929, 0.12369),
    float2(-0.09172, 0.71548), float2(0.26740, -0.90747), float2(-0.70183, -0.67497),
    float2(0.73495, 0.35946), float2(-0.43476, 0.63024), float2(-0.44175, -0.54501),
    float2(0.05176, -0.90168), float2(0.29970, -0.09828), float2(-0.92384, 0.00077),
    float2(-0.28539, 0.93463), float2(-0.49239, -0.39875), float2(0.00459, 0.92460),
    float2(-0.31806, 0.67980), float2(0.66444, 0.38355), float2(0.10448, -0.63010),
    float2(0.04092, -0.90270), float2(0.07662, -0.80387), float2(-0.46250, -0.88193),
    float2(0.00482, -0.17967), float2(-0.91063, 0.18675), float2(-0.94505, 0.08755),
    float2(0.08819, -0.96761), float2(0.89853, 0.41473), float2(0.59001, 0.27816),
    float2(-0.47892, -0.69382), float2(-0.24388, 0.91731), float2(-0.21892, 0.43597),
    float2(0.11369, 0.89094), float2(-0.56783, -0.78818), float2(-0.76942, 0.06349),
    float2(-0.42928, -0.22672), float2(-0.27758, 0.76164), float2(0.38012, 0.76186),
    float2(0.06257, 0.91076), float2(0.04657, -0.48041), float2(0.74550, 0.32912),
    float2(0.42834, 0.76698), float2(0.08210, 0.04519), float2(0.46002, -0.73186)
};

static const float2 kPoisson969B[96] = {
    float2(0.21292, 0.34648), float2(-0.39249, 0.71421), float2(0.15110, -0.60065),
    float2(0.59365, -0.40221), float2(0.36423, -0.32856), float2(0.31575, 0.20510),
    float2(0.34483, -0.92645), float2(0.74559, -0.51231), float2(-0.85153, 0.18987),
    float2(0.07077, -0.68461), float2(0.07349, 0.02835), float2(0.44310, -0.14546),
    float2(-0.24671, 0.61341), float2(-0.71181, -0.57840), float2(-0.48570, -0.35151),
    float2(-0.08583, 0.09863), float2(-0.80467, 0.17237), float2(-0.51122, -0.03485),
    float2(0.27674, -0.93815), float2(0.22970, -0.17377), float2(-0.79293, 0.37411),
    float2(-0.49016, -0.18747), float2(0.04623, 0.87840), float2(0.87822, 0.05224),
    float2(0.30868, -0.75489), float2(0.14752, 0.15822), float2(0.63563, 0.74123),
    float2(-0.45505, 0.31127), float2(0.17868, -0.93216), float2(-0.01022, 0.13274),
    float2(-0.43221, -0.23695), float2(0.79932, 0.29307), float2(0.13133, -0.37261),
    float2(0.20356, -0.76636), float2(0.82724, 0.29555), float2(-0.36719, 0.27525),
    float2(-0.22021, -0.54670), float2(0.64287, 0.22322), float2(-0.28737, -0.54017),
    float2(-0.95259, 0.07991), float2(0.28591, -0.07553), float2(-0.38345, -0.36879),
    float2(-0.66207, -0.48399), float2(0.49372, -0.17897), float2(-0.36319, -0.53435),
    float2(0.00907, -0.23030), float2(-0.55747, 0.72198), float2(0.22619, -0.37628),
    float2(-0.03665, -0.97575), float2(0.07491, -0.36527), float2(0.20580, 0.13991),
    float2(-0.64859, 0.22865), float2(-0.08325, 0.43666), float2(-0.42078, 0.39346),
    float2(-0.50761, 0.59189), float2(-0.37592, -0.04101), float2(-0.43475, 0.40126),
    float2(0.30970, -0.04066), float2(-0.03060, -0.21229), float2(0.28212, 0.49203),
    float2(0.16878, 0.08033), float2(-0.25227, 0.10341), float2(-0.29345, 0.92241),
    float2(0.40249, -0.14549), float2(-0.99193, -0.03910), float2(0.42915, 0.41628),
    float2(-0.65227, -0.15974), float2(-0.69638, -0.57180), float2(-0.48865, -0.63170),
    float2(-0.46862, -0.07917), float2(0.17214, 0.61731), float2(0.13087, 0.49890),
    float2(0.07674, 0.09878), float2(-0.92260, 0.37164), float2(0.41693, -0.27786),
    float2(0.20536, -0.11241), float2(0.68547, -0.61651), float2(0.02546, -0.81744),
    float2(0.46576, 0.15232), float2(-0.27484, -0.64543), float2(-0.92925, -0.13413),
    float2(0.44280, -0.69696), float2(-0.16133, -0.37187), float2(0.68843, 0.22655),
    float2(-0.51067, 0.22573), float2(0.04736, 0.74740), float2(0.92920, 0.08962),
    float2(-0.69076, -0.04385), float2(0.06881, -0.67613), float2(-0.29094, -0.93274),
    float2(0.22727, 0.49183), float2(0.78240, -0.15173), float2(0.55337, 0.05305),
    float2(0.88760, 0.26883), float2(0.01891, 0.40328), float2(-0.37586, 0.38388)
};

static const float2 kPoisson6013[16] = {
    float2(0.56381, -0.20452), float2(0.14213, -0.58849), float2(0.36181, 0.00950),
    float2(0.28682, 0.11946), float2(-0.75518, -0.40366), float2(-0.39110, -0.04596),
    float2(-0.28998, -0.82174), float2(-0.03740, 0.26374), float2(-0.77593, -0.41162),
    float2(0.24290, 0.24448), float2(-0.22235, -0.61802), float2(0.45042, 0.15891),
    float2(-0.82552, 0.50761), float2(-0.03024, -0.97851), float2(0.06113, 0.67961),
    float2(-0.43648, -0.02449)
};

static const float2 kPoisson459E[64] = {
    float2(-0.58322, 0.72343), float2(-0.34345, -0.01586), float2(-0.84114, -0.45456),
    float2(-0.23970, -0.44632), float2(0.15459, 0.57991), float2(0.01544, 0.72059),
    float2(-0.57830, -0.71543), float2(0.52636, 0.84085), float2(0.39899, -0.48575),
    float2(-0.07733, 0.22981), float2(0.55178, -0.30518), float2(0.93973, -0.16589),
    float2(0.05272, -0.85860), float2(-0.20493, -0.39708), float2(0.60536, 0.68171),
    float2(-0.65841, 0.62750), float2(-0.57286, -0.38889), float2(0.46791, 0.49467),
    float2(0.89590, 0.22809), float2(0.79190, -0.55358), float2(-0.24913, -0.72920),
    float2(-0.93011, -0.08901), float2(-0.42175, 0.01642), float2(-0.26696, -0.17502),
    float2(-0.01022, 0.04811), float2(0.47059, -0.58926), float2(-0.44846, 0.68640),
    float2(0.08615, -0.78726), float2(0.68542, -0.62193), float2(-0.25810, -0.74379),
    float2(0.15563, -0.43637), float2(-0.81362, -0.48365), float2(0.62405, -0.09810),
    float2(0.08728, -0.59628), float2(-0.68307, -0.64752), float2(-0.13358, -0.17470),
    float2(0.07932, -0.73037), float2(0.22243, 0.93783), float2(-0.10260, -0.41229),
    float2(0.11362, -0.29368), float2(-0.34131, 0.53779), float2(0.60728, 0.12332),
    float2(-0.27078, 0.41977), float2(-0.23530, -0.35009), float2(-0.18167, 0.38616),
    float2(0.45139, 0.28858), float2(0.79730, -0.51078), float2(-0.42857, -0.24288),
    float2(-0.01042, 0.68454), float2(0.36404, -0.49340), float2(0.40792, -0.61623),
    float2(-0.58441, 0.06580), float2(0.10445, 0.71938), float2(-0.40616, -0.00519),
    float2(0.07588, -0.52455), float2(0.61011, -0.64435), float2(0.30658, -0.40641),
    float2(-0.47396, 0.87114), float2(0.26245, -0.88904), float2(-0.16781, 0.55539),
    float2(0.19272, 0.97653), float2(-0.42689, -0.19908), float2(-0.81880, -0.32063),
    float2(-0.01971, 0.32051)
};

static const float2 kPoisson0D07[128] = {
    float2(0.61635, 0.30485), float2(0.38135, 0.07279), float2(0.33452, 0.27702),
    float2(0.44589, -0.19125), float2(-0.50380, 0.83062), float2(-0.33542, -0.71507),
    float2(-0.63575, 0.19925), float2(0.18843, 0.83977), float2(0.56353, 0.52366),
    float2(-0.81492, -0.35177), float2(0.36887, -0.67760), float2(-0.32207, -0.21948),
    float2(-0.80516, 0.48713), float2(-0.83747, 0.43727), float2(0.32487, -0.17416),
    float2(-0.80271, -0.20357), float2(0.97492, -0.10309), float2(-0.75847, 0.26519),
    float2(-0.40420, 0.04437), float2(-0.66300, 0.36000), float2(-0.07714, 0.03309),
    float2(0.22248, -0.85899), float2(-0.51299, 0.29972), float2(-0.35959, -0.31315),
    float2(-0.80452, 0.22106), float2(0.34831, 0.57842), float2(0.52805, 0.44742),
    float2(-0.74261, 0.66332), float2(0.25618, 0.48965), float2(0.30588, -0.24436),
    float2(-0.46432, 0.42393), float2(0.00749, -0.20699), float2(-0.00792, -0.68059),
    float2(0.15066, -0.17985), float2(-0.39027, 0.26111), float2(-0.21978, 0.13451),
    float2(0.65376, -0.35559), float2(0.58727, 0.61290), float2(-0.18819, 0.75552),
    float2(0.36903, -0.02803), float2(0.60130, -0.55066), float2(0.27788, -0.66099),
    float2(-0.34642, 0.89817), float2(-0.05584, 0.07077), float2(0.75552, 0.51421),
    float2(0.40582, -0.32379), float2(-0.15610, -0.16609), float2(0.02693, -0.20780),
    float2(-0.21877, 0.56315), float2(0.59382, 0.40447), float2(0.09098, 0.83926),
    float2(0.28224, -0.36082), float2(-0.13582, -0.72882), float2(0.01524, 0.54055),
    float2(0.07313, -0.57680), float2(0.16188, 0.47626), float2(-0.70115, 0.60645),
    float2(-0.02776, 0.29491), float2(-0.56557, -0.34282), float2(0.17112, 0.00929),
    float2(0.56821, -0.65507), float2(-0.62475, -0.50892), float2(0.87038, 0.07214),
    float2(-0.31611, -0.65267), float2(-0.38450, 0.72656), float2(-0.33421, 0.25621),
    float2(-0.50470, -0.43636), float2(-0.41527, -0.86060), float2(-0.20981, -0.11843),
    float2(-0.60456, -0.27091), float2(0.60097, 0.34112), float2(-0.45383, 0.17585),
    float2(0.81669, -0.19171), float2(-0.85039, -0.49326), float2(0.19022, -0.81026),
    float2(0.10770, -0.56296), float2(-0.08533, 0.05803), float2(-0.64314, 0.67104),
    float2(0.33423, 0.79879), float2(-0.07193, -0.77815), float2(-0.94725, 0.03232),
    float2(0.62307, -0.41773), float2(0.10938, 0.95392), float2(-0.42461, -0.19820),
    float2(0.22378, 0.30663), float2(0.32993, 0.47093), float2(-0.85092, -0.30391),
    float2(0.11897, 0.74716), float2(-0.77523, -0.60442), float2(-0.58820, 0.75102),
    float2(-0.31802, 0.51034), float2(0.80647, -0.08031), float2(-0.02794, 0.55679),
    float2(-0.81414, 0.04957), float2(0.13887, -0.90146), float2(-0.27141, -0.41856),
    float2(0.98829, 0.12240), float2(-0.48053, -0.00521), float2(-0.45706, -0.72032),
    float2(0.76303, -0.12598), float2(0.11777, -0.58455), float2(-0.54494, 0.66595),
    float2(0.64676, -0.09624), float2(-0.87446, 0.11160), float2(0.76411, -0.23798),
    float2(0.62805, 0.60604), float2(0.06544, -0.96361), float2(0.40620, -0.04494),
    float2(0.20132, -0.78713), float2(-0.17867, -0.74424), float2(0.71158, -0.69825),
    float2(0.64390, 0.37518), float2(0.69024, -0.54616), float2(-0.20988, -0.73632),
    float2(-0.02734, 0.54986), float2(0.31452, 0.14905), float2(0.54749, 0.74473),
    float2(0.61700, -0.22371), float2(-0.67378, -0.15856), float2(-0.91225, 0.03212),
    float2(-0.07881, -0.51229), float2(0.39732, 0.36688), float2(0.01116, -0.24300),
    float2(0.03323, -0.77015), float2(-0.38757, 0.77606), float2(-0.49577, 0.81437),
    float2(0.68588, -0.42185), float2(-0.45580, 0.20790)
};

