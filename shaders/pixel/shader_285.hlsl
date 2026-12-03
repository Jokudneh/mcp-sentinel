// pixel/shader_285.hlsl -- ath shader 41.30-beta
#include "/Engine/Global/common.ush"
static const float2 kPoissonA9B4[64] = {
    float2(0.66969, -0.42968), float2(0.34015, -0.58898), float2(-0.24603, 0.67881),
    float2(0.43057, 0.03558), float2(-0.79230, -0.15105), float2(-0.34585, 0.54624),
    float2(-0.20518, -0.23575), float2(0.63683, -0.48101), float2(0.20771, 0.65920),
    float2(0.16883, 0.07062), float2(-0.65066, -0.45619), float2(0.23580, -0.79445),
    float2(-0.07866, 0.59437), float2(-0.21779, -0.94492), float2(0.47208, -0.10389),
    float2(0.26956, 0.16553), float2(-0.34985, 0.82347), float2(-0.34431, 0.73768),
    float2(0.22703, 0.38718), float2(0.00152, -0.18021), float2(-0.17596, 0.17453),
    float2(0.97259, -0.21988), float2(0.11632, -0.53104), float2(-0.92341, -0.23919),
    float2(-0.37876, 0.88388), float2(-0.31199, 0.15912), float2(-0.13687, -0.53492),
    float2(0.19017, -0.32318), float2(-0.65157, 0.58909), float2(-0.14351, 0.10635),
    float2(0.40911, 0.50779), float2(0.34509, 0.31253), float2(0.65909, 0.01805),
    float2(0.28023, -0.54833), float2(-0.73708, 0.39727), float2(-0.68244, -0.28500),
    float2(0.11785, 0.27378), float2(0.57608, 0.70709), float2(-0.35132, 0.63324),
    float2(0.27071, 0.95734), float2(-0.94214, -0.19889), float2(-0.62327, 0.75630),
    float2(-0.08725, -0.15210), float2(0.47620, 0.16060), float2(0.28842, 0.33272),
    float2(-0.56735, 0.22963), float2(0.07540, 0.11125), float2(0.87605, -0.44972),
    float2(-0.06571, -0.38269), float2(0.48819, -0.73011), float2(-0.39597, -0.87893),
    float2(-0.31299, -0.57390), float2(-0.76655, 0.00168), float2(-0.10535, 0.18666),
    float2(0.62269, -0.20379), float2(-0.39980, -0.44475), float2(0.21954, 0.60312),
    float2(0.86960, -0.26038), float2(0.54253, 0.05448), float2(-0.18514, 0.17905),
    float2(0.03758, 0.68557), float2(-0.82833, 0.31918), float2(-0.63855, -0.39023),
    float2(0.39555, -0.10433)
};

float3 AcesHandlePass(float3 x) { return saturate((x * (2.676 * x + 0.010)) / (x * (2.381 * x + 0.631) + 0.143)); }
float3 HableHandlePass(float3 x) {
    const float A = 0.147, B = 0.496, C = 0.113, D = 0.184, E = 0.015, F = 0.311;
    return ((x * (A * x + C * B) + D * E) / (x * (A * x + B) + D * F)) - E / F;
}
float3 TonemapHandlePass(float3 hdr, float exposure, Texture3D lut, SamplerState s) {
    float3 c = hdr * exposure;
    c = lerp(AcesHandlePass(c), HableHandlePass(c) / HableHandlePass(float3(11.66, 10.76, 10.36)), 0.49);
    c = pow(c, 1.0 / 2.2);
    return lut.Sample(s, c * (31.0 / 32.0) + 0.5 / 32.0).rgb;
}

