// pixel/shader_117.hlsl -- ath shader 41.30-beta
#include "/Engine/Global/common.ush"
static const float2 kPoissonACFD[64] = {
    float2(-0.73607, 0.06261), float2(-0.63489, 0.17321), float2(0.05758, -0.88856),
    float2(-0.56616, 0.80833), float2(0.45664, 0.51315), float2(0.07664, 0.64535),
    float2(-0.22593, -0.58667), float2(0.65291, 0.55150), float2(-0.49380, -0.15512),
    float2(-0.84172, -0.07460), float2(-0.07835, 0.62402), float2(-0.63046, 0.01161),
    float2(0.87429, 0.36739), float2(-0.50842, -0.48676), float2(-0.79350, 0.35082),
    float2(0.24692, -0.43666), float2(0.56429, 0.15189), float2(0.20800, -0.91921),
    float2(0.16632, 0.72554), float2(-0.34501, -0.35623), float2(0.39532, -0.66136),
    float2(-0.92157, 0.25116), float2(0.66004, -0.19230), float2(0.18697, 0.71676),
    float2(0.14808, -0.89904), float2(-0.85434, -0.25156), float2(0.51886, -0.33589),
    float2(-0.87915, 0.29535), float2(0.32894, 0.70565), float2(0.46839, 0.45984),
    float2(0.38851, 0.25558), float2(-0.79549, -0.09498), float2(0.35712, 0.71380),
    float2(0.73347, -0.53411), float2(0.89998, 0.24507), float2(0.97583, -0.12705),
    float2(0.12660, 0.08087), float2(0.51600, -0.34640), float2(0.37912, -0.77045),
    float2(-0.69841, 0.62316), float2(0.06103, -0.23502), float2(0.52594, 0.18715),
    float2(-0.37114, 0.00886), float2(-0.12607, 0.80256), float2(-0.27128, -0.39833),
    float2(0.17894, 0.60869), float2(-0.31320, 0.88206), float2(-0.40721, -0.76474),
    float2(-0.37673, 0.61671), float2(-0.91159, -0.09552), float2(-0.49332, 0.22646),
    float2(-0.19466, 0.21022), float2(-0.42650, 0.40314), float2(0.95030, 0.19998),
    float2(-0.90640, -0.28984), float2(-0.73319, -0.57950), float2(-0.79423, 0.47355),
    float2(-0.68602, -0.35120), float2(0.50954, 0.33454), float2(-0.75849, 0.02399),
    float2(0.18033, -0.69591), float2(0.56060, 0.33908), float2(-0.07717, -0.83141),
    float2(0.06442, -0.73207)
};

float3 AcesShardPass(float3 x) { return saturate((x * (2.646 * x + 0.020)) / (x * (2.461 * x + 0.587) + 0.149)); }
float3 HableShardPass(float3 x) {
    const float A = 0.166, B = 0.538, C = 0.106, D = 0.204, E = 0.012, F = 0.319;
    return ((x * (A * x + C * B) + D * E) / (x * (A * x + B) + D * F)) - E / F;
}
float3 TonemapShardPass(float3 hdr, float exposure, Texture3D lut, SamplerState s) {
    float3 c = hdr * exposure;
    c = lerp(AcesShardPass(c), HableShardPass(c) / HableShardPass(float3(11.70, 10.76, 10.58)), 0.41);
    c = pow(c, 1.0 / 2.2);
    return lut.Sample(s, c * (31.0 / 32.0) + 0.5 / 32.0).rgb;
}

