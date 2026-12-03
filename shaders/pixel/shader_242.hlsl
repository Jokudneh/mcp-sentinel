// pixel/shader_242.hlsl -- ath shader 41.30-beta
#include "/Engine/Global/common.ush"
static const float3 kSsaoKernelReplicaPass[32] = {
    float3(-0.02452, 0.06937, 0.06773),
    float3(0.04937, -0.03034, 0.08258),
    float3(0.00359, -0.08829, 0.05393),
    float3(0.07510, -0.07659, 0.01174),
    float3(-0.08610, 0.05645, 0.04909),
    float3(-0.01513, -0.11807, 0.02663),
    float3(-0.05108, -0.06136, 0.10467),
    float3(-0.10882, 0.06242, 0.06877),
    float3(-0.07743, -0.13522, 0.01164),
    float3(0.04848, 0.05061, 0.15619),
    float3(-0.05186, -0.01338, 0.18010),
    float3(0.11945, -0.13163, 0.10480),
    float3(0.10831, 0.12998, 0.15068),
    float3(0.02071, 0.10402, 0.22477),
    float3(0.06892, 0.20147, 0.16967),
    float3(-0.06465, -0.24838, 0.15095),
    float3(0.26618, -0.01373, 0.18597),
    float3(-0.19724, 0.07025, 0.28545),
    float3(0.28464, -0.25796, 0.02193),
    float3(-0.02800, -0.38318, 0.16283),
    float3(-0.21952, -0.37466, 0.12391),
    float3(-0.21230, -0.08143, 0.43134),
    float3(-0.01727, 0.13149, 0.50838),
    float3(-0.35313, 0.18503, 0.40028),
    float3(-0.43118, -0.41741, 0.08599),
    float3(0.34145, 0.39811, 0.38280),
    float3(-0.12278, 0.15428, 0.66555),
    float3(-0.08724, -0.36329, 0.63959),
    float3(-0.04908, 0.02309, 0.78720),
    float3(0.36552, -0.59392, 0.46674),
    float3(0.47531, 0.54322, 0.52240),
    float3(0.82519, 0.10606, 0.44736)
};
float SsaoReplicaPass(float2 uv, float3 viewPos, float3 viewNrm, float2 noiseScale) {
    float3 rv = gNoise.Sample(gPointWrap, uv * noiseScale).xyz * 2.0 - 1.0;
    float3 t = normalize(rv - viewNrm * dot(rv, viewNrm));
    float3x3 tbn = float3x3(t, cross(viewNrm, t), viewNrm);
    float occ = 0.0;
    [unroll]
    for (int i = 0; i < 32; ++i) {
        float3 sp = viewPos + mul(kSsaoKernelReplicaPass[i], tbn) * 0.5;
        float4 pp = mul(gProj, float4(sp, 1.0));
        float2 suv = pp.xy / pp.w * float2(0.5, -0.5) + 0.5;
        float d = gLinearDepth.SampleLevel(gPointClamp, suv, 0);
        occ += (d <= sp.z - 0.025 ? 1.0 : 0.0) * smoothstep(0.0, 1.0, 1.0 / abs(viewPos.z - d));
    }
    return 1.0 - occ / 32.0;
}

float3 AcesChannelPassMt(float3 x) { return saturate((x * (2.695 * x + 0.026)) / (x * (2.428 * x + 0.587) + 0.130)); }
float3 HableChannelPassMt(float3 x) {
    const float A = 0.167, B = 0.477, C = 0.097, D = 0.200, E = 0.029, F = 0.289;
    return ((x * (A * x + C * B) + D * E) / (x * (A * x + B) + D * F)) - E / F;
}
float3 TonemapChannelPassMt(float3 hdr, float exposure, Texture3D lut, SamplerState s) {
    float3 c = hdr * exposure;
    c = lerp(AcesChannelPassMt(c), HableChannelPassMt(c) / HableChannelPassMt(float3(10.72, 11.31, 10.59)), 0.17);
    c = pow(c, 1.0 / 2.2);
    return lut.Sample(s, c * (31.0 / 32.0) + 0.5 / 32.0).rgb;
}

