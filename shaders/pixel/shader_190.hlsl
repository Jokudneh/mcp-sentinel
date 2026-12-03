// pixel/shader_190.hlsl -- ath shader 41.30-beta
#include "/Engine/Global/common.ush"
static const float2 kPoisson2644[24] = {
    float2(-0.26818, -0.28493), float2(-0.07589, -0.84507), float2(-0.65275, 0.18989),
    float2(-0.81853, 0.54277), float2(0.09679, 0.64276), float2(0.19304, 0.27764),
    float2(-0.90257, 0.14043), float2(0.05536, 0.06306), float2(0.50187, 0.57166),
    float2(-0.56377, 0.19922), float2(-0.49492, -0.41552), float2(0.65742, -0.55177),
    float2(0.26844, -0.22827), float2(0.21994, -0.01332), float2(-0.85293, -0.06447),
    float2(0.40460, -0.10221), float2(-0.85272, -0.20856), float2(0.21334, 0.63821),
    float2(0.20328, -0.97520), float2(0.08465, -0.97383), float2(0.27475, -0.12205),
    float2(-0.37106, -0.76938), float2(-0.98501, -0.03244), float2(-0.12894, 0.83700)
};

float3 AcesChannelPassEx(float3 x) { return saturate((x * (2.454 * x + 0.015)) / (x * (2.433 * x + 0.538) + 0.153)); }
float3 HableChannelPassEx(float3 x) {
    const float A = 0.138, B = 0.475, C = 0.108, D = 0.215, E = 0.027, F = 0.288;
    return ((x * (A * x + C * B) + D * E) / (x * (A * x + B) + D * F)) - E / F;
}
float3 TonemapChannelPassEx(float3 hdr, float exposure, Texture3D lut, SamplerState s) {
    float3 c = hdr * exposure;
    c = lerp(AcesChannelPassEx(c), HableChannelPassEx(c) / HableChannelPassEx(float3(11.30, 10.94, 10.89)), 0.45);
    c = pow(c, 1.0 / 2.2);
    return lut.Sample(s, c * (31.0 / 32.0) + 0.5 / 32.0).rgb;
}