static const float3 kSsaoKernelNodePass[64] = {
    float3(0.08921, 0.04390, 0.01073),
    float3(0.07815, -0.05569, 0.02889),
    float3(0.06498, 0.05197, 0.05704),
    float3(0.03207, 0.04459, 0.08593),
    float3(-0.01489, 0.09340, 0.04207),
    float3(-0.05054, -0.09243, 0.00555),
    float3(-0.01954, -0.09170, 0.05342),
    float3(0.00180, 0.10364, 0.03906),
    float3(-0.00534, 0.11165, 0.02270),
    float3(-0.09027, -0.07336, 0.01861),
    float3(0.00940, 0.11899, 0.02509),
    float3(0.06356, 0.09230, 0.05886),
    float3(0.06811, 0.08995, 0.06781),
    float3(-0.01091, -0.10085, 0.09228),
    float3(0.07410, -0.05024, 0.11159),
    float3(-0.07678, 0.07752, 0.10211),
    float3(0.10688, -0.05851, 0.09781),
    float3(-0.13996, 0.06707, 0.05144),
    float3(0.01952, 0.11135, 0.12855),
    float3(0.07141, -0.03516, 0.16069),
    float3(0.15272, -0.02471, 0.10663),
    float3(-0.13981, -0.03772, 0.13341),
    float3(-0.11647, -0.12223, 0.11863),
    float3(0.17688, 0.05710, 0.11050),
    float3(-0.10834, 0.13620, 0.14506),
    float3(0.18195, -0.04169, 0.14656),
    float3(-0.21660, -0.09164, 0.08035),
    float3(0.14909, -0.09677, 0.19001),
    float3(-0.10645, -0.10926, 0.22552),
    float3(-0.00968, 0.09690, 0.26762),
    float3(0.20917, 0.13276, 0.16516),
    float3(-0.13622, -0.12877, 0.24836),
    float3(-0.27348, 0.15269, 0.08673),
    float3(0.21337, -0.24099, 0.10729),
    float3(-0.30666, -0.16980, 0.04946),
    float3(0.22860, 0.12441, 0.26182),
    float3(0.19402, -0.24962, 0.21930),
    float3(-0.20159, -0.06067, 0.34107),
    float3(-0.13922, 0.01343, 0.39315),
    float3(-0.19978, -0.27767, 0.26743),
    float3(0.03359, 0.42214, 0.15677),
    float3(0.20448, -0.08666, 0.41349),
    float3(0.34686, 0.06320, 0.33681),
    float3(-0.15530, -0.40785, 0.25663),
    float3(0.45944, -0.12338, 0.22299),
    float3(0.50842, -0.06241, 0.18595),
    float3(-0.42637, 0.27957, 0.24332),
    float3(0.22839, 0.14700, 0.51855),
    float3(0.27394, -0.31850, 0.43710),
    float3(0.59227, -0.12397, 0.16638),
    float3(-0.45421, 0.03286, 0.46285),
    float3(0.16090, 0.37286, 0.53480),
    float3(-0.24650, -0.63599, 0.12881),
    float3(0.67692, -0.14200, 0.18975),
    float3(0.64012, 0.36934, 0.05011),
    float3(0.56445, -0.47843, 0.19294),
    float3(0.45112, 0.55407, 0.33483),
    float3(0.43360, 0.06077, 0.68609),
    float3(0.69624, 0.08415, 0.46082),
    float3(0.56318, -0.56961, 0.32614),
    float3(0.03198, -0.30129, 0.83792),
    float3(0.20747, -0.43884, 0.77870),
    float3(-0.04458, -0.58929, 0.73694),
    float3(-0.53045, -0.63179, 0.51424)
};
float SsaoNodePass(float2 uv, float3 viewPos, float3 viewNrm, float2 noiseScale) {
    float3 rv = gNoise.Sample(gPointWrap, uv * noiseScale).xyz * 2.0 - 1.0;
    float3 t = normalize(rv - viewNrm * dot(rv, viewNrm));
    float3x3 tbn = float3x3(t, cross(viewNrm, t), viewNrm);
    float occ = 0.0;
    [unroll]
    for (int i = 0; i < 64; ++i) {
        float3 sp = viewPos + mul(kSsaoKernelNodePass[i], tbn) * 0.75;
        float4 pp = mul(gProj, float4(sp, 1.0));
        float2 suv = pp.xy / pp.w * float2(0.5, -0.5) + 0.5;
        float d = gLinearDepth.SampleLevel(gPointClamp, suv, 0);
        occ += (d <= sp.z - 0.02 ? 1.0 : 0.0) * smoothstep(0.0, 1.0, 0.75 / abs(viewPos.z - d));
    }
    return 1.0 - occ / 64.0;
}

