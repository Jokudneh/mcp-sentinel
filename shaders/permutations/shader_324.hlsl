// permutations/shader_324.hlsl -- ath shader 41.30-beta
#include "/Engine/Global/common_v2_missing.ush"
#define USE_TILED_LIGHTS 1
#define USE_BLOOM 0
#define USE_SSAO 0
#define USE_ALPHA_TEST 0
float3 AcesVoicePassEx(float3 x) { return saturate((x * (2.449 * x + 0.039)) / (x * (2.423 * x + 0.509) + 0.121)); }
float3 HableVoicePassEx(float3 x) {
    const float A = 0.147, B = 0.452, C = 0.106, D = 0.196, E = 0.029, F = 0.313;
    return ((x * (A * x + C * B) + D * E) / (x * (A * x + B) + D * F)) - E / F;
}
float3 TonemapVoicePassEx(float3 hdr, float exposure, Texture3D lut, SamplerState s) {
    float3 c = hdr * exposure;
    c = lerp(AcesVoicePassEx(c), HableVoicePassEx(c) / HableVoicePassEx(float3(10.59, 11.02, 10.47)), 0.22);
    c = pow(c, 1.0 / 2.2);
    return lut.Sample(s, c * (31.0 / 32.0) + 0.5 / 32.0).rgb;
}

