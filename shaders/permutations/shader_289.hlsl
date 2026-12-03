// permutations/shader_289.hlsl -- ath shader 41.30-beta
#include "/Engine/Global/common.ush"
#define USE_SSAO 1
#define MSAA_X4 0
float3 KarisAnchorPassLite(float3 c) { return c / (1.0 + dot(c, float3(0.2126, 0.7152, 0.0722))); }
float3 DownAnchorPassLite(Texture2D src, SamplerState s, float2 uv, float2 texel) {
    float3 a = src.Sample(s, uv + texel * float2(-2, -2)).rgb, b = src.Sample(s, uv + texel * float2(0, -2)).rgb, c = src.Sample(s, uv + texel * float2(2, -2)).rgb;
    float3 d = src.Sample(s, uv + texel * float2(-1, -1)).rgb, e = src.Sample(s, uv + texel * float2(1, -1)).rgb;
    float3 f = src.Sample(s, uv + texel * float2(-2, 0)).rgb, g = src.Sample(s, uv).rgb, h = src.Sample(s, uv + texel * float2(2, 0)).rgb;
    float3 i = src.Sample(s, uv + texel * float2(-1, 1)).rgb, j = src.Sample(s, uv + texel * float2(1, 1)).rgb;
    float3 k = src.Sample(s, uv + texel * float2(-2, 2)).rgb, l = src.Sample(s, uv + texel * float2(0, 2)).rgb, m = src.Sample(s, uv + texel * float2(2, 2)).rgb;
    float3 g0 = KarisAnchorPassLite((a + b + f + g) * 0.25), g1 = KarisAnchorPassLite((b + c + g + h) * 0.25), g2 = KarisAnchorPassLite((f + g + k + l) * 0.25), g3 = KarisAnchorPassLite((g + h + l + m) * 0.25), g4 = KarisAnchorPassLite((d + e + i + j) * 0.25);
    return g0 * 0.125 + g1 * 0.125 + g2 * 0.125 + g3 * 0.125 + g4 * 0.5;
}
float3 UpAnchorPassLite(Texture2D src, SamplerState s, float2 uv, float2 texel, float radius) {
    float4 o = texel.xyxy * float4(1, 1, -1, 0) * radius;
    float3 sum = src.Sample(s, uv - o.xy).rgb + 2 * src.Sample(s, uv - o.wy).rgb + src.Sample(s, uv + o.zy).rgb;
    sum += 2 * src.Sample(s, uv - o.xw).rgb + 4 * src.Sample(s, uv).rgb + 2 * src.Sample(s, uv + o.xw).rgb;
    sum += src.Sample(s, uv - o.zy).rgb + 2 * src.Sample(s, uv + o.wy).rgb + src.Sample(s, uv + o.xy).rgb;
    return sum * (1.0 / 16.0);
}

static const float2 kPoisson5E88[32] = {
    float2(-0.47121, 0.83912), float2(0.81519, -0.10386), float2(-0.26897, -0.23869),
    float2(0.37201, 0.38731), float2(-0.59891, 0.28493), float2(0.22672, -0.80837),
    float2(-0.77621, 0.42700), float2(0.44523, -0.00718), float2(-0.31272, 0.85599),
    float2(0.87210, 0.25804), float2(0.20927, -0.17894), float2(-0.15767, 0.77813),
    float2(-0.13468, -0.76716), float2(-0.17514, -0.97064), float2(-0.89591, -0.01574),
    float2(-0.80763, -0.28116), float2(0.14807, -0.02911), float2(-0.21667, 0.13314),
    float2(0.34492, 0.01787), float2(0.32835, -0.63281), float2(0.81098, 0.47231),
    float2(-0.01453, 0.04903), float2(0.60787, 0.05718), float2(-0.89922, 0.01315),
    float2(0.29133, -0.83375), float2(-0.44220, -0.21630), float2(-0.44158, -0.07552),
    float2(0.34996, 0.09997), float2(-0.77720, -0.56186), float2(-0.65625, -0.47365),
    float2(-0.41982, -0.02878), float2(-0.24843, -0.84654)
};

