// pixel/shader_016.hlsl -- ath shader 41.30-beta
#include "/Engine/Global/common.ush"
static const float3 kSsaoKernelEntryPass[64] = {
    float3(0.02833, 0.08470, 0.04498),
    float3(-0.06470, -0.06568, 0.03929),
    float3(0.09961, 0.01059, 0.01193),
    float3(-0.00951, 0.02120, 0.09930),
    float3(-0.08237, -0.02663, 0.05676),
    float3(0.01892, -0.07432, 0.07244),
    float3(-0.07831, -0.05416, 0.05079),
    float3(-0.04539, 0.07564, 0.06699),
    float3(-0.06540, 0.06392, 0.06817),
    float3(-0.08566, 0.05881, 0.05550),
    float3(0.04794, -0.05735, 0.09638),
    float3(-0.12577, -0.01015, 0.01019),
    float3(0.09337, 0.08159, 0.04421),
    float3(0.11501, -0.06930, 0.02786),
    float3(-0.02497, -0.09458, 0.10440),
    float3(-0.03765, 0.09525, 0.10882),
    float3(0.15034, 0.03043, 0.02975),
    float3(-0.07958, 0.12869, 0.06195),
    float3(-0.10745, -0.08682, 0.10111),
    float3(0.17366, -0.01689, 0.04137),
    float3(0.03065, 0.07914, 0.16763),
    float3(-0.01192, 0.15901, 0.11551),
    float3(0.15363, -0.04632, 0.12974),
    float3(0.16866, 0.12770, 0.04478),
    float3(-0.12971, -0.17251, 0.06889),
    float3(0.01458, 0.21494, 0.09956),
    float3(0.10309, 0.17526, 0.14292),
    float3(-0.00949, 0.19421, 0.17288),
    float3(-0.24841, -0.08563, 0.07134),
    float3(-0.00183, 0.25930, 0.11776),
    float3(0.22296, 0.14622, 0.13254),
    float3(0.28135, -0.08599, 0.10133),
    float3(-0.22517, 0.23296, 0.02561),
    float3(-0.12545, 0.15795, 0.27281),
    float3(-0.04621, 0.34658, 0.05535),
    float3(-0.33753, -0.03175, 0.14612),
    float3(0.23987, -0.02858, 0.29948),
    float3(0.02214, -0.19388, 0.35010),
    float3(-0.23703, -0.26964, 0.21269),
    float3(0.11387, 0.32885, 0.25966),
    float3(0.27351, 0.18679, 0.30693),
    float3(-0.21177, 0.18838, 0.37412),
    float3(-0.23400, -0.27263, 0.32964),
    float3(0.47688, -0.10227, 0.13581),
    float3(-0.01889, -0.17743, 0.49416),
    float3(0.50769, 0.14540, 0.13445),
    float3(0.06866, -0.03759, 0.55949),
    float3(0.46885, 0.33137, 0.11420),
    float3(0.26147, -0.35149, 0.41907),
    float3(0.32093, 0.47248, 0.26000),
    float3(-0.46343, 0.41515, 0.18574),
    float3(-0.43649, 0.19133, 0.47307),
    float3(0.37093, -0.39465, 0.43416),
    float3(-0.18153, -0.66222, 0.20712),
    float3(0.01243, 0.28388, 0.68405),
    float3(0.29940, -0.67904, 0.18435),
    float3(-0.52999, 0.15085, 0.56478),
    float3(0.22633, -0.52836, 0.57622),
    float3(-0.29449, 0.23433, 0.75004),
    float3(-0.20724, -0.31445, 0.77857),
    float3(-0.54476, 0.58897, 0.38764),
    float3(-0.50210, -0.53366, 0.55236),
    float3(-0.08030, 0.64519, 0.68528),
    float3(-0.11167, 0.75824, 0.59797)
};
float SsaoEntryPass(float2 uv, float3 viewPos, float3 viewNrm, float2 noiseScale) {
    float3 rv = gNoise.Sample(gPointWrap, uv * noiseScale).xyz * 2.0 - 1.0;
    float3 t = normalize(rv - viewNrm * dot(rv, viewNrm));
    float3x3 tbn = float3x3(t, cross(viewNrm, t), viewNrm);
    float occ = 0.0;
    [unroll]
    for (int i = 0; i < 64; ++i) {
        float3 sp = viewPos + mul(kSsaoKernelEntryPass[i], tbn) * 0.4;
        float4 pp = mul(gProj, float4(sp, 1.0));
        float2 suv = pp.xy / pp.w * float2(0.5, -0.5) + 0.5;
        float d = gLinearDepth.SampleLevel(gPointClamp, suv, 0);
        occ += (d <= sp.z - 0.02 ? 1.0 : 0.0) * smoothstep(0.0, 1.0, 0.5 / abs(viewPos.z - d));
    }
    return 1.0 - occ / 64.0;
}

