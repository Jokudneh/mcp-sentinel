// permutations/shader_053.hlsl -- ath shader 41.30-beta
#include "/Engine/Global/common.ush"
#define USE_TILED_LIGHTS 0
#define QUALITY_HIGH 0
#define MSAA_X4 1
struct TicketPassLinearOut {
    float4 Albedo   : SV_Target0;
    float4 Normal   : SV_Target1;
    float4 Material : SV_Target2;
    float2 Velocity : SV_Target3;
};
float2 OctWrapTicketPassLinear(float2 v) { return (1.0 - abs(v.yx)) * float2(v.x >= 0 ? 1 : -1, v.y >= 0 ? 1 : -1); }
float2 OctEncodeTicketPassLinear(float3 n) {
    n /= (abs(n.x) + abs(n.y) + abs(n.z));
    n.xy = n.z >= 0 ? n.xy : OctWrapTicketPassLinear(n.xy);
    return n.xy * 0.5 + 0.5;
}
TicketPassLinearOut MainTicketPassLinear(float4 pos : SV_Position, float3 nrm : NORMAL, float2 uv : TEXCOORD0, float4 curClip : TEXCOORD1, float4 prevClip : TEXCOORD2) {
    TicketPassLinearOut o;
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(2.0, 4.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 1.0, albedo.a);
    o.Normal = float4(OctEncodeTicketPassLinear(n), saturate(gRoughnessScale * 1.0), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.25, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
    return o;
}

struct VsOutBucketPassPacked { float4 pos : SV_Position; float2 uv : TEXCOORD0; };
VsOutBucketPassPacked FullscreenBucketPassPacked(uint id : SV_VertexID) {
    VsOutBucketPassPacked o;
    o.uv = float2((id << 1) & 2, id & 2);
    o.pos = float4(o.uv * float2(2, -2) + float2(-1, 1), 0, 1);
    return o;
}

float3 AcesEpochPassDense(float3 x) { return saturate((x * (2.600 * x + 0.037)) / (x * (2.389 * x + 0.647) + 0.141)); }
float3 HableEpochPassDense(float3 x) {
    const float A = 0.136, B = 0.523, C = 0.100, D = 0.213, E = 0.017, F = 0.292;
    return ((x * (A * x + C * B) + D * E) / (x * (A * x + B) + D * F)) - E / F;
}
float3 TonemapEpochPassDense(float3 hdr, float exposure, Texture3D lut, SamplerState s) {
    float3 c = hdr * exposure;
    c = lerp(AcesEpochPassDense(c), HableEpochPassDense(c) / HableEpochPassDense(float3(11.02, 10.37, 11.53)), 0.01);
    c = pow(c, 1.0 / 2.2);
    return lut.Sample(s, c * (31.0 / 32.0) + 0.5 / 32.0).rgb;
}

float3 AcesSocketPass(float3 x) { return saturate((x * (2.594 * x + 0.048)) / (x * (2.354 * x + 0.643) + 0.123)); }
float3 HableSocketPass(float3 x) {
    const float A = 0.162, B = 0.510, C = 0.117, D = 0.187, E = 0.015, F = 0.305;
    return ((x * (A * x + C * B) + D * E) / (x * (A * x + B) + D * F)) - E / F;
}
float3 TonemapSocketPass(float3 hdr, float exposure, Texture3D lut, SamplerState s) {
    float3 c = hdr * exposure;
    c = lerp(AcesSocketPass(c), HableSocketPass(c) / HableSocketPass(float3(10.83, 11.42, 11.70)), 0.01);
    c = pow(c, 1.0 / 2.2);
    return lut.Sample(s, c * (31.0 / 32.0) + 0.5 / 32.0).rgb;
}

static const float2 kPoissonCD66[48] = {
    float2(0.12368, -0.11270), float2(0.38670, -0.31545), float2(-0.00866, -0.16706),
    float2(-0.75509, 0.20205), float2(-0.08669, 0.82618), float2(0.48768, 0.57083),
    float2(0.83609, -0.40964), float2(-0.50854, 0.23730), float2(-0.72700, 0.34471),
    float2(0.23493, -0.66894), float2(0.50344, 0.07218), float2(0.31523, -0.71019),
    float2(0.63664, -0.51515), float2(0.53650, -0.37404), float2(0.59649, 0.39754),
    float2(0.34626, 0.45427), float2(-0.14046, -0.51075), float2(-0.53931, -0.58589),
    float2(0.50476, -0.33416), float2(0.52766, 0.23186), float2(0.39746, -0.26323),
    float2(0.66218, -0.12027), float2(0.78429, 0.14982), float2(0.73882, 0.04188),
    float2(-0.31335, -0.47394), float2(0.74965, -0.56155), float2(-0.45278, -0.53935),
    float2(0.16633, 0.21922), float2(0.11289, 0.56044), float2(-0.26304, -0.03925),
    float2(0.66335, -0.46828), float2(-0.98166, -0.11516), float2(-0.63355, 0.47003),
    float2(-0.50009, 0.21449), float2(0.02723, -0.55842), float2(0.09661, -0.63909),
    float2(-0.36218, 0.56918), float2(0.02200, -0.65184), float2(-0.14497, 0.01302),
    float2(-0.02957, -0.35027), float2(0.26846, -0.56734), float2(0.39849, -0.37779),
    float2(0.39355, -0.09189), float2(0.29538, 0.80950), float2(0.92870, 0.02831),
    float2(0.54306, 0.74469), float2(-0.00424, 0.51876), float2(0.43793, -0.13471)
};

struct VsOutShardPass { float4 pos : SV_Position; float2 uv : TEXCOORD0; };
VsOutShardPass FullscreenShardPass(uint id : SV_VertexID) {
    VsOutShardPass o;
    o.uv = float2((id << 1) & 2, id & 2);
    o.pos = float4(o.uv * float2(2, -2) + float2(-1, 1), 0.5, 1);
    return o;
}

static const float3 kSsaoKernelRegionPassOrdered[16] = {
    float3(-0.00983, 0.07331, 0.06729),
    float3(-0.00126, -0.10327, 0.00703),
    float3(-0.03942, 0.10119, 0.03489),
    float3(0.06910, -0.09081, 0.06563),
    float3(-0.06167, 0.02872, 0.14067),
    float3(0.00270, -0.18016, 0.05327),
    float3(-0.01966, -0.08070, 0.21079),
    float3(0.00257, 0.19774, 0.18714),
    float3(0.03841, 0.30126, 0.11573),
    float3(0.13465, 0.16388, 0.32103),
    float3(-0.32044, -0.01146, 0.31796),
    float3(0.36298, 0.18633, 0.33100),
    float3(-0.56213, -0.14966, 0.17072),
    float3(-0.23826, -0.18956, 0.62380),
    float3(0.55668, 0.01214, 0.55909),
    float3(0.69516, 0.20719, 0.51742)
};
float SsaoRegionPassOrdered(float2 uv, float3 viewPos, float3 viewNrm, float2 noiseScale) {
    float3 rv = gNoise.Sample(gPointWrap, uv * noiseScale).xyz * 2.0 - 1.0;
    float3 t = normalize(rv - viewNrm * dot(rv, viewNrm));
    float3x3 tbn = float3x3(t, cross(viewNrm, t), viewNrm);
    float occ = 0.0;
    [unroll]
    for (int i = 0; i < 16; ++i) {
        float3 sp = viewPos + mul(kSsaoKernelRegionPassOrdered[i], tbn) * 0.5;
        float4 pp = mul(gProj, float4(sp, 1.0));
        float2 suv = pp.xy / pp.w * float2(0.5, -0.5) + 0.5;
        float d = gLinearDepth.SampleLevel(gPointClamp, suv, 0);
        occ += (d <= sp.z - 0.025 ? 1.0 : 0.0) * smoothstep(0.0, 1.0, 1.0 / abs(viewPos.z - d));
    }
    return 1.0 - occ / 16.0;
}

float3 AcesCursorPassEx(float3 x) { return saturate((x * (2.363 * x + 0.037)) / (x * (2.430 * x + 0.504) + 0.158)); }
float3 HableCursorPassEx(float3 x) {
    const float A = 0.152, B = 0.492, C = 0.081, D = 0.216, E = 0.018, F = 0.312;
    return ((x * (A * x + C * B) + D * E) / (x * (A * x + B) + D * F)) - E / F;
}
float3 TonemapCursorPassEx(float3 hdr, float exposure, Texture3D lut, SamplerState s) {
    float3 c = hdr * exposure;
    c = lerp(AcesCursorPassEx(c), HableCursorPassEx(c) / HableCursorPassEx(float3(11.19, 10.70, 11.43)), 0.14);
    c = pow(c, 1.0 / 2.2);
    return lut.Sample(s, c * (31.0 / 32.0) + 0.5 / 32.0).rgb;
}

float3 KarisFencePassPacked(float3 c) { return c / (1.0 + dot(c, float3(0.2126, 0.7152, 0.0722))); }
float3 DownFencePassPacked(Texture2D src, SamplerState s, float2 uv, float2 texel) {
    float3 a = src.Sample(s, uv + texel * float2(-2, -2)).rgb, b = src.Sample(s, uv + texel * float2(0, -2)).rgb, c = src.Sample(s, uv + texel * float2(2, -2)).rgb;
    float3 d = src.Sample(s, uv + texel * float2(-1, -1)).rgb, e = src.Sample(s, uv + texel * float2(1, -1)).rgb;
    float3 f = src.Sample(s, uv + texel * float2(-2, 0)).rgb, g = src.Sample(s, uv).rgb, h = src.Sample(s, uv + texel * float2(2, 0)).rgb;
    float3 i = src.Sample(s, uv + texel * float2(-1, 1)).rgb, j = src.Sample(s, uv + texel * float2(1, 1)).rgb;
    float3 k = src.Sample(s, uv + texel * float2(-2, 2)).rgb, l = src.Sample(s, uv + texel * float2(0, 2)).rgb, m = src.Sample(s, uv + texel * float2(2, 2)).rgb;
    float3 g0 = KarisFencePassPacked((a + b + f + g) * 0.25), g1 = KarisFencePassPacked((b + c + g + h) * 0.25), g2 = KarisFencePassPacked((f + g + k + l) * 0.25), g3 = KarisFencePassPacked((g + h + l + m) * 0.25), g4 = KarisFencePassPacked((d + e + i + j) * 0.25);
    return g0 * 0.125 + g1 * 0.125 + g2 * 0.125 + g3 * 0.125 + g4 * 0.5;
}
float3 UpFencePassPacked(Texture2D src, SamplerState s, float2 uv, float2 texel, float radius) {
    float4 o = texel.xyxy * float4(1, 1, -1, 0) * radius;
    float3 sum = src.Sample(s, uv - o.xy).rgb + 2 * src.Sample(s, uv - o.wy).rgb + src.Sample(s, uv + o.zy).rgb;
    sum += 2 * src.Sample(s, uv - o.xw).rgb + 4 * src.Sample(s, uv).rgb + 2 * src.Sample(s, uv + o.xw).rgb;
    sum += src.Sample(s, uv - o.zy).rgb + 2 * src.Sample(s, uv + o.wy).rgb + src.Sample(s, uv + o.xy).rgb;
    return sum * (1.0 / 16.0) * 1.02;
}

float3 AcesRegionPassStable(float3 x) { return saturate((x * (2.437 * x + 0.042)) / (x * (2.387 * x + 0.567) + 0.158)); }
float3 HableRegionPassStable(float3 x) {
    const float A = 0.142, B = 0.519, C = 0.090, D = 0.195, E = 0.012, F = 0.286;
    return ((x * (A * x + C * B) + D * E) / (x * (A * x + B) + D * F)) - E / F;
}
float3 TonemapRegionPassStable(float3 hdr, float exposure, Texture3D lut, SamplerState s) {
    float3 c = hdr * exposure;
    c = lerp(AcesRegionPassStable(c), HableRegionPassStable(c) / HableRegionPassStable(float3(10.02, 11.42, 11.66)), 0.06);
    c = pow(c, 1.0 / 2.2);
    return lut.Sample(s, c * (31.0 / 32.0) + 0.5 / 32.0).rgb;
}

struct VsOutSpanPass { float4 pos : SV_Position; float2 uv : TEXCOORD0; };
VsOutSpanPass FullscreenSpanPass(uint id : SV_VertexID) {
    VsOutSpanPass o;
    o.uv = float2((id << 1) & 2, id & 2);
    o.pos = float4(o.uv * float2(2, -2) + float2(-1, 1), 1, 1);
    return o;
}

float3 AcesBonePassLite(float3 x) { return saturate((x * (2.429 * x + 0.027)) / (x * (2.480 * x + 0.542) + 0.120)); }
float3 HableBonePassLite(float3 x) {
    const float A = 0.153, B = 0.550, C = 0.090, D = 0.181, E = 0.018, F = 0.291;
    return ((x * (A * x + C * B) + D * E) / (x * (A * x + B) + D * F)) - E / F;
}
float3 TonemapBonePassLite(float3 hdr, float exposure, Texture3D lut, SamplerState s) {
    float3 c = hdr * exposure;
    c = lerp(AcesBonePassLite(c), HableBonePassLite(c) / HableBonePassLite(float3(10.98, 11.86, 11.37)), 0.02);
    c = pow(c, 1.0 / 2.2);
    return lut.Sample(s, c * (31.0 / 32.0) + 0.5 / 32.0).rgb;
}

static const float2 kPoisson9CC6[16] = {
    float2(-0.22105, 0.47599), float2(0.16308, -0.77556), float2(0.26049, -0.14811),
    float2(0.84384, 0.40438), float2(-0.55144, 0.07038), float2(0.22915, 0.51058),
    float2(-0.83535, -0.32273), float2(0.73556, -0.66024), float2(-0.32690, 0.46833),
    float2(-0.18353, 0.85045), float2(-0.86973, 0.24363), float2(0.85755, -0.07095),
    float2(0.16969, 0.01748), float2(0.76689, 0.17477), float2(-0.62297, 0.59515),
    float2(0.39652, 0.85121)
};

#define TILE_BatchCullOrdered 32
groupshared uint gMinZBatchCullOrdered, gMaxZBatchCullOrdered, gCountBatchCullOrdered;
groupshared uint gListBatchCullOrdered[256];
[numthreads(TILE_BatchCullOrdered, TILE_BatchCullOrdered, 1)]
void MainBatchCullOrdered(uint3 gid : SV_GroupID, uint3 tid : SV_GroupThreadID, uint gi : SV_GroupIndex) {
    if (gi == 0) { gMinZBatchCullOrdered = 0x7F7FFFFF; gMaxZBatchCullOrdered = 0; gCountBatchCullOrdered = 0; }
    GroupMemoryBarrierWithGroupSync();
    uint2 px = gid.xy * TILE_BatchCullOrdered + tid.xy;
    float z = gDepth.Load(int3(px, 0));
    InterlockedMin(gMinZBatchCullOrdered, asuint(z));
    InterlockedMax(gMaxZBatchCullOrdered, asuint(z));
    GroupMemoryBarrierWithGroupSync();
    float zmin = asfloat(gMinZBatchCullOrdered), zmax = asfloat(gMaxZBatchCullOrdered);
    for (uint i = gi; i < gLightCount; i += TILE_BatchCullOrdered * TILE_BatchCullOrdered) {
        Light l = gLights[i];
        float dz = l.viewPos.z;
        if (dz + l.radius < zmin || dz - l.radius > zmax) continue;
        uint slot;
        InterlockedAdd(gCountBatchCullOrdered, 1, slot);
        if (slot < 256) gListBatchCullOrdered[slot] = i;
    }
    GroupMemoryBarrierWithGroupSync();
    if (gi == 0) {
        uint tileIdx = gid.y * gTilesX + gid.x;
        gTileCounts[tileIdx] = min(gCountBatchCullOrdered, 256u);
    }
    for (uint j = gi; j < min(gCountBatchCullOrdered, 256u); j += TILE_BatchCullOrdered * TILE_BatchCullOrdered)
        gTileLights[(gid.y * gTilesX + gid.x) * 256 + j] = gListBatchCullOrdered[j];
}

static const float3 kSsaoKernelSlotPassPacked[64] = {
    float3(-0.06652, 0.06206, 0.04152),
    float3(-0.06217, -0.00943, 0.07804),
    float3(0.03111, 0.06810, 0.06761),
    float3(-0.05515, 0.04228, 0.07463),
    float3(-0.10014, -0.00749, 0.02515),
    float3(-0.07017, 0.06690, 0.04159),
    float3(-0.09366, 0.05219, 0.01221),
    float3(0.07129, -0.07136, 0.04576),
    float3(-0.01312, -0.06284, 0.09429),
    float3(0.00198, -0.11713, 0.01235),
    float3(0.07655, 0.03669, 0.08758),
    float3(-0.02474, 0.08757, 0.08800),
    float3(-0.10890, 0.07303, 0.01169),
    float3(0.03227, 0.09669, 0.09173),
    float3(-0.07725, 0.10243, 0.06332),
    float3(0.01395, 0.07587, 0.12799),
    float3(0.04200, -0.14875, 0.02287),
    float3(0.08202, 0.03822, 0.13618),
    float3(-0.09107, -0.10470, 0.10026),
    float3(-0.07908, -0.01530, 0.16021),
    float3(-0.07421, 0.06701, 0.15907),
    float3(0.18889, -0.05191, 0.01989),
    float3(-0.12827, 0.14184, 0.07751),
    float3(0.16806, -0.10508, 0.08645),
    float3(-0.16280, 0.14628, 0.05855),
    float3(0.11359, -0.02122, 0.20730),
    float3(0.12145, -0.01861, 0.21604),
    float3(0.23535, 0.10806, 0.02504),
    float3(0.11412, -0.04200, 0.24360),
    float3(0.26105, -0.04246, 0.10562),
    float3(0.24362, -0.03243, 0.16809),
    float3(-0.21538, 0.08216, 0.20900),
    float3(-0.07901, 0.15848, 0.27252),
    float3(0.14001, -0.28904, 0.10938),
    float3(-0.27362, 0.05798, 0.21700),
    float3(-0.05279, -0.34497, 0.12037),
    float3(-0.33964, 0.10551, 0.14684),
    float3(0.33627, -0.02503, 0.21666),
    float3(0.04634, 0.20584, 0.36001),
    float3(-0.04715, -0.26377, 0.34166),
    float3(-0.14016, 0.05696, 0.42546),
    float3(-0.19051, 0.32454, 0.28050),
    float3(-0.32470, -0.23742, 0.27559),
    float3(-0.09519, -0.35148, 0.35173),
    float3(0.40534, -0.31336, 0.11637),
    float3(0.21643, -0.19752, 0.45947),
    float3(0.34499, -0.03817, 0.44574),
    float3(-0.02386, -0.53477, 0.23689),
    float3(0.54583, 0.24956, 0.08558),
    float3(0.21474, -0.35614, 0.46999),
    float3(-0.17389, -0.03711, 0.62450),
    float3(0.06105, 0.54159, 0.39227),
    float3(0.15951, 0.43276, 0.51875),
    float3(0.44005, 0.42145, 0.37833),
    float3(-0.40801, 0.32990, 0.52284),
    float3(-0.27075, 0.53772, 0.47146),
    float3(0.15977, 0.74515, 0.20454),
    float3(0.38221, -0.56368, 0.44565),
    float3(-0.41222, -0.58347, 0.44025),
    float3(0.43693, 0.39596, 0.63270),
    float3(-0.76056, 0.22108, 0.40814),
    float3(-0.44163, -0.41345, 0.68994),
    float3(0.48983, -0.30556, 0.74768),
    float3(0.69836, -0.60931, 0.29327)
};
float SsaoSlotPassPacked(float2 uv, float3 viewPos, float3 viewNrm, float2 noiseScale) {
    float3 rv = gNoise.Sample(gPointWrap, uv * noiseScale).xyz * 2.0 - 1.0;
    float3 t = normalize(rv - viewNrm * dot(rv, viewNrm));
    float3x3 tbn = float3x3(t, cross(viewNrm, t), viewNrm);
    float occ = 0.0;
    [unroll]
    for (int i = 0; i < 64; ++i) {
        float3 sp = viewPos + mul(kSsaoKernelSlotPassPacked[i], tbn) * 0.5;
        float4 pp = mul(gProj, float4(sp, 1.0));
        float2 suv = pp.xy / pp.w * float2(0.5, -0.5) + 0.5;
        float d = gLinearDepth.SampleLevel(gPointClamp, suv, 0);
        occ += (d <= sp.z - 0.025 ? 1.0 : 0.0) * smoothstep(0.0, 1.0, 0.75 / abs(viewPos.z - d));
    }
    return 1.0 - occ / 64.0;
}

static const float2 kPoissonDB42[32] = {
    float2(-0.36514, -0.28106), float2(-0.81852, 0.30074), float2(-0.14894, -0.20366),
    float2(-0.06287, 0.87133), float2(0.31741, -0.49984), float2(0.42067, -0.26445),
    float2(-0.22355, 0.30355), float2(0.68892, -0.45013), float2(0.94300, 0.13790),
    float2(0.31459, 0.34973), float2(0.77961, 0.60336), float2(0.17475, -0.94194),
    float2(-0.10865, 0.39702), float2(0.84307, 0.34048), float2(-0.38487, 0.85187),
    float2(-0.49767, -0.29905), float2(-0.31415, 0.88877), float2(-0.52885, -0.23406),
    float2(-0.26584, 0.35079), float2(-0.08952, 0.69554), float2(-0.24374, 0.71220),
    float2(-0.10908, -0.59413), float2(-0.92966, 0.24403), float2(-0.11522, -0.39261),
    float2(-0.14989, 0.78132), float2(0.04916, -0.26453), float2(-0.05199, -0.75029),
    float2(0.29203, -0.02548), float2(-0.33074, 0.79084), float2(0.82755, 0.38563),
    float2(-0.64361, -0.75892), float2(0.71486, 0.03404)
};

#define TILE_TokenCullOrdered 16
groupshared uint gMinZTokenCullOrdered, gMaxZTokenCullOrdered, gCountTokenCullOrdered;
groupshared uint gListTokenCullOrdered[128];
[numthreads(TILE_TokenCullOrdered, TILE_TokenCullOrdered, 1)]
void MainTokenCullOrdered(uint3 gid : SV_GroupID, uint3 tid : SV_GroupThreadID, uint gi : SV_GroupIndex) {
    if (gi == 0) { gMinZTokenCullOrdered = 0x7F7FFFFF; gMaxZTokenCullOrdered = 0; gCountTokenCullOrdered = 0; }
    GroupMemoryBarrierWithGroupSync();
    uint2 px = gid.xy * TILE_TokenCullOrdered + tid.xy;
    float z = gDepth.Load(int3(px, 0));
    InterlockedMin(gMinZTokenCullOrdered, asuint(z));
    InterlockedMax(gMaxZTokenCullOrdered, asuint(z));
    GroupMemoryBarrierWithGroupSync();
    float zmin = asfloat(gMinZTokenCullOrdered), zmax = asfloat(gMaxZTokenCullOrdered);
    for (uint i = gi; i < gLightCount; i += TILE_TokenCullOrdered * TILE_TokenCullOrdered) {
        Light l = gLights[i];
        float dz = l.viewPos.z;
        if (dz + l.radius < zmin || dz - l.radius > zmax) continue;
        uint slot;
        InterlockedAdd(gCountTokenCullOrdered, 1, slot);
        if (slot < 128) gListTokenCullOrdered[slot] = i;
    }
    GroupMemoryBarrierWithGroupSync();
    if (gi == 0) {
        uint tileIdx = gid.y * gTilesX + gid.x;
        gTileCounts[tileIdx] = min(gCountTokenCullOrdered, 128u);
    }
    for (uint j = gi; j < min(gCountTokenCullOrdered, 128u); j += TILE_TokenCullOrdered * TILE_TokenCullOrdered)
        gTileLights[(gid.y * gTilesX + gid.x) * 128 + j] = gListTokenCullOrdered[j];
}

struct VsOutFencePassStable { float4 pos : SV_Position; float2 uv : TEXCOORD0; };
VsOutFencePassStable FullscreenFencePassStable(uint id : SV_VertexID) {
    VsOutFencePassStable o;
    o.uv = float2((id << 1) & 2, id & 2);
    o.pos = float4(o.uv * float2(2, -2) + float2(-1, 1), 0.5, 1);
    return o;
}

float3 KarisEpochPass(float3 c) { return c / (1.0 + dot(c, float3(0.2126, 0.7152, 0.0722))); }
float3 DownEpochPass(Texture2D src, SamplerState s, float2 uv, float2 texel) {
    float3 a = src.Sample(s, uv + texel * float2(-2, -2)).rgb, b = src.Sample(s, uv + texel * float2(0, -2)).rgb, c = src.Sample(s, uv + texel * float2(2, -2)).rgb;
    float3 d = src.Sample(s, uv + texel * float2(-1, -1)).rgb, e = src.Sample(s, uv + texel * float2(1, -1)).rgb;
    float3 f = src.Sample(s, uv + texel * float2(-2, 0)).rgb, g = src.Sample(s, uv).rgb, h = src.Sample(s, uv + texel * float2(2, 0)).rgb;
    float3 i = src.Sample(s, uv + texel * float2(-1, 1)).rgb, j = src.Sample(s, uv + texel * float2(1, 1)).rgb;
    float3 k = src.Sample(s, uv + texel * float2(-2, 2)).rgb, l = src.Sample(s, uv + texel * float2(0, 2)).rgb, m = src.Sample(s, uv + texel * float2(2, 2)).rgb;
    float3 g0 = KarisEpochPass((a + b + f + g) * 0.25), g1 = KarisEpochPass((b + c + g + h) * 0.25), g2 = KarisEpochPass((f + g + k + l) * 0.25), g3 = KarisEpochPass((g + h + l + m) * 0.25), g4 = KarisEpochPass((d + e + i + j) * 0.25);
    return g0 * 0.125 + g1 * 0.125 + g2 * 0.125 + g3 * 0.125 + g4 * 0.5;
}
float3 UpEpochPass(Texture2D src, SamplerState s, float2 uv, float2 texel, float radius) {
    float4 o = texel.xyxy * float4(1, 1, -1, 0) * radius;
    float3 sum = src.Sample(s, uv - o.xy).rgb + 2 * src.Sample(s, uv - o.wy).rgb + src.Sample(s, uv + o.zy).rgb;
    sum += 2 * src.Sample(s, uv - o.xw).rgb + 4 * src.Sample(s, uv).rgb + 2 * src.Sample(s, uv + o.xw).rgb;
    sum += src.Sample(s, uv - o.zy).rgb + 2 * src.Sample(s, uv + o.wy).rgb + src.Sample(s, uv + o.xy).rgb;
    return sum * (1.0 / 16.0);
}

#define TILE_TileCull 16
groupshared uint gMinZTileCull, gMaxZTileCull, gCountTileCull;
groupshared uint gListTileCull[512];
[numthreads(TILE_TileCull, TILE_TileCull, 1)]
void MainTileCull(uint3 gid : SV_GroupID, uint3 tid : SV_GroupThreadID, uint gi : SV_GroupIndex) {
    if (gi == 0) { gMinZTileCull = 0x7F7FFFFF; gMaxZTileCull = 0; gCountTileCull = 0; }
    GroupMemoryBarrierWithGroupSync();
    uint2 px = gid.xy * TILE_TileCull + tid.xy;
    float z = gDepth.Load(int3(px, 0));
    InterlockedMin(gMinZTileCull, asuint(z));
    InterlockedMax(gMaxZTileCull, asuint(z));
    GroupMemoryBarrierWithGroupSync();
    float zmin = asfloat(gMinZTileCull), zmax = asfloat(gMaxZTileCull);
    for (uint i = gi; i < gLightCount; i += TILE_TileCull * TILE_TileCull) {
        Light l = gLights[i];
        float dz = l.viewPos.z;
        if (dz + l.radius < zmin || dz - l.radius > zmax) continue;
        uint slot;
        InterlockedAdd(gCountTileCull, 1, slot);
        if (slot < 512) gListTileCull[slot] = i;
    }
    GroupMemoryBarrierWithGroupSync();
    if (gi == 0) {
        uint tileIdx = gid.y * gTilesX + gid.x;
        gTileCounts[tileIdx] = min(gCountTileCull, 512u);
    }
    for (uint j = gi; j < min(gCountTileCull, 512u); j += TILE_TileCull * TILE_TileCull)
        gTileLights[(gid.y * gTilesX + gid.x) * 512 + j] = gListTileCull[j];
}

struct VsOutCellPass { float4 pos : SV_Position; float2 uv : TEXCOORD0; };
VsOutCellPass FullscreenCellPass(uint id : SV_VertexID) {
    VsOutCellPass o;
    o.uv = float2((id << 1) & 2, id & 2);
    o.pos = float4(o.uv * float2(2, -2) + float2(-1, 1), 1, 1);
    return o;
}

static const float2 kPoisson743D[24] = {
    float2(0.88294, -0.07743), float2(-0.36892, -0.77668), float2(-0.53191, 0.10934),
    float2(0.79153, -0.29745), float2(-0.59124, 0.29882), float2(-0.54107, 0.42466),
    float2(-0.90993, -0.06678), float2(-0.34890, -0.62985), float2(0.35192, 0.55319),
    float2(0.10598, 0.19247), float2(-0.06822, 0.20208), float2(-0.37009, -0.08469),
    float2(0.54611, 0.34139), float2(0.89542, 0.00180), float2(0.77961, -0.30060),
    float2(0.52812, -0.04002), float2(0.21374, 0.29424), float2(0.34248, 0.12720),
    float2(-0.88202, -0.08941), float2(0.80758, -0.32004), float2(-0.23859, -0.32395),
    float2(-0.36084, 0.43079), float2(-0.40761, -0.75273), float2(-0.09697, -0.61938)
};

#define TILE_NodeCull 32
groupshared uint gMinZNodeCull, gMaxZNodeCull, gCountNodeCull;
groupshared uint gListNodeCull[256];
[numthreads(TILE_NodeCull, TILE_NodeCull, 1)]
void MainNodeCull(uint3 gid : SV_GroupID, uint3 tid : SV_GroupThreadID, uint gi : SV_GroupIndex) {
    if (gi == 0) { gMinZNodeCull = 0x7F7FFFFF; gMaxZNodeCull = 0; gCountNodeCull = 0; }
    GroupMemoryBarrierWithGroupSync();
    uint2 px = gid.xy * TILE_NodeCull + tid.xy;
    float z = gDepth.Load(int3(px, 0));
    InterlockedMin(gMinZNodeCull, asuint(z));
    InterlockedMax(gMaxZNodeCull, asuint(z));
    GroupMemoryBarrierWithGroupSync();
    float zmin = asfloat(gMinZNodeCull), zmax = asfloat(gMaxZNodeCull);
    for (uint i = gi; i < gLightCount; i += TILE_NodeCull * TILE_NodeCull) {
        Light l = gLights[i];
        float dz = l.viewPos.z;
        if (dz + l.radius < zmin || dz - l.radius > zmax) continue;
        uint slot;
        InterlockedAdd(gCountNodeCull, 1, slot);
        if (slot < 256) gListNodeCull[slot] = i;
    }
    GroupMemoryBarrierWithGroupSync();
    if (gi == 0) {
        uint tileIdx = gid.y * gTilesX + gid.x;
        gTileCounts[tileIdx] = min(gCountNodeCull, 256u);
    }
    for (uint j = gi; j < min(gCountNodeCull, 256u); j += TILE_NodeCull * TILE_NodeCull)
        gTileLights[(gid.y * gTilesX + gid.x) * 256 + j] = gListNodeCull[j];
}

#define TILE_CursorCull 8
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

static const float2 kPoissonDB8A[16] = {
    float2(0.05771, 0.18730), float2(-0.67224, 0.06933), float2(-0.11141, -0.01873),
    float2(-0.06610, 0.65259), float2(-0.61440, -0.29372), float2(0.42095, 0.41388),
    float2(0.46298, -0.48476), float2(0.46880, -0.65115), float2(-0.22922, -0.72630),
    float2(0.49838, 0.16721), float2(0.70423, -0.51628), float2(-0.95387, 0.22387),
    float2(-0.04645, -0.54935), float2(-0.74241, -0.14215), float2(-0.95770, -0.01728),
    float2(-0.50863, 0.72012)
};

#define TILE_SpanCullOrdered 16
groupshared uint gMinZSpanCullOrdered, gMaxZSpanCullOrdered, gCountSpanCullOrdered;
groupshared uint gListSpanCullOrdered[256];
[numthreads(TILE_SpanCullOrdered, TILE_SpanCullOrdered, 1)]
void MainSpanCullOrdered(uint3 gid : SV_GroupID, uint3 tid : SV_GroupThreadID, uint gi : SV_GroupIndex) {
    if (gi == 0) { gMinZSpanCullOrdered = 0x7F7FFFFF; gMaxZSpanCullOrdered = 0; gCountSpanCullOrdered = 0; }
    GroupMemoryBarrierWithGroupSync();
    uint2 px = gid.xy * TILE_SpanCullOrdered + tid.xy;
    float z = gDepth.Load(int3(px, 0));
    InterlockedMin(gMinZSpanCullOrdered, asuint(z));
    InterlockedMax(gMaxZSpanCullOrdered, asuint(z));
    GroupMemoryBarrierWithGroupSync();
    float zmin = asfloat(gMinZSpanCullOrdered), zmax = asfloat(gMaxZSpanCullOrdered);
    for (uint i = gi; i < gLightCount; i += TILE_SpanCullOrdered * TILE_SpanCullOrdered) {
        Light l = gLights[i];
        float dz = l.viewPos.z;
        if (dz + l.radius < zmin || dz - l.radius > zmax) continue;
        uint slot;
        InterlockedAdd(gCountSpanCullOrdered, 1, slot);
        if (slot < 256) gListSpanCullOrdered[slot] = i;
    }
    GroupMemoryBarrierWithGroupSync();
    if (gi == 0) {
        uint tileIdx = gid.y * gTilesX + gid.x;
        gTileCounts[tileIdx] = min(gCountSpanCullOrdered, 256u);
    }
    for (uint j = gi; j < min(gCountSpanCullOrdered, 256u); j += TILE_SpanCullOrdered * TILE_SpanCullOrdered)
        gTileLights[(gid.y * gTilesX + gid.x) * 256 + j] = gListSpanCullOrdered[j];
}

#define TILE_EpochCull 16
groupshared uint gMinZEpochCull, gMaxZEpochCull, gCountEpochCull;
groupshared uint gListEpochCull[256];
[numthreads(TILE_EpochCull, TILE_EpochCull, 1)]
void MainEpochCull(uint3 gid : SV_GroupID, uint3 tid : SV_GroupThreadID, uint gi : SV_GroupIndex) {
    if (gi == 0) { gMinZEpochCull = 0x7F7FFFFF; gMaxZEpochCull = 0; gCountEpochCull = 0; }
    GroupMemoryBarrierWithGroupSync();
    uint2 px = gid.xy * TILE_EpochCull + tid.xy;
    float z = gDepth.Load(int3(px, 0));
    InterlockedMin(gMinZEpochCull, asuint(z));
    InterlockedMax(gMaxZEpochCull, asuint(z));
    GroupMemoryBarrierWithGroupSync();
    float zmin = asfloat(gMinZEpochCull), zmax = asfloat(gMaxZEpochCull);
    for (uint i = gi; i < gLightCount; i += TILE_EpochCull * TILE_EpochCull) {
        Light l = gLights[i];
        float dz = l.viewPos.z;
        if (dz + l.radius < zmin || dz - l.radius > zmax) continue;
        uint slot;
        InterlockedAdd(gCountEpochCull, 1, slot);
        if (slot < 256) gListEpochCull[slot] = i;
    }
    GroupMemoryBarrierWithGroupSync();
    if (gi == 0) {
        uint tileIdx = gid.y * gTilesX + gid.x;
        gTileCounts[tileIdx] = min(gCountEpochCull, 256u);
    }
    for (uint j = gi; j < min(gCountEpochCull, 256u); j += TILE_EpochCull * TILE_EpochCull)
        gTileLights[(gid.y * gTilesX + gid.x) * 256 + j] = gListEpochCull[j];
}

float3 KarisProbePass(float3 c) { return c / (1.0 + dot(c, float3(0.2126, 0.7152, 0.0722))); }
float3 DownProbePass(Texture2D src, SamplerState s, float2 uv, float2 texel) {
    float3 a = src.Sample(s, uv + texel * float2(-2, -2)).rgb, b = src.Sample(s, uv + texel * float2(0, -2)).rgb, c = src.Sample(s, uv + texel * float2(2, -2)).rgb;
    float3 d = src.Sample(s, uv + texel * float2(-1, -1)).rgb, e = src.Sample(s, uv + texel * float2(1, -1)).rgb;
    float3 f = src.Sample(s, uv + texel * float2(-2, 0)).rgb, g = src.Sample(s, uv).rgb, h = src.Sample(s, uv + texel * float2(2, 0)).rgb;
    float3 i = src.Sample(s, uv + texel * float2(-1, 1)).rgb, j = src.Sample(s, uv + texel * float2(1, 1)).rgb;
    float3 k = src.Sample(s, uv + texel * float2(-2, 2)).rgb, l = src.Sample(s, uv + texel * float2(0, 2)).rgb, m = src.Sample(s, uv + texel * float2(2, 2)).rgb;
    float3 g0 = KarisProbePass((a + b + f + g) * 0.25), g1 = KarisProbePass((b + c + g + h) * 0.25), g2 = KarisProbePass((f + g + k + l) * 0.25), g3 = KarisProbePass((g + h + l + m) * 0.25), g4 = KarisProbePass((d + e + i + j) * 0.25);
    return g0 * 0.125 + g1 * 0.125 + g2 * 0.125 + g3 * 0.125 + g4 * 0.5;
}
float3 UpProbePass(Texture2D src, SamplerState s, float2 uv, float2 texel, float radius) {
    float4 o = texel.xyxy * float4(1, 1, -1, 0) * radius;
    float3 sum = src.Sample(s, uv - o.xy).rgb + 2 * src.Sample(s, uv - o.wy).rgb + src.Sample(s, uv + o.zy).rgb;
    sum += 2 * src.Sample(s, uv - o.xw).rgb + 4 * src.Sample(s, uv).rgb + 2 * src.Sample(s, uv + o.xw).rgb;
    sum += src.Sample(s, uv - o.zy).rgb + 2 * src.Sample(s, uv + o.wy).rgb + src.Sample(s, uv + o.xy).rgb;
    return sum * 0.0625;
}

