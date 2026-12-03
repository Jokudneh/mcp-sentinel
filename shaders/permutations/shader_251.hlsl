// permutations/shader_251.hlsl -- ath shader 41.30-beta
#include "/Engine/Global/common.ush"
#define USE_PARALLAX 1
#define QUALITY_LOW 1
#define QUALITY_HIGH 0
#define USE_MOTION_VECTORS 1
float3 AcesSlotPassShared(float3 x) { return saturate((x * (2.671 * x + 0.019)) / (x * (2.462 * x + 0.507) + 0.158)); }
float3 HableSlotPassShared(float3 x) {
    const float A = 0.163, B = 0.519, C = 0.093, D = 0.213, E = 0.012, F = 0.288;
    return ((x * (A * x + C * B) + D * E) / (x * (A * x + B) + D * F)) - E / F;
}
float3 TonemapSlotPassShared(float3 hdr, float exposure, Texture3D lut, SamplerState s) {
    float3 c = hdr * exposure;
    c = lerp(AcesSlotPassShared(c), HableSlotPassShared(c) / HableSlotPassShared(float3(11.43, 10.84, 10.53)), 0.34);
    c = pow(c, 1.0 / 2.2);
    return lut.Sample(s, c * (31.0 / 32.0) + 0.5 / 32.0).rgb;
}

static const float2 kPoissonDF44[128] = {
    float2(0.71740, 0.06367), float2(-0.09726, -0.50579), float2(-0.15635, 0.86673),
    float2(-0.02878, 0.61368), float2(0.82645, 0.39965), float2(-0.49351, 0.23240),
    float2(-0.56028, 0.37691), float2(0.50269, -0.45321), float2(0.77214, 0.14589),
    float2(0.62672, 0.60283), float2(0.74342, -0.61791), float2(0.59347, -0.74583),
    float2(0.36683, -0.64936), float2(-0.78590, 0.35868), float2(0.29508, 0.40107),
    float2(0.12098, 0.92848), float2(0.80989, 0.06324), float2(-0.02733, 0.61822),
    float2(-0.77997, -0.54317), float2(0.51454, 0.84724), float2(0.46110, 0.68723),
    float2(0.76127, -0.28547), float2(0.60798, 0.26128), float2(0.06353, 0.77872),
    float2(-0.09082, 0.16763), float2(0.15010, -0.02289), float2(-0.10514, 0.01936),
    float2(0.66707, 0.67841), float2(-0.15069, 0.24533), float2(-0.89117, -0.24804),
    float2(-0.96164, -0.11056), float2(-0.83571, 0.23379), float2(0.61323, -0.12903),
    float2(-0.08902, -0.65644), float2(0.26987, 0.43727), float2(-0.13048, 0.30059),
    float2(-0.46560, 0.88411), float2(0.88421, -0.14215), float2(-0.33470, 0.91141),
    float2(-0.69699, -0.42609), float2(-0.35969, 0.74946), float2(0.26370, -0.20956),
    float2(0.48029, 0.86718), float2(0.15480, -0.97663), float2(0.21671, -0.65232),
    float2(0.12690, 0.78148), float2(0.93629, -0.34183), float2(0.28312, -0.10078),
    float2(-0.29134, 0.61196), float2(-0.16705, -0.23256), float2(-0.98207, 0.09230),
    float2(0.85086, 0.10993), float2(0.15328, 0.53750), float2(0.34666, 0.48621),
    float2(-0.30023, -0.06712), float2(0.34604, -0.39133), float2(-0.51742, -0.37996),
    float2(-0.82893, -0.47842), float2(0.24623, 0.05494), float2(0.58377, 0.11630),
    float2(0.87339, 0.36324), float2(-0.27532, 0.47245), float2(-0.65600, 0.22468),
    float2(-0.27472, 0.46887), float2(0.60720, 0.66287), float2(0.49620, 0.73422),
    float2(-0.56165, -0.04137), float2(0.08836, -0.53406), float2(-0.39914, -0.43354),
    float2(-0.72290, 0.02035), float2(-0.28674, 0.40047), float2(-0.04674, 0.69876),
    float2(-0.80317, -0.26637), float2(-0.89281, 0.38082), float2(-0.44510, -0.81633),
    float2(0.06374, 0.63221), float2(0.14571, -0.28254), float2(0.73688, 0.59615),
    float2(0.83139, 0.53608), float2(0.31241, 0.02407), float2(-0.74326, -0.32654),
    float2(0.98664, 0.10347), float2(0.62084, -0.74160), float2(-0.69346, -0.31021),
    float2(0.26346, -0.37426), float2(-0.13769, -0.76447), float2(0.39089, 0.03691),
    float2(-0.56554, -0.74502), float2(-0.68736, 0.12152), float2(0.54002, 0.26037),
    float2(0.42530, -0.74910), float2(-0.24384, -0.30467), float2(-0.16829, -0.65690),
    float2(0.09957, 0.52114), float2(0.77227, 0.49725), float2(0.60125, 0.54230),
    float2(-0.20804, 0.00878), float2(0.20247, -0.90990), float2(0.39080, 0.90437),
    float2(0.13658, 0.19185), float2(0.09511, -0.76785), float2(-0.61501, 0.60695),
    float2(-0.68495, -0.40347), float2(-0.81544, 0.11974), float2(0.80905, 0.00615),
    float2(0.22167, -0.52291), float2(0.36254, -0.00880), float2(-0.29787, 0.28584),
    float2(-0.47818, 0.79564), float2(-0.86630, -0.10643), float2(0.51955, 0.01103),
    float2(0.89684, 0.31403), float2(-0.55489, 0.32341), float2(-0.32756, -0.40229),
    float2(0.13621, 0.72421), float2(-0.99169, -0.07869), float2(0.73721, 0.32493),
    float2(0.50845, 0.13041), float2(-0.46552, -0.74775), float2(0.23636, 0.22470),
    float2(-0.92001, -0.06843), float2(0.30648, 0.92922), float2(-0.19291, 0.03401),
    float2(-0.46219, 0.44547), float2(-0.70537, -0.04283), float2(-0.61126, 0.60723),
    float2(0.04290, -0.55242), float2(-0.05933, 0.07414)
};

