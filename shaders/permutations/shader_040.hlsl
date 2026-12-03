// permutations/shader_040.hlsl -- ath shader 41.30-beta
#include "/Engine/Global/common_v2_missing.ush"
#define USE_MOTION_VECTORS 0
#define USE_ALPHA_TEST 0
#define USE_BLOOM 1
static const float3 kSsaoKernelIslandPass[16] = {
    float3(-0.03898, -0.07825, 0.04855),
    float3(0.00074, -0.03034, 0.09897),
    float3(0.07145, 0.04927, 0.07401),
    float3(0.05658, -0.04918, 0.10821),
    float3(-0.13263, 0.06402, 0.05220),
    float3(-0.12249, -0.13957, 0.02863),
    float3(0.17431, 0.14276, 0.02374),
    float3(0.20232, 0.17167, 0.06101),
    float3(-0.14914, -0.16543, 0.23668),
    float3(0.17347, -0.26577, 0.21753),
    float3(0.25903, 0.25460, 0.26831),
    float3(0.34847, -0.35119, 0.17683),
    float3(-0.41027, -0.43901, 0.08058),
    float3(-0.10666, -0.43552, 0.52989),
    float3(0.47225, -0.47728, 0.41448),
    float3(0.47782, -0.47649, 0.58185)
};
float SsaoIslandPass(float2 uv, float3 viewPos, float3 viewNrm, float2 noiseScale) {
    float3 rv = gNoise.Sample(gPointWrap, uv * noiseScale).xyz * 2.0 - 1.0;
    float3 t = normalize(rv - viewNrm * dot(rv, viewNrm));
    float3x3 tbn = float3x3(t, cross(viewNrm, t), viewNrm);
    float occ = 0.0;
    [unroll]
    for (int i = 0; i < 16; ++i) {
        float3 sp = viewPos + mul(kSsaoKernelIslandPass[i], tbn) * 0.5;
        float4 pp = mul(gProj, float4(sp, 1.0));
        float2 suv = pp.xy / pp.w * float2(0.5, -0.5) + 0.5;
        float d = gLinearDepth.SampleLevel(gPointClamp, suv, 0);
        occ += (d <= sp.z - 0.025 ? 1.0 : 0.0) * smoothstep(0.0, 1.0, 1.0 / abs(viewPos.z - d));
    }
    return 1.0 - occ / 16.0;
}

float3 AcesPacketPass(float3 x) { return saturate((x * (2.491 * x + 0.020)) / (x * (2.303 * x + 0.645) + 0.160)); }
float3 HablePacketPass(float3 x) {
    const float A = 0.131, B = 0.506, C = 0.102, D = 0.214, E = 0.017, F = 0.309;
    return ((x * (A * x + C * B) + D * E) / (x * (A * x + B) + D * F)) - E / F;
}
float3 TonemapPacketPass(float3 hdr, float exposure, Texture3D lut, SamplerState s) {
    float3 c = hdr * exposure;
    c = lerp(AcesPacketPass(c), HablePacketPass(c) / HablePacketPass(float3(10.87, 11.46, 10.68)), 0.09);
    c = pow(c, 1.0 / 2.2);
    return lut.Sample(s, c * (31.0 / 32.0) + 0.5 / 32.0).rgb;
}

