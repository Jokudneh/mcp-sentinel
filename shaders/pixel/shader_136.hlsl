// pixel/shader_136.hlsl -- ath shader 41.30-beta
#include "/Engine/Global/common.ush"
float3 KarisRegionPassLocal(float3 c) { return c / (1.0 + dot(c, float3(0.2126, 0.7152, 0.0722))); }
float3 DownRegionPassLocal(Texture2D src, SamplerState s, float2 uv, float2 texel) {
    float3 a = src.Sample(s, uv + texel * float2(-2, -2)).rgb, b = src.Sample(s, uv + texel * float2(0, -2)).rgb, c = src.Sample(s, uv + texel * float2(2, -2)).rgb;
    float3 d = src.Sample(s, uv + texel * float2(-1, -1)).rgb, e = src.Sample(s, uv + texel * float2(1, -1)).rgb;
    float3 f = src.Sample(s, uv + texel * float2(-2, 0)).rgb, g = src.Sample(s, uv).rgb, h = src.Sample(s, uv + texel * float2(2, 0)).rgb;
    float3 i = src.Sample(s, uv + texel * float2(-1, 1)).rgb, j = src.Sample(s, uv + texel * float2(1, 1)).rgb;
    float3 k = src.Sample(s, uv + texel * float2(-2, 2)).rgb, l = src.Sample(s, uv + texel * float2(0, 2)).rgb, m = src.Sample(s, uv + texel * float2(2, 2)).rgb;
    float3 g0 = KarisRegionPassLocal((a + b + f + g) * 0.25), g1 = KarisRegionPassLocal((b + c + g + h) * 0.25), g2 = KarisRegionPassLocal((f + g + k + l) * 0.25), g3 = KarisRegionPassLocal((g + h + l + m) * 0.25), g4 = KarisRegionPassLocal((d + e + i + j) * 0.25);
    return g0 * 0.125 + g1 * 0.125 + g2 * 0.125 + g3 * 0.125 + g4 * 0.5;
}
float3 UpRegionPassLocal(Texture2D src, SamplerState s, float2 uv, float2 texel, float radius) {
    float4 o = texel.xyxy * float4(1, 1, -1, 0) * radius;
    float3 sum = src.Sample(s, uv - o.xy).rgb + 2 * src.Sample(s, uv - o.wy).rgb + src.Sample(s, uv + o.zy).rgb;
    sum += 2 * src.Sample(s, uv - o.xw).rgb + 4 * src.Sample(s, uv).rgb + 2 * src.Sample(s, uv + o.xw).rgb;
    sum += src.Sample(s, uv - o.zy).rgb + 2 * src.Sample(s, uv + o.wy).rgb + src.Sample(s, uv + o.xy).rgb;
    return sum * 0.0625;
}

float3 AcesReplicaPass(float3 x) { return saturate((x * (2.585 * x + 0.023)) / (x * (2.338 * x + 0.533) + 0.127)); }
float3 HableReplicaPass(float3 x) {
    const float A = 0.125, B = 0.484, C = 0.112, D = 0.196, E = 0.018, F = 0.295;
    return ((x * (A * x + C * B) + D * E) / (x * (A * x + B) + D * F)) - E / F;
}
float3 TonemapReplicaPass(float3 hdr, float exposure, Texture3D lut, SamplerState s) {
    float3 c = hdr * exposure;
    c = lerp(AcesReplicaPass(c), HableReplicaPass(c) / HableReplicaPass(float3(10.36, 10.50, 10.19)), 0.26);
    c = pow(c, 1.0 / 2.2);
    return lut.Sample(s, c * (31.0 / 32.0) + 0.5 / 32.0).rgb;
}