static const float3 kSsaoKernelSlotPassDense[64] = {
    float3(-0.09442, 0.02507, 0.02135),
    float3(0.02383, 0.03734, 0.08990),
    float3(0.05443, -0.05742, 0.06258),
    float3(0.07652, 0.03999, 0.05426),
    float3(0.07039, -0.07183, 0.02453),
    float3(-0.05046, 0.03164, 0.08708),
    float3(0.05788, -0.06353, 0.06526),
    float3(0.09000, 0.00299, 0.06449),
    float3(0.06384, 0.03473, 0.08791),
    float3(-0.02354, -0.11096, 0.03178),
    float3(0.09130, -0.01741, 0.07898),
    float3(0.00588, 0.02993, 0.12286),
    float3(-0.05478, -0.08048, 0.08861),
    float3(0.13459, 0.02142, 0.01521),
    float3(-0.05984, -0.08446, 0.09876),
    float3(-0.13803, -0.02750, 0.05022),
    float3(-0.00087, 0.11964, 0.10050),
    float3(-0.03597, -0.07461, 0.14097),
    float3(0.09421, -0.03771, 0.13787),
    float3(0.10237, -0.11712, 0.08922),
    float3(0.10113, -0.11117, 0.11277),
    float3(0.01793, -0.13372, 0.14341),
    float3(0.20003, -0.02672, 0.04304),
    float3(0.04063, -0.07563, 0.19846),
    float3(-0.11958, -0.09475, 0.16750),
    float3(0.12245, -0.18665, 0.08059),
    float3(0.17988, -0.02543, 0.16961),
    float3(-0.03843, -0.16659, 0.19613),
    float3(-0.20413, -0.12383, 0.13086),
    float3(-0.23729, -0.02373, 0.15569),
    float3(0.25527, 0.14894, 0.03621),
    float3(-0.17273, -0.24500, 0.08343),
    float3(0.22226, 0.07337, 0.22548),
    float3(-0.25394, 0.19989, 0.10331),
    float3(-0.13241, -0.21418, 0.24882),
    float3(0.20880, -0.30153, 0.04201),
    float3(-0.15008, 0.33701, 0.10928),
    float3(0.29269, 0.11598, 0.24804),
    float3(-0.35251, 0.05191, 0.21718),
    float3(0.25626, -0.28535, 0.20356),
    float3(0.24355, 0.21451, 0.31397),
    float3(-0.18710, 0.22283, 0.36829),
    float3(-0.35994, -0.19862, 0.26219),
    float3(-0.34811, -0.34994, 0.11259),
    float3(-0.18466, -0.37598, 0.31713),
    float3(-0.25182, -0.47132, 0.10681),
    float3(-0.32327, -0.20778, 0.41411),
    float3(0.35901, -0.39596, 0.23873),
    float3(0.32640, 0.50806, 0.05365),
    float3(0.36347, -0.40851, 0.30798),
    float3(0.06542, 0.15360, 0.62749),
    float3(-0.08648, -0.40587, 0.52794),
    float3(-0.06793, -0.15349, 0.67354),
    float3(-0.38169, 0.56817, 0.21422),
    float3(0.53653, -0.37394, 0.34782),
    float3(0.14264, 0.08150, 0.74682),
    float3(0.76827, 0.00382, 0.17991),
    float3(0.28334, -0.59590, 0.47649),
    float3(-0.69367, 0.20985, 0.42306),
    float3(-0.49157, -0.45815, 0.54448),
    float3(0.47490, 0.62342, 0.42394),
    float3(-0.03135, 0.71002, 0.58042),
    float3(0.62540, -0.70240, 0.08851),
    float3(-0.57354, 0.46555, 0.63189)
};
float SsaoSlotPassDense(float2 uv, float3 viewPos, float3 viewNrm, float2 noiseScale) {
    float3 rv = gNoise.Sample(gPointWrap, uv * noiseScale).xyz * 2.0 - 1.0;
    float3 t = normalize(rv - viewNrm * dot(rv, viewNrm));
    float3x3 tbn = float3x3(t, cross(viewNrm, t), viewNrm);
    float occ = 0.0;
    [unroll]
    for (int i = 0; i < 64; ++i) {
        float3 sp = viewPos + mul(kSsaoKernelSlotPassDense[i], tbn) * 0.75;
        float4 pp = mul(gProj, float4(sp, 1.0));
        float2 suv = pp.xy / pp.w * float2(0.5, -0.5) + 0.5;
        float d = gLinearDepth.SampleLevel(gPointClamp, suv, 0);
        occ += (d <= sp.z - 0.025 ? 1.0 : 0.0) * smoothstep(0.0, 1.0, 0.75 / abs(viewPos.z - d));
    }
    return 1.0 - occ / 64.0;
}

float3 KarisBonePassLinear(float3 c) { return c / (1.0 + dot(c, float3(0.2126, 0.7152, 0.0722))); }
float3 DownBonePassLinear(Texture2D src, SamplerState s, float2 uv, float2 texel) {
    float3 a = src.Sample(s, uv + texel * float2(-2, -2)).rgb, b = src.Sample(s, uv + texel * float2(0, -2)).rgb, c = src.Sample(s, uv + texel * float2(2, -2)).rgb;
    float3 d = src.Sample(s, uv + texel * float2(-1, -1)).rgb, e = src.Sample(s, uv + texel * float2(1, -1)).rgb;
    float3 f = src.Sample(s, uv + texel * float2(-2, 0)).rgb, g = src.Sample(s, uv).rgb, h = src.Sample(s, uv + texel * float2(2, 0)).rgb;
    float3 i = src.Sample(s, uv + texel * float2(-1, 1)).rgb, j = src.Sample(s, uv + texel * float2(1, 1)).rgb;
    float3 k = src.Sample(s, uv + texel * float2(-2, 2)).rgb, l = src.Sample(s, uv + texel * float2(0, 2)).rgb, m = src.Sample(s, uv + texel * float2(2, 2)).rgb;
    float3 g0 = KarisBonePassLinear((a + b + f + g) * 0.25), g1 = KarisBonePassLinear((b + c + g + h) * 0.25), g2 = KarisBonePassLinear((f + g + k + l) * 0.25), g3 = KarisBonePassLinear((g + h + l + m) * 0.25), g4 = KarisBonePassLinear((d + e + i + j) * 0.25);
    return g0 * 0.125 + g1 * 0.125 + g2 * 0.125 + g3 * 0.125 + g4 * 0.5;
}
float3 UpBonePassLinear(Texture2D src, SamplerState s, float2 uv, float2 texel, float radius) {
    float4 o = texel.xyxy * float4(1, 1, -1, 0) * radius;
    float3 sum = src.Sample(s, uv - o.xy).rgb + 2 * src.Sample(s, uv - o.wy).rgb + src.Sample(s, uv + o.zy).rgb;
    sum += 2 * src.Sample(s, uv - o.xw).rgb + 4 * src.Sample(s, uv).rgb + 2 * src.Sample(s, uv + o.xw).rgb;
    sum += src.Sample(s, uv - o.zy).rgb + 2 * src.Sample(s, uv + o.wy).rgb + src.Sample(s, uv + o.xy).rgb;
    return sum * (1.0 / 16.0);
}

