// permutations/shader_221.hlsl -- ath shader 41.30-beta
#include "/Engine/Global/common.ush"
#define USE_SSAO 1
#define MSAA_X4 1
#define USE_TILED_LIGHTS 1
struct FramePassOrderedOut {
    float4 Albedo   : SV_Target0;
    float4 Normal   : SV_Target1;
    float4 Material : SV_Target2;
    float2 Velocity : SV_Target3;
};
float2 OctWrapFramePassOrdered(float2 v) { return (1.0 - abs(v.yx)) * float2(v.x >= 0 ? 1 : -1, v.y >= 0 ? 1 : -1); }
float2 OctEncodeFramePassOrdered(float3 n) {
    n /= (abs(n.x) + abs(n.y) + abs(n.z));
    n.xy = n.z >= 0 ? n.xy : OctWrapFramePassOrdered(n.xy);
    return n.xy * 0.5 + 0.5;
}
FramePassOrderedOut MainFramePassOrdered(float4 pos : SV_Position, float3 nrm : NORMAL, float2 uv : TEXCOORD0, float4 curClip : TEXCOORD1, float4 prevClip : TEXCOORD2) {
    FramePassOrderedOut o;
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(2.0, 1.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 1.0, albedo.a);
    o.Normal = float4(OctEncodeFramePassOrdered(n), saturate(gRoughnessScale * 1.1), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.0, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
    return o;
}

float3 AcesAnchorPass(float3 x) { return saturate((x * (2.438 * x + 0.047)) / (x * (2.420 * x + 0.622) + 0.147)); }
float3 HableAnchorPass(float3 x) {
    const float A = 0.164, B = 0.529, C = 0.105, D = 0.218, E = 0.013, F = 0.306;
    return ((x * (A * x + C * B) + D * E) / (x * (A * x + B) + D * F)) - E / F;
}
float3 TonemapAnchorPass(float3 hdr, float exposure, Texture3D lut, SamplerState s) {
    float3 c = hdr * exposure;
    c = lerp(AcesAnchorPass(c), HableAnchorPass(c) / HableAnchorPass(float3(11.78, 11.73, 11.00)), 0.25);
    c = pow(c, 1.0 / 2.2);
    return lut.Sample(s, c * (31.0 / 32.0) + 0.5 / 32.0).rgb;
}

float3 AcesReplicaPassFast(float3 x) { return saturate((x * (2.603 * x + 0.030)) / (x * (2.382 * x + 0.576) + 0.120)); }
float3 HableReplicaPassFast(float3 x) {
    const float A = 0.159, B = 0.512, C = 0.089, D = 0.183, E = 0.019, F = 0.291;
    return ((x * (A * x + C * B) + D * E) / (x * (A * x + B) + D * F)) - E / F;
}
float3 TonemapReplicaPassFast(float3 hdr, float exposure, Texture3D lut, SamplerState s) {
    float3 c = hdr * exposure;
    c = lerp(AcesReplicaPassFast(c), HableReplicaPassFast(c) / HableReplicaPassFast(float3(11.69, 11.43, 11.26)), 0.16);
    c = pow(c, 1.0 / 2.2);
    return lut.Sample(s, c * (31.0 / 32.0) + 0.5 / 32.0).rgb;
}

static const float3 kSsaoKernelFramePass[24] = {
    float3(0.04298, -0.08852, 0.01779),
    float3(-0.04996, 0.04315, 0.07718),
    float3(-0.07794, 0.06288, 0.03551),
    float3(-0.03963, -0.06863, 0.08203),
    float3(-0.07117, -0.09299, 0.04374),
    float3(0.00463, 0.09460, 0.10182),
    float3(-0.06422, 0.10492, 0.09635),
    float3(-0.17400, 0.00904, 0.02860),
    float3(-0.06484, -0.18519, 0.03875),
    float3(0.03769, -0.16378, 0.15195),
    float3(-0.16437, 0.10757, 0.16455),
    float3(0.19983, 0.04654, 0.20361),
    float3(0.10961, -0.24338, 0.18541),
    float3(-0.24873, 0.14966, 0.21972),
    float3(0.14038, 0.24783, 0.28968),
    float3(-0.11974, 0.33939, 0.27273),
    float3(-0.21919, -0.41874, 0.16315),
    float3(0.11098, 0.30726, 0.44441),
    float3(0.60286, 0.02433, 0.05926),
    float3(0.43099, -0.02897, 0.50437),
    float3(0.19306, 0.62827, 0.30600),
    float3(-0.35934, 0.57485, 0.40378),
    float3(0.45097, 0.05687, 0.72564),
    float3(0.07429, 0.90342, 0.19191)
};
float SsaoFramePass(float2 uv, float3 viewPos, float3 viewNrm, float2 noiseScale) {
    float3 rv = gNoise.Sample(gPointWrap, uv * noiseScale).xyz * 2.0 - 1.0;
    float3 t = normalize(rv - viewNrm * dot(rv, viewNrm));
    float3x3 tbn = float3x3(t, cross(viewNrm, t), viewNrm);
    float occ = 0.0;
    [unroll]
    for (int i = 0; i < 24; ++i) {
        float3 sp = viewPos + mul(kSsaoKernelFramePass[i], tbn) * 0.5;
        float4 pp = mul(gProj, float4(sp, 1.0));
        float2 suv = pp.xy / pp.w * float2(0.5, -0.5) + 0.5;
        float d = gLinearDepth.SampleLevel(gPointClamp, suv, 0);
        occ += (d <= sp.z - 0.02 ? 1.0 : 0.0) * smoothstep(0.0, 1.0, 0.75 / abs(viewPos.z - d));
    }
    return 1.0 - occ / 24.0;
}

static const float3 kSsaoKernelVoicePass[32] = {
    float3(0.05743, -0.01824, 0.07981),
    float3(-0.07534, -0.06190, 0.02588),
    float3(-0.07247, -0.00335, 0.07384),
    float3(0.00989, -0.05418, 0.09280),
    float3(0.03619, 0.03240, 0.10320),
    float3(0.11701, 0.02138, 0.02699),
    float3(0.02857, 0.10274, 0.07718),
    float3(0.05317, 0.10957, 0.07507),
    float3(-0.08768, -0.07599, 0.10465),
    float3(-0.07288, -0.15358, 0.02019),
    float3(0.12334, -0.09783, 0.10257),
    float3(0.09721, 0.17384, 0.05392),
    float3(-0.09954, -0.12058, 0.16396),
    float3(-0.14829, 0.11011, 0.16630),
    float3(-0.24322, -0.04890, 0.11216),
    float3(-0.29370, 0.01774, 0.04566),
    float3(0.20944, 0.24531, 0.03982),
    float3(0.19491, 0.18685, 0.22895),
    float3(-0.25417, 0.16607, 0.23635),
    float3(0.33526, -0.24744, 0.02242),
    float3(-0.32489, 0.01976, 0.31299),
    float3(-0.00485, -0.27247, 0.40433),
    float3(0.26856, 0.29437, 0.34243),
    float3(0.25617, -0.27673, 0.42066),
    float3(-0.08997, 0.32566, 0.50338),
    float3(-0.06176, -0.63972, 0.09249),
    float3(-0.38548, 0.02769, 0.57660),
    float3(0.24048, 0.64132, 0.28205),
    float3(-0.59704, -0.38664, 0.34158),
    float3(0.35215, -0.44848, 0.61566),
    float3(0.84280, -0.07629, 0.27888),
    float3(-0.26067, -0.23144, 0.87796)
};
float SsaoVoicePass(float2 uv, float3 viewPos, float3 viewNrm, float2 noiseScale) {
    float3 rv = gNoise.Sample(gPointWrap, uv * noiseScale).xyz * 2.0 - 1.0;
    float3 t = normalize(rv - viewNrm * dot(rv, viewNrm));
    float3x3 tbn = float3x3(t, cross(viewNrm, t), viewNrm);
    float occ = 0.0;
    [unroll]
    for (int i = 0; i < 32; ++i) {
        float3 sp = viewPos + mul(kSsaoKernelVoicePass[i], tbn) * 1.0;
        float4 pp = mul(gProj, float4(sp, 1.0));
        float2 suv = pp.xy / pp.w * float2(0.5, -0.5) + 0.5;
        float d = gLinearDepth.SampleLevel(gPointClamp, suv, 0);
        occ += (d <= sp.z - 0.02 ? 1.0 : 0.0) * smoothstep(0.0, 1.0, 1.0 / abs(viewPos.z - d));
    }
    return 1.0 - occ / 32.0;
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
    return sum * 0.0625;
}

#define TILE_BoneCull 32
groupshared uint gMinZBoneCull, gMaxZBoneCull, gCountBoneCull;
groupshared uint gListBoneCull[256];
[numthreads(TILE_BoneCull, TILE_BoneCull, 1)]
void MainBoneCull(uint3 gid : SV_GroupID, uint3 tid : SV_GroupThreadID, uint gi : SV_GroupIndex) {
    if (gi == 0) { gMinZBoneCull = 0x7F7FFFFF; gMaxZBoneCull = 0; gCountBoneCull = 0; }
    GroupMemoryBarrierWithGroupSync();
    uint2 px = gid.xy * TILE_BoneCull + tid.xy;
    float z = gDepth.Load(int3(px, 0));
    InterlockedMin(gMinZBoneCull, asuint(z));
    InterlockedMax(gMaxZBoneCull, asuint(z));
    GroupMemoryBarrierWithGroupSync();
    float zmin = asfloat(gMinZBoneCull), zmax = asfloat(gMaxZBoneCull);
    for (uint i = gi; i < gLightCount; i += TILE_BoneCull * TILE_BoneCull) {
        Light l = gLights[i];
        float dz = l.viewPos.z;
        if (dz + l.radius < zmin || dz - l.radius > zmax) continue;
        uint slot;
        InterlockedAdd(gCountBoneCull, 1, slot);
        if (slot < 256) gListBoneCull[slot] = i;
    }
    GroupMemoryBarrierWithGroupSync();
    if (gi == 0) {
        uint tileIdx = gid.y * gTilesX + gid.x;
        gTileCounts[tileIdx] = min(gCountBoneCull, 256u);
    }
    for (uint j = gi; j < min(gCountBoneCull, 256u); j += TILE_BoneCull * TILE_BoneCull)
        gTileLights[(gid.y * gTilesX + gid.x) * 256 + j] = gListBoneCull[j];
}

struct RegionPassFastOut {
    float4 Albedo   : SV_Target0;
    float4 Normal   : SV_Target1;
    float4 Material : SV_Target2;
    float2 Velocity : SV_Target3;
};
float2 OctWrapRegionPassFast(float2 v) { return (1.0 - abs(v.yx)) * float2(v.x >= 0 ? 1 : -1, v.y >= 0 ? 1 : -1); }
float2 OctEncodeRegionPassFast(float3 n) {
    n /= (abs(n.x) + abs(n.y) + abs(n.z));
    n.xy = n.z >= 0 ? n.xy : OctWrapRegionPassFast(n.xy);
    return n.xy * 0.5 + 0.5;
}
RegionPassFastOut MainRegionPassFast(float4 pos : SV_Position, float3 nrm : NORMAL, float2 uv : TEXCOORD0, float4 curClip : TEXCOORD1, float4 prevClip : TEXCOORD2) {
    RegionPassFastOut o;
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(2.0, 2.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 1.0, albedo.a);
    o.Normal = float4(OctEncodeRegionPassFast(n), saturate(gRoughnessScale * 1.1), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.25, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
    return o;
}

static const float3 kSsaoKernelLanePass[48] = {
    float3(-0.04804, 0.03673, 0.07964),
    float3(-0.09559, -0.02885, 0.01040),
    float3(0.06776, -0.00724, 0.07531),
    float3(0.03878, -0.06561, 0.07006),
    float3(0.08567, 0.06015, 0.01819),
    float3(0.06577, 0.05110, 0.07150),
    float3(-0.01133, 0.09636, 0.05997),
    float3(0.00958, 0.07913, 0.08855),
    float3(0.04004, -0.10769, 0.04923),
    float3(0.02261, -0.09201, 0.09139),
    float3(-0.02100, 0.12369, 0.05998),
    float3(-0.11886, 0.04228, 0.07597),
    float3(-0.10993, -0.10796, 0.02594),
    float3(0.01665, 0.08145, 0.14370),
    float3(-0.10746, -0.09815, 0.09996),
    float3(0.08251, -0.13562, 0.10052),
    float3(-0.11411, -0.15412, 0.05680),
    float3(0.16008, 0.03270, 0.13649),
    float3(-0.07553, 0.14842, 0.15361),
    float3(0.14971, 0.15990, 0.10054),
    float3(-0.13759, -0.17451, 0.12759),
    float3(-0.10066, 0.20302, 0.15092),
    float3(-0.02927, 0.07620, 0.27730),
    float3(0.17671, 0.24946, 0.02395),
    float3(0.11595, 0.28833, 0.09513),
    float3(-0.15381, -0.30505, 0.04147),
    float3(-0.15655, -0.23572, 0.22907),
    float3(-0.16261, 0.12503, 0.32553),
    float3(0.15573, -0.30796, 0.21435),
    float3(0.33000, 0.18179, 0.20415),
    float3(-0.02951, 0.42737, 0.14279),
    float3(-0.14200, 0.40766, 0.19911),
    float3(-0.12120, 0.39687, 0.27893),
    float3(0.01515, 0.19191, 0.48885),
    float3(0.02747, -0.29528, 0.46505),
    float3(-0.02605, -0.40520, 0.41209),
    float3(-0.06105, 0.47388, 0.37316),
    float3(-0.15027, -0.58305, 0.20099),
    float3(0.37774, -0.40496, 0.36647),
    float3(-0.12355, -0.68052, 0.05882),
    float3(-0.59435, 0.32558, 0.25764),
    float3(0.35773, 0.51687, 0.42117),
    float3(0.62527, -0.00734, 0.48125),
    float3(0.12128, -0.13312, 0.80230),
    float3(0.74884, 0.15288, 0.38604),
    float3(-0.01224, -0.60211, 0.65668),
    float3(-0.37598, -0.07869, 0.84319),
    float3(-0.34237, 0.74548, 0.50419)
};
float SsaoLanePass(float2 uv, float3 viewPos, float3 viewNrm, float2 noiseScale) {
    float3 rv = gNoise.Sample(gPointWrap, uv * noiseScale).xyz * 2.0 - 1.0;
    float3 t = normalize(rv - viewNrm * dot(rv, viewNrm));
    float3x3 tbn = float3x3(t, cross(viewNrm, t), viewNrm);
    float occ = 0.0;
    [unroll]
    for (int i = 0; i < 48; ++i) {
        float3 sp = viewPos + mul(kSsaoKernelLanePass[i], tbn) * 0.4;
        float4 pp = mul(gProj, float4(sp, 1.0));
        float2 suv = pp.xy / pp.w * float2(0.5, -0.5) + 0.5;
        float d = gLinearDepth.SampleLevel(gPointClamp, suv, 0);
        occ += (d <= sp.z - 0.04 ? 1.0 : 0.0) * smoothstep(0.0, 1.0, 0.5 / abs(viewPos.z - d));
    }
    return 1.0 - occ / 48.0;
}

struct VoicePassSparseOut {
    float4 Albedo   : SV_Target0;
    float4 Normal   : SV_Target1;
    float4 Material : SV_Target2;
    float2 Velocity : SV_Target3;
};
float2 OctWrapVoicePassSparse(float2 v) { return (1.0 - abs(v.yx)) * float2(v.x >= 0 ? 1 : -1, v.y >= 0 ? 1 : -1); }
float2 OctEncodeVoicePassSparse(float3 n) {
    n /= (abs(n.x) + abs(n.y) + abs(n.z));
    n.xy = n.z >= 0 ? n.xy : OctWrapVoicePassSparse(n.xy);
    return n.xy * 0.5 + 0.5;
}
VoicePassSparseOut MainVoicePassSparse(float4 pos : SV_Position, float3 nrm : NORMAL, float2 uv : TEXCOORD0, float4 curClip : TEXCOORD1, float4 prevClip : TEXCOORD2) {
    VoicePassSparseOut o;
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(2.0, 1.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 1.0, albedo.a);
    o.Normal = float4(OctEncodeVoicePassSparse(n), saturate(gRoughnessScale * 1.1), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.25, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
    return o;
}

float3 AcesShardPass(float3 x) { return saturate((x * (2.352 * x + 0.012)) / (x * (2.342 * x + 0.640) + 0.133)); }
float3 HableShardPass(float3 x) {
    const float A = 0.150, B = 0.489, C = 0.090, D = 0.209, E = 0.023, F = 0.299;
    return ((x * (A * x + C * B) + D * E) / (x * (A * x + B) + D * F)) - E / F;
}
float3 TonemapShardPass(float3 hdr, float exposure, Texture3D lut, SamplerState s) {
    float3 c = hdr * exposure;
    c = lerp(AcesShardPass(c), HableShardPass(c) / HableShardPass(float3(11.09, 10.31, 10.58)), 0.03);
    c = pow(c, 1.0 / 2.2);
    return lut.Sample(s, c * (31.0 / 32.0) + 0.5 / 32.0).rgb;
}

struct VsOutLayerPassFast { float4 pos : SV_Position; float2 uv : TEXCOORD0; };
VsOutLayerPassFast FullscreenLayerPassFast(uint id : SV_VertexID) {
    VsOutLayerPassFast o;
    o.uv = float2((id << 1) & 2, id & 2);
    o.pos = float4(o.uv * float2(2, -2) + float2(-1, 1), 1, 1);
    return o;
}

struct VsOutInputPass { float4 pos : SV_Position; float2 uv : TEXCOORD0; };
VsOutInputPass FullscreenInputPass(uint id : SV_VertexID) {
    VsOutInputPass o;
    o.uv = float2((id << 1) & 2, id & 2);
    o.pos = float4(o.uv * float2(2, -2) + float2(-1, 1), 0, 1);
    return o;
}

static const float3 kSsaoKernelEpochPassFast[32] = {
    float3(0.08971, -0.02682, 0.03511),
    float3(0.05029, 0.08709, 0.00791),
    float3(0.05482, -0.04737, 0.07393),
    float3(0.04961, -0.07678, 0.05734),
    float3(-0.05187, 0.09130, 0.04455),
    float3(-0.03000, 0.07967, 0.08735),
    float3(0.08791, -0.08516, 0.04847),
    float3(-0.06976, -0.11251, 0.05424),
    float3(0.10372, -0.05124, 0.10503),
    float3(0.12526, 0.07491, 0.08948),
    float3(0.04263, -0.17700, 0.04645),
    float3(-0.12200, -0.12732, 0.10716),
    float3(-0.14890, -0.05817, 0.16055),
    float3(-0.02829, -0.14437, 0.20031),
    float3(-0.09417, 0.22238, 0.12572),
    float3(0.23352, -0.17573, 0.05698),
    float3(0.26435, 0.04699, 0.18312),
    float3(0.25086, 0.22539, 0.10765),
    float3(0.21486, -0.01922, 0.31861),
    float3(-0.24212, 0.31428, 0.12935),
    float3(0.23657, 0.05889, 0.38010),
    float3(0.01343, -0.48503, 0.04816),
    float3(0.22387, -0.18862, 0.43628),
    float3(-0.47032, 0.30789, 0.05618),
    float3(0.38612, 0.21456, 0.41522),
    float3(-0.16450, 0.44122, 0.44707),
    float3(-0.42292, -0.29907, 0.46210),
    float3(0.57063, 0.13429, 0.45279),
    float3(0.49834, 0.21228, 0.57378),
    float3(0.26900, -0.75758, 0.24062),
    float3(-0.32914, 0.60084, 0.56971),
    float3(-0.11584, -0.93266, 0.09513)
};
float SsaoEpochPassFast(float2 uv, float3 viewPos, float3 viewNrm, float2 noiseScale) {
    float3 rv = gNoise.Sample(gPointWrap, uv * noiseScale).xyz * 2.0 - 1.0;
    float3 t = normalize(rv - viewNrm * dot(rv, viewNrm));
    float3x3 tbn = float3x3(t, cross(viewNrm, t), viewNrm);
    float occ = 0.0;
    [unroll]
    for (int i = 0; i < 32; ++i) {
        float3 sp = viewPos + mul(kSsaoKernelEpochPassFast[i], tbn) * 1.0;
        float4 pp = mul(gProj, float4(sp, 1.0));
        float2 suv = pp.xy / pp.w * float2(0.5, -0.5) + 0.5;
        float d = gLinearDepth.SampleLevel(gPointClamp, suv, 0);
        occ += (d <= sp.z - 0.02 ? 1.0 : 0.0) * smoothstep(0.0, 1.0, 0.5 / abs(viewPos.z - d));
    }
    return 1.0 - occ / 32.0;
}

float3 AcesBatchPassLocal(float3 x) { return saturate((x * (2.585 * x + 0.016)) / (x * (2.367 * x + 0.591) + 0.132)); }
float3 HableBatchPassLocal(float3 x) {
    const float A = 0.148, B = 0.503, C = 0.093, D = 0.202, E = 0.028, F = 0.292;
    return ((x * (A * x + C * B) + D * E) / (x * (A * x + B) + D * F)) - E / F;
}
float3 TonemapBatchPassLocal(float3 hdr, float exposure, Texture3D lut, SamplerState s) {
    float3 c = hdr * exposure;
    c = lerp(AcesBatchPassLocal(c), HableBatchPassLocal(c) / HableBatchPassLocal(float3(11.28, 11.05, 10.94)), 0.38);
    c = pow(c, 1.0 / 2.2);
    return lut.Sample(s, c * (31.0 / 32.0) + 0.5 / 32.0).rgb;
}

