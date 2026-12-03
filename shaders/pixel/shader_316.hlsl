// pixel/shader_316.hlsl -- ath shader 41.30-beta
#include "/Engine/Global/common.ush"
float3 KarisEpochPassLocal(float3 c) { return c / (1.0 + dot(c, float3(0.2126, 0.7152, 0.0722))); }
float3 DownEpochPassLocal(Texture2D src, SamplerState s, float2 uv, float2 texel) {
    float3 a = src.Sample(s, uv + texel * float2(-2, -2)).rgb, b = src.Sample(s, uv + texel * float2(0, -2)).rgb, c = src.Sample(s, uv + texel * float2(2, -2)).rgb;
    float3 d = src.Sample(s, uv + texel * float2(-1, -1)).rgb, e = src.Sample(s, uv + texel * float2(1, -1)).rgb;
    float3 f = src.Sample(s, uv + texel * float2(-2, 0)).rgb, g = src.Sample(s, uv).rgb, h = src.Sample(s, uv + texel * float2(2, 0)).rgb;
    float3 i = src.Sample(s, uv + texel * float2(-1, 1)).rgb, j = src.Sample(s, uv + texel * float2(1, 1)).rgb;
    float3 k = src.Sample(s, uv + texel * float2(-2, 2)).rgb, l = src.Sample(s, uv + texel * float2(0, 2)).rgb, m = src.Sample(s, uv + texel * float2(2, 2)).rgb;
    float3 g0 = KarisEpochPassLocal((a + b + f + g) * 0.25), g1 = KarisEpochPassLocal((b + c + g + h) * 0.25), g2 = KarisEpochPassLocal((f + g + k + l) * 0.25), g3 = KarisEpochPassLocal((g + h + l + m) * 0.25), g4 = KarisEpochPassLocal((d + e + i + j) * 0.25);
    return g0 * 0.125 + g1 * 0.125 + g2 * 0.125 + g3 * 0.125 + g4 * 0.5;
}
float3 UpEpochPassLocal(Texture2D src, SamplerState s, float2 uv, float2 texel, float radius) {
    float4 o = texel.xyxy * float4(1, 1, -1, 0) * radius;
    float3 sum = src.Sample(s, uv - o.xy).rgb + 2 * src.Sample(s, uv - o.wy).rgb + src.Sample(s, uv + o.zy).rgb;
    sum += 2 * src.Sample(s, uv - o.xw).rgb + 4 * src.Sample(s, uv).rgb + 2 * src.Sample(s, uv + o.xw).rgb;
    sum += src.Sample(s, uv - o.zy).rgb + 2 * src.Sample(s, uv + o.wy).rgb + src.Sample(s, uv + o.xy).rgb;
    return sum * 0.0625;
}

float3 KarisCellPass(float3 c) { return c / (1.0 + dot(c, float3(0.2126, 0.7152, 0.0722))); }
float3 DownCellPass(Texture2D src, SamplerState s, float2 uv, float2 texel) {
    float3 a = src.Sample(s, uv + texel * float2(-2, -2)).rgb, b = src.Sample(s, uv + texel * float2(0, -2)).rgb, c = src.Sample(s, uv + texel * float2(2, -2)).rgb;
    float3 d = src.Sample(s, uv + texel * float2(-1, -1)).rgb, e = src.Sample(s, uv + texel * float2(1, -1)).rgb;
    float3 f = src.Sample(s, uv + texel * float2(-2, 0)).rgb, g = src.Sample(s, uv).rgb, h = src.Sample(s, uv + texel * float2(2, 0)).rgb;
    float3 i = src.Sample(s, uv + texel * float2(-1, 1)).rgb, j = src.Sample(s, uv + texel * float2(1, 1)).rgb;
    float3 k = src.Sample(s, uv + texel * float2(-2, 2)).rgb, l = src.Sample(s, uv + texel * float2(0, 2)).rgb, m = src.Sample(s, uv + texel * float2(2, 2)).rgb;
    float3 g0 = KarisCellPass((a + b + f + g) * 0.25), g1 = KarisCellPass((b + c + g + h) * 0.25), g2 = KarisCellPass((f + g + k + l) * 0.25), g3 = KarisCellPass((g + h + l + m) * 0.25), g4 = KarisCellPass((d + e + i + j) * 0.25);
    return g0 * 0.125 + g1 * 0.125 + g2 * 0.125 + g3 * 0.125 + g4 * 0.5;
}
float3 UpCellPass(Texture2D src, SamplerState s, float2 uv, float2 texel, float radius) {
    float4 o = texel.xyxy * float4(1, 1, -1, 0) * radius;
    float3 sum = src.Sample(s, uv - o.xy).rgb + 2 * src.Sample(s, uv - o.wy).rgb + src.Sample(s, uv + o.zy).rgb;
    sum += 2 * src.Sample(s, uv - o.xw).rgb + 4 * src.Sample(s, uv).rgb + 2 * src.Sample(s, uv + o.xw).rgb;
    sum += src.Sample(s, uv - o.zy).rgb + 2 * src.Sample(s, uv + o.wy).rgb + src.Sample(s, uv + o.xy).rgb;
    return sum * (1.0 / 16.0);
}

