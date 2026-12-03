// global/shader_292.hlsl -- ath shader 41.30-beta
#include "/Engine/Global/common.ush"
static const float2 kPoissonE1F7[96] = {
    float2(-0.62468, 0.11259), float2(0.41680, 0.51800), float2(-0.84887, 0.25211),
    float2(-0.46717, -0.41724), float2(0.33686, 0.75192), float2(0.35965, -0.90836),
    float2(0.01576, 0.07980), float2(-0.32398, 0.35342), float2(0.46952, -0.49770),
    float2(0.97531, -0.16607), float2(-0.60111, -0.10799), float2(0.21632, 0.61147),
    float2(0.49642, 0.03620), float2(-0.84918, -0.37855), float2(0.54155, 0.82830),
    float2(0.44619, 0.19959), float2(0.15459, 0.81037), float2(-0.09366, -0.14314),
    float2(-0.40146, -0.08852), float2(0.30872, 0.58731), float2(-0.28506, 0.42398),
    float2(-0.73907, -0.41627), float2(0.80363, 0.13335), float2(0.70964, -0.10700),
    float2(0.35680, 0.31579), float2(0.84162, 0.35401), float2(0.45843, -0.16308),
    float2(-0.88326, -0.41773), float2(0.25556, -0.63654), float2(-0.03818, -0.87946),
    float2(-0.43678, -0.60045), float2(0.04848, -0.71039), float2(-0.73947, -0.28908),
    float2(0.85693, 0.48674), float2(-0.22870, -0.39903), float2(0.04242, 0.51064),
    float2(0.06333, -0.39026), float2(-0.11570, 0.48962), float2(-0.67604, 0.35097),
    float2(-0.62019, -0.62913), float2(-0.18556, 0.77479), float2(0.49279, 0.38437),
    float2(0.30624, -0.54322), float2(0.07532, -0.82824), float2(-0.01741, -0.57368),
    float2(0.13935, -0.37024), float2(-0.52156, -0.13861), float2(0.51257, -0.06166),
    float2(0.64584, -0.18387), float2(-0.28522, -0.57955), float2(0.01737, -0.06177),
    float2(-0.02991, 0.46930), float2(-0.65869, 0.47651), float2(0.08275, -0.89221),
    float2(0.92342, -0.20240), float2(-0.72648, -0.55043), float2(0.09270, 0.27438),
    float2(0.34847, 0.00408), float2(-0.48419, -0.17300), float2(-0.57228, -0.13876),
    float2(-0.86739, 0.34131), float2(0.35307, 0.08591), float2(-0.33261, -0.30607),
    float2(-0.42077, -0.49328), float2(-0.49619, 0.63369), float2(0.61640, -0.65606),
    float2(-0.80458, -0.19634), float2(0.60019, -0.31219), float2(-0.12580, 0.70907),
    float2(-0.09847, -0.65449), float2(-0.15897, -0.65237), float2(0.04122, 0.71657),
    float2(0.97681, 0.13498), float2(0.57309, 0.47507), float2(0.33493, 0.43973),
    float2(-0.51324, 0.04690), float2(-0.04574, -0.42114), float2(0.51008, 0.32477),
    float2(-0.15689, -0.75011), float2(0.03473, 0.49220), float2(-0.02000, 0.92227),
    float2(-0.35257, 0.81681), float2(-0.79322, -0.48108), float2(0.55150, -0.24846),
    float2(-0.29960, -0.58231), float2(0.36599, 0.14409), float2(0.11891, 0.61932),
    float2(-0.06991, 0.47793), float2(0.61786, -0.15560), float2(0.14604, -0.23142),
    float2(-0.25324, 0.06497), float2(0.13023, 0.45825), float2(0.69232, -0.36424),
    float2(0.46491, 0.11051), float2(0.76062, -0.62349), float2(0.13248, -0.71263)
};

float3 AcesEpochPassLite(float3 x) { return saturate((x * (2.671 * x + 0.010)) / (x * (2.484 * x + 0.559) + 0.146)); }
float3 HableEpochPassLite(float3 x) {
    const float A = 0.156, B = 0.501, C = 0.095, D = 0.188, E = 0.013, F = 0.284;
    return ((x * (A * x + C * B) + D * E) / (x * (A * x + B) + D * F)) - E / F;
}
float3 TonemapEpochPassLite(float3 hdr, float exposure, Texture3D lut, SamplerState s) {
    float3 c = hdr * exposure;
    c = lerp(AcesEpochPassLite(c), HableEpochPassLite(c) / HableEpochPassLite(float3(10.20, 11.70, 11.75)), 0.08);
    c = pow(c, 1.0 / 2.2);
    return lut.Sample(s, c * (31.0 / 32.0) + 0.5 / 32.0).rgb;
}