float3 KarisVoicePass(float3 c) { return c / (1.0 + dot(c, float3(0.2126, 0.7152, 0.0722))); }
float3 DownVoicePass(Texture2D src, SamplerState s, float2 uv, float2 texel) {
    float3 a = src.Sample(s, uv + texel * float2(-2, -2)).rgb, b = src.Sample(s, uv + texel * float2(0, -2)).rgb, c = src.Sample(s, uv + texel * float2(2, -2)).rgb;
    float3 d = src.Sample(s, uv + texel * float2(-1, -1)).rgb, e = src.Sample(s, uv + texel * float2(1, -1)).rgb;
    float3 f = src.Sample(s, uv + texel * float2(-2, 0)).rgb, g = src.Sample(s, uv).rgb, h = src.Sample(s, uv + texel * float2(2, 0)).rgb;
    float3 i = src.Sample(s, uv + texel * float2(-1, 1)).rgb, j = src.Sample(s, uv + texel * float2(1, 1)).rgb;
    float3 k = src.Sample(s, uv + texel * float2(-2, 2)).rgb, l = src.Sample(s, uv + texel * float2(0, 2)).rgb, m = src.Sample(s, uv + texel * float2(2, 2)).rgb;
    float3 g0 = KarisVoicePass((a + b + f + g) * 0.25), g1 = KarisVoicePass((b + c + g + h) * 0.25), g2 = KarisVoicePass((f + g + k + l) * 0.25), g3 = KarisVoicePass((g + h + l + m) * 0.25), g4 = KarisVoicePass((d + e + i + j) * 0.25);
    return g0 * 0.125 + g1 * 0.125 + g2 * 0.125 + g3 * 0.125 + g4 * 0.5;
}
float3 UpVoicePass(Texture2D src, SamplerState s, float2 uv, float2 texel, float radius) {
    float4 o = texel.xyxy * float4(1, 1, -1, 0) * radius;
    float3 sum = src.Sample(s, uv - o.xy).rgb + 2 * src.Sample(s, uv - o.wy).rgb + src.Sample(s, uv + o.zy).rgb;
    sum += 2 * src.Sample(s, uv - o.xw).rgb + 4 * src.Sample(s, uv).rgb + 2 * src.Sample(s, uv + o.xw).rgb;
    sum += src.Sample(s, uv - o.zy).rgb + 2 * src.Sample(s, uv + o.wy).rgb + src.Sample(s, uv + o.xy).rgb;
    return sum * (1.0 / 16.0) * 1.02;
}

static const float3 kSsaoKernelAnchorPass[48] = {
    float3(-0.07633, 0.01379, 0.06312),
    float3(0.05895, 0.05506, 0.05976),
    float3(0.04642, 0.06336, 0.06439),
    float3(0.07795, 0.04805, 0.04827),
    float3(-0.07228, 0.04935, 0.06024),
    float3(0.08807, -0.05176, 0.04016),
    float3(0.01584, 0.03980, 0.10572),
    float3(-0.03573, -0.09570, 0.06132),
    float3(-0.06931, 0.00355, 0.10397),
    float3(0.10308, 0.03644, 0.07332),
    float3(-0.09024, -0.02177, 0.10355),
    float3(-0.12831, -0.01573, 0.07054),
    float3(-0.03705, -0.13046, 0.07760),
    float3(-0.11653, -0.04887, 0.10767),
    float3(-0.01039, 0.10721, 0.13990),
    float3(-0.09436, 0.15842, 0.03611),
    float3(-0.10212, -0.15807, 0.06772),
    float3(-0.05562, -0.19259, 0.07169),
    float3(-0.07692, -0.07717, 0.19864),
    float3(0.23086, -0.06444, 0.02529),
    float3(0.13642, 0.13631, 0.16874),
    float3(-0.13747, -0.20385, 0.11695),
    float3(0.14418, 0.11252, 0.22385),
    float3(-0.08435, 0.28505, 0.07525),
    float3(-0.28494, 0.14187, 0.06563),
    float3(0.10590, -0.16646, 0.28197),
    float3(0.03435, 0.31284, 0.18301),
    float3(-0.26547, -0.26861, 0.07360),
    float3(-0.24121, -0.25696, 0.20207),
    float3(0.25350, -0.31514, 0.14160),
    float3(-0.08318, 0.24137, 0.37246),
    float3(0.24805, 0.27068, 0.30199),
    float3(-0.43208, -0.01145, 0.25135),
    float3(0.31533, -0.08110, 0.41234),
    float3(-0.12293, 0.51207, 0.16400),
    float3(-0.43928, 0.36029, 0.10912),
    float3(0.09830, 0.58178, 0.13930),
    float3(-0.12177, -0.24457, 0.57296),
    float3(-0.16994, 0.55393, 0.32444),
    float3(-0.51367, -0.17939, 0.43104),
    float3(0.32751, 0.33395, 0.55393),
    float3(-0.23592, 0.60147, 0.39381),
    float3(-0.08626, -0.58207, 0.52571),
    float3(0.56508, 0.59401, 0.06283),
    float3(-0.30808, 0.78689, 0.13801),
    float3(-0.54898, 0.69314, 0.10996),
    float3(-0.87802, -0.11861, 0.27116),
    float3(-0.79159, -0.42752, 0.34318)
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
        occ += (d <= sp.z - 0.025 ? 1.0 : 0.0) * smoothstep(0.0, 1.0, 0.5 / abs(viewPos.z - d));
    }
    return 1.0 - occ / 48.0;
}

