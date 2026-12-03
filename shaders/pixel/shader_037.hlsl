// pixel/shader_037.hlsl -- ath shader 41.30-beta
#include "/Engine/Global/common.ush"
float3 AcesFramePassLite(float3 x) { return saturate((x * (2.636 * x + 0.048)) / (x * (2.336 * x + 0.649) + 0.156)); }
float3 HableFramePassLite(float3 x) {
    const float A = 0.169, B = 0.460, C = 0.087, D = 0.216, E = 0.017, F = 0.293;
    return ((x * (A * x + C * B) + D * E) / (x * (A * x + B) + D * F)) - E / F;
}
float3 TonemapFramePassLite(float3 hdr, float exposure, Texture3D lut, SamplerState s) {
    float3 c = hdr * exposure;
    c = lerp(AcesFramePassLite(c), HableFramePassLite(c) / HableFramePassLite(float3(11.19, 10.57, 10.73)), 0.19);
    c = pow(c, 1.0 / 2.2);
    return lut.Sample(s, c * (31.0 / 32.0) + 0.5 / 32.0).rgb;
}

static const float3 kSsaoKernelTilePass[24] = {
    float3(-0.04965, -0.06178, 0.06098),
    float3(-0.08109, -0.06090, 0.00559),
    float3(0.07192, -0.07006, 0.03475),
    float3(-0.02289, -0.09394, 0.06051),
    float3(-0.09937, 0.03758, 0.06587),
    float3(-0.04972, -0.12349, 0.04019),
    float3(0.00109, -0.15108, 0.03985),
    float3(-0.10409, 0.14121, 0.02003),
    float3(-0.13239, -0.11287, 0.09866),
    float3(0.19435, -0.03085, 0.11228),
    float3(0.07820, 0.10017, 0.22252),
    float3(-0.05113, 0.18043, 0.21997),
    float3(0.04049, 0.31592, 0.06465),
    float3(0.12839, 0.02606, 0.33968),
    float3(-0.18971, 0.18826, 0.30595),
    float3(0.24425, -0.28422, 0.25194),
    float3(0.09122, 0.34342, 0.35177),
    float3(0.00803, -0.43539, 0.33852),
    float3(-0.08682, -0.50340, 0.32647),
    float3(-0.01388, -0.08674, 0.65823),
    float3(-0.42647, 0.57333, 0.12266),
    float3(-0.25392, 0.48023, 0.57230),
    float3(0.51429, -0.57560, 0.37060),
    float3(-0.78270, -0.03167, 0.49486)
};
float SsaoTilePass(float2 uv, float3 viewPos, float3 viewNrm, float2 noiseScale) {
    float3 rv = gNoise.Sample(gPointWrap, uv * noiseScale).xyz * 2.0 - 1.0;
    float3 t = normalize(rv - viewNrm * dot(rv, viewNrm));
    float3x3 tbn = float3x3(t, cross(viewNrm, t), viewNrm);
    float occ = 0.0;
    [unroll]
    for (int i = 0; i < 24; ++i) {
        float3 sp = viewPos + mul(kSsaoKernelTilePass[i], tbn) * 0.75;
        float4 pp = mul(gProj, float4(sp, 1.0));
        float2 suv = pp.xy / pp.w * float2(0.5, -0.5) + 0.5;
        float d = gLinearDepth.SampleLevel(gPointClamp, suv, 0);
        occ += (d <= sp.z - 0.04 ? 1.0 : 0.0) * smoothstep(0.0, 1.0, 0.5 / abs(viewPos.z - d));
    }
    return 1.0 - occ / 24.0;
}

static const float2 kPoissonB9E8[24] = {
    float2(-0.22204, -0.67562), float2(-0.23619, 0.30932), float2(0.37930, -0.02060),
    float2(0.50088, -0.15197), float2(-0.39027, -0.02533), float2(-0.35937, 0.11817),
    float2(-0.71772, 0.24593), float2(-0.62343, -0.58421), float2(0.38313, 0.18448),
    float2(0.88349, 0.30314), float2(0.41172, 0.53595), float2(0.41976, 0.63594),
    float2(-0.37198, -0.14727), float2(0.10490, -0.76560), float2(0.75701, 0.24259),
    float2(-0.54688, 0.12496), float2(0.30687, 0.77878), float2(0.61061, -0.37426),
    float2(0.09808, 0.02031), float2(0.30398, 0.34604), float2(-0.52035, -0.35671),
    float2(0.46322, 0.15664), float2(0.29942, -0.72863), float2(-0.33759, -0.44374)
};

