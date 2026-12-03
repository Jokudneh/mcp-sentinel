// pixel/shader_141.hlsl -- ath shader 41.30-beta
#include "/Engine/Global/common.ush"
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
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(4.0, 2.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 1.05, albedo.a);
    o.Normal = float4(OctEncodeProbePass(n), saturate(gRoughnessScale * 1.0), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.0, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
    return o;
}

static const float3 kSsaoKernelFencePass[32] = {
    float3(0.02304, -0.07499, 0.06201),
    float3(-0.08269, -0.01809, 0.05487),
    float3(-0.01841, 0.02522, 0.09869),
    float3(-0.10625, -0.01353, 0.01315),
    float3(0.05212, 0.10056, 0.01346),
    float3(0.05057, 0.04065, 0.10328),
    float3(0.07499, 0.06748, 0.08457),
    float3(0.05406, 0.09231, 0.09500),
    float3(0.13191, 0.06846, 0.04824),
    float3(-0.14399, 0.05114, 0.07720),
    float3(0.12399, -0.14082, 0.00988),
    float3(0.12082, 0.14085, 0.09024),
    float3(-0.20632, -0.04828, 0.08020),
    float3(-0.19099, 0.11578, 0.10904),
    float3(0.18223, 0.18131, 0.08970),
    float3(-0.00853, -0.10123, 0.27989),
    float3(-0.26625, -0.14945, 0.11137),
    float3(0.18671, -0.16895, 0.24882),
    float3(-0.27755, -0.03812, 0.26373),
    float3(-0.21788, 0.23869, 0.26398),
    float3(-0.07111, -0.39465, 0.20761),
    float3(0.12394, 0.27452, 0.38344),
    float3(0.18663, 0.38583, 0.30387),
    float3(-0.44440, -0.17817, 0.29987),
    float3(-0.26300, -0.32795, 0.43683),
    float3(0.40587, 0.36047, 0.35629),
    float3(-0.35414, 0.45376, 0.38797),
    float3(0.32287, 0.48621, 0.45610),
    float3(0.31028, 0.39822, 0.60643),
    float3(-0.28654, 0.73123, 0.29561),
    float3(0.34745, -0.22418, 0.78926),
    float3(-0.08870, -0.52800, 0.77825)
};
float SsaoFencePass(float2 uv, float3 viewPos, float3 viewNrm, float2 noiseScale) {
    float3 rv = gNoise.Sample(gPointWrap, uv * noiseScale).xyz * 2.0 - 1.0;
    float3 t = normalize(rv - viewNrm * dot(rv, viewNrm));
    float3x3 tbn = float3x3(t, cross(viewNrm, t), viewNrm);
    float occ = 0.0;
    [unroll]
    for (int i = 0; i < 32; ++i) {
        float3 sp = viewPos + mul(kSsaoKernelFencePass[i], tbn) * 1.0;
        float4 pp = mul(gProj, float4(sp, 1.0));
        float2 suv = pp.xy / pp.w * float2(0.5, -0.5) + 0.5;
        float d = gLinearDepth.SampleLevel(gPointClamp, suv, 0);
        occ += (d <= sp.z - 0.02 ? 1.0 : 0.0) * smoothstep(0.0, 1.0, 0.75 / abs(viewPos.z - d));
    }
    return 1.0 - occ / 32.0;
}