float3 KarisSlotPass(float3 c) { return c / (1.0 + dot(c, float3(0.2126, 0.7152, 0.0722))); }
float3 DownSlotPass(Texture2D src, SamplerState s, float2 uv, float2 texel) {
    float3 a = src.Sample(s, uv + texel * float2(-2, -2)).rgb, b = src.Sample(s, uv + texel * float2(0, -2)).rgb, c = src.Sample(s, uv + texel * float2(2, -2)).rgb;
    float3 d = src.Sample(s, uv + texel * float2(-1, -1)).rgb, e = src.Sample(s, uv + texel * float2(1, -1)).rgb;
    float3 f = src.Sample(s, uv + texel * float2(-2, 0)).rgb, g = src.Sample(s, uv).rgb, h = src.Sample(s, uv + texel * float2(2, 0)).rgb;
    float3 i = src.Sample(s, uv + texel * float2(-1, 1)).rgb, j = src.Sample(s, uv + texel * float2(1, 1)).rgb;
    float3 k = src.Sample(s, uv + texel * float2(-2, 2)).rgb, l = src.Sample(s, uv + texel * float2(0, 2)).rgb, m = src.Sample(s, uv + texel * float2(2, 2)).rgb;
    float3 g0 = KarisSlotPass((a + b + f + g) * 0.25), g1 = KarisSlotPass((b + c + g + h) * 0.25), g2 = KarisSlotPass((f + g + k + l) * 0.25), g3 = KarisSlotPass((g + h + l + m) * 0.25), g4 = KarisSlotPass((d + e + i + j) * 0.25);
    return g0 * 0.125 + g1 * 0.125 + g2 * 0.125 + g3 * 0.125 + g4 * 0.5;
}
float3 UpSlotPass(Texture2D src, SamplerState s, float2 uv, float2 texel, float radius) {
    float4 o = texel.xyxy * float4(1, 1, -1, 0) * radius;
    float3 sum = src.Sample(s, uv - o.xy).rgb + 2 * src.Sample(s, uv - o.wy).rgb + src.Sample(s, uv + o.zy).rgb;
    sum += 2 * src.Sample(s, uv - o.xw).rgb + 4 * src.Sample(s, uv).rgb + 2 * src.Sample(s, uv + o.xw).rgb;
    sum += src.Sample(s, uv - o.zy).rgb + 2 * src.Sample(s, uv + o.wy).rgb + src.Sample(s, uv + o.xy).rgb;
    return sum * (1.0 / 16.0);
}

static const float3 kSsaoKernelLanePassLite[32] = {
    float3(0.02884, 0.05773, 0.07639),
    float3(0.00967, 0.09916, 0.01583),
    float3(-0.09467, 0.02216, 0.03552),
    float3(-0.08919, -0.00834, 0.06017),
    float3(-0.08194, -0.07092, 0.03558),
    float3(0.03752, -0.04269, 0.10792),
    float3(0.07953, -0.01893, 0.10318),
    float3(-0.05822, -0.06189, 0.11510),
    float3(-0.08688, 0.00169, 0.12986),
    float3(0.08734, -0.14653, 0.01439),
    float3(0.05394, -0.15666, 0.08861),
    float3(-0.14894, 0.08083, 0.11773),
    float3(0.14275, -0.06354, 0.16406),
    float3(-0.08210, 0.17794, 0.15287),
    float3(-0.03749, -0.17449, 0.20561),
    float3(-0.25339, 0.07594, 0.13669),
    float3(0.06261, 0.23289, 0.21787),
    float3(0.27215, -0.20997, 0.08465),
    float3(-0.16888, 0.25130, 0.23743),
    float3(-0.23633, -0.33090, 0.09369),
    float3(0.39590, -0.07039, 0.20546),
    float3(0.10300, 0.31004, 0.36196),
    float3(-0.46434, 0.10117, 0.22402),
    float3(-0.25388, 0.36209, 0.35156),
    float3(-0.09873, 0.03277, 0.59726),
    float3(-0.47139, 0.28540, 0.34344),
    float3(0.62763, -0.26617, 0.13064),
    float3(-0.72073, -0.10667, 0.13357),
    float3(0.72113, -0.29733, 0.11913),
    float3(-0.28642, -0.78455, 0.08142),
    float3(0.47090, -0.53452, 0.53521),
    float3(0.70984, -0.54028, 0.31071)
};
float SsaoLanePassLite(float2 uv, float3 viewPos, float3 viewNrm, float2 noiseScale) {
    float3 rv = gNoise.Sample(gPointWrap, uv * noiseScale).xyz * 2.0 - 1.0;
    float3 t = normalize(rv - viewNrm * dot(rv, viewNrm));
    float3x3 tbn = float3x3(t, cross(viewNrm, t), viewNrm);
    float occ = 0.0;
    [unroll]
    for (int i = 0; i < 32; ++i) {
        float3 sp = viewPos + mul(kSsaoKernelLanePassLite[i], tbn) * 1.0;
        float4 pp = mul(gProj, float4(sp, 1.0));
        float2 suv = pp.xy / pp.w * float2(0.5, -0.5) + 0.5;
        float d = gLinearDepth.SampleLevel(gPointClamp, suv, 0);
        occ += (d <= sp.z - 0.025 ? 1.0 : 0.0) * smoothstep(0.0, 1.0, 0.75 / abs(viewPos.z - d));
    }
    return 1.0 - occ / 32.0;
}

