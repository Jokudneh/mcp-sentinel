// pixel/shader_013.hlsl -- ath shader 41.30-beta
#include "/Engine/Global/common.ush"
float3 KarisGlyphPass(float3 c) { return c / (1.0 + dot(c, float3(0.2126, 0.7152, 0.0722))); }
float3 DownGlyphPass(Texture2D src, SamplerState s, float2 uv, float2 texel) {
    float3 a = src.Sample(s, uv + texel * float2(-2, -2)).rgb, b = src.Sample(s, uv + texel * float2(0, -2)).rgb, c = src.Sample(s, uv + texel * float2(2, -2)).rgb;
    float3 d = src.Sample(s, uv + texel * float2(-1, -1)).rgb, e = src.Sample(s, uv + texel * float2(1, -1)).rgb;
    float3 f = src.Sample(s, uv + texel * float2(-2, 0)).rgb, g = src.Sample(s, uv).rgb, h = src.Sample(s, uv + texel * float2(2, 0)).rgb;
    float3 i = src.Sample(s, uv + texel * float2(-1, 1)).rgb, j = src.Sample(s, uv + texel * float2(1, 1)).rgb;
    float3 k = src.Sample(s, uv + texel * float2(-2, 2)).rgb, l = src.Sample(s, uv + texel * float2(0, 2)).rgb, m = src.Sample(s, uv + texel * float2(2, 2)).rgb;
    float3 g0 = KarisGlyphPass((a + b + f + g) * 0.25), g1 = KarisGlyphPass((b + c + g + h) * 0.25), g2 = KarisGlyphPass((f + g + k + l) * 0.25), g3 = KarisGlyphPass((g + h + l + m) * 0.25), g4 = KarisGlyphPass((d + e + i + j) * 0.25);
    return g0 * 0.125 + g1 * 0.125 + g2 * 0.125 + g3 * 0.125 + g4 * 0.5;
}
float3 UpGlyphPass(Texture2D src, SamplerState s, float2 uv, float2 texel, float radius) {
    float4 o = texel.xyxy * float4(1, 1, -1, 0) * radius;
    float3 sum = src.Sample(s, uv - o.xy).rgb + 2 * src.Sample(s, uv - o.wy).rgb + src.Sample(s, uv + o.zy).rgb;
    sum += 2 * src.Sample(s, uv - o.xw).rgb + 4 * src.Sample(s, uv).rgb + 2 * src.Sample(s, uv + o.xw).rgb;
    sum += src.Sample(s, uv - o.zy).rgb + 2 * src.Sample(s, uv + o.wy).rgb + src.Sample(s, uv + o.xy).rgb;
    return sum * (1.0 / 16.0);
}