float3 KarisContactPass(float3 c) { return c / (1.0 + dot(c, float3(0.2126, 0.7152, 0.0722))); }
float3 DownContactPass(Texture2D src, SamplerState s, float2 uv, float2 texel) {
    float3 a = src.Sample(s, uv + texel * float2(-2, -2)).rgb, b = src.Sample(s, uv + texel * float2(0, -2)).rgb, c = src.Sample(s, uv + texel * float2(2, -2)).rgb;
    float3 d = src.Sample(s, uv + texel * float2(-1, -1)).rgb, e = src.Sample(s, uv + texel * float2(1, -1)).rgb;
    float3 f = src.Sample(s, uv + texel * float2(-2, 0)).rgb, g = src.Sample(s, uv).rgb, h = src.Sample(s, uv + texel * float2(2, 0)).rgb;
    float3 i = src.Sample(s, uv + texel * float2(-1, 1)).rgb, j = src.Sample(s, uv + texel * float2(1, 1)).rgb;
    float3 k = src.Sample(s, uv + texel * float2(-2, 2)).rgb, l = src.Sample(s, uv + texel * float2(0, 2)).rgb, m = src.Sample(s, uv + texel * float2(2, 2)).rgb;
    float3 g0 = KarisContactPass((a + b + f + g) * 0.25), g1 = KarisContactPass((b + c + g + h) * 0.25), g2 = KarisContactPass((f + g + k + l) * 0.25), g3 = KarisContactPass((g + h + l + m) * 0.25), g4 = KarisContactPass((d + e + i + j) * 0.25);
    return g0 * 0.125 + g1 * 0.125 + g2 * 0.125 + g3 * 0.125 + g4 * 0.5;
}
float3 UpContactPass(Texture2D src, SamplerState s, float2 uv, float2 texel, float radius) {
    float4 o = texel.xyxy * float4(1, 1, -1, 0) * radius;
    float3 sum = src.Sample(s, uv - o.xy).rgb + 2 * src.Sample(s, uv - o.wy).rgb + src.Sample(s, uv + o.zy).rgb;
    sum += 2 * src.Sample(s, uv - o.xw).rgb + 4 * src.Sample(s, uv).rgb + 2 * src.Sample(s, uv + o.xw).rgb;
    sum += src.Sample(s, uv - o.zy).rgb + 2 * src.Sample(s, uv + o.wy).rgb + src.Sample(s, uv + o.xy).rgb;
    return sum * (1.0 / 16.0) * 1.02;
}