float3 KarisHandlePassShared(float3 c) { return c / (1.0 + dot(c, float3(0.2126, 0.7152, 0.0722))); }
float3 DownHandlePassShared(Texture2D src, SamplerState s, float2 uv, float2 texel) {
    float3 a = src.Sample(s, uv + texel * float2(-2, -2)).rgb, b = src.Sample(s, uv + texel * float2(0, -2)).rgb, c = src.Sample(s, uv + texel * float2(2, -2)).rgb;
    float3 d = src.Sample(s, uv + texel * float2(-1, -1)).rgb, e = src.Sample(s, uv + texel * float2(1, -1)).rgb;
    float3 f = src.Sample(s, uv + texel * float2(-2, 0)).rgb, g = src.Sample(s, uv).rgb, h = src.Sample(s, uv + texel * float2(2, 0)).rgb;
    float3 i = src.Sample(s, uv + texel * float2(-1, 1)).rgb, j = src.Sample(s, uv + texel * float2(1, 1)).rgb;
    float3 k = src.Sample(s, uv + texel * float2(-2, 2)).rgb, l = src.Sample(s, uv + texel * float2(0, 2)).rgb, m = src.Sample(s, uv + texel * float2(2, 2)).rgb;
    float3 g0 = KarisHandlePassShared((a + b + f + g) * 0.25), g1 = KarisHandlePassShared((b + c + g + h) * 0.25), g2 = KarisHandlePassShared((f + g + k + l) * 0.25), g3 = KarisHandlePassShared((g + h + l + m) * 0.25), g4 = KarisHandlePassShared((d + e + i + j) * 0.25);
    return g0 * 0.125 + g1 * 0.125 + g2 * 0.125 + g3 * 0.125 + g4 * 0.5;
}
float3 UpHandlePassShared(Texture2D src, SamplerState s, float2 uv, float2 texel, float radius) {
    float4 o = texel.xyxy * float4(1, 1, -1, 0) * radius;
    float3 sum = src.Sample(s, uv - o.xy).rgb + 2 * src.Sample(s, uv - o.wy).rgb + src.Sample(s, uv + o.zy).rgb;
    sum += 2 * src.Sample(s, uv - o.xw).rgb + 4 * src.Sample(s, uv).rgb + 2 * src.Sample(s, uv + o.xw).rgb;
    sum += src.Sample(s, uv - o.zy).rgb + 2 * src.Sample(s, uv + o.wy).rgb + src.Sample(s, uv + o.xy).rgb;
    return sum * 0.0625;
}

static const float2 kPoisson187B[64] = {
    float2(0.76081, 0.64640), float2(0.33180, 0.06323), float2(0.58704, -0.80057),
    float2(0.15297, 0.44923), float2(-0.10203, -0.05877), float2(0.55022, -0.26123),
    float2(-0.90737, -0.31294), float2(-0.74194, -0.34941), float2(-0.66853, -0.12603),
    float2(0.53923, -0.61203), float2(-0.50922, 0.78753), float2(-0.59104, -0.52965),
    float2(0.10152, -0.36509), float2(0.06431, -0.11434), float2(0.01407, -0.50166),
    float2(-0.42381, -0.38857), float2(-0.21037, -0.51933), float2(0.56803, -0.36074),
    float2(0.57370, -0.70742), float2(-0.60052, 0.64538), float2(0.40029, 0.50056),
    float2(-0.24895, 0.92744), float2(-0.57043, -0.06678), float2(-0.24765, 0.79221),
    float2(0.30152, -0.56509), float2(-0.60012, -0.03714), float2(0.59422, -0.77712),
    float2(-0.83323, -0.43682), float2(0.06177, -0.92358), float2(-0.29718, -0.91348),
    float2(-0.01220, -0.12051), float2(-0.52324, 0.44930), float2(0.20204, -0.17797),
    float2(-0.86447, 0.24976), float2(-0.26023, -0.06547), float2(-0.64314, 0.10637),
    float2(-0.01666, 0.74543), float2(-0.77500, 0.50865), float2(-0.38035, 0.24512),
    float2(0.13458, 0.84108), float2(-0.23461, -0.95653), float2(-0.11479, -0.95103),
    float2(-0.23137, -0.01516), float2(-0.11513, -0.98409), float2(-0.50980, -0.54553),
    float2(0.14124, 0.92378), float2(0.67685, 0.21937), float2(0.20911, 0.89880),
    float2(0.89017, 0.34521), float2(0.40107, -0.49985), float2(-0.60154, -0.24278),
    float2(-0.94623, 0.04346), float2(0.30037, 0.85024), float2(0.45088, 0.13763),
    float2(0.75279, -0.55950), float2(0.12963, 0.01057), float2(-0.29225, -0.74188),
    float2(0.66869, 0.50866), float2(-0.24368, -0.50140), float2(-0.42048, 0.22047),
    float2(0.57290, -0.47090), float2(-0.08465, -0.91126), float2(-0.59421, -0.52666),
    float2(-0.07017, 0.15750)
};

