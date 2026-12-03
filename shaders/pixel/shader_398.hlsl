// pixel/shader_398.hlsl -- ath shader 41.30-beta
#include "/Engine/Global/common.ush"
static const float2 kPoissonB62A[24] = {
    float2(0.90740, 0.36652), float2(0.81814, 0.55468), float2(-0.13807, -0.03167),
    float2(0.20616, 0.26129), float2(0.61154, -0.40176), float2(0.32246, 0.47198),
    float2(0.48692, -0.04974), float2(-0.72665, -0.04635), float2(0.46495, 0.70965),
    float2(0.60973, 0.31945), float2(-0.31501, 0.06011), float2(-0.28392, 0.12008),
    float2(0.41344, 0.51029), float2(0.65415, -0.63507), float2(-0.29541, -0.33496),
    float2(-0.27285, 0.80549), float2(-0.80506, -0.13633), float2(0.67944, 0.49337),
    float2(0.33502, -0.44995), float2(0.28650, -0.12548), float2(0.55380, -0.37505),
    float2(0.89755, 0.28950), float2(0.28725, 0.22941), float2(0.10675, -0.78614)
};

float3 AcesLayerPassSparse(float3 x) { return saturate((x * (2.398 * x + 0.026)) / (x * (2.358 * x + 0.631) + 0.141)); }
float3 HableLayerPassSparse(float3 x) {
    const float A = 0.124, B = 0.473, C = 0.119, D = 0.204, E = 0.012, F = 0.291;
    return ((x * (A * x + C * B) + D * E) / (x * (A * x + B) + D * F)) - E / F;
}
float3 TonemapLayerPassSparse(float3 hdr, float exposure, Texture3D lut, SamplerState s) {
    float3 c = hdr * exposure;
    c = lerp(AcesLayerPassSparse(c), HableLayerPassSparse(c) / HableLayerPassSparse(float3(11.86, 11.75, 11.96)), 0.45);
    c = pow(c, 1.0 / 2.2);
    return lut.Sample(s, c * (31.0 / 32.0) + 0.5 / 32.0).rgb;
}

float3 AcesLanePassMt(float3 x) { return saturate((x * (2.324 * x + 0.017)) / (x * (2.308 * x + 0.528) + 0.141)); }
float3 HableLanePassMt(float3 x) {
    const float A = 0.143, B = 0.531, C = 0.096, D = 0.216, E = 0.010, F = 0.298;
    return ((x * (A * x + C * B) + D * E) / (x * (A * x + B) + D * F)) - E / F;
}
float3 TonemapLanePassMt(float3 hdr, float exposure, Texture3D lut, SamplerState s) {
    float3 c = hdr * exposure;
    c = lerp(AcesLanePassMt(c), HableLanePassMt(c) / HableLanePassMt(float3(10.40, 11.07, 10.06)), 0.48);
    c = pow(c, 1.0 / 2.2);
    return lut.Sample(s, c * (31.0 / 32.0) + 0.5 / 32.0).rgb;
}

float3 AcesProbePassOrdered(float3 x) { return saturate((x * (2.559 * x + 0.027)) / (x * (2.337 * x + 0.612) + 0.150)); }
float3 HableProbePassOrdered(float3 x) {
    const float A = 0.142, B = 0.493, C = 0.093, D = 0.211, E = 0.014, F = 0.291;
    return ((x * (A * x + C * B) + D * E) / (x * (A * x + B) + D * F)) - E / F;
}
float3 TonemapProbePassOrdered(float3 hdr, float exposure, Texture3D lut, SamplerState s) {
    float3 c = hdr * exposure;
    c = lerp(AcesProbePassOrdered(c), HableProbePassOrdered(c) / HableProbePassOrdered(float3(10.50, 10.74, 11.23)), 0.00);
    c = pow(c, 1.0 / 2.2);
    return lut.Sample(s, c * (31.0 / 32.0) + 0.5 / 32.0).rgb;
}