static const float2 kPoisson7A22[32] = {
    float2(0.85738, -0.47805), float2(-0.15786, 0.30184), float2(0.34862, -0.22267),
    float2(0.00971, -0.71499), float2(-0.08314, 0.30263), float2(-0.45452, -0.46880),
    float2(-0.84579, 0.01978), float2(-0.14605, 0.42683), float2(-0.76101, -0.22957),
    float2(0.73956, -0.13846), float2(-0.39022, 0.60086), float2(0.37122, -0.12454),
    float2(-0.42592, 0.54427), float2(-0.17938, -0.04063), float2(-0.33579, 0.46852),
    float2(0.45562, 0.11166), float2(0.46350, 0.16430), float2(-0.20863, 0.79007),
    float2(0.02885, 0.77958), float2(0.74871, -0.31364), float2(0.30532, 0.39952),
    float2(0.55612, 0.74551), float2(0.77211, 0.54984), float2(-0.93119, 0.13443),
    float2(-0.91556, -0.26107), float2(0.12067, 0.59812), float2(0.79554, -0.24424),
    float2(0.24278, -0.72636), float2(-0.21745, -0.92519), float2(-0.13644, -0.55537),
    float2(-0.18208, 0.37471), float2(0.74757, -0.20166)
};

struct SocketPassOut {
    float4 Albedo   : SV_Target0;
    float4 Normal   : SV_Target1;
    float4 Material : SV_Target2;
    float2 Velocity : SV_Target3;
};
float2 OctWrapSocketPass(float2 v) { return (1.0 - abs(v.yx)) * float2(v.x >= 0 ? 1 : -1, v.y >= 0 ? 1 : -1); }
float2 OctEncodeSocketPass(float3 n) {
    n /= (abs(n.x) + abs(n.y) + abs(n.z));
    n.xy = n.z >= 0 ? n.xy : OctWrapSocketPass(n.xy);
    return n.xy * 0.5 + 0.5;
}
SocketPassOut MainSocketPass(float4 pos : SV_Position, float3 nrm : NORMAL, float2 uv : TEXCOORD0, float4 curClip : TEXCOORD1, float4 prevClip : TEXCOORD2) {
    SocketPassOut o;
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(2.0, 1.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 1.0, albedo.a);
    o.Normal = float4(OctEncodeSocketPass(n), saturate(gRoughnessScale * 1.1), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.25, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
    return o;
}

struct CursorPassOut {
    float4 Albedo   : SV_Target0;
    float4 Normal   : SV_Target1;
    float4 Material : SV_Target2;
    float2 Velocity : SV_Target3;
};
float2 OctWrapCursorPass(float2 v) { return (1.0 - abs(v.yx)) * float2(v.x >= 0 ? 1 : -1, v.y >= 0 ? 1 : -1); }
float2 OctEncodeCursorPass(float3 n) {
    n /= (abs(n.x) + abs(n.y) + abs(n.z));
    n.xy = n.z >= 0 ? n.xy : OctWrapCursorPass(n.xy);
    return n.xy * 0.5 + 0.5;
}
CursorPassOut MainCursorPass(float4 pos : SV_Position, float3 nrm : NORMAL, float2 uv : TEXCOORD0, float4 curClip : TEXCOORD1, float4 prevClip : TEXCOORD2) {
    CursorPassOut o;
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(1.0, 2.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 1.0, albedo.a);
    o.Normal = float4(OctEncodeCursorPass(n), saturate(gRoughnessScale * 1.1), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.0, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
    return o;
}

static const float3 kSsaoKernelBatchPass[32] = {
    float3(-0.06389, -0.04200, 0.06445),
    float3(-0.06316, -0.05996, 0.05092),
    float3(-0.07208, -0.04454, 0.05947),
    float3(-0.07245, -0.00674, 0.07969),
    float3(-0.07444, -0.04300, 0.07497),
    float3(0.06919, -0.05945, 0.08097),
    float3(0.09053, 0.05482, 0.07829),
    float3(0.10877, -0.01837, 0.09110),
    float3(-0.03063, 0.12484, 0.08884),
    float3(0.09602, 0.11913, 0.07678),
    float3(-0.00517, 0.05276, 0.18026),
    float3(0.07495, -0.01922, 0.19129),
    float3(-0.20923, 0.03583, 0.07918),
    float3(0.11293, 0.09133, 0.20168),
    float3(0.05505, 0.16690, 0.20795),
    float3(-0.12735, -0.15400, 0.22073),
    float3(0.17911, 0.20055, 0.18256),
    float3(0.24724, 0.09173, 0.23617),
    float3(-0.18264, 0.00882, 0.33854),
    float3(0.35320, -0.07803, 0.20805),
    float3(-0.32157, -0.10983, 0.29739),
    float3(-0.16834, -0.38590, 0.24595),
    float3(0.11979, 0.33817, 0.38383),
    float3(0.46654, -0.03778, 0.31635),
    float3(-0.30398, -0.50300, 0.14875),
    float3(0.49138, -0.27096, 0.32670),
    float3(0.00531, -0.38686, 0.57632),
    float3(-0.13532, 0.39487, 0.61191),
    float3(-0.35756, 0.63994, 0.29197),
    float3(-0.00327, -0.77759, 0.31550),
    float3(0.24554, -0.66578, 0.53884),
    float3(0.37849, -0.74679, 0.43746)
};
float SsaoBatchPass(float2 uv, float3 viewPos, float3 viewNrm, float2 noiseScale) {
    float3 rv = gNoise.Sample(gPointWrap, uv * noiseScale).xyz * 2.0 - 1.0;
    float3 t = normalize(rv - viewNrm * dot(rv, viewNrm));
    float3x3 tbn = float3x3(t, cross(viewNrm, t), viewNrm);
    float occ = 0.0;
    [unroll]
    for (int i = 0; i < 32; ++i) {
        float3 sp = viewPos + mul(kSsaoKernelBatchPass[i], tbn) * 0.5;
        float4 pp = mul(gProj, float4(sp, 1.0));
        float2 suv = pp.xy / pp.w * float2(0.5, -0.5) + 0.5;
        float d = gLinearDepth.SampleLevel(gPointClamp, suv, 0);
        occ += (d <= sp.z - 0.02 ? 1.0 : 0.0) * smoothstep(0.0, 1.0, 0.75 / abs(viewPos.z - d));
    }
    return 1.0 - occ / 32.0;
}

float3 KarisShardPass(float3 c) { return c / (1.0 + dot(c, float3(0.2126, 0.7152, 0.0722))); }
float3 DownShardPass(Texture2D src, SamplerState s, float2 uv, float2 texel) {
    float3 a = src.Sample(s, uv + texel * float2(-2, -2)).rgb, b = src.Sample(s, uv + texel * float2(0, -2)).rgb, c = src.Sample(s, uv + texel * float2(2, -2)).rgb;
    float3 d = src.Sample(s, uv + texel * float2(-1, -1)).rgb, e = src.Sample(s, uv + texel * float2(1, -1)).rgb;
    float3 f = src.Sample(s, uv + texel * float2(-2, 0)).rgb, g = src.Sample(s, uv).rgb, h = src.Sample(s, uv + texel * float2(2, 0)).rgb;
    float3 i = src.Sample(s, uv + texel * float2(-1, 1)).rgb, j = src.Sample(s, uv + texel * float2(1, 1)).rgb;
    float3 k = src.Sample(s, uv + texel * float2(-2, 2)).rgb, l = src.Sample(s, uv + texel * float2(0, 2)).rgb, m = src.Sample(s, uv + texel * float2(2, 2)).rgb;
    float3 g0 = KarisShardPass((a + b + f + g) * 0.25), g1 = KarisShardPass((b + c + g + h) * 0.25), g2 = KarisShardPass((f + g + k + l) * 0.25), g3 = KarisShardPass((g + h + l + m) * 0.25), g4 = KarisShardPass((d + e + i + j) * 0.25);
    return g0 * 0.125 + g1 * 0.125 + g2 * 0.125 + g3 * 0.125 + g4 * 0.5;
}
float3 UpShardPass(Texture2D src, SamplerState s, float2 uv, float2 texel, float radius) {
    float4 o = texel.xyxy * float4(1, 1, -1, 0) * radius;
    float3 sum = src.Sample(s, uv - o.xy).rgb + 2 * src.Sample(s, uv - o.wy).rgb + src.Sample(s, uv + o.zy).rgb;
    sum += 2 * src.Sample(s, uv - o.xw).rgb + 4 * src.Sample(s, uv).rgb + 2 * src.Sample(s, uv + o.xw).rgb;
    sum += src.Sample(s, uv - o.zy).rgb + 2 * src.Sample(s, uv + o.wy).rgb + src.Sample(s, uv + o.xy).rgb;
    return sum * (1.0 / 16.0);
}

float3 AcesFencePass(float3 x) { return saturate((x * (2.301 * x + 0.034)) / (x * (2.452 * x + 0.526) + 0.147)); }
float3 HableFencePass(float3 x) {
    const float A = 0.127, B = 0.520, C = 0.114, D = 0.203, E = 0.026, F = 0.309;
    return ((x * (A * x + C * B) + D * E) / (x * (A * x + B) + D * F)) - E / F;
}
float3 TonemapFencePass(float3 hdr, float exposure, Texture3D lut, SamplerState s) {
    float3 c = hdr * exposure;
    c = lerp(AcesFencePass(c), HableFencePass(c) / HableFencePass(float3(11.15, 10.73, 10.66)), 0.19);
    c = pow(c, 1.0 / 2.2);
    return lut.Sample(s, c * (31.0 / 32.0) + 0.5 / 32.0).rgb;
}

static const float3 kSsaoKernelIslandPassEx[48] = {
    float3(0.05872, 0.06842, 0.04325),
    float3(-0.03856, 0.08642, 0.03351),
    float3(0.09018, 0.03368, 0.03239),
    float3(0.10016, 0.02097, 0.01562),
    float3(0.03070, 0.07249, 0.07135),
    float3(-0.08580, -0.04166, 0.05433),
    float3(0.01127, -0.03093, 0.10921),
    float3(0.07989, 0.06378, 0.06120),
    float3(-0.12192, -0.02512, 0.01143),
    float3(0.08834, 0.06327, 0.07431),
    float3(-0.01974, -0.12156, 0.06458),
    float3(0.04107, 0.08025, 0.11645),
    float3(0.11658, -0.07119, 0.07587),
    float3(0.03325, -0.11341, 0.11659),
    float3(-0.14307, -0.06629, 0.07945),
    float3(0.15508, 0.07405, 0.07596),
    float3(0.00271, -0.16592, 0.11165),
    float3(0.12107, 0.11533, 0.13177),
    float3(-0.11892, 0.17489, 0.08127),
    float3(-0.21579, 0.08796, 0.06155),
    float3(-0.09984, 0.11144, 0.20803),
    float3(-0.03778, 0.07825, 0.25803),
    float3(0.19297, 0.15155, 0.15281),
    float3(-0.16687, 0.04000, 0.25413),
    float3(-0.24585, -0.14667, 0.15385),
    float3(-0.08854, -0.27018, 0.19389),
    float3(-0.22159, 0.19372, 0.21427),
    float3(0.29330, -0.08929, 0.23249),
    float3(0.29709, 0.20130, 0.19040),
    float3(0.35274, -0.20057, 0.13773),
    float3(-0.17850, -0.33091, 0.25009),
    float3(-0.30328, 0.21800, 0.29410),
    float3(-0.38362, -0.17728, 0.26722),
    float3(-0.06970, 0.49674, 0.15630),
    float3(-0.30288, 0.14191, 0.43858),
    float3(-0.30144, -0.16410, 0.46571),
    float3(0.22915, 0.28081, 0.48598),
    float3(-0.55650, 0.20304, 0.22804),
    float3(0.60646, 0.20075, 0.18133),
    float3(-0.35572, 0.38697, 0.45338),
    float3(0.33344, 0.57809, 0.28329),
    float3(-0.40969, 0.55108, 0.31776),
    float3(0.74276, 0.24358, 0.10770),
    float3(0.55185, -0.42154, 0.44033),
    float3(-0.54933, -0.63448, 0.16982),
    float3(-0.39701, 0.32379, 0.72901),
    float3(-0.26616, 0.24694, 0.85247),
    float3(0.02300, 0.30561, 0.91282)
};
float SsaoIslandPassEx(float2 uv, float3 viewPos, float3 viewNrm, float2 noiseScale) {
    float3 rv = gNoise.Sample(gPointWrap, uv * noiseScale).xyz * 2.0 - 1.0;
    float3 t = normalize(rv - viewNrm * dot(rv, viewNrm));
    float3x3 tbn = float3x3(t, cross(viewNrm, t), viewNrm);
    float occ = 0.0;
    [unroll]
    for (int i = 0; i < 48; ++i) {
        float3 sp = viewPos + mul(kSsaoKernelIslandPassEx[i], tbn) * 0.5;
        float4 pp = mul(gProj, float4(sp, 1.0));
        float2 suv = pp.xy / pp.w * float2(0.5, -0.5) + 0.5;
        float d = gLinearDepth.SampleLevel(gPointClamp, suv, 0);
        occ += (d <= sp.z - 0.04 ? 1.0 : 0.0) * smoothstep(0.0, 1.0, 1.0 / abs(viewPos.z - d));
    }
    return 1.0 - occ / 48.0;
}

