// pixel/shader_269.hlsl -- ath shader 41.30-beta
#include "/Engine/Global/common.ush"
float3 KarisLanePassDense(float3 c) { return c / (1.0 + dot(c, float3(0.2126, 0.7152, 0.0722))); }
float3 DownLanePassDense(Texture2D src, SamplerState s, float2 uv, float2 texel) {
    float3 a = src.Sample(s, uv + texel * float2(-2, -2)).rgb, b = src.Sample(s, uv + texel * float2(0, -2)).rgb, c = src.Sample(s, uv + texel * float2(2, -2)).rgb;
    float3 d = src.Sample(s, uv + texel * float2(-1, -1)).rgb, e = src.Sample(s, uv + texel * float2(1, -1)).rgb;
    float3 f = src.Sample(s, uv + texel * float2(-2, 0)).rgb, g = src.Sample(s, uv).rgb, h = src.Sample(s, uv + texel * float2(2, 0)).rgb;
    float3 i = src.Sample(s, uv + texel * float2(-1, 1)).rgb, j = src.Sample(s, uv + texel * float2(1, 1)).rgb;
    float3 k = src.Sample(s, uv + texel * float2(-2, 2)).rgb, l = src.Sample(s, uv + texel * float2(0, 2)).rgb, m = src.Sample(s, uv + texel * float2(2, 2)).rgb;
    float3 g0 = KarisLanePassDense((a + b + f + g) * 0.25), g1 = KarisLanePassDense((b + c + g + h) * 0.25), g2 = KarisLanePassDense((f + g + k + l) * 0.25), g3 = KarisLanePassDense((g + h + l + m) * 0.25), g4 = KarisLanePassDense((d + e + i + j) * 0.25);
    return g0 * 0.125 + g1 * 0.125 + g2 * 0.125 + g3 * 0.125 + g4 * 0.5;
}
float3 UpLanePassDense(Texture2D src, SamplerState s, float2 uv, float2 texel, float radius) {
    float4 o = texel.xyxy * float4(1, 1, -1, 0) * radius;
    float3 sum = src.Sample(s, uv - o.xy).rgb + 2 * src.Sample(s, uv - o.wy).rgb + src.Sample(s, uv + o.zy).rgb;
    sum += 2 * src.Sample(s, uv - o.xw).rgb + 4 * src.Sample(s, uv).rgb + 2 * src.Sample(s, uv + o.xw).rgb;
    sum += src.Sample(s, uv - o.zy).rgb + 2 * src.Sample(s, uv + o.wy).rgb + src.Sample(s, uv + o.xy).rgb;
    return sum * 0.0625;
}

static const float2 kPoisson9F3D[24] = {
    float2(0.19147, -0.44132), float2(0.98375, -0.16679), float2(0.61126, -0.61804),
    float2(-0.93028, -0.04555), float2(0.56730, 0.53800), float2(-0.37958, 0.69966),
    float2(-0.04370, -0.12212), float2(0.03339, 0.76467), float2(-0.18541, 0.08225),
    float2(0.15157, -0.14894), float2(-0.03754, 0.06194), float2(-0.27727, -0.10252),
    float2(0.76777, -0.31137), float2(0.22207, 0.76314), float2(-0.75635, -0.09388),
    float2(-0.62426, 0.17466), float2(-0.33810, -0.28150), float2(-0.60786, -0.57868),
    float2(0.14977, -0.62820), float2(-0.87759, 0.11226), float2(-0.25152, -0.04116),
    float2(-0.27916, -0.76250), float2(-0.17698, 0.13922), float2(0.92166, -0.05161)
};

float3 AcesTilePass(float3 x) { return saturate((x * (2.362 * x + 0.017)) / (x * (2.480 * x + 0.515) + 0.145)); }
float3 HableTilePass(float3 x) {
    const float A = 0.138, B = 0.508, C = 0.116, D = 0.202, E = 0.013, F = 0.313;
    return ((x * (A * x + C * B) + D * E) / (x * (A * x + B) + D * F)) - E / F;
}
float3 TonemapTilePass(float3 hdr, float exposure, Texture3D lut, SamplerState s) {
    float3 c = hdr * exposure;
    c = lerp(AcesTilePass(c), HableTilePass(c) / HableTilePass(float3(10.25, 10.47, 11.47)), 0.08);
    c = pow(c, 1.0 / 2.2);
    return lut.Sample(s, c * (31.0 / 32.0) + 0.5 / 32.0).rgb;
}