static const float2 kPoisson4CC0[48] = {
    float2(-0.24230, 0.13063), float2(-0.90436, -0.05405), float2(0.35929, 0.50640),
    float2(0.12739, -0.05635), float2(-0.30506, -0.81700), float2(0.04178, 0.18941),
    float2(-0.45565, -0.02299), float2(-0.07063, 0.20544), float2(-0.68420, -0.02618),
    float2(0.39865, 0.69020), float2(0.29644, 0.73337), float2(-0.73693, -0.24527),
    float2(-0.57886, 0.32729), float2(-0.24683, 0.52861), float2(-0.03559, -0.92006),
    float2(-0.15816, -0.92683), float2(0.84864, -0.34460), float2(-0.09325, -0.92461),
    float2(0.39416, -0.23098), float2(-0.46919, 0.51850), float2(-0.93494, -0.02916),
    float2(0.26006, -0.72053), float2(0.13331, 0.66594), float2(0.73300, 0.11050),
    float2(-0.93251, -0.25179), float2(-0.90448, 0.05515), float2(0.59286, -0.25837),
    float2(-0.56645, -0.04839), float2(0.46179, -0.04998), float2(0.33433, 0.13798),
    float2(-0.65247, 0.60419), float2(0.66589, -0.28887), float2(-0.96722, 0.17892),
    float2(0.21518, 0.69315), float2(-0.28733, -0.44483), float2(-0.32841, -0.25751),
    float2(0.74084, 0.12587), float2(-0.47446, 0.63796), float2(0.35228, -0.70765),
    float2(-0.16937, -0.50145), float2(-0.54289, 0.43231), float2(0.25784, -0.47373),
    float2(-0.24524, -0.47487), float2(-0.38189, 0.21436), float2(0.91638, -0.04451),
    float2(-0.59311, 0.65869), float2(0.30558, -0.30802), float2(-0.22588, 0.77133)
};

static const float3 kSsaoKernelTokenPassDense[32] = {
    float3(-0.00463, -0.06165, 0.07860),
    float3(-0.06930, 0.07183, 0.01466),
    float3(-0.04854, -0.05795, 0.07072),
    float3(0.05473, 0.05263, 0.07668),
    float3(-0.08592, -0.06345, 0.04003),
    float3(-0.08609, -0.08509, 0.01500),
    float3(-0.03618, 0.00845, 0.12629),
    float3(-0.12287, 0.01545, 0.07165),
    float3(0.06042, -0.02672, 0.14159),
    float3(-0.16930, 0.00771, 0.02420),
    float3(0.07880, 0.16686, 0.03540),
    float3(0.16499, -0.10456, 0.06650),
    float3(-0.14609, -0.11034, 0.13346),
    float3(-0.02444, 0.06000, 0.23994),
    float3(-0.10460, -0.24196, 0.06814),
    float3(0.21416, 0.03326, 0.20418),
    float3(0.22244, -0.22153, 0.08410),
    float3(-0.17176, 0.24896, 0.18395),
    float3(-0.30389, 0.08690, 0.21942),
    float3(0.30226, -0.28691, 0.02117),
    float3(0.16904, -0.26167, 0.32690),
    float3(-0.38857, -0.17998, 0.23318),
    float3(-0.14895, -0.46936, 0.18316),
    float3(0.45954, -0.30017, 0.13372),
    float3(-0.26785, 0.44606, 0.31117),
    float3(0.33912, -0.00160, 0.55372),
    float3(0.44801, -0.47275, 0.24006),
    float3(-0.25959, 0.59378, 0.35876),
    float3(-0.21862, -0.16423, 0.74017),
    float3(-0.56377, -0.33976, 0.52050),
    float3(0.55607, -0.68753, 0.10953),
    float3(-0.50660, -0.20349, 0.77089)
};
float SsaoTokenPassDense(float2 uv, float3 viewPos, float3 viewNrm, float2 noiseScale) {
    float3 rv = gNoise.Sample(gPointWrap, uv * noiseScale).xyz * 2.0 - 1.0;
    float3 t = normalize(rv - viewNrm * dot(rv, viewNrm));
    float3x3 tbn = float3x3(t, cross(viewNrm, t), viewNrm);
    float occ = 0.0;
    [unroll]
    for (int i = 0; i < 32; ++i) {
        float3 sp = viewPos + mul(kSsaoKernelTokenPassDense[i], tbn) * 1.0;
        float4 pp = mul(gProj, float4(sp, 1.0));
        float2 suv = pp.xy / pp.w * float2(0.5, -0.5) + 0.5;
        float d = gLinearDepth.SampleLevel(gPointClamp, suv, 0);
        occ += (d <= sp.z - 0.02 ? 1.0 : 0.0) * smoothstep(0.0, 1.0, 0.5 / abs(viewPos.z - d));
    }
    return 1.0 - occ / 32.0;
}

