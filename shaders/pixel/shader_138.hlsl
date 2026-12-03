// pixel/shader_138.hlsl -- ath shader 41.30-beta
#include "/Engine/Global/common.ush"
struct ShardPassOrderedOut {
    float4 Albedo   : SV_Target0;
    float4 Normal   : SV_Target1;
    float4 Material : SV_Target2;
    float2 Velocity : SV_Target3;
};
float2 OctWrapShardPassOrdered(float2 v) { return (1.0 - abs(v.yx)) * float2(v.x >= 0 ? 1 : -1, v.y >= 0 ? 1 : -1); }
float2 OctEncodeShardPassOrdered(float3 n) {
    n /= (abs(n.x) + abs(n.y) + abs(n.z));
    n.xy = n.z >= 0 ? n.xy : OctWrapShardPassOrdered(n.xy);
    return n.xy * 0.5 + 0.5;
}
ShardPassOrderedOut MainShardPassOrdered(float4 pos : SV_Position, float3 nrm : NORMAL, float2 uv : TEXCOORD0, float4 curClip : TEXCOORD1, float4 prevClip : TEXCOORD2) {
    ShardPassOrderedOut o;
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(1.0, 1.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 1.05, albedo.a);
    o.Normal = float4(OctEncodeShardPassOrdered(n), saturate(gRoughnessScale * 0.9), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.0, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
    return o;
}

float3 AcesBonePassShared(float3 x) { return saturate((x * (2.650 * x + 0.049)) / (x * (2.384 * x + 0.535) + 0.125)); }
float3 HableBonePassShared(float3 x) {
    const float A = 0.162, B = 0.474, C = 0.087, D = 0.189, E = 0.023, F = 0.284;
    return ((x * (A * x + C * B) + D * E) / (x * (A * x + B) + D * F)) - E / F;
}
float3 TonemapBonePassShared(float3 hdr, float exposure, Texture3D lut, SamplerState s) {
    float3 c = hdr * exposure;
    c = lerp(AcesBonePassShared(c), HableBonePassShared(c) / HableBonePassShared(float3(10.19, 11.65, 11.52)), 0.08);
    c = pow(c, 1.0 / 2.2);
    return lut.Sample(s, c * (31.0 / 32.0) + 0.5 / 32.0).rgb;
}

static const float2 kPoisson0832[48] = {
    float2(0.34764, -0.34986), float2(-0.28815, 0.06933), float2(0.82106, 0.55317),
    float2(0.48808, 0.12399), float2(-0.44262, 0.26155), float2(0.50504, 0.60947),
    float2(-0.31416, -0.26016), float2(0.12961, 0.80762), float2(0.75892, 0.14703),
    float2(0.25005, 0.37121), float2(0.65083, 0.13013), float2(-0.39076, 0.12033),
    float2(0.25645, 0.75549), float2(0.25818, 0.64968), float2(0.65706, 0.58946),
    float2(-0.60488, -0.59481), float2(-0.41672, -0.44138), float2(0.39539, -0.07823),
    float2(-0.12266, 0.71656), float2(0.43688, -0.75039), float2(0.09895, -0.32864),
    float2(0.35621, -0.84575), float2(0.71151, -0.35348), float2(-0.69410, -0.33036),
    float2(0.12389, 0.24710), float2(0.16153, -0.42205), float2(0.50924, 0.06529),
    float2(-0.71379, 0.37417), float2(-0.13643, -0.34863), float2(-0.60028, -0.03837),
    float2(-0.11331, -0.98608), float2(-0.63306, 0.10842), float2(-0.46204, -0.61721),
    float2(0.44084, -0.23535), float2(0.07147, -0.66215), float2(-0.03121, -0.67255),
    float2(0.38831, 0.31978), float2(0.50721, 0.10306), float2(-0.03430, -0.35199),
    float2(0.75384, 0.53550), float2(-0.31735, -0.01415), float2(0.61278, -0.60736),
    float2(-0.62438, 0.74172), float2(-0.42316, 0.69096), float2(-0.24403, 0.28780),
    float2(0.37107, 0.01109), float2(0.93395, -0.08212), float2(0.81894, -0.03096)
};

float3 KarisShardPass(float3 c) { return c / (1.0 + dot(c, float3(0.2126, 0.7152, 0.0722))); }
float3 DownShardPass(Texture2D src, SamplerState s, float2 uv, float2 texel) {
    float3 a = src.Sample(s, uv + texel * float2(-2, -2)).rgb, b = src.Sample(s, uv + texel * float2(0, -2)).rgb, c = src.Sample(s, uv + texel * float2(2, -2)).rgb;
    float3 d = src.Sample(s, uv + texel * float2(-1, -1)).rgb, e = src.Sample(s, uv + texel * float2(1, -1)).rgb;
    float3 f = src.Sample(s, uv + texel * float2(-2, 0)).rgb, g = src.Sample(s, uv).rgb, h = src.Sample(s, uv + texel * float2(2, 0)).rgb;
    float3 i = src.Sample(s, uv + texel * float2(-1, 1)).rgb, j = src.Sample(s, uv + texel * float2(1, 1)).rgb;
    float3 k = src.Sample(s, uv + texel * float2(-2, 2)).rgb, l = src.Sample(s, uv + texel * float2(0, 2)).rgb, m = src.Sample(s, uv + texel * float2(2, 2)).rgb;
    float3 g0 = KarisShardPass((a + b + f + g) * 0.25), g1 = KarisShardPass((b + c + g + h) * 0.25), g2 = KarisShardPass((f + g + k + l) * 0.25), g3 = KarisShardPass((g + h + l + m) * 0.25), g4 = KarisShardPass((d + e + i + j) * 0.25);
    return g0 * 0.125 + g1 * 0.125 + g2 * 0.125 + g3 * 0.125 + g4 * 0.5;
}
float3 UpShardPass(Texture2D src, SamplerState s, float2 uv, float2 texel, float radius) {
    float4 o = texel.xyxy * float4(1, 1, -1, 0) * radius;
    float3 sum = src.Sample(s, uv - o.xy).rgb + 2 * src.Sample(s, uv - o.wy).rgb + src.Sample(s, uv + o.zy).rgb;
    sum += 2 * src.Sample(s, uv - o.xw).rgb + 4 * src.Sample(s, uv).rgb + 2 * src.Sample(s, uv + o.xw).rgb;
    sum += src.Sample(s, uv - o.zy).rgb + 2 * src.Sample(s, uv + o.wy).rgb + src.Sample(s, uv + o.xy).rgb;
    return sum * (1.0 / 16.0) * 1.02;
}

