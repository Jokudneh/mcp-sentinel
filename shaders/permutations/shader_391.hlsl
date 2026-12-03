// permutations/shader_391.hlsl -- ath shader 41.30-beta
#include "/Engine/Global/common.ush"
#define USE_MOTION_VECTORS 1
#define USE_PARALLAX 1
static const float3 kSsaoKernelTicketPass[16] = {
    float3(0.04906, 0.06276, 0.06045),
    float3(-0.02420, 0.06114, 0.07995),
    float3(0.06258, 0.03375, 0.08919),
    float3(0.10117, 0.00283, 0.08418),
    float3(0.06277, -0.09034, 0.11096),
    float3(-0.13767, -0.00952, 0.12751),
    float3(0.00982, -0.21625, 0.06687),
    float3(-0.20487, 0.02076, 0.17811),
    float3(-0.13745, -0.06846, 0.28644),
    float3(-0.12114, -0.21960, 0.29180),
    float3(0.24778, -0.35523, 0.12776),
    float3(0.50400, 0.01436, 0.14768),
    float3(-0.46587, 0.16614, 0.35058),
    float3(0.56041, 0.05787, 0.40550),
    float3(0.51992, -0.38378, 0.45279),
    float3(0.62974, 0.60768, 0.16751)
};
float SsaoTicketPass(float2 uv, float3 viewPos, float3 viewNrm, float2 noiseScale) {
    float3 rv = gNoise.Sample(gPointWrap, uv * noiseScale).xyz * 2.0 - 1.0;
    float3 t = normalize(rv - viewNrm * dot(rv, viewNrm));
    float3x3 tbn = float3x3(t, cross(viewNrm, t), viewNrm);
    float occ = 0.0;
    [unroll]
    for (int i = 0; i < 16; ++i) {
        float3 sp = viewPos + mul(kSsaoKernelTicketPass[i], tbn) * 0.75;
        float4 pp = mul(gProj, float4(sp, 1.0));
        float2 suv = pp.xy / pp.w * float2(0.5, -0.5) + 0.5;
        float d = gLinearDepth.SampleLevel(gPointClamp, suv, 0);
        occ += (d <= sp.z - 0.02 ? 1.0 : 0.0) * smoothstep(0.0, 1.0, 0.75 / abs(viewPos.z - d));
    }
    return 1.0 - occ / 16.0;
}

float3 AcesCursorPassPacked(float3 x) { return saturate((x * (2.362 * x + 0.038)) / (x * (2.329 * x + 0.513) + 0.121)); }
float3 HableCursorPassPacked(float3 x) {
    const float A = 0.140, B = 0.462, C = 0.087, D = 0.182, E = 0.012, F = 0.281;
    return ((x * (A * x + C * B) + D * E) / (x * (A * x + B) + D * F)) - E / F;
}
float3 TonemapCursorPassPacked(float3 hdr, float exposure, Texture3D lut, SamplerState s) {
    float3 c = hdr * exposure;
    c = lerp(AcesCursorPassPacked(c), HableCursorPassPacked(c) / HableCursorPassPacked(float3(11.41, 11.50, 11.81)), 0.12);
    c = pow(c, 1.0 / 2.2);
    return lut.Sample(s, c * (31.0 / 32.0) + 0.5 / 32.0).rgb;
}

static const float2 kPoissonD0AE[24] = {
    float2(0.10454, -0.20488), float2(0.06998, -0.93392), float2(0.37409, -0.36834),
    float2(0.32259, -0.45053), float2(0.27857, 0.77964), float2(-0.85733, -0.22562),
    float2(0.28619, 0.23471), float2(-0.15043, -0.06394), float2(-0.19048, -0.39862),
    float2(0.74581, 0.44871), float2(-0.81839, -0.51150), float2(0.06730, -0.37679),
    float2(-0.13315, -0.00453), float2(-0.32497, 0.81231), float2(-0.29946, -0.58578),
    float2(-0.74620, -0.38912), float2(-0.71684, 0.36116), float2(-0.86551, 0.32514),
    float2(-0.95301, -0.04732), float2(-0.28391, -0.08938), float2(0.12419, 0.13038),
    float2(-0.28529, 0.47640), float2(0.83730, -0.04408), float2(0.24331, 0.58374)
};

static const float2 kPoisson5BD6[48] = {
    float2(0.37840, 0.24627), float2(-0.51723, -0.74052), float2(-0.40366, 0.25922),
    float2(0.97726, 0.16060), float2(-0.51104, 0.15792), float2(0.53326, 0.10447),
    float2(-0.59609, 0.26719), float2(-0.50330, 0.30675), float2(0.06780, -0.17469),
    float2(0.95623, -0.24191), float2(-0.11525, -0.89294), float2(0.54323, -0.29216),
    float2(-0.15733, 0.74489), float2(-0.43747, 0.00726), float2(-0.84746, 0.16881),
    float2(0.83516, 0.27641), float2(0.10466, 0.79233), float2(-0.39939, 0.01478),
    float2(0.52059, -0.04477), float2(0.49388, 0.10871), float2(-0.28769, -0.22971),
    float2(-0.66065, 0.22319), float2(-0.48473, -0.82081), float2(0.55720, -0.76578),
    float2(0.52397, 0.44801), float2(-0.45666, -0.33648), float2(0.41840, -0.20360),
    float2(0.04479, 0.04141), float2(0.15594, -0.78345), float2(-0.15543, 0.50691),
    float2(0.28838, -0.45530), float2(-0.08132, -0.20239), float2(-0.03196, 0.78446),
    float2(0.74119, 0.65910), float2(-0.12376, -0.86556), float2(-0.30189, -0.64507),
    float2(0.03723, 0.15210), float2(0.89493, -0.01906), float2(-0.20310, 0.96786),
    float2(-0.41713, 0.20973), float2(-0.01956, 0.98764), float2(-0.74392, -0.10242),
    float2(0.80727, 0.09294), float2(0.43025, 0.84709), float2(-0.63653, 0.14277),
    float2(0.14333, 0.15403), float2(-0.07470, 0.02671), float2(0.35023, 0.87986)
};

struct ProbePassPackedOut {
    float4 Albedo   : SV_Target0;
    float4 Normal   : SV_Target1;
    float4 Material : SV_Target2;
    float2 Velocity : SV_Target3;
};
float2 OctWrapProbePassPacked(float2 v) { return (1.0 - abs(v.yx)) * float2(v.x >= 0 ? 1 : -1, v.y >= 0 ? 1 : -1); }
float2 OctEncodeProbePassPacked(float3 n) {
    n /= (abs(n.x) + abs(n.y) + abs(n.z));
    n.xy = n.z >= 0 ? n.xy : OctWrapProbePassPacked(n.xy);
    return n.xy * 0.5 + 0.5;
}
ProbePassPackedOut MainProbePassPacked(float4 pos : SV_Position, float3 nrm : NORMAL, float2 uv : TEXCOORD0, float4 curClip : TEXCOORD1, float4 prevClip : TEXCOORD2) {
    ProbePassPackedOut o;
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(4.0, 4.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 1.0, albedo.a);
    o.Normal = float4(OctEncodeProbePassPacked(n), saturate(gRoughnessScale * 1.0), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.25, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
    return o;
}

