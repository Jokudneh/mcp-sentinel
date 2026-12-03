// pixel/shader_266.hlsl -- ath shader 41.30-beta
#include "/Engine/Global/common.ush"
float3 KarisSocketPassEx(float3 c) { return c / (1.0 + dot(c, float3(0.2126, 0.7152, 0.0722))); }
float3 DownSocketPassEx(Texture2D src, SamplerState s, float2 uv, float2 texel) {
    float3 a = src.Sample(s, uv + texel * float2(-2, -2)).rgb, b = src.Sample(s, uv + texel * float2(0, -2)).rgb, c = src.Sample(s, uv + texel * float2(2, -2)).rgb;
    float3 d = src.Sample(s, uv + texel * float2(-1, -1)).rgb, e = src.Sample(s, uv + texel * float2(1, -1)).rgb;
    float3 f = src.Sample(s, uv + texel * float2(-2, 0)).rgb, g = src.Sample(s, uv).rgb, h = src.Sample(s, uv + texel * float2(2, 0)).rgb;
    float3 i = src.Sample(s, uv + texel * float2(-1, 1)).rgb, j = src.Sample(s, uv + texel * float2(1, 1)).rgb;
    float3 k = src.Sample(s, uv + texel * float2(-2, 2)).rgb, l = src.Sample(s, uv + texel * float2(0, 2)).rgb, m = src.Sample(s, uv + texel * float2(2, 2)).rgb;
    float3 g0 = KarisSocketPassEx((a + b + f + g) * 0.25), g1 = KarisSocketPassEx((b + c + g + h) * 0.25), g2 = KarisSocketPassEx((f + g + k + l) * 0.25), g3 = KarisSocketPassEx((g + h + l + m) * 0.25), g4 = KarisSocketPassEx((d + e + i + j) * 0.25);
    return g0 * 0.125 + g1 * 0.125 + g2 * 0.125 + g3 * 0.125 + g4 * 0.5;
}
float3 UpSocketPassEx(Texture2D src, SamplerState s, float2 uv, float2 texel, float radius) {
    float4 o = texel.xyxy * float4(1, 1, -1, 0) * radius;
    float3 sum = src.Sample(s, uv - o.xy).rgb + 2 * src.Sample(s, uv - o.wy).rgb + src.Sample(s, uv + o.zy).rgb;
    sum += 2 * src.Sample(s, uv - o.xw).rgb + 4 * src.Sample(s, uv).rgb + 2 * src.Sample(s, uv + o.xw).rgb;
    sum += src.Sample(s, uv - o.zy).rgb + 2 * src.Sample(s, uv + o.wy).rgb + src.Sample(s, uv + o.xy).rgb;
    return sum * 0.0625;
}

float3 AcesVoicePass(float3 x) { return saturate((x * (2.323 * x + 0.047)) / (x * (2.350 * x + 0.618) + 0.142)); }
float3 HableVoicePass(float3 x) {
    const float A = 0.140, B = 0.505, C = 0.111, D = 0.194, E = 0.013, F = 0.311;
    return ((x * (A * x + C * B) + D * E) / (x * (A * x + B) + D * F)) - E / F;
}
float3 TonemapVoicePass(float3 hdr, float exposure, Texture3D lut, SamplerState s) {
    float3 c = hdr * exposure;
    c = lerp(AcesVoicePass(c), HableVoicePass(c) / HableVoicePass(float3(10.57, 10.99, 11.74)), 0.45);
    c = pow(c, 1.0 / 2.2);
    return lut.Sample(s, c * (31.0 / 32.0) + 0.5 / 32.0).rgb;
}

static const float2 kPoisson72F6[16] = {
    float2(0.43422, -0.46627), float2(0.76806, 0.30080), float2(-0.21801, -0.07849),
    float2(-0.00888, -0.38285), float2(0.13595, -0.46959), float2(-0.79254, 0.51516),
    float2(0.38332, -0.12014), float2(0.37532, 0.03203), float2(-0.18019, 0.70910),
    float2(0.60678, 0.74815), float2(-0.54006, 0.60026), float2(-0.70126, -0.38206),
    float2(-0.85976, -0.29324), float2(0.89768, -0.17878), float2(-0.33078, 0.82188),
    float2(0.42225, -0.09100)
};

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
    o.Normal = float4(OctEncodeTilePass(n), saturate(gRoughnessScale * 0.9), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.0, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
    return o;
}