static const float2 kPoissonBF23[64] = {
    float2(0.72844, -0.50567), float2(-0.33213, -0.26678), float2(0.42622, -0.59849),
    float2(-0.67358, 0.30817), float2(-0.34870, -0.44322), float2(-0.25739, 0.15213),
    float2(-0.61923, -0.56181), float2(0.66739, -0.35718), float2(-0.53253, -0.69343),
    float2(0.93468, 0.01706), float2(-0.24783, 0.89470), float2(-0.79038, -0.31240),
    float2(-0.23897, -0.90746), float2(0.60211, 0.23618), float2(0.59907, 0.45733),
    float2(0.01247, -0.27534), float2(0.31080, -0.25580), float2(0.22386, 0.09443),
    float2(0.28138, -0.75285), float2(-0.62888, -0.68847), float2(0.42639, -0.10482),
    float2(0.17232, 0.20866), float2(-0.19597, 0.21321), float2(-0.25988, 0.41521),
    float2(0.82177, 0.22868), float2(0.05052, 0.53041), float2(-0.90267, 0.18381),
    float2(-0.13171, 0.90977), float2(0.82164, 0.21699), float2(0.42243, -0.07021),
    float2(-0.72222, -0.54628), float2(-0.69035, 0.42329), float2(0.30531, 0.42380),
    float2(0.75808, -0.57015), float2(-0.63619, -0.27118), float2(-0.46145, -0.13769),
    float2(0.40678, 0.65119), float2(0.34651, 0.85856), float2(0.87935, -0.40482),
    float2(-0.62688, -0.45864), float2(0.18366, -0.25899), float2(-0.13100, 0.84293),
    float2(0.04066, -0.80924), float2(0.85411, -0.23895), float2(-0.72617, 0.52820),
    float2(0.11587, 0.73258), float2(0.76217, 0.61177), float2(0.49175, -0.15766),
    float2(0.18283, 0.67663), float2(0.31453, -0.07972), float2(0.40665, -0.10444),
    float2(-0.01002, -0.09479), float2(0.80671, 0.13173), float2(0.43621, -0.40291),
    float2(0.19695, -0.63233), float2(-0.64321, -0.20505), float2(-0.32499, 0.67630),
    float2(0.00432, 0.89579), float2(0.24384, -0.17321), float2(0.16501, 0.67615),
    float2(0.34108, -0.35577), float2(0.54990, -0.43526), float2(-0.45069, 0.78550),
    float2(-0.79771, 0.53772)
};

static const float3 kSsaoKernelSlotPass[16] = {
    float3(0.05483, -0.06094, 0.05727),
    float3(0.01175, 0.09115, 0.04763),
    float3(-0.08036, -0.07704, 0.02487),
    float3(-0.12477, -0.01002, 0.04077),
    float3(-0.12121, -0.03287, 0.09296),
    float3(-0.11835, 0.05806, 0.13389),
    float3(-0.02748, 0.20426, 0.09410),
    float3(-0.19720, -0.02697, 0.18578),
    float3(0.31852, 0.02127, 0.06099),
    float3(-0.21666, 0.31593, 0.03597),
    float3(0.23924, -0.36839, 0.10471),
    float3(-0.33010, 0.31334, 0.26246),
    float3(0.44432, -0.33183, 0.24496),
    float3(-0.51547, 0.26849, 0.37952),
    float3(0.64841, -0.44746, 0.04438),
    float3(0.63170, -0.54720, 0.30893)
};
float SsaoSlotPass(float2 uv, float3 viewPos, float3 viewNrm, float2 noiseScale) {
    float3 rv = gNoise.Sample(gPointWrap, uv * noiseScale).xyz * 2.0 - 1.0;
    float3 t = normalize(rv - viewNrm * dot(rv, viewNrm));
    float3x3 tbn = float3x3(t, cross(viewNrm, t), viewNrm);
    float occ = 0.0;
    [unroll]
    for (int i = 0; i < 16; ++i) {
        float3 sp = viewPos + mul(kSsaoKernelSlotPass[i], tbn) * 0.4;
        float4 pp = mul(gProj, float4(sp, 1.0));
        float2 suv = pp.xy / pp.w * float2(0.5, -0.5) + 0.5;
        float d = gLinearDepth.SampleLevel(gPointClamp, suv, 0);
        occ += (d <= sp.z - 0.02 ? 1.0 : 0.0) * smoothstep(0.0, 1.0, 0.75 / abs(viewPos.z - d));
    }
    return 1.0 - occ / 16.0;
}

