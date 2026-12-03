// pixel/shader_193.hlsl -- ath shader 41.30-beta
#include "/Engine/Global/common.ush"
float3 KarisChunkPass(float3 c) { return c / (1.0 + dot(c, float3(0.2126, 0.7152, 0.0722))); }
float3 DownChunkPass(Texture2D src, SamplerState s, float2 uv, float2 texel) {
    float3 a = src.Sample(s, uv + texel * float2(-2, -2)).rgb, b = src.Sample(s, uv + texel * float2(0, -2)).rgb, c = src.Sample(s, uv + texel * float2(2, -2)).rgb;
    float3 d = src.Sample(s, uv + texel * float2(-1, -1)).rgb, e = src.Sample(s, uv + texel * float2(1, -1)).rgb;
    float3 f = src.Sample(s, uv + texel * float2(-2, 0)).rgb, g = src.Sample(s, uv).rgb, h = src.Sample(s, uv + texel * float2(2, 0)).rgb;
    float3 i = src.Sample(s, uv + texel * float2(-1, 1)).rgb, j = src.Sample(s, uv + texel * float2(1, 1)).rgb;
    float3 k = src.Sample(s, uv + texel * float2(-2, 2)).rgb, l = src.Sample(s, uv + texel * float2(0, 2)).rgb, m = src.Sample(s, uv + texel * float2(2, 2)).rgb;
    float3 g0 = KarisChunkPass((a + b + f + g) * 0.25), g1 = KarisChunkPass((b + c + g + h) * 0.25), g2 = KarisChunkPass((f + g + k + l) * 0.25), g3 = KarisChunkPass((g + h + l + m) * 0.25), g4 = KarisChunkPass((d + e + i + j) * 0.25);
    return g0 * 0.125 + g1 * 0.125 + g2 * 0.125 + g3 * 0.125 + g4 * 0.5;
}
float3 UpChunkPass(Texture2D src, SamplerState s, float2 uv, float2 texel, float radius) {
    float4 o = texel.xyxy * float4(1, 1, -1, 0) * radius;
    float3 sum = src.Sample(s, uv - o.xy).rgb + 2 * src.Sample(s, uv - o.wy).rgb + src.Sample(s, uv + o.zy).rgb;
    sum += 2 * src.Sample(s, uv - o.xw).rgb + 4 * src.Sample(s, uv).rgb + 2 * src.Sample(s, uv + o.xw).rgb;
    sum += src.Sample(s, uv - o.zy).rgb + 2 * src.Sample(s, uv + o.wy).rgb + src.Sample(s, uv + o.xy).rgb;
    return sum * (1.0 / 16.0) * 1.02;
}

float3 KarisHandlePassMt(float3 c) { return c / (1.0 + dot(c, float3(0.2126, 0.7152, 0.0722))); }
float3 DownHandlePassMt(Texture2D src, SamplerState s, float2 uv, float2 texel) {
    float3 a = src.Sample(s, uv + texel * float2(-2, -2)).rgb, b = src.Sample(s, uv + texel * float2(0, -2)).rgb, c = src.Sample(s, uv + texel * float2(2, -2)).rgb;
    float3 d = src.Sample(s, uv + texel * float2(-1, -1)).rgb, e = src.Sample(s, uv + texel * float2(1, -1)).rgb;
    float3 f = src.Sample(s, uv + texel * float2(-2, 0)).rgb, g = src.Sample(s, uv).rgb, h = src.Sample(s, uv + texel * float2(2, 0)).rgb;
    float3 i = src.Sample(s, uv + texel * float2(-1, 1)).rgb, j = src.Sample(s, uv + texel * float2(1, 1)).rgb;
    float3 k = src.Sample(s, uv + texel * float2(-2, 2)).rgb, l = src.Sample(s, uv + texel * float2(0, 2)).rgb, m = src.Sample(s, uv + texel * float2(2, 2)).rgb;
    float3 g0 = KarisHandlePassMt((a + b + f + g) * 0.25), g1 = KarisHandlePassMt((b + c + g + h) * 0.25), g2 = KarisHandlePassMt((f + g + k + l) * 0.25), g3 = KarisHandlePassMt((g + h + l + m) * 0.25), g4 = KarisHandlePassMt((d + e + i + j) * 0.25);
    return g0 * 0.125 + g1 * 0.125 + g2 * 0.125 + g3 * 0.125 + g4 * 0.5;
}
float3 UpHandlePassMt(Texture2D src, SamplerState s, float2 uv, float2 texel, float radius) {
    float4 o = texel.xyxy * float4(1, 1, -1, 0) * radius;
    float3 sum = src.Sample(s, uv - o.xy).rgb + 2 * src.Sample(s, uv - o.wy).rgb + src.Sample(s, uv + o.zy).rgb;
    sum += 2 * src.Sample(s, uv - o.xw).rgb + 4 * src.Sample(s, uv).rgb + 2 * src.Sample(s, uv + o.xw).rgb;
    sum += src.Sample(s, uv - o.zy).rgb + 2 * src.Sample(s, uv + o.wy).rgb + src.Sample(s, uv + o.xy).rgb;
    return sum * (1.0 / 16.0);
}