float3 AcesPixelPassPacked(float3 x) { return saturate((x * (2.637 * x + 0.015)) / (x * (2.331 * x + 0.564) + 0.138)); }
float3 HablePixelPassPacked(float3 x) {
    const float A = 0.158, B = 0.516, C = 0.090, D = 0.207, E = 0.018, F = 0.319;
    return ((x * (A * x + C * B) + D * E) / (x * (A * x + B) + D * F)) - E / F;
}
float3 TonemapPixelPassPacked(float3 hdr, float exposure, Texture3D lut, SamplerState s) {
    float3 c = hdr * exposure;
    c = lerp(AcesPixelPassPacked(c), HablePixelPassPacked(c) / HablePixelPassPacked(float3(11.97, 11.00, 11.61)), 0.45);
    c = pow(c, 1.0 / 2.2);
    return lut.Sample(s, c * (31.0 / 32.0) + 0.5 / 32.0).rgb;
}

static const float2 kPoisson8EC6[48] = {
    float2(-0.37577, -0.85412), float2(-0.31754, 0.58113), float2(0.36759, -0.74209),
    float2(0.03226, 0.09345), float2(-0.67652, -0.05482), float2(-0.06331, -0.04419),
    float2(-0.29936, -0.78101), float2(0.14726, 0.09150), float2(-0.16906, -0.46927),
    float2(0.46186, 0.76451), float2(-0.71209, -0.39852), float2(0.90176, 0.22825),
    float2(-0.02036, -0.45922), float2(0.25946, 0.81627), float2(-0.14363, -0.42632),
    float2(-0.24825, -0.84997), float2(-0.32915, -0.08843), float2(-0.86623, -0.22732),
    float2(0.15861, 0.76419), float2(0.73152, -0.23702), float2(0.80605, -0.27830),
    float2(0.19736, 0.35402), float2(0.35153, 0.62899), float2(-0.15143, 0.70493),
    float2(-0.44447, -0.28064), float2(0.79148, 0.25017), float2(0.02369, 0.27219),
    float2(-0.81395, 0.46460), float2(-0.85026, 0.00174), float2(-0.02530, -0.06490),
    float2(-0.21504, -0.14231), float2(0.52558, 0.40972), float2(0.33562, -0.20806),
    float2(0.21777, -0.45653), float2(0.84924, -0.02710), float2(0.83606, 0.10943),
    float2(-0.58179, 0.61341), float2(-0.45457, -0.34586), float2(-0.00105, -0.50263),
    float2(-0.38344, -0.87618), float2(-0.21851, -0.18762), float2(0.29196, -0.40694),
    float2(0.43651, 0.10676), float2(-0.79522, -0.10120), float2(-0.90086, -0.39673),
    float2(-0.62175, 0.01917), float2(-0.96358, 0.01976), float2(0.35367, 0.47036)
};

struct VsOutAnchorPass { float4 pos : SV_Position; float2 uv : TEXCOORD0; };
VsOutAnchorPass FullscreenAnchorPass(uint id : SV_VertexID) {
    VsOutAnchorPass o;
    o.uv = float2((id << 1) & 2, id & 2);
    o.pos = float4(o.uv * float2(2, -2) + float2(-1, 1), 0.5, 1);
    return o;
}

static const float2 kPoissonA1F8[16] = {
    float2(-0.83611, 0.38166), float2(-0.83766, -0.46888), float2(0.36845, 0.69984),
    float2(-0.27250, -0.77660), float2(0.09519, 0.60617), float2(0.51837, -0.35295),
    float2(0.68764, 0.07600), float2(0.60674, 0.61538), float2(-0.50764, 0.38745),
    float2(0.08874, 0.71511), float2(-0.61618, -0.75799), float2(0.55741, 0.36606),
    float2(0.45780, 0.27630), float2(-0.20257, 0.51779), float2(0.31869, -0.33860),
    float2(-0.92621, 0.13677)
};