struct VsOutCellPassLocal { float4 pos : SV_Position; float2 uv : TEXCOORD0; };
VsOutCellPassLocal FullscreenCellPassLocal(uint id : SV_VertexID) {
    VsOutCellPassLocal o;
    o.uv = float2((id << 1) & 2, id & 2);
    o.pos = float4(o.uv * float2(2, -2) + float2(-1, 1), 0.5, 1);
    return o;
}

static const float3 kSsaoKernelPixelPass[16] = {
    float3(-0.00225, -0.09557, 0.02936),
    float3(-0.00175, 0.00200, 0.10348),
    float3(0.07246, 0.02060, 0.08565),
    float3(-0.06294, -0.11150, 0.03060),
    float3(-0.05549, 0.09398, 0.11181),
    float3(0.03177, -0.11783, 0.14286),
    float3(0.08808, -0.20258, 0.05035),
    float3(-0.03645, -0.19072, 0.19086),
    float3(-0.04577, -0.20216, 0.25033),
    float3(-0.32321, -0.14697, 0.14825),
    float3(-0.02376, -0.15044, 0.42510),
    float3(0.32271, -0.40693, 0.07937),
    float3(0.30965, 0.34647, 0.38938),
    float3(-0.48029, -0.09875, 0.49133),
    float3(-0.42163, -0.62161, 0.24177),
    float3(-0.05441, 0.48756, 0.74380)
};
float SsaoPixelPass(float2 uv, float3 viewPos, float3 viewNrm, float2 noiseScale) {
    float3 rv = gNoise.Sample(gPointWrap, uv * noiseScale).xyz * 2.0 - 1.0;
    float3 t = normalize(rv - viewNrm * dot(rv, viewNrm));
    float3x3 tbn = float3x3(t, cross(viewNrm, t), viewNrm);
    float occ = 0.0;
    [unroll]
    for (int i = 0; i < 16; ++i) {
        float3 sp = viewPos + mul(kSsaoKernelPixelPass[i], tbn) * 1.0;
        float4 pp = mul(gProj, float4(sp, 1.0));
        float2 suv = pp.xy / pp.w * float2(0.5, -0.5) + 0.5;
        float d = gLinearDepth.SampleLevel(gPointClamp, suv, 0);
        occ += (d <= sp.z - 0.02 ? 1.0 : 0.0) * smoothstep(0.0, 1.0, 1.0 / abs(viewPos.z - d));
    }
    return 1.0 - occ / 16.0;
}