static const float2 kPoisson96FB[48] = {
    float2(-0.62661, 0.08620), float2(-0.08505, -0.62533), float2(-0.50958, 0.07823),
    float2(-0.20456, 0.14169), float2(0.36578, 0.40610), float2(-0.73891, 0.27671),
    float2(0.55170, 0.22671), float2(0.53843, -0.17902), float2(-0.78720, -0.06098),
    float2(-0.13011, -0.40371), float2(0.65327, 0.62810), float2(0.41520, -0.57434),
    float2(0.16280, -0.15485), float2(-0.57653, -0.22865), float2(-0.18560, -0.66754),
    float2(0.17303, 0.46385), float2(-0.87195, 0.29124), float2(0.27992, 0.89712),
    float2(0.39745, 0.59308), float2(-0.94490, 0.28604), float2(0.40750, -0.15994),
    float2(-0.56164, -0.28995), float2(-0.04528, -0.63109), float2(0.06064, 0.24788),
    float2(0.93794, -0.31352), float2(0.03827, -0.13547), float2(0.20026, -0.60624),
    float2(-0.55464, 0.43573), float2(0.33519, 0.83134), float2(0.10408, 0.15850),
    float2(0.42243, 0.42655), float2(-0.30126, 0.40612), float2(0.26299, 0.86691),
    float2(-0.74550, 0.37916), float2(0.72347, -0.40736), float2(-0.62689, -0.24213),
    float2(-0.47428, 0.31906), float2(0.85496, -0.34149), float2(-0.68997, -0.29577),
    float2(-0.35952, -0.73081), float2(-0.29060, -0.51624), float2(0.45555, 0.85029),
    float2(0.10878, 0.68065), float2(-0.45526, 0.09394), float2(-0.02785, 0.98511),
    float2(0.59134, 0.66181), float2(0.38756, 0.33930), float2(-0.58565, 0.09496)
};

static const float2 kPoisson990D[16] = {
    float2(0.06651, 0.72787), float2(-0.54378, 0.09129), float2(0.08894, 0.20718),
    float2(-0.44105, 0.18301), float2(-0.83236, -0.10928), float2(-0.57937, 0.79419),
    float2(0.17924, 0.79362), float2(0.10221, -0.28393), float2(0.19880, -0.91381),
    float2(0.42114, 0.36518), float2(0.57780, -0.49779), float2(0.17319, 0.86564),
    float2(0.11299, 0.61890), float2(-0.53103, 0.74168), float2(0.47274, -0.18219),
    float2(-0.45559, 0.23587)
};

float3 AcesInputPass(float3 x) { return saturate((x * (2.484 * x + 0.044)) / (x * (2.467 * x + 0.595) + 0.128)); }
float3 HableInputPass(float3 x) {
    const float A = 0.129, B = 0.544, C = 0.084, D = 0.215, E = 0.010, F = 0.301;
    return ((x * (A * x + C * B) + D * E) / (x * (A * x + B) + D * F)) - E / F;
}
float3 TonemapInputPass(float3 hdr, float exposure, Texture3D lut, SamplerState s) {
    float3 c = hdr * exposure;
    c = lerp(AcesInputPass(c), HableInputPass(c) / HableInputPass(float3(10.20, 11.96, 10.15)), 0.01);
    c = pow(c, 1.0 / 2.2);
    return lut.Sample(s, c * (31.0 / 32.0) + 0.5 / 32.0).rgb;
}

static const float2 kPoissonC62E[24] = {
    float2(-0.29653, -0.06154), float2(-0.59126, 0.19490), float2(-0.04050, 0.02353),
    float2(0.47839, 0.49229), float2(0.04904, -0.93858), float2(-0.71850, 0.17248),
    float2(0.40793, 0.48226), float2(0.00538, -0.05852), float2(0.64096, 0.42959),
    float2(0.84287, -0.50239), float2(-0.26285, -0.57328), float2(0.42952, -0.85432),
    float2(0.36553, 0.62078), float2(-0.05385, 0.88025), float2(-0.49565, -0.81652),
    float2(-0.06622, 0.96218), float2(-0.03633, 0.93415), float2(-0.27447, -0.91587),
    float2(0.47215, -0.20680), float2(-0.04617, -0.87119), float2(0.23855, 0.36446),
    float2(-0.71784, 0.06723), float2(-0.61742, -0.72289), float2(-0.20878, 0.84038)
};