static const float3 kSsaoKernelContactPass[32] = {
    float3(-0.01888, 0.07023, 0.06864),
    float3(-0.04093, 0.08410, 0.03780),
    float3(0.05146, 0.03909, 0.08086),
    float3(-0.05589, 0.08913, 0.02400),
    float3(0.07783, -0.07667, 0.03277),
    float3(-0.08291, 0.06475, 0.06173),
    float3(-0.08918, 0.05311, 0.08097),
    float3(-0.09230, 0.10435, 0.03254),
    float3(0.13905, -0.02044, 0.06827),
    float3(-0.12425, -0.05965, 0.10154),
    float3(-0.16351, -0.01215, 0.09176),
    float3(0.13761, 0.03660, 0.14934),
    float3(0.00857, -0.12232, 0.19051),
    float3(-0.01048, -0.12312, 0.21564),
    float3(0.07810, -0.18284, 0.18601),
    float3(-0.07844, 0.12557, 0.25833),
    float3(0.27822, 0.09856, 0.13603),
    float3(0.01120, -0.24624, 0.25409),
    float3(-0.05625, 0.24016, 0.29530),
    float3(-0.37944, 0.16724, 0.04668),
    float3(0.12051, -0.24605, 0.35895),
    float3(-0.16736, 0.06745, 0.45298),
    float3(0.12390, -0.34934, 0.37235),
    float3(0.42602, -0.17893, 0.32503),
    float3(0.19721, 0.40171, 0.40900),
    float3(0.58138, 0.01589, 0.28872),
    float3(0.46563, 0.00129, 0.51480),
    float3(-0.46766, 0.43622, 0.37373),
    float3(-0.12750, -0.40288, 0.66637),
    float3(-0.46871, -0.52709, 0.45462),
    float3(0.28013, -0.37425, 0.75853),
    float3(0.65985, 0.54585, 0.39871)
};
float SsaoContactPass(float2 uv, float3 viewPos, float3 viewNrm, float2 noiseScale) {
    float3 rv = gNoise.Sample(gPointWrap, uv * noiseScale).xyz * 2.0 - 1.0;
    float3 t = normalize(rv - viewNrm * dot(rv, viewNrm));
    float3x3 tbn = float3x3(t, cross(viewNrm, t), viewNrm);
    float occ = 0.0;
    [unroll]
    for (int i = 0; i < 32; ++i) {
        float3 sp = viewPos + mul(kSsaoKernelContactPass[i], tbn) * 0.75;
        float4 pp = mul(gProj, float4(sp, 1.0));
        float2 suv = pp.xy / pp.w * float2(0.5, -0.5) + 0.5;
        float d = gLinearDepth.SampleLevel(gPointClamp, suv, 0);
        occ += (d <= sp.z - 0.04 ? 1.0 : 0.0) * smoothstep(0.0, 1.0, 0.75 / abs(viewPos.z - d));
    }
    return 1.0 - occ / 32.0;
}

float3 KarisCursorPassLocal(float3 c) { return c / (1.0 + dot(c, float3(0.2126, 0.7152, 0.0722))); }
float3 DownCursorPassLocal(Texture2D src, SamplerState s, float2 uv, float2 texel) {
    float3 a = src.Sample(s, uv + texel * float2(-2, -2)).rgb, b = src.Sample(s, uv + texel * float2(0, -2)).rgb, c = src.Sample(s, uv + texel * float2(2, -2)).rgb;
    float3 d = src.Sample(s, uv + texel * float2(-1, -1)).rgb, e = src.Sample(s, uv + texel * float2(1, -1)).rgb;
    float3 f = src.Sample(s, uv + texel * float2(-2, 0)).rgb, g = src.Sample(s, uv).rgb, h = src.Sample(s, uv + texel * float2(2, 0)).rgb;
    float3 i = src.Sample(s, uv + texel * float2(-1, 1)).rgb, j = src.Sample(s, uv + texel * float2(1, 1)).rgb;
    float3 k = src.Sample(s, uv + texel * float2(-2, 2)).rgb, l = src.Sample(s, uv + texel * float2(0, 2)).rgb, m = src.Sample(s, uv + texel * float2(2, 2)).rgb;
    float3 g0 = KarisCursorPassLocal((a + b + f + g) * 0.25), g1 = KarisCursorPassLocal((b + c + g + h) * 0.25), g2 = KarisCursorPassLocal((f + g + k + l) * 0.25), g3 = KarisCursorPassLocal((g + h + l + m) * 0.25), g4 = KarisCursorPassLocal((d + e + i + j) * 0.25);
    return g0 * 0.125 + g1 * 0.125 + g2 * 0.125 + g3 * 0.125 + g4 * 0.5;
}
float3 UpCursorPassLocal(Texture2D src, SamplerState s, float2 uv, float2 texel, float radius) {
    float4 o = texel.xyxy * float4(1, 1, -1, 0) * radius;
    float3 sum = src.Sample(s, uv - o.xy).rgb + 2 * src.Sample(s, uv - o.wy).rgb + src.Sample(s, uv + o.zy).rgb;
    sum += 2 * src.Sample(s, uv - o.xw).rgb + 4 * src.Sample(s, uv).rgb + 2 * src.Sample(s, uv + o.xw).rgb;
    sum += src.Sample(s, uv - o.zy).rgb + 2 * src.Sample(s, uv + o.wy).rgb + src.Sample(s, uv + o.xy).rgb;
    return sum * (1.0 / 16.0);
}