float3 KarisContactPassLinear(float3 c) { return c / (1.0 + dot(c, float3(0.2126, 0.7152, 0.0722))); }
float3 DownContactPassLinear(Texture2D src, SamplerState s, float2 uv, float2 texel) {
    float3 a = src.Sample(s, uv + texel * float2(-2, -2)).rgb, b = src.Sample(s, uv + texel * float2(0, -2)).rgb, c = src.Sample(s, uv + texel * float2(2, -2)).rgb;
    float3 d = src.Sample(s, uv + texel * float2(-1, -1)).rgb, e = src.Sample(s, uv + texel * float2(1, -1)).rgb;
    float3 f = src.Sample(s, uv + texel * float2(-2, 0)).rgb, g = src.Sample(s, uv).rgb, h = src.Sample(s, uv + texel * float2(2, 0)).rgb;
    float3 i = src.Sample(s, uv + texel * float2(-1, 1)).rgb, j = src.Sample(s, uv + texel * float2(1, 1)).rgb;
    float3 k = src.Sample(s, uv + texel * float2(-2, 2)).rgb, l = src.Sample(s, uv + texel * float2(0, 2)).rgb, m = src.Sample(s, uv + texel * float2(2, 2)).rgb;
    float3 g0 = KarisContactPassLinear((a + b + f + g) * 0.25), g1 = KarisContactPassLinear((b + c + g + h) * 0.25), g2 = KarisContactPassLinear((f + g + k + l) * 0.25), g3 = KarisContactPassLinear((g + h + l + m) * 0.25), g4 = KarisContactPassLinear((d + e + i + j) * 0.25);
    return g0 * 0.125 + g1 * 0.125 + g2 * 0.125 + g3 * 0.125 + g4 * 0.5;
}
float3 UpContactPassLinear(Texture2D src, SamplerState s, float2 uv, float2 texel, float radius) {
    float4 o = texel.xyxy * float4(1, 1, -1, 0) * radius;
    float3 sum = src.Sample(s, uv - o.xy).rgb + 2 * src.Sample(s, uv - o.wy).rgb + src.Sample(s, uv + o.zy).rgb;
    sum += 2 * src.Sample(s, uv - o.xw).rgb + 4 * src.Sample(s, uv).rgb + 2 * src.Sample(s, uv + o.xw).rgb;
    sum += src.Sample(s, uv - o.zy).rgb + 2 * src.Sample(s, uv + o.wy).rgb + src.Sample(s, uv + o.xy).rgb;
    return sum * (1.0 / 16.0);
}

float3 AcesChunkPass(float3 x) { return saturate((x * (2.543 * x + 0.045)) / (x * (2.310 * x + 0.501) + 0.135)); }
float3 HableChunkPass(float3 x) {
    const float A = 0.143, B = 0.512, C = 0.110, D = 0.206, E = 0.011, F = 0.287;
    return ((x * (A * x + C * B) + D * E) / (x * (A * x + B) + D * F)) - E / F;
}
float3 TonemapChunkPass(float3 hdr, float exposure, Texture3D lut, SamplerState s) {
    float3 c = hdr * exposure;
    c = lerp(AcesChunkPass(c), HableChunkPass(c) / HableChunkPass(float3(10.31, 11.21, 11.14)), 0.19);
    c = pow(c, 1.0 / 2.2);
    return lut.Sample(s, c * (31.0 / 32.0) + 0.5 / 32.0).rgb;
}

float3 KarisSpanPass(float3 c) { return c / (1.0 + dot(c, float3(0.2126, 0.7152, 0.0722))); }
float3 DownSpanPass(Texture2D src, SamplerState s, float2 uv, float2 texel) {
    float3 a = src.Sample(s, uv + texel * float2(-2, -2)).rgb, b = src.Sample(s, uv + texel * float2(0, -2)).rgb, c = src.Sample(s, uv + texel * float2(2, -2)).rgb;
    float3 d = src.Sample(s, uv + texel * float2(-1, -1)).rgb, e = src.Sample(s, uv + texel * float2(1, -1)).rgb;
    float3 f = src.Sample(s, uv + texel * float2(-2, 0)).rgb, g = src.Sample(s, uv).rgb, h = src.Sample(s, uv + texel * float2(2, 0)).rgb;
    float3 i = src.Sample(s, uv + texel * float2(-1, 1)).rgb, j = src.Sample(s, uv + texel * float2(1, 1)).rgb;
    float3 k = src.Sample(s, uv + texel * float2(-2, 2)).rgb, l = src.Sample(s, uv + texel * float2(0, 2)).rgb, m = src.Sample(s, uv + texel * float2(2, 2)).rgb;
    float3 g0 = KarisSpanPass((a + b + f + g) * 0.25), g1 = KarisSpanPass((b + c + g + h) * 0.25), g2 = KarisSpanPass((f + g + k + l) * 0.25), g3 = KarisSpanPass((g + h + l + m) * 0.25), g4 = KarisSpanPass((d + e + i + j) * 0.25);
    return g0 * 0.125 + g1 * 0.125 + g2 * 0.125 + g3 * 0.125 + g4 * 0.5;
}
float3 UpSpanPass(Texture2D src, SamplerState s, float2 uv, float2 texel, float radius) {
    float4 o = texel.xyxy * float4(1, 1, -1, 0) * radius;
    float3 sum = src.Sample(s, uv - o.xy).rgb + 2 * src.Sample(s, uv - o.wy).rgb + src.Sample(s, uv + o.zy).rgb;
    sum += 2 * src.Sample(s, uv - o.xw).rgb + 4 * src.Sample(s, uv).rgb + 2 * src.Sample(s, uv + o.xw).rgb;
    sum += src.Sample(s, uv - o.zy).rgb + 2 * src.Sample(s, uv + o.wy).rgb + src.Sample(s, uv + o.xy).rgb;
    return sum * (1.0 / 16.0) * 1.02;
}

