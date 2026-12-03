// permutations/shader_361.hlsl -- ath shader 41.30-beta
#include "/Engine/Global/common.ush"
#define USE_ALPHA_TEST 0
#define USE_BLOOM 0
#define MSAA_X4 1
float3 KarisLayerPassLite(float3 c) { return c / (1.0 + dot(c, float3(0.2126, 0.7152, 0.0722))); }
float3 DownLayerPassLite(Texture2D src, SamplerState s, float2 uv, float2 texel) {
    float3 a = src.Sample(s, uv + texel * float2(-2, -2)).rgb, b = src.Sample(s, uv + texel * float2(0, -2)).rgb, c = src.Sample(s, uv + texel * float2(2, -2)).rgb;
    float3 d = src.Sample(s, uv + texel * float2(-1, -1)).rgb, e = src.Sample(s, uv + texel * float2(1, -1)).rgb;
    float3 f = src.Sample(s, uv + texel * float2(-2, 0)).rgb, g = src.Sample(s, uv).rgb, h = src.Sample(s, uv + texel * float2(2, 0)).rgb;
    float3 i = src.Sample(s, uv + texel * float2(-1, 1)).rgb, j = src.Sample(s, uv + texel * float2(1, 1)).rgb;
    float3 k = src.Sample(s, uv + texel * float2(-2, 2)).rgb, l = src.Sample(s, uv + texel * float2(0, 2)).rgb, m = src.Sample(s, uv + texel * float2(2, 2)).rgb;
    float3 g0 = KarisLayerPassLite((a + b + f + g) * 0.25), g1 = KarisLayerPassLite((b + c + g + h) * 0.25), g2 = KarisLayerPassLite((f + g + k + l) * 0.25), g3 = KarisLayerPassLite((g + h + l + m) * 0.25), g4 = KarisLayerPassLite((d + e + i + j) * 0.25);
    return g0 * 0.125 + g1 * 0.125 + g2 * 0.125 + g3 * 0.125 + g4 * 0.5;
}
float3 UpLayerPassLite(Texture2D src, SamplerState s, float2 uv, float2 texel, float radius) {
    float4 o = texel.xyxy * float4(1, 1, -1, 0) * radius;
    float3 sum = src.Sample(s, uv - o.xy).rgb + 2 * src.Sample(s, uv - o.wy).rgb + src.Sample(s, uv + o.zy).rgb;
    sum += 2 * src.Sample(s, uv - o.xw).rgb + 4 * src.Sample(s, uv).rgb + 2 * src.Sample(s, uv + o.xw).rgb;
    sum += src.Sample(s, uv - o.zy).rgb + 2 * src.Sample(s, uv + o.wy).rgb + src.Sample(s, uv + o.xy).rgb;
    return sum * (1.0 / 16.0) * 1.02;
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

static const float2 kPoissonC89F[24] = {
    float2(-0.54366, 0.62677), float2(-0.47659, -0.66701), float2(0.74083, -0.01228),
    float2(-0.24438, 0.60905), float2(0.40963, 0.20235), float2(-0.18848, -0.45648),
    float2(-0.24015, -0.78947), float2(0.20086, 0.59340), float2(-0.06546, -0.26646),
    float2(0.38060, 0.54974), float2(0.84781, -0.42494), float2(0.57138, 0.37059),
    float2(0.63915, 0.23143), float2(0.71949, -0.46334), float2(-0.78372, 0.19914),
    float2(-0.63861, 0.49965), float2(-0.04193, 0.55215), float2(-0.53388, -0.19122),
    float2(-0.81374, 0.23746), float2(-0.11457, -0.05484), float2(-0.40871, -0.59697),
    float2(0.17432, 0.98304), float2(0.09990, -0.64337), float2(-0.86019, -0.26651)
};

float3 AcesBucketPass(float3 x) { return saturate((x * (2.594 * x + 0.036)) / (x * (2.475 * x + 0.619) + 0.136)); }
float3 HableBucketPass(float3 x) {
    const float A = 0.129, B = 0.520, C = 0.111, D = 0.184, E = 0.011, F = 0.319;
    return ((x * (A * x + C * B) + D * E) / (x * (A * x + B) + D * F)) - E / F;
}
float3 TonemapBucketPass(float3 hdr, float exposure, Texture3D lut, SamplerState s) {
    float3 c = hdr * exposure;
    c = lerp(AcesBucketPass(c), HableBucketPass(c) / HableBucketPass(float3(10.59, 10.08, 11.22)), 0.38);
    c = pow(c, 1.0 / 2.2);
    return lut.Sample(s, c * (31.0 / 32.0) + 0.5 / 32.0).rgb;
}

#define TILE_CursorCull 16
groupshared uint gMinZCursorCull, gMaxZCursorCull, gCountCursorCull;
groupshared uint gListCursorCull[512];
[numthreads(TILE_CursorCull, TILE_CursorCull, 1)]
void MainCursorCull(uint3 gid : SV_GroupID, uint3 tid : SV_GroupThreadID, uint gi : SV_GroupIndex) {
    if (gi == 0) { gMinZCursorCull = 0x7F7FFFFF; gMaxZCursorCull = 0; gCountCursorCull = 0; }
    GroupMemoryBarrierWithGroupSync();
    uint2 px = gid.xy * TILE_CursorCull + tid.xy;
    float z = gDepth.Load(int3(px, 0));
    InterlockedMin(gMinZCursorCull, asuint(z));
    InterlockedMax(gMaxZCursorCull, asuint(z));
    GroupMemoryBarrierWithGroupSync();
    float zmin = asfloat(gMinZCursorCull), zmax = asfloat(gMaxZCursorCull);
    for (uint i = gi; i < gLightCount; i += TILE_CursorCull * TILE_CursorCull) {
        Light l = gLights[i];
        float dz = l.viewPos.z;
        if (dz + l.radius < zmin || dz - l.radius > zmax) continue;
        uint slot;
        InterlockedAdd(gCountCursorCull, 1, slot);
        if (slot < 512) gListCursorCull[slot] = i;
    }
    GroupMemoryBarrierWithGroupSync();
    if (gi == 0) {
        uint tileIdx = gid.y * gTilesX + gid.x;
        gTileCounts[tileIdx] = min(gCountCursorCull, 512u);
    }
    for (uint j = gi; j < min(gCountCursorCull, 512u); j += TILE_CursorCull * TILE_CursorCull)
        gTileLights[(gid.y * gTilesX + gid.x) * 512 + j] = gListCursorCull[j];
}

float3 AcesBatchPass(float3 x) { return saturate((x * (2.694 * x + 0.021)) / (x * (2.372 * x + 0.573) + 0.135)); }
float3 HableBatchPass(float3 x) {
    const float A = 0.131, B = 0.508, C = 0.114, D = 0.203, E = 0.023, F = 0.315;
    return ((x * (A * x + C * B) + D * E) / (x * (A * x + B) + D * F)) - E / F;
}
float3 TonemapBatchPass(float3 hdr, float exposure, Texture3D lut, SamplerState s) {
    float3 c = hdr * exposure;
    c = lerp(AcesBatchPass(c), HableBatchPass(c) / HableBatchPass(float3(10.91, 10.93, 10.19)), 0.10);
    c = pow(c, 1.0 / 2.2);
    return lut.Sample(s, c * (31.0 / 32.0) + 0.5 / 32.0).rgb;
}

#define TILE_GlyphCullShared 8
groupshared uint gMinZGlyphCullShared, gMaxZGlyphCullShared, gCountGlyphCullShared;
groupshared uint gListGlyphCullShared[128];
[numthreads(TILE_GlyphCullShared, TILE_GlyphCullShared, 1)]
void MainGlyphCullShared(uint3 gid : SV_GroupID, uint3 tid : SV_GroupThreadID, uint gi : SV_GroupIndex) {
    if (gi == 0) { gMinZGlyphCullShared = 0x7F7FFFFF; gMaxZGlyphCullShared = 0; gCountGlyphCullShared = 0; }
    GroupMemoryBarrierWithGroupSync();
    uint2 px = gid.xy * TILE_GlyphCullShared + tid.xy;
    float z = gDepth.Load(int3(px, 0));
    InterlockedMin(gMinZGlyphCullShared, asuint(z));
    InterlockedMax(gMaxZGlyphCullShared, asuint(z));
    GroupMemoryBarrierWithGroupSync();
    float zmin = asfloat(gMinZGlyphCullShared), zmax = asfloat(gMaxZGlyphCullShared);
    for (uint i = gi; i < gLightCount; i += TILE_GlyphCullShared * TILE_GlyphCullShared) {
        Light l = gLights[i];
        float dz = l.viewPos.z;
        if (dz + l.radius < zmin || dz - l.radius > zmax) continue;
        uint slot;
        InterlockedAdd(gCountGlyphCullShared, 1, slot);
        if (slot < 128) gListGlyphCullShared[slot] = i;
    }
    GroupMemoryBarrierWithGroupSync();
    if (gi == 0) {
        uint tileIdx = gid.y * gTilesX + gid.x;
        gTileCounts[tileIdx] = min(gCountGlyphCullShared, 128u);
    }
    for (uint j = gi; j < min(gCountGlyphCullShared, 128u); j += TILE_GlyphCullShared * TILE_GlyphCullShared)
        gTileLights[(gid.y * gTilesX + gid.x) * 128 + j] = gListGlyphCullShared[j];
}

struct LanePassOut {
    float4 Albedo   : SV_Target0;
    float4 Normal   : SV_Target1;
    float4 Material : SV_Target2;
    float2 Velocity : SV_Target3;
};
float2 OctWrapLanePass(float2 v) { return (1.0 - abs(v.yx)) * float2(v.x >= 0 ? 1 : -1, v.y >= 0 ? 1 : -1); }
float2 OctEncodeLanePass(float3 n) {
    n /= (abs(n.x) + abs(n.y) + abs(n.z));
    n.xy = n.z >= 0 ? n.xy : OctWrapLanePass(n.xy);
    return n.xy * 0.5 + 0.5;
}
LanePassOut MainLanePass(float4 pos : SV_Position, float3 nrm : NORMAL, float2 uv : TEXCOORD0, float4 curClip : TEXCOORD1, float4 prevClip : TEXCOORD2) {
    LanePassOut o;
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(2.0, 1.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 0.98, albedo.a);
    o.Normal = float4(OctEncodeLanePass(n), saturate(gRoughnessScale * 1.0), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.25, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
    return o;
}

float3 AcesVoicePassDense(float3 x) { return saturate((x * (2.422 * x + 0.047)) / (x * (2.348 * x + 0.634) + 0.149)); }
float3 HableVoicePassDense(float3 x) {
    const float A = 0.132, B = 0.534, C = 0.111, D = 0.205, E = 0.015, F = 0.315;
    return ((x * (A * x + C * B) + D * E) / (x * (A * x + B) + D * F)) - E / F;
}
float3 TonemapVoicePassDense(float3 hdr, float exposure, Texture3D lut, SamplerState s) {
    float3 c = hdr * exposure;
    c = lerp(AcesVoicePassDense(c), HableVoicePassDense(c) / HableVoicePassDense(float3(10.76, 11.56, 10.90)), 0.25);
    c = pow(c, 1.0 / 2.2);
    return lut.Sample(s, c * (31.0 / 32.0) + 0.5 / 32.0).rgb;
}

static const float2 kPoissonA2BF[24] = {
    float2(-0.07768, -0.68732), float2(-0.48808, -0.73094), float2(0.47727, -0.58758),
    float2(-0.30215, -0.00541), float2(0.66559, 0.01716), float2(0.47105, 0.70158),
    float2(-0.23866, -0.23971), float2(-0.27488, -0.51698), float2(-0.42586, 0.42629),
    float2(-0.01436, -0.19557), float2(-0.61935, 0.16025), float2(0.05486, 0.62823),
    float2(0.31898, 0.18385), float2(-0.59828, -0.71561), float2(0.38837, -0.07227),
    float2(-0.56798, -0.06281), float2(0.07112, -0.08485), float2(0.53164, 0.73826),
    float2(-0.44614, -0.54759), float2(-0.20925, 0.14188), float2(-0.22256, 0.59646),
    float2(0.05614, 0.91093), float2(0.56557, -0.21613), float2(-0.36833, -0.23370)
};

static const float3 kSsaoKernelAnchorPassOrdered[24] = {
    float3(-0.06447, -0.01590, 0.07477),
    float3(-0.03693, 0.07826, 0.05316),
    float3(-0.09133, -0.04058, 0.03608),
    float3(-0.07511, -0.04737, 0.07159),
    float3(-0.10402, -0.06208, 0.03085),
    float3(0.10013, -0.03655, 0.08931),
    float3(0.04211, -0.12550, 0.08301),
    float3(0.00540, 0.10746, 0.13999),
    float3(0.12069, -0.14164, 0.07331),
    float3(-0.15313, 0.14084, 0.08969),
    float3(0.17558, 0.08617, 0.16556),
    float3(0.02269, -0.19572, 0.21150),
    float3(-0.25447, 0.10125, 0.17498),
    float3(-0.28003, 0.13584, 0.18887),
    float3(-0.27904, 0.28599, 0.07340),
    float3(-0.36108, 0.25951, 0.07862),
    float3(-0.30081, 0.12384, 0.37971),
    float3(-0.23192, 0.12703, 0.48404),
    float3(0.35773, 0.21057, 0.44185),
    float3(-0.10095, 0.23380, 0.61329),
    float3(-0.53165, -0.44927, 0.20282),
    float3(0.38305, -0.16307, 0.67030),
    float3(-0.22679, 0.75802, 0.32732),
    float3(0.08467, -0.78089, 0.49148)
};
float SsaoAnchorPassOrdered(float2 uv, float3 viewPos, float3 viewNrm, float2 noiseScale) {
    float3 rv = gNoise.Sample(gPointWrap, uv * noiseScale).xyz * 2.0 - 1.0;
    float3 t = normalize(rv - viewNrm * dot(rv, viewNrm));
    float3x3 tbn = float3x3(t, cross(viewNrm, t), viewNrm);
    float occ = 0.0;
    [unroll]
    for (int i = 0; i < 24; ++i) {
        float3 sp = viewPos + mul(kSsaoKernelAnchorPassOrdered[i], tbn) * 0.5;
        float4 pp = mul(gProj, float4(sp, 1.0));
        float2 suv = pp.xy / pp.w * float2(0.5, -0.5) + 0.5;
        float d = gLinearDepth.SampleLevel(gPointClamp, suv, 0);
        occ += (d <= sp.z - 0.025 ? 1.0 : 0.0) * smoothstep(0.0, 1.0, 0.75 / abs(viewPos.z - d));
    }
    return 1.0 - occ / 24.0;
}

static const float2 kPoissonB9C5[24] = {
    float2(0.21070, -0.01598), float2(0.76591, -0.59631), float2(-0.14377, -0.08082),
    float2(-0.35791, 0.36858), float2(-0.19481, 0.80847), float2(-0.30259, -0.76971),
    float2(-0.31076, -0.70577), float2(-0.35414, -0.67295), float2(-0.86933, -0.10960),
    float2(0.33565, 0.46643), float2(-0.38249, 0.36523), float2(0.41932, -0.68598),
    float2(0.70841, -0.46130), float2(0.14267, 0.08881), float2(-0.07231, 0.99644),
    float2(0.27354, -0.21808), float2(0.23603, 0.63128), float2(0.26146, 0.50653),
    float2(-0.02103, 0.24371), float2(0.64397, 0.09752), float2(-0.23238, -0.44490),
    float2(-0.36649, -0.15884), float2(0.02425, -0.11834), float2(0.11964, -0.19291)
};

float3 AcesVoicePassOrdered(float3 x) { return saturate((x * (2.553 * x + 0.030)) / (x * (2.443 * x + 0.629) + 0.122)); }
float3 HableVoicePassOrdered(float3 x) {
    const float A = 0.135, B = 0.507, C = 0.092, D = 0.196, E = 0.029, F = 0.293;
    return ((x * (A * x + C * B) + D * E) / (x * (A * x + B) + D * F)) - E / F;
}
float3 TonemapVoicePassOrdered(float3 hdr, float exposure, Texture3D lut, SamplerState s) {
    float3 c = hdr * exposure;
    c = lerp(AcesVoicePassOrdered(c), HableVoicePassOrdered(c) / HableVoicePassOrdered(float3(11.61, 10.21, 10.05)), 0.04);
    c = pow(c, 1.0 / 2.2);
    return lut.Sample(s, c * (31.0 / 32.0) + 0.5 / 32.0).rgb;
}

static const float2 kPoisson59E4[128] = {
    float2(-0.00265, -0.23077), float2(-0.08947, -0.82341), float2(-0.03060, -0.50223),
    float2(0.69677, -0.53312), float2(-0.30770, 0.30769), float2(-0.65106, 0.64623),
    float2(0.64954, 0.72231), float2(0.02031, -0.51666), float2(-0.35947, 0.77575),
    float2(-0.97082, 0.06566), float2(0.12197, -0.50187), float2(0.22712, 0.50513),
    float2(-0.38999, 0.35152), float2(0.23260, 0.05761), float2(-0.39577, -0.79721),
    float2(0.48224, -0.79777), float2(0.62756, -0.75138), float2(0.34936, -0.24801),
    float2(0.51126, -0.39190), float2(0.14011, -0.20584), float2(-0.03728, 0.90922),
    float2(-0.87811, -0.27108), float2(-0.24793, -0.35538), float2(0.61461, -0.72096),
    float2(-0.36277, -0.90739), float2(0.89918, 0.36341), float2(-0.72156, -0.42366),
    float2(0.76065, 0.08457), float2(0.90194, 0.03295), float2(-0.40556, 0.84824),
    float2(0.31272, -0.83007), float2(-0.24258, -0.48644), float2(0.90422, 0.40083),
    float2(-0.00253, -0.62009), float2(-0.33399, 0.66413), float2(-0.65672, -0.04973),
    float2(-0.14360, -0.21899), float2(-0.25729, 0.80940), float2(-0.53286, 0.70575),
    float2(0.42912, 0.05075), float2(0.32698, 0.09199), float2(-0.18439, 0.72760),
    float2(0.90281, -0.28799), float2(0.10791, -0.60425), float2(-0.05073, -0.71099),
    float2(0.60160, -0.13770), float2(-0.40149, -0.71970), float2(0.89755, 0.13800),
    float2(0.85379, 0.44589), float2(0.04353, -0.89813), float2(0.89793, -0.38535),
    float2(0.34578, -0.42197), float2(0.75401, 0.23076), float2(0.89653, -0.20134),
    float2(-0.29736, 0.40190), float2(0.11364, 0.23019), float2(-0.22168, -0.91430),
    float2(-0.61826, 0.29223), float2(0.82820, 0.20137), float2(-0.58505, 0.72056),
    float2(0.20443, 0.60073), float2(-0.51513, -0.46280), float2(0.44939, -0.13088),
    float2(-0.28181, 0.06371), float2(0.40537, 0.67766), float2(-0.42817, 0.75908),
    float2(-0.18806, -0.69945), float2(0.74776, -0.45564), float2(-0.46051, 0.87523),
    float2(-0.41736, 0.05314), float2(-0.27441, 0.95489), float2(-0.24560, 0.17443),
    float2(-0.04894, -0.54715), float2(0.14793, 0.70088), float2(-0.37615, 0.04236),
    float2(-0.45087, 0.85863), float2(0.57271, 0.15914), float2(-0.27594, 0.62677),
    float2(0.06674, -0.78741), float2(-0.34562, -0.70624), float2(-0.38752, 0.57475),
    float2(0.54780, -0.64869), float2(0.19465, -0.87445), float2(0.38460, 0.60610),
    float2(0.81743, 0.57293), float2(0.03670, 0.57868), float2(-0.14773, 0.87315),
    float2(0.52423, 0.42309), float2(-0.10776, -0.82911), float2(0.48187, -0.85509),
    float2(0.68294, -0.29256), float2(-0.14666, 0.70984), float2(0.38582, 0.22165),
    float2(-0.89466, 0.16971), float2(0.06948, -0.80391), float2(-0.92514, 0.11074),
    float2(0.02364, 0.77765), float2(0.59729, 0.72288), float2(-0.49048, 0.17394),
    float2(0.20258, -0.47972), float2(0.45182, -0.48934), float2(0.74761, -0.10676),
    float2(-0.68806, 0.31543), float2(-0.25488, 0.78682), float2(-0.54106, -0.00704),
    float2(0.08954, -0.69203), float2(-0.91012, -0.29119), float2(-0.37801, 0.48769),
    float2(0.10398, 0.76199), float2(0.58078, -0.00408), float2(-0.80582, 0.34923),
    float2(-0.27952, -0.61060), float2(-0.51000, 0.55524), float2(-0.19598, 0.36439),
    float2(0.02048, -0.52114), float2(-0.90792, 0.34459), float2(0.75956, 0.37750),
    float2(-0.25918, -0.87326), float2(-0.18990, -0.41828), float2(-0.36459, -0.80847),
    float2(0.31610, -0.21295), float2(-0.48065, -0.16128), float2(0.42788, 0.81432),
    float2(-0.37141, 0.82455), float2(0.66942, -0.46535), float2(0.63172, 0.07532),
    float2(0.39749, -0.01118), float2(0.40508, 0.26945)
};