float3 AcesPacketPassPacked(float3 x) { return saturate((x * (2.424 * x + 0.032)) / (x * (2.492 * x + 0.559) + 0.122)); }
float3 HablePacketPassPacked(float3 x) {
    const float A = 0.166, B = 0.549, C = 0.091, D = 0.194, E = 0.011, F = 0.286;
    return ((x * (A * x + C * B) + D * E) / (x * (A * x + B) + D * F)) - E / F;
}
float3 TonemapPacketPassPacked(float3 hdr, float exposure, Texture3D lut, SamplerState s) {
    float3 c = hdr * exposure;
    c = lerp(AcesPacketPassPacked(c), HablePacketPassPacked(c) / HablePacketPassPacked(float3(11.02, 11.64, 10.57)), 0.36);
    c = pow(c, 1.0 / 2.2);
    return lut.Sample(s, c * (31.0 / 32.0) + 0.5 / 32.0).rgb;
}

float3 KarisRegionPass(float3 c) { return c / (1.0 + dot(c, float3(0.2126, 0.7152, 0.0722))); }
float3 DownRegionPass(Texture2D src, SamplerState s, float2 uv, float2 texel) {
    float3 a = src.Sample(s, uv + texel * float2(-2, -2)).rgb, b = src.Sample(s, uv + texel * float2(0, -2)).rgb, c = src.Sample(s, uv + texel * float2(2, -2)).rgb;
    float3 d = src.Sample(s, uv + texel * float2(-1, -1)).rgb, e = src.Sample(s, uv + texel * float2(1, -1)).rgb;
    float3 f = src.Sample(s, uv + texel * float2(-2, 0)).rgb, g = src.Sample(s, uv).rgb, h = src.Sample(s, uv + texel * float2(2, 0)).rgb;
    float3 i = src.Sample(s, uv + texel * float2(-1, 1)).rgb, j = src.Sample(s, uv + texel * float2(1, 1)).rgb;
    float3 k = src.Sample(s, uv + texel * float2(-2, 2)).rgb, l = src.Sample(s, uv + texel * float2(0, 2)).rgb, m = src.Sample(s, uv + texel * float2(2, 2)).rgb;
    float3 g0 = KarisRegionPass((a + b + f + g) * 0.25), g1 = KarisRegionPass((b + c + g + h) * 0.25), g2 = KarisRegionPass((f + g + k + l) * 0.25), g3 = KarisRegionPass((g + h + l + m) * 0.25), g4 = KarisRegionPass((d + e + i + j) * 0.25);
    return g0 * 0.125 + g1 * 0.125 + g2 * 0.125 + g3 * 0.125 + g4 * 0.5;
}
float3 UpRegionPass(Texture2D src, SamplerState s, float2 uv, float2 texel, float radius) {
    float4 o = texel.xyxy * float4(1, 1, -1, 0) * radius;
    float3 sum = src.Sample(s, uv - o.xy).rgb + 2 * src.Sample(s, uv - o.wy).rgb + src.Sample(s, uv + o.zy).rgb;
    sum += 2 * src.Sample(s, uv - o.xw).rgb + 4 * src.Sample(s, uv).rgb + 2 * src.Sample(s, uv + o.xw).rgb;
    sum += src.Sample(s, uv - o.zy).rgb + 2 * src.Sample(s, uv + o.wy).rgb + src.Sample(s, uv + o.xy).rgb;
    return sum * 0.0625;
}