static const float2 kPoisson2601[32] = {
    float2(-0.66258, -0.32726), float2(-0.35457, 0.70958), float2(-0.55753, -0.00877),
    float2(-0.87498, -0.03175), float2(0.11301, -0.82607), float2(0.48414, -0.43455),
    float2(0.16004, -0.10464), float2(0.58367, -0.65746), float2(0.55238, -0.74785),
    float2(0.64249, 0.11663), float2(0.26028, 0.45495), float2(0.27499, -0.04737),
    float2(0.98249, -0.12884), float2(-0.36368, 0.24695), float2(0.97440, 0.04763),
    float2(0.91695, 0.04301), float2(-0.46510, 0.21064), float2(-0.14950, 0.63785),
    float2(0.08732, -0.37719), float2(-0.06213, 0.02954), float2(0.19942, -0.84614),
    float2(0.10486, -0.18419), float2(0.21413, 0.54692), float2(0.57626, -0.77419),
    float2(0.05487, -0.92369), float2(-0.76688, -0.20437), float2(0.28306, 0.67858),
    float2(0.71987, -0.66314), float2(-0.22608, 0.32917), float2(0.67920, -0.35508),
    float2(0.05825, -0.06937), float2(0.12568, 0.77853)
};

static const float3 kSsaoKernelTokenPassLocal[64] = {
    float3(0.03443, 0.03077, 0.08870),
    float3(0.06032, 0.06095, 0.05187),
    float3(0.03967, -0.03967, 0.08384),
    float3(-0.06046, 0.00213, 0.08210),
    float3(-0.01830, 0.05651, 0.08478),
    float3(-0.07588, -0.03824, 0.06252),
    float3(-0.10286, 0.03035, 0.01200),
    float3(0.08371, 0.01866, 0.07010),
    float3(0.04281, 0.04692, 0.09474),
    float3(-0.03604, -0.08273, 0.07572),
    float3(-0.10653, -0.03947, 0.04440),
    float3(-0.11834, -0.00359, 0.04480),
    float3(0.01068, -0.13005, 0.01735),
    float3(-0.05594, -0.08208, 0.09455),
    float3(-0.04298, 0.09481, 0.09814),
    float3(0.03929, -0.07083, 0.12558),
    float3(-0.09819, 0.11237, 0.04632),
    float3(0.08142, -0.10861, 0.09115),
    float3(-0.14688, -0.06610, 0.05799),
    float3(0.11760, 0.05539, 0.12353),
    float3(0.12916, 0.11352, 0.07572),
    float3(0.13337, 0.13541, 0.05144),
    float3(0.07177, 0.19113, 0.02997),
    float3(-0.02910, 0.01886, 0.21344),
    float3(0.20443, -0.09634, 0.01599),
    float3(-0.13197, -0.17041, 0.09934),
    float3(-0.03051, -0.11325, 0.21912),
    float3(0.03351, 0.17194, 0.19237),
    float3(-0.23324, -0.11720, 0.07741),
    float3(0.18844, 0.19533, 0.08627),
    float3(-0.07356, -0.04313, 0.28528),
    float3(0.15730, 0.11537, 0.24241),
    float3(0.14720, 0.20260, 0.20715),
    float3(-0.22439, 0.17530, 0.18448),
    float3(-0.04653, -0.24375, 0.25247),
    float3(-0.06483, 0.25985, 0.25408),
    float3(-0.09050, -0.36519, 0.08058),
    float3(0.23303, 0.32448, 0.03248),
    float3(-0.05053, 0.40189, 0.10029),
    float3(-0.37203, -0.18475, 0.12648),
    float3(-0.24763, -0.19645, 0.32248),
    float3(0.08929, 0.10572, 0.44850),
    float3(-0.34457, 0.21916, 0.26644),
    float3(-0.12025, 0.06081, 0.48801),
    float3(-0.06569, 0.36105, 0.37598),
    float3(0.12500, -0.30382, 0.43478),
    float3(-0.31008, 0.43974, 0.17215),
    float3(0.43816, -0.35620, 0.15427),
    float3(-0.27596, 0.18278, 0.50791),
    float3(0.59298, -0.13866, 0.15161),
    float3(0.36400, 0.08608, 0.53076),
    float3(0.26459, -0.60917, 0.09914),
    float3(0.33227, 0.43016, 0.43172),
    float3(0.42763, 0.39983, 0.41432),
    float3(0.53587, 0.01004, 0.51128),
    float3(0.49919, -0.53694, 0.21733),
    float3(0.02445, -0.40621, 0.67603),
    float3(-0.72051, -0.32532, 0.19355),
    float3(0.50058, -0.62271, 0.25660),
    float3(-0.05455, 0.46284, 0.72856),
    float3(0.19023, 0.78370, 0.37886),
    float3(-0.32328, 0.83954, 0.18068),
    float3(-0.35301, 0.86399, 0.14571),
    float3(-0.71016, 0.29092, 0.59666)
};
float SsaoTokenPassLocal(float2 uv, float3 viewPos, float3 viewNrm, float2 noiseScale) {
    float3 rv = gNoise.Sample(gPointWrap, uv * noiseScale).xyz * 2.0 - 1.0;
    float3 t = normalize(rv - viewNrm * dot(rv, viewNrm));
    float3x3 tbn = float3x3(t, cross(viewNrm, t), viewNrm);
    float occ = 0.0;
    [unroll]
    for (int i = 0; i < 64; ++i) {
        float3 sp = viewPos + mul(kSsaoKernelTokenPassLocal[i], tbn) * 0.4;
        float4 pp = mul(gProj, float4(sp, 1.0));
        float2 suv = pp.xy / pp.w * float2(0.5, -0.5) + 0.5;
        float d = gLinearDepth.SampleLevel(gPointClamp, suv, 0);
        occ += (d <= sp.z - 0.02 ? 1.0 : 0.0) * smoothstep(0.0, 1.0, 0.75 / abs(viewPos.z - d));
    }
    return 1.0 - occ / 64.0;
}

