// permutations/shader_166.hlsl -- ath shader 41.30-beta
#include "/Engine/Global/common.ush"
#define QUALITY_LOW 0
#define USE_MOTION_VECTORS 0
#define USE_SSAO 0
#define USE_BLOOM 1
#define MSAA_X4 0
static const float2 kPoisson3867[48] = {
    float2(0.47850, -0.08573), float2(-0.01141, 0.29840), float2(0.33125, -0.21295),
    float2(0.22439, -0.64593), float2(-0.43236, -0.24754), float2(-0.38226, -0.21028),
    float2(0.59810, -0.18746), float2(0.61500, 0.76371), float2(0.36485, 0.92317),
    float2(0.21199, 0.74046), float2(0.64642, -0.10518), float2(0.15153, 0.91742),
    float2(0.07402, -0.77045), float2(-0.16098, -0.94710), float2(-0.62456, -0.32171),
    float2(-0.12082, 0.01449), float2(-0.51552, -0.18595), float2(0.06001, 0.29753),
    float2(0.91109, -0.40006), float2(0.47482, -0.57321), float2(-0.17433, 0.28250),
    float2(0.18034, 0.89261), float2(0.23205, -0.73381), float2(0.41690, 0.50867),
    float2(-0.88243, -0.07667), float2(0.07201, -0.61219), float2(-0.07769, -0.73444),
    float2(-0.20763, 0.64113), float2(-0.23629, 0.59299), float2(0.66257, -0.57052),
    float2(-0.50870, 0.60238), float2(-0.63123, -0.07398), float2(-0.02292, -0.31093),
    float2(-0.90270, 0.06436), float2(-0.49068, -0.85123), float2(-0.41141, 0.60341),
    float2(-0.07367, -0.85767), float2(-0.04652, 0.74795), float2(0.75111, 0.62402),
    float2(-0.50056, 0.31527), float2(0.60228, -0.15247), float2(-0.01998, -0.62059),
    float2(0.37847, -0.84223), float2(-0.34368, -0.92842), float2(-0.51145, -0.54438),
    float2(-0.02488, -0.40684), float2(0.54727, -0.75737), float2(0.39913, 0.64958)
};

static const float2 kPoissonF4DF[16] = {
    float2(-0.42952, -0.87937), float2(0.34476, 0.02106), float2(0.55708, -0.78560),
    float2(0.25366, 0.00689), float2(0.25993, -0.51337), float2(-0.48417, -0.10579),
    float2(0.32944, 0.21170), float2(-0.67241, 0.35075), float2(0.03348, 0.83932),
    float2(0.97165, 0.16543), float2(-0.85136, 0.17952), float2(-0.31856, -0.94493),
    float2(0.72238, 0.49835), float2(0.84750, 0.30188), float2(0.04669, -0.94738),
    float2(-0.07484, -0.86867)
};

static const float3 kSsaoKernelSlotPass[32] = {
    float3(-0.03891, 0.09167, 0.00913),
    float3(0.01130, 0.06500, 0.07632),
    float3(-0.06817, 0.04715, 0.06201),
    float3(0.00389, -0.10424, 0.02764),
    float3(0.01090, -0.06149, 0.09545),
    float3(-0.03765, -0.05315, 0.10312),
    float3(0.09741, 0.00312, 0.08849),
    float3(-0.04818, 0.04007, 0.12861),
    float3(0.08604, 0.12840, 0.02290),
    float3(-0.07580, 0.07923, 0.13146),
    float3(0.05466, 0.06268, 0.16848),
    float3(-0.09373, 0.17911, 0.04140),
    float3(0.20376, -0.00987, 0.09856),
    float3(-0.17961, 0.16533, 0.04666),
    float3(0.03740, -0.13255, 0.23486),
    float3(-0.02291, -0.21333, 0.20646),
    float3(0.22034, -0.23629, 0.03523),
    float3(-0.20342, 0.00562, 0.28967),
    float3(0.21308, 0.23481, 0.21796),
    float3(0.03747, -0.35627, 0.21400),
    float3(0.26182, 0.12097, 0.34745),
    float3(0.02380, -0.25812, 0.41299),
    float3(-0.41200, -0.30934, 0.10295),
    float3(-0.40665, -0.38068, 0.09419),
    float3(0.48588, 0.00027, 0.36257),
    float3(0.11607, -0.20851, 0.60387),
    float3(-0.12842, 0.24539, 0.63649),
    float3(0.26169, 0.16661, 0.67263),
    float3(0.51883, 0.48232, 0.34758),
    float3(0.18151, 0.45184, 0.68344),
    float3(0.79635, 0.36867, 0.15432),
    float3(-0.32779, 0.82845, 0.31393)
};
float SsaoSlotPass(float2 uv, float3 viewPos, float3 viewNrm, float2 noiseScale) {
    float3 rv = gNoise.Sample(gPointWrap, uv * noiseScale).xyz * 2.0 - 1.0;
    float3 t = normalize(rv - viewNrm * dot(rv, viewNrm));
    float3x3 tbn = float3x3(t, cross(viewNrm, t), viewNrm);
    float occ = 0.0;
    [unroll]
    for (int i = 0; i < 32; ++i) {
        float3 sp = viewPos + mul(kSsaoKernelSlotPass[i], tbn) * 1.0;
        float4 pp = mul(gProj, float4(sp, 1.0));
        float2 suv = pp.xy / pp.w * float2(0.5, -0.5) + 0.5;
        float d = gLinearDepth.SampleLevel(gPointClamp, suv, 0);
        occ += (d <= sp.z - 0.025 ? 1.0 : 0.0) * smoothstep(0.0, 1.0, 0.5 / abs(viewPos.z - d));
    }
    return 1.0 - occ / 32.0;
}