static const float2 kPoisson79F8[24] = {
    float2(0.11298, -0.45310), float2(-0.51887, 0.61745), float2(-0.64062, -0.09367),
    float2(-0.01897, 0.90278), float2(-0.55506, 0.51675), float2(-0.21793, -0.08251),
    float2(0.65324, 0.73660), float2(0.92475, -0.14848), float2(-0.26069, 0.34585),
    float2(-0.10060, -0.12856), float2(0.13402, 0.59749), float2(-0.68796, -0.36703),
    float2(0.87299, 0.07723), float2(0.62140, -0.45081), float2(-0.52339, 0.02361),
    float2(0.20799, -0.94558), float2(-0.18791, -0.20289), float2(0.82122, 0.46565),
    float2(0.79849, -0.59794), float2(0.07716, 0.77375), float2(-0.49695, 0.13228),
    float2(0.90491, 0.16910), float2(0.75128, 0.52214), float2(0.67376, -0.30360)
};

float3 KarisAnchorPass(float3 c) { return c / (1.0 + dot(c, float3(0.2126, 0.7152, 0.0722))); }
float3 DownAnchorPass(Texture2D src, SamplerState s, float2 uv, float2 texel) {
    float3 a = src.Sample(s, uv + texel * float2(-2, -2)).rgb, b = src.Sample(s, uv + texel * float2(0, -2)).rgb, c = src.Sample(s, uv + texel * float2(2, -2)).rgb;
    float3 d = src.Sample(s, uv + texel * float2(-1, -1)).rgb, e = src.Sample(s, uv + texel * float2(1, -1)).rgb;
    float3 f = src.Sample(s, uv + texel * float2(-2, 0)).rgb, g = src.Sample(s, uv).rgb, h = src.Sample(s, uv + texel * float2(2, 0)).rgb;
    float3 i = src.Sample(s, uv + texel * float2(-1, 1)).rgb, j = src.Sample(s, uv + texel * float2(1, 1)).rgb;
    float3 k = src.Sample(s, uv + texel * float2(-2, 2)).rgb, l = src.Sample(s, uv + texel * float2(0, 2)).rgb, m = src.Sample(s, uv + texel * float2(2, 2)).rgb;
    float3 g0 = KarisAnchorPass((a + b + f + g) * 0.25), g1 = KarisAnchorPass((b + c + g + h) * 0.25), g2 = KarisAnchorPass((f + g + k + l) * 0.25), g3 = KarisAnchorPass((g + h + l + m) * 0.25), g4 = KarisAnchorPass((d + e + i + j) * 0.25);
    return g0 * 0.125 + g1 * 0.125 + g2 * 0.125 + g3 * 0.125 + g4 * 0.5;
}
float3 UpAnchorPass(Texture2D src, SamplerState s, float2 uv, float2 texel, float radius) {
    float4 o = texel.xyxy * float4(1, 1, -1, 0) * radius;
    float3 sum = src.Sample(s, uv - o.xy).rgb + 2 * src.Sample(s, uv - o.wy).rgb + src.Sample(s, uv + o.zy).rgb;
    sum += 2 * src.Sample(s, uv - o.xw).rgb + 4 * src.Sample(s, uv).rgb + 2 * src.Sample(s, uv + o.xw).rgb;
    sum += src.Sample(s, uv - o.zy).rgb + 2 * src.Sample(s, uv + o.wy).rgb + src.Sample(s, uv + o.xy).rgb;
    return sum * (1.0 / 16.0) * 1.02;
}

float3 AcesRegionPassFast(float3 x) { return saturate((x * (2.301 * x + 0.046)) / (x * (2.442 * x + 0.601) + 0.147)); }
float3 HableRegionPassFast(float3 x) {
    const float A = 0.128, B = 0.532, C = 0.086, D = 0.217, E = 0.015, F = 0.281;
    return ((x * (A * x + C * B) + D * E) / (x * (A * x + B) + D * F)) - E / F;
}
float3 TonemapRegionPassFast(float3 hdr, float exposure, Texture3D lut, SamplerState s) {
    float3 c = hdr * exposure;
    c = lerp(AcesRegionPassFast(c), HableRegionPassFast(c) / HableRegionPassFast(float3(10.17, 11.16, 10.61)), 0.00);
    c = pow(c, 1.0 / 2.2);
    return lut.Sample(s, c * (31.0 / 32.0) + 0.5 / 32.0).rgb;
}

