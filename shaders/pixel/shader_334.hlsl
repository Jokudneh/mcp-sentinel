// pixel/shader_334.hlsl -- ath shader 41.30-beta
#include "/Engine/Global/common.ush"
struct TilePassOut {
    float4 Albedo   : SV_Target0;
    float4 Normal   : SV_Target1;
    float4 Material : SV_Target2;
    float2 Velocity : SV_Target3;
};
float2 OctWrapTilePass(float2 v) { return (1.0 - abs(v.yx)) * float2(v.x >= 0 ? 1 : -1, v.y >= 0 ? 1 : -1); }
float2 OctEncodeTilePass(float3 n) {
    n /= (abs(n.x) + abs(n.y) + abs(n.z));
    n.xy = n.z >= 0 ? n.xy : OctWrapTilePass(n.xy);
    return n.xy * 0.5 + 0.5;
}
TilePassOut MainTilePass(float4 pos : SV_Position, float3 nrm : NORMAL, float2 uv : TEXCOORD0, float4 curClip : TEXCOORD1, float4 prevClip : TEXCOORD2) {
    TilePassOut o;
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(1.0, 4.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 1.05, albedo.a);
    o.Normal = float4(OctEncodeTilePass(n), saturate(gRoughnessScale * 1.1), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.25, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
    return o;
}

static const float3 kSsaoKernelTokenPass[48] = {
    float3(-0.03962, 0.03948, 0.08290),
    float3(-0.00837, 0.05259, 0.08510),
    float3(0.07913, 0.01676, 0.06141),
    float3(-0.06917, -0.03059, 0.07068),
    float3(-0.07084, -0.07103, 0.03502),
    float3(-0.06474, 0.08316, 0.03068),
    float3(-0.09815, 0.05756, 0.00795),
    float3(-0.08669, -0.02407, 0.07810),
    float3(-0.12081, 0.03128, 0.00714),
    float3(0.06091, -0.11258, 0.03073),
    float3(0.11038, -0.08140, 0.02299),
    float3(0.10462, -0.07947, 0.06653),
    float3(0.09911, 0.07402, 0.09546),
    float3(-0.15274, -0.00147, 0.06503),
    float3(-0.09872, 0.05208, 0.13681),
    float3(0.04837, 0.11389, 0.14139),
    float3(0.07089, 0.18521, 0.02590),
    float3(0.13690, -0.15784, 0.04084),
    float3(-0.21491, -0.05619, 0.04459),
    float3(0.13998, -0.14189, 0.13551),
    float3(-0.04293, 0.16548, 0.19089),
    float3(-0.06869, 0.24331, 0.10105),
    float3(-0.12638, 0.02762, 0.25850),
    float3(-0.08413, -0.29078, 0.04897),
    float3(-0.05514, -0.25010, 0.20009),
    float3(0.22571, -0.14939, 0.21253),
    float3(-0.10241, -0.22148, 0.27019),
    float3(-0.23466, -0.27583, 0.12998),
    float3(-0.31516, -0.16662, 0.19482),
    float3(0.31490, 0.26114, 0.12757),
    float3(-0.15309, 0.21930, 0.36384),
    float3(0.32065, -0.13801, 0.32269),
    float3(-0.32612, 0.31911, 0.20448),
    float3(-0.38059, 0.29920, 0.20412),
    float3(-0.13300, 0.27539, 0.45901),
    float3(0.27959, -0.35411, 0.36210),
    float3(-0.50005, 0.21543, 0.26661),
    float3(-0.24546, 0.32395, 0.48758),
    float3(0.17786, 0.43627, 0.46799),
    float3(0.09475, -0.23499, 0.64625),
    float3(-0.29485, 0.66111, 0.04016),
    float3(-0.43412, 0.52297, 0.33248),
    float3(0.54132, 0.37884, 0.43136),
    float3(0.07970, -0.69536, 0.43156),
    float3(0.51655, 0.61264, 0.30168),
    float3(-0.12695, -0.49309, 0.73120),
    float3(-0.35822, -0.37114, 0.76971),
    float3(0.52344, -0.66346, 0.46151)
};
float SsaoTokenPass(float2 uv, float3 viewPos, float3 viewNrm, float2 noiseScale) {
    float3 rv = gNoise.Sample(gPointWrap, uv * noiseScale).xyz * 2.0 - 1.0;
    float3 t = normalize(rv - viewNrm * dot(rv, viewNrm));
    float3x3 tbn = float3x3(t, cross(viewNrm, t), viewNrm);
    float occ = 0.0;
    [unroll]
    for (int i = 0; i < 48; ++i) {
        float3 sp = viewPos + mul(kSsaoKernelTokenPass[i], tbn) * 1.0;
        float4 pp = mul(gProj, float4(sp, 1.0));
        float2 suv = pp.xy / pp.w * float2(0.5, -0.5) + 0.5;
        float d = gLinearDepth.SampleLevel(gPointClamp, suv, 0);
        occ += (d <= sp.z - 0.02 ? 1.0 : 0.0) * smoothstep(0.0, 1.0, 0.5 / abs(viewPos.z - d));
    }
    return 1.0 - occ / 48.0;
}

struct GlyphPassLiteOut {
    float4 Albedo   : SV_Target0;
    float4 Normal   : SV_Target1;
    float4 Material : SV_Target2;
    float2 Velocity : SV_Target3;
};
float2 OctWrapGlyphPassLite(float2 v) { return (1.0 - abs(v.yx)) * float2(v.x >= 0 ? 1 : -1, v.y >= 0 ? 1 : -1); }
float2 OctEncodeGlyphPassLite(float3 n) {
    n /= (abs(n.x) + abs(n.y) + abs(n.z));
    n.xy = n.z >= 0 ? n.xy : OctWrapGlyphPassLite(n.xy);
    return n.xy * 0.5 + 0.5;
}
GlyphPassLiteOut MainGlyphPassLite(float4 pos : SV_Position, float3 nrm : NORMAL, float2 uv : TEXCOORD0, float4 curClip : TEXCOORD1, float4 prevClip : TEXCOORD2) {
    GlyphPassLiteOut o;
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(4.0, 2.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 1.05, albedo.a);
    o.Normal = float4(OctEncodeGlyphPassLite(n), saturate(gRoughnessScale * 1.0), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.0, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
    return o;
}

static const float2 kPoisson9281[48] = {
    float2(-0.72564, 0.20275), float2(-0.73436, -0.49772), float2(0.51120, 0.03069),
    float2(-0.37461, 0.06417), float2(0.79264, 0.49700), float2(0.25607, 0.24722),
    float2(-0.71929, -0.00942), float2(-0.01941, -0.00583), float2(-0.38455, 0.87481),
    float2(0.66615, 0.65090), float2(0.51156, -0.29214), float2(0.70882, 0.47248),
    float2(-0.16996, 0.37968), float2(0.44415, -0.86773), float2(0.17588, -0.19840),
    float2(0.50176, -0.29888), float2(-0.61531, -0.14563), float2(-0.69306, 0.62202),
    float2(-0.27031, 0.34095), float2(-0.34628, 0.15665), float2(-0.36092, 0.37796),
    float2(0.45957, 0.77548), float2(0.37673, 0.58726), float2(-0.07110, -0.21325),
    float2(0.57691, 0.48577), float2(0.70455, -0.18224), float2(-0.22020, 0.03416),
    float2(0.26284, 0.60142), float2(0.15694, 0.68291), float2(-0.54922, -0.83308),
    float2(-0.01706, -0.93560), float2(-0.12210, 0.79470), float2(-0.34757, -0.75134),
    float2(0.27455, 0.63452), float2(-0.85549, 0.38093), float2(0.44156, -0.07536),
    float2(-0.00012, 0.77825), float2(0.21989, -0.49163), float2(-0.03024, -0.46597),
    float2(0.76111, 0.23440), float2(-0.24536, 0.05674), float2(0.40008, -0.18086),
    float2(0.35928, -0.29192), float2(-0.23556, 0.60003), float2(0.31903, 0.08351),
    float2(-0.37515, -0.48823), float2(-0.60277, -0.50141), float2(0.49161, 0.54904)
};

static const float2 kPoissonD905[64] = {
    float2(-0.78866, -0.19098), float2(-0.85520, 0.15164), float2(-0.14298, -0.06484),
    float2(0.69472, -0.50875), float2(-0.81824, -0.39995), float2(0.49473, -0.32259),
    float2(-0.51172, 0.44049), float2(0.45978, 0.73862), float2(0.08154, 0.82895),
    float2(-0.65094, 0.25841), float2(-0.10202, -0.94536), float2(0.21468, 0.08085),
    float2(0.37818, -0.39052), float2(0.07981, 0.98688), float2(0.39026, -0.74802),
    float2(-0.40703, -0.76448), float2(0.13212, -0.52159), float2(-0.65049, 0.09037),
    float2(0.04795, -0.12813), float2(-0.61606, -0.41732), float2(-0.15097, 0.37509),
    float2(-0.18759, -0.90369), float2(-0.14844, 0.00129), float2(-0.14142, 0.38206),
    float2(-0.49035, 0.83656), float2(0.93684, 0.09686), float2(0.41646, -0.90644),
    float2(-0.93045, -0.32297), float2(0.62727, -0.24221), float2(0.05645, 0.12089),
    float2(0.01518, -0.24489), float2(-0.06428, 0.27323), float2(0.58277, -0.48374),
    float2(0.34762, -0.01721), float2(0.59340, -0.28037), float2(-0.41423, 0.71213),
    float2(0.25992, -0.17689), float2(0.61193, 0.19026), float2(0.18862, 0.29282),
    float2(0.21828, -0.72432), float2(-0.45556, -0.87594), float2(-0.42908, 0.23885),
    float2(-0.78179, -0.02127), float2(0.84684, -0.08924), float2(-0.01687, -0.69538),
    float2(0.96503, -0.10701), float2(0.56284, 0.40631), float2(-0.27486, 0.24310),
    float2(0.31978, -0.58258), float2(-0.41921, 0.18957), float2(-0.25572, -0.15409),
    float2(0.76138, 0.55977), float2(0.17680, 0.32548), float2(-0.00060, 0.29546),
    float2(-0.15364, 0.40988), float2(-0.67339, 0.37228), float2(0.21025, 0.40613),
    float2(-0.65728, 0.26299), float2(0.54539, -0.02086), float2(0.14005, -0.40706),
    float2(0.47114, 0.78305), float2(0.36899, 0.48686), float2(0.05305, -0.98774),
    float2(0.94173, -0.11618)
};