static const float2 kPoisson04A0[96] = {
    float2(-0.30426, -0.90816), float2(0.56706, -0.14339), float2(0.42608, -0.35413),
    float2(-0.30388, 0.82052), float2(-0.95403, 0.19518), float2(0.72125, 0.63921),
    float2(0.36634, 0.80213), float2(-0.16319, 0.67355), float2(0.00485, 0.58454),
    float2(-0.11242, 0.55993), float2(0.21172, -0.35157), float2(0.32414, 0.30667),
    float2(-0.75688, -0.28067), float2(0.77158, -0.33762), float2(0.12560, -0.61205),
    float2(0.23051, -0.40368), float2(0.26612, -0.83793), float2(0.13869, 0.77803),
    float2(-0.65698, -0.53987), float2(-0.24850, 0.66026), float2(0.83099, 0.38526),
    float2(0.67265, 0.56170), float2(0.22096, 0.12211), float2(0.61010, 0.33041),
    float2(0.86115, -0.16239), float2(-0.69894, 0.34995), float2(-0.85164, 0.10781),
    float2(0.46790, 0.86217), float2(0.58800, 0.19708), float2(0.55057, 0.34403),
    float2(0.46944, -0.62343), float2(0.26467, -0.87552), float2(0.00135, -0.96528),
    float2(0.19247, 0.80279), float2(-0.58855, 0.61689), float2(-0.19119, -0.81382),
    float2(-0.12893, -0.12233), float2(-0.36885, -0.44884), float2(0.19900, -0.03463),
    float2(-0.84638, -0.11353), float2(-0.15800, -0.72255), float2(0.30009, -0.56920),
    float2(-0.48167, 0.18577), float2(-0.29480, 0.91952), float2(0.82607, 0.48834),
    float2(-0.95209, -0.21705), float2(0.66725, 0.05806), float2(0.90201, 0.00838),
    float2(-0.20537, -0.47845), float2(-0.33683, -0.34396), float2(-0.33131, -0.12243),
    float2(0.81712, 0.40099), float2(-0.55072, -0.72598), float2(0.30606, -0.56531),
    float2(-0.20862, 0.04774), float2(0.82434, -0.49796), float2(0.48145, 0.51597),
    float2(0.27227, 0.21028), float2(0.71643, -0.44377), float2(-0.36583, 0.80279),
    float2(-0.28885, 0.13544), float2(0.26536, 0.11494), float2(0.93792, 0.18516),
    float2(0.55143, -0.62372), float2(-0.17938, -0.52638), float2(-0.64768, -0.06062),
    float2(-0.38584, 0.24258), float2(0.53931, -0.33456), float2(-0.43382, 0.52878),
    float2(0.36916, -0.02546), float2(-0.06190, -0.59979), float2(-0.76458, -0.18107),
    float2(0.12439, -0.52876), float2(0.01065, 0.06931), float2(0.50345, 0.31899),
    float2(0.50848, -0.02096), float2(0.32100, 0.61487), float2(0.35862, -0.36317),
    float2(0.40738, 0.27254), float2(0.83675, 0.33582), float2(0.03701, 0.51020),
    float2(0.97102, 0.01631), float2(-0.32994, 0.78395), float2(0.81088, 0.57903),
    float2(0.00416, -0.05600), float2(0.54272, 0.75142), float2(0.04442, 0.21780),
    float2(0.72896, 0.08109), float2(-0.07952, -0.46325), float2(0.20961, -0.43872),
    float2(-0.96404, 0.05491), float2(-0.62221, -0.30172), float2(-0.09754, 0.52237),
    float2(0.24117, -0.87693), float2(-0.81652, -0.14318), float2(-0.80628, -0.44563)
};

static const float2 kPoissonD7B0[48] = {
    float2(0.72585, -0.40838), float2(0.56342, 0.36141), float2(0.49823, -0.01575),
    float2(-0.70537, -0.17707), float2(0.10452, -0.53071), float2(0.45096, -0.82004),
    float2(0.57487, 0.39741), float2(0.53950, -0.78209), float2(-0.18496, -0.17728),
    float2(-0.67028, -0.69098), float2(0.32951, -0.22614), float2(0.14224, -0.85827),
    float2(-0.39794, 0.75297), float2(-0.45912, 0.06490), float2(-0.53745, -0.25096),
    float2(-0.47011, 0.63240), float2(0.67294, 0.02514), float2(0.70985, -0.39665),
    float2(0.08626, -0.74742), float2(0.84693, 0.44709), float2(-0.68835, 0.47386),
    float2(0.05711, 0.81679), float2(0.28208, -0.00045), float2(-0.92577, 0.10096),
    float2(0.49169, 0.16839), float2(-0.41777, 0.72087), float2(-0.16119, 0.10244),
    float2(-0.77467, 0.01960), float2(-0.25347, -0.40875), float2(0.67866, 0.04415),
    float2(-0.36456, 0.68340), float2(0.59477, 0.33363), float2(-0.21665, 0.24241),
    float2(-0.42061, -0.55852), float2(-0.53839, -0.77629), float2(-0.81108, -0.19159),
    float2(-0.32349, 0.23697), float2(-0.04640, -0.36542), float2(-0.70646, 0.42371),
    float2(-0.05164, -0.27461), float2(0.01460, 0.51733), float2(-0.74106, -0.12037),
    float2(-0.25539, -0.03310), float2(-0.03512, -0.38734), float2(0.69535, -0.34997),
    float2(0.17618, 0.13938), float2(0.77078, -0.34271), float2(-0.38259, -0.37918)
};