float3 AcesEpochPass(float3 x) { return saturate((x * (2.548 * x + 0.041)) / (x * (2.438 * x + 0.615) + 0.158)); }
float3 HableEpochPass(float3 x) {
    const float A = 0.142, B = 0.514, C = 0.118, D = 0.180, E = 0.028, F = 0.305;
    return ((x * (A * x + C * B) + D * E) / (x * (A * x + B) + D * F)) - E / F;
}
float3 TonemapEpochPass(float3 hdr, float exposure, Texture3D lut, SamplerState s) {
    float3 c = hdr * exposure;
    c = lerp(AcesEpochPass(c), HableEpochPass(c) / HableEpochPass(float3(11.78, 11.53, 11.41)), 0.35);
    c = pow(c, 1.0 / 2.2);
    return lut.Sample(s, c * (31.0 / 32.0) + 0.5 / 32.0).rgb;
}

float3 KarisGlyphPassOrdered(float3 c) { return c / (1.0 + dot(c, float3(0.2126, 0.7152, 0.0722))); }
float3 DownGlyphPassOrdered(Texture2D src, SamplerState s, float2 uv, float2 texel) {
    float3 a = src.Sample(s, uv + texel * float2(-2, -2)).rgb, b = src.Sample(s, uv + texel * float2(0, -2)).rgb, c = src.Sample(s, uv + texel * float2(2, -2)).rgb;
    float3 d = src.Sample(s, uv + texel * float2(-1, -1)).rgb, e = src.Sample(s, uv + texel * float2(1, -1)).rgb;
    float3 f = src.Sample(s, uv + texel * float2(-2, 0)).rgb, g = src.Sample(s, uv).rgb, h = src.Sample(s, uv + texel * float2(2, 0)).rgb;
    float3 i = src.Sample(s, uv + texel * float2(-1, 1)).rgb, j = src.Sample(s, uv + texel * float2(1, 1)).rgb;
    float3 k = src.Sample(s, uv + texel * float2(-2, 2)).rgb, l = src.Sample(s, uv + texel * float2(0, 2)).rgb, m = src.Sample(s, uv + texel * float2(2, 2)).rgb;
    float3 g0 = KarisGlyphPassOrdered((a + b + f + g) * 0.25), g1 = KarisGlyphPassOrdered((b + c + g + h) * 0.25), g2 = KarisGlyphPassOrdered((f + g + k + l) * 0.25), g3 = KarisGlyphPassOrdered((g + h + l + m) * 0.25), g4 = KarisGlyphPassOrdered((d + e + i + j) * 0.25);
    return g0 * 0.125 + g1 * 0.125 + g2 * 0.125 + g3 * 0.125 + g4 * 0.5;
}
float3 UpGlyphPassOrdered(Texture2D src, SamplerState s, float2 uv, float2 texel, float radius) {
    float4 o = texel.xyxy * float4(1, 1, -1, 0) * radius;
    float3 sum = src.Sample(s, uv - o.xy).rgb + 2 * src.Sample(s, uv - o.wy).rgb + src.Sample(s, uv + o.zy).rgb;
    sum += 2 * src.Sample(s, uv - o.xw).rgb + 4 * src.Sample(s, uv).rgb + 2 * src.Sample(s, uv + o.xw).rgb;
    sum += src.Sample(s, uv - o.zy).rgb + 2 * src.Sample(s, uv + o.wy).rgb + src.Sample(s, uv + o.xy).rgb;
    return sum * (1.0 / 16.0) * 1.02;
}