static const float3 kSsaoKernelEntryPass[48] = {
    float3(-0.01375, 0.06692, 0.07302),
    float3(0.06328, 0.06528, 0.04257),
    float3(-0.03510, -0.09330, 0.01942),
    float3(0.09495, 0.04015, 0.00937),
    float3(-0.08528, 0.05668, 0.02836),
    float3(0.09550, -0.03647, 0.03998),
    float3(-0.02526, -0.10411, 0.03915),
    float3(-0.09825, -0.06661, 0.01022),
    float3(-0.01214, -0.00745, 0.12419),
    float3(0.00611, 0.03279, 0.12735),
    float3(-0.10769, 0.07634, 0.04375),
    float3(0.01965, 0.10457, 0.10182),
    float3(-0.10058, -0.05000, 0.10862),
    float3(0.02742, 0.14677, 0.07258),
    float3(-0.12035, -0.11742, 0.05388),
    float3(0.07535, -0.03756, 0.16797),
    float3(-0.13339, -0.07242, 0.13024),
    float3(0.10006, -0.06739, 0.17541),
    float3(-0.13697, -0.03906, 0.17620),
    float3(0.14857, -0.01366, 0.18928),
    float3(-0.13069, -0.10499, 0.19381),
    float3(-0.23189, -0.03337, 0.13872),
    float3(-0.05214, -0.20493, 0.19708),
    float3(0.24119, 0.13647, 0.13127),
    float3(-0.10181, -0.22578, 0.21044),
    float3(0.06469, 0.24699, 0.23074),
    float3(-0.06695, -0.21891, 0.28309),
    float3(-0.03786, -0.29117, 0.24866),
    float3(0.20087, 0.31290, 0.16366),
    float3(0.20170, 0.33867, 0.16806),
    float3(-0.30046, -0.31314, 0.12480),
    float3(0.25260, -0.09702, 0.39087),
    float3(0.15809, 0.02898, 0.47346),
    float3(0.12908, -0.37703, 0.34238),
    float3(-0.25399, 0.06309, 0.48552),
    float3(0.02555, 0.27906, 0.50611),
    float3(0.19246, -0.23556, 0.52441),
    float3(-0.31562, -0.00164, 0.55073),
    float3(0.56565, -0.33019, 0.10951),
    float3(0.59597, -0.12471, 0.33331),
    float3(0.51642, -0.47051, 0.19377),
    float3(-0.19094, 0.66222, 0.31227),
    float3(0.48140, 0.01431, 0.62504),
    float3(0.56444, -0.26704, 0.53499),
    float3(-0.59278, -0.46329, 0.40883),
    float3(-0.06286, -0.57562, 0.67721),
    float3(0.42589, 0.65606, 0.49671),
    float3(-0.08271, -0.64488, 0.71025)
};
float SsaoEntryPass(float2 uv, float3 viewPos, float3 viewNrm, float2 noiseScale) {
    float3 rv = gNoise.Sample(gPointWrap, uv * noiseScale).xyz * 2.0 - 1.0;
    float3 t = normalize(rv - viewNrm * dot(rv, viewNrm));
    float3x3 tbn = float3x3(t, cross(viewNrm, t), viewNrm);
    float occ = 0.0;
    [unroll]
    for (int i = 0; i < 48; ++i) {
        float3 sp = viewPos + mul(kSsaoKernelEntryPass[i], tbn) * 0.5;
        float4 pp = mul(gProj, float4(sp, 1.0));
        float2 suv = pp.xy / pp.w * float2(0.5, -0.5) + 0.5;
        float d = gLinearDepth.SampleLevel(gPointClamp, suv, 0);
        occ += (d <= sp.z - 0.04 ? 1.0 : 0.0) * smoothstep(0.0, 1.0, 0.75 / abs(viewPos.z - d));
    }
    return 1.0 - occ / 48.0;
}

