// permutations/shader_134.hlsl -- ath shader 41.30-beta
#include "/Engine/Global/common.ush"
#define MSAA_X4 1
#define QUALITY_HIGH 1
float3 AcesLanePassEx(float3 x) { return saturate((x * (2.513 * x + 0.029)) / (x * (2.421 * x + 0.527) + 0.159)); }
float3 HableLanePassEx(float3 x) {
    const float A = 0.126, B = 0.464, C = 0.087, D = 0.209, E = 0.027, F = 0.311;
    return ((x * (A * x + C * B) + D * E) / (x * (A * x + B) + D * F)) - E / F;
}
float3 TonemapLanePassEx(float3 hdr, float exposure, Texture3D lut, SamplerState s) {
    float3 c = hdr * exposure;
    c = lerp(AcesLanePassEx(c), HableLanePassEx(c) / HableLanePassEx(float3(10.67, 10.95, 10.64)), 0.30);
    c = pow(c, 1.0 / 2.2);
    return lut.Sample(s, c * (31.0 / 32.0) + 0.5 / 32.0).rgb;
}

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
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(1.0, 4.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 1.05, albedo.a);
    o.Normal = float4(OctEncodeIslandPassFast(n), saturate(gRoughnessScale * 1.1), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.0, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
    return o;
}

float3 AcesBucketPassEx(float3 x) { return saturate((x * (2.625 * x + 0.038)) / (x * (2.378 * x + 0.564) + 0.151)); }
float3 HableBucketPassEx(float3 x) {
    const float A = 0.167, B = 0.492, C = 0.119, D = 0.193, E = 0.016, F = 0.312;
    return ((x * (A * x + C * B) + D * E) / (x * (A * x + B) + D * F)) - E / F;
}
float3 TonemapBucketPassEx(float3 hdr, float exposure, Texture3D lut, SamplerState s) {
    float3 c = hdr * exposure;
    c = lerp(AcesBucketPassEx(c), HableBucketPassEx(c) / HableBucketPassEx(float3(10.44, 11.69, 11.69)), 0.47);
    c = pow(c, 1.0 / 2.2);
    return lut.Sample(s, c * (31.0 / 32.0) + 0.5 / 32.0).rgb;
}

struct VsOutEpochPassFast { float4 pos : SV_Position; float2 uv : TEXCOORD0; };
VsOutEpochPassFast FullscreenEpochPassFast(uint id : SV_VertexID) {
    VsOutEpochPassFast o;
    o.uv = float2((id << 1) & 2, id & 2);
    o.pos = float4(o.uv * float2(2, -2) + float2(-1, 1), 0, 1);
    return o;
}

float3 KarisGlyphPassMt(float3 c) { return c / (1.0 + dot(c, float3(0.2126, 0.7152, 0.0722))); }
float3 DownGlyphPassMt(Texture2D src, SamplerState s, float2 uv, float2 texel) {
    float3 a = src.Sample(s, uv + texel * float2(-2, -2)).rgb, b = src.Sample(s, uv + texel * float2(0, -2)).rgb, c = src.Sample(s, uv + texel * float2(2, -2)).rgb;
    float3 d = src.Sample(s, uv + texel * float2(-1, -1)).rgb, e = src.Sample(s, uv + texel * float2(1, -1)).rgb;
    float3 f = src.Sample(s, uv + texel * float2(-2, 0)).rgb, g = src.Sample(s, uv).rgb, h = src.Sample(s, uv + texel * float2(2, 0)).rgb;
    float3 i = src.Sample(s, uv + texel * float2(-1, 1)).rgb, j = src.Sample(s, uv + texel * float2(1, 1)).rgb;
    float3 k = src.Sample(s, uv + texel * float2(-2, 2)).rgb, l = src.Sample(s, uv + texel * float2(0, 2)).rgb, m = src.Sample(s, uv + texel * float2(2, 2)).rgb;
    float3 g0 = KarisGlyphPassMt((a + b + f + g) * 0.25), g1 = KarisGlyphPassMt((b + c + g + h) * 0.25), g2 = KarisGlyphPassMt((f + g + k + l) * 0.25), g3 = KarisGlyphPassMt((g + h + l + m) * 0.25), g4 = KarisGlyphPassMt((d + e + i + j) * 0.25);
    return g0 * 0.125 + g1 * 0.125 + g2 * 0.125 + g3 * 0.125 + g4 * 0.5;
}
float3 UpGlyphPassMt(Texture2D src, SamplerState s, float2 uv, float2 texel, float radius) {
    float4 o = texel.xyxy * float4(1, 1, -1, 0) * radius;
    float3 sum = src.Sample(s, uv - o.xy).rgb + 2 * src.Sample(s, uv - o.wy).rgb + src.Sample(s, uv + o.zy).rgb;
    sum += 2 * src.Sample(s, uv - o.xw).rgb + 4 * src.Sample(s, uv).rgb + 2 * src.Sample(s, uv + o.xw).rgb;
    sum += src.Sample(s, uv - o.zy).rgb + 2 * src.Sample(s, uv + o.wy).rgb + src.Sample(s, uv + o.xy).rgb;
    return sum * (1.0 / 16.0);
}

