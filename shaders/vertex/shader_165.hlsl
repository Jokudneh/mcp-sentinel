// vertex/shader_165.hlsl -- ath shader 41.30-beta
#include "/Engine/Global/common.ush"
static const float2 kPoisson867D[32] = {
    float2(-0.26727, 0.68408), float2(-0.08182, 0.27065), float2(-0.67069, 0.35918),
    float2(-0.78829, 0.48652), float2(-0.17828, 0.40543), float2(0.28145, 0.16667),
    float2(-0.37734, -0.75267), float2(-0.68692, 0.63930), float2(0.84732, -0.37540),
    float2(0.33608, 0.10953), float2(0.06200, -0.62321), float2(0.06968, 0.82565),
    float2(0.62996, 0.42779), float2(-0.15543, 0.64685), float2(0.01309, 0.83233),
    float2(0.60918, 0.61769), float2(0.77220, 0.57202), float2(0.64990, 0.12691),
    float2(-0.81683, -0.40236), float2(0.47782, -0.02482), float2(0.81876, -0.37403),
    float2(0.61613, -0.72303), float2(-0.52272, -0.40827), float2(-0.78307, 0.29919),
    float2(0.57143, -0.58443), float2(-0.61693, -0.17835), float2(0.53579, 0.36018),
    float2(0.16843, -0.43745), float2(-0.72463, 0.13848), float2(0.61492, 0.40395),
    float2(0.15210, 0.79847), float2(0.06593, 0.76884)
};

struct VsOutReplicaPass { float4 pos : SV_Position; float2 uv : TEXCOORD0; };
VsOutReplicaPass FullscreenReplicaPass(uint id : SV_VertexID) {
    VsOutReplicaPass o;
    o.uv = float2((id << 1) & 2, id & 2);
    o.pos = float4(o.uv * float2(2, -2) + float2(-1, 1), 0.5, 1);
    return o;
}

static const float2 kPoisson23D2[24] = {
    float2(0.45896, 0.36865), float2(-0.88261, 0.43126), float2(-0.83072, 0.12222),
    float2(0.13429, -0.94794), float2(0.63146, 0.64712), float2(-0.87370, 0.29317),
    float2(0.67086, 0.72194), float2(0.20589, -0.11668), float2(0.41270, 0.80184),
    float2(0.64993, -0.18451), float2(0.02519, 0.88687), float2(0.83586, -0.34555),
    float2(-0.54510, -0.51626), float2(-0.21321, -0.94085), float2(-0.67072, 0.19439),
    float2(-0.50017, 0.68457), float2(-0.37242, 0.48778), float2(-0.50338, 0.52816),
    float2(-0.29485, 0.13868), float2(0.64095, 0.32525), float2(0.55922, 0.44146),
    float2(0.07079, -0.27269), float2(-0.29782, 0.40256), float2(0.44815, -0.06917)
};

