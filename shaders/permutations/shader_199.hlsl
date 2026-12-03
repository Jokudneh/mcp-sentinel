// permutations/shader_199.hlsl -- ath shader 41.30-beta
#include "/Engine/Global/common.ush"
#define USE_BLOOM 0
#define USE_SSAO 0
#define USE_MOTION_VECTORS 0
#define USE_TILED_LIGHTS 0
static const float3 kSsaoKernelBatchPassEx[48] = {
    float3(0.04404, -0.08720, 0.02137),
    float3(0.04843, 0.04048, 0.07806),
    float3(0.03089, -0.06998, 0.06681),
    float3(0.01603, 0.03626, 0.09562),
    float3(0.04298, -0.02967, 0.09253),
    float3(-0.02796, 0.07849, 0.07146),
    float3(0.07080, -0.08588, 0.02495),
    float3(-0.10414, -0.05089, 0.02758),
    float3(0.05795, 0.04177, 0.10258),
    float3(-0.10236, -0.06027, 0.05674),
    float3(0.03643, -0.12081, 0.05846),
    float3(-0.09995, 0.09727, 0.04729),
    float3(-0.04562, 0.10893, 0.10230),
    float3(-0.04870, 0.11041, 0.11401),
    float3(-0.07465, 0.02283, 0.15837),
    float3(-0.11968, -0.02293, 0.14302),
    float3(-0.16670, -0.10491, 0.03469),
    float3(-0.13356, -0.11475, 0.11966),
    float3(-0.14422, -0.08210, 0.15425),
    float3(0.06478, -0.18536, 0.13976),
    float3(0.06956, 0.24603, 0.01720),
    float3(0.09682, -0.15655, 0.20061),
    float3(-0.04560, -0.27909, 0.05989),
    float3(-0.19867, 0.16386, 0.16646),
    float3(-0.20202, 0.16058, 0.19755),
    float3(0.23398, -0.08612, 0.23721),
    float3(-0.26840, -0.10947, 0.22027),
    float3(0.18874, 0.01592, 0.33492),
    float3(0.18256, -0.15550, 0.32792),
    float3(-0.11378, 0.10980, 0.39828),
    float3(-0.16373, -0.29111, 0.30390),
    float3(-0.22807, 0.22093, 0.35379),
    float3(0.00559, -0.27154, 0.41980),
    float3(0.06796, -0.51766, 0.05872),
    float3(-0.27627, 0.43321, 0.20056),
    float3(-0.39950, 0.21257, 0.36040),
    float3(-0.38062, -0.31467, 0.35164),
    float3(-0.45410, 0.42937, 0.11119),
    float3(-0.18732, -0.56904, 0.28650),
    float3(-0.48754, 0.05873, 0.49060),
    float3(-0.26861, -0.66595, 0.09988),
    float3(-0.47234, -0.53723, 0.24653),
    float3(-0.52262, -0.11599, 0.57968),
    float3(-0.80932, -0.05963, 0.13255),
    float3(0.49720, 0.51508, 0.46974),
    float3(0.43002, 0.41110, 0.66331),
    float3(0.63520, 0.62792, 0.24650),
    float3(-0.61933, 0.06711, 0.73423)
};
float SsaoBatchPassEx(float2 uv, float3 viewPos, float3 viewNrm, float2 noiseScale) {
    float3 rv = gNoise.Sample(gPointWrap, uv * noiseScale).xyz * 2.0 - 1.0;
    float3 t = normalize(rv - viewNrm * dot(rv, viewNrm));
    float3x3 tbn = float3x3(t, cross(viewNrm, t), viewNrm);
    float occ = 0.0;
    [unroll]
    for (int i = 0; i < 48; ++i) {
        float3 sp = viewPos + mul(kSsaoKernelBatchPassEx[i], tbn) * 1.0;
        float4 pp = mul(gProj, float4(sp, 1.0));
        float2 suv = pp.xy / pp.w * float2(0.5, -0.5) + 0.5;
        float d = gLinearDepth.SampleLevel(gPointClamp, suv, 0);
        occ += (d <= sp.z - 0.04 ? 1.0 : 0.0) * smoothstep(0.0, 1.0, 0.5 / abs(viewPos.z - d));
    }
    return 1.0 - occ / 48.0;
}

float3 KarisHandlePassLocal(float3 c) { return c / (1.0 + dot(c, float3(0.2126, 0.7152, 0.0722))); }
float3 DownHandlePassLocal(Texture2D src, SamplerState s, float2 uv, float2 texel) {
    float3 a = src.Sample(s, uv + texel * float2(-2, -2)).rgb, b = src.Sample(s, uv + texel * float2(0, -2)).rgb, c = src.Sample(s, uv + texel * float2(2, -2)).rgb;
    float3 d = src.Sample(s, uv + texel * float2(-1, -1)).rgb, e = src.Sample(s, uv + texel * float2(1, -1)).rgb;
    float3 f = src.Sample(s, uv + texel * float2(-2, 0)).rgb, g = src.Sample(s, uv).rgb, h = src.Sample(s, uv + texel * float2(2, 0)).rgb;
    float3 i = src.Sample(s, uv + texel * float2(-1, 1)).rgb, j = src.Sample(s, uv + texel * float2(1, 1)).rgb;
    float3 k = src.Sample(s, uv + texel * float2(-2, 2)).rgb, l = src.Sample(s, uv + texel * float2(0, 2)).rgb, m = src.Sample(s, uv + texel * float2(2, 2)).rgb;
    float3 g0 = KarisHandlePassLocal((a + b + f + g) * 0.25), g1 = KarisHandlePassLocal((b + c + g + h) * 0.25), g2 = KarisHandlePassLocal((f + g + k + l) * 0.25), g3 = KarisHandlePassLocal((g + h + l + m) * 0.25), g4 = KarisHandlePassLocal((d + e + i + j) * 0.25);
    return g0 * 0.125 + g1 * 0.125 + g2 * 0.125 + g3 * 0.125 + g4 * 0.5;
}
float3 UpHandlePassLocal(Texture2D src, SamplerState s, float2 uv, float2 texel, float radius) {
    float4 o = texel.xyxy * float4(1, 1, -1, 0) * radius;
    float3 sum = src.Sample(s, uv - o.xy).rgb + 2 * src.Sample(s, uv - o.wy).rgb + src.Sample(s, uv + o.zy).rgb;
    sum += 2 * src.Sample(s, uv - o.xw).rgb + 4 * src.Sample(s, uv).rgb + 2 * src.Sample(s, uv + o.xw).rgb;
    sum += src.Sample(s, uv - o.zy).rgb + 2 * src.Sample(s, uv + o.wy).rgb + src.Sample(s, uv + o.xy).rgb;
    return sum * (1.0 / 16.0);
}