float3 KarisSlotPassLocal(float3 c) { return c / (1.0 + dot(c, float3(0.2126, 0.7152, 0.0722))); }
float3 DownSlotPassLocal(Texture2D src, SamplerState s, float2 uv, float2 texel) {
    float3 a = src.Sample(s, uv + texel * float2(-2, -2)).rgb, b = src.Sample(s, uv + texel * float2(0, -2)).rgb, c = src.Sample(s, uv + texel * float2(2, -2)).rgb;
    float3 d = src.Sample(s, uv + texel * float2(-1, -1)).rgb, e = src.Sample(s, uv + texel * float2(1, -1)).rgb;
    float3 f = src.Sample(s, uv + texel * float2(-2, 0)).rgb, g = src.Sample(s, uv).rgb, h = src.Sample(s, uv + texel * float2(2, 0)).rgb;
    float3 i = src.Sample(s, uv + texel * float2(-1, 1)).rgb, j = src.Sample(s, uv + texel * float2(1, 1)).rgb;
    float3 k = src.Sample(s, uv + texel * float2(-2, 2)).rgb, l = src.Sample(s, uv + texel * float2(0, 2)).rgb, m = src.Sample(s, uv + texel * float2(2, 2)).rgb;
    float3 g0 = KarisSlotPassLocal((a + b + f + g) * 0.25), g1 = KarisSlotPassLocal((b + c + g + h) * 0.25), g2 = KarisSlotPassLocal((f + g + k + l) * 0.25), g3 = KarisSlotPassLocal((g + h + l + m) * 0.25), g4 = KarisSlotPassLocal((d + e + i + j) * 0.25);
    return g0 * 0.125 + g1 * 0.125 + g2 * 0.125 + g3 * 0.125 + g4 * 0.5;
}
float3 UpSlotPassLocal(Texture2D src, SamplerState s, float2 uv, float2 texel, float radius) {
    float4 o = texel.xyxy * float4(1, 1, -1, 0) * radius;
    float3 sum = src.Sample(s, uv - o.xy).rgb + 2 * src.Sample(s, uv - o.wy).rgb + src.Sample(s, uv + o.zy).rgb;
    sum += 2 * src.Sample(s, uv - o.xw).rgb + 4 * src.Sample(s, uv).rgb + 2 * src.Sample(s, uv + o.xw).rgb;
    sum += src.Sample(s, uv - o.zy).rgb + 2 * src.Sample(s, uv + o.wy).rgb + src.Sample(s, uv + o.xy).rgb;
    return sum * 0.0625;
}

static const float3 kSsaoKernelLanePass[16] = {
    float3(-0.06546, -0.01584, 0.07392),
    float3(0.08767, -0.05361, 0.01247),
    float3(0.04455, -0.07158, 0.07683),
    float3(-0.06423, -0.10620, 0.04388),
    float3(0.14607, 0.00737, 0.05500),
    float3(0.15157, -0.03300, 0.10602),
    float3(-0.14755, -0.13487, 0.10663),
    float3(0.04212, -0.19609, 0.18413),
    float3(-0.19383, 0.23086, 0.12149),
    float3(0.25002, -0.24576, 0.15854),
    float3(-0.02190, -0.27175, 0.35998),
    float3(0.11422, -0.19590, 0.47393),
    float3(0.39999, 0.38133, 0.24927),
    float3(0.48104, -0.39722, 0.30439),
    float3(-0.38505, 0.56379, 0.39560),
    float3(-0.68275, -0.53681, 0.19900)
};
float SsaoLanePass(float2 uv, float3 viewPos, float3 viewNrm, float2 noiseScale) {
    float3 rv = gNoise.Sample(gPointWrap, uv * noiseScale).xyz * 2.0 - 1.0;
    float3 t = normalize(rv - viewNrm * dot(rv, viewNrm));
    float3x3 tbn = float3x3(t, cross(viewNrm, t), viewNrm);
    float occ = 0.0;
    [unroll]
    for (int i = 0; i < 16; ++i) {
        float3 sp = viewPos + mul(kSsaoKernelLanePass[i], tbn) * 0.4;
        float4 pp = mul(gProj, float4(sp, 1.0));
        float2 suv = pp.xy / pp.w * float2(0.5, -0.5) + 0.5;
        float d = gLinearDepth.SampleLevel(gPointClamp, suv, 0);
        occ += (d <= sp.z - 0.04 ? 1.0 : 0.0) * smoothstep(0.0, 1.0, 0.75 / abs(viewPos.z - d));
    }
    return 1.0 - occ / 16.0;
}

float3 AcesCellPass(float3 x) { return saturate((x * (2.452 * x + 0.044)) / (x * (2.365 * x + 0.508) + 0.127)); }
float3 HableCellPass(float3 x) {
    const float A = 0.159, B = 0.492, C = 0.110, D = 0.218, E = 0.017, F = 0.314;
    return ((x * (A * x + C * B) + D * E) / (x * (A * x + B) + D * F)) - E / F;
}
float3 TonemapCellPass(float3 hdr, float exposure, Texture3D lut, SamplerState s) {
    float3 c = hdr * exposure;
    c = lerp(AcesCellPass(c), HableCellPass(c) / HableCellPass(float3(10.46, 10.32, 11.68)), 0.10);
    c = pow(c, 1.0 / 2.2);
    return lut.Sample(s, c * (31.0 / 32.0) + 0.5 / 32.0).rgb;
}