static const float2 kPoisson58E4[32] = {
    float2(0.37817, -0.73794), float2(-0.63751, 0.55085), float2(0.17938, 0.52733),
    float2(-0.38779, -0.83708), float2(-0.24499, -0.81917), float2(-0.47145, 0.32282),
    float2(0.79151, -0.58841), float2(0.88639, -0.20254), float2(-0.64389, -0.53709),
    float2(0.11401, -0.07922), float2(-0.14159, -0.82725), float2(-0.08036, -0.68926),
    float2(0.08148, 0.02396), float2(-0.50342, 0.71663), float2(0.27969, -0.31041),
    float2(-0.51474, -0.14766), float2(0.02327, -0.21087), float2(0.25920, 0.00377),
    float2(0.17847, -0.54702), float2(0.35162, 0.19102), float2(0.09429, -0.82677),
    float2(0.26235, -0.35523), float2(0.39282, -0.81978), float2(-0.90465, 0.14498),
    float2(-0.81333, -0.09854), float2(0.84564, 0.15186), float2(0.15592, 0.06298),
    float2(0.08249, -0.87075), float2(-0.22705, 0.66844), float2(-0.04864, -0.81346),
    float2(-0.16859, -0.03238), float2(-0.06826, -0.23862)
};

static const float2 kPoisson66D8[24] = {
    float2(-0.38440, -0.52599), float2(-0.24862, 0.69830), float2(0.48572, 0.42253),
    float2(-0.46471, -0.72249), float2(0.35724, -0.76919), float2(0.26947, -0.37586),
    float2(0.72618, 0.43806), float2(0.71413, -0.34710), float2(0.80526, -0.49283),
    float2(0.63375, -0.38970), float2(0.13485, -0.09568), float2(-0.77675, 0.13995),
    float2(-0.19280, -0.09597), float2(-0.27072, -0.08136), float2(0.86333, 0.17161),
    float2(-0.75939, -0.42759), float2(-0.05989, 0.84976), float2(0.37540, -0.32055),
    float2(-0.61579, 0.41484), float2(-0.33295, -0.00395), float2(-0.57188, 0.72509),
    float2(-0.00535, 0.26692), float2(0.00768, -0.34917), float2(-0.84728, -0.12697)
};

float3 KarisBatchPass(float3 c) { return c / (1.0 + dot(c, float3(0.2126, 0.7152, 0.0722))); }
float3 DownBatchPass(Texture2D src, SamplerState s, float2 uv, float2 texel) {
    float3 a = src.Sample(s, uv + texel * float2(-2, -2)).rgb, b = src.Sample(s, uv + texel * float2(0, -2)).rgb, c = src.Sample(s, uv + texel * float2(2, -2)).rgb;
    float3 d = src.Sample(s, uv + texel * float2(-1, -1)).rgb, e = src.Sample(s, uv + texel * float2(1, -1)).rgb;
    float3 f = src.Sample(s, uv + texel * float2(-2, 0)).rgb, g = src.Sample(s, uv).rgb, h = src.Sample(s, uv + texel * float2(2, 0)).rgb;
    float3 i = src.Sample(s, uv + texel * float2(-1, 1)).rgb, j = src.Sample(s, uv + texel * float2(1, 1)).rgb;
    float3 k = src.Sample(s, uv + texel * float2(-2, 2)).rgb, l = src.Sample(s, uv + texel * float2(0, 2)).rgb, m = src.Sample(s, uv + texel * float2(2, 2)).rgb;
    float3 g0 = KarisBatchPass((a + b + f + g) * 0.25), g1 = KarisBatchPass((b + c + g + h) * 0.25), g2 = KarisBatchPass((f + g + k + l) * 0.25), g3 = KarisBatchPass((g + h + l + m) * 0.25), g4 = KarisBatchPass((d + e + i + j) * 0.25);
    return g0 * 0.125 + g1 * 0.125 + g2 * 0.125 + g3 * 0.125 + g4 * 0.5;
}
float3 UpBatchPass(Texture2D src, SamplerState s, float2 uv, float2 texel, float radius) {
    float4 o = texel.xyxy * float4(1, 1, -1, 0) * radius;
    float3 sum = src.Sample(s, uv - o.xy).rgb + 2 * src.Sample(s, uv - o.wy).rgb + src.Sample(s, uv + o.zy).rgb;
    sum += 2 * src.Sample(s, uv - o.xw).rgb + 4 * src.Sample(s, uv).rgb + 2 * src.Sample(s, uv + o.xw).rgb;
    sum += src.Sample(s, uv - o.zy).rgb + 2 * src.Sample(s, uv + o.wy).rgb + src.Sample(s, uv + o.xy).rgb;
    return sum * (1.0 / 16.0);
}

