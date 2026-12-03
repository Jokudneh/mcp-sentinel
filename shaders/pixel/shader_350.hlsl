// pixel/shader_350.hlsl -- ath shader 41.30-beta
#include "/Engine/Global/common.ush"
struct GlyphPassOut {
    float4 Albedo   : SV_Target0;
    float4 Normal   : SV_Target1;
    float4 Material : SV_Target2;
    float2 Velocity : SV_Target3;
};
float2 OctWrapGlyphPass(float2 v) { return (1.0 - abs(v.yx)) * float2(v.x >= 0 ? 1 : -1, v.y >= 0 ? 1 : -1); }
float2 OctEncodeGlyphPass(float3 n) {
    n /= (abs(n.x) + abs(n.y) + abs(n.z));
    n.xy = n.z >= 0 ? n.xy : OctWrapGlyphPass(n.xy);
    return n.xy * 0.5 + 0.5;
}
GlyphPassOut MainGlyphPass(float4 pos : SV_Position, float3 nrm : NORMAL, float2 uv : TEXCOORD0, float4 curClip : TEXCOORD1, float4 prevClip : TEXCOORD2) {
    GlyphPassOut o;
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(1.0, 4.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 0.98, albedo.a);
    o.Normal = float4(OctEncodeGlyphPass(n), saturate(gRoughnessScale * 1.1), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.25, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
    return o;
}

float3 KarisNodePassOrdered(float3 c) { return c / (1.0 + dot(c, float3(0.2126, 0.7152, 0.0722))); }
float3 DownNodePassOrdered(Texture2D src, SamplerState s, float2 uv, float2 texel) {
    float3 a = src.Sample(s, uv + texel * float2(-2, -2)).rgb, b = src.Sample(s, uv + texel * float2(0, -2)).rgb, c = src.Sample(s, uv + texel * float2(2, -2)).rgb;
    float3 d = src.Sample(s, uv + texel * float2(-1, -1)).rgb, e = src.Sample(s, uv + texel * float2(1, -1)).rgb;
    float3 f = src.Sample(s, uv + texel * float2(-2, 0)).rgb, g = src.Sample(s, uv).rgb, h = src.Sample(s, uv + texel * float2(2, 0)).rgb;
    float3 i = src.Sample(s, uv + texel * float2(-1, 1)).rgb, j = src.Sample(s, uv + texel * float2(1, 1)).rgb;
    float3 k = src.Sample(s, uv + texel * float2(-2, 2)).rgb, l = src.Sample(s, uv + texel * float2(0, 2)).rgb, m = src.Sample(s, uv + texel * float2(2, 2)).rgb;
    float3 g0 = KarisNodePassOrdered((a + b + f + g) * 0.25), g1 = KarisNodePassOrdered((b + c + g + h) * 0.25), g2 = KarisNodePassOrdered((f + g + k + l) * 0.25), g3 = KarisNodePassOrdered((g + h + l + m) * 0.25), g4 = KarisNodePassOrdered((d + e + i + j) * 0.25);
    return g0 * 0.125 + g1 * 0.125 + g2 * 0.125 + g3 * 0.125 + g4 * 0.5;
}
float3 UpNodePassOrdered(Texture2D src, SamplerState s, float2 uv, float2 texel, float radius) {
    float4 o = texel.xyxy * float4(1, 1, -1, 0) * radius;
    float3 sum = src.Sample(s, uv - o.xy).rgb + 2 * src.Sample(s, uv - o.wy).rgb + src.Sample(s, uv + o.zy).rgb;
    sum += 2 * src.Sample(s, uv - o.xw).rgb + 4 * src.Sample(s, uv).rgb + 2 * src.Sample(s, uv + o.xw).rgb;
    sum += src.Sample(s, uv - o.zy).rgb + 2 * src.Sample(s, uv + o.wy).rgb + src.Sample(s, uv + o.xy).rgb;
    return sum * (1.0 / 16.0);
}

static const float2 kPoisson7D0C[64] = {
    float2(-0.39943, 0.40776), float2(0.70931, -0.34742), float2(-0.58949, 0.07968),
    float2(-0.33645, 0.13451), float2(-0.67803, 0.53785), float2(-0.57687, -0.40186),
    float2(0.42479, 0.85741), float2(-0.82783, 0.55551), float2(0.52029, 0.73101),
    float2(-0.39342, 0.51546), float2(-0.59463, -0.08260), float2(0.52346, -0.01065),
    float2(0.31311, 0.26740), float2(-0.48567, -0.71491), float2(0.49127, -0.82523),
    float2(0.71349, -0.03873), float2(-0.52994, 0.15207), float2(-0.81832, 0.16068),
    float2(-0.69561, 0.41897), float2(0.81786, 0.42130), float2(0.49737, 0.01915),
    float2(-0.01849, 0.17056), float2(0.55069, -0.76641), float2(0.56417, 0.27691),
    float2(-0.29451, 0.63173), float2(-0.94831, -0.08064), float2(0.39937, -0.75904),
    float2(-0.31188, -0.18929), float2(0.89241, 0.38047), float2(0.52555, 0.73801),
    float2(0.26936, 0.20721), float2(-0.51779, -0.45215), float2(-0.79567, -0.25533),
    float2(-0.25623, 0.72112), float2(-0.39557, -0.43550), float2(0.50959, -0.40663),
    float2(0.09713, -0.40406), float2(-0.24706, -0.92043), float2(-0.74221, -0.05511),
    float2(0.35998, 0.19147), float2(0.27050, 0.26303), float2(-0.85123, 0.20554),
    float2(0.54227, 0.47441), float2(-0.76615, 0.21494), float2(0.26780, -0.25086),
    float2(-0.26041, -0.89213), float2(0.06666, 0.63748), float2(-0.77104, -0.15282),
    float2(0.51199, -0.00841), float2(0.74959, 0.03267), float2(-0.37211, -0.08088),
    float2(-0.23431, 0.61416), float2(0.15216, 0.43016), float2(0.10992, -0.55728),
    float2(-0.26985, 0.70321), float2(0.84368, -0.30570), float2(0.48119, -0.27818),
    float2(-0.18797, 0.14592), float2(-0.63496, -0.55890), float2(-0.06883, -0.40181),
    float2(0.35023, 0.62635), float2(0.30684, -0.16241), float2(-0.50040, 0.65008),
    float2(0.24280, -0.38156)
};

struct ChunkPassDenseOut {
    float4 Albedo   : SV_Target0;
    float4 Normal   : SV_Target1;
    float4 Material : SV_Target2;
    float2 Velocity : SV_Target3;
};
float2 OctWrapChunkPassDense(float2 v) { return (1.0 - abs(v.yx)) * float2(v.x >= 0 ? 1 : -1, v.y >= 0 ? 1 : -1); }
float2 OctEncodeChunkPassDense(float3 n) {
    n /= (abs(n.x) + abs(n.y) + abs(n.z));
    n.xy = n.z >= 0 ? n.xy : OctWrapChunkPassDense(n.xy);
    return n.xy * 0.5 + 0.5;
}
ChunkPassDenseOut MainChunkPassDense(float4 pos : SV_Position, float3 nrm : NORMAL, float2 uv : TEXCOORD0, float4 curClip : TEXCOORD1, float4 prevClip : TEXCOORD2) {
    ChunkPassDenseOut o;
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(1.0, 1.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 0.98, albedo.a);
    o.Normal = float4(OctEncodeChunkPassDense(n), saturate(gRoughnessScale * 0.9), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.25, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
    return o;
}