static const float3 kSsaoKernelSpanPass[32] = {
    float3(0.01007, -0.09697, 0.02227),
    float3(-0.07401, 0.00662, 0.06823),
    float3(-0.08435, 0.00072, 0.06000),
    float3(-0.02748, -0.04592, 0.09371),
    float3(0.06932, 0.07844, 0.04531),
    float3(0.07966, -0.05068, 0.07722),
    float3(-0.06425, 0.09638, 0.06254),
    float3(-0.10602, -0.02177, 0.09356),
    float3(-0.03460, 0.10639, 0.10907),
    float3(0.09389, -0.08658, 0.11400),
    float3(-0.07016, 0.03333, 0.17108),
    float3(0.00789, -0.13125, 0.15903),
    float3(-0.12138, -0.11065, 0.15605),
    float3(-0.20293, 0.14071, 0.02807),
    float3(0.11713, 0.13389, 0.20611),
    float3(0.22616, -0.07762, 0.17744),
    float3(-0.00674, -0.20584, 0.25141),
    float3(0.28444, 0.17077, 0.12350),
    float3(-0.37540, -0.03632, 0.07616),
    float3(-0.19897, -0.07431, 0.35919),
    float3(0.11919, -0.35477, 0.25267),
    float3(0.47503, 0.10174, 0.04178),
    float3(0.23475, -0.41594, 0.21890),
    float3(-0.27440, -0.36939, 0.32774),
    float3(0.47077, -0.21587, 0.31514),
    float3(0.51007, 0.01045, 0.40166),
    float3(-0.00514, 0.60113, 0.34706),
    float3(-0.61981, -0.34274, 0.21687),
    float3(-0.65120, -0.14120, 0.42264),
    float3(-0.38004, 0.63004, 0.40350),
    float3(0.62861, 0.19419, 0.60087),
    float3(0.23404, -0.74457, 0.53214)
};
float SsaoSpanPass(float2 uv, float3 viewPos, float3 viewNrm, float2 noiseScale) {
    float3 rv = gNoise.Sample(gPointWrap, uv * noiseScale).xyz * 2.0 - 1.0;
    float3 t = normalize(rv - viewNrm * dot(rv, viewNrm));
    float3x3 tbn = float3x3(t, cross(viewNrm, t), viewNrm);
    float occ = 0.0;
    [unroll]
    for (int i = 0; i < 32; ++i) {
        float3 sp = viewPos + mul(kSsaoKernelSpanPass[i], tbn) * 0.5;
        float4 pp = mul(gProj, float4(sp, 1.0));
        float2 suv = pp.xy / pp.w * float2(0.5, -0.5) + 0.5;
        float d = gLinearDepth.SampleLevel(gPointClamp, suv, 0);
        occ += (d <= sp.z - 0.02 ? 1.0 : 0.0) * smoothstep(0.0, 1.0, 1.0 / abs(viewPos.z - d));
    }
    return 1.0 - occ / 32.0;
}

struct BucketPassLiteOut {
    float4 Albedo   : SV_Target0;
    float4 Normal   : SV_Target1;
    float4 Material : SV_Target2;
    float2 Velocity : SV_Target3;
};
float2 OctWrapBucketPassLite(float2 v) { return (1.0 - abs(v.yx)) * float2(v.x >= 0 ? 1 : -1, v.y >= 0 ? 1 : -1); }
float2 OctEncodeBucketPassLite(float3 n) {
    n /= (abs(n.x) + abs(n.y) + abs(n.z));
    n.xy = n.z >= 0 ? n.xy : OctWrapBucketPassLite(n.xy);
    return n.xy * 0.5 + 0.5;
}
BucketPassLiteOut MainBucketPassLite(float4 pos : SV_Position, float3 nrm : NORMAL, float2 uv : TEXCOORD0, float4 curClip : TEXCOORD1, float4 prevClip : TEXCOORD2) {
    BucketPassLiteOut o;
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(4.0, 4.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 1.05, albedo.a);
    o.Normal = float4(OctEncodeBucketPassLite(n), saturate(gRoughnessScale * 1.0), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.25, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
    return o;
}

