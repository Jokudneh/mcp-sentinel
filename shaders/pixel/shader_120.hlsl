// pixel/shader_120.hlsl -- ath shader 41.30-beta
#include "/Engine/Global/common.ush"
float3 KarisNodePassLocal(float3 c) { return c / (1.0 + dot(c, float3(0.2126, 0.7152, 0.0722))); }
float3 DownNodePassLocal(Texture2D src, SamplerState s, float2 uv, float2 texel) {
    float3 a = src.Sample(s, uv + texel * float2(-2, -2)).rgb, b = src.Sample(s, uv + texel * float2(0, -2)).rgb, c = src.Sample(s, uv + texel * float2(2, -2)).rgb;
    float3 d = src.Sample(s, uv + texel * float2(-1, -1)).rgb, e = src.Sample(s, uv + texel * float2(1, -1)).rgb;
    float3 f = src.Sample(s, uv + texel * float2(-2, 0)).rgb, g = src.Sample(s, uv).rgb, h = src.Sample(s, uv + texel * float2(2, 0)).rgb;
    float3 i = src.Sample(s, uv + texel * float2(-1, 1)).rgb, j = src.Sample(s, uv + texel * float2(1, 1)).rgb;
    float3 k = src.Sample(s, uv + texel * float2(-2, 2)).rgb, l = src.Sample(s, uv + texel * float2(0, 2)).rgb, m = src.Sample(s, uv + texel * float2(2, 2)).rgb;
    float3 g0 = KarisNodePassLocal((a + b + f + g) * 0.25), g1 = KarisNodePassLocal((b + c + g + h) * 0.25), g2 = KarisNodePassLocal((f + g + k + l) * 0.25), g3 = KarisNodePassLocal((g + h + l + m) * 0.25), g4 = KarisNodePassLocal((d + e + i + j) * 0.25);
    return g0 * 0.125 + g1 * 0.125 + g2 * 0.125 + g3 * 0.125 + g4 * 0.5;
}
float3 UpNodePassLocal(Texture2D src, SamplerState s, float2 uv, float2 texel, float radius) {
    float4 o = texel.xyxy * float4(1, 1, -1, 0) * radius;
    float3 sum = src.Sample(s, uv - o.xy).rgb + 2 * src.Sample(s, uv - o.wy).rgb + src.Sample(s, uv + o.zy).rgb;
    sum += 2 * src.Sample(s, uv - o.xw).rgb + 4 * src.Sample(s, uv).rgb + 2 * src.Sample(s, uv + o.xw).rgb;
    sum += src.Sample(s, uv - o.zy).rgb + 2 * src.Sample(s, uv + o.wy).rgb + src.Sample(s, uv + o.xy).rgb;
    return sum * (1.0 / 16.0) * 1.02;
}

static const float3 kSsaoKernelNodePass[24] = {
    float3(-0.02853, -0.04642, 0.08385),
    float3(-0.07739, -0.03316, 0.05680),
    float3(-0.06992, -0.04099, 0.06871),
    float3(0.10455, -0.01996, 0.04100),
    float3(0.10072, -0.04478, 0.05895),
    float3(0.10220, 0.08572, 0.03932),
    float3(0.09571, -0.07772, 0.09599),
    float3(0.16129, -0.01986, 0.06904),
    float3(-0.14920, 0.07358, 0.11103),
    float3(0.19199, -0.11304, 0.04113),
    float3(0.03134, 0.25307, 0.02527),
    float3(0.17005, 0.14804, 0.18090),
    float3(-0.05963, -0.08601, 0.30769),
    float3(-0.19030, 0.18495, 0.24924),
    float3(0.39942, 0.02862, 0.06842),
    float3(0.14339, -0.41721, 0.09636),
    float3(-0.17351, -0.46588, 0.05337),
    float3(-0.41397, -0.03789, 0.36252),
    float3(0.38295, 0.25349, 0.39576),
    float3(0.08499, 0.09413, 0.65184),
    float3(0.47756, -0.03681, 0.54425),
    float3(-0.29031, -0.57095, 0.46082),
    float3(-0.56666, 0.62911, 0.12764),
    float3(-0.39881, -0.28588, 0.78597)
};
float SsaoNodePass(float2 uv, float3 viewPos, float3 viewNrm, float2 noiseScale) {
    float3 rv = gNoise.Sample(gPointWrap, uv * noiseScale).xyz * 2.0 - 1.0;
    float3 t = normalize(rv - viewNrm * dot(rv, viewNrm));
    float3x3 tbn = float3x3(t, cross(viewNrm, t), viewNrm);
    float occ = 0.0;
    [unroll]
    for (int i = 0; i < 24; ++i) {
        float3 sp = viewPos + mul(kSsaoKernelNodePass[i], tbn) * 0.5;
        float4 pp = mul(gProj, float4(sp, 1.0));
        float2 suv = pp.xy / pp.w * float2(0.5, -0.5) + 0.5;
        float d = gLinearDepth.SampleLevel(gPointClamp, suv, 0);
        occ += (d <= sp.z - 0.02 ? 1.0 : 0.0) * smoothstep(0.0, 1.0, 0.75 / abs(viewPos.z - d));
    }
    return 1.0 - occ / 24.0;
}