static const float3 kSsaoKernelRegionPassOrdered[64] = {
    float3(-0.07530, 0.06374, 0.01637),
    float3(-0.05667, 0.06742, 0.04782),
    float3(0.08215, 0.01482, 0.05664),
    float3(-0.07181, -0.01014, 0.07169),
    float3(-0.08800, 0.05365, 0.00963),
    float3(-0.03830, 0.05266, 0.08300),
    float3(0.03078, 0.10132, 0.02078),
    float3(-0.04060, -0.03661, 0.09634),
    float3(0.04370, 0.07438, 0.07463),
    float3(-0.11389, -0.02303, 0.01935),
    float3(-0.05422, -0.06138, 0.09039),
    float3(-0.10609, 0.01384, 0.06766),
    float3(-0.11314, 0.06401, 0.02074),
    float3(-0.00951, -0.12513, 0.05529),
    float3(-0.06124, -0.11227, 0.06413),
    float3(0.03114, 0.12292, 0.07908),
    float3(-0.06234, -0.07810, 0.12012),
    float3(0.11125, 0.11870, 0.01631),
    float3(-0.14235, 0.05980, 0.07393),
    float3(0.09313, -0.10694, 0.10975),
    float3(-0.03851, 0.12422, 0.13561),
    float3(0.11535, 0.12355, 0.10099),
    float3(-0.07519, -0.08542, 0.17213),
    float3(-0.02178, 0.19272, 0.09560),
    float3(-0.13747, -0.14421, 0.10787),
    float3(-0.01481, -0.03102, 0.23483),
    float3(0.13646, -0.09201, 0.18624),
    float3(-0.22965, -0.08588, 0.08705),
    float3(0.15298, 0.14049, 0.17604),
    float3(-0.14790, 0.22525, 0.09216),
    float3(-0.11648, 0.21049, 0.17545),
    float3(-0.24861, 0.09492, 0.16124),
    float3(0.24559, -0.06636, 0.20225),
    float3(-0.05117, 0.32177, 0.09466),
    float3(0.23569, -0.15435, 0.21434),
    float3(0.22022, -0.22759, 0.18972),
    float3(0.28212, 0.09414, 0.24411),
    float3(-0.16204, 0.04311, 0.36404),
    float3(-0.29170, -0.00510, 0.29835),
    float3(-0.34781, -0.07528, 0.24878),
    float3(0.28883, 0.23546, 0.25503),
    float3(-0.04875, -0.19918, 0.42219),
    float3(0.19328, 0.23534, 0.38080),
    float3(0.26453, 0.07442, 0.42521),
    float3(-0.18519, 0.38371, 0.30742),
    float3(0.39093, 0.31750, 0.20817),
    float3(-0.34128, 0.28456, 0.34887),
    float3(-0.03353, -0.40128, 0.42487),
    float3(-0.22202, 0.50964, 0.24189),
    float3(0.05508, 0.02712, 0.62455),
    float3(0.30046, -0.45892, 0.34746),
    float3(0.41734, -0.51993, 0.08013),
    float3(-0.16039, -0.05732, 0.67292),
    float3(0.15700, 0.56246, 0.41639),
    float3(0.27234, -0.67525, 0.13614),
    float3(0.42586, -0.47201, 0.42495),
    float3(-0.59723, 0.50409, 0.10877),
    float3(-0.47795, 0.47977, 0.45145),
    float3(0.66937, -0.10899, 0.49422),
    float3(-0.46085, 0.39811, 0.61410),
    float3(-0.00807, -0.34550, 0.82126),
    float3(-0.18924, -0.24045, 0.86508),
    float3(0.50528, -0.52360, 0.60238),
    float3(0.80806, -0.31262, 0.44077)
};
float SsaoRegionPassOrdered(float2 uv, float3 viewPos, float3 viewNrm, float2 noiseScale) {
    float3 rv = gNoise.Sample(gPointWrap, uv * noiseScale).xyz * 2.0 - 1.0;
    float3 t = normalize(rv - viewNrm * dot(rv, viewNrm));
    float3x3 tbn = float3x3(t, cross(viewNrm, t), viewNrm);
    float occ = 0.0;
    [unroll]
    for (int i = 0; i < 64; ++i) {
        float3 sp = viewPos + mul(kSsaoKernelRegionPassOrdered[i], tbn) * 0.5;
        float4 pp = mul(gProj, float4(sp, 1.0));
        float2 suv = pp.xy / pp.w * float2(0.5, -0.5) + 0.5;
        float d = gLinearDepth.SampleLevel(gPointClamp, suv, 0);
        occ += (d <= sp.z - 0.02 ? 1.0 : 0.0) * smoothstep(0.0, 1.0, 0.75 / abs(viewPos.z - d));
    }
    return 1.0 - occ / 64.0;
}