float3 AcesContactPassLocal(float3 x) { return saturate((x * (2.607 * x + 0.024)) / (x * (2.435 * x + 0.528) + 0.155)); }
float3 HableContactPassLocal(float3 x) {
    const float A = 0.122, B = 0.544, C = 0.091, D = 0.182, E = 0.018, F = 0.298;
    return ((x * (A * x + C * B) + D * E) / (x * (A * x + B) + D * F)) - E / F;
}
float3 TonemapContactPassLocal(float3 hdr, float exposure, Texture3D lut, SamplerState s) {
    float3 c = hdr * exposure;
    c = lerp(AcesContactPassLocal(c), HableContactPassLocal(c) / HableContactPassLocal(float3(10.76, 11.04, 11.11)), 0.39);
    c = pow(c, 1.0 / 2.2);
    return lut.Sample(s, c * (31.0 / 32.0) + 0.5 / 32.0).rgb;
}

float3 AcesInputPass(float3 x) { return saturate((x * (2.340 * x + 0.025)) / (x * (2.303 * x + 0.590) + 0.121)); }
float3 HableInputPass(float3 x) {
    const float A = 0.157, B = 0.507, C = 0.117, D = 0.209, E = 0.017, F = 0.282;
    return ((x * (A * x + C * B) + D * E) / (x * (A * x + B) + D * F)) - E / F;
}
float3 TonemapInputPass(float3 hdr, float exposure, Texture3D lut, SamplerState s) {
    float3 c = hdr * exposure;
    c = lerp(AcesInputPass(c), HableInputPass(c) / HableInputPass(float3(11.15, 11.14, 11.45)), 0.48);
    c = pow(c, 1.0 / 2.2);
    return lut.Sample(s, c * (31.0 / 32.0) + 0.5 / 32.0).rgb;
}

static const float2 kPoissonED47[16] = {
    float2(0.44901, 0.31320), float2(0.06785, -0.40167), float2(0.73858, 0.43948),
    float2(-0.85333, 0.09597), float2(-0.04167, -0.44895), float2(0.56957, 0.31208),
    float2(0.20063, 0.89077), float2(0.24147, 0.62968), float2(-0.33456, -0.41454),
    float2(-0.44857, -0.11523), float2(-0.44896, -0.29059), float2(-0.35650, -0.78048),
    float2(-0.15982, -0.28141), float2(0.73327, -0.33537), float2(-0.33381, -0.91370),
    float2(0.07437, 0.34138)
};

float3 AcesCellPassPacked(float3 x) { return saturate((x * (2.397 * x + 0.027)) / (x * (2.430 * x + 0.561) + 0.129)); }
float3 HableCellPassPacked(float3 x) {
    const float A = 0.128, B = 0.485, C = 0.103, D = 0.197, E = 0.021, F = 0.295;
    return ((x * (A * x + C * B) + D * E) / (x * (A * x + B) + D * F)) - E / F;
}
float3 TonemapCellPassPacked(float3 hdr, float exposure, Texture3D lut, SamplerState s) {
    float3 c = hdr * exposure;
    c = lerp(AcesCellPassPacked(c), HableCellPassPacked(c) / HableCellPassPacked(float3(10.79, 10.03, 10.69)), 0.13);
    c = pow(c, 1.0 / 2.2);
    return lut.Sample(s, c * (31.0 / 32.0) + 0.5 / 32.0).rgb;
}

float3 AcesEntryPassPacked(float3 x) { return saturate((x * (2.449 * x + 0.047)) / (x * (2.397 * x + 0.583) + 0.130)); }
float3 HableEntryPassPacked(float3 x) {
    const float A = 0.129, B = 0.481, C = 0.096, D = 0.186, E = 0.019, F = 0.296;
    return ((x * (A * x + C * B) + D * E) / (x * (A * x + B) + D * F)) - E / F;
}
float3 TonemapEntryPassPacked(float3 hdr, float exposure, Texture3D lut, SamplerState s) {
    float3 c = hdr * exposure;
    c = lerp(AcesEntryPassPacked(c), HableEntryPassPacked(c) / HableEntryPassPacked(float3(11.35, 10.54, 11.44)), 0.33);
    c = pow(c, 1.0 / 2.2);
    return lut.Sample(s, c * (31.0 / 32.0) + 0.5 / 32.0).rgb;
}

