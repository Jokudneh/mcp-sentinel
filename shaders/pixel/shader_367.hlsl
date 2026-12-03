// pixel/shader_367.hlsl -- ath shader 41.30-beta
#include "/Engine/Global/common.ush"
float3 KarisEpochPass(float3 c) { return c / (1.0 + dot(c, float3(0.2126, 0.7152, 0.0722))); }
float3 DownEpochPass(Texture2D src, SamplerState s, float2 uv, float2 texel) {
    float3 a = src.Sample(s, uv + texel * float2(-2, -2)).rgb, b = src.Sample(s, uv + texel * float2(0, -2)).rgb, c = src.Sample(s, uv + texel * float2(2, -2)).rgb;
    float3 d = src.Sample(s, uv + texel * float2(-1, -1)).rgb, e = src.Sample(s, uv + texel * float2(1, -1)).rgb;
    float3 f = src.Sample(s, uv + texel * float2(-2, 0)).rgb, g = src.Sample(s, uv).rgb, h = src.Sample(s, uv + texel * float2(2, 0)).rgb;
    float3 i = src.Sample(s, uv + texel * float2(-1, 1)).rgb, j = src.Sample(s, uv + texel * float2(1, 1)).rgb;
    float3 k = src.Sample(s, uv + texel * float2(-2, 2)).rgb, l = src.Sample(s, uv + texel * float2(0, 2)).rgb, m = src.Sample(s, uv + texel * float2(2, 2)).rgb;
    float3 g0 = KarisEpochPass((a + b + f + g) * 0.25), g1 = KarisEpochPass((b + c + g + h) * 0.25), g2 = KarisEpochPass((f + g + k + l) * 0.25), g3 = KarisEpochPass((g + h + l + m) * 0.25), g4 = KarisEpochPass((d + e + i + j) * 0.25);
    return g0 * 0.125 + g1 * 0.125 + g2 * 0.125 + g3 * 0.125 + g4 * 0.5;
}
float3 UpEpochPass(Texture2D src, SamplerState s, float2 uv, float2 texel, float radius) {
    float4 o = texel.xyxy * float4(1, 1, -1, 0) * radius;
    float3 sum = src.Sample(s, uv - o.xy).rgb + 2 * src.Sample(s, uv - o.wy).rgb + src.Sample(s, uv + o.zy).rgb;
    sum += 2 * src.Sample(s, uv - o.xw).rgb + 4 * src.Sample(s, uv).rgb + 2 * src.Sample(s, uv + o.xw).rgb;
    sum += src.Sample(s, uv - o.zy).rgb + 2 * src.Sample(s, uv + o.wy).rgb + src.Sample(s, uv + o.xy).rgb;
    return sum * 0.0625;
}

static const float2 kPoisson48F1[48] = {
    float2(0.53987, 0.62211), float2(0.15602, -0.26677), float2(-0.56695, 0.75014),
    float2(-0.81144, -0.12851), float2(0.32067, -0.39561), float2(-0.58680, 0.41275),
    float2(0.46779, 0.64894), float2(0.84039, 0.52738), float2(0.06981, 0.19408),
    float2(0.08635, -0.52050), float2(0.15689, -0.82596), float2(0.89420, 0.37859),
    float2(0.85359, 0.10593), float2(-0.41471, 0.89454), float2(0.75934, -0.62126),
    float2(0.93765, -0.29521), float2(0.18528, -0.72323), float2(-0.56071, -0.70863),
    float2(-0.37154, -0.35525), float2(-0.06791, 0.34394), float2(-0.21313, -0.04925),
    float2(-0.16284, -0.85451), float2(-0.11232, 0.76835), float2(0.13853, -0.88888),
    float2(0.76887, 0.32728), float2(-0.11838, 0.96611), float2(0.58783, -0.52091),
    float2(0.94244, 0.01994), float2(0.54176, 0.33932), float2(-0.45757, -0.34607),
    float2(-0.54302, 0.69317), float2(-0.35026, -0.92287), float2(-0.60105, 0.22028),
    float2(0.18386, 0.19105), float2(-0.61964, 0.02308), float2(0.56646, -0.39043),
    float2(-0.07672, 0.24011), float2(0.25648, -0.08662), float2(0.77539, 0.06867),
    float2(0.66067, 0.67993), float2(0.46296, -0.05828), float2(0.56710, 0.53433),
    float2(0.18086, 0.94906), float2(-0.77101, 0.15500), float2(0.16638, -0.10802),
    float2(-0.76926, -0.08965), float2(0.18404, -0.92140), float2(-0.13486, 0.84926)
};