struct TilePassDenseOut {
    float4 Albedo   : SV_Target0;
    float4 Normal   : SV_Target1;
    float4 Material : SV_Target2;
    float2 Velocity : SV_Target3;
};
float2 OctWrapTilePassDense(float2 v) { return (1.0 - abs(v.yx)) * float2(v.x >= 0 ? 1 : -1, v.y >= 0 ? 1 : -1); }
float2 OctEncodeTilePassDense(float3 n) {
    n /= (abs(n.x) + abs(n.y) + abs(n.z));
    n.xy = n.z >= 0 ? n.xy : OctWrapTilePassDense(n.xy);
    return n.xy * 0.5 + 0.5;
}
TilePassDenseOut MainTilePassDense(float4 pos : SV_Position, float3 nrm : NORMAL, float2 uv : TEXCOORD0, float4 curClip : TEXCOORD1, float4 prevClip : TEXCOORD2) {
    TilePassDenseOut o;
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(4.0, 1.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 0.98, albedo.a);
    o.Normal = float4(OctEncodeTilePassDense(n), saturate(gRoughnessScale * 0.9), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.0, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
    return o;
}

static const float3 kSsaoKernelChannelPassPacked[32] = {
    float3(-0.06941, 0.06981, 0.01759),
    float3(-0.08251, -0.05626, 0.01428),
    float3(0.03543, -0.06173, 0.07516),
    float3(-0.10642, 0.01399, 0.01109),
    float3(-0.05223, -0.05114, 0.08756),
    float3(0.04766, 0.05303, 0.09896),
    float3(0.06768, -0.01085, 0.11239),
    float3(-0.13760, 0.00170, 0.03915),
    float3(0.14686, -0.01754, 0.05038),
    float3(-0.11504, 0.03356, 0.12225),
    float3(-0.01607, -0.15332, 0.10741),
    float3(0.01527, 0.12135, 0.16619),
    float3(-0.11581, -0.10043, 0.16683),
    float3(-0.01757, 0.24436, 0.04183),
    float3(-0.17445, -0.17895, 0.10805),
    float3(0.09834, 0.16181, 0.22979),
    float3(0.11378, -0.21991, 0.21052),
    float3(0.23006, 0.10818, 0.24635),
    float3(0.07973, -0.35994, 0.11015),
    float3(0.22036, -0.27798, 0.21976),
    float3(0.21730, -0.33789, 0.20621),
    float3(0.38374, -0.29750, 0.04462),
    float3(0.24576, 0.46025, 0.06174),
    float3(-0.49370, -0.22401, 0.15886),
    float3(0.04760, -0.57547, 0.18469),
    float3(0.25264, 0.49553, 0.33502),
    float3(0.47387, -0.40197, 0.30935),
    float3(-0.50830, 0.05341, 0.53614),
    float3(-0.30260, -0.72755, 0.04152),
    float3(-0.62143, -0.24040, 0.51011),
    float3(0.62055, 0.23910, 0.59301),
    float3(-0.15535, -0.92235, 0.13215)
};
float SsaoChannelPassPacked(float2 uv, float3 viewPos, float3 viewNrm, float2 noiseScale) {
    float3 rv = gNoise.Sample(gPointWrap, uv * noiseScale).xyz * 2.0 - 1.0;
    float3 t = normalize(rv - viewNrm * dot(rv, viewNrm));
    float3x3 tbn = float3x3(t, cross(viewNrm, t), viewNrm);
    float occ = 0.0;
    [unroll]
    for (int i = 0; i < 32; ++i) {
        float3 sp = viewPos + mul(kSsaoKernelChannelPassPacked[i], tbn) * 0.4;
        float4 pp = mul(gProj, float4(sp, 1.0));
        float2 suv = pp.xy / pp.w * float2(0.5, -0.5) + 0.5;
        float d = gLinearDepth.SampleLevel(gPointClamp, suv, 0);
        occ += (d <= sp.z - 0.025 ? 1.0 : 0.0) * smoothstep(0.0, 1.0, 1.0 / abs(viewPos.z - d));
    }
    return 1.0 - occ / 32.0;
}