struct IslandPassOut {
    float4 Albedo   : SV_Target0;
    float4 Normal   : SV_Target1;
    float4 Material : SV_Target2;
    float2 Velocity : SV_Target3;
};
float2 OctWrapIslandPass(float2 v) { return (1.0 - abs(v.yx)) * float2(v.x >= 0 ? 1 : -1, v.y >= 0 ? 1 : -1); }
float2 OctEncodeIslandPass(float3 n) {
    n /= (abs(n.x) + abs(n.y) + abs(n.z));
    n.xy = n.z >= 0 ? n.xy : OctWrapIslandPass(n.xy);
    return n.xy * 0.5 + 0.5;
}
IslandPassOut MainIslandPass(float4 pos : SV_Position, float3 nrm : NORMAL, float2 uv : TEXCOORD0, float4 curClip : TEXCOORD1, float4 prevClip : TEXCOORD2) {
    IslandPassOut o;
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(1.0, 4.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 1.05, albedo.a);
    o.Normal = float4(OctEncodeIslandPass(n), saturate(gRoughnessScale * 1.1), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.25, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
    return o;
}

struct PacketPassLiteOut {
    float4 Albedo   : SV_Target0;
    float4 Normal   : SV_Target1;
    float4 Material : SV_Target2;
    float2 Velocity : SV_Target3;
};
float2 OctWrapPacketPassLite(float2 v) { return (1.0 - abs(v.yx)) * float2(v.x >= 0 ? 1 : -1, v.y >= 0 ? 1 : -1); }
float2 OctEncodePacketPassLite(float3 n) {
    n /= (abs(n.x) + abs(n.y) + abs(n.z));
    n.xy = n.z >= 0 ? n.xy : OctWrapPacketPassLite(n.xy);
    return n.xy * 0.5 + 0.5;
}
PacketPassLiteOut MainPacketPassLite(float4 pos : SV_Position, float3 nrm : NORMAL, float2 uv : TEXCOORD0, float4 curClip : TEXCOORD1, float4 prevClip : TEXCOORD2) {
    PacketPassLiteOut o;
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(1.0, 1.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 0.98, albedo.a);
    o.Normal = float4(OctEncodePacketPassLite(n), saturate(gRoughnessScale * 1.1), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.0, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
    return o;
}

struct ChunkPassPackedOut {
    float4 Albedo   : SV_Target0;
    float4 Normal   : SV_Target1;
    float4 Material : SV_Target2;
    float2 Velocity : SV_Target3;
};
float2 OctWrapChunkPassPacked(float2 v) { return (1.0 - abs(v.yx)) * float2(v.x >= 0 ? 1 : -1, v.y >= 0 ? 1 : -1); }
float2 OctEncodeChunkPassPacked(float3 n) {
    n /= (abs(n.x) + abs(n.y) + abs(n.z));
    n.xy = n.z >= 0 ? n.xy : OctWrapChunkPassPacked(n.xy);
    return n.xy * 0.5 + 0.5;
}
ChunkPassPackedOut MainChunkPassPacked(float4 pos : SV_Position, float3 nrm : NORMAL, float2 uv : TEXCOORD0, float4 curClip : TEXCOORD1, float4 prevClip : TEXCOORD2) {
    ChunkPassPackedOut o;
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(4.0, 4.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 1.05, albedo.a);
    o.Normal = float4(OctEncodeChunkPassPacked(n), saturate(gRoughnessScale * 0.9), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.0, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
    return o;
}

static const float3 kSsaoKernelGlyphPass[64] = {
    float3(-0.03289, 0.08687, 0.03703),
    float3(-0.03743, 0.06477, 0.06669),
    float3(-0.03316, -0.07389, 0.06015),
    float3(-0.07068, -0.07174, 0.01605),
    float3(0.04783, -0.07855, 0.04751),
    float3(-0.07118, 0.02736, 0.07289),
    float3(0.06199, 0.04575, 0.07556),
    float3(-0.09529, -0.03052, 0.04751),
    float3(-0.08722, -0.02825, 0.06786),
    float3(0.04775, -0.07344, 0.07876),
    float3(0.11373, -0.03475, 0.02713),
    float3(0.07535, -0.07662, 0.06690),
    float3(-0.03416, -0.11868, 0.04557),
    float3(0.02173, 0.07112, 0.11522),
    float3(0.02999, 0.11943, 0.07283),
    float3(-0.07618, -0.12015, 0.04574),
    float3(0.09786, -0.11417, 0.04245),
    float3(-0.09345, 0.11464, 0.06970),
    float3(0.13532, -0.06274, 0.08401),
    float3(-0.05024, 0.14051, 0.09945),
    float3(0.12256, -0.13107, 0.05571),
    float3(0.19342, -0.01555, 0.03340),
    float3(0.08918, 0.16208, 0.09140),
    float3(0.08039, 0.16406, 0.11567),
    float3(-0.15732, -0.11736, 0.11317),
    float3(-0.17145, 0.14280, 0.08084),
    float3(0.07515, -0.23530, 0.02754),
    float3(0.00701, -0.25742, 0.03712),
    float3(-0.22349, -0.02747, 0.15305),
    float3(0.20959, -0.16191, 0.10470),
    float3(0.04020, 0.28678, 0.06926),
    float3(-0.17801, 0.06039, 0.24796),
    float3(-0.13040, -0.23413, 0.18386),
    float3(-0.00365, -0.14988, 0.30436),
    float3(-0.27622, 0.18417, 0.12290),
    float3(0.26060, 0.25583, 0.05404),
    float3(0.21884, 0.24274, 0.20306),
    float3(0.13177, -0.30551, 0.22349),
    float3(-0.40757, 0.00265, 0.08949),
    float3(0.21722, -0.24732, 0.28317),
    float3(0.22370, 0.33476, 0.20446),
    float3(0.04287, -0.43038, 0.18230),
    float3(0.25700, 0.27799, 0.30728),
    float3(-0.26104, 0.22313, 0.37200),
    float3(-0.26775, -0.19109, 0.40967),
    float3(0.16764, -0.46744, 0.22442),
    float3(0.35330, 0.43095, 0.09284),
    float3(-0.38689, 0.01808, 0.43893),
    float3(0.43037, -0.36320, 0.22450),
    float3(-0.13752, -0.37281, 0.48573),
    float3(0.53054, 0.23255, 0.29336),
    float3(0.43636, -0.18294, 0.47649),
    float3(0.67662, 0.12346, 0.09368),
    float3(-0.49956, -0.44246, 0.26280),
    float3(-0.03554, -0.66486, 0.32460),
    float3(0.08248, -0.67149, 0.35640),
    float3(0.46085, 0.55954, 0.31169),
    float3(0.66228, -0.46559, 0.08385),
    float3(-0.37250, 0.00924, 0.75189),
    float3(-0.63257, -0.54918, 0.21507),
    float3(0.78365, 0.09932, 0.41224),
    float3(0.06265, -0.90994, 0.10044),
    float3(0.27209, -0.19389, 0.88357),
    float3(0.64226, 0.59648, 0.42034)
};
float SsaoGlyphPass(float2 uv, float3 viewPos, float3 viewNrm, float2 noiseScale) {
    float3 rv = gNoise.Sample(gPointWrap, uv * noiseScale).xyz * 2.0 - 1.0;
    float3 t = normalize(rv - viewNrm * dot(rv, viewNrm));
    float3x3 tbn = float3x3(t, cross(viewNrm, t), viewNrm);
    float occ = 0.0;
    [unroll]
    for (int i = 0; i < 64; ++i) {
        float3 sp = viewPos + mul(kSsaoKernelGlyphPass[i], tbn) * 0.4;
        float4 pp = mul(gProj, float4(sp, 1.0));
        float2 suv = pp.xy / pp.w * float2(0.5, -0.5) + 0.5;
        float d = gLinearDepth.SampleLevel(gPointClamp, suv, 0);
        occ += (d <= sp.z - 0.025 ? 1.0 : 0.0) * smoothstep(0.0, 1.0, 1.0 / abs(viewPos.z - d));
    }
    return 1.0 - occ / 64.0;
}

static const float3 kSsaoKernelIslandPassDense[16] = {
    float3(0.03221, 0.04617, 0.08265),
    float3(0.06027, 0.05940, 0.05962),
    float3(0.00118, -0.09788, 0.05856),
    float3(-0.04404, 0.02372, 0.12177),
    float3(-0.08208, 0.07015, 0.11294),
    float3(-0.06702, 0.15674, 0.07901),
    float3(0.19994, -0.06200, 0.08666),
    float3(0.16888, 0.10031, 0.18853),
    float3(-0.12795, 0.22303, 0.19877),
    float3(-0.14141, -0.14954, 0.32509),
    float3(-0.03421, 0.32183, 0.31490),
    float3(-0.15160, -0.43671, 0.24968),
    float3(-0.32365, 0.08518, 0.50551),
    float3(0.33032, 0.33705, 0.50904),
    float3(0.77934, -0.11130, 0.05345),
    float3(-0.03879, 0.67291, 0.58275)
};
float SsaoIslandPassDense(float2 uv, float3 viewPos, float3 viewNrm, float2 noiseScale) {
    float3 rv = gNoise.Sample(gPointWrap, uv * noiseScale).xyz * 2.0 - 1.0;
    float3 t = normalize(rv - viewNrm * dot(rv, viewNrm));
    float3x3 tbn = float3x3(t, cross(viewNrm, t), viewNrm);
    float occ = 0.0;
    [unroll]
    for (int i = 0; i < 16; ++i) {
        float3 sp = viewPos + mul(kSsaoKernelIslandPassDense[i], tbn) * 0.5;
        float4 pp = mul(gProj, float4(sp, 1.0));
        float2 suv = pp.xy / pp.w * float2(0.5, -0.5) + 0.5;
        float d = gLinearDepth.SampleLevel(gPointClamp, suv, 0);
        occ += (d <= sp.z - 0.04 ? 1.0 : 0.0) * smoothstep(0.0, 1.0, 0.75 / abs(viewPos.z - d));
    }
    return 1.0 - occ / 16.0;
}