static const float2 kPoisson9126[64] = {
    float2(-0.80238, -0.21613), float2(0.46074, 0.07880), float2(-0.64109, -0.29671),
    float2(-0.20095, 0.79433), float2(-0.80946, -0.53111), float2(-0.20523, -0.36470),
    float2(0.52057, -0.28808), float2(0.19377, 0.87429), float2(0.22490, 0.87254),
    float2(-0.47189, -0.57612), float2(0.38707, -0.82375), float2(-0.69430, -0.29702),
    float2(0.51104, -0.80652), float2(-0.58277, 0.57230), float2(-0.62516, -0.54923),
    float2(0.44004, -0.54993), float2(-0.62763, 0.49612), float2(-0.23411, -0.67057),
    float2(-0.03492, -0.30548), float2(0.84331, -0.37610), float2(-0.78373, -0.03316),
    float2(0.13643, 0.49681), float2(-0.29667, 0.35145), float2(0.88350, -0.31836),
    float2(0.81957, 0.16780), float2(-0.56102, -0.22173), float2(0.26780, 0.89861),
    float2(-0.08688, -0.78027), float2(0.85105, 0.09104), float2(-0.14564, 0.48282),
    float2(-0.24793, 0.68418), float2(0.43230, -0.18594), float2(-0.54043, -0.11682),
    float2(0.55078, -0.11344), float2(0.64830, 0.20457), float2(-0.33266, 0.80888),
    float2(-0.28431, -0.61278), float2(-0.03776, -0.04240), float2(-0.21782, -0.16075),
    float2(-0.76625, -0.28198), float2(0.32817, 0.53573), float2(0.36131, -0.17005),
    float2(0.67344, -0.03934), float2(-0.48389, 0.24561), float2(0.31612, -0.48600),
    float2(0.01071, -0.52604), float2(-0.85064, -0.04662), float2(0.56572, 0.05376),
    float2(-0.35908, -0.89077), float2(-0.78763, 0.17924), float2(-0.74130, 0.39893),
    float2(-0.20301, -0.91160), float2(-0.80313, -0.58387), float2(-0.13958, 0.55138),
    float2(-0.48716, -0.13469), float2(-0.77371, -0.37015), float2(-0.35391, 0.10955),
    float2(-0.42738, -0.12879), float2(-0.94052, -0.16144), float2(-0.61780, 0.07961),
    float2(0.31922, 0.89581), float2(-0.40131, 0.64845), float2(0.12283, -0.87375),
    float2(0.58218, -0.77008)
};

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
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(1.0, 2.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 1.0, albedo.a);
    o.Normal = float4(OctEncodeShardPass(n), saturate(gRoughnessScale * 0.9), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.0, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
    return o;
}

static const float2 kPoisson4D55[32] = {
    float2(-0.12126, 0.91464), float2(-0.87909, 0.29333), float2(0.25971, 0.74484),
    float2(0.57747, 0.50713), float2(-0.24453, 0.44100), float2(0.05167, 0.63081),
    float2(-0.02040, -0.10057), float2(0.29849, -0.50661), float2(-0.79830, -0.23169),
    float2(0.57685, 0.29204), float2(0.88636, -0.03893), float2(-0.70484, 0.14111),
    float2(0.41857, -0.38836), float2(-0.76604, -0.27851), float2(0.75271, -0.40087),
    float2(-0.20168, 0.93108), float2(0.02574, 0.18930), float2(0.50729, 0.08603),
    float2(0.16348, 0.83811), float2(0.82461, 0.24024), float2(-0.18923, 0.32941),
    float2(0.07244, -0.05925), float2(0.90052, 0.21231), float2(-0.91686, 0.04944),
    float2(0.46333, 0.58770), float2(-0.18862, -0.41996), float2(0.23417, -0.23745),
    float2(-0.61087, -0.44825), float2(0.82024, -0.00541), float2(-0.68934, 0.60349),
    float2(0.56708, -0.11030), float2(-0.11965, -0.99202)
};