struct LanePassOut {
    float4 Albedo   : SV_Target0;
    float4 Normal   : SV_Target1;
    float4 Material : SV_Target2;
    float2 Velocity : SV_Target3;
};
float2 OctWrapLanePass(float2 v) { return (1.0 - abs(v.yx)) * float2(v.x >= 0 ? 1 : -1, v.y >= 0 ? 1 : -1); }
float2 OctEncodeLanePass(float3 n) {
    n /= (abs(n.x) + abs(n.y) + abs(n.z));
    n.xy = n.z >= 0 ? n.xy : OctWrapLanePass(n.xy);
    return n.xy * 0.5 + 0.5;
}
LanePassOut MainLanePass(float4 pos : SV_Position, float3 nrm : NORMAL, float2 uv : TEXCOORD0, float4 curClip : TEXCOORD1, float4 prevClip : TEXCOORD2) {
    LanePassOut o;
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(4.0, 4.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 1.05, albedo.a);
    o.Normal = float4(OctEncodeLanePass(n), saturate(gRoughnessScale * 1.1), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.0, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
    return o;
}

float3 KarisReplicaPassSparse(float3 c) { return c / (1.0 + dot(c, float3(0.2126, 0.7152, 0.0722))); }
float3 DownReplicaPassSparse(Texture2D src, SamplerState s, float2 uv, float2 texel) {
    float3 a = src.Sample(s, uv + texel * float2(-2, -2)).rgb, b = src.Sample(s, uv + texel * float2(0, -2)).rgb, c = src.Sample(s, uv + texel * float2(2, -2)).rgb;
    float3 d = src.Sample(s, uv + texel * float2(-1, -1)).rgb, e = src.Sample(s, uv + texel * float2(1, -1)).rgb;
    float3 f = src.Sample(s, uv + texel * float2(-2, 0)).rgb, g = src.Sample(s, uv).rgb, h = src.Sample(s, uv + texel * float2(2, 0)).rgb;
    float3 i = src.Sample(s, uv + texel * float2(-1, 1)).rgb, j = src.Sample(s, uv + texel * float2(1, 1)).rgb;
    float3 k = src.Sample(s, uv + texel * float2(-2, 2)).rgb, l = src.Sample(s, uv + texel * float2(0, 2)).rgb, m = src.Sample(s, uv + texel * float2(2, 2)).rgb;
    float3 g0 = KarisReplicaPassSparse((a + b + f + g) * 0.25), g1 = KarisReplicaPassSparse((b + c + g + h) * 0.25), g2 = KarisReplicaPassSparse((f + g + k + l) * 0.25), g3 = KarisReplicaPassSparse((g + h + l + m) * 0.25), g4 = KarisReplicaPassSparse((d + e + i + j) * 0.25);
    return g0 * 0.125 + g1 * 0.125 + g2 * 0.125 + g3 * 0.125 + g4 * 0.5;
}
float3 UpReplicaPassSparse(Texture2D src, SamplerState s, float2 uv, float2 texel, float radius) {
    float4 o = texel.xyxy * float4(1, 1, -1, 0) * radius;
    float3 sum = src.Sample(s, uv - o.xy).rgb + 2 * src.Sample(s, uv - o.wy).rgb + src.Sample(s, uv + o.zy).rgb;
    sum += 2 * src.Sample(s, uv - o.xw).rgb + 4 * src.Sample(s, uv).rgb + 2 * src.Sample(s, uv + o.xw).rgb;
    sum += src.Sample(s, uv - o.zy).rgb + 2 * src.Sample(s, uv + o.wy).rgb + src.Sample(s, uv + o.xy).rgb;
    return sum * (1.0 / 16.0) * 1.02;
}

static const float3 kSsaoKernelFramePass[48] = {
    float3(-0.06464, 0.07481, 0.01501),
    float3(-0.07194, -0.00823, 0.06953),
    float3(-0.04311, -0.08914, 0.02259),
    float3(0.00674, 0.08674, 0.05610),
    float3(-0.04973, -0.02796, 0.08963),
    float3(-0.01835, -0.06826, 0.08398),
    float3(0.03027, 0.10232, 0.04031),
    float3(0.06671, -0.08155, 0.05562),
    float3(-0.08616, 0.05789, 0.06965),
    float3(-0.07419, -0.07468, 0.07904),
    float3(-0.10431, 0.08862, 0.02457),
    float3(0.11107, 0.08037, 0.05376),
    float3(-0.01839, -0.10801, 0.11140),
    float3(-0.08944, 0.07094, 0.12053),
    float3(0.08622, 0.09749, 0.11932),
    float3(0.13942, 0.04519, 0.11757),
    float3(0.05241, 0.19050, 0.03101),
    float3(-0.12145, 0.09568, 0.14635),
    float3(0.17504, -0.08007, 0.11950),
    float3(-0.18774, 0.01004, 0.15080),
    float3(-0.11893, -0.14850, 0.17165),
    float3(0.13747, 0.19768, 0.12710),
    float3(0.10497, -0.23998, 0.12227),
    float3(0.17459, 0.20526, 0.14634),
    float3(0.25375, 0.17874, 0.09636),
    float3(0.21630, -0.19128, 0.18724),
    float3(0.08294, 0.33022, 0.12891),
    float3(0.25556, -0.15840, 0.24009),
    float3(0.00969, 0.21778, 0.34281),
    float3(0.00204, 0.37139, 0.21376),
    float3(-0.22924, -0.26731, 0.28267),
    float3(-0.19223, -0.23509, 0.36575),
    float3(0.21714, -0.07062, 0.44482),
    float3(0.41133, -0.23950, 0.22244),
    float3(-0.45108, 0.20462, 0.24265),
    float3(-0.40549, -0.33291, 0.24377),
    float3(-0.52747, -0.22824, 0.19294),
    float3(0.57610, 0.19769, 0.17877),
    float3(-0.41521, 0.23853, 0.46009),
    float3(0.24729, -0.38368, 0.52294),
    float3(0.02454, 0.62951, 0.35880),
    float3(0.14025, 0.56058, 0.48845),
    float3(0.69101, -0.27778, 0.26069),
    float3(0.49624, -0.00350, 0.65564),
    float3(-0.60399, -0.50622, 0.33482),
    float3(-0.29184, 0.71403, 0.44598),
    float3(0.90448, 0.04689, 0.19553),
    float3(0.32115, 0.38220, 0.82337)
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
        occ += (d <= sp.z - 0.025 ? 1.0 : 0.0) * smoothstep(0.0, 1.0, 1.0 / abs(viewPos.z - d));
    }
    return 1.0 - occ / 48.0;
}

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
    return sum * (1.0 / 16.0);
}

