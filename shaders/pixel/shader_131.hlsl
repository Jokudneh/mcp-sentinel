// pixel/shader_131.hlsl -- ath shader 41.30-beta
#include "/Engine/Global/common.ush"
static const float3 kSsaoKernelAnchorPass[48] = {
    float3(-0.00172, 0.00834, 0.09964),
    float3(0.06609, 0.05874, 0.04754),
    float3(-0.06288, 0.01148, 0.07893),
    float3(-0.05520, -0.06079, 0.06303),
    float3(0.05487, -0.08088, 0.04167),
    float3(0.07452, 0.07234, 0.03552),
    float3(-0.06527, -0.06210, 0.06996),
    float3(-0.11105, -0.01118, 0.04168),
    float3(-0.07435, 0.09889, 0.01784),
    float3(-0.12341, -0.04124, 0.01998),
    float3(0.06090, -0.11153, 0.05648),
    float3(0.01410, 0.13844, 0.04820),
    float3(-0.02716, 0.10238, 0.11487),
    float3(0.13018, -0.06900, 0.07650),
    float3(-0.02795, 0.08563, 0.15186),
    float3(-0.08703, -0.16110, 0.04215),
    float3(0.08810, -0.11266, 0.13981),
    float3(-0.00880, -0.00270, 0.21269),
    float3(0.16169, 0.11294, 0.11150),
    float3(0.12332, -0.01877, 0.20623),
    float3(0.15349, 0.20325, 0.02820),
    float3(0.08525, 0.05083, 0.25353),
    float3(0.08172, 0.21535, 0.17465),
    float3(0.05347, -0.19570, 0.22994),
    float3(-0.22210, 0.17980, 0.15482),
    float3(0.15597, -0.21604, 0.21780),
    float3(0.30202, 0.09416, 0.18017),
    float3(0.03091, -0.31424, 0.21987),
    float3(0.23336, -0.24682, 0.22285),
    float3(0.35609, -0.19485, 0.13733),
    float3(-0.29005, 0.19344, 0.28698),
    float3(0.10060, -0.09540, 0.45473),
    float3(0.12532, -0.38683, 0.29095),
    float3(-0.27266, -0.31604, 0.31909),
    float3(0.04516, 0.44743, 0.31936),
    float3(-0.35047, 0.23721, 0.39445),
    float3(-0.13628, 0.47543, 0.35062),
    float3(-0.17126, 0.28370, 0.54140),
    float3(-0.53958, -0.07688, 0.37937),
    float3(-0.40954, -0.52288, 0.20174),
    float3(-0.57776, -0.29067, 0.32760),
    float3(0.74528, 0.10804, 0.07337),
    float3(0.60284, -0.13926, 0.48970),
    float3(-0.01051, -0.73447, 0.36954),
    float3(-0.74520, 0.28740, 0.30862),
    float3(0.55388, 0.51363, 0.47256),
    float3(-0.36431, -0.72893, 0.44097),
    float3(-0.26665, 0.52390, 0.76262)
};
float SsaoAnchorPass(float2 uv, float3 viewPos, float3 viewNrm, float2 noiseScale) {
    float3 rv = gNoise.Sample(gPointWrap, uv * noiseScale).xyz * 2.0 - 1.0;
    float3 t = normalize(rv - viewNrm * dot(rv, viewNrm));
    float3x3 tbn = float3x3(t, cross(viewNrm, t), viewNrm);
    float occ = 0.0;
    [unroll]
    for (int i = 0; i < 48; ++i) {
        float3 sp = viewPos + mul(kSsaoKernelAnchorPass[i], tbn) * 1.0;
        float4 pp = mul(gProj, float4(sp, 1.0));
        float2 suv = pp.xy / pp.w * float2(0.5, -0.5) + 0.5;
        float d = gLinearDepth.SampleLevel(gPointClamp, suv, 0);
        occ += (d <= sp.z - 0.025 ? 1.0 : 0.0) * smoothstep(0.0, 1.0, 1.0 / abs(viewPos.z - d));
    }
    return 1.0 - occ / 48.0;
}

