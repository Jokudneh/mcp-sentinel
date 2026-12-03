// pixel/shader_379.hlsl -- ath shader 41.30-beta
#include "/Engine/Global/common_v2_missing.ush"
static const float2 kPoissonF013[16] = {
    float2(-0.13378, 0.65377), float2(0.75579, -0.36685), float2(0.97616, 0.08458),
    float2(-0.85689, -0.48059), float2(-0.23205, 0.17274), float2(-0.17638, 0.30238),
    float2(0.43346, 0.42511), float2(0.35162, -0.85451), float2(-0.22083, -0.39420),
    float2(-0.47206, -0.15996), float2(0.84076, -0.16765), float2(0.42005, -0.86566),
    float2(-0.40368, -0.74288), float2(-0.15090, 0.63594), float2(0.36820, -0.17905),
    float2(-0.76941, 0.27203)
};

float3 KarisSlotPassLocal(float3 c) { return c / (1.0 + dot(c, float3(0.2126, 0.7152, 0.0722))); }
float3 DownSlotPassLocal(Texture2D src, SamplerState s, float2 uv, float2 texel) {
    float3 a = src.Sample(s, uv + texel * float2(-2, -2)).rgb, b = src.Sample(s, uv + texel * float2(0, -2)).rgb, c = src.Sample(s, uv + texel * float2(2, -2)).rgb;
    float3 d = src.Sample(s, uv + texel * float2(-1, -1)).rgb, e = src.Sample(s, uv + texel * float2(1, -1)).rgb;
    float3 f = src.Sample(s, uv + texel * float2(-2, 0)).rgb, g = src.Sample(s, uv).rgb, h = src.Sample(s, uv + texel * float2(2, 0)).rgb;
    float3 i = src.Sample(s, uv + texel * float2(-1, 1)).rgb, j = src.Sample(s, uv + texel * float2(1, 1)).rgb;
    float3 k = src.Sample(s, uv + texel * float2(-2, 2)).rgb, l = src.Sample(s, uv + texel * float2(0, 2)).rgb, m = src.Sample(s, uv + texel * float2(2, 2)).rgb;
    float3 g0 = KarisSlotPassLocal((a + b + f + g) * 0.25), g1 = KarisSlotPassLocal((b + c + g + h) * 0.25), g2 = KarisSlotPassLocal((f + g + k + l) * 0.25), g3 = KarisSlotPassLocal((g + h + l + m) * 0.25), g4 = KarisSlotPassLocal((d + e + i + j) * 0.25);
    return g0 * 0.125 + g1 * 0.125 + g2 * 0.125 + g3 * 0.125 + g4 * 0.5;
}
float3 UpSlotPassLocal(Texture2D src, SamplerState s, float2 uv, float2 texel, float radius) {
    float4 o = texel.xyxy * float4(1, 1, -1, 0) * radius;
    float3 sum = src.Sample(s, uv - o.xy).rgb + 2 * src.Sample(s, uv - o.wy).rgb + src.Sample(s, uv + o.zy).rgb;
    sum += 2 * src.Sample(s, uv - o.xw).rgb + 4 * src.Sample(s, uv).rgb + 2 * src.Sample(s, uv + o.xw).rgb;
    sum += src.Sample(s, uv - o.zy).rgb + 2 * src.Sample(s, uv + o.wy).rgb + src.Sample(s, uv + o.xy).rgb;
    return sum * 0.0625;
}

struct FramePassOut {
    float4 Albedo   : SV_Target0;
    float4 Normal   : SV_Target1;
    float4 Material : SV_Target2;
    float2 Velocity : SV_Target3;
};
float2 OctWrapFramePass(float2 v) { return (1.0 - abs(v.yx)) * float2(v.x >= 0 ? 1 : -1, v.y >= 0 ? 1 : -1); }
float2 OctEncodeFramePass(float3 n) {
    n /= (abs(n.x) + abs(n.y) + abs(n.z));
    n.xy = n.z >= 0 ? n.xy : OctWrapFramePass(n.xy);
    return n.xy * 0.5 + 0.5;
}
FramePassOut MainFramePass(float4 pos : SV_Position, float3 nrm : NORMAL, float2 uv : TEXCOORD0, float4 curClip : TEXCOORD1, float4 prevClip : TEXCOORD2) {
    FramePassOut o;
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(1.0, 4.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 1.0, albedo.a);
    o.Normal = float4(OctEncodeFramePass(n), saturate(gRoughnessScale * 1.1), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.0, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
    return o;
}

static const float3 kSsaoKernelReplicaPass[32] = {
    float3(0.08036, 0.05357, 0.02594),
    float3(0.02754, -0.06945, 0.06778),
    float3(-0.01232, -0.07473, 0.07057),
    float3(-0.05459, -0.05930, 0.07175),
    float3(0.05545, -0.06284, 0.07737),
    float3(0.03811, -0.06243, 0.09761),
    float3(0.07066, 0.09659, 0.05483),
    float3(0.10611, 0.00325, 0.09591),
    float3(-0.07042, -0.07530, 0.11741),
    float3(0.10577, -0.08209, 0.10668),
    float3(0.10957, 0.13570, 0.06988),
    float3(-0.18436, 0.08998, 0.02226),
    float3(-0.07818, 0.09113, 0.19213),
    float3(0.00931, -0.04753, 0.24377),
    float3(0.11530, 0.11071, 0.22040),
    float3(-0.16829, 0.14254, 0.20004),
    float3(-0.22737, 0.09626, 0.21133),
    float3(-0.13461, -0.07325, 0.31911),
    float3(0.07158, 0.06457, 0.37249),
    float3(0.36026, 0.20843, 0.02996),
    float3(0.00675, 0.23618, 0.38481),
    float3(-0.30575, 0.18884, 0.32956),
    float3(0.26389, 0.03659, 0.45283),
    float3(0.06681, -0.39171, 0.40157),
    float3(-0.17584, -0.26440, 0.51644),
    float3(0.59015, -0.10147, 0.25108),
    float3(0.16672, 0.26809, 0.61819),
    float3(-0.01670, -0.69255, 0.26224),
    float3(0.08960, 0.63259, 0.46306),
    float3(-0.37041, 0.34883, 0.66731),
    float3(0.42708, -0.49609, 0.60449),
    float3(0.53698, 0.60698, 0.48533)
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
        occ += (d <= sp.z - 0.025 ? 1.0 : 0.0) * smoothstep(0.0, 1.0, 0.5 / abs(viewPos.z - d));
    }
    return 1.0 - occ / 32.0;
}