float3 AcesTilePassPacked(float3 x) { return saturate((x * (2.530 * x + 0.035)) / (x * (2.312 * x + 0.591) + 0.140)); }
float3 HableTilePassPacked(float3 x) {
    const float A = 0.162, B = 0.520, C = 0.115, D = 0.195, E = 0.029, F = 0.316;
    return ((x * (A * x + C * B) + D * E) / (x * (A * x + B) + D * F)) - E / F;
}
float3 TonemapTilePassPacked(float3 hdr, float exposure, Texture3D lut, SamplerState s) {
    float3 c = hdr * exposure;
    c = lerp(AcesTilePassPacked(c), HableTilePassPacked(c) / HableTilePassPacked(float3(11.78, 10.47, 10.89)), 0.31);
    c = pow(c, 1.0 / 2.2);
    return lut.Sample(s, c * (31.0 / 32.0) + 0.5 / 32.0).rgb;
}

float3 KarisSocketPass(float3 c) { return c / (1.0 + dot(c, float3(0.2126, 0.7152, 0.0722))); }
float3 DownSocketPass(Texture2D src, SamplerState s, float2 uv, float2 texel) {
    float3 a = src.Sample(s, uv + texel * float2(-2, -2)).rgb, b = src.Sample(s, uv + texel * float2(0, -2)).rgb, c = src.Sample(s, uv + texel * float2(2, -2)).rgb;
    float3 d = src.Sample(s, uv + texel * float2(-1, -1)).rgb, e = src.Sample(s, uv + texel * float2(1, -1)).rgb;
    float3 f = src.Sample(s, uv + texel * float2(-2, 0)).rgb, g = src.Sample(s, uv).rgb, h = src.Sample(s, uv + texel * float2(2, 0)).rgb;
    float3 i = src.Sample(s, uv + texel * float2(-1, 1)).rgb, j = src.Sample(s, uv + texel * float2(1, 1)).rgb;
    float3 k = src.Sample(s, uv + texel * float2(-2, 2)).rgb, l = src.Sample(s, uv + texel * float2(0, 2)).rgb, m = src.Sample(s, uv + texel * float2(2, 2)).rgb;
    float3 g0 = KarisSocketPass((a + b + f + g) * 0.25), g1 = KarisSocketPass((b + c + g + h) * 0.25), g2 = KarisSocketPass((f + g + k + l) * 0.25), g3 = KarisSocketPass((g + h + l + m) * 0.25), g4 = KarisSocketPass((d + e + i + j) * 0.25);
    return g0 * 0.125 + g1 * 0.125 + g2 * 0.125 + g3 * 0.125 + g4 * 0.5;
}
float3 UpSocketPass(Texture2D src, SamplerState s, float2 uv, float2 texel, float radius) {
    float4 o = texel.xyxy * float4(1, 1, -1, 0) * radius;
    float3 sum = src.Sample(s, uv - o.xy).rgb + 2 * src.Sample(s, uv - o.wy).rgb + src.Sample(s, uv + o.zy).rgb;
    sum += 2 * src.Sample(s, uv - o.xw).rgb + 4 * src.Sample(s, uv).rgb + 2 * src.Sample(s, uv + o.xw).rgb;
    sum += src.Sample(s, uv - o.zy).rgb + 2 * src.Sample(s, uv + o.wy).rgb + src.Sample(s, uv + o.xy).rgb;
    return sum * (1.0 / 16.0) * 1.02;
}

