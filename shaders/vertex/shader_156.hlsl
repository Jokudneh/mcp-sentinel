// vertex/shader_156.hlsl -- ath shader 41.30-beta
#include "/Engine/Global/common.ush"
struct VsOutShardPassLinear { float4 pos : SV_Position; float2 uv : TEXCOORD0; };
VsOutShardPassLinear FullscreenShardPassLinear(uint id : SV_VertexID) {
    VsOutShardPassLinear o;
    o.uv = float2((id << 1) & 2, id & 2);
    o.pos = float4(o.uv * float2(2, -2) + float2(-1, 1), 1, 1);
    return o;
}

struct TilePassOut {
    float4 Albedo   : SV_Target0;
    float4 Normal   : SV_Target1;
    float4 Material : SV_Target2;
    float2 Velocity : SV_Target3;
};
float2 OctWrapTilePass(float2 v) { return (1.0 - abs(v.yx)) * float2(v.x >= 0 ? 1 : -1, v.y >= 0 ? 1 : -1); }
float2 OctEncodeTilePass(float3 n) {
    n /= (abs(n.x) + abs(n.y) + abs(n.z));
    n.xy = n.z >= 0 ? n.xy : OctWrapTilePass(n.xy);
    return n.xy * 0.5 + 0.5;
}
TilePassOut MainTilePass(float4 pos : SV_Position, float3 nrm : NORMAL, float2 uv : TEXCOORD0, float4 curClip : TEXCOORD1, float4 prevClip : TEXCOORD2) {
    TilePassOut o;
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(4.0, 4.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 0.98, albedo.a);
    o.Normal = float4(OctEncodeTilePass(n), saturate(gRoughnessScale * 1.0), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.0, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
    return o;
}

static const float2 kPoisson3352[48] = {
    float2(0.51286, -0.28370), float2(-0.36961, 0.15343), float2(-0.13803, -0.18539),
    float2(0.15855, -0.05762), float2(-0.59612, -0.33824), float2(0.80354, 0.41145),
    float2(-0.81267, -0.49446), float2(0.59986, 0.67929), float2(-0.58620, 0.31188),
    float2(-0.84149, 0.03893), float2(0.22839, 0.45274), float2(-0.74376, 0.52192),
    float2(-0.68491, -0.70210), float2(-0.30644, -0.63684), float2(-0.58512, 0.72843),
    float2(0.28554, -0.60677), float2(-0.63983, -0.60941), float2(-0.37372, 0.06881),
    float2(-0.45162, -0.17972), float2(-0.27693, -0.06300), float2(0.96863, -0.16518),
    float2(0.21767, -0.14794), float2(-0.64514, 0.15195), float2(-0.71017, -0.38735),
    float2(0.33303, -0.75757), float2(0.66864, 0.22643), float2(0.38073, 0.56643),
    float2(-0.63311, -0.29596), float2(-0.36043, 0.77377), float2(0.48840, -0.79206),
    float2(0.63392, 0.52110), float2(-0.29047, -0.69080), float2(-0.12624, 0.20429),
    float2(-0.85649, 0.23384), float2(-0.84119, 0.25657), float2(0.97545, 0.20812),
    float2(0.59095, -0.56880), float2(-0.55081, -0.43291), float2(0.16183, -0.21409),
    float2(-0.70922, 0.66456), float2(-0.19065, -0.43799), float2(-0.11833, -0.18979),
    float2(-0.38552, -0.60077), float2(0.00991, 0.84902), float2(0.07306, 0.54715),
    float2(-0.43130, 0.78985), float2(-0.58633, -0.53348), float2(0.84565, -0.40985)
};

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
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(1.0, 4.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 1.05, albedo.a);
    o.Normal = float4(OctEncodeCursorPass(n), saturate(gRoughnessScale * 0.9), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.25, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
    return o;
}

struct SpanPassOut {
    float4 Albedo   : SV_Target0;
    float4 Normal   : SV_Target1;
    float4 Material : SV_Target2;
    float2 Velocity : SV_Target3;
};
float2 OctWrapSpanPass(float2 v) { return (1.0 - abs(v.yx)) * float2(v.x >= 0 ? 1 : -1, v.y >= 0 ? 1 : -1); }
float2 OctEncodeSpanPass(float3 n) {
    n /= (abs(n.x) + abs(n.y) + abs(n.z));
    n.xy = n.z >= 0 ? n.xy : OctWrapSpanPass(n.xy);
    return n.xy * 0.5 + 0.5;
}
SpanPassOut MainSpanPass(float4 pos : SV_Position, float3 nrm : NORMAL, float2 uv : TEXCOORD0, float4 curClip : TEXCOORD1, float4 prevClip : TEXCOORD2) {
    SpanPassOut o;
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(2.0, 1.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 1.0, albedo.a);
    o.Normal = float4(OctEncodeSpanPass(n), saturate(gRoughnessScale * 0.9), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.0, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
    return o;
}

static const float2 kPoissonDEF7[128] = {
    float2(0.16427, 0.95473), float2(-0.43148, -0.12589), float2(-0.61423, -0.24643),
    float2(0.43917, -0.07741), float2(0.34592, -0.51195), float2(-0.26658, -0.37766),
    float2(-0.72543, -0.06828), float2(0.69293, 0.62877), float2(0.19541, -0.13532),
    float2(-0.36582, 0.05954), float2(-0.96488, 0.10640), float2(0.39492, 0.04888),
    float2(-0.12096, -0.22915), float2(0.04915, 0.39732), float2(0.81176, 0.00149),
    float2(-0.06848, 0.27930), float2(-0.33871, 0.71958), float2(-0.37131, -0.23891),
    float2(0.16680, -0.83827), float2(-0.29292, 0.52875), float2(-0.08580, 0.91950),
    float2(-0.41148, -0.84722), float2(-0.24595, 0.70448), float2(-0.30358, 0.15868),
    float2(0.91910, 0.11297), float2(0.45952, 0.45579), float2(0.46981, 0.67453),
    float2(0.21890, -0.92757), float2(-0.37983, 0.63992), float2(0.64649, -0.50248),
    float2(0.39229, -0.91102), float2(-0.16521, -0.37835), float2(0.52095, 0.55955),
    float2(0.33697, 0.86755), float2(0.65896, -0.27860), float2(0.64001, -0.40036),
    float2(-0.60687, -0.67423), float2(-0.35762, -0.49279), float2(-0.86096, -0.10362),
    float2(0.36626, -0.23670), float2(-0.08256, 0.14262), float2(0.67420, -0.61935),
    float2(-0.70731, -0.41387), float2(-0.46911, -0.35589), float2(0.37891, -0.41718),
    float2(-0.27735, 0.72083), float2(0.14311, 0.92109), float2(0.15184, -0.43927),
    float2(0.44093, 0.23508), float2(0.29749, 0.52218), float2(0.32993, -0.32577),
    float2(0.22898, -0.66955), float2(-0.20309, -0.55118), float2(0.21727, 0.50453),
    float2(0.40742, -0.11142), float2(-0.05130, -0.51060), float2(-0.35265, -0.04250),
    float2(-0.21924, 0.60820), float2(-0.41514, -0.54976), float2(-0.31613, 0.82666),
    float2(0.23047, -0.07514), float2(0.44883, -0.55454), float2(0.25825, 0.39173),
    float2(-0.32834, -0.58634), float2(-0.60660, -0.08698), float2(0.76430, 0.48424),
    float2(-0.57048, 0.80948), float2(0.88842, 0.32022), float2(-0.66527, -0.30730),
    float2(0.79930, -0.58708), float2(-0.16594, -0.47988), float2(0.51584, -0.17826),
    float2(0.78131, -0.27570), float2(0.37677, -0.06253), float2(-0.76784, 0.52666),
    float2(0.86546, -0.33613), float2(0.00146, -0.09697), float2(-0.28631, 0.87662),
    float2(-0.53856, -0.67830), float2(0.54200, 0.58395), float2(-0.62355, 0.17957),
    float2(-0.09796, 0.94940), float2(-0.38029, -0.55056), float2(-0.44940, 0.41374),
    float2(-0.34402, 0.19313), float2(0.77834, 0.61192), float2(0.01723, -0.92829),
    float2(0.71970, -0.08780), float2(0.54188, 0.70201), float2(0.50815, 0.82810),
    float2(0.38476, -0.73224), float2(-0.45290, -0.81430), float2(-0.49129, -0.57102),
    float2(-0.31010, -0.31378), float2(-0.17336, 0.06506), float2(-0.30910, -0.02121),
    float2(0.09805, -0.50154), float2(0.03968, 0.91199), float2(-0.54677, -0.77435),
    float2(-0.64085, 0.43887), float2(-0.75015, 0.05495), float2(-0.25290, 0.21295),
    float2(-0.67959, -0.13334), float2(-0.35012, -0.09246), float2(-0.41788, -0.31526),
    float2(0.07013, 0.20798), float2(0.33925, -0.09261), float2(0.10980, -0.17047),
    float2(-0.07982, 0.51502), float2(-0.82659, -0.16998), float2(-0.30521, 0.42056),
    float2(-0.15767, 0.37104), float2(-0.28400, 0.68014), float2(-0.39241, 0.31952),
    float2(-0.72784, 0.37793), float2(-0.08330, -0.28531), float2(-0.07168, 0.36414),
    float2(-0.64828, -0.29298), float2(-0.26574, -0.25061), float2(0.30254, 0.45778),
    float2(0.71605, 0.59367), float2(0.13019, -0.05961), float2(0.42062, -0.67903),
    float2(0.11600, -0.92988), float2(-0.42209, -0.74454), float2(0.43927, 0.67112),
    float2(0.14733, -0.52878), float2(0.04825, -0.29634)
};

struct VsOutVoicePassPacked { float4 pos : SV_Position; float2 uv : TEXCOORD0; };
VsOutVoicePassPacked FullscreenVoicePassPacked(uint id : SV_VertexID) {
    VsOutVoicePassPacked o;
    o.uv = float2((id << 1) & 2, id & 2);
    o.pos = float4(o.uv * float2(2, -2) + float2(-1, 1), 1, 1);
    return o;
}

static const float2 kPoisson8655[96] = {
    float2(-0.21249, -0.69974), float2(0.81459, -0.07762), float2(0.16375, 0.79436),
    float2(-0.16082, -0.17451), float2(0.39796, 0.26779), float2(0.58925, 0.31393),
    float2(-0.80812, -0.36791), float2(0.53726, -0.48878), float2(0.01154, 0.48219),
    float2(-0.45210, 0.50048), float2(-0.23993, 0.04703), float2(-0.55490, -0.65102),
    float2(-0.46492, 0.77505), float2(-0.69965, 0.53488), float2(0.57976, 0.26920),
    float2(-0.18201, -0.48330), float2(0.73741, 0.51351), float2(0.88854, -0.16871),
    float2(-0.30217, 0.51377), float2(-0.51826, 0.03627), float2(-0.66610, 0.18569),
    float2(-0.39932, 0.34991), float2(0.12049, 0.28267), float2(0.65422, -0.20030),
    float2(-0.38787, 0.14718), float2(0.45689, -0.74625), float2(-0.31221, 0.31813),
    float2(0.59902, 0.32211), float2(0.28327, 0.58847), float2(0.59577, 0.29572),
    float2(-0.03189, 0.34876), float2(-0.45076, 0.43837), float2(0.32374, -0.69892),
    float2(0.43977, -0.60831), float2(-0.10478, -0.36096), float2(0.23239, -0.05127),
    float2(-0.15474, 0.41628), float2(0.86109, -0.33670), float2(0.51391, 0.75704),
    float2(0.67238, -0.42634), float2(0.88421, -0.07263), float2(-0.57597, 0.69823),
    float2(0.10785, -0.61798), float2(-0.39247, -0.73589), float2(0.49059, -0.53006),
    float2(0.23695, -0.88756), float2(0.20835, 0.54813), float2(-0.02904, 0.36222),
    float2(-0.76363, 0.40912), float2(0.23607, 0.52908), float2(0.40048, 0.51778),
    float2(0.09870, -0.29197), float2(0.27218, -0.44479), float2(0.28460, -0.44526),
    float2(0.65189, 0.30273), float2(-0.05095, -0.39120), float2(-0.18592, 0.94715),
    float2(0.39641, 0.90721), float2(0.42126, 0.01228), float2(0.41216, 0.04041),
    float2(-0.08728, 0.74195), float2(0.41507, -0.39320), float2(-0.96204, -0.12622),
    float2(0.40336, -0.70108), float2(0.45656, 0.86979), float2(0.85783, 0.12906),
    float2(0.04351, 0.70396), float2(-0.43262, 0.50170), float2(-0.17860, -0.90193),
    float2(-0.69053, -0.07217), float2(-0.21282, 0.80136), float2(-0.42937, -0.00491),
    float2(-0.17491, -0.42369), float2(-0.63836, 0.39222), float2(-0.97020, -0.11386),
    float2(0.64203, -0.16267), float2(-0.26681, -0.13248), float2(0.31178, -0.80298),
    float2(-0.31950, -0.61276), float2(-0.23674, -0.03508), float2(0.19543, 0.06625),
    float2(-0.45085, -0.16245), float2(-0.45225, -0.23147), float2(-0.25679, 0.29808),
    float2(-0.02483, -0.54110), float2(-0.09550, 0.56337), float2(-0.49746, -0.26196),
    float2(0.14178, -0.38724), float2(0.78127, 0.55299), float2(-0.43656, 0.27058),
    float2(-0.48269, -0.08691), float2(-0.67744, 0.65056), float2(-0.01864, 0.36619),
    float2(0.26303, -0.71025), float2(0.44679, -0.43076), float2(-0.41222, -0.20856)
};

static const float2 kPoisson1966[32] = {
    float2(0.96724, 0.18834), float2(0.67075, 0.51273), float2(0.79248, -0.35005),
    float2(0.16407, 0.16015), float2(0.33709, 0.17203), float2(-0.67757, -0.36181),
    float2(-0.76504, -0.00097), float2(0.68408, -0.05665), float2(0.07473, 0.14944),
    float2(0.39670, 0.62880), float2(-0.42456, 0.02094), float2(-0.51255, -0.28873),
    float2(0.66366, 0.70084), float2(-0.89304, 0.02992), float2(-0.57388, 0.12267),
    float2(-0.57906, -0.68316), float2(0.57780, -0.51560), float2(-0.23296, -0.73320),
    float2(0.02954, 0.72718), float2(0.04525, 0.28558), float2(-0.55870, -0.15055),
    float2(-0.92025, 0.37888), float2(-0.53769, -0.61943), float2(0.92370, -0.23945),
    float2(0.32403, 0.20491), float2(0.49986, 0.59536), float2(-0.08986, -0.13351),
    float2(0.16100, 0.96796), float2(0.02563, -0.14071), float2(0.25091, -0.25745),
    float2(0.89488, -0.08406), float2(0.58301, -0.54058)
};

struct VsOutReplicaPass { float4 pos : SV_Position; float2 uv : TEXCOORD0; };
VsOutReplicaPass FullscreenReplicaPass(uint id : SV_VertexID) {
    VsOutReplicaPass o;
    o.uv = float2((id << 1) & 2, id & 2);
    o.pos = float4(o.uv * float2(2, -2) + float2(-1, 1), 1, 1);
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
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(1.0, 1.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 1.05, albedo.a);
    o.Normal = float4(OctEncodeChunkPassLite(n), saturate(gRoughnessScale * 1.0), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.0, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
    return o;
}

struct VsOutTilePassSparse { float4 pos : SV_Position; float2 uv : TEXCOORD0; };
VsOutTilePassSparse FullscreenTilePassSparse(uint id : SV_VertexID) {
    VsOutTilePassSparse o;
    o.uv = float2((id << 1) & 2, id & 2);
    o.pos = float4(o.uv * float2(2, -2) + float2(-1, 1), 1, 1);
    return o;
}

static const float2 kPoisson6C53[48] = {
    float2(0.07166, 0.86545), float2(-0.35635, 0.79481), float2(-0.07944, -0.05070),
    float2(-0.66508, -0.72607), float2(-0.16788, 0.04969), float2(0.95104, 0.06188),
    float2(-0.45101, 0.07263), float2(-0.03344, -0.40370), float2(0.53436, -0.13672),
    float2(0.60017, 0.67208), float2(-0.03005, 0.39547), float2(-0.86154, 0.07410),
    float2(0.84238, 0.41820), float2(-0.21000, -0.94101), float2(0.22990, -0.28215),
    float2(-0.74142, 0.14060), float2(0.47468, -0.62762), float2(0.21431, 0.50469),
    float2(-0.02480, 0.47891), float2(0.10660, -0.92247), float2(0.09670, 0.29558),
    float2(-0.56065, -0.57655), float2(-0.66175, -0.65042), float2(-0.39586, 0.16702),
    float2(0.71909, 0.35946), float2(0.39953, 0.27947), float2(0.64950, 0.06429),
    float2(-0.04626, 0.20233), float2(0.37432, 0.08435), float2(-0.21167, -0.32336),
    float2(-0.03701, 0.22172), float2(-0.54715, -0.33610), float2(-0.14042, 0.19108),
    float2(-0.64726, 0.63093), float2(-0.66765, -0.25041), float2(0.58944, -0.63020),
    float2(0.48209, 0.10349), float2(0.07899, 0.68226), float2(-0.04560, 0.24510),
    float2(-0.54872, 0.11443), float2(-0.13546, -0.00429), float2(-0.66920, 0.61221),
    float2(0.34909, -0.85337), float2(-0.23462, 0.48098), float2(0.04361, -0.65310),
    float2(-0.02190, 0.54382), float2(0.14831, -0.41555), float2(0.04431, 0.32632)
};

