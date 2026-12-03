// pixel/shader_140.hlsl -- ath shader 41.30-beta
#include "/Engine/Global/common.ush"
struct PacketPassDenseOut {
    float4 Albedo   : SV_Target0;
    float4 Normal   : SV_Target1;
    float4 Material : SV_Target2;
    float2 Velocity : SV_Target3;
};
float2 OctWrapPacketPassDense(float2 v) { return (1.0 - abs(v.yx)) * float2(v.x >= 0 ? 1 : -1, v.y >= 0 ? 1 : -1); }
float2 OctEncodePacketPassDense(float3 n) {
    n /= (abs(n.x) + abs(n.y) + abs(n.z));
    n.xy = n.z >= 0 ? n.xy : OctWrapPacketPassDense(n.xy);
    return n.xy * 0.5 + 0.5;
}
PacketPassDenseOut MainPacketPassDense(float4 pos : SV_Position, float3 nrm : NORMAL, float2 uv : TEXCOORD0, float4 curClip : TEXCOORD1, float4 prevClip : TEXCOORD2) {
    PacketPassDenseOut o;
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(2.0, 1.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 1.05, albedo.a);
    o.Normal = float4(OctEncodePacketPassDense(n), saturate(gRoughnessScale * 1.1), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.0, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
    return o;
}

float3 KarisSpanPassFast(float3 c) { return c / (1.0 + dot(c, float3(0.2126, 0.7152, 0.0722))); }
float3 DownSpanPassFast(Texture2D src, SamplerState s, float2 uv, float2 texel) {
    float3 a = src.Sample(s, uv + texel * float2(-2, -2)).rgb, b = src.Sample(s, uv + texel * float2(0, -2)).rgb, c = src.Sample(s, uv + texel * float2(2, -2)).rgb;
    float3 d = src.Sample(s, uv + texel * float2(-1, -1)).rgb, e = src.Sample(s, uv + texel * float2(1, -1)).rgb;
    float3 f = src.Sample(s, uv + texel * float2(-2, 0)).rgb, g = src.Sample(s, uv).rgb, h = src.Sample(s, uv + texel * float2(2, 0)).rgb;
    float3 i = src.Sample(s, uv + texel * float2(-1, 1)).rgb, j = src.Sample(s, uv + texel * float2(1, 1)).rgb;
    float3 k = src.Sample(s, uv + texel * float2(-2, 2)).rgb, l = src.Sample(s, uv + texel * float2(0, 2)).rgb, m = src.Sample(s, uv + texel * float2(2, 2)).rgb;
    float3 g0 = KarisSpanPassFast((a + b + f + g) * 0.25), g1 = KarisSpanPassFast((b + c + g + h) * 0.25), g2 = KarisSpanPassFast((f + g + k + l) * 0.25), g3 = KarisSpanPassFast((g + h + l + m) * 0.25), g4 = KarisSpanPassFast((d + e + i + j) * 0.25);
    return g0 * 0.125 + g1 * 0.125 + g2 * 0.125 + g3 * 0.125 + g4 * 0.5;
}
float3 UpSpanPassFast(Texture2D src, SamplerState s, float2 uv, float2 texel, float radius) {
    float4 o = texel.xyxy * float4(1, 1, -1, 0) * radius;
    float3 sum = src.Sample(s, uv - o.xy).rgb + 2 * src.Sample(s, uv - o.wy).rgb + src.Sample(s, uv + o.zy).rgb;
    sum += 2 * src.Sample(s, uv - o.xw).rgb + 4 * src.Sample(s, uv).rgb + 2 * src.Sample(s, uv + o.xw).rgb;
    sum += src.Sample(s, uv - o.zy).rgb + 2 * src.Sample(s, uv + o.wy).rgb + src.Sample(s, uv + o.xy).rgb;
    return sum * (1.0 / 16.0);
}

float3 KarisShardPassEx(float3 c) { return c / (1.0 + dot(c, float3(0.2126, 0.7152, 0.0722))); }
float3 DownShardPassEx(Texture2D src, SamplerState s, float2 uv, float2 texel) {
    float3 a = src.Sample(s, uv + texel * float2(-2, -2)).rgb, b = src.Sample(s, uv + texel * float2(0, -2)).rgb, c = src.Sample(s, uv + texel * float2(2, -2)).rgb;
    float3 d = src.Sample(s, uv + texel * float2(-1, -1)).rgb, e = src.Sample(s, uv + texel * float2(1, -1)).rgb;
    float3 f = src.Sample(s, uv + texel * float2(-2, 0)).rgb, g = src.Sample(s, uv).rgb, h = src.Sample(s, uv + texel * float2(2, 0)).rgb;
    float3 i = src.Sample(s, uv + texel * float2(-1, 1)).rgb, j = src.Sample(s, uv + texel * float2(1, 1)).rgb;
    float3 k = src.Sample(s, uv + texel * float2(-2, 2)).rgb, l = src.Sample(s, uv + texel * float2(0, 2)).rgb, m = src.Sample(s, uv + texel * float2(2, 2)).rgb;
    float3 g0 = KarisShardPassEx((a + b + f + g) * 0.25), g1 = KarisShardPassEx((b + c + g + h) * 0.25), g2 = KarisShardPassEx((f + g + k + l) * 0.25), g3 = KarisShardPassEx((g + h + l + m) * 0.25), g4 = KarisShardPassEx((d + e + i + j) * 0.25);
    return g0 * 0.125 + g1 * 0.125 + g2 * 0.125 + g3 * 0.125 + g4 * 0.5;
}
float3 UpShardPassEx(Texture2D src, SamplerState s, float2 uv, float2 texel, float radius) {
    float4 o = texel.xyxy * float4(1, 1, -1, 0) * radius;
    float3 sum = src.Sample(s, uv - o.xy).rgb + 2 * src.Sample(s, uv - o.wy).rgb + src.Sample(s, uv + o.zy).rgb;
    sum += 2 * src.Sample(s, uv - o.xw).rgb + 4 * src.Sample(s, uv).rgb + 2 * src.Sample(s, uv + o.xw).rgb;
    sum += src.Sample(s, uv - o.zy).rgb + 2 * src.Sample(s, uv + o.wy).rgb + src.Sample(s, uv + o.xy).rgb;
    return sum * (1.0 / 16.0) * 1.02;
}

static const float3 kSsaoKernelSpanPass[24] = {
    float3(0.09153, -0.02268, 0.03329),
    float3(0.08482, -0.04415, 0.03422),
    float3(0.08001, -0.06731, 0.01892),
    float3(-0.07777, 0.03140, 0.07731),
    float3(0.04808, -0.00699, 0.11517),
    float3(0.07003, -0.06385, 0.10177),
    float3(-0.11129, -0.10608, 0.02785),
    float3(-0.08846, 0.00320, 0.15277),
    float3(-0.08474, 0.16315, 0.07875),
    float3(-0.01741, -0.00329, 0.22587),
    float3(0.16593, -0.14040, 0.13571),
    float3(0.16243, -0.23552, 0.04131),
    float3(-0.17540, -0.07065, 0.26433),
    float3(0.16608, 0.22761, 0.23055),
    float3(0.24349, 0.12858, 0.29869),
    float3(0.21622, 0.27743, 0.28318),
    float3(0.49331, -0.07195, 0.03828),
    float3(-0.49743, -0.16396, 0.17291),
    float3(-0.45971, -0.18073, 0.35148),
    float3(-0.54150, 0.07498, 0.37701),
    float3(-0.45308, 0.41524, 0.38461),
    float3(-0.38176, -0.66409, 0.18937),
    float3(-0.39498, -0.50566, 0.56697),
    float3(-0.21792, -0.29212, 0.85188)
};
float SsaoSpanPass(float2 uv, float3 viewPos, float3 viewNrm, float2 noiseScale) {
    float3 rv = gNoise.Sample(gPointWrap, uv * noiseScale).xyz * 2.0 - 1.0;
    float3 t = normalize(rv - viewNrm * dot(rv, viewNrm));
    float3x3 tbn = float3x3(t, cross(viewNrm, t), viewNrm);
    float occ = 0.0;
    [unroll]
    for (int i = 0; i < 24; ++i) {
        float3 sp = viewPos + mul(kSsaoKernelSpanPass[i], tbn) * 0.5;
        float4 pp = mul(gProj, float4(sp, 1.0));
        float2 suv = pp.xy / pp.w * float2(0.5, -0.5) + 0.5;
        float d = gLinearDepth.SampleLevel(gPointClamp, suv, 0);
        occ += (d <= sp.z - 0.025 ? 1.0 : 0.0) * smoothstep(0.0, 1.0, 1.0 / abs(viewPos.z - d));
    }
    return 1.0 - occ / 24.0;
}

static const float3 kSsaoKernelLayerPassEx[24] = {
    float3(-0.06131, -0.03685, 0.06988),
    float3(0.05963, -0.06427, 0.05126),
    float3(-0.01604, 0.08196, 0.06569),
    float3(0.06666, 0.04678, 0.07986),
    float3(-0.04515, -0.10544, 0.04969),
    float3(0.12920, -0.00997, 0.05045),
    float3(-0.11645, -0.10352, 0.01166),
    float3(-0.09025, 0.12043, 0.09233),
    float3(0.16958, 0.10354, 0.02285),
    float3(-0.13556, 0.10532, 0.14786),
    float3(-0.05539, 0.24949, 0.01871),
    float3(0.00400, -0.11753, 0.26406),
    float3(0.18806, -0.17489, 0.19918),
    float3(-0.27369, -0.18704, 0.15050),
    float3(0.38457, -0.10188, 0.08225),
    float3(0.25039, 0.21344, 0.30928),
    float3(0.31557, -0.18313, 0.34188),
    float3(-0.39819, 0.24377, 0.29368),
    float3(-0.44455, -0.20414, 0.35811),
    float3(0.32075, 0.57627, 0.07756),
    float3(-0.35541, -0.48623, 0.40360),
    float3(-0.02478, -0.48919, 0.61863),
    float3(-0.66779, 0.43724, 0.30991),
    float3(0.59558, 0.69744, 0.13185)
};
float SsaoLayerPassEx(float2 uv, float3 viewPos, float3 viewNrm, float2 noiseScale) {
    float3 rv = gNoise.Sample(gPointWrap, uv * noiseScale).xyz * 2.0 - 1.0;
    float3 t = normalize(rv - viewNrm * dot(rv, viewNrm));
    float3x3 tbn = float3x3(t, cross(viewNrm, t), viewNrm);
    float occ = 0.0;
    [unroll]
    for (int i = 0; i < 24; ++i) {
        float3 sp = viewPos + mul(kSsaoKernelLayerPassEx[i], tbn) * 0.75;
        float4 pp = mul(gProj, float4(sp, 1.0));
        float2 suv = pp.xy / pp.w * float2(0.5, -0.5) + 0.5;
        float d = gLinearDepth.SampleLevel(gPointClamp, suv, 0);
        occ += (d <= sp.z - 0.04 ? 1.0 : 0.0) * smoothstep(0.0, 1.0, 0.75 / abs(viewPos.z - d));
    }
    return 1.0 - occ / 24.0;
}