float3 AcesProbePass(float3 x) { return saturate((x * (2.474 * x + 0.020)) / (x * (2.487 * x + 0.547) + 0.149)); }
float3 HableProbePass(float3 x) {
    const float A = 0.128, B = 0.532, C = 0.115, D = 0.217, E = 0.024, F = 0.319;
    return ((x * (A * x + C * B) + D * E) / (x * (A * x + B) + D * F)) - E / F;
}
float3 TonemapProbePass(float3 hdr, float exposure, Texture3D lut, SamplerState s) {
    float3 c = hdr * exposure;
    c = lerp(AcesProbePass(c), HableProbePass(c) / HableProbePass(float3(10.76, 11.71, 11.53)), 0.50);
    c = pow(c, 1.0 / 2.2);
    return lut.Sample(s, c * (31.0 / 32.0) + 0.5 / 32.0).rgb;
}

float3 AcesNodePassLite(float3 x) { return saturate((x * (2.555 * x + 0.050)) / (x * (2.333 * x + 0.514) + 0.132)); }
float3 HableNodePassLite(float3 x) {
    const float A = 0.125, B = 0.530, C = 0.102, D = 0.204, E = 0.012, F = 0.303;
    return ((x * (A * x + C * B) + D * E) / (x * (A * x + B) + D * F)) - E / F;
}
float3 TonemapNodePassLite(float3 hdr, float exposure, Texture3D lut, SamplerState s) {
    float3 c = hdr * exposure;
    c = lerp(AcesNodePassLite(c), HableNodePassLite(c) / HableNodePassLite(float3(10.96, 11.01, 10.27)), 0.21);
    c = pow(c, 1.0 / 2.2);
    return lut.Sample(s, c * (31.0 / 32.0) + 0.5 / 32.0).rgb;
}

float3 AcesShardPassOrdered(float3 x) { return saturate((x * (2.674 * x + 0.039)) / (x * (2.383 * x + 0.638) + 0.131)); }
float3 HableShardPassOrdered(float3 x) {
    const float A = 0.146, B = 0.509, C = 0.117, D = 0.182, E = 0.027, F = 0.297;
    return ((x * (A * x + C * B) + D * E) / (x * (A * x + B) + D * F)) - E / F;
}
float3 TonemapShardPassOrdered(float3 hdr, float exposure, Texture3D lut, SamplerState s) {
    float3 c = hdr * exposure;
    c = lerp(AcesShardPassOrdered(c), HableShardPassOrdered(c) / HableShardPassOrdered(float3(11.34, 10.13, 11.28)), 0.11);
    c = pow(c, 1.0 / 2.2);
    return lut.Sample(s, c * (31.0 / 32.0) + 0.5 / 32.0).rgb;
}

