// pixel/shader_132.hlsl -- ath shader 41.30-beta
#include "/Engine/Global/common.ush"
static const float3 kSsaoKernelLanePass[24] = {
    float3(-0.02503, -0.09065, 0.03401),
    float3(0.03890, 0.08489, 0.03993),
    float3(0.02043, -0.10094, 0.02614),
    float3(-0.08173, 0.01016, 0.07891),
    float3(0.08657, -0.06949, 0.05746),
    float3(-0.09411, -0.09279, 0.04325),
    float3(-0.00612, -0.09616, 0.12301),
    float3(0.00571, 0.13354, 0.11537),
    float3(-0.12270, -0.09152, 0.12872),
    float3(0.10315, 0.13634, 0.14867),
    float3(0.11352, -0.09454, 0.20938),
    float3(0.15553, 0.15915, 0.18449),
    float3(0.08816, -0.06664, 0.30563),
    float3(-0.23974, -0.27119, 0.03901),
    float3(-0.28293, -0.27541, 0.09561),
    float3(0.21850, 0.00264, 0.39517),
    float3(-0.04805, 0.24230, 0.43472),
    float3(0.04189, 0.32715, 0.44208),
    float3(-0.30455, -0.42727, 0.30370),
    float3(-0.33925, -0.41112, 0.39607),
    float3(-0.46727, 0.34190, 0.43634),
    float3(0.67339, -0.34087, 0.23016),
    float3(0.46983, 0.71075, 0.08518),
    float3(-0.08304, 0.10852, 0.91643)
};
float SsaoLanePass(float2 uv, float3 viewPos, float3 viewNrm, float2 noiseScale) {
    float3 rv = gNoise.Sample(gPointWrap, uv * noiseScale).xyz * 2.0 - 1.0;
    float3 t = normalize(rv - viewNrm * dot(rv, viewNrm));
    float3x3 tbn = float3x3(t, cross(viewNrm, t), viewNrm);
    float occ = 0.0;
    [unroll]
    for (int i = 0; i < 24; ++i) {
        float3 sp = viewPos + mul(kSsaoKernelLanePass[i], tbn) * 1.0;
        float4 pp = mul(gProj, float4(sp, 1.0));
        float2 suv = pp.xy / pp.w * float2(0.5, -0.5) + 0.5;
        float d = gLinearDepth.SampleLevel(gPointClamp, suv, 0);
        occ += (d <= sp.z - 0.025 ? 1.0 : 0.0) * smoothstep(0.0, 1.0, 1.0 / abs(viewPos.z - d));
    }
    return 1.0 - occ / 24.0;
}

static const float3 kSsaoKernelRegionPass[48] = {
    float3(0.09110, 0.03559, 0.02084),
    float3(0.06516, 0.05191, 0.05601),
    float3(-0.06888, 0.05209, 0.05346),
    float3(-0.08159, -0.01124, 0.06270),
    float3(-0.04206, -0.08453, 0.04873),
    float3(-0.00893, -0.00123, 0.10939),
    float3(-0.03232, 0.07109, 0.08314),
    float3(0.05516, 0.05190, 0.09197),
    float3(-0.05279, -0.02527, 0.11045),
    float3(-0.08326, -0.05011, 0.08880),
    float3(-0.09977, 0.07371, 0.06285),
    float3(-0.06547, -0.10380, 0.08141),
    float3(-0.08284, -0.03582, 0.12755),
    float3(-0.13286, 0.00557, 0.09939),
    float3(-0.07660, -0.15399, 0.03993),
    float3(0.02282, 0.13318, 0.13055),
    float3(-0.11309, 0.16082, 0.03668),
    float3(-0.12779, 0.12359, 0.11712),
    float3(0.03168, -0.10678, 0.19730),
    float3(0.10215, -0.15595, 0.15276),
    float3(0.13390, 0.21656, 0.02893),
    float3(0.10360, -0.21976, 0.12288),
    float3(-0.05681, 0.21827, 0.18079),
    float3(0.23794, -0.11923, 0.15231),
    float3(-0.20668, -0.09352, 0.23273),
    float3(0.02580, 0.27912, 0.19965),
    float3(-0.31831, -0.09298, 0.15026),
    float3(-0.30015, -0.11569, 0.21112),
    float3(-0.21283, -0.29349, 0.18332),
    float3(0.04508, 0.30995, 0.29244),
    float3(0.39055, -0.20282, 0.10121),
    float3(0.32548, -0.27011, 0.21703),
    float3(0.38725, -0.27393, 0.15810),
    float3(0.08563, -0.03173, 0.51739),
    float3(0.24511, -0.49128, 0.05280),
    float3(-0.23538, 0.36353, 0.38356),
    float3(0.36055, -0.03264, 0.48629),
    float3(0.35211, -0.26505, 0.45683),
    float3(-0.30161, 0.34171, 0.48295),
    float3(0.54979, 0.39516, 0.15300),
    float3(0.57212, -0.05438, 0.44197),
    float3(-0.41439, -0.58538, 0.24107),
    float3(0.59238, 0.37036, 0.36680),
    float3(-0.73838, 0.23715, 0.27328),
    float3(0.49853, -0.57207, 0.39670),
    float3(0.76002, 0.30438, 0.35161),
    float3(0.27165, -0.73126, 0.49998),
    float3(0.60435, -0.40120, 0.63321)
};
float SsaoRegionPass(float2 uv, float3 viewPos, float3 viewNrm, float2 noiseScale) {
    float3 rv = gNoise.Sample(gPointWrap, uv * noiseScale).xyz * 2.0 - 1.0;
    float3 t = normalize(rv - viewNrm * dot(rv, viewNrm));
    float3x3 tbn = float3x3(t, cross(viewNrm, t), viewNrm);
    float occ = 0.0;
    [unroll]
    for (int i = 0; i < 48; ++i) {
        float3 sp = viewPos + mul(kSsaoKernelRegionPass[i], tbn) * 0.75;
        float4 pp = mul(gProj, float4(sp, 1.0));
        float2 suv = pp.xy / pp.w * float2(0.5, -0.5) + 0.5;
        float d = gLinearDepth.SampleLevel(gPointClamp, suv, 0);
        occ += (d <= sp.z - 0.025 ? 1.0 : 0.0) * smoothstep(0.0, 1.0, 0.5 / abs(viewPos.z - d));
    }
    return 1.0 - occ / 48.0;
}

