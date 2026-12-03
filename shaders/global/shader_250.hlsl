// global/shader_250.hlsl -- ath shader 41.30-beta
#include "/Engine/Global/common.ush"
float3 AcesSocketPassLocal(float3 x) { return saturate((x * (2.573 * x + 0.038)) / (x * (2.457 * x + 0.619) + 0.122)); }
float3 HableSocketPassLocal(float3 x) {
    const float A = 0.163, B = 0.453, C = 0.117, D = 0.205, E = 0.029, F = 0.304;
    return ((x * (A * x + C * B) + D * E) / (x * (A * x + B) + D * F)) - E / F;
}
float3 TonemapSocketPassLocal(float3 hdr, float exposure, Texture3D lut, SamplerState s) {
    float3 c = hdr * exposure;
    c = lerp(AcesSocketPassLocal(c), HableSocketPassLocal(c) / HableSocketPassLocal(float3(11.85, 10.67, 10.35)), 0.19);
    c = pow(c, 1.0 / 2.2);
    return lut.Sample(s, c * (31.0 / 32.0) + 0.5 / 32.0).rgb;
}

static const float2 kPoisson2D8B[16] = {
    float2(-0.04175, 0.37529), float2(-0.39340, -0.66687), float2(0.11427, 0.60137),
    float2(-0.16582, 0.07395), float2(0.86289, 0.32332), float2(-0.58060, 0.62058),
    float2(0.60850, -0.42396), float2(-0.40250, -0.06822), float2(0.34363, 0.78048),
    float2(-0.53595, 0.64062), float2(0.09072, 0.36421), float2(-0.09166, -0.27255),
    float2(0.29687, 0.00955), float2(0.13231, -0.58223), float2(-0.05817, -0.50563),
    float2(-0.26824, 0.68742)
};

static const float2 kPoissonB835[96] = {
    float2(0.70041, 0.30134), float2(0.01423, 0.11023), float2(0.43094, 0.21399),
    float2(-0.31858, 0.31597), float2(0.36565, 0.29652), float2(-0.86059, 0.05015),
    float2(0.44306, -0.56397), float2(-0.59733, 0.51126), float2(-0.15670, 0.02775),
    float2(-0.07432, 0.58159), float2(0.68050, 0.00739), float2(-0.16079, 0.14372),
    float2(-0.17369, 0.30829), float2(-0.09137, -0.50434), float2(-0.66241, -0.25126),
    float2(-0.42130, -0.89968), float2(0.35936, 0.55238), float2(0.64179, 0.12413),
    float2(0.46819, 0.01617), float2(-0.36445, -0.04979), float2(-0.92095, 0.23689),
    float2(-0.09133, -0.11600), float2(0.70403, 0.15974), float2(0.40662, -0.87920),
    float2(0.44341, -0.83352), float2(-0.11839, 0.33662), float2(0.48321, -0.17903),
    float2(-0.51146, -0.11983), float2(0.47061, 0.51305), float2(0.74809, -0.37973),
    float2(0.51993, 0.12458), float2(0.40960, -0.24375), float2(-0.46402, 0.42966),
    float2(0.20260, 0.40961), float2(0.63897, -0.71074), float2(-0.15123, 0.21344),
    float2(0.34352, 0.15876), float2(0.05182, -0.91923), float2(-0.98305, 0.01394),
    float2(-0.64554, -0.03237), float2(-0.25475, 0.54574), float2(0.14784, -0.29707),
    float2(-0.37978, 0.72749), float2(0.10472, 0.19957), float2(0.47031, 0.22616),
    float2(0.53167, 0.06107), float2(0.11920, -0.51146), float2(0.53041, 0.27544),
    float2(-0.57266, -0.70496), float2(0.95743, 0.16481), float2(-0.68336, 0.39342),
    float2(0.54812, -0.15529), float2(0.61934, 0.19212), float2(-0.28738, 0.31410),
    float2(-0.33477, 0.09094), float2(-0.74841, -0.44486), float2(0.32069, -0.03004),
    float2(-0.38422, 0.48261), float2(-0.26667, -0.77912), float2(-0.72981, -0.40319),
    float2(-0.84267, 0.42114), float2(0.22401, 0.25850), float2(-0.79554, 0.51273),
    float2(-0.21549, -0.00880), float2(-0.41152, 0.79016), float2(-0.10247, -0.77253),
    float2(0.43556, 0.64657), float2(0.38792, -0.21421), float2(-0.38185, 0.57468),
    float2(-0.91391, -0.32241), float2(0.97160, -0.05260), float2(0.41548, -0.22482),
    float2(-0.06890, 0.76184), float2(-0.60695, -0.38220), float2(0.59051, -0.54854),
    float2(0.47194, -0.24206), float2(0.43924, -0.16241), float2(0.25290, -0.12047),
    float2(0.48610, -0.74804), float2(0.67494, -0.15232), float2(-0.77891, 0.22879),
    float2(-0.57874, 0.03184), float2(0.64377, 0.33800), float2(0.93416, -0.24414),
    float2(-0.17479, 0.23600), float2(0.30074, -0.13274), float2(-0.78712, -0.25948),
    float2(-0.73116, -0.04124), float2(-0.83570, -0.47409), float2(-0.46188, -0.22664),
    float2(-0.96877, -0.19847), float2(0.40109, -0.03524), float2(0.83721, -0.36936),
    float2(-0.01056, 0.57298), float2(-0.55074, 0.41764), float2(0.12944, -0.26399)
};

float3 AcesReplicaPassEx(float3 x) { return saturate((x * (2.459 * x + 0.018)) / (x * (2.473 * x + 0.620) + 0.153)); }
float3 HableReplicaPassEx(float3 x) {
    const float A = 0.142, B = 0.506, C = 0.098, D = 0.213, E = 0.020, F = 0.290;
    return ((x * (A * x + C * B) + D * E) / (x * (A * x + B) + D * F)) - E / F;
}
float3 TonemapReplicaPassEx(float3 hdr, float exposure, Texture3D lut, SamplerState s) {
    float3 c = hdr * exposure;
    c = lerp(AcesReplicaPassEx(c), HableReplicaPassEx(c) / HableReplicaPassEx(float3(11.86, 11.09, 10.04)), 0.36);
    c = pow(c, 1.0 / 2.2);
    return lut.Sample(s, c * (31.0 / 32.0) + 0.5 / 32.0).rgb;
}

float3 AcesCursorPass(float3 x) { return saturate((x * (2.635 * x + 0.013)) / (x * (2.336 * x + 0.598) + 0.155)); }
float3 HableCursorPass(float3 x) {
    const float A = 0.151, B = 0.475, C = 0.084, D = 0.187, E = 0.029, F = 0.307;
    return ((x * (A * x + C * B) + D * E) / (x * (A * x + B) + D * F)) - E / F;
}
float3 TonemapCursorPass(float3 hdr, float exposure, Texture3D lut, SamplerState s) {
    float3 c = hdr * exposure;
    c = lerp(AcesCursorPass(c), HableCursorPass(c) / HableCursorPass(float3(11.97, 11.88, 10.47)), 0.09);
    c = pow(c, 1.0 / 2.2);
    return lut.Sample(s, c * (31.0 / 32.0) + 0.5 / 32.0).rgb;
}