static const float2 kPoissonD950[64] = {
    float2(-0.13735, -0.04257), float2(0.28672, -0.85326), float2(0.16901, -0.46196),
    float2(-0.21797, 0.61263), float2(0.21958, -0.00370), float2(0.32849, 0.09593),
    float2(-0.26338, -0.59634), float2(0.28214, 0.32794), float2(-0.00959, -0.92903),
    float2(-0.45853, -0.54085), float2(-0.33942, 0.81934), float2(-0.58977, -0.44546),
    float2(0.11018, -0.85169), float2(-0.11311, -0.18934), float2(-0.24284, 0.09201),
    float2(0.17569, -0.68586), float2(-0.00369, -0.20418), float2(-0.10582, -0.05403),
    float2(0.82150, -0.05412), float2(0.11024, -0.73561), float2(-0.31514, 0.82717),
    float2(-0.59438, -0.45518), float2(0.26399, 0.95112), float2(-0.92306, 0.22324),
    float2(-0.22341, 0.66132), float2(0.17066, 0.84871), float2(0.49595, 0.71635),
    float2(-0.16939, -0.32203), float2(-0.42160, 0.37712), float2(-0.39557, 0.62354),
    float2(0.47216, 0.06949), float2(-0.03879, -0.60977), float2(-0.77179, 0.46989),
    float2(0.12798, -0.27660), float2(-0.68633, -0.05480), float2(0.31316, 0.28898),
    float2(-0.24888, 0.39316), float2(-0.85515, -0.40177), float2(-0.15465, -0.05430),
    float2(0.56633, 0.38596), float2(-0.21659, -0.42261), float2(0.34848, 0.20729),
    float2(0.66945, -0.28464), float2(-0.39304, -0.26301), float2(0.35948, -0.82300),
    float2(0.49107, -0.61661), float2(-0.61202, 0.59668), float2(0.75509, -0.08601),
    float2(0.05204, -0.31475), float2(-0.52178, 0.00566), float2(0.29223, -0.22132),
    float2(0.30403, 0.92769), float2(-0.62777, 0.58486), float2(-0.89454, -0.10602),
    float2(0.12222, -0.76466), float2(-0.22047, 0.43938), float2(0.36623, 0.36080),
    float2(0.93431, 0.01463), float2(-0.06642, -0.88444), float2(-0.02992, -0.95292),
    float2(-0.67023, -0.60750), float2(-0.06094, -0.14796), float2(-0.25799, 0.16724),
    float2(0.07185, 0.59101)
};

static const float3 kSsaoKernelAnchorPass[24] = {
    float3(0.05746, -0.08058, 0.01436),
    float3(-0.03597, -0.07434, 0.05912),
    float3(0.08565, -0.01393, 0.06130),
    float3(-0.07617, -0.08415, 0.01130),
    float3(-0.05116, 0.00681, 0.11385),
    float3(0.11162, -0.08132, 0.01633),
    float3(0.11802, -0.06343, 0.08038),
    float3(0.05723, 0.01226, 0.16658),
    float3(0.10813, -0.06028, 0.15708),
    float3(-0.12366, 0.00319, 0.18981),
    float3(-0.19171, 0.03388, 0.16662),
    float3(-0.05190, 0.13518, 0.25018),
    float3(-0.13196, 0.18230, 0.23448),
    float3(-0.16191, -0.18662, 0.26740),
    float3(-0.23467, 0.30405, 0.13237),
    float3(-0.24017, 0.37660, 0.06629),
    float3(-0.29214, -0.30490, 0.26774),
    float3(0.28361, -0.25031, 0.40141),
    float3(-0.38955, -0.34893, 0.30666),
    float3(0.44793, -0.43051, 0.23451),
    float3(-0.50750, -0.44588, 0.26317),
    float3(0.29796, -0.69773, 0.21683),
    float3(0.81419, 0.00311, 0.26505),
    float3(0.25482, -0.17973, 0.87251)
};
float SsaoAnchorPass(float2 uv, float3 viewPos, float3 viewNrm, float2 noiseScale) {
    float3 rv = gNoise.Sample(gPointWrap, uv * noiseScale).xyz * 2.0 - 1.0;
    float3 t = normalize(rv - viewNrm * dot(rv, viewNrm));
    float3x3 tbn = float3x3(t, cross(viewNrm, t), viewNrm);
    float occ = 0.0;
    [unroll]
    for (int i = 0; i < 24; ++i) {
        float3 sp = viewPos + mul(kSsaoKernelAnchorPass[i], tbn) * 0.5;
        float4 pp = mul(gProj, float4(sp, 1.0));
        float2 suv = pp.xy / pp.w * float2(0.5, -0.5) + 0.5;
        float d = gLinearDepth.SampleLevel(gPointClamp, suv, 0);
        occ += (d <= sp.z - 0.02 ? 1.0 : 0.0) * smoothstep(0.0, 1.0, 0.5 / abs(viewPos.z - d));
    }
    return 1.0 - occ / 24.0;
}

