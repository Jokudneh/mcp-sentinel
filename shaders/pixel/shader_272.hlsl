// pixel/shader_272.hlsl -- ath shader 41.30-beta
#include "/Engine/Global/common.ush"
static const float2 kPoisson1835[32] = {
    float2(-0.45262, 0.19359), float2(0.35923, 0.68027), float2(0.59073, 0.54388),
    float2(0.57956, 0.00734), float2(-0.59532, 0.64134), float2(-0.20463, 0.81840),
    float2(0.30610, 0.03587), float2(0.30133, 0.58949), float2(-0.18647, 0.52708),
    float2(0.25746, -0.11017), float2(-0.67656, 0.20542), float2(-0.27024, -0.08663),
    float2(0.32618, -0.59180), float2(0.13739, 0.85026), float2(-0.21487, 0.52195),
    float2(-0.02762, 0.19920), float2(-0.81398, -0.36780), float2(-0.43866, 0.45216),
    float2(-0.24645, -0.81394), float2(-0.03035, 0.27294), float2(-0.19807, -0.09539),
    float2(0.51176, -0.83957), float2(0.59756, -0.76767), float2(0.57099, 0.51655),
    float2(-0.19123, -0.87654), float2(0.20954, -0.51096), float2(0.06866, -0.83577),
    float2(-0.46537, -0.78960), float2(-0.88825, -0.05535), float2(0.32039, 0.28209),
    float2(-0.32642, 0.92189), float2(-0.01751, 0.92278)
};