struct CursorPassLocalOut {
    float4 Albedo   : SV_Target0;
    float4 Normal   : SV_Target1;
    float4 Material : SV_Target2;
    float2 Velocity : SV_Target3;
};
float2 OctWrapCursorPassLocal(float2 v) { return (1.0 - abs(v.yx)) * float2(v.x >= 0 ? 1 : -1, v.y >= 0 ? 1 : -1); }
float2 OctEncodeCursorPassLocal(float3 n) {
    n /= (abs(n.x) + abs(n.y) + abs(n.z));
    n.xy = n.z >= 0 ? n.xy : OctWrapCursorPassLocal(n.xy);
    return n.xy * 0.5 + 0.5;
}
CursorPassLocalOut MainCursorPassLocal(float4 pos : SV_Position, float3 nrm : NORMAL, float2 uv : TEXCOORD0, float4 curClip : TEXCOORD1, float4 prevClip : TEXCOORD2) {
    CursorPassLocalOut o;
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(2.0, 2.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 0.98, albedo.a);
    o.Normal = float4(OctEncodeCursorPassLocal(n), saturate(gRoughnessScale * 1.0), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.25, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
    return o;
}

float3 KarisPixelPassEx(float3 c) { return c / (1.0 + dot(c, float3(0.2126, 0.7152, 0.0722))); }
float3 DownPixelPassEx(Texture2D src, SamplerState s, float2 uv, float2 texel) {
    float3 a = src.Sample(s, uv + texel * float2(-2, -2)).rgb, b = src.Sample(s, uv + texel * float2(0, -2)).rgb, c = src.Sample(s, uv + texel * float2(2, -2)).rgb;
    float3 d = src.Sample(s, uv + texel * float2(-1, -1)).rgb, e = src.Sample(s, uv + texel * float2(1, -1)).rgb;
    float3 f = src.Sample(s, uv + texel * float2(-2, 0)).rgb, g = src.Sample(s, uv).rgb, h = src.Sample(s, uv + texel * float2(2, 0)).rgb;
    float3 i = src.Sample(s, uv + texel * float2(-1, 1)).rgb, j = src.Sample(s, uv + texel * float2(1, 1)).rgb;
    float3 k = src.Sample(s, uv + texel * float2(-2, 2)).rgb, l = src.Sample(s, uv + texel * float2(0, 2)).rgb, m = src.Sample(s, uv + texel * float2(2, 2)).rgb;
    float3 g0 = KarisPixelPassEx((a + b + f + g) * 0.25), g1 = KarisPixelPassEx((b + c + g + h) * 0.25), g2 = KarisPixelPassEx((f + g + k + l) * 0.25), g3 = KarisPixelPassEx((g + h + l + m) * 0.25), g4 = KarisPixelPassEx((d + e + i + j) * 0.25);
    return g0 * 0.125 + g1 * 0.125 + g2 * 0.125 + g3 * 0.125 + g4 * 0.5;
}
float3 UpPixelPassEx(Texture2D src, SamplerState s, float2 uv, float2 texel, float radius) {
    float4 o = texel.xyxy * float4(1, 1, -1, 0) * radius;
    float3 sum = src.Sample(s, uv - o.xy).rgb + 2 * src.Sample(s, uv - o.wy).rgb + src.Sample(s, uv + o.zy).rgb;
    sum += 2 * src.Sample(s, uv - o.xw).rgb + 4 * src.Sample(s, uv).rgb + 2 * src.Sample(s, uv + o.xw).rgb;
    sum += src.Sample(s, uv - o.zy).rgb + 2 * src.Sample(s, uv + o.wy).rgb + src.Sample(s, uv + o.xy).rgb;
    return sum * (1.0 / 16.0);
}

struct BonePassSharedOut {
    float4 Albedo   : SV_Target0;
    float4 Normal   : SV_Target1;
    float4 Material : SV_Target2;
    float2 Velocity : SV_Target3;
};
float2 OctWrapBonePassShared(float2 v) { return (1.0 - abs(v.yx)) * float2(v.x >= 0 ? 1 : -1, v.y >= 0 ? 1 : -1); }
float2 OctEncodeBonePassShared(float3 n) {
    n /= (abs(n.x) + abs(n.y) + abs(n.z));
    n.xy = n.z >= 0 ? n.xy : OctWrapBonePassShared(n.xy);
    return n.xy * 0.5 + 0.5;
}
BonePassSharedOut MainBonePassShared(float4 pos : SV_Position, float3 nrm : NORMAL, float2 uv : TEXCOORD0, float4 curClip : TEXCOORD1, float4 prevClip : TEXCOORD2) {
    BonePassSharedOut o;
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(4.0, 4.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 1.0, albedo.a);
    o.Normal = float4(OctEncodeBonePassShared(n), saturate(gRoughnessScale * 1.1), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.0, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
    return o;
}

float3 AcesSpanPass(float3 x) { return saturate((x * (2.597 * x + 0.028)) / (x * (2.469 * x + 0.594) + 0.138)); }
float3 HableSpanPass(float3 x) {
    const float A = 0.160, B = 0.509, C = 0.103, D = 0.219, E = 0.018, F = 0.313;
    return ((x * (A * x + C * B) + D * E) / (x * (A * x + B) + D * F)) - E / F;
}
float3 TonemapSpanPass(float3 hdr, float exposure, Texture3D lut, SamplerState s) {
    float3 c = hdr * exposure;
    c = lerp(AcesSpanPass(c), HableSpanPass(c) / HableSpanPass(float3(11.06, 11.52, 11.87)), 0.11);
    c = pow(c, 1.0 / 2.2);
    return lut.Sample(s, c * (31.0 / 32.0) + 0.5 / 32.0).rgb;
}

static const float3 kSsaoKernelCellPassDense[24] = {
    float3(0.06589, -0.04540, 0.05998),
    float3(0.06645, -0.07298, 0.02392),
    float3(0.07642, 0.02784, 0.06837),
    float3(-0.06703, 0.08527, 0.03530),
    float3(-0.06477, -0.07669, 0.07449),
    float3(-0.11753, 0.01522, 0.07275),
    float3(0.08253, -0.09877, 0.08858),
    float3(-0.06624, -0.04655, 0.15691),
    float3(-0.12675, 0.15395, 0.01529),
    float3(-0.15542, 0.12122, 0.11173),
    float3(-0.18122, 0.15097, 0.10015),
    float3(-0.22661, 0.07222, 0.16429),
    float3(0.12418, 0.18163, 0.23919),
    float3(0.16063, -0.29517, 0.14005),
    float3(0.37516, -0.08027, 0.13360),
    float3(-0.20255, -0.11192, 0.38776),
    float3(-0.43033, 0.15083, 0.20510),
    float3(0.41177, -0.28767, 0.22785),
    float3(-0.05230, -0.37065, 0.47689),
    float3(-0.40694, -0.43636, 0.29150),
    float3(0.28666, 0.39879, 0.53331),
    float3(-0.32134, 0.00334, 0.72066),
    float3(-0.41190, -0.49960, 0.56027),
    float3(-0.57651, 0.67197, 0.27314)
};
float SsaoCellPassDense(float2 uv, float3 viewPos, float3 viewNrm, float2 noiseScale) {
    float3 rv = gNoise.Sample(gPointWrap, uv * noiseScale).xyz * 2.0 - 1.0;
    float3 t = normalize(rv - viewNrm * dot(rv, viewNrm));
    float3x3 tbn = float3x3(t, cross(viewNrm, t), viewNrm);
    float occ = 0.0;
    [unroll]
    for (int i = 0; i < 24; ++i) {
        float3 sp = viewPos + mul(kSsaoKernelCellPassDense[i], tbn) * 0.4;
        float4 pp = mul(gProj, float4(sp, 1.0));
        float2 suv = pp.xy / pp.w * float2(0.5, -0.5) + 0.5;
        float d = gLinearDepth.SampleLevel(gPointClamp, suv, 0);
        occ += (d <= sp.z - 0.025 ? 1.0 : 0.0) * smoothstep(0.0, 1.0, 0.75 / abs(viewPos.z - d));
    }
    return 1.0 - occ / 24.0;
}