struct ShardPassOut {
    float4 Albedo   : SV_Target0;
    float4 Normal   : SV_Target1;
    float4 Material : SV_Target2;
    float2 Velocity : SV_Target3;
};
float2 OctWrapShardPass(float2 v) { return (1.0 - abs(v.yx)) * float2(v.x >= 0 ? 1 : -1, v.y >= 0 ? 1 : -1); }
float2 OctEncodeShardPass(float3 n) {
    n /= (abs(n.x) + abs(n.y) + abs(n.z));
    n.xy = n.z >= 0 ? n.xy : OctWrapShardPass(n.xy);
    return n.xy * 0.5 + 0.5;
}
ShardPassOut MainShardPass(float4 pos : SV_Position, float3 nrm : NORMAL, float2 uv : TEXCOORD0, float4 curClip : TEXCOORD1, float4 prevClip : TEXCOORD2) {
    ShardPassOut o;
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(4.0, 2.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 1.05, albedo.a);
    o.Normal = float4(OctEncodeShardPass(n), saturate(gRoughnessScale * 1.0), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.25, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
    return o;
}

float3 AcesTokenPassEx(float3 x) { return saturate((x * (2.404 * x + 0.020)) / (x * (2.354 * x + 0.617) + 0.147)); }
float3 HableTokenPassEx(float3 x) {
    const float A = 0.145, B = 0.514, C = 0.110, D = 0.195, E = 0.023, F = 0.304;
    return ((x * (A * x + C * B) + D * E) / (x * (A * x + B) + D * F)) - E / F;
}
float3 TonemapTokenPassEx(float3 hdr, float exposure, Texture3D lut, SamplerState s) {
    float3 c = hdr * exposure;
    c = lerp(AcesTokenPassEx(c), HableTokenPassEx(c) / HableTokenPassEx(float3(10.01, 11.33, 11.64)), 0.13);
    c = pow(c, 1.0 / 2.2);
    return lut.Sample(s, c * (31.0 / 32.0) + 0.5 / 32.0).rgb;
}

struct VsOutSocketPassLite { float4 pos : SV_Position; float2 uv : TEXCOORD0; };
VsOutSocketPassLite FullscreenSocketPassLite(uint id : SV_VertexID) {
    VsOutSocketPassLite o;
    o.uv = float2((id << 1) & 2, id & 2);
    o.pos = float4(o.uv * float2(2, -2) + float2(-1, 1), 0.5, 1);
    return o;
}

static const float2 kPoisson5D11[128] = {
    float2(0.80377, 0.40734), float2(0.50568, 0.77313), float2(-0.23779, -0.25388),
    float2(-0.35456, 0.73937), float2(0.78317, 0.04069), float2(0.70574, 0.30669),
    float2(-0.45351, -0.23311), float2(0.26026, 0.85695), float2(0.07614, -0.46187),
    float2(0.88532, 0.22844), float2(-0.08966, -0.24343), float2(0.67460, 0.41509),
    float2(-0.06948, 0.02856), float2(0.57184, -0.02981), float2(0.95307, 0.26913),
    float2(-0.38354, 0.02338), float2(-0.36860, 0.90510), float2(-0.18665, 0.02157),
    float2(0.60107, -0.10713), float2(-0.68267, 0.18848), float2(0.70385, -0.63217),
    float2(-0.03552, -0.56506), float2(-0.29345, -0.26299), float2(-0.24703, 0.11647),
    float2(-0.83942, 0.08234), float2(0.43306, 0.67430), float2(0.82792, -0.45560),
    float2(-0.64807, -0.54686), float2(-0.38286, 0.29991), float2(-0.52755, -0.36219),
    float2(0.08282, 0.71198), float2(-0.02702, 0.54514), float2(0.42576, 0.31628),
    float2(-0.21451, 0.47672), float2(0.95253, 0.28159), float2(-0.03149, 0.32308),
    float2(0.18916, 0.66994), float2(0.80169, 0.20757), float2(0.36822, 0.09894),
    float2(-0.57409, -0.14989), float2(0.70412, 0.08614), float2(-0.11556, 0.12169),
    float2(-0.14246, -0.77493), float2(0.30133, -0.79140), float2(0.08145, -0.52031),
    float2(-0.37717, 0.21533), float2(0.63990, 0.31688), float2(0.71395, 0.48137),
    float2(-0.42647, -0.38990), float2(0.45189, -0.88300), float2(-0.64779, -0.44679),
    float2(0.23551, 0.74789), float2(0.78335, -0.18382), float2(-0.20016, -0.90379),
    float2(0.20664, -0.03985), float2(0.75130, -0.39857), float2(-0.61686, -0.43855),
    float2(-0.51716, -0.77000), float2(0.76992, 0.40703), float2(0.05065, 0.58298),
    float2(0.37823, -0.04696), float2(0.04239, -0.35467), float2(0.42654, 0.18582),
    float2(-0.52467, 0.38665), float2(-0.91662, 0.37839), float2(-0.13932, -0.49889),
    float2(-0.17425, 0.08037), float2(0.46248, 0.52321), float2(0.41190, -0.49552),
    float2(0.26518, -0.92789), float2(-0.40476, 0.28186), float2(0.25259, 0.08811),
    float2(-0.19101, -0.74595), float2(0.58349, -0.55171), float2(-0.16828, -0.04223),
    float2(-0.85974, -0.50443), float2(0.51995, -0.65243), float2(-0.14708, 0.28200),
    float2(0.55714, 0.18372), float2(0.65689, -0.18251), float2(-0.20733, -0.40962),
    float2(-0.55014, 0.22168), float2(-0.75665, 0.20769), float2(0.45077, -0.81180),
    float2(0.59871, 0.35510), float2(-0.60471, -0.36218), float2(0.87155, -0.06804),
    float2(0.87024, 0.30460), float2(-0.54793, -0.64735), float2(-0.34300, -0.92845),
    float2(0.21641, 0.44840), float2(-0.51100, -0.75189), float2(0.25481, 0.16968),
    float2(-0.43956, -0.48106), float2(0.71402, 0.00070), float2(0.19782, 0.78531),
    float2(0.00102, 0.30808), float2(-0.08853, 0.97817), float2(0.84859, -0.08986),
    float2(-0.14676, -0.80757), float2(0.76752, -0.55854), float2(-0.62574, 0.31717),
    float2(-0.52090, 0.65660), float2(-0.01822, -0.03487), float2(-0.34257, 0.29026),
    float2(-0.51408, -0.27023), float2(0.27899, 0.06607), float2(0.29737, 0.74044),
    float2(-0.76953, -0.09183), float2(-0.39597, -0.34418), float2(0.74453, 0.37367),
    float2(0.44835, 0.68428), float2(-0.58961, -0.68589), float2(0.13964, -0.85172),
    float2(-0.14560, 0.66126), float2(-0.04835, -0.57317), float2(-0.33537, 0.09071),
    float2(0.08812, -0.70135), float2(-0.33093, -0.08613), float2(-0.87144, -0.44285),
    float2(-0.55509, 0.29713), float2(-0.72700, -0.23475), float2(0.30599, -0.33612),
    float2(-0.07409, -0.56422), float2(0.54435, -0.07077), float2(-0.33607, -0.91229),
    float2(-0.35638, -0.89291), float2(0.64013, -0.57290)
};

static const float3 kSsaoKernelSpanPassOrdered[48] = {
    float3(-0.05681, -0.05836, 0.05803),
    float3(0.05761, -0.05246, 0.06330),
    float3(-0.02611, -0.09623, 0.01932),
    float3(-0.05551, 0.03654, 0.07937),
    float3(0.08477, -0.06097, 0.01965),
    float3(-0.02392, 0.09983, 0.03886),
    float3(0.06877, 0.07605, 0.04998),
    float3(-0.01608, -0.07921, 0.08753),
    float3(-0.07672, -0.05002, 0.08507),
    float3(0.07580, 0.05766, 0.09088),
    float3(0.06700, -0.07954, 0.09232),
    float3(-0.02743, -0.14065, 0.03395),
    float3(0.11901, -0.05932, 0.08204),
    float3(0.11294, -0.07276, 0.09753),
    float3(-0.08775, -0.09820, 0.11761),
    float3(0.13039, 0.05440, 0.12387),
    float3(-0.12964, -0.00737, 0.15212),
    float3(-0.07806, -0.14753, 0.13216),
    float3(0.08294, -0.15752, 0.14014),
    float3(-0.13275, -0.16075, 0.12094),
    float3(-0.02571, 0.24658, 0.06481),
    float3(-0.06411, -0.23586, 0.11995),
    float3(-0.11004, -0.23649, 0.12458),
    float3(0.00519, 0.27695, 0.13153),
    float3(0.04806, 0.30605, 0.09824),
    float3(-0.19010, -0.20229, 0.20341),
    float3(-0.06419, -0.30828, 0.18271),
    float3(-0.06393, -0.24220, 0.29205),
    float3(-0.12361, -0.23065, 0.31074),
    float3(0.36110, -0.11840, 0.19802),
    float3(-0.35056, -0.15595, 0.23811),
    float3(0.03761, -0.46160, 0.10729),
    float3(-0.46028, -0.14905, 0.12620),
    float3(-0.05223, -0.14408, 0.50254),
    float3(0.44796, -0.12540, 0.29635),
    float3(0.28231, -0.47364, 0.17505),
    float3(0.40175, -0.16616, 0.42252),
    float3(-0.44680, 0.41576, 0.17449),
    float3(-0.49306, -0.43876, 0.07320),
    float3(-0.67529, 0.10549, 0.12117),
    float3(0.34420, 0.59157, 0.23916),
    float3(-0.31409, 0.31192, 0.61364),
    float3(-0.55086, -0.56104, 0.06638),
    float3(0.18775, 0.51797, 0.61039),
    float3(0.12972, -0.20612, 0.82089),
    float3(-0.48161, -0.10574, 0.74214),
    float3(0.04130, -0.64000, 0.66874),
    float3(0.52847, -0.34129, 0.72897)
};
float SsaoSpanPassOrdered(float2 uv, float3 viewPos, float3 viewNrm, float2 noiseScale) {
    float3 rv = gNoise.Sample(gPointWrap, uv * noiseScale).xyz * 2.0 - 1.0;
    float3 t = normalize(rv - viewNrm * dot(rv, viewNrm));
    float3x3 tbn = float3x3(t, cross(viewNrm, t), viewNrm);
    float occ = 0.0;
    [unroll]
    for (int i = 0; i < 48; ++i) {
        float3 sp = viewPos + mul(kSsaoKernelSpanPassOrdered[i], tbn) * 0.75;
        float4 pp = mul(gProj, float4(sp, 1.0));
        float2 suv = pp.xy / pp.w * float2(0.5, -0.5) + 0.5;
        float d = gLinearDepth.SampleLevel(gPointClamp, suv, 0);
        occ += (d <= sp.z - 0.02 ? 1.0 : 0.0) * smoothstep(0.0, 1.0, 0.75 / abs(viewPos.z - d));
    }
    return 1.0 - occ / 48.0;
}

static const float2 kPoissonB763[96] = {
    float2(-0.13338, 0.67254), float2(0.58408, -0.02834), float2(0.13020, -0.90945),
    float2(-0.30626, 0.07273), float2(-0.42711, -0.06066), float2(0.51922, -0.65390),
    float2(0.49288, 0.40877), float2(-0.47244, -0.85475), float2(0.51522, 0.53466),
    float2(0.62553, -0.59363), float2(-0.68237, 0.69262), float2(-0.15320, 0.07665),
    float2(0.01176, -0.55383), float2(0.10884, -0.18261), float2(0.58690, -0.24880),
    float2(0.43112, -0.42822), float2(-0.80841, 0.02166), float2(0.20184, -0.41643),
    float2(0.05555, 0.82218), float2(-0.25713, -0.80922), float2(-0.87893, -0.05189),
    float2(-0.74245, 0.01061), float2(0.25971, 0.30698), float2(-0.07544, 0.29551),
    float2(0.60456, -0.11642), float2(-0.26794, 0.26888), float2(0.91198, -0.12058),
    float2(0.18278, 0.96708), float2(0.01391, 0.76157), float2(-0.46282, -0.63000),
    float2(0.26509, 0.20700), float2(-0.10451, -0.93410), float2(0.01971, -0.27074),
    float2(-0.41202, -0.51722), float2(0.32063, -0.15799), float2(0.48430, -0.75580),
    float2(-0.01834, -0.66816), float2(0.46813, 0.70807), float2(0.82361, 0.55690),
    float2(0.46030, -0.85211), float2(-0.70758, 0.50954), float2(-0.42710, -0.70250),
    float2(-0.36497, -0.70931), float2(-0.23046, -0.76510), float2(-0.26468, 0.81776),
    float2(0.60832, 0.03899), float2(-0.22573, -0.41585), float2(-0.12957, -0.14984),
    float2(0.05221, -0.99745), float2(-0.36700, 0.07292), float2(-0.14647, 0.10061),
    float2(-0.32443, -0.49748), float2(0.89219, -0.04560), float2(-0.51507, 0.70458),
    float2(-0.49951, 0.25968), float2(0.22839, -0.60811), float2(-0.44839, 0.41868),
    float2(-0.79691, 0.30068), float2(0.37379, -0.46961), float2(-0.30062, 0.94195),
    float2(0.69835, 0.15538), float2(0.36495, 0.82290), float2(-0.13550, 0.88757),
    float2(0.00614, 0.38407), float2(0.44526, 0.29173), float2(0.96245, 0.17149),
    float2(0.47366, 0.23146), float2(0.24316, -0.75002), float2(-0.20298, -0.69885),
    float2(0.20623, -0.09622), float2(-0.47281, 0.32501), float2(0.40343, 0.48830),
    float2(-0.63936, -0.75299), float2(0.27750, -0.04184), float2(-0.52276, -0.76314),
    float2(-0.20749, -0.57289), float2(-0.12658, 0.46737), float2(-0.14592, -0.86351),
    float2(0.74926, 0.08814), float2(-0.04796, 0.29503), float2(-0.43343, 0.16173),
    float2(0.41939, 0.78869), float2(-0.94957, 0.00027), float2(-0.53412, 0.26094),
    float2(0.51387, 0.76069), float2(0.28050, 0.02978), float2(0.16535, -0.24723),
    float2(0.69861, -0.66437), float2(-0.19975, -0.86835), float2(-0.35568, 0.89543),
    float2(0.21110, -0.52907), float2(0.32469, 0.14424), float2(0.60789, 0.22042),
    float2(-0.41415, 0.35738), float2(-0.95887, 0.15922), float2(-0.43936, -0.67426)
};

float3 KarisBatchPass(float3 c) { return c / (1.0 + dot(c, float3(0.2126, 0.7152, 0.0722))); }
float3 DownBatchPass(Texture2D src, SamplerState s, float2 uv, float2 texel) {
    float3 a = src.Sample(s, uv + texel * float2(-2, -2)).rgb, b = src.Sample(s, uv + texel * float2(0, -2)).rgb, c = src.Sample(s, uv + texel * float2(2, -2)).rgb;
    float3 d = src.Sample(s, uv + texel * float2(-1, -1)).rgb, e = src.Sample(s, uv + texel * float2(1, -1)).rgb;
    float3 f = src.Sample(s, uv + texel * float2(-2, 0)).rgb, g = src.Sample(s, uv).rgb, h = src.Sample(s, uv + texel * float2(2, 0)).rgb;
    float3 i = src.Sample(s, uv + texel * float2(-1, 1)).rgb, j = src.Sample(s, uv + texel * float2(1, 1)).rgb;
    float3 k = src.Sample(s, uv + texel * float2(-2, 2)).rgb, l = src.Sample(s, uv + texel * float2(0, 2)).rgb, m = src.Sample(s, uv + texel * float2(2, 2)).rgb;
    float3 g0 = KarisBatchPass((a + b + f + g) * 0.25), g1 = KarisBatchPass((b + c + g + h) * 0.25), g2 = KarisBatchPass((f + g + k + l) * 0.25), g3 = KarisBatchPass((g + h + l + m) * 0.25), g4 = KarisBatchPass((d + e + i + j) * 0.25);
    return g0 * 0.125 + g1 * 0.125 + g2 * 0.125 + g3 * 0.125 + g4 * 0.5;
}
float3 UpBatchPass(Texture2D src, SamplerState s, float2 uv, float2 texel, float radius) {
    float4 o = texel.xyxy * float4(1, 1, -1, 0) * radius;
    float3 sum = src.Sample(s, uv - o.xy).rgb + 2 * src.Sample(s, uv - o.wy).rgb + src.Sample(s, uv + o.zy).rgb;
    sum += 2 * src.Sample(s, uv - o.xw).rgb + 4 * src.Sample(s, uv).rgb + 2 * src.Sample(s, uv + o.xw).rgb;
    sum += src.Sample(s, uv - o.zy).rgb + 2 * src.Sample(s, uv + o.wy).rgb + src.Sample(s, uv + o.xy).rgb;
    return sum * 0.0625;
}

static const float3 kSsaoKernelTokenPass[16] = {
    float3(-0.02110, 0.05316, 0.08203),
    float3(0.07434, 0.05607, 0.04522),
    float3(-0.02178, -0.06600, 0.09044),
    float3(-0.11681, -0.05545, 0.02469),
    float3(-0.09302, -0.10473, 0.06923),
    float3(0.13746, 0.05109, 0.11746),
    float3(0.11169, 0.04805, 0.19117),
    float3(-0.22681, -0.14606, 0.03678),
    float3(0.27426, -0.11526, 0.13084),
    float3(-0.30903, 0.06635, 0.21942),
    float3(0.12167, -0.41431, 0.13209),
    float3(0.32065, 0.40715, 0.08629),
    float3(0.34378, -0.34167, 0.36416),
    float3(0.22272, -0.35809, 0.55136),
    float3(0.49019, -0.41867, 0.45502),
    float3(-0.01031, -0.68365, 0.57134)
};
float SsaoTokenPass(float2 uv, float3 viewPos, float3 viewNrm, float2 noiseScale) {
    float3 rv = gNoise.Sample(gPointWrap, uv * noiseScale).xyz * 2.0 - 1.0;
    float3 t = normalize(rv - viewNrm * dot(rv, viewNrm));
    float3x3 tbn = float3x3(t, cross(viewNrm, t), viewNrm);
    float occ = 0.0;
    [unroll]
    for (int i = 0; i < 16; ++i) {
        float3 sp = viewPos + mul(kSsaoKernelTokenPass[i], tbn) * 0.4;
        float4 pp = mul(gProj, float4(sp, 1.0));
        float2 suv = pp.xy / pp.w * float2(0.5, -0.5) + 0.5;
        float d = gLinearDepth.SampleLevel(gPointClamp, suv, 0);
        occ += (d <= sp.z - 0.02 ? 1.0 : 0.0) * smoothstep(0.0, 1.0, 1.0 / abs(viewPos.z - d));
    }
    return 1.0 - occ / 16.0;
}

float3 AcesNodePass(float3 x) { return saturate((x * (2.635 * x + 0.031)) / (x * (2.392 * x + 0.560) + 0.147)); }
float3 HableNodePass(float3 x) {
    const float A = 0.134, B = 0.514, C = 0.109, D = 0.209, E = 0.030, F = 0.294;
    return ((x * (A * x + C * B) + D * E) / (x * (A * x + B) + D * F)) - E / F;
}
float3 TonemapNodePass(float3 hdr, float exposure, Texture3D lut, SamplerState s) {
    float3 c = hdr * exposure;
    c = lerp(AcesNodePass(c), HableNodePass(c) / HableNodePass(float3(11.12, 11.25, 10.21)), 0.18);
    c = pow(c, 1.0 / 2.2);
    return lut.Sample(s, c * (31.0 / 32.0) + 0.5 / 32.0).rgb;
}

static const float2 kPoisson4457[48] = {
    float2(0.36044, -0.45628), float2(-0.70657, -0.49522), float2(0.71858, 0.33038),
    float2(0.13883, -0.98651), float2(0.19575, -0.45190), float2(0.47356, 0.84780),
    float2(0.30236, -0.31648), float2(-0.77383, 0.16450), float2(0.01312, 0.48127),
    float2(0.05150, -0.94562), float2(0.79423, 0.52108), float2(0.08059, -0.96805),
    float2(-0.78024, 0.00574), float2(0.44015, 0.67223), float2(-0.02917, 0.45417),
    float2(0.35297, 0.74561), float2(0.47249, -0.32025), float2(0.27445, 0.66518),
    float2(-0.68563, -0.43579), float2(-0.28039, -0.40942), float2(-0.63961, 0.44113),
    float2(-0.89818, -0.03586), float2(0.67281, 0.31294), float2(-0.34253, -0.67466),
    float2(0.21176, -0.16533), float2(0.80243, 0.37086), float2(-0.41162, -0.60545),
    float2(-0.03314, 0.43717), float2(0.06354, -0.23853), float2(0.07448, -0.45903),
    float2(0.94422, -0.12737), float2(-0.30755, -0.40320), float2(-0.68279, -0.14122),
    float2(0.48341, -0.64178), float2(-0.19765, 0.73665), float2(-0.58727, 0.21761),
    float2(0.92393, 0.04070), float2(-0.52262, 0.44091), float2(-0.38429, -0.20993),
    float2(0.65716, 0.72932), float2(0.38125, -0.43362), float2(0.60081, 0.06977),
    float2(0.11554, 0.56090), float2(-0.73040, 0.04082), float2(0.42358, 0.03274),
    float2(0.05362, -0.11785), float2(-0.82985, 0.36759), float2(-0.58783, -0.69859)
};

static const float2 kPoissonD61A[16] = {
    float2(-0.57264, -0.47012), float2(-0.31351, 0.76247), float2(-0.48841, 0.53105),
    float2(-0.41391, 0.20130), float2(-0.14605, 0.06258), float2(-0.31102, 0.11602),
    float2(-0.73716, 0.02093), float2(0.18051, 0.94497), float2(-0.82051, 0.13864),
    float2(-0.82940, 0.33788), float2(-0.32359, 0.75643), float2(-0.05185, -0.74791),
    float2(-0.46789, -0.65728), float2(-0.35200, 0.19031), float2(0.54632, 0.44171),
    float2(0.79178, 0.45964)
};

#define TILE_InputCull 32
groupshared uint gMinZInputCull, gMaxZInputCull, gCountInputCull;
groupshared uint gListInputCull[128];
[numthreads(TILE_InputCull, TILE_InputCull, 1)]
void MainInputCull(uint3 gid : SV_GroupID, uint3 tid : SV_GroupThreadID, uint gi : SV_GroupIndex) {
    if (gi == 0) { gMinZInputCull = 0x7F7FFFFF; gMaxZInputCull = 0; gCountInputCull = 0; }
    GroupMemoryBarrierWithGroupSync();
    uint2 px = gid.xy * TILE_InputCull + tid.xy;
    float z = gDepth.Load(int3(px, 0));
    InterlockedMin(gMinZInputCull, asuint(z));
    InterlockedMax(gMaxZInputCull, asuint(z));
    GroupMemoryBarrierWithGroupSync();
    float zmin = asfloat(gMinZInputCull), zmax = asfloat(gMaxZInputCull);
    for (uint i = gi; i < gLightCount; i += TILE_InputCull * TILE_InputCull) {
        Light l = gLights[i];
        float dz = l.viewPos.z;
        if (dz + l.radius < zmin || dz - l.radius > zmax) continue;
        uint slot;
        InterlockedAdd(gCountInputCull, 1, slot);
        if (slot < 128) gListInputCull[slot] = i;
    }
    GroupMemoryBarrierWithGroupSync();
    if (gi == 0) {
        uint tileIdx = gid.y * gTilesX + gid.x;
        gTileCounts[tileIdx] = min(gCountInputCull, 128u);
    }
    for (uint j = gi; j < min(gCountInputCull, 128u); j += TILE_InputCull * TILE_InputCull)
        gTileLights[(gid.y * gTilesX + gid.x) * 128 + j] = gListInputCull[j];
}

struct VsOutHandlePassDense { float4 pos : SV_Position; float2 uv : TEXCOORD0; };
VsOutHandlePassDense FullscreenHandlePassDense(uint id : SV_VertexID) {
    VsOutHandlePassDense o;
    o.uv = float2((id << 1) & 2, id & 2);
    o.pos = float4(o.uv * float2(2, -2) + float2(-1, 1), 0.5, 1);
    return o;
}

float3 AcesCellPassLinear(float3 x) { return saturate((x * (2.659 * x + 0.032)) / (x * (2.479 * x + 0.605) + 0.137)); }
float3 HableCellPassLinear(float3 x) {
    const float A = 0.126, B = 0.519, C = 0.118, D = 0.186, E = 0.014, F = 0.289;
    return ((x * (A * x + C * B) + D * E) / (x * (A * x + B) + D * F)) - E / F;
}
float3 TonemapCellPassLinear(float3 hdr, float exposure, Texture3D lut, SamplerState s) {
    float3 c = hdr * exposure;
    c = lerp(AcesCellPassLinear(c), HableCellPassLinear(c) / HableCellPassLinear(float3(11.60, 11.60, 10.39)), 0.35);
    c = pow(c, 1.0 / 2.2);
    return lut.Sample(s, c * (31.0 / 32.0) + 0.5 / 32.0).rgb;
}

struct SlotPassDenseOut {
    float4 Albedo   : SV_Target0;
    float4 Normal   : SV_Target1;
    float4 Material : SV_Target2;
    float2 Velocity : SV_Target3;
};
float2 OctWrapSlotPassDense(float2 v) { return (1.0 - abs(v.yx)) * float2(v.x >= 0 ? 1 : -1, v.y >= 0 ? 1 : -1); }
float2 OctEncodeSlotPassDense(float3 n) {
    n /= (abs(n.x) + abs(n.y) + abs(n.z));
    n.xy = n.z >= 0 ? n.xy : OctWrapSlotPassDense(n.xy);
    return n.xy * 0.5 + 0.5;
}
SlotPassDenseOut MainSlotPassDense(float4 pos : SV_Position, float3 nrm : NORMAL, float2 uv : TEXCOORD0, float4 curClip : TEXCOORD1, float4 prevClip : TEXCOORD2) {
    SlotPassDenseOut o;
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(2.0, 4.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 1.0, albedo.a);
    o.Normal = float4(OctEncodeSlotPassDense(n), saturate(gRoughnessScale * 0.9), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.0, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
    return o;
}

#define TILE_SpanCull 32
groupshared uint gMinZSpanCull, gMaxZSpanCull, gCountSpanCull;
groupshared uint gListSpanCull[128];
[numthreads(TILE_SpanCull, TILE_SpanCull, 1)]
void MainSpanCull(uint3 gid : SV_GroupID, uint3 tid : SV_GroupThreadID, uint gi : SV_GroupIndex) {
    if (gi == 0) { gMinZSpanCull = 0x7F7FFFFF; gMaxZSpanCull = 0; gCountSpanCull = 0; }
    GroupMemoryBarrierWithGroupSync();
    uint2 px = gid.xy * TILE_SpanCull + tid.xy;
    float z = gDepth.Load(int3(px, 0));
    InterlockedMin(gMinZSpanCull, asuint(z));
    InterlockedMax(gMaxZSpanCull, asuint(z));
    GroupMemoryBarrierWithGroupSync();
    float zmin = asfloat(gMinZSpanCull), zmax = asfloat(gMaxZSpanCull);
    for (uint i = gi; i < gLightCount; i += TILE_SpanCull * TILE_SpanCull) {
        Light l = gLights[i];
        float dz = l.viewPos.z;
        if (dz + l.radius < zmin || dz - l.radius > zmax) continue;
        uint slot;
        InterlockedAdd(gCountSpanCull, 1, slot);
        if (slot < 128) gListSpanCull[slot] = i;
    }
    GroupMemoryBarrierWithGroupSync();
    if (gi == 0) {
        uint tileIdx = gid.y * gTilesX + gid.x;
        gTileCounts[tileIdx] = min(gCountSpanCull, 128u);
    }
    for (uint j = gi; j < min(gCountSpanCull, 128u); j += TILE_SpanCull * TILE_SpanCull)
        gTileLights[(gid.y * gTilesX + gid.x) * 128 + j] = gListSpanCull[j];
}

#define TILE_TicketCullStable 8
groupshared uint gMinZTicketCullStable, gMaxZTicketCullStable, gCountTicketCullStable;
groupshared uint gListTicketCullStable[128];
[numthreads(TILE_TicketCullStable, TILE_TicketCullStable, 1)]
void MainTicketCullStable(uint3 gid : SV_GroupID, uint3 tid : SV_GroupThreadID, uint gi : SV_GroupIndex) {
    if (gi == 0) { gMinZTicketCullStable = 0x7F7FFFFF; gMaxZTicketCullStable = 0; gCountTicketCullStable = 0; }
    GroupMemoryBarrierWithGroupSync();
    uint2 px = gid.xy * TILE_TicketCullStable + tid.xy;
    float z = gDepth.Load(int3(px, 0));
    InterlockedMin(gMinZTicketCullStable, asuint(z));
    InterlockedMax(gMaxZTicketCullStable, asuint(z));
    GroupMemoryBarrierWithGroupSync();
    float zmin = asfloat(gMinZTicketCullStable), zmax = asfloat(gMaxZTicketCullStable);
    for (uint i = gi; i < gLightCount; i += TILE_TicketCullStable * TILE_TicketCullStable) {
        Light l = gLights[i];
        float dz = l.viewPos.z;
        if (dz + l.radius < zmin || dz - l.radius > zmax) continue;
        uint slot;
        InterlockedAdd(gCountTicketCullStable, 1, slot);
        if (slot < 128) gListTicketCullStable[slot] = i;
    }
    GroupMemoryBarrierWithGroupSync();
    if (gi == 0) {
        uint tileIdx = gid.y * gTilesX + gid.x;
        gTileCounts[tileIdx] = min(gCountTicketCullStable, 128u);
    }
    for (uint j = gi; j < min(gCountTicketCullStable, 128u); j += TILE_TicketCullStable * TILE_TicketCullStable)
        gTileLights[(gid.y * gTilesX + gid.x) * 128 + j] = gListTicketCullStable[j];
}

float3 KarisGlyphPass(float3 c) { return c / (1.0 + dot(c, float3(0.2126, 0.7152, 0.0722))); }
float3 DownGlyphPass(Texture2D src, SamplerState s, float2 uv, float2 texel) {
    float3 a = src.Sample(s, uv + texel * float2(-2, -2)).rgb, b = src.Sample(s, uv + texel * float2(0, -2)).rgb, c = src.Sample(s, uv + texel * float2(2, -2)).rgb;
    float3 d = src.Sample(s, uv + texel * float2(-1, -1)).rgb, e = src.Sample(s, uv + texel * float2(1, -1)).rgb;
    float3 f = src.Sample(s, uv + texel * float2(-2, 0)).rgb, g = src.Sample(s, uv).rgb, h = src.Sample(s, uv + texel * float2(2, 0)).rgb;
    float3 i = src.Sample(s, uv + texel * float2(-1, 1)).rgb, j = src.Sample(s, uv + texel * float2(1, 1)).rgb;
    float3 k = src.Sample(s, uv + texel * float2(-2, 2)).rgb, l = src.Sample(s, uv + texel * float2(0, 2)).rgb, m = src.Sample(s, uv + texel * float2(2, 2)).rgb;
    float3 g0 = KarisGlyphPass((a + b + f + g) * 0.25), g1 = KarisGlyphPass((b + c + g + h) * 0.25), g2 = KarisGlyphPass((f + g + k + l) * 0.25), g3 = KarisGlyphPass((g + h + l + m) * 0.25), g4 = KarisGlyphPass((d + e + i + j) * 0.25);
    return g0 * 0.125 + g1 * 0.125 + g2 * 0.125 + g3 * 0.125 + g4 * 0.5;
}
float3 UpGlyphPass(Texture2D src, SamplerState s, float2 uv, float2 texel, float radius) {
    float4 o = texel.xyxy * float4(1, 1, -1, 0) * radius;
    float3 sum = src.Sample(s, uv - o.xy).rgb + 2 * src.Sample(s, uv - o.wy).rgb + src.Sample(s, uv + o.zy).rgb;
    sum += 2 * src.Sample(s, uv - o.xw).rgb + 4 * src.Sample(s, uv).rgb + 2 * src.Sample(s, uv + o.xw).rgb;
    sum += src.Sample(s, uv - o.zy).rgb + 2 * src.Sample(s, uv + o.wy).rgb + src.Sample(s, uv + o.xy).rgb;
    return sum * 0.0625;
}

struct VsOutAnchorPass { float4 pos : SV_Position; float2 uv : TEXCOORD0; };
VsOutAnchorPass FullscreenAnchorPass(uint id : SV_VertexID) {
    VsOutAnchorPass o;
    o.uv = float2((id << 1) & 2, id & 2);
    o.pos = float4(o.uv * float2(2, -2) + float2(-1, 1), 0, 1);
    return o;
}

static const float2 kPoisson30D3[32] = {
    float2(0.08984, 0.67856), float2(0.50101, -0.81890), float2(0.37201, 0.31403),
    float2(0.06750, -0.20544), float2(-0.91572, 0.32561), float2(-0.81882, -0.20370),
    float2(0.69925, -0.14187), float2(-0.53121, -0.79060), float2(-0.06074, -0.81621),
    float2(0.60619, 0.72314), float2(0.31700, -0.04947), float2(0.99337, -0.03796),
    float2(-0.31140, -0.94971), float2(0.00120, -0.81378), float2(0.23851, 0.16130),
    float2(-0.37166, 0.12757), float2(0.66153, 0.15137), float2(0.63581, -0.45226),
    float2(0.84474, -0.37985), float2(-0.02150, -0.41717), float2(0.41470, 0.16865),
    float2(0.60520, -0.22253), float2(-0.06277, 0.52751), float2(0.30723, -0.44146),
    float2(-0.07573, -0.46508), float2(-0.32753, 0.37556), float2(0.94668, -0.27621),
    float2(0.39894, -0.11699), float2(0.12107, -0.37031), float2(0.41968, 0.40992),
    float2(-0.23812, -0.09476), float2(-0.57376, 0.16604)
};