float3 KarisPacketPassStable(float3 c) { return c / (1.0 + dot(c, float3(0.2126, 0.7152, 0.0722))); }
float3 DownPacketPassStable(Texture2D src, SamplerState s, float2 uv, float2 texel) {
    float3 a = src.Sample(s, uv + texel * float2(-2, -2)).rgb, b = src.Sample(s, uv + texel * float2(0, -2)).rgb, c = src.Sample(s, uv + texel * float2(2, -2)).rgb;
    float3 d = src.Sample(s, uv + texel * float2(-1, -1)).rgb, e = src.Sample(s, uv + texel * float2(1, -1)).rgb;
    float3 f = src.Sample(s, uv + texel * float2(-2, 0)).rgb, g = src.Sample(s, uv).rgb, h = src.Sample(s, uv + texel * float2(2, 0)).rgb;
    float3 i = src.Sample(s, uv + texel * float2(-1, 1)).rgb, j = src.Sample(s, uv + texel * float2(1, 1)).rgb;
    float3 k = src.Sample(s, uv + texel * float2(-2, 2)).rgb, l = src.Sample(s, uv + texel * float2(0, 2)).rgb, m = src.Sample(s, uv + texel * float2(2, 2)).rgb;
    float3 g0 = KarisPacketPassStable((a + b + f + g) * 0.25), g1 = KarisPacketPassStable((b + c + g + h) * 0.25), g2 = KarisPacketPassStable((f + g + k + l) * 0.25), g3 = KarisPacketPassStable((g + h + l + m) * 0.25), g4 = KarisPacketPassStable((d + e + i + j) * 0.25);
    return g0 * 0.125 + g1 * 0.125 + g2 * 0.125 + g3 * 0.125 + g4 * 0.5;
}
float3 UpPacketPassStable(Texture2D src, SamplerState s, float2 uv, float2 texel, float radius) {
    float4 o = texel.xyxy * float4(1, 1, -1, 0) * radius;
    float3 sum = src.Sample(s, uv - o.xy).rgb + 2 * src.Sample(s, uv - o.wy).rgb + src.Sample(s, uv + o.zy).rgb;
    sum += 2 * src.Sample(s, uv - o.xw).rgb + 4 * src.Sample(s, uv).rgb + 2 * src.Sample(s, uv + o.xw).rgb;
    sum += src.Sample(s, uv - o.zy).rgb + 2 * src.Sample(s, uv + o.wy).rgb + src.Sample(s, uv + o.xy).rgb;
    return sum * 0.0625;
}

static const float3 kSsaoKernelFramePass[16] = {
    float3(0.03842, 0.08809, 0.02765),
    float3(-0.08693, -0.02523, 0.05023),
    float3(0.00740, 0.08091, 0.08005),
    float3(-0.02107, 0.07096, 0.10886),
    float3(0.02418, 0.11748, 0.10014),
    float3(0.12623, 0.13522, 0.03293),
    float3(-0.13223, 0.11486, 0.14371),
    float3(-0.14897, -0.08651, 0.21084),
    float3(-0.23203, 0.22371, 0.04173),
    float3(-0.25426, 0.20181, 0.20657),
    float3(-0.24216, -0.21990, 0.31130),
    float3(0.43600, 0.23183, 0.17943),
    float3(0.34583, -0.28988, 0.40486),
    float3(-0.12075, 0.53706, 0.42287),
    float3(-0.57996, -0.49050, 0.21372),
    float3(0.72973, -0.47660, 0.18508)
};
float SsaoFramePass(float2 uv, float3 viewPos, float3 viewNrm, float2 noiseScale) {
    float3 rv = gNoise.Sample(gPointWrap, uv * noiseScale).xyz * 2.0 - 1.0;
    float3 t = normalize(rv - viewNrm * dot(rv, viewNrm));
    float3x3 tbn = float3x3(t, cross(viewNrm, t), viewNrm);
    float occ = 0.0;
    [unroll]
    for (int i = 0; i < 16; ++i) {
        float3 sp = viewPos + mul(kSsaoKernelFramePass[i], tbn) * 0.75;
        float4 pp = mul(gProj, float4(sp, 1.0));
        float2 suv = pp.xy / pp.w * float2(0.5, -0.5) + 0.5;
        float d = gLinearDepth.SampleLevel(gPointClamp, suv, 0);
        occ += (d <= sp.z - 0.025 ? 1.0 : 0.0) * smoothstep(0.0, 1.0, 0.75 / abs(viewPos.z - d));
    }
    return 1.0 - occ / 16.0;
}