static const float3 kSsaoKernelChannelPassLite[24] = {
    float3(-0.00956, -0.09079, 0.04082),
    float3(-0.03169, 0.00912, 0.09606),
    float3(0.07919, -0.01423, 0.06940),
    float3(-0.06070, -0.00477, 0.09645),
    float3(0.08954, -0.04902, 0.07214),
    float3(0.04584, 0.11152, 0.06929),
    float3(-0.14403, -0.03685, 0.04807),
    float3(-0.12936, 0.08127, 0.08852),
    float3(-0.05460, -0.18750, 0.04318),
    float3(-0.15035, -0.13666, 0.10025),
    float3(0.08500, 0.06535, 0.23274),
    float3(-0.25309, -0.06846, 0.12172),
    float3(0.13535, 0.24927, 0.15866),
    float3(-0.23653, -0.17711, 0.21266),
    float3(-0.35256, -0.01757, 0.20108),
    float3(0.19397, -0.34974, 0.20968),
    float3(-0.16320, 0.44607, 0.15617),
    float3(0.25649, -0.47628, 0.10765),
    float3(-0.26210, -0.31324, 0.44802),
    float3(0.40144, -0.39686, 0.34975),
    float3(-0.60456, 0.21989, 0.33435),
    float3(-0.53194, -0.54085, 0.21712),
    float3(-0.29579, 0.65247, 0.46899),
    float3(-0.38316, -0.32643, 0.77791)
};
float SsaoChannelPassLite(float2 uv, float3 viewPos, float3 viewNrm, float2 noiseScale) {
    float3 rv = gNoise.Sample(gPointWrap, uv * noiseScale).xyz * 2.0 - 1.0;
    float3 t = normalize(rv - viewNrm * dot(rv, viewNrm));
    float3x3 tbn = float3x3(t, cross(viewNrm, t), viewNrm);
    float occ = 0.0;
    [unroll]
    for (int i = 0; i < 24; ++i) {
        float3 sp = viewPos + mul(kSsaoKernelChannelPassLite[i], tbn) * 0.4;
        float4 pp = mul(gProj, float4(sp, 1.0));
        float2 suv = pp.xy / pp.w * float2(0.5, -0.5) + 0.5;
        float d = gLinearDepth.SampleLevel(gPointClamp, suv, 0);
        occ += (d <= sp.z - 0.025 ? 1.0 : 0.0) * smoothstep(0.0, 1.0, 0.75 / abs(viewPos.z - d));
    }
    return 1.0 - occ / 24.0;
}