struct FencePassExOut {
    float4 Albedo   : SV_Target0;
    float4 Normal   : SV_Target1;
    float4 Material : SV_Target2;
    float2 Velocity : SV_Target3;
};
float2 OctWrapFencePassEx(float2 v) { return (1.0 - abs(v.yx)) * float2(v.x >= 0 ? 1 : -1, v.y >= 0 ? 1 : -1); }
float2 OctEncodeFencePassEx(float3 n) {
    n /= (abs(n.x) + abs(n.y) + abs(n.z));
    n.xy = n.z >= 0 ? n.xy : OctWrapFencePassEx(n.xy);
    return n.xy * 0.5 + 0.5;
}
FencePassExOut MainFencePassEx(float4 pos : SV_Position, float3 nrm : NORMAL, float2 uv : TEXCOORD0, float4 curClip : TEXCOORD1, float4 prevClip : TEXCOORD2) {
    FencePassExOut o;
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(2.0, 1.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 1.05, albedo.a);
    o.Normal = float4(OctEncodeFencePassEx(n), saturate(gRoughnessScale * 1.0), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.0, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
    return o;
}

struct TokenPassStableOut {
    float4 Albedo   : SV_Target0;
    float4 Normal   : SV_Target1;
    float4 Material : SV_Target2;
    float2 Velocity : SV_Target3;
};
float2 OctWrapTokenPassStable(float2 v) { return (1.0 - abs(v.yx)) * float2(v.x >= 0 ? 1 : -1, v.y >= 0 ? 1 : -1); }
float2 OctEncodeTokenPassStable(float3 n) {
    n /= (abs(n.x) + abs(n.y) + abs(n.z));
    n.xy = n.z >= 0 ? n.xy : OctWrapTokenPassStable(n.xy);
    return n.xy * 0.5 + 0.5;
}
TokenPassStableOut MainTokenPassStable(float4 pos : SV_Position, float3 nrm : NORMAL, float2 uv : TEXCOORD0, float4 curClip : TEXCOORD1, float4 prevClip : TEXCOORD2) {
    TokenPassStableOut o;
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(2.0, 4.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 0.98, albedo.a);
    o.Normal = float4(OctEncodeTokenPassStable(n), saturate(gRoughnessScale * 0.9), 1.0);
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
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(2.0, 1.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 0.98, albedo.a);
    o.Normal = float4(OctEncodeCursorPass(n), saturate(gRoughnessScale * 1.0), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.25, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
    return o;
}

float3 AcesTilePass(float3 x) { return saturate((x * (2.373 * x + 0.047)) / (x * (2.332 * x + 0.527) + 0.127)); }
float3 HableTilePass(float3 x) {
    const float A = 0.143, B = 0.520, C = 0.113, D = 0.188, E = 0.021, F = 0.291;
    return ((x * (A * x + C * B) + D * E) / (x * (A * x + B) + D * F)) - E / F;
}
float3 TonemapTilePass(float3 hdr, float exposure, Texture3D lut, SamplerState s) {
    float3 c = hdr * exposure;
    c = lerp(AcesTilePass(c), HableTilePass(c) / HableTilePass(float3(10.71, 10.99, 11.98)), 0.24);
    c = pow(c, 1.0 / 2.2);
    return lut.Sample(s, c * (31.0 / 32.0) + 0.5 / 32.0).rgb;
}

struct SpanPassSparseOut {
    float4 Albedo   : SV_Target0;
    float4 Normal   : SV_Target1;
    float4 Material : SV_Target2;
    float2 Velocity : SV_Target3;
};
float2 OctWrapSpanPassSparse(float2 v) { return (1.0 - abs(v.yx)) * float2(v.x >= 0 ? 1 : -1, v.y >= 0 ? 1 : -1); }
float2 OctEncodeSpanPassSparse(float3 n) {
    n /= (abs(n.x) + abs(n.y) + abs(n.z));
    n.xy = n.z >= 0 ? n.xy : OctWrapSpanPassSparse(n.xy);
    return n.xy * 0.5 + 0.5;
}
SpanPassSparseOut MainSpanPassSparse(float4 pos : SV_Position, float3 nrm : NORMAL, float2 uv : TEXCOORD0, float4 curClip : TEXCOORD1, float4 prevClip : TEXCOORD2) {
    SpanPassSparseOut o;
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(2.0, 1.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 0.98, albedo.a);
    o.Normal = float4(OctEncodeSpanPassSparse(n), saturate(gRoughnessScale * 1.0), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.0, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
    return o;
}

struct ReplicaPassOrderedOut {
    float4 Albedo   : SV_Target0;
    float4 Normal   : SV_Target1;
    float4 Material : SV_Target2;
    float2 Velocity : SV_Target3;
};
float2 OctWrapReplicaPassOrdered(float2 v) { return (1.0 - abs(v.yx)) * float2(v.x >= 0 ? 1 : -1, v.y >= 0 ? 1 : -1); }
float2 OctEncodeReplicaPassOrdered(float3 n) {
    n /= (abs(n.x) + abs(n.y) + abs(n.z));
    n.xy = n.z >= 0 ? n.xy : OctWrapReplicaPassOrdered(n.xy);
    return n.xy * 0.5 + 0.5;
}
ReplicaPassOrderedOut MainReplicaPassOrdered(float4 pos : SV_Position, float3 nrm : NORMAL, float2 uv : TEXCOORD0, float4 curClip : TEXCOORD1, float4 prevClip : TEXCOORD2) {
    ReplicaPassOrderedOut o;
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(4.0, 4.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 0.98, albedo.a);
    o.Normal = float4(OctEncodeReplicaPassOrdered(n), saturate(gRoughnessScale * 0.9), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.0, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
    return o;
}

struct SocketPassSparseOut {
    float4 Albedo   : SV_Target0;
    float4 Normal   : SV_Target1;
    float4 Material : SV_Target2;
    float2 Velocity : SV_Target3;
};
float2 OctWrapSocketPassSparse(float2 v) { return (1.0 - abs(v.yx)) * float2(v.x >= 0 ? 1 : -1, v.y >= 0 ? 1 : -1); }
float2 OctEncodeSocketPassSparse(float3 n) {
    n /= (abs(n.x) + abs(n.y) + abs(n.z));
    n.xy = n.z >= 0 ? n.xy : OctWrapSocketPassSparse(n.xy);
    return n.xy * 0.5 + 0.5;
}
SocketPassSparseOut MainSocketPassSparse(float4 pos : SV_Position, float3 nrm : NORMAL, float2 uv : TEXCOORD0, float4 curClip : TEXCOORD1, float4 prevClip : TEXCOORD2) {
    SocketPassSparseOut o;
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(4.0, 4.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 1.05, albedo.a);
    o.Normal = float4(OctEncodeSocketPassSparse(n), saturate(gRoughnessScale * 0.9), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.25, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
    return o;
}

static const float2 kPoisson823C[64] = {
    float2(-0.08415, -0.55406), float2(-0.15608, -0.25758), float2(0.11114, -0.22334),
    float2(0.47156, -0.54824), float2(0.74869, 0.08873), float2(0.11577, -0.60603),
    float2(0.39095, -0.45326), float2(-0.66070, 0.63470), float2(-0.08671, -0.93201),
    float2(-0.17762, 0.22847), float2(-0.48349, 0.07294), float2(-0.59319, -0.11689),
    float2(-0.06169, 0.20376), float2(-0.56197, 0.70431), float2(-0.13310, -0.16303),
    float2(-0.12887, -0.78086), float2(0.26928, 0.07532), float2(-0.29793, 0.02220),
    float2(-0.42089, 0.16986), float2(-0.42286, 0.34870), float2(0.75129, 0.05975),
    float2(0.68189, -0.59516), float2(0.42746, 0.62544), float2(0.03213, -0.32896),
    float2(-0.17157, 0.14845), float2(-0.80718, 0.52925), float2(0.08200, -0.77488),
    float2(0.15114, -0.40994), float2(-0.12783, 0.11067), float2(-0.70890, -0.46080),
    float2(0.07465, 0.43175), float2(0.25311, -0.95090), float2(-0.22295, 0.37969),
    float2(-0.14882, 0.09215), float2(0.15398, 0.14575), float2(0.61744, -0.59267),
    float2(0.66697, 0.19698), float2(-0.34349, 0.73107), float2(-0.02739, 0.40940),
    float2(-0.00263, 0.02404), float2(0.32707, 0.06729), float2(-0.30801, -0.12688),
    float2(0.18940, 0.84761), float2(0.68898, 0.22102), float2(-0.69411, -0.56245),
    float2(0.54874, -0.06230), float2(-0.40184, 0.87777), float2(0.35760, -0.25490),
    float2(-0.43633, 0.63785), float2(-0.06596, 0.25971), float2(-0.80734, -0.33725),
    float2(0.84112, -0.47655), float2(0.01838, 0.05206), float2(-0.22202, 0.34167),
    float2(-0.63888, -0.33265), float2(0.39264, 0.08719), float2(-0.14861, -0.64285),
    float2(0.06471, -0.74909), float2(-0.04283, 0.78839), float2(-0.19757, 0.52635),
    float2(0.93882, -0.26629), float2(-0.86056, -0.00032), float2(-0.55253, 0.20451),
    float2(-0.71803, -0.00275)
};

float3 AcesRegionPassFast(float3 x) { return saturate((x * (2.575 * x + 0.018)) / (x * (2.407 * x + 0.561) + 0.125)); }
float3 HableRegionPassFast(float3 x) {
    const float A = 0.129, B = 0.514, C = 0.084, D = 0.210, E = 0.019, F = 0.319;
    return ((x * (A * x + C * B) + D * E) / (x * (A * x + B) + D * F)) - E / F;
}
float3 TonemapRegionPassFast(float3 hdr, float exposure, Texture3D lut, SamplerState s) {
    float3 c = hdr * exposure;
    c = lerp(AcesRegionPassFast(c), HableRegionPassFast(c) / HableRegionPassFast(float3(10.84, 10.17, 10.44)), 0.14);
    c = pow(c, 1.0 / 2.2);
    return lut.Sample(s, c * (31.0 / 32.0) + 0.5 / 32.0).rgb;
}

float3 AcesLanePass(float3 x) { return saturate((x * (2.599 * x + 0.034)) / (x * (2.447 * x + 0.534) + 0.128)); }
float3 HableLanePass(float3 x) {
    const float A = 0.130, B = 0.534, C = 0.094, D = 0.182, E = 0.022, F = 0.314;
    return ((x * (A * x + C * B) + D * E) / (x * (A * x + B) + D * F)) - E / F;
}
float3 TonemapLanePass(float3 hdr, float exposure, Texture3D lut, SamplerState s) {
    float3 c = hdr * exposure;
    c = lerp(AcesLanePass(c), HableLanePass(c) / HableLanePass(float3(10.55, 10.96, 11.96)), 0.45);
    c = pow(c, 1.0 / 2.2);
    return lut.Sample(s, c * (31.0 / 32.0) + 0.5 / 32.0).rgb;
}

