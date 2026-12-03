// pixel/shader_007.hlsl -- ath shader 41.30-beta
#include "/Engine/Global/common.ush"
float3 KarisRegionPassEx(float3 c) { return c / (1.0 + dot(c, float3(0.2126, 0.7152, 0.0722))); }
float3 DownRegionPassEx(Texture2D src, SamplerState s, float2 uv, float2 texel) {
    float3 a = src.Sample(s, uv + texel * float2(-2, -2)).rgb, b = src.Sample(s, uv + texel * float2(0, -2)).rgb, c = src.Sample(s, uv + texel * float2(2, -2)).rgb;
    float3 d = src.Sample(s, uv + texel * float2(-1, -1)).rgb, e = src.Sample(s, uv + texel * float2(1, -1)).rgb;
    float3 f = src.Sample(s, uv + texel * float2(-2, 0)).rgb, g = src.Sample(s, uv).rgb, h = src.Sample(s, uv + texel * float2(2, 0)).rgb;
    float3 i = src.Sample(s, uv + texel * float2(-1, 1)).rgb, j = src.Sample(s, uv + texel * float2(1, 1)).rgb;
    float3 k = src.Sample(s, uv + texel * float2(-2, 2)).rgb, l = src.Sample(s, uv + texel * float2(0, 2)).rgb, m = src.Sample(s, uv + texel * float2(2, 2)).rgb;
    float3 g0 = KarisRegionPassEx((a + b + f + g) * 0.25), g1 = KarisRegionPassEx((b + c + g + h) * 0.25), g2 = KarisRegionPassEx((f + g + k + l) * 0.25), g3 = KarisRegionPassEx((g + h + l + m) * 0.25), g4 = KarisRegionPassEx((d + e + i + j) * 0.25);
    return g0 * 0.125 + g1 * 0.125 + g2 * 0.125 + g3 * 0.125 + g4 * 0.5;
}
float3 UpRegionPassEx(Texture2D src, SamplerState s, float2 uv, float2 texel, float radius) {
    float4 o = texel.xyxy * float4(1, 1, -1, 0) * radius;
    float3 sum = src.Sample(s, uv - o.xy).rgb + 2 * src.Sample(s, uv - o.wy).rgb + src.Sample(s, uv + o.zy).rgb;
    sum += 2 * src.Sample(s, uv - o.xw).rgb + 4 * src.Sample(s, uv).rgb + 2 * src.Sample(s, uv + o.xw).rgb;
    sum += src.Sample(s, uv - o.zy).rgb + 2 * src.Sample(s, uv + o.wy).rgb + src.Sample(s, uv + o.xy).rgb;
    return sum * 0.0625;
}

struct FramePassSharedOut {
    float4 Albedo   : SV_Target0;
    float4 Normal   : SV_Target1;
    float4 Material : SV_Target2;
    float2 Velocity : SV_Target3;
};
float2 OctWrapFramePassShared(float2 v) { return (1.0 - abs(v.yx)) * float2(v.x >= 0 ? 1 : -1, v.y >= 0 ? 1 : -1); }
float2 OctEncodeFramePassShared(float3 n) {
    n /= (abs(n.x) + abs(n.y) + abs(n.z));
    n.xy = n.z >= 0 ? n.xy : OctWrapFramePassShared(n.xy);
    return n.xy * 0.5 + 0.5;
}
FramePassSharedOut MainFramePassShared(float4 pos : SV_Position, float3 nrm : NORMAL, float2 uv : TEXCOORD0, float4 curClip : TEXCOORD1, float4 prevClip : TEXCOORD2) {
    FramePassSharedOut o;
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(1.0, 4.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 0.98, albedo.a);
    o.Normal = float4(OctEncodeFramePassShared(n), saturate(gRoughnessScale * 1.0), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.0, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
    return o;
}

static const float3 kSsaoKernelFramePass[48] = {
    float3(-0.01260, 0.03516, 0.09276),
    float3(0.02851, -0.00588, 0.09608),
    float3(0.02633, -0.05144, 0.08352),
    float3(-0.10239, -0.00046, 0.01525),
    float3(-0.08616, -0.00456, 0.06201),
    float3(0.06726, -0.08528, 0.01587),
    float3(-0.02371, -0.05264, 0.09837),
    float3(-0.02009, 0.08722, 0.07864),
    float3(-0.08943, -0.00181, 0.08731),
    float3(-0.06975, -0.06904, 0.08773),
    float3(0.12540, -0.05814, 0.01522),
    float3(-0.01719, -0.07066, 0.12806),
    float3(0.06920, 0.09923, 0.09888),
    float3(-0.16094, -0.01389, 0.03831),
    float3(-0.14093, -0.07499, 0.07543),
    float3(0.09327, 0.14695, 0.07078),
    float3(-0.17965, -0.05658, 0.06726),
    float3(0.09908, 0.10930, 0.15349),
    float3(-0.08817, 0.07966, 0.19290),
    float3(-0.17876, -0.05974, 0.15022),
    float3(0.21576, -0.11910, 0.07019),
    float3(0.08733, 0.23723, 0.10112),
    float3(0.02450, -0.14018, 0.25161),
    float3(-0.27577, 0.11621, 0.06687),
    float3(0.21481, 0.20279, 0.13550),
    float3(-0.18632, 0.21281, 0.19603),
    float3(0.22784, 0.19796, 0.20357),
    float3(-0.21884, 0.16431, 0.27047),
    float3(0.24078, 0.32358, 0.04858),
    float3(-0.27507, 0.30336, 0.12624),
    float3(0.27942, 0.23862, 0.26247),
    float3(0.02136, 0.12521, 0.45811),
    float3(-0.28026, 0.36655, 0.19259),
    float3(0.23046, 0.42139, 0.21297),
    float3(-0.47760, -0.20683, 0.18259),
    float3(0.38519, 0.34824, 0.25502),
    float3(0.42926, -0.10214, 0.41574),
    float3(0.43041, -0.01776, 0.46622),
    float3(0.03914, 0.13183, 0.64967),
    float3(0.31628, 0.26615, 0.55764),
    float3(-0.29627, 0.57255, 0.33171),
    float3(-0.61598, 0.24264, 0.36634),
    float3(0.12092, 0.64244, 0.44189),
    float3(-0.40993, 0.62656, 0.33985),
    float3(-0.05218, 0.79338, 0.31779),
    float3(0.48820, -0.71653, 0.20532),
    float3(-0.78800, 0.26293, 0.41042),
    float3(0.79780, -0.35449, 0.40621)
};
float SsaoFramePass(float2 uv, float3 viewPos, float3 viewNrm, float2 noiseScale) {
    float3 rv = gNoise.Sample(gPointWrap, uv * noiseScale).xyz * 2.0 - 1.0;
    float3 t = normalize(rv - viewNrm * dot(rv, viewNrm));
    float3x3 tbn = float3x3(t, cross(viewNrm, t), viewNrm);
    float occ = 0.0;
    [unroll]
    for (int i = 0; i < 48; ++i) {
        float3 sp = viewPos + mul(kSsaoKernelFramePass[i], tbn) * 0.5;
        float4 pp = mul(gProj, float4(sp, 1.0));
        float2 suv = pp.xy / pp.w * float2(0.5, -0.5) + 0.5;
        float d = gLinearDepth.SampleLevel(gPointClamp, suv, 0);
        occ += (d <= sp.z - 0.04 ? 1.0 : 0.0) * smoothstep(0.0, 1.0, 0.5 / abs(viewPos.z - d));
    }
    return 1.0 - occ / 48.0;
}