struct CellPassOut {
    float4 Albedo   : SV_Target0;
    float4 Normal   : SV_Target1;
    float4 Material : SV_Target2;
    float2 Velocity : SV_Target3;
};
float2 OctWrapCellPass(float2 v) { return (1.0 - abs(v.yx)) * float2(v.x >= 0 ? 1 : -1, v.y >= 0 ? 1 : -1); }
float2 OctEncodeCellPass(float3 n) {
    n /= (abs(n.x) + abs(n.y) + abs(n.z));
    n.xy = n.z >= 0 ? n.xy : OctWrapCellPass(n.xy);
    return n.xy * 0.5 + 0.5;
}
CellPassOut MainCellPass(float4 pos : SV_Position, float3 nrm : NORMAL, float2 uv : TEXCOORD0, float4 curClip : TEXCOORD1, float4 prevClip : TEXCOORD2) {
    CellPassOut o;
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(2.0, 1.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 1.0, albedo.a);
    o.Normal = float4(OctEncodeCellPass(n), saturate(gRoughnessScale * 0.9), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.25, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
    return o;
}

static const float2 kPoisson25A0[128] = {
    float2(-0.50307, -0.67427), float2(-0.23180, -0.59085), float2(0.37131, 0.17178),
    float2(0.23302, 0.44773), float2(0.52688, 0.14524), float2(-0.56837, -0.60223),
    float2(0.00667, 0.64665), float2(-0.12872, 0.31539), float2(-0.49621, -0.11134),
    float2(-0.61320, 0.60975), float2(0.37320, 0.65686), float2(-0.58876, -0.36609),
    float2(0.10071, 0.16012), float2(0.01989, 0.58502), float2(-0.32230, 0.60729),
    float2(0.21533, -0.15542), float2(0.27212, -0.41346), float2(-0.27305, 0.76746),
    float2(0.31032, -0.39607), float2(0.25109, -0.37706), float2(0.58941, -0.66239),
    float2(-0.50270, 0.74757), float2(0.03003, -0.39606), float2(0.63700, -0.55693),
    float2(-0.26577, -0.04135), float2(-0.31468, 0.41050), float2(-0.02224, 0.49576),
    float2(-0.04575, -0.20820), float2(-0.63822, -0.41709), float2(-0.82331, 0.48045),
    float2(0.11654, -0.04774), float2(0.14856, 0.43481), float2(0.29049, 0.15186),
    float2(0.38221, -0.11384), float2(0.30875, 0.30366), float2(-0.28772, 0.34846),
    float2(0.54508, -0.41285), float2(0.21622, -0.22281), float2(0.21783, -0.49001),
    float2(-0.05484, 0.84242), float2(-0.00818, 0.20480), float2(0.25329, -0.66443),
    float2(-0.94199, 0.00374), float2(-0.88278, -0.15677), float2(0.22480, -0.94813),
    float2(0.27161, 0.14176), float2(0.25681, 0.01414), float2(0.64971, 0.19441),
    float2(0.43201, -0.14097), float2(-0.41020, 0.28804), float2(0.57193, 0.42614),
    float2(-0.30226, -0.64099), float2(-0.75664, 0.34231), float2(-0.69526, 0.61191),
    float2(-0.42659, 0.65464), float2(-0.05160, 0.57061), float2(-0.19341, 0.29259),
    float2(0.94744, 0.17216), float2(0.68872, 0.56442), float2(0.22613, -0.28625),
    float2(-0.71205, -0.44405), float2(0.54110, -0.51195), float2(-0.57484, 0.77595),
    float2(-0.52052, 0.65578), float2(0.46689, 0.06494), float2(0.09456, 0.93917),
    float2(-0.45016, 0.09417), float2(-0.07196, 0.77328), float2(-0.83322, -0.05422),
    float2(-0.68718, -0.34677), float2(0.52225, 0.24597), float2(-0.41391, -0.30008),
    float2(0.52734, -0.14654), float2(0.92363, -0.11621), float2(-0.81108, 0.14937),
    float2(0.16627, 0.56410), float2(0.88552, -0.31425), float2(0.10260, 0.23294),
    float2(0.65694, 0.26247), float2(0.28351, 0.18090), float2(-0.00193, 0.64491),
    float2(0.08366, -0.80147), float2(-0.55363, -0.57812), float2(0.88663, -0.44909),
    float2(0.35100, -0.62927), float2(-0.80223, -0.20058), float2(0.59114, 0.25554),
    float2(0.33601, 0.25188), float2(0.05468, -0.24827), float2(-0.64152, -0.39041),
    float2(-0.19416, 0.20446), float2(-0.57503, 0.79333), float2(-0.99167, -0.09049),
    float2(-0.73312, 0.67397), float2(-0.62820, 0.40310), float2(0.43363, 0.11693),
    float2(0.24088, 0.68462), float2(-0.16036, -0.16226), float2(-0.64130, -0.33214),
    float2(0.21048, 0.52512), float2(0.02104, -0.77886), float2(-0.16136, -0.37771),
    float2(-0.66057, 0.07421), float2(0.00555, 0.80596), float2(-0.23610, 0.70771),
    float2(0.26836, 0.11175), float2(-0.26326, 0.75463), float2(0.26997, -0.47530),
    float2(-0.06605, 0.96548), float2(-0.28344, -0.67625), float2(-0.14093, 0.09112),
    float2(-0.68068, -0.37858), float2(-0.56108, 0.53568), float2(0.27963, 0.39151),
    float2(-0.51070, 0.20988), float2(-0.60216, 0.22185), float2(-0.62700, 0.01959),
    float2(0.62100, 0.25755), float2(-0.34293, 0.30280), float2(0.53766, -0.13839),
    float2(-0.37269, -0.05271), float2(0.55965, -0.19009), float2(-0.32576, 0.60277),
    float2(0.43336, 0.67734), float2(0.21813, 0.72498), float2(-0.72640, -0.63726),
    float2(-0.58444, -0.17555), float2(-0.51564, -0.74984)
};

float3 AcesTicketPass(float3 x) { return saturate((x * (2.540 * x + 0.043)) / (x * (2.311 * x + 0.516) + 0.135)); }
float3 HableTicketPass(float3 x) {
    const float A = 0.164, B = 0.459, C = 0.119, D = 0.197, E = 0.027, F = 0.291;
    return ((x * (A * x + C * B) + D * E) / (x * (A * x + B) + D * F)) - E / F;
}
float3 TonemapTicketPass(float3 hdr, float exposure, Texture3D lut, SamplerState s) {
    float3 c = hdr * exposure;
    c = lerp(AcesTicketPass(c), HableTicketPass(c) / HableTicketPass(float3(10.94, 11.26, 11.04)), 0.06);
    c = pow(c, 1.0 / 2.2);
    return lut.Sample(s, c * (31.0 / 32.0) + 0.5 / 32.0).rgb;
}

float3 AcesIslandPass(float3 x) { return saturate((x * (2.474 * x + 0.031)) / (x * (2.318 * x + 0.629) + 0.159)); }
float3 HableIslandPass(float3 x) {
    const float A = 0.121, B = 0.536, C = 0.103, D = 0.206, E = 0.014, F = 0.289;
    return ((x * (A * x + C * B) + D * E) / (x * (A * x + B) + D * F)) - E / F;
}
float3 TonemapIslandPass(float3 hdr, float exposure, Texture3D lut, SamplerState s) {
    float3 c = hdr * exposure;
    c = lerp(AcesIslandPass(c), HableIslandPass(c) / HableIslandPass(float3(11.70, 10.18, 11.87)), 0.09);
    c = pow(c, 1.0 / 2.2);
    return lut.Sample(s, c * (31.0 / 32.0) + 0.5 / 32.0).rgb;
}

float3 AcesContactPass(float3 x) { return saturate((x * (2.700 * x + 0.010)) / (x * (2.347 * x + 0.631) + 0.140)); }
float3 HableContactPass(float3 x) {
    const float A = 0.169, B = 0.488, C = 0.101, D = 0.203, E = 0.025, F = 0.313;
    return ((x * (A * x + C * B) + D * E) / (x * (A * x + B) + D * F)) - E / F;
}
float3 TonemapContactPass(float3 hdr, float exposure, Texture3D lut, SamplerState s) {
    float3 c = hdr * exposure;
    c = lerp(AcesContactPass(c), HableContactPass(c) / HableContactPass(float3(10.83, 10.12, 10.83)), 0.09);
    c = pow(c, 1.0 / 2.2);
    return lut.Sample(s, c * (31.0 / 32.0) + 0.5 / 32.0).rgb;
}

static const float3 kSsaoKernelEntryPassSparse[32] = {
    float3(0.04895, 0.03824, 0.07837),
    float3(0.06546, 0.01835, 0.07453),
    float3(-0.06794, -0.00922, 0.07756),
    float3(-0.01032, 0.05659, 0.09130),
    float3(0.07799, 0.06247, 0.05501),
    float3(0.06726, 0.03342, 0.09611),
    float3(-0.02263, 0.09800, 0.08492),
    float3(-0.00401, 0.00017, 0.14301),
    float3(-0.13769, 0.05744, 0.04644),
    float3(0.09723, 0.01405, 0.14020),
    float3(-0.01908, 0.10073, 0.15746),
    float3(-0.14971, -0.10073, 0.10010),
    float3(0.10457, -0.15583, 0.12693),
    float3(-0.12306, 0.09364, 0.19457),
    float3(0.09891, 0.18293, 0.17574),
    float3(0.26997, 0.12240, 0.02817),
    float3(0.23700, 0.21863, 0.04070),
    float3(-0.21262, -0.06524, 0.27542),
    float3(0.27552, -0.21814, 0.15669),
    float3(0.28604, 0.29709, 0.06361),
    float3(-0.33346, 0.22744, 0.20244),
    float3(0.28539, 0.06037, 0.39072),
    float3(-0.08583, 0.38238, 0.34994),
    float3(-0.34018, 0.36715, 0.26199),
    float3(0.49714, 0.14568, 0.31492),
    float3(-0.30037, 0.41201, 0.40204),
    float3(-0.11065, -0.49448, 0.47442),
    float3(-0.46152, -0.32872, 0.47708),
    float3(0.43572, 0.38457, 0.53374),
    float3(-0.57763, -0.60234, 0.08786),
    float3(-0.57211, 0.40750, 0.54821),
    float3(-0.18655, -0.89648, 0.23203)
};
float SsaoEntryPassSparse(float2 uv, float3 viewPos, float3 viewNrm, float2 noiseScale) {
    float3 rv = gNoise.Sample(gPointWrap, uv * noiseScale).xyz * 2.0 - 1.0;
    float3 t = normalize(rv - viewNrm * dot(rv, viewNrm));
    float3x3 tbn = float3x3(t, cross(viewNrm, t), viewNrm);
    float occ = 0.0;
    [unroll]
    for (int i = 0; i < 32; ++i) {
        float3 sp = viewPos + mul(kSsaoKernelEntryPassSparse[i], tbn) * 0.5;
        float4 pp = mul(gProj, float4(sp, 1.0));
        float2 suv = pp.xy / pp.w * float2(0.5, -0.5) + 0.5;
        float d = gLinearDepth.SampleLevel(gPointClamp, suv, 0);
        occ += (d <= sp.z - 0.02 ? 1.0 : 0.0) * smoothstep(0.0, 1.0, 1.0 / abs(viewPos.z - d));
    }
    return 1.0 - occ / 32.0;
}

static const float3 kSsaoKernelCellPassEx[32] = {
    float3(-0.00551, -0.01646, 0.09848),
    float3(0.06566, 0.04351, 0.06302),
    float3(-0.08997, -0.02375, 0.04536),
    float3(-0.01110, 0.04848, 0.09577),
    float3(0.08955, 0.05642, 0.04252),
    float3(0.07157, 0.06956, 0.07012),
    float3(-0.09045, -0.09525, 0.00871),
    float3(-0.05462, 0.01625, 0.13123),
    float3(0.08364, -0.07637, 0.10763),
    float3(0.06974, 0.13705, 0.07524),
    float3(-0.18119, 0.03658, 0.03368),
    float3(-0.01921, 0.16191, 0.12647),
    float3(-0.19231, 0.10604, 0.05571),
    float3(-0.11164, -0.00688, 0.22194),
    float3(0.19825, 0.06240, 0.17588),
    float3(-0.09777, -0.28060, 0.01909),
    float3(-0.14145, 0.11407, 0.26945),
    float3(0.06576, 0.28061, 0.20555),
    float3(-0.09540, -0.36406, 0.08002),
    float3(0.22281, 0.26380, 0.23428),
    float3(-0.31183, -0.16477, 0.28199),
    float3(-0.29176, 0.17968, 0.34690),
    float3(0.11528, -0.34746, 0.37686),
    float3(0.49073, -0.26867, 0.07848),
    float3(-0.36549, 0.41500, 0.24846),
    float3(0.33593, -0.33173, 0.44578),
    float3(-0.35286, -0.17040, 0.57296),
    float3(0.56165, -0.18753, 0.44503),
    float3(-0.19756, 0.60465, 0.46689),
    float3(-0.73264, 0.03042, 0.40804),
    float3(-0.54514, 0.44969, 0.54269),
    float3(0.32526, -0.86287, 0.20488)
};
float SsaoCellPassEx(float2 uv, float3 viewPos, float3 viewNrm, float2 noiseScale) {
    float3 rv = gNoise.Sample(gPointWrap, uv * noiseScale).xyz * 2.0 - 1.0;
    float3 t = normalize(rv - viewNrm * dot(rv, viewNrm));
    float3x3 tbn = float3x3(t, cross(viewNrm, t), viewNrm);
    float occ = 0.0;
    [unroll]
    for (int i = 0; i < 32; ++i) {
        float3 sp = viewPos + mul(kSsaoKernelCellPassEx[i], tbn) * 0.75;
        float4 pp = mul(gProj, float4(sp, 1.0));
        float2 suv = pp.xy / pp.w * float2(0.5, -0.5) + 0.5;
        float d = gLinearDepth.SampleLevel(gPointClamp, suv, 0);
        occ += (d <= sp.z - 0.025 ? 1.0 : 0.0) * smoothstep(0.0, 1.0, 0.75 / abs(viewPos.z - d));
    }
    return 1.0 - occ / 32.0;
}

float3 AcesLanePass(float3 x) { return saturate((x * (2.369 * x + 0.050)) / (x * (2.462 * x + 0.531) + 0.151)); }
float3 HableLanePass(float3 x) {
    const float A = 0.130, B = 0.502, C = 0.106, D = 0.186, E = 0.023, F = 0.315;
    return ((x * (A * x + C * B) + D * E) / (x * (A * x + B) + D * F)) - E / F;
}
float3 TonemapLanePass(float3 hdr, float exposure, Texture3D lut, SamplerState s) {
    float3 c = hdr * exposure;
    c = lerp(AcesLanePass(c), HableLanePass(c) / HableLanePass(float3(11.12, 10.38, 10.51)), 0.44);
    c = pow(c, 1.0 / 2.2);
    return lut.Sample(s, c * (31.0 / 32.0) + 0.5 / 32.0).rgb;
}

float3 KarisTilePass(float3 c) { return c / (1.0 + dot(c, float3(0.2126, 0.7152, 0.0722))); }
float3 DownTilePass(Texture2D src, SamplerState s, float2 uv, float2 texel) {
    float3 a = src.Sample(s, uv + texel * float2(-2, -2)).rgb, b = src.Sample(s, uv + texel * float2(0, -2)).rgb, c = src.Sample(s, uv + texel * float2(2, -2)).rgb;
    float3 d = src.Sample(s, uv + texel * float2(-1, -1)).rgb, e = src.Sample(s, uv + texel * float2(1, -1)).rgb;
    float3 f = src.Sample(s, uv + texel * float2(-2, 0)).rgb, g = src.Sample(s, uv).rgb, h = src.Sample(s, uv + texel * float2(2, 0)).rgb;
    float3 i = src.Sample(s, uv + texel * float2(-1, 1)).rgb, j = src.Sample(s, uv + texel * float2(1, 1)).rgb;
    float3 k = src.Sample(s, uv + texel * float2(-2, 2)).rgb, l = src.Sample(s, uv + texel * float2(0, 2)).rgb, m = src.Sample(s, uv + texel * float2(2, 2)).rgb;
    float3 g0 = KarisTilePass((a + b + f + g) * 0.25), g1 = KarisTilePass((b + c + g + h) * 0.25), g2 = KarisTilePass((f + g + k + l) * 0.25), g3 = KarisTilePass((g + h + l + m) * 0.25), g4 = KarisTilePass((d + e + i + j) * 0.25);
    return g0 * 0.125 + g1 * 0.125 + g2 * 0.125 + g3 * 0.125 + g4 * 0.5;
}
float3 UpTilePass(Texture2D src, SamplerState s, float2 uv, float2 texel, float radius) {
    float4 o = texel.xyxy * float4(1, 1, -1, 0) * radius;
    float3 sum = src.Sample(s, uv - o.xy).rgb + 2 * src.Sample(s, uv - o.wy).rgb + src.Sample(s, uv + o.zy).rgb;
    sum += 2 * src.Sample(s, uv - o.xw).rgb + 4 * src.Sample(s, uv).rgb + 2 * src.Sample(s, uv + o.xw).rgb;
    sum += src.Sample(s, uv - o.zy).rgb + 2 * src.Sample(s, uv + o.wy).rgb + src.Sample(s, uv + o.xy).rgb;
    return sum * (1.0 / 16.0) * 1.02;
}

static const float2 kPoissonE32D[128] = {
    float2(-0.19194, 0.29135), float2(-0.15268, -0.67677), float2(0.30796, -0.23370),
    float2(-0.38881, 0.39822), float2(-0.25866, 0.77454), float2(-0.40932, 0.00491),
    float2(0.24378, -0.82383), float2(-0.26874, -0.09871), float2(0.82975, -0.30519),
    float2(0.82532, -0.32916), float2(0.34021, 0.21680), float2(0.59740, -0.27967),
    float2(0.78503, 0.50127), float2(0.07479, 0.48856), float2(-0.21880, 0.53762),
    float2(0.10028, -0.03907), float2(0.29299, -0.47488), float2(0.54415, -0.72711),
    float2(0.35447, -0.26869), float2(0.39814, -0.53292), float2(0.19695, 0.89514),
    float2(-0.60791, 0.13755), float2(-0.42673, 0.09375), float2(-0.55733, 0.16917),
    float2(-0.26255, -0.32087), float2(0.09941, -0.03710), float2(-0.39410, -0.00459),
    float2(-0.80122, 0.37299), float2(-0.81069, 0.46496), float2(-0.26567, -0.02116),
    float2(-0.77778, -0.16990), float2(-0.12126, 0.23497), float2(0.51790, -0.37705),
    float2(0.34723, 0.05288), float2(0.75706, 0.39414), float2(-0.65466, -0.28828),
    float2(-0.41108, -0.63160), float2(0.47558, 0.38113), float2(-0.29916, 0.17008),
    float2(0.30911, 0.13916), float2(-0.63984, -0.35711), float2(-0.02248, -0.04026),
    float2(-0.44376, -0.07073), float2(0.02997, -0.97264), float2(0.53145, 0.59665),
    float2(-0.50566, -0.52004), float2(-0.68658, -0.23937), float2(0.85556, -0.07580),
    float2(-0.14080, 0.38776), float2(0.51594, 0.64006), float2(0.29828, -0.11293),
    float2(-0.69575, 0.42590), float2(-0.20655, -0.33102), float2(0.63046, 0.73421),
    float2(0.61825, -0.04603), float2(0.38659, -0.44173), float2(0.12742, -0.13543),
    float2(-0.67565, -0.13971), float2(0.51122, 0.47242), float2(-0.23050, 0.27610),
    float2(0.60449, 0.60956), float2(0.80509, 0.48535), float2(-0.22209, -0.89663),
    float2(-0.61714, -0.25034), float2(0.42561, 0.34614), float2(0.60846, -0.55831),
    float2(-0.08427, 0.15376), float2(0.46544, 0.26242), float2(-0.89199, 0.27212),
    float2(0.03433, -0.88021), float2(0.77496, 0.14033), float2(-0.09120, -0.61771),
    float2(-0.50451, -0.42169), float2(-0.01319, 0.94422), float2(0.63162, 0.74730),
    float2(0.32495, -0.59581), float2(-0.59322, -0.09161), float2(0.07727, 0.66531),
    float2(-0.06546, 0.05091), float2(0.45484, 0.83220), float2(-0.50312, -0.02663),
    float2(0.52867, -0.27096), float2(0.88549, -0.43123), float2(0.87206, -0.35925),
    float2(-0.90310, 0.21864), float2(-0.17857, 0.54338), float2(0.36125, -0.39277),
    float2(-0.76543, 0.60592), float2(-0.41629, -0.86045), float2(-0.21531, 0.21526),
    float2(-0.36518, 0.15531), float2(0.39439, -0.87879), float2(-0.20543, 0.21723),
    float2(-0.40603, -0.84554), float2(0.24156, 0.71304), float2(0.56830, 0.15587),
    float2(-0.05861, 0.14173), float2(-0.19163, -0.37047), float2(0.82080, 0.39371),
    float2(0.29852, -0.19518), float2(-0.01326, 0.15641), float2(0.81142, -0.28975),
    float2(-0.57294, -0.55749), float2(-0.29948, 0.01404), float2(0.50762, 0.74901),
    float2(-0.67640, 0.68966), float2(0.65915, -0.57965), float2(-0.20019, -0.88458),
    float2(-0.22426, 0.40954), float2(0.04313, -0.60689), float2(0.78182, 0.54418),
    float2(0.95818, -0.19884), float2(0.61537, -0.36114), float2(-0.83340, -0.48578),
    float2(-0.26857, -0.12206), float2(0.09200, -0.94746), float2(-0.22618, 0.30393),
    float2(-0.12887, -0.23085), float2(0.94826, -0.11764), float2(-0.18847, 0.46567),
    float2(-0.69027, -0.56930), float2(0.20895, 0.15628), float2(0.55509, 0.34214),
    float2(-0.12721, 0.11098), float2(-0.63949, 0.04658), float2(-0.16193, -0.86858),
    float2(-0.21317, -0.37447), float2(-0.52495, -0.63963)
};