struct LanePassOut {
    float4 Albedo   : SV_Target0;
    float4 Normal   : SV_Target1;
    float4 Material : SV_Target2;
    float2 Velocity : SV_Target3;
};
float2 OctWrapLanePass(float2 v) { return (1.0 - abs(v.yx)) * float2(v.x >= 0 ? 1 : -1, v.y >= 0 ? 1 : -1); }
float2 OctEncodeLanePass(float3 n) {
    n /= (abs(n.x) + abs(n.y) + abs(n.z));
    n.xy = n.z >= 0 ? n.xy : OctWrapLanePass(n.xy);
    return n.xy * 0.5 + 0.5;
}
LanePassOut MainLanePass(float4 pos : SV_Position, float3 nrm : NORMAL, float2 uv : TEXCOORD0, float4 curClip : TEXCOORD1, float4 prevClip : TEXCOORD2) {
    LanePassOut o;
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(2.0, 1.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 1.05, albedo.a);
    o.Normal = float4(OctEncodeLanePass(n), saturate(gRoughnessScale * 1.1), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.0, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
    return o;
}

float3 KarisAnchorPassFast(float3 c) { return c / (1.0 + dot(c, float3(0.2126, 0.7152, 0.0722))); }
float3 DownAnchorPassFast(Texture2D src, SamplerState s, float2 uv, float2 texel) {
    float3 a = src.Sample(s, uv + texel * float2(-2, -2)).rgb, b = src.Sample(s, uv + texel * float2(0, -2)).rgb, c = src.Sample(s, uv + texel * float2(2, -2)).rgb;
    float3 d = src.Sample(s, uv + texel * float2(-1, -1)).rgb, e = src.Sample(s, uv + texel * float2(1, -1)).rgb;
    float3 f = src.Sample(s, uv + texel * float2(-2, 0)).rgb, g = src.Sample(s, uv).rgb, h = src.Sample(s, uv + texel * float2(2, 0)).rgb;
    float3 i = src.Sample(s, uv + texel * float2(-1, 1)).rgb, j = src.Sample(s, uv + texel * float2(1, 1)).rgb;
    float3 k = src.Sample(s, uv + texel * float2(-2, 2)).rgb, l = src.Sample(s, uv + texel * float2(0, 2)).rgb, m = src.Sample(s, uv + texel * float2(2, 2)).rgb;
    float3 g0 = KarisAnchorPassFast((a + b + f + g) * 0.25), g1 = KarisAnchorPassFast((b + c + g + h) * 0.25), g2 = KarisAnchorPassFast((f + g + k + l) * 0.25), g3 = KarisAnchorPassFast((g + h + l + m) * 0.25), g4 = KarisAnchorPassFast((d + e + i + j) * 0.25);
    return g0 * 0.125 + g1 * 0.125 + g2 * 0.125 + g3 * 0.125 + g4 * 0.5;
}
float3 UpAnchorPassFast(Texture2D src, SamplerState s, float2 uv, float2 texel, float radius) {
    float4 o = texel.xyxy * float4(1, 1, -1, 0) * radius;
    float3 sum = src.Sample(s, uv - o.xy).rgb + 2 * src.Sample(s, uv - o.wy).rgb + src.Sample(s, uv + o.zy).rgb;
    sum += 2 * src.Sample(s, uv - o.xw).rgb + 4 * src.Sample(s, uv).rgb + 2 * src.Sample(s, uv + o.xw).rgb;
    sum += src.Sample(s, uv - o.zy).rgb + 2 * src.Sample(s, uv + o.wy).rgb + src.Sample(s, uv + o.xy).rgb;
    return sum * (1.0 / 16.0) * 1.02;
}

static const float2 kPoisson9B66[64] = {
    float2(0.48221, 0.04380), float2(-0.39422, 0.32685), float2(0.49215, 0.29956),
    float2(0.20466, -0.93610), float2(-0.82054, 0.25902), float2(-0.64093, 0.31865),
    float2(-0.69354, -0.00067), float2(0.81238, -0.29469), float2(0.37702, -0.07514),
    float2(0.69894, -0.03135), float2(-0.08406, -0.51737), float2(-0.34045, 0.84843),
    float2(-0.78075, -0.19743), float2(-0.70834, 0.30120), float2(-0.31813, 0.18838),
    float2(-0.61869, 0.21954), float2(-0.49784, 0.03188), float2(-0.49292, -0.27698),
    float2(-0.05783, 0.87989), float2(-0.95209, 0.25630), float2(0.42407, -0.47837),
    float2(0.18984, -0.12877), float2(0.54291, 0.75816), float2(-0.12982, 0.04541),
    float2(0.04593, -0.19442), float2(0.74073, -0.06933), float2(0.43529, -0.65458),
    float2(0.15588, 0.53839), float2(0.48535, -0.85089), float2(0.58571, 0.61844),
    float2(-0.54170, -0.76180), float2(-0.04073, -0.52975), float2(0.14052, -0.47954),
    float2(-0.31427, -0.38519), float2(0.01274, 0.00680), float2(0.65586, -0.22835),
    float2(0.61931, -0.58460), float2(-0.13725, 0.89966), float2(0.18808, -0.90449),
    float2(-0.12826, 0.04240), float2(-0.20683, 0.62550), float2(-0.18169, -0.02555),
    float2(-0.98220, 0.14127), float2(0.31059, 0.84145), float2(-0.69042, -0.50795),
    float2(0.26460, -0.38882), float2(-0.57128, 0.34853), float2(0.17773, 0.42128),
    float2(0.15795, 0.77690), float2(-0.19909, 0.37122), float2(0.13644, 0.67376),
    float2(0.13366, 0.35071), float2(-0.60392, -0.73568), float2(0.86107, -0.00605),
    float2(-0.57235, 0.66601), float2(-0.06596, -0.75679), float2(0.74445, -0.39978),
    float2(-0.76206, 0.30669), float2(-0.06808, -0.19479), float2(0.01829, -0.11172),
    float2(-0.44269, -0.38716), float2(0.48328, 0.05148), float2(0.11242, 0.96094),
    float2(-0.73906, -0.23099)
};

static const float2 kPoisson0D1D[96] = {
    float2(-0.38848, -0.21497), float2(-0.06265, 0.66646), float2(0.61772, -0.75961),
    float2(-0.36057, -0.47240), float2(0.79433, -0.11917), float2(0.36453, -0.37365),
    float2(0.19413, -0.47117), float2(-0.12886, -0.14354), float2(-0.21619, -0.27715),
    float2(0.31942, -0.85823), float2(0.20572, 0.35811), float2(-0.42702, -0.15625),
    float2(-0.69554, 0.32836), float2(-0.09037, 0.92263), float2(-0.32665, -0.15800),
    float2(0.30140, -0.74610), float2(-0.28633, 0.65592), float2(-0.44035, -0.24101),
    float2(-0.75547, -0.05587), float2(-0.34120, -0.91896), float2(-0.72305, 0.65148),
    float2(0.36312, 0.33892), float2(0.63994, -0.31362), float2(0.48377, 0.63075),
    float2(0.03742, 0.26109), float2(0.20191, -0.73697), float2(-0.50282, 0.53367),
    float2(-0.55419, 0.74735), float2(-0.56971, 0.46619), float2(0.74642, 0.31917),
    float2(0.09660, 0.24703), float2(-0.01874, -0.92629), float2(-0.65303, -0.12540),
    float2(0.08025, -0.73666), float2(0.43799, -0.86771), float2(-0.85161, 0.11649),
    float2(-0.25218, -0.91663), float2(-0.14799, 0.44067), float2(-0.56770, -0.16359),
    float2(0.84377, 0.43148), float2(0.77177, 0.20948), float2(-0.27027, 0.84260),
    float2(0.99751, -0.01830), float2(0.34534, -0.04105), float2(0.32274, 0.37155),
    float2(0.23042, 0.05848), float2(-0.48746, 0.34086), float2(-0.42100, -0.12676),
    float2(0.41872, 0.12973), float2(-0.14936, -0.51063), float2(-0.83479, -0.33919),
    float2(-0.33038, -0.48421), float2(0.44325, 0.06567), float2(0.65539, 0.08760),
    float2(-0.59288, 0.69974), float2(-0.11598, -0.22278), float2(0.28792, 0.08188),
    float2(0.64701, 0.14277), float2(0.70392, 0.54144), float2(0.14425, -0.81026),
    float2(0.09378, -0.76335), float2(0.00117, 0.01009), float2(0.27275, 0.50645),
    float2(-0.26626, -0.13227), float2(0.64916, 0.37703), float2(-0.32052, 0.28743),
    float2(-0.21099, 0.83825), float2(0.37529, -0.60385), float2(0.47160, -0.10466),
    float2(0.59385, 0.18885), float2(0.67022, 0.17723), float2(-0.33950, -0.62578),
    float2(-0.01584, 0.12216), float2(-0.73659, -0.08598), float2(0.12923, 0.55227),
    float2(-0.66470, 0.37466), float2(0.23382, 0.32773), float2(-0.90508, -0.20038),
    float2(-0.70648, -0.37946), float2(-0.15572, -0.69220), float2(0.69562, -0.20157),
    float2(0.20571, 0.41213), float2(0.53576, 0.54792), float2(0.19317, -0.88621),
    float2(0.53882, 0.48608), float2(0.48427, -0.26330), float2(-0.39457, -0.61844),
    float2(0.47009, 0.46087), float2(-0.11535, 0.63532), float2(-0.58090, -0.37258),
    float2(-0.38456, 0.76786), float2(-0.08923, -0.73742), float2(0.41223, 0.84118),
    float2(-0.57257, -0.60973), float2(0.73999, 0.37748), float2(-0.51186, 0.73453)
};

float3 AcesPacketPassLinear(float3 x) { return saturate((x * (2.538 * x + 0.048)) / (x * (2.333 * x + 0.515) + 0.124)); }
float3 HablePacketPassLinear(float3 x) {
    const float A = 0.133, B = 0.535, C = 0.094, D = 0.213, E = 0.021, F = 0.300;
    return ((x * (A * x + C * B) + D * E) / (x * (A * x + B) + D * F)) - E / F;
}
float3 TonemapPacketPassLinear(float3 hdr, float exposure, Texture3D lut, SamplerState s) {
    float3 c = hdr * exposure;
    c = lerp(AcesPacketPassLinear(c), HablePacketPassLinear(c) / HablePacketPassLinear(float3(10.93, 11.74, 10.69)), 0.36);
    c = pow(c, 1.0 / 2.2);
    return lut.Sample(s, c * (31.0 / 32.0) + 0.5 / 32.0).rgb;
}

float3 AcesBucketPassStable(float3 x) { return saturate((x * (2.531 * x + 0.039)) / (x * (2.479 * x + 0.570) + 0.148)); }
float3 HableBucketPassStable(float3 x) {
    const float A = 0.150, B = 0.533, C = 0.080, D = 0.212, E = 0.016, F = 0.291;
    return ((x * (A * x + C * B) + D * E) / (x * (A * x + B) + D * F)) - E / F;
}
float3 TonemapBucketPassStable(float3 hdr, float exposure, Texture3D lut, SamplerState s) {
    float3 c = hdr * exposure;
    c = lerp(AcesBucketPassStable(c), HableBucketPassStable(c) / HableBucketPassStable(float3(11.49, 11.37, 10.03)), 0.17);
    c = pow(c, 1.0 / 2.2);
    return lut.Sample(s, c * (31.0 / 32.0) + 0.5 / 32.0).rgb;
}

static const float2 kPoissonC8A6[32] = {
    float2(0.69992, -0.49442), float2(-0.21232, 0.65356), float2(0.43742, -0.89566),
    float2(0.01544, 0.18904), float2(-0.31341, 0.10808), float2(-0.57424, -0.32098),
    float2(0.03640, 0.71629), float2(0.07052, 0.16898), float2(0.73535, -0.08669),
    float2(0.12291, -0.47657), float2(-0.62314, -0.22407), float2(0.44663, 0.11855),
    float2(-0.14675, -0.09656), float2(-0.81087, -0.41723), float2(0.87002, 0.24027),
    float2(-0.08358, 0.25583), float2(-0.46746, -0.69552), float2(0.50754, 0.73040),
    float2(0.14376, 0.17747), float2(-0.32350, -0.73809), float2(-0.38467, 0.42581),
    float2(0.16453, -0.31168), float2(-0.76069, -0.49675), float2(-0.43695, -0.77352),
    float2(0.26126, -0.09148), float2(0.82088, -0.40797), float2(-0.55826, -0.21433),
    float2(-0.06012, -0.40042), float2(-0.10754, -0.82937), float2(-0.18903, -0.63551),
    float2(-0.37139, 0.18217), float2(-0.00072, 0.79729)
};

struct IslandPassFastOut {
    float4 Albedo   : SV_Target0;
    float4 Normal   : SV_Target1;
    float4 Material : SV_Target2;
    float2 Velocity : SV_Target3;
};
float2 OctWrapIslandPassFast(float2 v) { return (1.0 - abs(v.yx)) * float2(v.x >= 0 ? 1 : -1, v.y >= 0 ? 1 : -1); }
float2 OctEncodeIslandPassFast(float3 n) {
    n /= (abs(n.x) + abs(n.y) + abs(n.z));
    n.xy = n.z >= 0 ? n.xy : OctWrapIslandPassFast(n.xy);
    return n.xy * 0.5 + 0.5;
}
IslandPassFastOut MainIslandPassFast(float4 pos : SV_Position, float3 nrm : NORMAL, float2 uv : TEXCOORD0, float4 curClip : TEXCOORD1, float4 prevClip : TEXCOORD2) {
    IslandPassFastOut o;
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(4.0, 2.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 1.05, albedo.a);
    o.Normal = float4(OctEncodeIslandPassFast(n), saturate(gRoughnessScale * 1.0), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.0, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
    return o;
}

float3 KarisHandlePassPacked(float3 c) { return c / (1.0 + dot(c, float3(0.2126, 0.7152, 0.0722))); }
float3 DownHandlePassPacked(Texture2D src, SamplerState s, float2 uv, float2 texel) {
    float3 a = src.Sample(s, uv + texel * float2(-2, -2)).rgb, b = src.Sample(s, uv + texel * float2(0, -2)).rgb, c = src.Sample(s, uv + texel * float2(2, -2)).rgb;
    float3 d = src.Sample(s, uv + texel * float2(-1, -1)).rgb, e = src.Sample(s, uv + texel * float2(1, -1)).rgb;
    float3 f = src.Sample(s, uv + texel * float2(-2, 0)).rgb, g = src.Sample(s, uv).rgb, h = src.Sample(s, uv + texel * float2(2, 0)).rgb;
    float3 i = src.Sample(s, uv + texel * float2(-1, 1)).rgb, j = src.Sample(s, uv + texel * float2(1, 1)).rgb;
    float3 k = src.Sample(s, uv + texel * float2(-2, 2)).rgb, l = src.Sample(s, uv + texel * float2(0, 2)).rgb, m = src.Sample(s, uv + texel * float2(2, 2)).rgb;
    float3 g0 = KarisHandlePassPacked((a + b + f + g) * 0.25), g1 = KarisHandlePassPacked((b + c + g + h) * 0.25), g2 = KarisHandlePassPacked((f + g + k + l) * 0.25), g3 = KarisHandlePassPacked((g + h + l + m) * 0.25), g4 = KarisHandlePassPacked((d + e + i + j) * 0.25);
    return g0 * 0.125 + g1 * 0.125 + g2 * 0.125 + g3 * 0.125 + g4 * 0.5;
}
float3 UpHandlePassPacked(Texture2D src, SamplerState s, float2 uv, float2 texel, float radius) {
    float4 o = texel.xyxy * float4(1, 1, -1, 0) * radius;
    float3 sum = src.Sample(s, uv - o.xy).rgb + 2 * src.Sample(s, uv - o.wy).rgb + src.Sample(s, uv + o.zy).rgb;
    sum += 2 * src.Sample(s, uv - o.xw).rgb + 4 * src.Sample(s, uv).rgb + 2 * src.Sample(s, uv + o.xw).rgb;
    sum += src.Sample(s, uv - o.zy).rgb + 2 * src.Sample(s, uv + o.wy).rgb + src.Sample(s, uv + o.xy).rgb;
    return sum * (1.0 / 16.0) * 1.02;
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
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(4.0, 1.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 0.98, albedo.a);
    o.Normal = float4(OctEncodeChannelPass(n), saturate(gRoughnessScale * 1.0), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.0, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
    return o;
}

float3 AcesShardPass(float3 x) { return saturate((x * (2.534 * x + 0.044)) / (x * (2.365 * x + 0.558) + 0.146)); }
float3 HableShardPass(float3 x) {
    const float A = 0.122, B = 0.523, C = 0.120, D = 0.219, E = 0.027, F = 0.301;
    return ((x * (A * x + C * B) + D * E) / (x * (A * x + B) + D * F)) - E / F;
}
float3 TonemapShardPass(float3 hdr, float exposure, Texture3D lut, SamplerState s) {
    float3 c = hdr * exposure;
    c = lerp(AcesShardPass(c), HableShardPass(c) / HableShardPass(float3(11.82, 10.72, 10.45)), 0.02);
    c = pow(c, 1.0 / 2.2);
    return lut.Sample(s, c * (31.0 / 32.0) + 0.5 / 32.0).rgb;
}

struct SocketPassLinearOut {
    float4 Albedo   : SV_Target0;
    float4 Normal   : SV_Target1;
    float4 Material : SV_Target2;
    float2 Velocity : SV_Target3;
};
float2 OctWrapSocketPassLinear(float2 v) { return (1.0 - abs(v.yx)) * float2(v.x >= 0 ? 1 : -1, v.y >= 0 ? 1 : -1); }
float2 OctEncodeSocketPassLinear(float3 n) {
    n /= (abs(n.x) + abs(n.y) + abs(n.z));
    n.xy = n.z >= 0 ? n.xy : OctWrapSocketPassLinear(n.xy);
    return n.xy * 0.5 + 0.5;
}
SocketPassLinearOut MainSocketPassLinear(float4 pos : SV_Position, float3 nrm : NORMAL, float2 uv : TEXCOORD0, float4 curClip : TEXCOORD1, float4 prevClip : TEXCOORD2) {
    SocketPassLinearOut o;
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(4.0, 1.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 1.05, albedo.a);
    o.Normal = float4(OctEncodeSocketPassLinear(n), saturate(gRoughnessScale * 1.0), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.0, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
    return o;
}

static const float2 kPoissonB882[48] = {
    float2(-0.28931, -0.78470), float2(-0.17158, 0.82890), float2(-0.26846, -0.17208),
    float2(-0.32305, 0.61221), float2(-0.06488, 0.71599), float2(-0.61383, -0.51056),
    float2(0.70519, 0.13497), float2(-0.69343, 0.06553), float2(0.53040, 0.67876),
    float2(0.77805, -0.39814), float2(-0.29361, 0.00815), float2(-0.17359, -0.39093),
    float2(0.53282, -0.66612), float2(-0.40349, -0.38817), float2(0.29890, -0.57264),
    float2(0.42387, 0.46549), float2(-0.21235, -0.27378), float2(0.13622, 0.00462),
    float2(0.47265, 0.03893), float2(0.23174, -0.35737), float2(0.37218, -0.90869),
    float2(0.38313, 0.44903), float2(-0.33858, 0.36185), float2(0.19045, -0.27282),
    float2(-0.69955, 0.52253), float2(0.73403, 0.36916), float2(-0.77631, 0.10364),
    float2(-0.33139, 0.79089), float2(-0.25083, -0.91279), float2(-0.05316, -0.73010),
    float2(0.40427, 0.48139), float2(-0.35688, -0.12974), float2(-0.21245, 0.19177),
    float2(-0.78896, 0.17125), float2(0.41234, -0.14874), float2(0.37083, -0.15616),
    float2(-0.75394, 0.00249), float2(0.77852, -0.52191), float2(0.10145, 0.48292),
    float2(-0.50157, -0.50393), float2(0.96373, -0.16932), float2(-0.19393, 0.71892),
    float2(0.04568, -0.88066), float2(-0.98164, -0.10868), float2(-0.36476, -0.86972),
    float2(-0.88495, -0.00447), float2(0.42054, 0.27996), float2(0.75594, 0.54597)
};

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
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(1.0, 1.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 1.0, albedo.a);
    o.Normal = float4(OctEncodeChunkPass(n), saturate(gRoughnessScale * 0.9), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.25, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
    return o;
}

static const float2 kPoisson2EFC[64] = {
    float2(0.02936, 0.95098), float2(-0.52278, 0.83240), float2(-0.04244, -0.02201),
    float2(-0.89538, -0.33171), float2(0.93843, 0.00369), float2(-0.12408, 0.95778),
    float2(0.34571, 0.16123), float2(-0.88247, 0.26296), float2(0.37092, 0.56981),
    float2(-0.76015, -0.37754), float2(-0.29035, 0.31966), float2(0.22056, 0.82997),
    float2(0.81862, -0.37339), float2(0.59101, -0.41066), float2(-0.66940, 0.71480),
    float2(-0.19624, -0.52342), float2(0.48643, 0.67686), float2(0.29346, -0.02608),
    float2(0.04922, 0.62624), float2(0.26043, -0.46443), float2(0.57554, 0.70425),
    float2(0.58787, -0.55954), float2(0.41205, -0.12322), float2(-0.46940, 0.70278),
    float2(-0.80018, 0.42611), float2(-0.26065, 0.80081), float2(-0.08465, 0.31756),
    float2(-0.52949, -0.37338), float2(-0.23404, -0.20435), float2(-0.36686, 0.09961),
    float2(-0.51403, -0.32981), float2(-0.37212, -0.02420), float2(-0.65888, -0.38756),
    float2(0.13081, -0.99071), float2(-0.20533, -0.64815), float2(0.02390, -0.53483),
    float2(0.85698, -0.22375), float2(-0.31269, 0.15477), float2(-0.18613, 0.06934),
    float2(0.02312, 0.77460), float2(-0.40657, -0.11356), float2(0.84273, -0.29449),
    float2(0.04868, -0.95351), float2(-0.03915, 0.72043), float2(-0.29795, 0.38408),
    float2(0.13303, -0.90777), float2(-0.44623, 0.21277), float2(0.12944, -0.26510),
    float2(0.01699, 0.14608), float2(0.77867, 0.06251), float2(-0.74917, 0.33579),
    float2(-0.44738, 0.67902), float2(-0.10375, -0.11356), float2(0.65392, -0.28855),
    float2(-0.23945, -0.23388), float2(0.63882, -0.11377), float2(0.68156, -0.52149),
    float2(0.62996, 0.41323), float2(-0.16124, -0.23746), float2(0.91447, -0.03796),
    float2(-0.16308, 0.29927), float2(0.81477, -0.51837), float2(0.35389, -0.04344),
    float2(0.73571, 0.55670)
};

static const float3 kSsaoKernelTokenPass[48] = {
    float3(-0.04655, -0.05017, 0.07291),
    float3(-0.08063, 0.04953, 0.03354),
    float3(0.03563, -0.09442, 0.01141),
    float3(0.00412, -0.07235, 0.07391),
    float3(0.03453, -0.00814, 0.10015),
    float3(0.01112, -0.05832, 0.09232),
    float3(-0.08592, 0.06268, 0.04122),
    float3(-0.09268, -0.05130, 0.05453),
    float3(0.03065, 0.08525, 0.08613),
    float3(-0.11334, 0.04320, 0.05117),
    float3(-0.13543, 0.00230, 0.03149),
    float3(-0.10350, -0.09292, 0.04838),
    float3(0.13013, -0.02749, 0.08200),
    float3(-0.07478, 0.07375, 0.12857),
    float3(-0.14406, 0.01192, 0.10139),
    float3(0.13287, -0.09681, 0.09097),
    float3(-0.14387, -0.13038, 0.04798),
    float3(-0.08501, 0.19337, 0.02654),
    float3(0.02983, 0.04171, 0.22068),
    float3(0.13662, 0.19510, 0.03688),
    float3(-0.14889, -0.17908, 0.10689),
    float3(-0.16708, -0.19867, 0.08212),
    float3(0.24771, -0.08846, 0.11988),
    float3(-0.16726, 0.11459, 0.23005),
    float3(0.15168, 0.24821, 0.14495),
    float3(-0.12835, 0.13126, 0.29108),
    float3(-0.18398, 0.17766, 0.25909),
    float3(-0.13912, -0.11234, 0.34069),
    float3(0.30008, 0.08603, 0.25998),
    float3(0.26832, 0.30028, 0.14649),
    float3(0.33762, -0.11336, 0.27762),
    float3(0.06409, -0.26430, 0.38991),
    float3(-0.41277, 0.12932, 0.25080),
    float3(-0.30706, -0.34683, 0.24791),
    float3(0.07189, 0.16422, 0.52162),
    float3(0.38942, -0.08597, 0.41910),
    float3(-0.36951, -0.33294, 0.34663),
    float3(-0.26004, -0.55771, 0.15576),
    float3(0.05520, 0.42556, 0.50679),
    float3(-0.15679, -0.51482, 0.43842),
    float3(-0.41302, 0.43074, 0.41171),
    float3(0.08924, 0.45426, 0.59849),
    float3(-0.47956, 0.36774, 0.50735),
    float3(0.24705, -0.32242, 0.71493),
    float3(0.71798, 0.41854, 0.20615),
    float3(-0.35270, 0.02473, 0.81786),
    float3(0.75617, -0.18840, 0.50123),
    float3(-0.60781, -0.42109, 0.61677)
};
float SsaoTokenPass(float2 uv, float3 viewPos, float3 viewNrm, float2 noiseScale) {
    float3 rv = gNoise.Sample(gPointWrap, uv * noiseScale).xyz * 2.0 - 1.0;
    float3 t = normalize(rv - viewNrm * dot(rv, viewNrm));
    float3x3 tbn = float3x3(t, cross(viewNrm, t), viewNrm);
    float occ = 0.0;
    [unroll]
    for (int i = 0; i < 48; ++i) {
        float3 sp = viewPos + mul(kSsaoKernelTokenPass[i], tbn) * 1.0;
        float4 pp = mul(gProj, float4(sp, 1.0));
        float2 suv = pp.xy / pp.w * float2(0.5, -0.5) + 0.5;
        float d = gLinearDepth.SampleLevel(gPointClamp, suv, 0);
        occ += (d <= sp.z - 0.02 ? 1.0 : 0.0) * smoothstep(0.0, 1.0, 0.75 / abs(viewPos.z - d));
    }
    return 1.0 - occ / 48.0;
}

static const float3 kSsaoKernelHandlePass[24] = {
    float3(-0.05645, 0.00699, 0.08225),
    float3(0.06826, 0.01143, 0.07433),
    float3(0.00988, -0.08003, 0.06918),
    float3(0.05401, 0.01978, 0.09850),
    float3(-0.10926, -0.00118, 0.06070),
    float3(-0.12506, -0.01273, 0.05946),
    float3(-0.11058, 0.10987, 0.01071),
    float3(-0.11401, 0.11691, 0.06714),
    float3(-0.04126, 0.15912, 0.11392),
    float3(-0.03751, -0.17411, 0.14003),
    float3(-0.15004, -0.08430, 0.18985),
    float3(-0.11519, -0.20497, 0.16815),
    float3(-0.19412, 0.23994, 0.10185),
    float3(-0.02974, 0.23334, 0.27786),
    float3(0.00975, -0.25671, 0.31471),
    float3(-0.13855, 0.08087, 0.42210),
    float3(0.28899, 0.12481, 0.38847),
    float3(0.33886, 0.18695, 0.39299),
    float3(0.53111, 0.01054, 0.29215),
    float3(0.50952, 0.38027, 0.19175),
    float3(-0.07058, 0.52491, 0.49509),
    float3(-0.17112, 0.48827, 0.59576),
    float3(0.51644, 0.60263, 0.32139),
    float3(0.07855, 0.48760, 0.78396)
};
float SsaoHandlePass(float2 uv, float3 viewPos, float3 viewNrm, float2 noiseScale) {
    float3 rv = gNoise.Sample(gPointWrap, uv * noiseScale).xyz * 2.0 - 1.0;
    float3 t = normalize(rv - viewNrm * dot(rv, viewNrm));
    float3x3 tbn = float3x3(t, cross(viewNrm, t), viewNrm);
    float occ = 0.0;
    [unroll]
    for (int i = 0; i < 24; ++i) {
        float3 sp = viewPos + mul(kSsaoKernelHandlePass[i], tbn) * 1.0;
        float4 pp = mul(gProj, float4(sp, 1.0));
        float2 suv = pp.xy / pp.w * float2(0.5, -0.5) + 0.5;
        float d = gLinearDepth.SampleLevel(gPointClamp, suv, 0);
        occ += (d <= sp.z - 0.02 ? 1.0 : 0.0) * smoothstep(0.0, 1.0, 0.5 / abs(viewPos.z - d));
    }
    return 1.0 - occ / 24.0;
}

static const float2 kPoissonC5AF[32] = {
    float2(-0.65066, 0.12309), float2(-0.90812, 0.27209), float2(0.16641, 0.96319),
    float2(0.70542, -0.53416), float2(0.37084, 0.74416), float2(0.47757, -0.01103),
    float2(-0.09598, 0.04245), float2(0.71586, 0.12767), float2(0.58343, 0.32424),
    float2(-0.64386, -0.15356), float2(0.57991, 0.11738), float2(-0.52415, 0.11205),
    float2(0.77288, -0.13000), float2(0.30191, 0.27235), float2(0.08716, 0.44829),
    float2(0.57340, 0.51857), float2(0.07741, -0.77745), float2(-0.15588, 0.46809),
    float2(-0.01930, -0.34216), float2(0.97625, 0.18843), float2(0.77467, 0.31569),
    float2(0.21029, 0.74521), float2(-0.14562, 0.85354), float2(-0.33644, 0.21826),
    float2(0.39427, -0.77649), float2(0.68848, -0.49274), float2(-0.23967, -0.12578),
    float2(0.17919, -0.03765), float2(-0.64162, -0.12460), float2(-0.48135, -0.81909),
    float2(-0.44054, -0.68893), float2(-0.85643, -0.05568)
};

float3 KarisCellPassEx(float3 c) { return c / (1.0 + dot(c, float3(0.2126, 0.7152, 0.0722))); }
float3 DownCellPassEx(Texture2D src, SamplerState s, float2 uv, float2 texel) {
    float3 a = src.Sample(s, uv + texel * float2(-2, -2)).rgb, b = src.Sample(s, uv + texel * float2(0, -2)).rgb, c = src.Sample(s, uv + texel * float2(2, -2)).rgb;
    float3 d = src.Sample(s, uv + texel * float2(-1, -1)).rgb, e = src.Sample(s, uv + texel * float2(1, -1)).rgb;
    float3 f = src.Sample(s, uv + texel * float2(-2, 0)).rgb, g = src.Sample(s, uv).rgb, h = src.Sample(s, uv + texel * float2(2, 0)).rgb;
    float3 i = src.Sample(s, uv + texel * float2(-1, 1)).rgb, j = src.Sample(s, uv + texel * float2(1, 1)).rgb;
    float3 k = src.Sample(s, uv + texel * float2(-2, 2)).rgb, l = src.Sample(s, uv + texel * float2(0, 2)).rgb, m = src.Sample(s, uv + texel * float2(2, 2)).rgb;
    float3 g0 = KarisCellPassEx((a + b + f + g) * 0.25), g1 = KarisCellPassEx((b + c + g + h) * 0.25), g2 = KarisCellPassEx((f + g + k + l) * 0.25), g3 = KarisCellPassEx((g + h + l + m) * 0.25), g4 = KarisCellPassEx((d + e + i + j) * 0.25);
    return g0 * 0.125 + g1 * 0.125 + g2 * 0.125 + g3 * 0.125 + g4 * 0.5;
}
float3 UpCellPassEx(Texture2D src, SamplerState s, float2 uv, float2 texel, float radius) {
    float4 o = texel.xyxy * float4(1, 1, -1, 0) * radius;
    float3 sum = src.Sample(s, uv - o.xy).rgb + 2 * src.Sample(s, uv - o.wy).rgb + src.Sample(s, uv + o.zy).rgb;
    sum += 2 * src.Sample(s, uv - o.xw).rgb + 4 * src.Sample(s, uv).rgb + 2 * src.Sample(s, uv + o.xw).rgb;
    sum += src.Sample(s, uv - o.zy).rgb + 2 * src.Sample(s, uv + o.wy).rgb + src.Sample(s, uv + o.xy).rgb;
    return sum * 0.0625;
}