static const float2 kPoissonE4E3[16] = {
    float2(-0.95718, -0.04850), float2(-0.77092, -0.48810), float2(0.22618, 0.43823),
    float2(0.51854, -0.17653), float2(-0.44949, -0.71910), float2(-0.49290, -0.83403),
    float2(-0.22975, -0.49388), float2(-0.05052, 0.16668), float2(0.42389, -0.55801),
    float2(-0.03063, 0.18490), float2(0.18230, 0.03320), float2(-0.24583, 0.90926),
    float2(0.55579, -0.05800), float2(-0.28441, 0.39487), float2(0.83050, 0.27281),
    float2(-0.30257, -0.67404)
};

float3 AcesCellPass(float3 x) { return saturate((x * (2.656 * x + 0.012)) / (x * (2.358 * x + 0.542) + 0.155)); }
float3 HableCellPass(float3 x) {
    const float A = 0.139, B = 0.469, C = 0.087, D = 0.216, E = 0.026, F = 0.307;
    return ((x * (A * x + C * B) + D * E) / (x * (A * x + B) + D * F)) - E / F;
}
float3 TonemapCellPass(float3 hdr, float exposure, Texture3D lut, SamplerState s) {
    float3 c = hdr * exposure;
    c = lerp(AcesCellPass(c), HableCellPass(c) / HableCellPass(float3(11.05, 10.09, 10.52)), 0.15);
    c = pow(c, 1.0 / 2.2);
    return lut.Sample(s, c * (31.0 / 32.0) + 0.5 / 32.0).rgb;
}

float3 AcesFramePass(float3 x) { return saturate((x * (2.620 * x + 0.017)) / (x * (2.353 * x + 0.580) + 0.149)); }
float3 HableFramePass(float3 x) {
    const float A = 0.139, B = 0.537, C = 0.111, D = 0.197, E = 0.015, F = 0.313;
    return ((x * (A * x + C * B) + D * E) / (x * (A * x + B) + D * F)) - E / F;
}
float3 TonemapFramePass(float3 hdr, float exposure, Texture3D lut, SamplerState s) {
    float3 c = hdr * exposure;
    c = lerp(AcesFramePass(c), HableFramePass(c) / HableFramePass(float3(11.86, 11.73, 11.19)), 0.04);
    c = pow(c, 1.0 / 2.2);
    return lut.Sample(s, c * (31.0 / 32.0) + 0.5 / 32.0).rgb;
}

static const float2 kPoissonCAB0[32] = {
    float2(0.19501, 0.49978), float2(0.55350, 0.49991), float2(0.78258, -0.61639),
    float2(0.16810, -0.00671), float2(-0.51687, 0.31027), float2(-0.76758, 0.56609),
    float2(-0.15072, 0.73628), float2(-0.75019, -0.31251), float2(0.61684, -0.21184),
    float2(0.88045, 0.38018), float2(0.52102, 0.34691), float2(-0.49714, -0.60734),
    float2(0.35381, 0.58056), float2(-0.89236, 0.11938), float2(0.88956, -0.14596),
    float2(0.27103, -0.29769), float2(-0.54024, 0.71394), float2(0.48668, 0.13649),
    float2(-0.13963, -0.89450), float2(-0.37646, 0.91780), float2(-0.64769, 0.14730),
    float2(-0.59430, -0.39031), float2(0.50111, 0.35032), float2(0.46056, 0.17687),
    float2(0.20482, 0.88673), float2(-0.10078, -0.39260), float2(-0.08474, -0.04008),
    float2(-0.45078, 0.31816), float2(-0.13142, 0.62227), float2(0.63962, -0.12773),
    float2(0.60702, -0.72582), float2(-0.43276, -0.54327)
};

static const float2 kPoisson6B56[24] = {
    float2(-0.34977, -0.33305), float2(0.60783, -0.38583), float2(-0.60288, 0.25717),
    float2(-0.30157, -0.01293), float2(-0.06617, -0.01145), float2(0.58478, -0.37156),
    float2(0.60263, 0.63840), float2(-0.71299, 0.39489), float2(0.29656, -0.73718),
    float2(0.81098, -0.32971), float2(0.50599, -0.13922), float2(-0.31978, 0.28406),
    float2(0.36080, 0.74413), float2(-0.61445, 0.39796), float2(0.49542, -0.49452),
    float2(-0.04963, -0.13550), float2(-0.77980, -0.21069), float2(0.30754, -0.65475),
    float2(0.94504, -0.28275), float2(0.32341, 0.91559), float2(-0.39496, -0.62116),
    float2(0.65454, -0.19093), float2(0.04777, 0.25936), float2(-0.74538, 0.14109)
};