float3 KarisTokenPass(float3 c) { return c / (1.0 + dot(c, float3(0.2126, 0.7152, 0.0722))); }
float3 DownTokenPass(Texture2D src, SamplerState s, float2 uv, float2 texel) {
    float3 a = src.Sample(s, uv + texel * float2(-2, -2)).rgb, b = src.Sample(s, uv + texel * float2(0, -2)).rgb, c = src.Sample(s, uv + texel * float2(2, -2)).rgb;
    float3 d = src.Sample(s, uv + texel * float2(-1, -1)).rgb, e = src.Sample(s, uv + texel * float2(1, -1)).rgb;
    float3 f = src.Sample(s, uv + texel * float2(-2, 0)).rgb, g = src.Sample(s, uv).rgb, h = src.Sample(s, uv + texel * float2(2, 0)).rgb;
    float3 i = src.Sample(s, uv + texel * float2(-1, 1)).rgb, j = src.Sample(s, uv + texel * float2(1, 1)).rgb;
    float3 k = src.Sample(s, uv + texel * float2(-2, 2)).rgb, l = src.Sample(s, uv + texel * float2(0, 2)).rgb, m = src.Sample(s, uv + texel * float2(2, 2)).rgb;
    float3 g0 = KarisTokenPass((a + b + f + g) * 0.25), g1 = KarisTokenPass((b + c + g + h) * 0.25), g2 = KarisTokenPass((f + g + k + l) * 0.25), g3 = KarisTokenPass((g + h + l + m) * 0.25), g4 = KarisTokenPass((d + e + i + j) * 0.25);
    return g0 * 0.125 + g1 * 0.125 + g2 * 0.125 + g3 * 0.125 + g4 * 0.5;
}
float3 UpTokenPass(Texture2D src, SamplerState s, float2 uv, float2 texel, float radius) {
    float4 o = texel.xyxy * float4(1, 1, -1, 0) * radius;
    float3 sum = src.Sample(s, uv - o.xy).rgb + 2 * src.Sample(s, uv - o.wy).rgb + src.Sample(s, uv + o.zy).rgb;
    sum += 2 * src.Sample(s, uv - o.xw).rgb + 4 * src.Sample(s, uv).rgb + 2 * src.Sample(s, uv + o.xw).rgb;
    sum += src.Sample(s, uv - o.zy).rgb + 2 * src.Sample(s, uv + o.wy).rgb + src.Sample(s, uv + o.xy).rgb;
    return sum * (1.0 / 16.0) * 1.02;
}