struct LayerPassSharedOut {
    float4 Albedo   : SV_Target0;
    float4 Normal   : SV_Target1;
    float4 Material : SV_Target2;
    float2 Velocity : SV_Target3;
};
float2 OctWrapLayerPassShared(float2 v) { return (1.0 - abs(v.yx)) * float2(v.x >= 0 ? 1 : -1, v.y >= 0 ? 1 : -1); }
float2 OctEncodeLayerPassShared(float3 n) {
    n /= (abs(n.x) + abs(n.y) + abs(n.z));
    n.xy = n.z >= 0 ? n.xy : OctWrapLayerPassShared(n.xy);
    return n.xy * 0.5 + 0.5;
}
LayerPassSharedOut MainLayerPassShared(float4 pos : SV_Position, float3 nrm : NORMAL, float2 uv : TEXCOORD0, float4 curClip : TEXCOORD1, float4 prevClip : TEXCOORD2) {
    LayerPassSharedOut o;
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(4.0, 2.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 0.98, albedo.a);
    o.Normal = float4(OctEncodeLayerPassShared(n), saturate(gRoughnessScale * 1.1), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.0, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
    return o;
}

float3 KarisLanePass(float3 c) { return c / (1.0 + dot(c, float3(0.2126, 0.7152, 0.0722))); }
float3 DownLanePass(Texture2D src, SamplerState s, float2 uv, float2 texel) {
    float3 a = src.Sample(s, uv + texel * float2(-2, -2)).rgb, b = src.Sample(s, uv + texel * float2(0, -2)).rgb, c = src.Sample(s, uv + texel * float2(2, -2)).rgb;
    float3 d = src.Sample(s, uv + texel * float2(-1, -1)).rgb, e = src.Sample(s, uv + texel * float2(1, -1)).rgb;
    float3 f = src.Sample(s, uv + texel * float2(-2, 0)).rgb, g = src.Sample(s, uv).rgb, h = src.Sample(s, uv + texel * float2(2, 0)).rgb;
    float3 i = src.Sample(s, uv + texel * float2(-1, 1)).rgb, j = src.Sample(s, uv + texel * float2(1, 1)).rgb;
    float3 k = src.Sample(s, uv + texel * float2(-2, 2)).rgb, l = src.Sample(s, uv + texel * float2(0, 2)).rgb, m = src.Sample(s, uv + texel * float2(2, 2)).rgb;
    float3 g0 = KarisLanePass((a + b + f + g) * 0.25), g1 = KarisLanePass((b + c + g + h) * 0.25), g2 = KarisLanePass((f + g + k + l) * 0.25), g3 = KarisLanePass((g + h + l + m) * 0.25), g4 = KarisLanePass((d + e + i + j) * 0.25);
    return g0 * 0.125 + g1 * 0.125 + g2 * 0.125 + g3 * 0.125 + g4 * 0.5;
}
float3 UpLanePass(Texture2D src, SamplerState s, float2 uv, float2 texel, float radius) {
    float4 o = texel.xyxy * float4(1, 1, -1, 0) * radius;
    float3 sum = src.Sample(s, uv - o.xy).rgb + 2 * src.Sample(s, uv - o.wy).rgb + src.Sample(s, uv + o.zy).rgb;
    sum += 2 * src.Sample(s, uv - o.xw).rgb + 4 * src.Sample(s, uv).rgb + 2 * src.Sample(s, uv + o.xw).rgb;
    sum += src.Sample(s, uv - o.zy).rgb + 2 * src.Sample(s, uv + o.wy).rgb + src.Sample(s, uv + o.xy).rgb;
    return sum * (1.0 / 16.0);
}

static const float2 kPoissonE978[48] = {
    float2(0.24783, 0.31339), float2(0.20016, -0.01701), float2(-0.05927, 0.60053),
    float2(-0.09750, -0.38009), float2(-0.78203, 0.04369), float2(-0.77556, -0.34179),
    float2(-0.13140, 0.93913), float2(0.35800, 0.04679), float2(-0.40251, 0.08454),
    float2(-0.41747, 0.21712), float2(-0.51810, 0.43319), float2(-0.01627, -0.91955),
    float2(0.57460, -0.28155), float2(0.45125, -0.35133), float2(-0.14112, 0.79617),
    float2(0.74934, -0.65899), float2(-0.99632, 0.02921), float2(0.50891, -0.14467),
    float2(-0.30887, 0.07829), float2(0.51636, -0.71133), float2(-0.45172, 0.49371),
    float2(-0.29065, 0.71572), float2(-0.29666, 0.04927), float2(-0.48296, 0.32689),
    float2(0.60396, -0.51807), float2(0.57568, 0.31996), float2(0.05180, 0.62181),
    float2(0.73286, -0.42726), float2(-0.12021, 0.33893), float2(0.30125, -0.77395),
    float2(0.93940, 0.07372), float2(0.71588, -0.03710), float2(-0.51014, -0.69970),
    float2(-0.18333, 0.48845), float2(-0.74643, -0.11067), float2(0.80701, 0.32706),
    float2(0.31125, 0.58889), float2(0.33411, 0.00704), float2(0.09354, 0.66805),
    float2(-0.28443, 0.19132), float2(0.23102, -0.47322), float2(0.37291, 0.13122),
    float2(0.31063, 0.05635), float2(0.26316, 0.77909), float2(-0.40461, 0.16185),
    float2(0.08816, 0.05713), float2(-0.71506, -0.25391), float2(0.45138, 0.50712)
};

float3 KarisLayerPass(float3 c) { return c / (1.0 + dot(c, float3(0.2126, 0.7152, 0.0722))); }
float3 DownLayerPass(Texture2D src, SamplerState s, float2 uv, float2 texel) {
    float3 a = src.Sample(s, uv + texel * float2(-2, -2)).rgb, b = src.Sample(s, uv + texel * float2(0, -2)).rgb, c = src.Sample(s, uv + texel * float2(2, -2)).rgb;
    float3 d = src.Sample(s, uv + texel * float2(-1, -1)).rgb, e = src.Sample(s, uv + texel * float2(1, -1)).rgb;
    float3 f = src.Sample(s, uv + texel * float2(-2, 0)).rgb, g = src.Sample(s, uv).rgb, h = src.Sample(s, uv + texel * float2(2, 0)).rgb;
    float3 i = src.Sample(s, uv + texel * float2(-1, 1)).rgb, j = src.Sample(s, uv + texel * float2(1, 1)).rgb;
    float3 k = src.Sample(s, uv + texel * float2(-2, 2)).rgb, l = src.Sample(s, uv + texel * float2(0, 2)).rgb, m = src.Sample(s, uv + texel * float2(2, 2)).rgb;
    float3 g0 = KarisLayerPass((a + b + f + g) * 0.25), g1 = KarisLayerPass((b + c + g + h) * 0.25), g2 = KarisLayerPass((f + g + k + l) * 0.25), g3 = KarisLayerPass((g + h + l + m) * 0.25), g4 = KarisLayerPass((d + e + i + j) * 0.25);
    return g0 * 0.125 + g1 * 0.125 + g2 * 0.125 + g3 * 0.125 + g4 * 0.5;
}
float3 UpLayerPass(Texture2D src, SamplerState s, float2 uv, float2 texel, float radius) {
    float4 o = texel.xyxy * float4(1, 1, -1, 0) * radius;
    float3 sum = src.Sample(s, uv - o.xy).rgb + 2 * src.Sample(s, uv - o.wy).rgb + src.Sample(s, uv + o.zy).rgb;
    sum += 2 * src.Sample(s, uv - o.xw).rgb + 4 * src.Sample(s, uv).rgb + 2 * src.Sample(s, uv + o.xw).rgb;
    sum += src.Sample(s, uv - o.zy).rgb + 2 * src.Sample(s, uv + o.wy).rgb + src.Sample(s, uv + o.xy).rgb;
    return sum * (1.0 / 16.0);
}

static const float3 kSsaoKernelBucketPassOrdered[32] = {
    float3(0.09839, -0.01238, 0.01287),
    float3(-0.00361, -0.06390, 0.07798),
    float3(-0.03040, -0.04756, 0.08677),
    float3(0.01515, -0.01585, 0.10566),
    float3(-0.03081, -0.03388, 0.10447),
    float3(-0.10408, 0.04842, 0.04124),
    float3(-0.04068, -0.06057, 0.10957),
    float3(0.14252, 0.00089, 0.01242),
    float3(0.12271, 0.07839, 0.05667),
    float3(0.13084, 0.08892, 0.06542),
    float3(-0.01248, -0.12559, 0.13919),
    float3(-0.00482, -0.11768, 0.16944),
    float3(0.20357, 0.00390, 0.09936),
    float3(0.16187, -0.18684, 0.02565),
    float3(0.05366, 0.22435, 0.14463),
    float3(-0.05497, 0.04771, 0.28872),
    float3(-0.20579, 0.14655, 0.20445),
    float3(0.24510, -0.19167, 0.16885),
    float3(0.23425, 0.27848, 0.12499),
    float3(0.16499, 0.13356, 0.35926),
    float3(-0.33746, 0.27374, 0.12287),
    float3(-0.22687, 0.00297, 0.43159),
    float3(-0.14369, 0.36954, 0.34471),
    float3(0.23078, 0.44559, 0.25952),
    float3(0.32950, 0.50769, 0.03492),
    float3(0.43140, -0.41034, 0.25908),
    float3(-0.48285, -0.19913, 0.45720),
    float3(-0.17686, -0.13100, 0.70727),
    float3(0.37575, 0.39263, 0.57208),
    float3(-0.40316, -0.53497, 0.50543),
    float3(-0.44949, -0.21877, 0.73757),
    float3(0.74837, 0.07972, 0.57089)
};
float SsaoBucketPassOrdered(float2 uv, float3 viewPos, float3 viewNrm, float2 noiseScale) {
    float3 rv = gNoise.Sample(gPointWrap, uv * noiseScale).xyz * 2.0 - 1.0;
    float3 t = normalize(rv - viewNrm * dot(rv, viewNrm));
    float3x3 tbn = float3x3(t, cross(viewNrm, t), viewNrm);
    float occ = 0.0;
    [unroll]
    for (int i = 0; i < 32; ++i) {
        float3 sp = viewPos + mul(kSsaoKernelBucketPassOrdered[i], tbn) * 0.75;
        float4 pp = mul(gProj, float4(sp, 1.0));
        float2 suv = pp.xy / pp.w * float2(0.5, -0.5) + 0.5;
        float d = gLinearDepth.SampleLevel(gPointClamp, suv, 0);
        occ += (d <= sp.z - 0.02 ? 1.0 : 0.0) * smoothstep(0.0, 1.0, 1.0 / abs(viewPos.z - d));
    }
    return 1.0 - occ / 32.0;
}