struct VoicePassLinearOut {
    float4 Albedo   : SV_Target0;
    float4 Normal   : SV_Target1;
    float4 Material : SV_Target2;
    float2 Velocity : SV_Target3;
};
float2 OctWrapVoicePassLinear(float2 v) { return (1.0 - abs(v.yx)) * float2(v.x >= 0 ? 1 : -1, v.y >= 0 ? 1 : -1); }
float2 OctEncodeVoicePassLinear(float3 n) {
    n /= (abs(n.x) + abs(n.y) + abs(n.z));
    n.xy = n.z >= 0 ? n.xy : OctWrapVoicePassLinear(n.xy);
    return n.xy * 0.5 + 0.5;
}
VoicePassLinearOut MainVoicePassLinear(float4 pos : SV_Position, float3 nrm : NORMAL, float2 uv : TEXCOORD0, float4 curClip : TEXCOORD1, float4 prevClip : TEXCOORD2) {
    VoicePassLinearOut o;
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(2.0, 1.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 1.05, albedo.a);
    o.Normal = float4(OctEncodeVoicePassLinear(n), saturate(gRoughnessScale * 1.1), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.0, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
    return o;
}

float3 AcesLayerPassOrdered(float3 x) { return saturate((x * (2.312 * x + 0.035)) / (x * (2.372 * x + 0.611) + 0.152)); }
float3 HableLayerPassOrdered(float3 x) {
    const float A = 0.125, B = 0.517, C = 0.090, D = 0.208, E = 0.024, F = 0.317;
    return ((x * (A * x + C * B) + D * E) / (x * (A * x + B) + D * F)) - E / F;
}
float3 TonemapLayerPassOrdered(float3 hdr, float exposure, Texture3D lut, SamplerState s) {
    float3 c = hdr * exposure;
    c = lerp(AcesLayerPassOrdered(c), HableLayerPassOrdered(c) / HableLayerPassOrdered(float3(10.22, 11.65, 10.73)), 0.01);
    c = pow(c, 1.0 / 2.2);
    return lut.Sample(s, c * (31.0 / 32.0) + 0.5 / 32.0).rgb;
}

struct ChunkPassLiteOut {
    float4 Albedo   : SV_Target0;
    float4 Normal   : SV_Target1;
    float4 Material : SV_Target2;
    float2 Velocity : SV_Target3;
};
float2 OctWrapChunkPassLite(float2 v) { return (1.0 - abs(v.yx)) * float2(v.x >= 0 ? 1 : -1, v.y >= 0 ? 1 : -1); }
float2 OctEncodeChunkPassLite(float3 n) {
    n /= (abs(n.x) + abs(n.y) + abs(n.z));
    n.xy = n.z >= 0 ? n.xy : OctWrapChunkPassLite(n.xy);
    return n.xy * 0.5 + 0.5;
}
ChunkPassLiteOut MainChunkPassLite(float4 pos : SV_Position, float3 nrm : NORMAL, float2 uv : TEXCOORD0, float4 curClip : TEXCOORD1, float4 prevClip : TEXCOORD2) {
    ChunkPassLiteOut o;
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(2.0, 1.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 1.0, albedo.a);
    o.Normal = float4(OctEncodeChunkPassLite(n), saturate(gRoughnessScale * 1.1), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.25, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
    return o;
}

struct CursorPassOut {
    float4 Albedo   : SV_Target0;
    float4 Normal   : SV_Target1;
    float4 Material : SV_Target2;
    float2 Velocity : SV_Target3;
};
float2 OctWrapCursorPass(float2 v) { return (1.0 - abs(v.yx)) * float2(v.x >= 0 ? 1 : -1, v.y >= 0 ? 1 : -1); }
float2 OctEncodeCursorPass(float3 n) {
    n /= (abs(n.x) + abs(n.y) + abs(n.z));
    n.xy = n.z >= 0 ? n.xy : OctWrapCursorPass(n.xy);
    return n.xy * 0.5 + 0.5;
}
CursorPassOut MainCursorPass(float4 pos : SV_Position, float3 nrm : NORMAL, float2 uv : TEXCOORD0, float4 curClip : TEXCOORD1, float4 prevClip : TEXCOORD2) {
    CursorPassOut o;
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(1.0, 4.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 1.0, albedo.a);
    o.Normal = float4(OctEncodeCursorPass(n), saturate(gRoughnessScale * 1.1), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.25, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
    return o;
}

static const float3 kSsaoKernelLayerPassLinear[32] = {
    float3(-0.00036, 0.02407, 0.09706),
    float3(-0.03217, -0.06462, 0.07047),
    float3(-0.06674, 0.03985, 0.06836),
    float3(0.05407, -0.00347, 0.09332),
    float3(0.03311, -0.08359, 0.07019),
    float3(0.09318, -0.02560, 0.07443),
    float3(-0.08208, -0.00451, 0.10282),
    float3(0.06173, -0.09473, 0.08766),
    float3(0.10108, -0.07109, 0.09563),
    float3(-0.10759, 0.11963, 0.05850),
    float3(-0.06101, -0.17611, 0.02378),
    float3(-0.00840, 0.15518, 0.13575),
    float3(-0.06067, 0.01583, 0.21771),
    float3(0.03293, -0.02497, 0.24508),
    float3(-0.15361, -0.16763, 0.14977),
    float3(0.12094, -0.23467, 0.13769),
    float3(-0.18806, 0.07539, 0.25412),
    float3(-0.25943, 0.22008, 0.09788),
    float3(0.31527, -0.17063, 0.13976),
    float3(0.37745, -0.09151, 0.15258),
    float3(0.01876, -0.29510, 0.34128),
    float3(-0.24823, -0.41858, 0.03040),
    float3(-0.35751, -0.38230, 0.04554),
    float3(0.16655, -0.23391, 0.48653),
    float3(-0.38578, 0.35649, 0.30270),
    float3(0.03312, 0.64618, 0.05445),
    float3(0.33626, 0.06313, 0.60397),
    float3(-0.65900, 0.10834, 0.32040),
    float3(0.54850, 0.26356, 0.50230),
    float3(-0.19279, 0.52576, 0.62498),
    float3(-0.49913, -0.64501, 0.35879),
    float3(0.48074, 0.65647, 0.47986)
};
float SsaoLayerPassLinear(float2 uv, float3 viewPos, float3 viewNrm, float2 noiseScale) {
    float3 rv = gNoise.Sample(gPointWrap, uv * noiseScale).xyz * 2.0 - 1.0;
    float3 t = normalize(rv - viewNrm * dot(rv, viewNrm));
    float3x3 tbn = float3x3(t, cross(viewNrm, t), viewNrm);
    float occ = 0.0;
    [unroll]
    for (int i = 0; i < 32; ++i) {
        float3 sp = viewPos + mul(kSsaoKernelLayerPassLinear[i], tbn) * 0.4;
        float4 pp = mul(gProj, float4(sp, 1.0));
        float2 suv = pp.xy / pp.w * float2(0.5, -0.5) + 0.5;
        float d = gLinearDepth.SampleLevel(gPointClamp, suv, 0);
        occ += (d <= sp.z - 0.02 ? 1.0 : 0.0) * smoothstep(0.0, 1.0, 0.75 / abs(viewPos.z - d));
    }
    return 1.0 - occ / 32.0;
}

float3 KarisNodePass(float3 c) { return c / (1.0 + dot(c, float3(0.2126, 0.7152, 0.0722))); }
float3 DownNodePass(Texture2D src, SamplerState s, float2 uv, float2 texel) {
    float3 a = src.Sample(s, uv + texel * float2(-2, -2)).rgb, b = src.Sample(s, uv + texel * float2(0, -2)).rgb, c = src.Sample(s, uv + texel * float2(2, -2)).rgb;
    float3 d = src.Sample(s, uv + texel * float2(-1, -1)).rgb, e = src.Sample(s, uv + texel * float2(1, -1)).rgb;
    float3 f = src.Sample(s, uv + texel * float2(-2, 0)).rgb, g = src.Sample(s, uv).rgb, h = src.Sample(s, uv + texel * float2(2, 0)).rgb;
    float3 i = src.Sample(s, uv + texel * float2(-1, 1)).rgb, j = src.Sample(s, uv + texel * float2(1, 1)).rgb;
    float3 k = src.Sample(s, uv + texel * float2(-2, 2)).rgb, l = src.Sample(s, uv + texel * float2(0, 2)).rgb, m = src.Sample(s, uv + texel * float2(2, 2)).rgb;
    float3 g0 = KarisNodePass((a + b + f + g) * 0.25), g1 = KarisNodePass((b + c + g + h) * 0.25), g2 = KarisNodePass((f + g + k + l) * 0.25), g3 = KarisNodePass((g + h + l + m) * 0.25), g4 = KarisNodePass((d + e + i + j) * 0.25);
    return g0 * 0.125 + g1 * 0.125 + g2 * 0.125 + g3 * 0.125 + g4 * 0.5;
}
float3 UpNodePass(Texture2D src, SamplerState s, float2 uv, float2 texel, float radius) {
    float4 o = texel.xyxy * float4(1, 1, -1, 0) * radius;
    float3 sum = src.Sample(s, uv - o.xy).rgb + 2 * src.Sample(s, uv - o.wy).rgb + src.Sample(s, uv + o.zy).rgb;
    sum += 2 * src.Sample(s, uv - o.xw).rgb + 4 * src.Sample(s, uv).rgb + 2 * src.Sample(s, uv + o.xw).rgb;
    sum += src.Sample(s, uv - o.zy).rgb + 2 * src.Sample(s, uv + o.wy).rgb + src.Sample(s, uv + o.xy).rgb;
    return sum * (1.0 / 16.0);
}

struct ProbePassOut {
    float4 Albedo   : SV_Target0;
    float4 Normal   : SV_Target1;
    float4 Material : SV_Target2;
    float2 Velocity : SV_Target3;
};
float2 OctWrapProbePass(float2 v) { return (1.0 - abs(v.yx)) * float2(v.x >= 0 ? 1 : -1, v.y >= 0 ? 1 : -1); }
float2 OctEncodeProbePass(float3 n) {
    n /= (abs(n.x) + abs(n.y) + abs(n.z));
    n.xy = n.z >= 0 ? n.xy : OctWrapProbePass(n.xy);
    return n.xy * 0.5 + 0.5;
}
ProbePassOut MainProbePass(float4 pos : SV_Position, float3 nrm : NORMAL, float2 uv : TEXCOORD0, float4 curClip : TEXCOORD1, float4 prevClip : TEXCOORD2) {
    ProbePassOut o;
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(4.0, 1.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 0.98, albedo.a);
    o.Normal = float4(OctEncodeProbePass(n), saturate(gRoughnessScale * 0.9), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.25, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
    return o;
}

static const float3 kSsaoKernelChannelPassOrdered[24] = {
    float3(-0.04070, 0.08614, 0.03038),
    float3(-0.08665, -0.05112, 0.01394),
    float3(0.04583, 0.00847, 0.09548),
    float3(0.02200, -0.11139, 0.01085),
    float3(-0.05015, 0.01406, 0.11363),
    float3(-0.01990, 0.13257, 0.03699),
    float3(-0.04585, -0.12900, 0.07531),
    float3(-0.15197, -0.07481, 0.04984),
    float3(0.10062, -0.08242, 0.15193),
    float3(0.05539, 0.16066, 0.14984),
    float3(-0.18951, 0.02788, 0.17021),
    float3(-0.02978, -0.19152, 0.21446),
    float3(0.11523, -0.26665, 0.14576),
    float3(0.19637, 0.25645, 0.16796),
    float3(-0.05034, 0.37430, 0.14968),
    float3(0.30425, -0.01924, 0.33313),
    float3(0.38352, 0.25298, 0.19726),
    float3(0.51070, -0.18980, 0.08590),
    float3(-0.60220, -0.04091, 0.05676),
    float3(-0.25071, -0.15083, 0.59613),
    float3(-0.45396, -0.52550, 0.20830),
    float3(0.59580, 0.49645, 0.14552),
    float3(0.55732, -0.53296, 0.37218),
    float3(-0.81651, 0.01092, 0.43786)
};
float SsaoChannelPassOrdered(float2 uv, float3 viewPos, float3 viewNrm, float2 noiseScale) {
    float3 rv = gNoise.Sample(gPointWrap, uv * noiseScale).xyz * 2.0 - 1.0;
    float3 t = normalize(rv - viewNrm * dot(rv, viewNrm));
    float3x3 tbn = float3x3(t, cross(viewNrm, t), viewNrm);
    float occ = 0.0;
    [unroll]
    for (int i = 0; i < 24; ++i) {
        float3 sp = viewPos + mul(kSsaoKernelChannelPassOrdered[i], tbn) * 0.4;
        float4 pp = mul(gProj, float4(sp, 1.0));
        float2 suv = pp.xy / pp.w * float2(0.5, -0.5) + 0.5;
        float d = gLinearDepth.SampleLevel(gPointClamp, suv, 0);
        occ += (d <= sp.z - 0.04 ? 1.0 : 0.0) * smoothstep(0.0, 1.0, 0.5 / abs(viewPos.z - d));
    }
    return 1.0 - occ / 24.0;
}

static const float2 kPoissonD7B7[32] = {
    float2(0.01839, -0.63182), float2(-0.14417, 0.43719), float2(-0.79080, -0.38229),
    float2(-0.23255, -0.36160), float2(0.87067, 0.28037), float2(0.76262, -0.10686),
    float2(0.38811, -0.54107), float2(0.01223, 0.29332), float2(-0.30587, -0.83417),
    float2(-0.69269, 0.69487), float2(0.83006, -0.45924), float2(-0.79617, -0.58626),
    float2(0.84510, 0.30788), float2(-0.90932, -0.22746), float2(-0.10645, -0.82112),
    float2(-0.97017, -0.15840), float2(-0.04052, 0.85380), float2(-0.50947, -0.78120),
    float2(0.39645, -0.21801), float2(0.31262, 0.18404), float2(0.81278, -0.52377),
    float2(-0.25702, -0.95737), float2(-0.56121, -0.27660), float2(-0.33885, 0.54017),
    float2(0.38122, 0.87225), float2(0.26251, 0.46768), float2(0.30779, 0.84550),
    float2(0.22967, -0.14669), float2(0.16425, -0.12266), float2(-0.80236, 0.17737),
    float2(0.23965, 0.72603), float2(0.15852, 0.76665)
};