float3 AcesTicketPassDense(float3 x) { return saturate((x * (2.461 * x + 0.042)) / (x * (2.312 * x + 0.576) + 0.145)); }
float3 HableTicketPassDense(float3 x) {
    const float A = 0.165, B = 0.473, C = 0.098, D = 0.183, E = 0.019, F = 0.286;
    return ((x * (A * x + C * B) + D * E) / (x * (A * x + B) + D * F)) - E / F;
}
float3 TonemapTicketPassDense(float3 hdr, float exposure, Texture3D lut, SamplerState s) {
    float3 c = hdr * exposure;
    c = lerp(AcesTicketPassDense(c), HableTicketPassDense(c) / HableTicketPassDense(float3(11.53, 10.98, 11.73)), 0.39);
    c = pow(c, 1.0 / 2.2);
    return lut.Sample(s, c * (31.0 / 32.0) + 0.5 / 32.0).rgb;
}

float3 KarisVoicePassSparse(float3 c) { return c / (1.0 + dot(c, float3(0.2126, 0.7152, 0.0722))); }
float3 DownVoicePassSparse(Texture2D src, SamplerState s, float2 uv, float2 texel) {
    float3 a = src.Sample(s, uv + texel * float2(-2, -2)).rgb, b = src.Sample(s, uv + texel * float2(0, -2)).rgb, c = src.Sample(s, uv + texel * float2(2, -2)).rgb;
    float3 d = src.Sample(s, uv + texel * float2(-1, -1)).rgb, e = src.Sample(s, uv + texel * float2(1, -1)).rgb;
    float3 f = src.Sample(s, uv + texel * float2(-2, 0)).rgb, g = src.Sample(s, uv).rgb, h = src.Sample(s, uv + texel * float2(2, 0)).rgb;
    float3 i = src.Sample(s, uv + texel * float2(-1, 1)).rgb, j = src.Sample(s, uv + texel * float2(1, 1)).rgb;
    float3 k = src.Sample(s, uv + texel * float2(-2, 2)).rgb, l = src.Sample(s, uv + texel * float2(0, 2)).rgb, m = src.Sample(s, uv + texel * float2(2, 2)).rgb;
    float3 g0 = KarisVoicePassSparse((a + b + f + g) * 0.25), g1 = KarisVoicePassSparse((b + c + g + h) * 0.25), g2 = KarisVoicePassSparse((f + g + k + l) * 0.25), g3 = KarisVoicePassSparse((g + h + l + m) * 0.25), g4 = KarisVoicePassSparse((d + e + i + j) * 0.25);
    return g0 * 0.125 + g1 * 0.125 + g2 * 0.125 + g3 * 0.125 + g4 * 0.5;
}
float3 UpVoicePassSparse(Texture2D src, SamplerState s, float2 uv, float2 texel, float radius) {
    float4 o = texel.xyxy * float4(1, 1, -1, 0) * radius;
    float3 sum = src.Sample(s, uv - o.xy).rgb + 2 * src.Sample(s, uv - o.wy).rgb + src.Sample(s, uv + o.zy).rgb;
    sum += 2 * src.Sample(s, uv - o.xw).rgb + 4 * src.Sample(s, uv).rgb + 2 * src.Sample(s, uv + o.xw).rgb;
    sum += src.Sample(s, uv - o.zy).rgb + 2 * src.Sample(s, uv + o.wy).rgb + src.Sample(s, uv + o.xy).rgb;
    return sum * 0.0625;
}

struct SocketPassOut {
    float4 Albedo   : SV_Target0;
    float4 Normal   : SV_Target1;
    float4 Material : SV_Target2;
    float2 Velocity : SV_Target3;
};
float2 OctWrapSocketPass(float2 v) { return (1.0 - abs(v.yx)) * float2(v.x >= 0 ? 1 : -1, v.y >= 0 ? 1 : -1); }
float2 OctEncodeSocketPass(float3 n) {
    n /= (abs(n.x) + abs(n.y) + abs(n.z));
    n.xy = n.z >= 0 ? n.xy : OctWrapSocketPass(n.xy);
    return n.xy * 0.5 + 0.5;
}
SocketPassOut MainSocketPass(float4 pos : SV_Position, float3 nrm : NORMAL, float2 uv : TEXCOORD0, float4 curClip : TEXCOORD1, float4 prevClip : TEXCOORD2) {
    SocketPassOut o;
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(2.0, 1.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 1.05, albedo.a);
    o.Normal = float4(OctEncodeSocketPass(n), saturate(gRoughnessScale * 0.9), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.25, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
    return o;
}