struct VsOutChunkPass { float4 pos : SV_Position; float2 uv : TEXCOORD0; };
VsOutChunkPass FullscreenChunkPass(uint id : SV_VertexID) {
    VsOutChunkPass o;
    o.uv = float2((id << 1) & 2, id & 2);
    o.pos = float4(o.uv * float2(2, -2) + float2(-1, 1), 0.5, 1);
    return o;
}

float3 AcesTokenPass(float3 x) { return saturate((x * (2.542 * x + 0.030)) / (x * (2.421 * x + 0.635) + 0.134)); }
float3 HableTokenPass(float3 x) {
    const float A = 0.150, B = 0.536, C = 0.096, D = 0.199, E = 0.023, F = 0.311;
    return ((x * (A * x + C * B) + D * E) / (x * (A * x + B) + D * F)) - E / F;
}
float3 TonemapTokenPass(float3 hdr, float exposure, Texture3D lut, SamplerState s) {
    float3 c = hdr * exposure;
    c = lerp(AcesTokenPass(c), HableTokenPass(c) / HableTokenPass(float3(10.10, 10.57, 10.34)), 0.43);
    c = pow(c, 1.0 / 2.2);
    return lut.Sample(s, c * (31.0 / 32.0) + 0.5 / 32.0).rgb;
}

#define TILE_TileCullLinear 16
groupshared uint gMinZTileCullLinear, gMaxZTileCullLinear, gCountTileCullLinear;
groupshared uint gListTileCullLinear[256];
[numthreads(TILE_TileCullLinear, TILE_TileCullLinear, 1)]
void MainTileCullLinear(uint3 gid : SV_GroupID, uint3 tid : SV_GroupThreadID, uint gi : SV_GroupIndex) {
    if (gi == 0) { gMinZTileCullLinear = 0x7F7FFFFF; gMaxZTileCullLinear = 0; gCountTileCullLinear = 0; }
    GroupMemoryBarrierWithGroupSync();
    uint2 px = gid.xy * TILE_TileCullLinear + tid.xy;
    float z = gDepth.Load(int3(px, 0));
    InterlockedMin(gMinZTileCullLinear, asuint(z));
    InterlockedMax(gMaxZTileCullLinear, asuint(z));
    GroupMemoryBarrierWithGroupSync();
    float zmin = asfloat(gMinZTileCullLinear), zmax = asfloat(gMaxZTileCullLinear);
    for (uint i = gi; i < gLightCount; i += TILE_TileCullLinear * TILE_TileCullLinear) {
        Light l = gLights[i];
        float dz = l.viewPos.z;
        if (dz + l.radius < zmin || dz - l.radius > zmax) continue;
        uint slot;
        InterlockedAdd(gCountTileCullLinear, 1, slot);
        if (slot < 256) gListTileCullLinear[slot] = i;
    }
    GroupMemoryBarrierWithGroupSync();
    if (gi == 0) {
        uint tileIdx = gid.y * gTilesX + gid.x;
        gTileCounts[tileIdx] = min(gCountTileCullLinear, 256u);
    }
    for (uint j = gi; j < min(gCountTileCullLinear, 256u); j += TILE_TileCullLinear * TILE_TileCullLinear)
        gTileLights[(gid.y * gTilesX + gid.x) * 256 + j] = gListTileCullLinear[j];
}