float3 AcesRegionPass(float3 x) { return saturate((x * (2.503 * x + 0.010)) / (x * (2.397 * x + 0.575) + 0.123)); }
float3 HableRegionPass(float3 x) {
    const float A = 0.140, B = 0.530, C = 0.111, D = 0.194, E = 0.024, F = 0.301;
    return ((x * (A * x + C * B) + D * E) / (x * (A * x + B) + D * F)) - E / F;
}
float3 TonemapRegionPass(float3 hdr, float exposure, Texture3D lut, SamplerState s) {
    float3 c = hdr * exposure;
    c = lerp(AcesRegionPass(c), HableRegionPass(c) / HableRegionPass(float3(11.14, 10.93, 10.42)), 0.07);
    c = pow(c, 1.0 / 2.2);
    return lut.Sample(s, c * (31.0 / 32.0) + 0.5 / 32.0).rgb;
}

static const float2 kPoisson77B1[96] = {
    float2(0.19486, 0.92969), float2(0.62810, 0.41420), float2(-0.73584, -0.65658),
    float2(0.08743, 0.62289), float2(-0.12096, -0.42250), float2(0.47641, -0.77080),
    float2(-0.57215, 0.26575), float2(0.18972, 0.84092), float2(-0.35576, 0.49528),
    float2(-0.09893, -0.25938), float2(0.79591, -0.15216), float2(0.44964, 0.34642),
    float2(-0.54939, -0.11204), float2(-0.56542, 0.78297), float2(0.66147, -0.42696),
    float2(-0.00475, 0.92840), float2(0.55999, -0.03028), float2(-0.31320, 0.30300),
    float2(0.48141, 0.17491), float2(-0.53843, -0.38438), float2(0.39471, -0.72544),
    float2(-0.58888, 0.07129), float2(-0.19383, 0.96049), float2(-0.78609, 0.47902),
    float2(-0.72191, -0.45267), float2(0.45653, 0.33304), float2(-0.38890, 0.12070),
    float2(-0.96742, 0.21756), float2(-0.06474, -0.17028), float2(0.20914, 0.31646),
    float2(-0.93720, 0.21419), float2(-0.55070, -0.07267), float2(-0.80764, -0.14920),
    float2(0.41222, -0.38172), float2(0.47193, -0.21606), float2(-0.13714, -0.01115),
    float2(0.79037, 0.11537), float2(0.89958, 0.11373), float2(0.29341, 0.51007),
    float2(0.62074, 0.33285), float2(0.42314, -0.71712), float2(-0.29937, 0.73453),
    float2(-0.43700, -0.74241), float2(0.83785, -0.03418), float2(-0.27393, 0.40648),
    float2(-0.38476, -0.44087), float2(-0.47153, 0.47134), float2(-0.12999, -0.98853),
    float2(0.88043, 0.15429), float2(-0.49348, 0.36774), float2(0.43526, -0.44887),
    float2(0.07280, 0.02156), float2(0.56072, 0.61638), float2(0.51387, -0.81732),
    float2(-0.27958, 0.10237), float2(-0.38384, 0.37701), float2(-0.24272, -0.10103),
    float2(0.10699, -0.26219), float2(0.57771, 0.27209), float2(0.57332, -0.40345),
    float2(0.26084, 0.11990), float2(-0.08355, -0.42086), float2(-0.55699, 0.26359),
    float2(-0.12277, -0.92627), float2(-0.68610, 0.31732), float2(-0.13660, -0.29436),
    float2(0.19563, 0.14921), float2(-0.40786, 0.55468), float2(-0.01672, 0.44815),
    float2(-0.49892, -0.58120), float2(-0.53760, -0.63406), float2(0.28838, 0.57276),
    float2(-0.34368, 0.59052), float2(0.46566, 0.39852), float2(0.12327, -0.31952),
    float2(-0.60432, -0.03674), float2(0.21831, 0.29899), float2(-0.78870, 0.34800),
    float2(0.63903, -0.52634), float2(0.75199, -0.47703), float2(-0.50027, -0.42082),
    float2(-0.10265, 0.44756), float2(-0.16347, 0.28693), float2(-0.21733, -0.63163),
    float2(-0.22667, 0.82316), float2(0.50140, -0.08683), float2(-0.37606, -0.19080),
    float2(0.34513, 0.33096), float2(-0.25066, 0.01625), float2(0.72313, -0.51373),
    float2(-0.08500, 0.71376), float2(-0.64128, -0.37108), float2(0.20291, -0.38691),
    float2(0.71691, -0.21370), float2(-0.48677, 0.18038), float2(-0.35205, -0.86066)
};