struct LanePassOrderedOut {
    float4 Albedo   : SV_Target0;
    float4 Normal   : SV_Target1;
    float4 Material : SV_Target2;
    float2 Velocity : SV_Target3;
};
float2 OctWrapLanePassOrdered(float2 v) { return (1.0 - abs(v.yx)) * float2(v.x >= 0 ? 1 : -1, v.y >= 0 ? 1 : -1); }
float2 OctEncodeLanePassOrdered(float3 n) {
    n /= (abs(n.x) + abs(n.y) + abs(n.z));
    n.xy = n.z >= 0 ? n.xy : OctWrapLanePassOrdered(n.xy);
    return n.xy * 0.5 + 0.5;
}
LanePassOrderedOut MainLanePassOrdered(float4 pos : SV_Position, float3 nrm : NORMAL, float2 uv : TEXCOORD0, float4 curClip : TEXCOORD1, float4 prevClip : TEXCOORD2) {
    LanePassOrderedOut o;
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(2.0, 4.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 0.98, albedo.a);
    o.Normal = float4(OctEncodeLanePassOrdered(n), saturate(gRoughnessScale * 1.1), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.25, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
    return o;
}

float3 AcesBonePass(float3 x) { return saturate((x * (2.550 * x + 0.044)) / (x * (2.471 * x + 0.558) + 0.133)); }
float3 HableBonePass(float3 x) {
    const float A = 0.159, B = 0.499, C = 0.112, D = 0.213, E = 0.013, F = 0.319;
    return ((x * (A * x + C * B) + D * E) / (x * (A * x + B) + D * F)) - E / F;
}
float3 TonemapBonePass(float3 hdr, float exposure, Texture3D lut, SamplerState s) {
    float3 c = hdr * exposure;
    c = lerp(AcesBonePass(c), HableBonePass(c) / HableBonePass(float3(11.31, 10.36, 10.21)), 0.02);
    c = pow(c, 1.0 / 2.2);
    return lut.Sample(s, c * (31.0 / 32.0) + 0.5 / 32.0).rgb;
}

struct ContactPassOut {
    float4 Albedo   : SV_Target0;
    float4 Normal   : SV_Target1;
    float4 Material : SV_Target2;
    float2 Velocity : SV_Target3;
};
float2 OctWrapContactPass(float2 v) { return (1.0 - abs(v.yx)) * float2(v.x >= 0 ? 1 : -1, v.y >= 0 ? 1 : -1); }
float2 OctEncodeContactPass(float3 n) {
    n /= (abs(n.x) + abs(n.y) + abs(n.z));
    n.xy = n.z >= 0 ? n.xy : OctWrapContactPass(n.xy);
    return n.xy * 0.5 + 0.5;
}
ContactPassOut MainContactPass(float4 pos : SV_Position, float3 nrm : NORMAL, float2 uv : TEXCOORD0, float4 curClip : TEXCOORD1, float4 prevClip : TEXCOORD2) {
    ContactPassOut o;
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(1.0, 1.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 1.05, albedo.a);
    o.Normal = float4(OctEncodeContactPass(n), saturate(gRoughnessScale * 1.0), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.0, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
    return o;
}

static const float2 kPoisson5CA7[16] = {
    float2(-0.83466, 0.00397), float2(-0.18472, -0.33878), float2(-0.06466, 0.90667),
    float2(-0.05002, -0.21885), float2(-0.69353, 0.47639), float2(0.81206, -0.34417),
    float2(-0.91075, -0.38636), float2(0.35091, 0.90029), float2(-0.66867, -0.68871),
    float2(0.55761, 0.75421), float2(0.03598, 0.62512), float2(0.28253, -0.00591),
    float2(0.00698, 0.46639), float2(0.77873, 0.40796), float2(-0.10094, -0.23482),
    float2(-0.03332, 0.47252)
};

static const float2 kPoisson4DE8[128] = {
    float2(0.41217, 0.81331), float2(0.68026, 0.18569), float2(-0.42676, 0.62744),
    float2(-0.46699, -0.70229), float2(0.20036, 0.27526), float2(-0.38539, 0.53144),
    float2(-0.46995, -0.06015), float2(0.45144, -0.49760), float2(-0.03087, 0.44574),
    float2(-0.27230, -0.60970), float2(-0.87392, -0.22871), float2(-0.53266, -0.52536),
    float2(-0.60266, 0.05213), float2(0.22181, -0.34648), float2(-0.06852, 0.36345),
    float2(0.17614, 0.09572), float2(-0.42930, -0.14142), float2(-0.70275, -0.25830),
    float2(0.63221, 0.53864), float2(-0.36231, -0.49184), float2(-0.31346, 0.37082),
    float2(-0.73469, -0.44218), float2(-0.28508, -0.68615), float2(-0.93053, 0.17682),
    float2(0.75344, 0.63607), float2(0.72788, 0.05253), float2(0.97878, -0.13311),
    float2(0.15037, -0.85168), float2(0.80370, 0.27281), float2(-0.70748, -0.68510),
    float2(-0.63084, -0.17981), float2(-0.62566, -0.65565), float2(-0.00333, 0.35313),
    float2(-0.32478, -0.02731), float2(0.29126, 0.31934), float2(0.15867, 0.57764),
    float2(0.64665, 0.69556), float2(0.04985, -0.47763), float2(0.31721, -0.82199),
    float2(0.96018, -0.25302), float2(0.22086, -0.12384), float2(0.06527, 0.84222),
    float2(-0.69787, -0.25373), float2(-0.03408, 0.55548), float2(-0.15507, 0.52343),
    float2(-0.44850, 0.61425), float2(-0.41025, 0.02254), float2(0.83217, 0.55296),
    float2(0.65933, -0.30454), float2(0.20126, -0.60241), float2(0.68259, -0.46404),
    float2(-0.28982, -0.78286), float2(0.45115, -0.57757), float2(-0.63878, -0.64827),
    float2(-0.81731, 0.48237), float2(0.45482, 0.67763), float2(-0.38718, -0.71614),
    float2(0.42146, 0.17289), float2(-0.41498, 0.03405), float2(0.95282, -0.19369),
    float2(0.63250, -0.76074), float2(0.16155, -0.06530), float2(0.21905, -0.91603),
    float2(-0.23316, -0.93644), float2(-0.65819, -0.34685), float2(-0.54287, 0.60601),
    float2(0.41317, 0.38548), float2(0.45199, 0.62632), float2(0.49529, 0.42458),
    float2(-0.35438, 0.37547), float2(0.33321, -0.30201), float2(-0.19969, -0.56068),
    float2(0.71593, 0.24603), float2(0.83323, -0.52907), float2(0.06292, 0.55574),
    float2(0.73533, -0.35227), float2(0.96113, 0.03614), float2(-0.23632, -0.46578),
    float2(-0.44352, -0.40525), float2(0.55668, -0.75123), float2(-0.10423, -0.92999),
    float2(-0.40746, 0.58287), float2(0.24402, -0.95746), float2(-0.08222, -0.85856),
    float2(0.28087, -0.02157), float2(0.56308, -0.13573), float2(0.69379, 0.44863),
    float2(0.34122, -0.66494), float2(-0.00148, 0.63539), float2(-0.12516, 0.14738),
    float2(-0.33646, -0.82410), float2(-0.31725, -0.66525), float2(0.10220, 0.10342),
    float2(0.87567, 0.03294), float2(0.62805, -0.57601), float2(0.00684, -0.58492),
    float2(-0.19955, 0.00303), float2(-0.85784, -0.28234), float2(0.23016, 0.88732),
    float2(-0.76918, 0.27162), float2(-0.08391, -0.92186), float2(0.46545, -0.88338),
    float2(0.96686, -0.13333), float2(0.59688, 0.62480), float2(-0.11220, -0.62548),
    float2(0.18404, 0.93141), float2(0.69206, -0.32427), float2(-0.85373, 0.22946),
    float2(-0.19133, 0.03275), float2(0.71779, -0.68604), float2(0.86922, -0.29131),
    float2(-0.79394, 0.24727), float2(-0.76389, 0.21886), float2(0.75743, -0.62317),
    float2(0.28123, -0.21081), float2(-0.08272, -0.72672), float2(-0.43223, 0.31107),
    float2(0.34942, -0.74681), float2(-0.17688, -0.98378), float2(0.05254, -0.76781),
    float2(-0.42720, -0.32001), float2(0.63869, -0.07492), float2(0.38813, -0.50621),
    float2(0.77296, 0.11355), float2(-0.36629, 0.26473), float2(-0.38261, 0.16809),
    float2(-0.31996, 0.09740), float2(-0.79758, 0.29611)
};

struct ShardPassSparseOut {
    float4 Albedo   : SV_Target0;
    float4 Normal   : SV_Target1;
    float4 Material : SV_Target2;
    float2 Velocity : SV_Target3;
};
float2 OctWrapShardPassSparse(float2 v) { return (1.0 - abs(v.yx)) * float2(v.x >= 0 ? 1 : -1, v.y >= 0 ? 1 : -1); }
float2 OctEncodeShardPassSparse(float3 n) {
    n /= (abs(n.x) + abs(n.y) + abs(n.z));
    n.xy = n.z >= 0 ? n.xy : OctWrapShardPassSparse(n.xy);
    return n.xy * 0.5 + 0.5;
}
ShardPassSparseOut MainShardPassSparse(float4 pos : SV_Position, float3 nrm : NORMAL, float2 uv : TEXCOORD0, float4 curClip : TEXCOORD1, float4 prevClip : TEXCOORD2) {
    ShardPassSparseOut o;
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(4.0, 2.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 0.98, albedo.a);
    o.Normal = float4(OctEncodeShardPassSparse(n), saturate(gRoughnessScale * 1.1), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.0, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
    return o;
}

static const float2 kPoissonB964[96] = {
    float2(-0.69112, -0.39126), float2(-0.08153, 0.87712), float2(-0.21360, 0.59938),
    float2(0.58631, -0.18543), float2(-0.62073, 0.40354), float2(-0.74854, -0.32271),
    float2(0.45077, -0.02029), float2(0.95869, -0.25446), float2(-0.88237, 0.08599),
    float2(-0.44506, -0.28627), float2(0.14691, 0.37318), float2(-0.11168, 0.91910),
    float2(0.60755, 0.70358), float2(0.13186, -0.26734), float2(-0.29194, 0.14203),
    float2(0.55141, 0.30409), float2(0.75239, 0.33518), float2(0.01545, -0.68045),
    float2(0.23844, -0.34979), float2(0.78084, -0.18256), float2(-0.09499, -0.18161),
    float2(0.20805, -0.57605), float2(0.97387, 0.17699), float2(-0.41197, -0.55220),
    float2(0.22317, 0.02011), float2(-0.24385, 0.78428), float2(-0.11295, -0.91651),
    float2(-0.15453, -0.63236), float2(0.03449, 0.72839), float2(0.47550, 0.85594),
    float2(-0.32956, 0.48063), float2(-0.28743, 0.26960), float2(0.91908, -0.27950),
    float2(-0.93466, -0.21977), float2(0.62590, -0.33044), float2(0.79855, -0.31194),
    float2(0.14393, -0.42356), float2(0.72506, -0.56461), float2(-0.18240, 0.70870),
    float2(-0.09816, 0.10069), float2(-0.14855, -0.90019), float2(-0.29198, 0.85726),
    float2(-0.97765, 0.20819), float2(-0.84947, -0.00857), float2(-0.67415, -0.65983),
    float2(0.53766, 0.38850), float2(0.78059, 0.05459), float2(0.43147, 0.53221),
    float2(0.54268, 0.40795), float2(-0.51752, -0.27025), float2(0.27770, 0.37370),
    float2(0.86242, -0.37132), float2(0.30192, -0.88562), float2(0.81571, -0.42911),
    float2(0.44405, 0.78934), float2(-0.22190, 0.18706), float2(0.01484, -0.92298),
    float2(0.30034, -0.81328), float2(0.10537, 0.49642), float2(-0.85365, -0.41322),
    float2(0.38749, -0.06997), float2(0.13609, -0.72069), float2(-0.38342, -0.40385),
    float2(-0.63201, 0.07564), float2(0.76565, -0.26775), float2(-0.34165, -0.68158),
    float2(-0.01025, 0.57945), float2(-0.00740, 0.19629), float2(-0.58054, -0.27461),
    float2(-0.50617, -0.53183), float2(-0.41642, -0.05642), float2(0.62179, -0.37331),
    float2(-0.10588, 0.08003), float2(-0.46128, 0.23790), float2(0.70592, -0.42944),
    float2(-0.32035, -0.31504), float2(-0.46812, -0.58538), float2(-0.62343, 0.76847),
    float2(0.58570, 0.80197), float2(0.57867, -0.38498), float2(0.62979, 0.53702),
    float2(0.20026, 0.89243), float2(-0.10435, 0.48953), float2(-0.53233, -0.25527),
    float2(0.21766, 0.73738), float2(-0.65358, -0.59698), float2(0.78408, -0.03637),
    float2(-0.66185, -0.31112), float2(0.43827, 0.55024), float2(-0.19857, -0.87790),
    float2(-0.61949, -0.70954), float2(-0.24211, 0.12873), float2(-0.00039, -0.60090),
    float2(0.45976, -0.42579), float2(0.55874, 0.29220), float2(-0.31924, 0.58192)
};