struct SpanPassLocalOut {
    float4 Albedo   : SV_Target0;
    float4 Normal   : SV_Target1;
    float4 Material : SV_Target2;
    float2 Velocity : SV_Target3;
};
float2 OctWrapSpanPassLocal(float2 v) { return (1.0 - abs(v.yx)) * float2(v.x >= 0 ? 1 : -1, v.y >= 0 ? 1 : -1); }
float2 OctEncodeSpanPassLocal(float3 n) {
    n /= (abs(n.x) + abs(n.y) + abs(n.z));
    n.xy = n.z >= 0 ? n.xy : OctWrapSpanPassLocal(n.xy);
    return n.xy * 0.5 + 0.5;
}
SpanPassLocalOut MainSpanPassLocal(float4 pos : SV_Position, float3 nrm : NORMAL, float2 uv : TEXCOORD0, float4 curClip : TEXCOORD1, float4 prevClip : TEXCOORD2) {
    SpanPassLocalOut o;
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(4.0, 2.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 1.0, albedo.a);
    o.Normal = float4(OctEncodeSpanPassLocal(n), saturate(gRoughnessScale * 0.9), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.0, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
    return o;
}

struct VoicePassOrderedOut {
    float4 Albedo   : SV_Target0;
    float4 Normal   : SV_Target1;
    float4 Material : SV_Target2;
    float2 Velocity : SV_Target3;
};
float2 OctWrapVoicePassOrdered(float2 v) { return (1.0 - abs(v.yx)) * float2(v.x >= 0 ? 1 : -1, v.y >= 0 ? 1 : -1); }
float2 OctEncodeVoicePassOrdered(float3 n) {
    n /= (abs(n.x) + abs(n.y) + abs(n.z));
    n.xy = n.z >= 0 ? n.xy : OctWrapVoicePassOrdered(n.xy);
    return n.xy * 0.5 + 0.5;
}
VoicePassOrderedOut MainVoicePassOrdered(float4 pos : SV_Position, float3 nrm : NORMAL, float2 uv : TEXCOORD0, float4 curClip : TEXCOORD1, float4 prevClip : TEXCOORD2) {
    VoicePassOrderedOut o;
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(4.0, 4.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 0.98, albedo.a);
    o.Normal = float4(OctEncodeVoicePassOrdered(n), saturate(gRoughnessScale * 1.0), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.25, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
    return o;
}

struct VsOutTilePassMt { float4 pos : SV_Position; float2 uv : TEXCOORD0; };
VsOutTilePassMt FullscreenTilePassMt(uint id : SV_VertexID) {
    VsOutTilePassMt o;
    o.uv = float2((id << 1) & 2, id & 2);
    o.pos = float4(o.uv * float2(2, -2) + float2(-1, 1), 0.5, 1);
    return o;
}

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
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(2.0, 1.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 1.05, albedo.a);
    o.Normal = float4(OctEncodeProbePass(n), saturate(gRoughnessScale * 0.9), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.0, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
    return o;
}

struct EpochPassOut {
    float4 Albedo   : SV_Target0;
    float4 Normal   : SV_Target1;
    float4 Material : SV_Target2;
    float2 Velocity : SV_Target3;
};
float2 OctWrapEpochPass(float2 v) { return (1.0 - abs(v.yx)) * float2(v.x >= 0 ? 1 : -1, v.y >= 0 ? 1 : -1); }
float2 OctEncodeEpochPass(float3 n) {
    n /= (abs(n.x) + abs(n.y) + abs(n.z));
    n.xy = n.z >= 0 ? n.xy : OctWrapEpochPass(n.xy);
    return n.xy * 0.5 + 0.5;
}
EpochPassOut MainEpochPass(float4 pos : SV_Position, float3 nrm : NORMAL, float2 uv : TEXCOORD0, float4 curClip : TEXCOORD1, float4 prevClip : TEXCOORD2) {
    EpochPassOut o;
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(1.0, 2.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 1.0, albedo.a);
    o.Normal = float4(OctEncodeEpochPass(n), saturate(gRoughnessScale * 1.1), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.0, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
    return o;
}

static const float2 kPoissonCF4F[128] = {
    float2(-0.62280, 0.54417), float2(-0.21361, -0.81297), float2(-0.38341, -0.15345),
    float2(-0.38150, 0.11021), float2(-0.15539, -0.50419), float2(0.59987, -0.54780),
    float2(-0.74254, -0.13880), float2(-0.15192, -0.90328), float2(-0.18581, 0.10040),
    float2(0.10907, 0.63569), float2(0.83203, -0.33507), float2(-0.25464, -0.72850),
    float2(0.16796, 0.67057), float2(0.05703, -0.15590), float2(-0.80069, -0.13304),
    float2(0.35035, 0.59151), float2(-0.81855, 0.03277), float2(0.79320, 0.28396),
    float2(0.25210, -0.79877), float2(0.10404, -0.66014), float2(-0.37703, 0.17044),
    float2(0.42898, -0.23828), float2(0.27404, -0.57151), float2(0.68973, 0.24958),
    float2(0.97126, 0.08576), float2(-0.08105, -0.04538), float2(0.33076, 0.64769),
    float2(0.73544, -0.55420), float2(-0.57132, -0.28246), float2(0.24910, -0.24922),
    float2(-0.49829, 0.06840), float2(0.58076, 0.55180), float2(-0.72191, 0.34444),
    float2(0.71408, 0.45929), float2(-0.22206, -0.28685), float2(-0.16289, -0.15892),
    float2(-0.93827, -0.16499), float2(0.20453, -0.66811), float2(0.46484, 0.63608),
    float2(-0.50642, -0.36251), float2(0.52625, -0.26865), float2(-0.42912, -0.89403),
    float2(-0.17416, -0.28525), float2(0.64421, 0.68225), float2(0.86570, -0.15701),
    float2(-0.29201, 0.74887), float2(0.64664, 0.25708), float2(0.51236, 0.11127),
    float2(0.19807, -0.65018), float2(-0.57684, 0.55326), float2(0.26680, 0.62784),
    float2(-0.33290, 0.30526), float2(0.52578, -0.16835), float2(0.01966, 0.47775),
    float2(-0.29487, 0.75926), float2(0.53975, 0.05694), float2(0.47278, 0.19303),
    float2(-0.23408, 0.76608), float2(-0.61202, 0.76910), float2(0.56549, -0.71551),
    float2(-0.42074, -0.49119), float2(0.91614, -0.02181), float2(-0.88037, -0.31446),
    float2(-0.70902, 0.53429), float2(-0.12805, 0.73235), float2(0.27684, 0.87839),
    float2(-0.16437, -0.19032), float2(-0.48217, 0.37215), float2(-0.09818, 0.15291),
    float2(-0.98911, -0.04385), float2(-0.08880, -0.01733), float2(0.26241, -0.42618),
    float2(0.85890, -0.36327), float2(-0.62429, 0.40349), float2(-0.28628, -0.40894),
    float2(0.79315, -0.16483), float2(0.61026, -0.48055), float2(0.66144, 0.42631),
    float2(-0.67540, -0.46135), float2(-0.06108, -0.33082), float2(-0.17246, -0.93198),
    float2(-0.36216, 0.87379), float2(-0.66299, 0.45903), float2(-0.78442, 0.39353),
    float2(0.32442, 0.70001), float2(0.90934, -0.38043), float2(-0.20356, -0.03646),
    float2(-0.36001, -0.58241), float2(-0.75095, -0.45251), float2(-0.20408, -0.49782),
    float2(-0.72711, -0.47982), float2(0.07976, 0.49944), float2(0.35531, -0.35975),
    float2(0.16314, 0.03553), float2(-0.88082, -0.18840), float2(-0.29541, 0.78392),
    float2(-0.19700, 0.44754), float2(-0.26460, 0.94711), float2(-0.63957, 0.76620),
    float2(0.65727, 0.13136), float2(-0.41882, -0.04679), float2(-0.10031, 0.47505),
    float2(0.11460, 0.31496), float2(0.32987, -0.39159), float2(0.80682, -0.36154),
    float2(-0.28414, -0.37771), float2(0.69162, -0.06198), float2(0.52295, -0.54367),
    float2(-0.88813, 0.35997), float2(-0.15906, -0.39806), float2(0.40459, 0.30679),
    float2(-0.49536, 0.33814), float2(0.33462, 0.33939), float2(-0.47507, -0.46423),
    float2(0.66796, -0.61619), float2(0.02070, -0.61618), float2(0.81777, 0.54826),
    float2(0.75415, 0.63538), float2(0.14940, 0.59135), float2(-0.87296, -0.16257),
    float2(0.93525, -0.18605), float2(0.47089, -0.86728), float2(0.20759, -0.59963),
    float2(-0.14004, -0.51888), float2(-0.61713, -0.31845), float2(-0.16738, -0.69022),
    float2(-0.19509, -0.49595), float2(0.22462, -0.65365)
};

struct VsOutFencePassFast { float4 pos : SV_Position; float2 uv : TEXCOORD0; };
VsOutFencePassFast FullscreenFencePassFast(uint id : SV_VertexID) {
    VsOutFencePassFast o;
    o.uv = float2((id << 1) & 2, id & 2);
    o.pos = float4(o.uv * float2(2, -2) + float2(-1, 1), 0.5, 1);
    return o;
}

static const float2 kPoissonC519[64] = {
    float2(0.03743, 0.11361), float2(0.58948, 0.03089), float2(0.95288, -0.09652),
    float2(0.54731, 0.25771), float2(0.76972, -0.06010), float2(-0.85383, 0.43975),
    float2(-0.69927, 0.58324), float2(0.00215, -0.91197), float2(0.05079, 0.66762),
    float2(0.12773, 0.16324), float2(0.29959, 0.74672), float2(0.91294, 0.28408),
    float2(-0.40054, -0.00095), float2(0.00451, -0.64832), float2(0.80261, -0.32435),
    float2(-0.83977, 0.50248), float2(-0.02048, -0.41108), float2(-0.63722, -0.05111),
    float2(-0.08360, -0.21556), float2(-0.69522, 0.66058), float2(0.03662, -0.36295),
    float2(-0.70870, -0.14094), float2(-0.90957, 0.39016), float2(0.45079, 0.83593),
    float2(0.13028, -0.15828), float2(-0.53569, -0.26340), float2(-0.77380, 0.00644),
    float2(-0.58422, -0.12260), float2(-0.16204, -0.33246), float2(-0.68380, 0.26419),
    float2(-0.66378, 0.52951), float2(0.13193, -0.94468), float2(0.12116, -0.03102),
    float2(0.16470, 0.33198), float2(0.10795, 0.63916), float2(-0.45451, -0.50798),
    float2(0.03109, -0.97514), float2(-0.67297, -0.33864), float2(0.37479, -0.59260),
    float2(-0.16742, 0.57718), float2(-0.64449, -0.52216), float2(-0.48889, -0.10513),
    float2(0.01887, -0.52738), float2(0.40904, 0.40820), float2(-0.05406, 0.29851),
    float2(0.47264, -0.27043), float2(-0.73290, 0.48331), float2(-0.06798, -0.59946),
    float2(0.68563, 0.55832), float2(-0.79890, 0.15479), float2(-0.65433, -0.46148),
    float2(-0.34150, 0.06041), float2(-0.16750, -0.08803), float2(0.46031, -0.72036),
    float2(-0.45665, 0.44210), float2(-0.76867, 0.52739), float2(-0.40812, -0.00544),
    float2(-0.43959, 0.26820), float2(-0.23589, 0.63559), float2(0.24824, -0.69410),
    float2(0.19539, 0.68052), float2(0.33217, 0.90504), float2(0.58370, 0.06993),
    float2(0.06936, 0.61183)
};

static const float2 kPoisson3FDD[24] = {
    float2(0.02516, 0.86854), float2(-0.48909, 0.42117), float2(-0.03442, 0.23247),
    float2(-0.17226, -0.27880), float2(-0.88144, -0.07939), float2(-0.82134, 0.22667),
    float2(-0.33734, 0.25418), float2(-0.16329, -0.87504), float2(0.77335, 0.02894),
    float2(-0.21644, 0.01580), float2(0.12421, 0.05127), float2(-0.91841, 0.08524),
    float2(-0.59408, -0.19045), float2(-0.17691, -0.78225), float2(0.08157, -0.70750),
    float2(0.83540, -0.12298), float2(-0.58516, -0.18960), float2(0.15117, 0.27910),
    float2(0.65262, -0.06617), float2(-0.58147, -0.23964), float2(-0.54166, 0.19218),
    float2(0.35108, 0.78269), float2(-0.28829, -0.38565), float2(0.28487, -0.91648)
};

struct VsOutLanePass { float4 pos : SV_Position; float2 uv : TEXCOORD0; };
VsOutLanePass FullscreenLanePass(uint id : SV_VertexID) {
    VsOutLanePass o;
    o.uv = float2((id << 1) & 2, id & 2);
    o.pos = float4(o.uv * float2(2, -2) + float2(-1, 1), 0, 1);
    return o;
}

struct ChunkPassLiteOut {
    float4 Albedo   : SV_Target0;
    float4 Normal   : SV_Target1;
    float4 Material : SV_Target2;
    float2 Velocity : SV_Target3;
};
float2 OctWrapChunkPassLite(float2 v) { return (1.0 - abs(v.yx)) * float2(v.x >= 0 ? 1 : -1, v.y >= 0 ? 1 : -1); }
float2 OctEncodeChunkPassLite(float3 n) {
    n /= (abs(n.x) + abs(n.y) + abs(n.z));
    n.xy = n.z >= 0 ? n.xy : OctWrapChunkPassLite(n.xy);
    return n.xy * 0.5 + 0.5;
}
ChunkPassLiteOut MainChunkPassLite(float4 pos : SV_Position, float3 nrm : NORMAL, float2 uv : TEXCOORD0, float4 curClip : TEXCOORD1, float4 prevClip : TEXCOORD2) {
    ChunkPassLiteOut o;
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(4.0, 4.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 0.98, albedo.a);
    o.Normal = float4(OctEncodeChunkPassLite(n), saturate(gRoughnessScale * 0.9), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.0, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
    return o;
}

struct TicketPassOrderedOut {
    float4 Albedo   : SV_Target0;
    float4 Normal   : SV_Target1;
    float4 Material : SV_Target2;
    float2 Velocity : SV_Target3;
};
float2 OctWrapTicketPassOrdered(float2 v) { return (1.0 - abs(v.yx)) * float2(v.x >= 0 ? 1 : -1, v.y >= 0 ? 1 : -1); }
float2 OctEncodeTicketPassOrdered(float3 n) {
    n /= (abs(n.x) + abs(n.y) + abs(n.z));
    n.xy = n.z >= 0 ? n.xy : OctWrapTicketPassOrdered(n.xy);
    return n.xy * 0.5 + 0.5;
}
TicketPassOrderedOut MainTicketPassOrdered(float4 pos : SV_Position, float3 nrm : NORMAL, float2 uv : TEXCOORD0, float4 curClip : TEXCOORD1, float4 prevClip : TEXCOORD2) {
    TicketPassOrderedOut o;
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(1.0, 4.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 1.05, albedo.a);
    o.Normal = float4(OctEncodeTicketPassOrdered(n), saturate(gRoughnessScale * 0.9), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.0, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
    return o;
}

static const float2 kPoisson66FD[48] = {
    float2(-0.18562, -0.22859), float2(0.61029, 0.57157), float2(0.07159, 0.41091),
    float2(-0.34799, 0.90401), float2(0.78496, 0.07808), float2(0.40216, -0.09266),
    float2(0.66815, 0.58957), float2(0.87808, -0.42143), float2(-0.13850, 0.17817),
    float2(0.36560, 0.50277), float2(0.84511, 0.43137), float2(0.68764, -0.10999),
    float2(-0.48813, -0.70347), float2(0.61323, -0.53392), float2(-0.25187, -0.43129),
    float2(-0.60454, -0.48510), float2(0.05458, -0.21072), float2(-0.27178, 0.70393),
    float2(0.09108, -0.30493), float2(0.85586, -0.07185), float2(-0.74112, -0.51881),
    float2(0.33210, 0.38045), float2(0.49359, 0.80536), float2(-0.43851, -0.36858),
    float2(-0.08981, -0.10010), float2(0.86108, -0.10531), float2(-0.86875, 0.29299),
    float2(-0.86595, -0.33454), float2(0.25399, -0.52665), float2(-0.00714, -0.06246),
    float2(0.01870, 0.64260), float2(0.43633, -0.55241), float2(-0.03694, 0.77612),
    float2(0.44383, 0.68709), float2(-0.23605, -0.07020), float2(-0.04462, 0.38703),
    float2(-0.14771, 0.23240), float2(0.23841, 0.12778), float2(-0.12268, 0.51607),
    float2(0.85130, -0.19244), float2(-0.10258, 0.14444), float2(-0.67850, 0.68537),
    float2(0.49810, -0.02713), float2(0.66122, -0.51039), float2(0.54573, 0.12162),
    float2(0.92069, 0.26995), float2(-0.19324, -0.33403), float2(0.56902, -0.68681)
};

struct LanePassPackedOut {
    float4 Albedo   : SV_Target0;
    float4 Normal   : SV_Target1;
    float4 Material : SV_Target2;
    float2 Velocity : SV_Target3;
};
float2 OctWrapLanePassPacked(float2 v) { return (1.0 - abs(v.yx)) * float2(v.x >= 0 ? 1 : -1, v.y >= 0 ? 1 : -1); }
float2 OctEncodeLanePassPacked(float3 n) {
    n /= (abs(n.x) + abs(n.y) + abs(n.z));
    n.xy = n.z >= 0 ? n.xy : OctWrapLanePassPacked(n.xy);
    return n.xy * 0.5 + 0.5;
}
LanePassPackedOut MainLanePassPacked(float4 pos : SV_Position, float3 nrm : NORMAL, float2 uv : TEXCOORD0, float4 curClip : TEXCOORD1, float4 prevClip : TEXCOORD2) {
    LanePassPackedOut o;
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(4.0, 2.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 0.98, albedo.a);
    o.Normal = float4(OctEncodeLanePassPacked(n), saturate(gRoughnessScale * 1.1), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.0, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
    return o;
}

struct VsOutContactPass { float4 pos : SV_Position; float2 uv : TEXCOORD0; };
VsOutContactPass FullscreenContactPass(uint id : SV_VertexID) {
    VsOutContactPass o;
    o.uv = float2((id << 1) & 2, id & 2);
    o.pos = float4(o.uv * float2(2, -2) + float2(-1, 1), 0, 1);
    return o;
}

struct HandlePassPackedOut {
    float4 Albedo   : SV_Target0;
    float4 Normal   : SV_Target1;
    float4 Material : SV_Target2;
    float2 Velocity : SV_Target3;
};
float2 OctWrapHandlePassPacked(float2 v) { return (1.0 - abs(v.yx)) * float2(v.x >= 0 ? 1 : -1, v.y >= 0 ? 1 : -1); }
float2 OctEncodeHandlePassPacked(float3 n) {
    n /= (abs(n.x) + abs(n.y) + abs(n.z));
    n.xy = n.z >= 0 ? n.xy : OctWrapHandlePassPacked(n.xy);
    return n.xy * 0.5 + 0.5;
}
HandlePassPackedOut MainHandlePassPacked(float4 pos : SV_Position, float3 nrm : NORMAL, float2 uv : TEXCOORD0, float4 curClip : TEXCOORD1, float4 prevClip : TEXCOORD2) {
    HandlePassPackedOut o;
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(4.0, 2.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 1.05, albedo.a);
    o.Normal = float4(OctEncodeHandlePassPacked(n), saturate(gRoughnessScale * 1.1), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.0, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
    return o;
}

struct VsOutBucketPassLite { float4 pos : SV_Position; float2 uv : TEXCOORD0; };
VsOutBucketPassLite FullscreenBucketPassLite(uint id : SV_VertexID) {
    VsOutBucketPassLite o;
    o.uv = float2((id << 1) & 2, id & 2);
    o.pos = float4(o.uv * float2(2, -2) + float2(-1, 1), 1, 1);
    return o;
}

static const float2 kPoissonFF78[96] = {
    float2(0.36790, 0.91130), float2(-0.81743, -0.16163), float2(0.59180, 0.44850),
    float2(-0.27553, -0.28281), float2(0.56731, 0.02978), float2(-0.27314, 0.18126),
    float2(-0.07836, -0.89183), float2(0.12603, 0.30343), float2(-0.76476, 0.60580),
    float2(-0.42901, -0.73598), float2(-0.10587, -0.92791), float2(-0.91477, -0.18619),
    float2(-0.92190, -0.18626), float2(0.11568, -0.51062), float2(-0.90933, 0.37381),
    float2(-0.01328, -0.14875), float2(-0.53518, -0.57598), float2(0.82469, -0.30291),
    float2(-0.48654, -0.56510), float2(-0.13945, 0.26287), float2(0.18680, -0.11355),
    float2(-0.43992, 0.75055), float2(0.36534, -0.24990), float2(-0.17729, 0.71634),
    float2(0.66303, 0.52886), float2(-0.00288, -0.22682), float2(-0.64801, 0.36082),
    float2(0.48812, 0.60065), float2(0.13002, 0.75734), float2(-0.30146, -0.83924),
    float2(0.39809, 0.64216), float2(-0.64957, 0.07941), float2(-0.81060, -0.26855),
    float2(-0.21736, -0.39859), float2(0.67302, -0.54469), float2(0.05843, 0.84268),
    float2(-0.69444, 0.48421), float2(0.59251, -0.49036), float2(-0.68717, -0.06990),
    float2(-0.76469, -0.40603), float2(-0.88734, 0.09846), float2(-0.30140, -0.62366),
    float2(0.86086, -0.20488), float2(-0.43803, -0.08690), float2(0.33925, -0.67846),
    float2(-0.33317, 0.05724), float2(0.63876, -0.18910), float2(-0.45369, -0.18508),
    float2(-0.64415, -0.42618), float2(0.52157, 0.47347), float2(-0.14453, 0.32235),
    float2(0.75892, -0.32951), float2(0.08829, -0.42864), float2(0.19822, 0.62500),
    float2(0.24973, 0.87017), float2(0.48572, 0.23010), float2(0.22851, -0.39273),
    float2(0.95870, 0.18268), float2(0.60328, 0.58507), float2(0.47135, 0.57604),
    float2(0.15402, 0.34933), float2(0.81495, 0.52914), float2(0.31629, 0.61509),
    float2(0.17727, -0.14615), float2(-0.38181, -0.27211), float2(-0.26719, -0.03061),
    float2(0.85156, -0.08999), float2(0.46511, 0.67538), float2(-0.04111, 0.15807),
    float2(0.08070, -0.94878), float2(-0.21904, 0.02478), float2(0.50251, -0.23418),
    float2(-0.70326, 0.53345), float2(-0.13811, 0.94387), float2(-0.39280, -0.45529),
    float2(-0.59053, -0.02630), float2(0.03161, 0.04644), float2(-0.00621, 0.54928),
    float2(-0.41226, -0.17987), float2(0.25835, 0.48532), float2(0.37945, 0.31920),
    float2(-0.12289, -0.36942), float2(-0.06847, -0.94803), float2(-0.07651, 0.27481),
    float2(-0.67176, 0.72229), float2(0.69149, 0.47865), float2(-0.01939, -0.76024),
    float2(-0.80367, 0.50675), float2(0.55342, 0.52683), float2(0.52379, 0.00473),
    float2(-0.29917, 0.23209), float2(-0.36673, 0.71041), float2(-0.11975, -0.84593),
    float2(0.52626, 0.08312), float2(-0.74041, -0.12643), float2(-0.47303, 0.21231)
};