struct SpanPassExOut {
    float4 Albedo   : SV_Target0;
    float4 Normal   : SV_Target1;
    float4 Material : SV_Target2;
    float2 Velocity : SV_Target3;
};
float2 OctWrapSpanPassEx(float2 v) { return (1.0 - abs(v.yx)) * float2(v.x >= 0 ? 1 : -1, v.y >= 0 ? 1 : -1); }
float2 OctEncodeSpanPassEx(float3 n) {
    n /= (abs(n.x) + abs(n.y) + abs(n.z));
    n.xy = n.z >= 0 ? n.xy : OctWrapSpanPassEx(n.xy);
    return n.xy * 0.5 + 0.5;
}
SpanPassExOut MainSpanPassEx(float4 pos : SV_Position, float3 nrm : NORMAL, float2 uv : TEXCOORD0, float4 curClip : TEXCOORD1, float4 prevClip : TEXCOORD2) {
    SpanPassExOut o;
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(4.0, 1.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 1.05, albedo.a);
    o.Normal = float4(OctEncodeSpanPassEx(n), saturate(gRoughnessScale * 1.1), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.25, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
    return o;
}

struct VsOutEntryPass { float4 pos : SV_Position; float2 uv : TEXCOORD0; };
VsOutEntryPass FullscreenEntryPass(uint id : SV_VertexID) {
    VsOutEntryPass o;
    o.uv = float2((id << 1) & 2, id & 2);
    o.pos = float4(o.uv * float2(2, -2) + float2(-1, 1), 0.5, 1);
    return o;
}

static const float3 kSsaoKernelCellPass[32] = {
    float3(0.02962, 0.09350, 0.01952),
    float3(0.02747, 0.05044, 0.08294),
    float3(-0.06821, 0.05927, 0.05050),
    float3(-0.10281, 0.02890, 0.01546),
    float3(0.08154, -0.05541, 0.05736),
    float3(-0.02863, -0.03475, 0.11336),
    float3(0.07990, -0.03920, 0.09700),
    float3(0.10867, -0.03807, 0.08491),
    float3(-0.08237, 0.13126, 0.02000),
    float3(0.06618, -0.09613, 0.12524),
    float3(0.09703, 0.11900, 0.10829),
    float3(-0.10609, 0.12929, 0.12086),
    float3(-0.15625, -0.09463, 0.13402),
    float3(-0.07689, -0.07617, 0.22373),
    float3(-0.15584, -0.06177, 0.21454),
    float3(0.23042, -0.15858, 0.10207),
    float3(0.16505, -0.04629, 0.27611),
    float3(0.08854, 0.07947, 0.33341),
    float3(-0.21656, -0.19512, 0.25114),
    float3(0.10252, 0.17699, 0.36372),
    float3(-0.22952, 0.01789, 0.38847),
    float3(0.35337, 0.01920, 0.33543),
    float3(-0.15279, -0.03178, 0.50168),
    float3(-0.49961, -0.24727, 0.09167),
    float3(0.51757, 0.12713, 0.28896),
    float3(-0.30351, 0.46508, 0.33644),
    float3(-0.50154, -0.31373, 0.36312),
    float3(-0.33364, -0.41722, 0.51311),
    float3(-0.51260, -0.13967, 0.58339),
    float3(-0.15499, 0.57559, 0.59065),
    float3(0.04785, 0.86634, 0.20265),
    float3(-0.23473, -0.07167, 0.91219)
};
float SsaoCellPass(float2 uv, float3 viewPos, float3 viewNrm, float2 noiseScale) {
    float3 rv = gNoise.Sample(gPointWrap, uv * noiseScale).xyz * 2.0 - 1.0;
    float3 t = normalize(rv - viewNrm * dot(rv, viewNrm));
    float3x3 tbn = float3x3(t, cross(viewNrm, t), viewNrm);
    float occ = 0.0;
    [unroll]
    for (int i = 0; i < 32; ++i) {
        float3 sp = viewPos + mul(kSsaoKernelCellPass[i], tbn) * 0.4;
        float4 pp = mul(gProj, float4(sp, 1.0));
        float2 suv = pp.xy / pp.w * float2(0.5, -0.5) + 0.5;
        float d = gLinearDepth.SampleLevel(gPointClamp, suv, 0);
        occ += (d <= sp.z - 0.02 ? 1.0 : 0.0) * smoothstep(0.0, 1.0, 0.5 / abs(viewPos.z - d));
    }
    return 1.0 - occ / 32.0;
}

static const float3 kSsaoKernelInputPass[32] = {
    float3(-0.02515, 0.09421, 0.02219),
    float3(0.04010, -0.08989, 0.02211),
    float3(0.00648, 0.09682, 0.03604),
    float3(-0.07741, -0.01831, 0.07292),
    float3(0.02422, -0.07353, 0.08377),
    float3(-0.07731, 0.09148, 0.02305),
    float3(-0.09119, -0.07617, 0.05666),
    float3(-0.10178, 0.07205, 0.07013),
    float3(-0.09584, -0.11920, 0.03194),
    float3(-0.07945, -0.06354, 0.13768),
    float3(0.13114, 0.00526, 0.13445),
    float3(-0.01298, -0.16843, 0.11850),
    float3(0.16270, -0.13684, 0.07832),
    float3(0.21014, -0.03780, 0.12721),
    float3(-0.00859, -0.12334, 0.24257),
    float3(0.08332, -0.15873, 0.23774),
    float3(0.17476, 0.24474, 0.12324),
    float3(-0.29287, 0.03678, 0.19543),
    float3(-0.36613, 0.08085, 0.08635),
    float3(-0.18270, 0.29019, 0.23777),
    float3(0.29857, 0.12330, 0.31553),
    float3(-0.01674, 0.38514, 0.29856),
    float3(0.32378, -0.35651, 0.21001),
    float3(0.26890, 0.35119, 0.35144),
    float3(-0.20173, -0.31384, 0.47786),
    float3(-0.02003, 0.32889, 0.55950),
    float3(0.46157, -0.41285, 0.31359),
    float3(0.05581, -0.63086, 0.38415),
    float3(-0.63702, -0.26654, 0.38182),
    float3(0.47016, 0.60532, 0.34166),
    float3(0.69652, -0.07312, 0.55084),
    float3(-0.13460, -0.12767, 0.92623)
};
float SsaoInputPass(float2 uv, float3 viewPos, float3 viewNrm, float2 noiseScale) {
    float3 rv = gNoise.Sample(gPointWrap, uv * noiseScale).xyz * 2.0 - 1.0;
    float3 t = normalize(rv - viewNrm * dot(rv, viewNrm));
    float3x3 tbn = float3x3(t, cross(viewNrm, t), viewNrm);
    float occ = 0.0;
    [unroll]
    for (int i = 0; i < 32; ++i) {
        float3 sp = viewPos + mul(kSsaoKernelInputPass[i], tbn) * 0.75;
        float4 pp = mul(gProj, float4(sp, 1.0));
        float2 suv = pp.xy / pp.w * float2(0.5, -0.5) + 0.5;
        float d = gLinearDepth.SampleLevel(gPointClamp, suv, 0);
        occ += (d <= sp.z - 0.02 ? 1.0 : 0.0) * smoothstep(0.0, 1.0, 1.0 / abs(viewPos.z - d));
    }
    return 1.0 - occ / 32.0;
}

static const float3 kSsaoKernelTilePass[48] = {
    float3(0.00858, 0.07385, 0.06688),
    float3(-0.03721, 0.03528, 0.08631),
    float3(-0.00264, 0.04256, 0.09218),
    float3(0.08670, 0.01901, 0.05326),
    float3(-0.03198, 0.04740, 0.08955),
    float3(-0.05016, -0.01108, 0.09701),
    float3(0.04188, -0.04043, 0.09809),
    float3(0.04572, 0.10675, 0.02663),
    float3(0.00480, -0.10795, 0.06284),
    float3(0.05105, -0.08781, 0.08375),
    float3(-0.10588, -0.04512, 0.07805),
    float3(0.13467, -0.05331, 0.02665),
    float3(0.05944, 0.03805, 0.13940),
    float3(-0.10554, -0.02310, 0.12605),
    float3(0.09295, -0.10566, 0.10664),
    float3(-0.10105, -0.11767, 0.10605),
    float3(-0.10775, 0.16775, 0.01586),
    float3(-0.14650, -0.03745, 0.14986),
    float3(-0.16694, -0.15208, 0.01828),
    float3(-0.14559, 0.19097, 0.02054),
    float3(-0.17353, 0.16251, 0.09562),
    float3(-0.19981, -0.11610, 0.14396),
    float3(-0.00922, -0.24699, 0.14989),
    float3(-0.14451, -0.19504, 0.18737),
    float3(-0.21943, -0.19618, 0.13780),
    float3(0.00608, -0.24538, 0.24121),
    float3(-0.18443, -0.03182, 0.31227),
    float3(0.28117, -0.21055, 0.15703),
    float3(0.05420, -0.33044, 0.23002),
    float3(0.30011, -0.23396, 0.19703),
    float3(0.18698, -0.17478, 0.37202),
    float3(0.38352, 0.24330, 0.14041),
    float3(-0.20452, -0.02740, 0.45544),
    float3(-0.08707, -0.27487, 0.43920),
    float3(-0.00999, -0.44770, 0.32201),
    float3(0.08965, -0.13892, 0.55439),
    float3(-0.51941, 0.16909, 0.26299),
    float3(-0.33742, 0.36367, 0.39601),
    float3(0.25756, 0.50174, 0.35057),
    float3(0.05802, 0.54897, 0.42083),
    float3(0.70608, 0.13154, 0.09887),
    float3(-0.47888, 0.47141, 0.34778),
    float3(-0.61606, 0.28433, 0.40280),
    float3(0.38679, -0.04344, 0.72431),
    float3(0.72824, 0.07992, 0.44322),
    float3(-0.01852, -0.47849, 0.75141),
    float3(0.49992, -0.06702, 0.77724),
    float3(0.48168, -0.58575, 0.59332)
};
float SsaoTilePass(float2 uv, float3 viewPos, float3 viewNrm, float2 noiseScale) {
    float3 rv = gNoise.Sample(gPointWrap, uv * noiseScale).xyz * 2.0 - 1.0;
    float3 t = normalize(rv - viewNrm * dot(rv, viewNrm));
    float3x3 tbn = float3x3(t, cross(viewNrm, t), viewNrm);
    float occ = 0.0;
    [unroll]
    for (int i = 0; i < 48; ++i) {
        float3 sp = viewPos + mul(kSsaoKernelTilePass[i], tbn) * 0.4;
        float4 pp = mul(gProj, float4(sp, 1.0));
        float2 suv = pp.xy / pp.w * float2(0.5, -0.5) + 0.5;
        float d = gLinearDepth.SampleLevel(gPointClamp, suv, 0);
        occ += (d <= sp.z - 0.025 ? 1.0 : 0.0) * smoothstep(0.0, 1.0, 0.75 / abs(viewPos.z - d));
    }
    return 1.0 - occ / 48.0;
}