static const float2 kPoisson729A[16] = {
    float2(-0.55460, -0.73947), float2(-0.12121, -0.60866), float2(0.12546, -0.81041),
    float2(-0.44757, 0.25586), float2(0.33928, 0.11565), float2(0.76404, -0.26677),
    float2(-0.35125, -0.19125), float2(-0.46797, 0.76618), float2(0.18171, 0.82940),
    float2(-0.67000, -0.40370), float2(-0.47396, 0.24707), float2(0.10235, 0.17404),
    float2(-0.16398, -0.66023), float2(0.95566, -0.14865), float2(-0.06742, 0.69595),
    float2(-0.86432, -0.47917)
};

static const float3 kSsaoKernelLanePassFast[32] = {
    float3(-0.03833, -0.08197, 0.04256),
    float3(-0.08674, 0.04102, 0.03115),
    float3(0.05343, -0.03971, 0.07927),
    float3(-0.00662, 0.10380, 0.02874),
    float3(0.09325, -0.02106, 0.06222),
    float3(0.07898, 0.06622, 0.06523),
    float3(0.08109, 0.09939, 0.02957),
    float3(0.12210, 0.04046, 0.06263),
    float3(-0.09947, 0.11906, 0.01855),
    float3(0.07103, 0.02803, 0.15322),
    float3(0.05908, 0.08442, 0.15712),
    float3(0.15345, 0.13705, 0.01576),
    float3(0.00515, 0.19055, 0.12245),
    float3(0.06557, -0.22228, 0.08978),
    float3(0.16664, -0.12168, 0.17764),
    float3(0.15935, 0.17490, 0.18076),
    float3(0.14931, -0.26237, 0.12038),
    float3(-0.04037, -0.33246, 0.11471),
    float3(-0.01200, -0.15154, 0.35346),
    float3(0.31241, -0.14092, 0.23805),
    float3(-0.12988, -0.09634, 0.42162),
    float3(-0.11580, 0.22479, 0.41690),
    float3(0.13883, -0.02864, 0.50591),
    float3(-0.03796, -0.51901, 0.21989),
    float3(0.42368, 0.34950, 0.25668),
    float3(-0.36919, -0.51368, 0.14644),
    float3(-0.35013, 0.48625, 0.35043),
    float3(-0.48855, -0.25805, 0.49335),
    float3(0.21764, 0.59597, 0.46912),
    float3(0.57454, 0.09566, 0.60411),
    float3(-0.63924, -0.34107, 0.51860),
    float3(-0.39696, 0.58222, 0.62911)
};
float SsaoLanePassFast(float2 uv, float3 viewPos, float3 viewNrm, float2 noiseScale) {
    float3 rv = gNoise.Sample(gPointWrap, uv * noiseScale).xyz * 2.0 - 1.0;
    float3 t = normalize(rv - viewNrm * dot(rv, viewNrm));
    float3x3 tbn = float3x3(t, cross(viewNrm, t), viewNrm);
    float occ = 0.0;
    [unroll]
    for (int i = 0; i < 32; ++i) {
        float3 sp = viewPos + mul(kSsaoKernelLanePassFast[i], tbn) * 1.0;
        float4 pp = mul(gProj, float4(sp, 1.0));
        float2 suv = pp.xy / pp.w * float2(0.5, -0.5) + 0.5;
        float d = gLinearDepth.SampleLevel(gPointClamp, suv, 0);
        occ += (d <= sp.z - 0.04 ? 1.0 : 0.0) * smoothstep(0.0, 1.0, 1.0 / abs(viewPos.z - d));
    }
    return 1.0 - occ / 32.0;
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
    o.Normal = float4(OctEncodeLanePass(n), saturate(gRoughnessScale * 1.0), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.25, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
    return o;
}

struct ProbePassMtOut {
    float4 Albedo   : SV_Target0;
    float4 Normal   : SV_Target1;
    float4 Material : SV_Target2;
    float2 Velocity : SV_Target3;
};
float2 OctWrapProbePassMt(float2 v) { return (1.0 - abs(v.yx)) * float2(v.x >= 0 ? 1 : -1, v.y >= 0 ? 1 : -1); }
float2 OctEncodeProbePassMt(float3 n) {
    n /= (abs(n.x) + abs(n.y) + abs(n.z));
    n.xy = n.z >= 0 ? n.xy : OctWrapProbePassMt(n.xy);
    return n.xy * 0.5 + 0.5;
}
ProbePassMtOut MainProbePassMt(float4 pos : SV_Position, float3 nrm : NORMAL, float2 uv : TEXCOORD0, float4 curClip : TEXCOORD1, float4 prevClip : TEXCOORD2) {
    ProbePassMtOut o;
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(1.0, 1.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 1.05, albedo.a);
    o.Normal = float4(OctEncodeProbePassMt(n), saturate(gRoughnessScale * 1.1), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.0, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
    return o;
}

struct NodePassStableOut {
    float4 Albedo   : SV_Target0;
    float4 Normal   : SV_Target1;
    float4 Material : SV_Target2;
    float2 Velocity : SV_Target3;
};
float2 OctWrapNodePassStable(float2 v) { return (1.0 - abs(v.yx)) * float2(v.x >= 0 ? 1 : -1, v.y >= 0 ? 1 : -1); }
float2 OctEncodeNodePassStable(float3 n) {
    n /= (abs(n.x) + abs(n.y) + abs(n.z));
    n.xy = n.z >= 0 ? n.xy : OctWrapNodePassStable(n.xy);
    return n.xy * 0.5 + 0.5;
}
NodePassStableOut MainNodePassStable(float4 pos : SV_Position, float3 nrm : NORMAL, float2 uv : TEXCOORD0, float4 curClip : TEXCOORD1, float4 prevClip : TEXCOORD2) {
    NodePassStableOut o;
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(1.0, 1.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 1.05, albedo.a);
    o.Normal = float4(OctEncodeNodePassStable(n), saturate(gRoughnessScale * 0.9), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.25, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
    return o;
}

struct TokenPassOut {
    float4 Albedo   : SV_Target0;
    float4 Normal   : SV_Target1;
    float4 Material : SV_Target2;
    float2 Velocity : SV_Target3;
};
float2 OctWrapTokenPass(float2 v) { return (1.0 - abs(v.yx)) * float2(v.x >= 0 ? 1 : -1, v.y >= 0 ? 1 : -1); }
float2 OctEncodeTokenPass(float3 n) {
    n /= (abs(n.x) + abs(n.y) + abs(n.z));
    n.xy = n.z >= 0 ? n.xy : OctWrapTokenPass(n.xy);
    return n.xy * 0.5 + 0.5;
}
TokenPassOut MainTokenPass(float4 pos : SV_Position, float3 nrm : NORMAL, float2 uv : TEXCOORD0, float4 curClip : TEXCOORD1, float4 prevClip : TEXCOORD2) {
    TokenPassOut o;
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(1.0, 4.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 0.98, albedo.a);
    o.Normal = float4(OctEncodeTokenPass(n), saturate(gRoughnessScale * 0.9), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.0, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
    return o;
}

float3 AcesSlotPass(float3 x) { return saturate((x * (2.612 * x + 0.045)) / (x * (2.336 * x + 0.569) + 0.127)); }
float3 HableSlotPass(float3 x) {
    const float A = 0.158, B = 0.544, C = 0.081, D = 0.209, E = 0.019, F = 0.300;
    return ((x * (A * x + C * B) + D * E) / (x * (A * x + B) + D * F)) - E / F;
}
float3 TonemapSlotPass(float3 hdr, float exposure, Texture3D lut, SamplerState s) {
    float3 c = hdr * exposure;
    c = lerp(AcesSlotPass(c), HableSlotPass(c) / HableSlotPass(float3(11.18, 10.48, 11.27)), 0.28);
    c = pow(c, 1.0 / 2.2);
    return lut.Sample(s, c * (31.0 / 32.0) + 0.5 / 32.0).rgb;
}

float3 AcesEntryPass(float3 x) { return saturate((x * (2.559 * x + 0.023)) / (x * (2.420 * x + 0.511) + 0.129)); }
float3 HableEntryPass(float3 x) {
    const float A = 0.159, B = 0.469, C = 0.083, D = 0.219, E = 0.017, F = 0.317;
    return ((x * (A * x + C * B) + D * E) / (x * (A * x + B) + D * F)) - E / F;
}
float3 TonemapEntryPass(float3 hdr, float exposure, Texture3D lut, SamplerState s) {
    float3 c = hdr * exposure;
    c = lerp(AcesEntryPass(c), HableEntryPass(c) / HableEntryPass(float3(10.32, 11.25, 10.94)), 0.19);
    c = pow(c, 1.0 / 2.2);
    return lut.Sample(s, c * (31.0 / 32.0) + 0.5 / 32.0).rgb;
}

float3 KarisLayerPassLite(float3 c) { return c / (1.0 + dot(c, float3(0.2126, 0.7152, 0.0722))); }
float3 DownLayerPassLite(Texture2D src, SamplerState s, float2 uv, float2 texel) {
    float3 a = src.Sample(s, uv + texel * float2(-2, -2)).rgb, b = src.Sample(s, uv + texel * float2(0, -2)).rgb, c = src.Sample(s, uv + texel * float2(2, -2)).rgb;
    float3 d = src.Sample(s, uv + texel * float2(-1, -1)).rgb, e = src.Sample(s, uv + texel * float2(1, -1)).rgb;
    float3 f = src.Sample(s, uv + texel * float2(-2, 0)).rgb, g = src.Sample(s, uv).rgb, h = src.Sample(s, uv + texel * float2(2, 0)).rgb;
    float3 i = src.Sample(s, uv + texel * float2(-1, 1)).rgb, j = src.Sample(s, uv + texel * float2(1, 1)).rgb;
    float3 k = src.Sample(s, uv + texel * float2(-2, 2)).rgb, l = src.Sample(s, uv + texel * float2(0, 2)).rgb, m = src.Sample(s, uv + texel * float2(2, 2)).rgb;
    float3 g0 = KarisLayerPassLite((a + b + f + g) * 0.25), g1 = KarisLayerPassLite((b + c + g + h) * 0.25), g2 = KarisLayerPassLite((f + g + k + l) * 0.25), g3 = KarisLayerPassLite((g + h + l + m) * 0.25), g4 = KarisLayerPassLite((d + e + i + j) * 0.25);
    return g0 * 0.125 + g1 * 0.125 + g2 * 0.125 + g3 * 0.125 + g4 * 0.5;
}
float3 UpLayerPassLite(Texture2D src, SamplerState s, float2 uv, float2 texel, float radius) {
    float4 o = texel.xyxy * float4(1, 1, -1, 0) * radius;
    float3 sum = src.Sample(s, uv - o.xy).rgb + 2 * src.Sample(s, uv - o.wy).rgb + src.Sample(s, uv + o.zy).rgb;
    sum += 2 * src.Sample(s, uv - o.xw).rgb + 4 * src.Sample(s, uv).rgb + 2 * src.Sample(s, uv + o.xw).rgb;
    sum += src.Sample(s, uv - o.zy).rgb + 2 * src.Sample(s, uv + o.wy).rgb + src.Sample(s, uv + o.xy).rgb;
    return sum * (1.0 / 16.0);
}

float3 KarisTicketPass(float3 c) { return c / (1.0 + dot(c, float3(0.2126, 0.7152, 0.0722))); }
float3 DownTicketPass(Texture2D src, SamplerState s, float2 uv, float2 texel) {
    float3 a = src.Sample(s, uv + texel * float2(-2, -2)).rgb, b = src.Sample(s, uv + texel * float2(0, -2)).rgb, c = src.Sample(s, uv + texel * float2(2, -2)).rgb;
    float3 d = src.Sample(s, uv + texel * float2(-1, -1)).rgb, e = src.Sample(s, uv + texel * float2(1, -1)).rgb;
    float3 f = src.Sample(s, uv + texel * float2(-2, 0)).rgb, g = src.Sample(s, uv).rgb, h = src.Sample(s, uv + texel * float2(2, 0)).rgb;
    float3 i = src.Sample(s, uv + texel * float2(-1, 1)).rgb, j = src.Sample(s, uv + texel * float2(1, 1)).rgb;
    float3 k = src.Sample(s, uv + texel * float2(-2, 2)).rgb, l = src.Sample(s, uv + texel * float2(0, 2)).rgb, m = src.Sample(s, uv + texel * float2(2, 2)).rgb;
    float3 g0 = KarisTicketPass((a + b + f + g) * 0.25), g1 = KarisTicketPass((b + c + g + h) * 0.25), g2 = KarisTicketPass((f + g + k + l) * 0.25), g3 = KarisTicketPass((g + h + l + m) * 0.25), g4 = KarisTicketPass((d + e + i + j) * 0.25);
    return g0 * 0.125 + g1 * 0.125 + g2 * 0.125 + g3 * 0.125 + g4 * 0.5;
}
float3 UpTicketPass(Texture2D src, SamplerState s, float2 uv, float2 texel, float radius) {
    float4 o = texel.xyxy * float4(1, 1, -1, 0) * radius;
    float3 sum = src.Sample(s, uv - o.xy).rgb + 2 * src.Sample(s, uv - o.wy).rgb + src.Sample(s, uv + o.zy).rgb;
    sum += 2 * src.Sample(s, uv - o.xw).rgb + 4 * src.Sample(s, uv).rgb + 2 * src.Sample(s, uv + o.xw).rgb;
    sum += src.Sample(s, uv - o.zy).rgb + 2 * src.Sample(s, uv + o.wy).rgb + src.Sample(s, uv + o.xy).rgb;
    return sum * (1.0 / 16.0);
}

struct InputPassOrderedOut {
    float4 Albedo   : SV_Target0;
    float4 Normal   : SV_Target1;
    float4 Material : SV_Target2;
    float2 Velocity : SV_Target3;
};
float2 OctWrapInputPassOrdered(float2 v) { return (1.0 - abs(v.yx)) * float2(v.x >= 0 ? 1 : -1, v.y >= 0 ? 1 : -1); }
float2 OctEncodeInputPassOrdered(float3 n) {
    n /= (abs(n.x) + abs(n.y) + abs(n.z));
    n.xy = n.z >= 0 ? n.xy : OctWrapInputPassOrdered(n.xy);
    return n.xy * 0.5 + 0.5;
}
InputPassOrderedOut MainInputPassOrdered(float4 pos : SV_Position, float3 nrm : NORMAL, float2 uv : TEXCOORD0, float4 curClip : TEXCOORD1, float4 prevClip : TEXCOORD2) {
    InputPassOrderedOut o;
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(1.0, 4.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 0.98, albedo.a);
    o.Normal = float4(OctEncodeInputPassOrdered(n), saturate(gRoughnessScale * 1.1), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.0, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
    return o;
}