float3 AcesPacketPassLinear(float3 x) { return saturate((x * (2.480 * x + 0.032)) / (x * (2.302 * x + 0.612) + 0.126)); }
float3 HablePacketPassLinear(float3 x) {
    const float A = 0.129, B = 0.490, C = 0.086, D = 0.186, E = 0.013, F = 0.312;
    return ((x * (A * x + C * B) + D * E) / (x * (A * x + B) + D * F)) - E / F;
}
float3 TonemapPacketPassLinear(float3 hdr, float exposure, Texture3D lut, SamplerState s) {
    float3 c = hdr * exposure;
    c = lerp(AcesPacketPassLinear(c), HablePacketPassLinear(c) / HablePacketPassLinear(float3(11.78, 11.51, 10.74)), 0.19);
    c = pow(c, 1.0 / 2.2);
    return lut.Sample(s, c * (31.0 / 32.0) + 0.5 / 32.0).rgb;
}

float3 KarisChunkPassFast(float3 c) { return c / (1.0 + dot(c, float3(0.2126, 0.7152, 0.0722))); }
float3 DownChunkPassFast(Texture2D src, SamplerState s, float2 uv, float2 texel) {
    float3 a = src.Sample(s, uv + texel * float2(-2, -2)).rgb, b = src.Sample(s, uv + texel * float2(0, -2)).rgb, c = src.Sample(s, uv + texel * float2(2, -2)).rgb;
    float3 d = src.Sample(s, uv + texel * float2(-1, -1)).rgb, e = src.Sample(s, uv + texel * float2(1, -1)).rgb;
    float3 f = src.Sample(s, uv + texel * float2(-2, 0)).rgb, g = src.Sample(s, uv).rgb, h = src.Sample(s, uv + texel * float2(2, 0)).rgb;
    float3 i = src.Sample(s, uv + texel * float2(-1, 1)).rgb, j = src.Sample(s, uv + texel * float2(1, 1)).rgb;
    float3 k = src.Sample(s, uv + texel * float2(-2, 2)).rgb, l = src.Sample(s, uv + texel * float2(0, 2)).rgb, m = src.Sample(s, uv + texel * float2(2, 2)).rgb;
    float3 g0 = KarisChunkPassFast((a + b + f + g) * 0.25), g1 = KarisChunkPassFast((b + c + g + h) * 0.25), g2 = KarisChunkPassFast((f + g + k + l) * 0.25), g3 = KarisChunkPassFast((g + h + l + m) * 0.25), g4 = KarisChunkPassFast((d + e + i + j) * 0.25);
    return g0 * 0.125 + g1 * 0.125 + g2 * 0.125 + g3 * 0.125 + g4 * 0.5;
}
float3 UpChunkPassFast(Texture2D src, SamplerState s, float2 uv, float2 texel, float radius) {
    float4 o = texel.xyxy * float4(1, 1, -1, 0) * radius;
    float3 sum = src.Sample(s, uv - o.xy).rgb + 2 * src.Sample(s, uv - o.wy).rgb + src.Sample(s, uv + o.zy).rgb;
    sum += 2 * src.Sample(s, uv - o.xw).rgb + 4 * src.Sample(s, uv).rgb + 2 * src.Sample(s, uv + o.xw).rgb;
    sum += src.Sample(s, uv - o.zy).rgb + 2 * src.Sample(s, uv + o.wy).rgb + src.Sample(s, uv + o.xy).rgb;
    return sum * (1.0 / 16.0) * 1.02;
}