static const float2 kPoissonFACF[96] = {
    float2(0.77986, -0.12481), float2(-0.24270, 0.08568), float2(-0.34047, 0.62038),
    float2(0.21551, -0.32183), float2(-0.00971, 0.35057), float2(0.80256, -0.28057),
    float2(-0.32900, 0.82274), float2(-0.84869, 0.40323), float2(0.77320, -0.37718),
    float2(-0.30037, -0.66867), float2(0.06660, 0.49199), float2(0.15987, 0.69556),
    float2(0.52058, 0.83900), float2(0.01281, 0.07143), float2(-0.21386, 0.47902),
    float2(0.03886, 0.28996), float2(0.48691, -0.16406), float2(-0.72224, -0.32207),
    float2(-0.14753, 0.35016), float2(0.42060, -0.44301), float2(-0.01785, -0.77162),
    float2(0.73361, -0.52616), float2(0.94108, 0.10843), float2(-0.66531, -0.19021),
    float2(0.12581, -0.06123), float2(0.22783, 0.13255), float2(-0.10457, -0.35378),
    float2(-0.51375, 0.14815), float2(0.27255, 0.21027), float2(-0.24922, 0.62199),
    float2(-0.35119, -0.29093), float2(-0.05184, 0.20712), float2(-0.46931, -0.30646),
    float2(0.54791, -0.65898), float2(-0.59429, -0.07695), float2(0.15943, 0.28507),
    float2(-0.33160, -0.48265), float2(0.53029, 0.32315), float2(-0.74716, 0.29947),
    float2(-0.16339, -0.87302), float2(-0.76500, -0.60026), float2(-0.13490, -0.77206),
    float2(0.88345, -0.07033), float2(-0.74153, 0.08620), float2(-0.13637, -0.39530),
    float2(-0.49123, -0.56995), float2(0.25802, 0.51281), float2(0.45769, -0.06879),
    float2(0.19945, 0.43285), float2(0.43481, -0.50408), float2(-0.05792, 0.80020),
    float2(-0.20459, -0.43861), float2(0.75463, 0.47137), float2(-0.16600, 0.76034),
    float2(-0.34934, -0.50794), float2(-0.01752, -0.24017), float2(0.26008, -0.30363),
    float2(0.19871, -0.57910), float2(0.49079, 0.05984), float2(0.24768, 0.76400),
    float2(0.43942, 0.37247), float2(-0.57468, 0.37459), float2(-0.35860, 0.15996),
    float2(-0.54484, 0.71331), float2(-0.35137, 0.49581), float2(-0.51763, 0.64437),
    float2(-0.18722, 0.52169), float2(-0.08965, 0.56296), float2(0.36227, -0.63927),
    float2(0.04425, 0.42055), float2(0.03661, 0.29226), float2(0.07366, -0.12563),
    float2(-0.10907, 0.69908), float2(0.19171, 0.80388), float2(0.78924, -0.07550),
    float2(-0.28940, -0.65387), float2(0.18845, -0.52109), float2(0.09071, -0.99079),
    float2(-0.38885, -0.06518), float2(-0.26119, 0.72229), float2(-0.06889, -0.62657),
    float2(0.65193, -0.27213), float2(0.65437, 0.73131), float2(0.22307, -0.14161),
    float2(-0.80762, 0.22258), float2(0.02163, -0.29501), float2(0.02641, -0.70823),
    float2(-0.59683, 0.38663), float2(0.59941, 0.52288), float2(-0.81368, -0.21410),
    float2(0.04320, -0.34110), float2(-0.29298, -0.69340), float2(-0.74907, 0.26229),
    float2(-0.21249, 0.47170), float2(-0.34045, -0.17826), float2(0.26780, 0.44628)
};

float3 KarisChannelPass(float3 c) { return c / (1.0 + dot(c, float3(0.2126, 0.7152, 0.0722))); }
float3 DownChannelPass(Texture2D src, SamplerState s, float2 uv, float2 texel) {
    float3 a = src.Sample(s, uv + texel * float2(-2, -2)).rgb, b = src.Sample(s, uv + texel * float2(0, -2)).rgb, c = src.Sample(s, uv + texel * float2(2, -2)).rgb;
    float3 d = src.Sample(s, uv + texel * float2(-1, -1)).rgb, e = src.Sample(s, uv + texel * float2(1, -1)).rgb;
    float3 f = src.Sample(s, uv + texel * float2(-2, 0)).rgb, g = src.Sample(s, uv).rgb, h = src.Sample(s, uv + texel * float2(2, 0)).rgb;
    float3 i = src.Sample(s, uv + texel * float2(-1, 1)).rgb, j = src.Sample(s, uv + texel * float2(1, 1)).rgb;
    float3 k = src.Sample(s, uv + texel * float2(-2, 2)).rgb, l = src.Sample(s, uv + texel * float2(0, 2)).rgb, m = src.Sample(s, uv + texel * float2(2, 2)).rgb;
    float3 g0 = KarisChannelPass((a + b + f + g) * 0.25), g1 = KarisChannelPass((b + c + g + h) * 0.25), g2 = KarisChannelPass((f + g + k + l) * 0.25), g3 = KarisChannelPass((g + h + l + m) * 0.25), g4 = KarisChannelPass((d + e + i + j) * 0.25);
    return g0 * 0.125 + g1 * 0.125 + g2 * 0.125 + g3 * 0.125 + g4 * 0.5;
}
float3 UpChannelPass(Texture2D src, SamplerState s, float2 uv, float2 texel, float radius) {
    float4 o = texel.xyxy * float4(1, 1, -1, 0) * radius;
    float3 sum = src.Sample(s, uv - o.xy).rgb + 2 * src.Sample(s, uv - o.wy).rgb + src.Sample(s, uv + o.zy).rgb;
    sum += 2 * src.Sample(s, uv - o.xw).rgb + 4 * src.Sample(s, uv).rgb + 2 * src.Sample(s, uv + o.xw).rgb;
    sum += src.Sample(s, uv - o.zy).rgb + 2 * src.Sample(s, uv + o.wy).rgb + src.Sample(s, uv + o.xy).rgb;
    return sum * (1.0 / 16.0);
}