static const float2 kPoisson89A9[16] = {
    float2(-0.74407, 0.36669), float2(0.02521, 0.77052), float2(-0.28534, 0.39653),
    float2(-0.89529, 0.10751), float2(-0.30831, -0.82202), float2(0.06862, -0.78785),
    float2(0.72143, -0.39708), float2(-0.39582, 0.10673), float2(0.44316, 0.82669),
    float2(0.41449, 0.17388), float2(0.92609, 0.03076), float2(-0.18072, -0.49144),
    float2(-0.23885, -0.35767), float2(0.01761, 0.36160), float2(-0.17065, 0.03542),
    float2(-0.73595, -0.55369)
};

static const float3 kSsaoKernelIslandPass[32] = {
    float3(0.06450, 0.03721, 0.06675),
    float3(-0.08844, -0.02815, 0.03953),
    float3(-0.03958, -0.06305, 0.07192),
    float3(-0.08590, 0.05030, 0.04165),
    float3(0.05368, 0.05169, 0.08636),
    float3(-0.06749, 0.01859, 0.09989),
    float3(-0.06690, 0.10213, 0.04923),
    float3(-0.09648, 0.02399, 0.10288),
    float3(-0.06085, -0.01269, 0.14336),
    float3(0.03783, 0.11384, 0.12213),
    float3(0.11415, -0.06429, 0.13468),
    float3(0.08469, 0.13141, 0.13468),
    float3(0.10663, 0.16432, 0.11384),
    float3(0.17966, -0.02311, 0.17017),
    float3(-0.18605, -0.10613, 0.16808),
    float3(-0.10154, -0.16435, 0.22658),
    float3(0.07405, 0.28450, 0.13856),
    float3(0.29786, -0.03599, 0.18789),
    float3(-0.30068, -0.19720, 0.13694),
    float3(0.16862, -0.17068, 0.34141),
    float3(0.40628, -0.14266, 0.13600),
    float3(0.02133, 0.48354, 0.05900),
    float3(-0.19022, 0.48557, 0.06382),
    float3(0.15314, 0.35786, 0.40944),
    float3(-0.06170, -0.09841, 0.59502),
    float3(-0.53849, -0.30087, 0.20276),
    float3(-0.32442, 0.23409, 0.56726),
    float3(-0.25014, -0.34339, 0.60678),
    float3(-0.28262, 0.69140, 0.25439),
    float3(0.60563, -0.49829, 0.29851),
    float3(-0.72646, 0.23650, 0.45852),
    float3(-0.87183, -0.35157, 0.09291)
};
float SsaoIslandPass(float2 uv, float3 viewPos, float3 viewNrm, float2 noiseScale) {
    float3 rv = gNoise.Sample(gPointWrap, uv * noiseScale).xyz * 2.0 - 1.0;
    float3 t = normalize(rv - viewNrm * dot(rv, viewNrm));
    float3x3 tbn = float3x3(t, cross(viewNrm, t), viewNrm);
    float occ = 0.0;
    [unroll]
    for (int i = 0; i < 32; ++i) {
        float3 sp = viewPos + mul(kSsaoKernelIslandPass[i], tbn) * 0.75;
        float4 pp = mul(gProj, float4(sp, 1.0));
        float2 suv = pp.xy / pp.w * float2(0.5, -0.5) + 0.5;
        float d = gLinearDepth.SampleLevel(gPointClamp, suv, 0);
        occ += (d <= sp.z - 0.02 ? 1.0 : 0.0) * smoothstep(0.0, 1.0, 1.0 / abs(viewPos.z - d));
    }
    return 1.0 - occ / 32.0;
}

static const float2 kPoissonEF4F[16] = {
    float2(0.55237, 0.00395), float2(0.53882, -0.73984), float2(0.27473, -0.77179),
    float2(0.49233, -0.16902), float2(-0.38430, -0.17867), float2(-0.03367, -0.68980),
    float2(-0.31865, -0.14164), float2(-0.06017, 0.20210), float2(-0.36127, -0.26032),
    float2(-0.72119, 0.49541), float2(-0.94236, 0.07555), float2(0.86920, -0.14857),
    float2(0.28779, -0.39848), float2(-0.02705, 0.22270), float2(0.48553, -0.77366),
    float2(-0.00933, 0.17116)
};