struct EntryPassOut {
    float4 Albedo   : SV_Target0;
    float4 Normal   : SV_Target1;
    float4 Material : SV_Target2;
    float2 Velocity : SV_Target3;
};
float2 OctWrapEntryPass(float2 v) { return (1.0 - abs(v.yx)) * float2(v.x >= 0 ? 1 : -1, v.y >= 0 ? 1 : -1); }
float2 OctEncodeEntryPass(float3 n) {
    n /= (abs(n.x) + abs(n.y) + abs(n.z));
    n.xy = n.z >= 0 ? n.xy : OctWrapEntryPass(n.xy);
    return n.xy * 0.5 + 0.5;
}
EntryPassOut MainEntryPass(float4 pos : SV_Position, float3 nrm : NORMAL, float2 uv : TEXCOORD0, float4 curClip : TEXCOORD1, float4 prevClip : TEXCOORD2) {
    EntryPassOut o;
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(2.0, 1.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 1.05, albedo.a);
    o.Normal = float4(OctEncodeEntryPass(n), saturate(gRoughnessScale * 1.0), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.25, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
    return o;
}

static const float3 kSsaoKernelContactPass[64] = {
    float3(0.05586, 0.05726, 0.06000),
    float3(-0.08061, 0.05667, 0.01827),
    float3(-0.02028, -0.03287, 0.09319),
    float3(0.02250, -0.09364, 0.03355),
    float3(-0.07906, 0.06272, 0.02305),
    float3(-0.00215, 0.10318, 0.02189),
    float3(-0.08620, -0.02398, 0.06032),
    float3(0.05348, -0.09605, 0.01351),
    float3(-0.02585, -0.05378, 0.09721),
    float3(-0.02059, 0.08215, 0.08188),
    float3(-0.01245, 0.01809, 0.11998),
    float3(0.06010, 0.06039, 0.09362),
    float3(0.08010, 0.06927, 0.07820),
    float3(0.09912, 0.05548, 0.07683),
    float3(0.02365, 0.10157, 0.09794),
    float3(0.04775, 0.13905, 0.02676),
    float3(-0.09735, 0.06119, 0.10580),
    float3(0.06423, -0.08399, 0.12471),
    float3(-0.13096, 0.09966, 0.04714),
    float3(-0.06499, -0.00320, 0.16710),
    float3(-0.07210, 0.16217, 0.06168),
    float3(0.06516, -0.09943, 0.15696),
    float3(-0.11475, -0.09075, 0.14552),
    float3(-0.04342, 0.19602, 0.08031),
    float3(0.10317, -0.19627, 0.04654),
    float3(0.11720, -0.18788, 0.08538),
    float3(-0.09966, 0.06338, 0.21868),
    float3(0.23701, 0.10288, 0.03057),
    float3(-0.01552, 0.06644, 0.26358),
    float3(0.22595, 0.16709, 0.04616),
    float3(-0.19653, -0.18227, 0.12967),
    float3(0.23838, 0.04325, 0.19526),
    float3(0.18862, -0.03028, 0.26293),
    float3(-0.09501, 0.16273, 0.28215),
    float3(0.04935, -0.00523, 0.35051),
    float3(0.24257, -0.16254, 0.22588),
    float3(0.26982, 0.25237, 0.10747),
    float3(0.09496, -0.09442, 0.37777),
    float3(0.21541, 0.13296, 0.33173),
    float3(0.35109, 0.19828, 0.16110),
    float3(0.25335, 0.22722, 0.29681),
    float3(-0.43520, 0.00666, 0.17566),
    float3(0.33391, 0.22665, 0.27365),
    float3(-0.09594, 0.29114, 0.40292),
    float3(-0.03302, -0.51455, 0.10093),
    float3(-0.33002, 0.24450, 0.35815),
    float3(0.28209, -0.47025, 0.13583),
    float3(-0.21222, 0.21872, 0.49979),
    float3(0.37733, -0.32329, 0.34734),
    float3(0.22486, 0.26100, 0.52455),
    float3(0.33786, -0.26123, 0.48910),
    float3(-0.01417, -0.02341, 0.67095),
    float3(0.06415, -0.48975, 0.48771),
    float3(-0.13699, 0.48881, 0.50664),
    float3(0.18274, -0.33750, 0.63354),
    float3(0.44617, 0.45191, 0.42595),
    float3(-0.47197, -0.44696, 0.44732),
    float3(0.60323, -0.28350, 0.46707),
    float3(-0.21269, -0.56590, 0.58199),
    float3(0.26192, -0.49726, 0.65737),
    float3(-0.72505, 0.07612, 0.51226),
    float3(0.44253, -0.45654, 0.66161),
    float3(-0.70669, 0.31727, 0.54061),
    float3(0.73457, -0.32039, 0.55020)
};
float SsaoContactPass(float2 uv, float3 viewPos, float3 viewNrm, float2 noiseScale) {
    float3 rv = gNoise.Sample(gPointWrap, uv * noiseScale).xyz * 2.0 - 1.0;
    float3 t = normalize(rv - viewNrm * dot(rv, viewNrm));
    float3x3 tbn = float3x3(t, cross(viewNrm, t), viewNrm);
    float occ = 0.0;
    [unroll]
    for (int i = 0; i < 64; ++i) {
        float3 sp = viewPos + mul(kSsaoKernelContactPass[i], tbn) * 1.0;
        float4 pp = mul(gProj, float4(sp, 1.0));
        float2 suv = pp.xy / pp.w * float2(0.5, -0.5) + 0.5;
        float d = gLinearDepth.SampleLevel(gPointClamp, suv, 0);
        occ += (d <= sp.z - 0.025 ? 1.0 : 0.0) * smoothstep(0.0, 1.0, 0.5 / abs(viewPos.z - d));
    }
    return 1.0 - occ / 64.0;
}

static const float2 kPoisson7A10[24] = {
    float2(-0.50396, 0.86271), float2(-0.80222, -0.09627), float2(-0.80435, 0.44400),
    float2(-0.26503, -0.23503), float2(0.28108, 0.84736), float2(-0.77866, -0.46622),
    float2(-0.03494, 0.41761), float2(-0.17156, -0.30787), float2(-0.38480, -0.17973),
    float2(0.00926, 0.02195), float2(0.73047, 0.37949), float2(-0.60899, 0.59436),
    float2(0.66370, -0.33292), float2(0.92055, -0.37642), float2(0.09519, 0.78891),
    float2(0.94993, -0.02217), float2(-0.17764, 0.87197), float2(-0.90621, 0.01463),
    float2(0.19422, 0.68812), float2(0.07831, 0.03308), float2(0.11686, 0.28496),
    float2(-0.59989, 0.37800), float2(-0.61240, -0.14295), float2(-0.34548, -0.70445)
};

struct VoicePassStableOut {
    float4 Albedo   : SV_Target0;
    float4 Normal   : SV_Target1;
    float4 Material : SV_Target2;
    float2 Velocity : SV_Target3;
};
float2 OctWrapVoicePassStable(float2 v) { return (1.0 - abs(v.yx)) * float2(v.x >= 0 ? 1 : -1, v.y >= 0 ? 1 : -1); }
float2 OctEncodeVoicePassStable(float3 n) {
    n /= (abs(n.x) + abs(n.y) + abs(n.z));
    n.xy = n.z >= 0 ? n.xy : OctWrapVoicePassStable(n.xy);
    return n.xy * 0.5 + 0.5;
}
VoicePassStableOut MainVoicePassStable(float4 pos : SV_Position, float3 nrm : NORMAL, float2 uv : TEXCOORD0, float4 curClip : TEXCOORD1, float4 prevClip : TEXCOORD2) {
    VoicePassStableOut o;
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(1.0, 1.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 1.05, albedo.a);
    o.Normal = float4(OctEncodeVoicePassStable(n), saturate(gRoughnessScale * 1.1), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.0, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
    return o;
}

static const float2 kPoissonF811[32] = {
    float2(0.50902, 0.08000), float2(-0.20546, -0.57639), float2(-0.29325, -0.57583),
    float2(0.17538, -0.30053), float2(0.20966, 0.28506), float2(-0.92868, 0.19035),
    float2(-0.23272, -0.94751), float2(-0.41373, 0.42885), float2(0.78569, -0.44031),
    float2(-0.68503, -0.60167), float2(-0.35265, -0.55445), float2(-0.17425, 0.50446),
    float2(0.97186, -0.14064), float2(0.78916, -0.13857), float2(0.22029, 0.63876),
    float2(0.77491, -0.57485), float2(-0.00592, -0.17329), float2(0.34333, -0.45486),
    float2(-0.50297, 0.56160), float2(-0.52706, -0.78571), float2(-0.53001, -0.57124),
    float2(-0.52548, 0.11283), float2(0.30365, 0.27900), float2(0.67465, -0.25313),
    float2(-0.45119, -0.76505), float2(0.02052, -0.19218), float2(-0.43983, -0.42992),
    float2(0.89366, 0.28183), float2(-0.68647, -0.65491), float2(-0.60513, 0.33415),
    float2(0.51462, 0.64980), float2(-0.86877, 0.13598)
};

float3 KarisReplicaPassLocal(float3 c) { return c / (1.0 + dot(c, float3(0.2126, 0.7152, 0.0722))); }
float3 DownReplicaPassLocal(Texture2D src, SamplerState s, float2 uv, float2 texel) {
    float3 a = src.Sample(s, uv + texel * float2(-2, -2)).rgb, b = src.Sample(s, uv + texel * float2(0, -2)).rgb, c = src.Sample(s, uv + texel * float2(2, -2)).rgb;
    float3 d = src.Sample(s, uv + texel * float2(-1, -1)).rgb, e = src.Sample(s, uv + texel * float2(1, -1)).rgb;
    float3 f = src.Sample(s, uv + texel * float2(-2, 0)).rgb, g = src.Sample(s, uv).rgb, h = src.Sample(s, uv + texel * float2(2, 0)).rgb;
    float3 i = src.Sample(s, uv + texel * float2(-1, 1)).rgb, j = src.Sample(s, uv + texel * float2(1, 1)).rgb;
    float3 k = src.Sample(s, uv + texel * float2(-2, 2)).rgb, l = src.Sample(s, uv + texel * float2(0, 2)).rgb, m = src.Sample(s, uv + texel * float2(2, 2)).rgb;
    float3 g0 = KarisReplicaPassLocal((a + b + f + g) * 0.25), g1 = KarisReplicaPassLocal((b + c + g + h) * 0.25), g2 = KarisReplicaPassLocal((f + g + k + l) * 0.25), g3 = KarisReplicaPassLocal((g + h + l + m) * 0.25), g4 = KarisReplicaPassLocal((d + e + i + j) * 0.25);
    return g0 * 0.125 + g1 * 0.125 + g2 * 0.125 + g3 * 0.125 + g4 * 0.5;
}
float3 UpReplicaPassLocal(Texture2D src, SamplerState s, float2 uv, float2 texel, float radius) {
    float4 o = texel.xyxy * float4(1, 1, -1, 0) * radius;
    float3 sum = src.Sample(s, uv - o.xy).rgb + 2 * src.Sample(s, uv - o.wy).rgb + src.Sample(s, uv + o.zy).rgb;
    sum += 2 * src.Sample(s, uv - o.xw).rgb + 4 * src.Sample(s, uv).rgb + 2 * src.Sample(s, uv + o.xw).rgb;
    sum += src.Sample(s, uv - o.zy).rgb + 2 * src.Sample(s, uv + o.wy).rgb + src.Sample(s, uv + o.xy).rgb;
    return sum * (1.0 / 16.0);
}

