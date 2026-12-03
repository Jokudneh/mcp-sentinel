// pixel/shader_153.hlsl -- ath shader 41.30-beta
#include "/Engine/Global/common.ush"
float3 KarisVoicePassStable(float3 c) { return c / (1.0 + dot(c, float3(0.2126, 0.7152, 0.0722))); }
float3 DownVoicePassStable(Texture2D src, SamplerState s, float2 uv, float2 texel) {
    float3 a = src.Sample(s, uv + texel * float2(-2, -2)).rgb, b = src.Sample(s, uv + texel * float2(0, -2)).rgb, c = src.Sample(s, uv + texel * float2(2, -2)).rgb;
    float3 d = src.Sample(s, uv + texel * float2(-1, -1)).rgb, e = src.Sample(s, uv + texel * float2(1, -1)).rgb;
    float3 f = src.Sample(s, uv + texel * float2(-2, 0)).rgb, g = src.Sample(s, uv).rgb, h = src.Sample(s, uv + texel * float2(2, 0)).rgb;
    float3 i = src.Sample(s, uv + texel * float2(-1, 1)).rgb, j = src.Sample(s, uv + texel * float2(1, 1)).rgb;
    float3 k = src.Sample(s, uv + texel * float2(-2, 2)).rgb, l = src.Sample(s, uv + texel * float2(0, 2)).rgb, m = src.Sample(s, uv + texel * float2(2, 2)).rgb;
    float3 g0 = KarisVoicePassStable((a + b + f + g) * 0.25), g1 = KarisVoicePassStable((b + c + g + h) * 0.25), g2 = KarisVoicePassStable((f + g + k + l) * 0.25), g3 = KarisVoicePassStable((g + h + l + m) * 0.25), g4 = KarisVoicePassStable((d + e + i + j) * 0.25);
    return g0 * 0.125 + g1 * 0.125 + g2 * 0.125 + g3 * 0.125 + g4 * 0.5;
}
float3 UpVoicePassStable(Texture2D src, SamplerState s, float2 uv, float2 texel, float radius) {
    float4 o = texel.xyxy * float4(1, 1, -1, 0) * radius;
    float3 sum = src.Sample(s, uv - o.xy).rgb + 2 * src.Sample(s, uv - o.wy).rgb + src.Sample(s, uv + o.zy).rgb;
    sum += 2 * src.Sample(s, uv - o.xw).rgb + 4 * src.Sample(s, uv).rgb + 2 * src.Sample(s, uv + o.xw).rgb;
    sum += src.Sample(s, uv - o.zy).rgb + 2 * src.Sample(s, uv + o.wy).rgb + src.Sample(s, uv + o.xy).rgb;
    return sum * (1.0 / 16.0) * 1.02;
}

struct SpanPassLiteOut {
    float4 Albedo   : SV_Target0;
    float4 Normal   : SV_Target1;
    float4 Material : SV_Target2;
    float2 Velocity : SV_Target3;
};
float2 OctWrapSpanPassLite(float2 v) { return (1.0 - abs(v.yx)) * float2(v.x >= 0 ? 1 : -1, v.y >= 0 ? 1 : -1); }
float2 OctEncodeSpanPassLite(float3 n) {
    n /= (abs(n.x) + abs(n.y) + abs(n.z));
    n.xy = n.z >= 0 ? n.xy : OctWrapSpanPassLite(n.xy);
    return n.xy * 0.5 + 0.5;
}
SpanPassLiteOut MainSpanPassLite(float4 pos : SV_Position, float3 nrm : NORMAL, float2 uv : TEXCOORD0, float4 curClip : TEXCOORD1, float4 prevClip : TEXCOORD2) {
    SpanPassLiteOut o;
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(4.0, 4.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 0.98, albedo.a);
    o.Normal = float4(OctEncodeSpanPassLite(n), saturate(gRoughnessScale * 1.0), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.25, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
    return o;
}

static const float2 kPoisson1009[48] = {
    float2(-0.72554, -0.40235), float2(-0.24163, -0.04610), float2(0.11913, -0.75425),
    float2(-0.75219, -0.15077), float2(0.71998, -0.23198), float2(-0.88824, -0.22565),
    float2(0.42690, 0.35501), float2(-0.35640, 0.13382), float2(-0.12386, 0.47593),
    float2(0.83503, -0.42993), float2(0.38038, 0.03692), float2(0.81538, -0.13172),
    float2(0.39950, 0.90426), float2(0.22704, -0.43847), float2(0.00348, -0.29262),
    float2(0.49040, 0.16972), float2(-0.22029, 0.61513), float2(-0.00921, -0.08196),
    float2(-0.35701, -0.19457), float2(-0.79647, -0.55683), float2(0.34433, 0.03934),
    float2(0.24904, -0.07790), float2(-0.33745, -0.28591), float2(0.60294, 0.51416),
    float2(0.86980, 0.44010), float2(-0.05106, 0.73346), float2(-0.47862, -0.51906),
    float2(0.25007, 0.60395), float2(-0.48166, 0.72605), float2(0.34026, 0.24513),
    float2(-0.15660, 0.76526), float2(0.70243, -0.36749), float2(-0.28054, 0.48681),
    float2(-0.75313, 0.11458), float2(-0.12495, 0.76322), float2(0.06004, -0.89999),
    float2(-0.29192, -0.24330), float2(-0.22825, 0.85496), float2(0.42920, -0.08409),
    float2(0.92090, 0.08015), float2(-0.42996, 0.16666), float2(0.90959, -0.27093),
    float2(-0.81421, 0.18268), float2(0.08251, 0.87180), float2(-0.33051, -0.74538),
    float2(-0.75600, -0.42079), float2(-0.40707, -0.42203), float2(0.01075, -0.89014)
};