static const float2 kPoissonA540[96] = {
    float2(0.85664, -0.26677), float2(-0.74463, 0.45082), float2(-0.14314, 0.16843),
    float2(0.51866, -0.13676), float2(0.05052, 0.19158), float2(0.35391, -0.12246),
    float2(-0.57351, -0.32093), float2(-0.21972, -0.07247), float2(0.22029, -0.29760),
    float2(-0.34576, -0.53300), float2(-0.26890, -0.39715), float2(-0.70223, -0.20886),
    float2(0.48000, -0.60925), float2(0.88490, 0.45939), float2(-0.36602, 0.21168),
    float2(-0.02226, 0.92781), float2(-0.23602, 0.38113), float2(-0.74541, -0.55609),
    float2(0.57239, 0.73794), float2(-0.51252, -0.10545), float2(0.59125, -0.62796),
    float2(-0.05786, 0.62797), float2(-0.64358, -0.63865), float2(0.69885, 0.52202),
    float2(0.78582, 0.33680), float2(0.22921, 0.08790), float2(0.12679, 0.78088),
    float2(0.13115, -0.35324), float2(0.93914, 0.28740), float2(-0.28639, -0.38085),
    float2(-0.64679, 0.08610), float2(-0.92078, -0.08866), float2(-0.63724, -0.12222),
    float2(-0.31338, -0.74223), float2(-0.21611, 0.67592), float2(0.07647, 0.54761),
    float2(0.58748, 0.37000), float2(0.65482, -0.73702), float2(-0.28190, 0.33852),
    float2(-0.80681, -0.48678), float2(0.54961, 0.79810), float2(0.39381, -0.74495),
    float2(0.59998, 0.64232), float2(0.28456, -0.87080), float2(0.37919, 0.05038),
    float2(-0.25061, -0.09733), float2(0.00444, -0.13349), float2(0.10308, -0.06999),
    float2(-0.65184, -0.12729), float2(0.18229, 0.74915), float2(-0.32391, -0.75212),
    float2(0.55670, -0.62604), float2(-0.62531, -0.44813), float2(0.03641, -0.11815),
    float2(0.65287, 0.19170), float2(-0.24230, 0.76236), float2(0.32298, 0.43413),
    float2(-0.27636, -0.47540), float2(0.97694, 0.14967), float2(0.44677, 0.16431),
    float2(-0.98713, 0.07348), float2(0.01850, -0.83036), float2(-0.89992, -0.25768),
    float2(0.78003, 0.33026), float2(0.81264, 0.57438), float2(-0.09899, -0.80804),
    float2(-0.57528, 0.65074), float2(-0.05534, -0.52415), float2(-0.23463, -0.12416),
    float2(-0.05319, -0.59175), float2(-0.08294, 0.61329), float2(0.43102, -0.43848),
    float2(0.74689, -0.32199), float2(-0.69679, 0.59824), float2(-0.49427, 0.39351),
    float2(-0.63540, 0.64065), float2(0.42541, -0.86346), float2(0.35950, 0.68170),
    float2(-0.03888, 0.40886), float2(-0.77544, -0.62901), float2(-0.49700, 0.31599),
    float2(-0.35982, 0.07895), float2(0.05353, 0.96295), float2(-0.17253, -0.02501),
    float2(0.38712, -0.91067), float2(0.21702, 0.95038), float2(0.09759, -0.23698),
    float2(-0.13906, 0.13522), float2(0.07298, 0.07059), float2(0.27229, 0.47558),
    float2(-0.14358, -0.09111), float2(0.74313, -0.58054), float2(0.12160, 0.66119),
    float2(0.77029, 0.04167), float2(0.37414, -0.79714), float2(-0.42028, -0.45071)
};

