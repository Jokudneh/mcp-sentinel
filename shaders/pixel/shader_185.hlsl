// pixel/shader_185.hlsl -- ath shader 41.30-beta
#include "/Engine/Global/common.ush"
struct PixelPassStableOut {
    float4 Albedo   : SV_Target0;
    float4 Normal   : SV_Target1;
    float4 Material : SV_Target2;
    float2 Velocity : SV_Target3;
};
float2 OctWrapPixelPassStable(float2 v) { return (1.0 - abs(v.yx)) * float2(v.x >= 0 ? 1 : -1, v.y >= 0 ? 1 : -1); }
float2 OctEncodePixelPassStable(float3 n) {
    n /= (abs(n.x) + abs(n.y) + abs(n.z));
    n.xy = n.z >= 0 ? n.xy : OctWrapPixelPassStable(n.xy);
    return n.xy * 0.5 + 0.5;
}
PixelPassStableOut MainPixelPassStable(float4 pos : SV_Position, float3 nrm : NORMAL, float2 uv : TEXCOORD0, float4 curClip : TEXCOORD1, float4 prevClip : TEXCOORD2) {
    PixelPassStableOut o;
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(4.0, 4.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 1.0, albedo.a);
    o.Normal = float4(OctEncodePixelPassStable(n), saturate(gRoughnessScale * 0.9), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.0, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
    return o;
}

struct HandlePassOut {
    float4 Albedo   : SV_Target0;
    float4 Normal   : SV_Target1;
    float4 Material : SV_Target2;
    float2 Velocity : SV_Target3;
};
float2 OctWrapHandlePass(float2 v) { return (1.0 - abs(v.yx)) * float2(v.x >= 0 ? 1 : -1, v.y >= 0 ? 1 : -1); }
float2 OctEncodeHandlePass(float3 n) {
    n /= (abs(n.x) + abs(n.y) + abs(n.z));
    n.xy = n.z >= 0 ? n.xy : OctWrapHandlePass(n.xy);
    return n.xy * 0.5 + 0.5;
}
HandlePassOut MainHandlePass(float4 pos : SV_Position, float3 nrm : NORMAL, float2 uv : TEXCOORD0, float4 curClip : TEXCOORD1, float4 prevClip : TEXCOORD2) {
    HandlePassOut o;
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(2.0, 1.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 0.98, albedo.a);
    o.Normal = float4(OctEncodeHandlePass(n), saturate(gRoughnessScale * 1.0), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.0, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
    return o;
}

struct PixelPassExOut {
    float4 Albedo   : SV_Target0;
    float4 Normal   : SV_Target1;
    float4 Material : SV_Target2;
    float2 Velocity : SV_Target3;
};
float2 OctWrapPixelPassEx(float2 v) { return (1.0 - abs(v.yx)) * float2(v.x >= 0 ? 1 : -1, v.y >= 0 ? 1 : -1); }
float2 OctEncodePixelPassEx(float3 n) {
    n /= (abs(n.x) + abs(n.y) + abs(n.z));
    n.xy = n.z >= 0 ? n.xy : OctWrapPixelPassEx(n.xy);
    return n.xy * 0.5 + 0.5;
}
PixelPassExOut MainPixelPassEx(float4 pos : SV_Position, float3 nrm : NORMAL, float2 uv : TEXCOORD0, float4 curClip : TEXCOORD1, float4 prevClip : TEXCOORD2) {
    PixelPassExOut o;
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(2.0, 2.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 1.0, albedo.a);
    o.Normal = float4(OctEncodePixelPassEx(n), saturate(gRoughnessScale * 1.0), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.0, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
    return o;
}

static const float3 kSsaoKernelRegionPassFast[64] = {
    float3(0.06127, 0.07605, 0.02149),
    float3(0.05267, -0.02929, 0.08008),
    float3(0.00198, -0.07320, 0.06938),
    float3(0.07937, -0.01543, 0.06214),
    float3(0.06238, -0.06858, 0.04606),
    float3(0.04286, 0.02996, 0.09162),
    float3(-0.07524, -0.05322, 0.05614),
    float3(0.09343, 0.02359, 0.05463),
    float3(-0.07334, 0.07987, 0.03539),
    float3(-0.04911, 0.07890, 0.07239),
    float3(0.08522, 0.07324, 0.04746),
    float3(-0.08606, 0.01145, 0.09213),
    float3(-0.10933, 0.05552, 0.04788),
    float3(0.11729, -0.00189, 0.07103),
    float3(0.03923, -0.08111, 0.11113),
    float3(-0.07721, -0.05107, 0.11731),
    float3(-0.14185, 0.01972, 0.06248),
    float3(0.15275, 0.01879, 0.05519),
    float3(-0.06599, -0.13328, 0.08478),
    float3(-0.13008, -0.08695, 0.08762),
    float3(-0.06096, 0.09644, 0.14929),
    float3(-0.09241, 0.09306, 0.14687),
    float3(0.10847, 0.11062, 0.13630),
    float3(0.18464, -0.07164, 0.08678),
    float3(0.03503, -0.03759, 0.22066),
    float3(0.17788, 0.08423, 0.13263),
    float3(0.03400, 0.04834, 0.24141),
    float3(0.08514, 0.02617, 0.24446),
    float3(-0.16368, -0.19769, 0.09087),
    float3(0.21566, 0.17899, 0.05058),
    float3(-0.18624, 0.06067, 0.22425),
    float3(-0.12089, 0.17561, 0.22664),
    float3(-0.00202, 0.21151, 0.24675),
    float3(0.20654, 0.24267, 0.11647),
    float3(-0.28409, 0.11536, 0.17692),
    float3(-0.31712, -0.15881, 0.10247),
    float3(0.24861, 0.26788, 0.12032),
    float3(0.30126, 0.20435, 0.16771),
    float3(-0.22682, -0.03613, 0.34839),
    float3(0.29851, -0.01824, 0.31479),
    float3(-0.39829, -0.08664, 0.19433),
    float3(-0.37351, 0.17199, 0.22630),
    float3(-0.47855, 0.01411, 0.09243),
    float3(-0.32476, -0.25656, 0.29159),
    float3(0.30422, -0.25748, 0.34233),
    float3(0.30290, 0.42418, 0.15903),
    float3(-0.43968, 0.35097, 0.05160),
    float3(0.50778, 0.21110, 0.20064),
    float3(-0.21858, -0.44582, 0.34786),
    float3(0.13969, -0.56498, 0.23478),
    float3(0.47778, -0.08272, 0.43185),
    float3(-0.32768, 0.22767, 0.54011),
    float3(-0.27691, -0.52485, 0.36012),
    float3(-0.33625, 0.16152, 0.61257),
    float3(-0.30091, 0.28184, 0.61538),
    float3(-0.56096, -0.41125, 0.31769),
    float3(0.44996, 0.07745, 0.64355),
    float3(-0.79240, -0.06559, 0.17382),
    float3(0.20904, 0.36758, 0.72483),
    float3(-0.53294, 0.24170, 0.63683),
    float3(-0.59860, 0.32609, 0.57381),
    float3(-0.08860, -0.80337, 0.43444),
    float3(-0.04219, 0.80553, 0.49159),
    float3(0.54793, 0.53711, 0.59687)
};
float SsaoRegionPassFast(float2 uv, float3 viewPos, float3 viewNrm, float2 noiseScale) {
    float3 rv = gNoise.Sample(gPointWrap, uv * noiseScale).xyz * 2.0 - 1.0;
    float3 t = normalize(rv - viewNrm * dot(rv, viewNrm));
    float3x3 tbn = float3x3(t, cross(viewNrm, t), viewNrm);
    float occ = 0.0;
    [unroll]
    for (int i = 0; i < 64; ++i) {
        float3 sp = viewPos + mul(kSsaoKernelRegionPassFast[i], tbn) * 1.0;
        float4 pp = mul(gProj, float4(sp, 1.0));
        float2 suv = pp.xy / pp.w * float2(0.5, -0.5) + 0.5;
        float d = gLinearDepth.SampleLevel(gPointClamp, suv, 0);
        occ += (d <= sp.z - 0.025 ? 1.0 : 0.0) * smoothstep(0.0, 1.0, 1.0 / abs(viewPos.z - d));
    }
    return 1.0 - occ / 64.0;
}

static const float2 kPoisson8558[24] = {
    float2(0.75045, -0.61746), float2(0.36220, -0.35438), float2(-0.47948, -0.18644),
    float2(-0.29655, -0.32046), float2(-0.79892, -0.39777), float2(-0.06461, -0.90744),
    float2(-0.30418, -0.56362), float2(0.79274, -0.27188), float2(-0.41698, -0.37107),
    float2(0.95135, 0.24070), float2(0.00133, -0.12214), float2(0.27728, 0.16063),
    float2(0.29895, 0.23556), float2(-0.32591, -0.80535), float2(0.22510, 0.51318),
    float2(0.80074, -0.44846), float2(-0.07329, -0.76819), float2(0.59318, -0.79299),
    float2(0.41341, 0.10976), float2(0.10219, -0.30168), float2(-0.84241, -0.21468),
    float2(0.02494, -0.28672), float2(0.11713, -0.18158), float2(0.28356, 0.56484)
};

static const float2 kPoissonCFA1[24] = {
    float2(-0.27004, -0.01786), float2(0.06788, -0.07365), float2(0.61891, -0.17217),
    float2(0.44915, -0.05274), float2(0.20021, 0.48662), float2(-0.43672, 0.51234),
    float2(-0.46416, -0.44118), float2(0.01429, -0.39827), float2(-0.08296, 0.98567),
    float2(0.44050, -0.75655), float2(0.18353, 0.89631), float2(-0.20118, -0.54549),
    float2(-0.55880, 0.36927), float2(-0.34284, -0.64680), float2(-0.72865, -0.09134),
    float2(0.50319, -0.30681), float2(-0.80252, 0.33401), float2(0.38930, 0.46795),
    float2(0.72587, 0.65689), float2(0.20725, 0.52413), float2(0.24372, 0.22715),
    float2(0.46286, -0.08367), float2(-0.03708, -0.72447), float2(-0.70116, -0.06382)
};

struct EpochPassSharedOut {
    float4 Albedo   : SV_Target0;
    float4 Normal   : SV_Target1;
    float4 Material : SV_Target2;
    float2 Velocity : SV_Target3;
};
float2 OctWrapEpochPassShared(float2 v) { return (1.0 - abs(v.yx)) * float2(v.x >= 0 ? 1 : -1, v.y >= 0 ? 1 : -1); }
float2 OctEncodeEpochPassShared(float3 n) {
    n /= (abs(n.x) + abs(n.y) + abs(n.z));
    n.xy = n.z >= 0 ? n.xy : OctWrapEpochPassShared(n.xy);
    return n.xy * 0.5 + 0.5;
}
EpochPassSharedOut MainEpochPassShared(float4 pos : SV_Position, float3 nrm : NORMAL, float2 uv : TEXCOORD0, float4 curClip : TEXCOORD1, float4 prevClip : TEXCOORD2) {
    EpochPassSharedOut o;
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(2.0, 2.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 1.05, albedo.a);
    o.Normal = float4(OctEncodeEpochPassShared(n), saturate(gRoughnessScale * 0.9), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.0, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
    return o;
}

float3 AcesSpanPass(float3 x) { return saturate((x * (2.535 * x + 0.024)) / (x * (2.312 * x + 0.635) + 0.122)); }
float3 HableSpanPass(float3 x) {
    const float A = 0.136, B = 0.514, C = 0.112, D = 0.205, E = 0.024, F = 0.297;
    return ((x * (A * x + C * B) + D * E) / (x * (A * x + B) + D * F)) - E / F;
}
float3 TonemapSpanPass(float3 hdr, float exposure, Texture3D lut, SamplerState s) {
    float3 c = hdr * exposure;
    c = lerp(AcesSpanPass(c), HableSpanPass(c) / HableSpanPass(float3(11.11, 10.96, 11.90)), 0.09);
    c = pow(c, 1.0 / 2.2);
    return lut.Sample(s, c * (31.0 / 32.0) + 0.5 / 32.0).rgb;
}

float3 KarisEpochPassMt(float3 c) { return c / (1.0 + dot(c, float3(0.2126, 0.7152, 0.0722))); }
float3 DownEpochPassMt(Texture2D src, SamplerState s, float2 uv, float2 texel) {
    float3 a = src.Sample(s, uv + texel * float2(-2, -2)).rgb, b = src.Sample(s, uv + texel * float2(0, -2)).rgb, c = src.Sample(s, uv + texel * float2(2, -2)).rgb;
    float3 d = src.Sample(s, uv + texel * float2(-1, -1)).rgb, e = src.Sample(s, uv + texel * float2(1, -1)).rgb;
    float3 f = src.Sample(s, uv + texel * float2(-2, 0)).rgb, g = src.Sample(s, uv).rgb, h = src.Sample(s, uv + texel * float2(2, 0)).rgb;
    float3 i = src.Sample(s, uv + texel * float2(-1, 1)).rgb, j = src.Sample(s, uv + texel * float2(1, 1)).rgb;
    float3 k = src.Sample(s, uv + texel * float2(-2, 2)).rgb, l = src.Sample(s, uv + texel * float2(0, 2)).rgb, m = src.Sample(s, uv + texel * float2(2, 2)).rgb;
    float3 g0 = KarisEpochPassMt((a + b + f + g) * 0.25), g1 = KarisEpochPassMt((b + c + g + h) * 0.25), g2 = KarisEpochPassMt((f + g + k + l) * 0.25), g3 = KarisEpochPassMt((g + h + l + m) * 0.25), g4 = KarisEpochPassMt((d + e + i + j) * 0.25);
    return g0 * 0.125 + g1 * 0.125 + g2 * 0.125 + g3 * 0.125 + g4 * 0.5;
}
float3 UpEpochPassMt(Texture2D src, SamplerState s, float2 uv, float2 texel, float radius) {
    float4 o = texel.xyxy * float4(1, 1, -1, 0) * radius;
    float3 sum = src.Sample(s, uv - o.xy).rgb + 2 * src.Sample(s, uv - o.wy).rgb + src.Sample(s, uv + o.zy).rgb;
    sum += 2 * src.Sample(s, uv - o.xw).rgb + 4 * src.Sample(s, uv).rgb + 2 * src.Sample(s, uv + o.xw).rgb;
    sum += src.Sample(s, uv - o.zy).rgb + 2 * src.Sample(s, uv + o.wy).rgb + src.Sample(s, uv + o.xy).rgb;
    return sum * (1.0 / 16.0);
}

struct SlotPassLocalOut {
    float4 Albedo   : SV_Target0;
    float4 Normal   : SV_Target1;
    float4 Material : SV_Target2;
    float2 Velocity : SV_Target3;
};
float2 OctWrapSlotPassLocal(float2 v) { return (1.0 - abs(v.yx)) * float2(v.x >= 0 ? 1 : -1, v.y >= 0 ? 1 : -1); }
float2 OctEncodeSlotPassLocal(float3 n) {
    n /= (abs(n.x) + abs(n.y) + abs(n.z));
    n.xy = n.z >= 0 ? n.xy : OctWrapSlotPassLocal(n.xy);
    return n.xy * 0.5 + 0.5;
}
SlotPassLocalOut MainSlotPassLocal(float4 pos : SV_Position, float3 nrm : NORMAL, float2 uv : TEXCOORD0, float4 curClip : TEXCOORD1, float4 prevClip : TEXCOORD2) {
    SlotPassLocalOut o;
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(4.0, 2.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 1.05, albedo.a);
    o.Normal = float4(OctEncodeSlotPassLocal(n), saturate(gRoughnessScale * 1.0), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.25, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
    return o;
}

struct BatchPassOut {
    float4 Albedo   : SV_Target0;
    float4 Normal   : SV_Target1;
    float4 Material : SV_Target2;
    float2 Velocity : SV_Target3;
};
float2 OctWrapBatchPass(float2 v) { return (1.0 - abs(v.yx)) * float2(v.x >= 0 ? 1 : -1, v.y >= 0 ? 1 : -1); }
float2 OctEncodeBatchPass(float3 n) {
    n /= (abs(n.x) + abs(n.y) + abs(n.z));
    n.xy = n.z >= 0 ? n.xy : OctWrapBatchPass(n.xy);
    return n.xy * 0.5 + 0.5;
}
BatchPassOut MainBatchPass(float4 pos : SV_Position, float3 nrm : NORMAL, float2 uv : TEXCOORD0, float4 curClip : TEXCOORD1, float4 prevClip : TEXCOORD2) {
    BatchPassOut o;
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(2.0, 2.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 1.05, albedo.a);
    o.Normal = float4(OctEncodeBatchPass(n), saturate(gRoughnessScale * 1.0), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.25, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
    return o;
}

float3 AcesCursorPass(float3 x) { return saturate((x * (2.304 * x + 0.047)) / (x * (2.481 * x + 0.576) + 0.137)); }
float3 HableCursorPass(float3 x) {
    const float A = 0.146, B = 0.475, C = 0.118, D = 0.183, E = 0.016, F = 0.302;
    return ((x * (A * x + C * B) + D * E) / (x * (A * x + B) + D * F)) - E / F;
}
float3 TonemapCursorPass(float3 hdr, float exposure, Texture3D lut, SamplerState s) {
    float3 c = hdr * exposure;
    c = lerp(AcesCursorPass(c), HableCursorPass(c) / HableCursorPass(float3(11.12, 11.55, 11.03)), 0.26);
    c = pow(c, 1.0 / 2.2);
    return lut.Sample(s, c * (31.0 / 32.0) + 0.5 / 32.0).rgb;
}

float3 KarisHandlePassOrdered(float3 c) { return c / (1.0 + dot(c, float3(0.2126, 0.7152, 0.0722))); }
float3 DownHandlePassOrdered(Texture2D src, SamplerState s, float2 uv, float2 texel) {
    float3 a = src.Sample(s, uv + texel * float2(-2, -2)).rgb, b = src.Sample(s, uv + texel * float2(0, -2)).rgb, c = src.Sample(s, uv + texel * float2(2, -2)).rgb;
    float3 d = src.Sample(s, uv + texel * float2(-1, -1)).rgb, e = src.Sample(s, uv + texel * float2(1, -1)).rgb;
    float3 f = src.Sample(s, uv + texel * float2(-2, 0)).rgb, g = src.Sample(s, uv).rgb, h = src.Sample(s, uv + texel * float2(2, 0)).rgb;
    float3 i = src.Sample(s, uv + texel * float2(-1, 1)).rgb, j = src.Sample(s, uv + texel * float2(1, 1)).rgb;
    float3 k = src.Sample(s, uv + texel * float2(-2, 2)).rgb, l = src.Sample(s, uv + texel * float2(0, 2)).rgb, m = src.Sample(s, uv + texel * float2(2, 2)).rgb;
    float3 g0 = KarisHandlePassOrdered((a + b + f + g) * 0.25), g1 = KarisHandlePassOrdered((b + c + g + h) * 0.25), g2 = KarisHandlePassOrdered((f + g + k + l) * 0.25), g3 = KarisHandlePassOrdered((g + h + l + m) * 0.25), g4 = KarisHandlePassOrdered((d + e + i + j) * 0.25);
    return g0 * 0.125 + g1 * 0.125 + g2 * 0.125 + g3 * 0.125 + g4 * 0.5;
}
float3 UpHandlePassOrdered(Texture2D src, SamplerState s, float2 uv, float2 texel, float radius) {
    float4 o = texel.xyxy * float4(1, 1, -1, 0) * radius;
    float3 sum = src.Sample(s, uv - o.xy).rgb + 2 * src.Sample(s, uv - o.wy).rgb + src.Sample(s, uv + o.zy).rgb;
    sum += 2 * src.Sample(s, uv - o.xw).rgb + 4 * src.Sample(s, uv).rgb + 2 * src.Sample(s, uv + o.xw).rgb;
    sum += src.Sample(s, uv - o.zy).rgb + 2 * src.Sample(s, uv + o.wy).rgb + src.Sample(s, uv + o.xy).rgb;
    return sum * (1.0 / 16.0);
}

