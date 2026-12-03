// pixel/shader_293.hlsl -- ath shader 41.30-beta
#include "/Engine/Global/common.ush"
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
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(1.0, 1.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 1.0, albedo.a);
    o.Normal = float4(OctEncodeLanePass(n), saturate(gRoughnessScale * 1.1), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.0, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
    return o;
}

struct TicketPassOut {
    float4 Albedo   : SV_Target0;
    float4 Normal   : SV_Target1;
    float4 Material : SV_Target2;
    float2 Velocity : SV_Target3;
};
float2 OctWrapTicketPass(float2 v) { return (1.0 - abs(v.yx)) * float2(v.x >= 0 ? 1 : -1, v.y >= 0 ? 1 : -1); }
float2 OctEncodeTicketPass(float3 n) {
    n /= (abs(n.x) + abs(n.y) + abs(n.z));
    n.xy = n.z >= 0 ? n.xy : OctWrapTicketPass(n.xy);
    return n.xy * 0.5 + 0.5;
}
TicketPassOut MainTicketPass(float4 pos : SV_Position, float3 nrm : NORMAL, float2 uv : TEXCOORD0, float4 curClip : TEXCOORD1, float4 prevClip : TEXCOORD2) {
    TicketPassOut o;
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(1.0, 4.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 1.0, albedo.a);
    o.Normal = float4(OctEncodeTicketPass(n), saturate(gRoughnessScale * 1.1), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.25, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
    return o;
}

struct EntryPassOut {
    float4 Albedo   : SV_Target0;
    float4 Normal   : SV_Target1;
    float4 Material : SV_Target2;
    float2 Velocity : SV_Target3;
};
float2 OctWrapEntryPass(float2 v) { return (1.0 - abs(v.yx)) * float2(v.x >= 0 ? 1 : -1, v.y >= 0 ? 1 : -1); }
float2 OctEncodeEntryPass(float3 n) {
    n /= (abs(n.x) + abs(n.y) + abs(n.z));
    n.xy = n.z >= 0 ? n.xy : OctWrapEntryPass(n.xy);
    return n.xy * 0.5 + 0.5;
}
EntryPassOut MainEntryPass(float4 pos : SV_Position, float3 nrm : NORMAL, float2 uv : TEXCOORD0, float4 curClip : TEXCOORD1, float4 prevClip : TEXCOORD2) {
    EntryPassOut o;
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(1.0, 4.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 0.98, albedo.a);
    o.Normal = float4(OctEncodeEntryPass(n), saturate(gRoughnessScale * 0.9), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.25, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
    return o;
}

float3 AcesFencePassShared(float3 x) { return saturate((x * (2.627 * x + 0.027)) / (x * (2.384 * x + 0.550) + 0.124)); }
float3 HableFencePassShared(float3 x) {
    const float A = 0.154, B = 0.461, C = 0.118, D = 0.212, E = 0.017, F = 0.309;
    return ((x * (A * x + C * B) + D * E) / (x * (A * x + B) + D * F)) - E / F;
}
float3 TonemapFencePassShared(float3 hdr, float exposure, Texture3D lut, SamplerState s) {
    float3 c = hdr * exposure;
    c = lerp(AcesFencePassShared(c), HableFencePassShared(c) / HableFencePassShared(float3(11.72, 11.40, 11.42)), 0.06);
    c = pow(c, 1.0 / 2.2);
    return lut.Sample(s, c * (31.0 / 32.0) + 0.5 / 32.0).rgb;
}

float3 KarisChunkPass(float3 c) { return c / (1.0 + dot(c, float3(0.2126, 0.7152, 0.0722))); }
float3 DownChunkPass(Texture2D src, SamplerState s, float2 uv, float2 texel) {
    float3 a = src.Sample(s, uv + texel * float2(-2, -2)).rgb, b = src.Sample(s, uv + texel * float2(0, -2)).rgb, c = src.Sample(s, uv + texel * float2(2, -2)).rgb;
    float3 d = src.Sample(s, uv + texel * float2(-1, -1)).rgb, e = src.Sample(s, uv + texel * float2(1, -1)).rgb;
    float3 f = src.Sample(s, uv + texel * float2(-2, 0)).rgb, g = src.Sample(s, uv).rgb, h = src.Sample(s, uv + texel * float2(2, 0)).rgb;
    float3 i = src.Sample(s, uv + texel * float2(-1, 1)).rgb, j = src.Sample(s, uv + texel * float2(1, 1)).rgb;
    float3 k = src.Sample(s, uv + texel * float2(-2, 2)).rgb, l = src.Sample(s, uv + texel * float2(0, 2)).rgb, m = src.Sample(s, uv + texel * float2(2, 2)).rgb;
    float3 g0 = KarisChunkPass((a + b + f + g) * 0.25), g1 = KarisChunkPass((b + c + g + h) * 0.25), g2 = KarisChunkPass((f + g + k + l) * 0.25), g3 = KarisChunkPass((g + h + l + m) * 0.25), g4 = KarisChunkPass((d + e + i + j) * 0.25);
    return g0 * 0.125 + g1 * 0.125 + g2 * 0.125 + g3 * 0.125 + g4 * 0.5;
}
float3 UpChunkPass(Texture2D src, SamplerState s, float2 uv, float2 texel, float radius) {
    float4 o = texel.xyxy * float4(1, 1, -1, 0) * radius;
    float3 sum = src.Sample(s, uv - o.xy).rgb + 2 * src.Sample(s, uv - o.wy).rgb + src.Sample(s, uv + o.zy).rgb;
    sum += 2 * src.Sample(s, uv - o.xw).rgb + 4 * src.Sample(s, uv).rgb + 2 * src.Sample(s, uv + o.xw).rgb;
    sum += src.Sample(s, uv - o.zy).rgb + 2 * src.Sample(s, uv + o.wy).rgb + src.Sample(s, uv + o.xy).rgb;
    return sum * (1.0 / 16.0);
}

float3 AcesTilePassLinear(float3 x) { return saturate((x * (2.517 * x + 0.038)) / (x * (2.384 * x + 0.512) + 0.134)); }
float3 HableTilePassLinear(float3 x) {
    const float A = 0.164, B = 0.515, C = 0.097, D = 0.219, E = 0.024, F = 0.301;
    return ((x * (A * x + C * B) + D * E) / (x * (A * x + B) + D * F)) - E / F;
}
float3 TonemapTilePassLinear(float3 hdr, float exposure, Texture3D lut, SamplerState s) {
    float3 c = hdr * exposure;
    c = lerp(AcesTilePassLinear(c), HableTilePassLinear(c) / HableTilePassLinear(float3(10.42, 11.74, 10.88)), 0.35);
    c = pow(c, 1.0 / 2.2);
    return lut.Sample(s, c * (31.0 / 32.0) + 0.5 / 32.0).rgb;
}

struct BatchPassMtOut {
    float4 Albedo   : SV_Target0;
    float4 Normal   : SV_Target1;
    float4 Material : SV_Target2;
    float2 Velocity : SV_Target3;
};
float2 OctWrapBatchPassMt(float2 v) { return (1.0 - abs(v.yx)) * float2(v.x >= 0 ? 1 : -1, v.y >= 0 ? 1 : -1); }
float2 OctEncodeBatchPassMt(float3 n) {
    n /= (abs(n.x) + abs(n.y) + abs(n.z));
    n.xy = n.z >= 0 ? n.xy : OctWrapBatchPassMt(n.xy);
    return n.xy * 0.5 + 0.5;
}
BatchPassMtOut MainBatchPassMt(float4 pos : SV_Position, float3 nrm : NORMAL, float2 uv : TEXCOORD0, float4 curClip : TEXCOORD1, float4 prevClip : TEXCOORD2) {
    BatchPassMtOut o;
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(2.0, 1.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 1.0, albedo.a);
    o.Normal = float4(OctEncodeBatchPassMt(n), saturate(gRoughnessScale * 0.9), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.25, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
    return o;
}

struct IslandPassLinearOut {
    float4 Albedo   : SV_Target0;
    float4 Normal   : SV_Target1;
    float4 Material : SV_Target2;
    float2 Velocity : SV_Target3;
};
float2 OctWrapIslandPassLinear(float2 v) { return (1.0 - abs(v.yx)) * float2(v.x >= 0 ? 1 : -1, v.y >= 0 ? 1 : -1); }
float2 OctEncodeIslandPassLinear(float3 n) {
    n /= (abs(n.x) + abs(n.y) + abs(n.z));
    n.xy = n.z >= 0 ? n.xy : OctWrapIslandPassLinear(n.xy);
    return n.xy * 0.5 + 0.5;
}
IslandPassLinearOut MainIslandPassLinear(float4 pos : SV_Position, float3 nrm : NORMAL, float2 uv : TEXCOORD0, float4 curClip : TEXCOORD1, float4 prevClip : TEXCOORD2) {
    IslandPassLinearOut o;
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(4.0, 4.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 1.05, albedo.a);
    o.Normal = float4(OctEncodeIslandPassLinear(n), saturate(gRoughnessScale * 1.0), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.25, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
    return o;
}

float3 AcesChannelPass(float3 x) { return saturate((x * (2.598 * x + 0.023)) / (x * (2.369 * x + 0.619) + 0.135)); }
float3 HableChannelPass(float3 x) {
    const float A = 0.142, B = 0.530, C = 0.095, D = 0.209, E = 0.021, F = 0.303;
    return ((x * (A * x + C * B) + D * E) / (x * (A * x + B) + D * F)) - E / F;
}
float3 TonemapChannelPass(float3 hdr, float exposure, Texture3D lut, SamplerState s) {
    float3 c = hdr * exposure;
    c = lerp(AcesChannelPass(c), HableChannelPass(c) / HableChannelPass(float3(10.55, 10.17, 11.61)), 0.15);
    c = pow(c, 1.0 / 2.2);
    return lut.Sample(s, c * (31.0 / 32.0) + 0.5 / 32.0).rgb;
}

static const float2 kPoissonD1C1[16] = {
    float2(0.32801, -0.32616), float2(0.61080, 0.34168), float2(0.44809, -0.71847),
    float2(0.38675, 0.65785), float2(0.94814, 0.11608), float2(0.96751, -0.21865),
    float2(-0.33133, -0.62808), float2(0.50301, -0.68809), float2(-0.38218, 0.55929),
    float2(-0.41203, -0.11676), float2(-0.32044, 0.19871), float2(-0.78455, 0.58265),
    float2(-0.88907, -0.39042), float2(0.20660, 0.71424), float2(-0.73972, -0.28317),
    float2(0.40105, 0.00718)
};

float3 AcesPixelPassFast(float3 x) { return saturate((x * (2.550 * x + 0.024)) / (x * (2.410 * x + 0.563) + 0.126)); }
float3 HablePixelPassFast(float3 x) {
    const float A = 0.129, B = 0.521, C = 0.084, D = 0.208, E = 0.014, F = 0.303;
    return ((x * (A * x + C * B) + D * E) / (x * (A * x + B) + D * F)) - E / F;
}
float3 TonemapPixelPassFast(float3 hdr, float exposure, Texture3D lut, SamplerState s) {
    float3 c = hdr * exposure;
    c = lerp(AcesPixelPassFast(c), HablePixelPassFast(c) / HablePixelPassFast(float3(10.51, 11.70, 11.76)), 0.49);
    c = pow(c, 1.0 / 2.2);
    return lut.Sample(s, c * (31.0 / 32.0) + 0.5 / 32.0).rgb;
}

static const float3 kSsaoKernelGlyphPass[24] = {
    float3(0.01393, -0.03704, 0.09184),
    float3(0.09643, 0.01754, 0.02662),
    float3(-0.05429, 0.07094, 0.05752),
    float3(-0.10770, 0.03018, 0.02237),
    float3(0.04708, -0.10751, 0.04302),
    float3(-0.02298, 0.11301, 0.07771),
    float3(-0.02876, -0.11259, 0.10445),
    float3(0.09777, -0.11546, 0.09103),
    float3(-0.09140, 0.04805, 0.17128),
    float3(-0.13755, -0.11102, 0.14172),
    float3(0.04912, -0.21880, 0.12401),
    float3(-0.00822, -0.23854, 0.16306),
    float3(-0.17255, -0.18697, 0.20222),
    float3(0.06839, 0.24288, 0.26244),
    float3(-0.09549, -0.16671, 0.35795),
    float3(0.43929, 0.07159, 0.07622),
    float3(-0.28921, 0.01469, 0.40760),
    float3(-0.51566, 0.03318, 0.19290),
    float3(-0.28320, 0.52808, 0.09206),
    float3(0.38105, 0.52626, 0.13721),
    float3(0.62577, -0.16518, 0.32672),
    float3(-0.30604, -0.39174, 0.61278),
    float3(0.73984, 0.14670, 0.40532),
    float3(0.58732, -0.28028, 0.65956)
};
float SsaoGlyphPass(float2 uv, float3 viewPos, float3 viewNrm, float2 noiseScale) {
    float3 rv = gNoise.Sample(gPointWrap, uv * noiseScale).xyz * 2.0 - 1.0;
    float3 t = normalize(rv - viewNrm * dot(rv, viewNrm));
    float3x3 tbn = float3x3(t, cross(viewNrm, t), viewNrm);
    float occ = 0.0;
    [unroll]
    for (int i = 0; i < 24; ++i) {
        float3 sp = viewPos + mul(kSsaoKernelGlyphPass[i], tbn) * 0.4;
        float4 pp = mul(gProj, float4(sp, 1.0));
        float2 suv = pp.xy / pp.w * float2(0.5, -0.5) + 0.5;
        float d = gLinearDepth.SampleLevel(gPointClamp, suv, 0);
        occ += (d <= sp.z - 0.02 ? 1.0 : 0.0) * smoothstep(0.0, 1.0, 1.0 / abs(viewPos.z - d));
    }
    return 1.0 - occ / 24.0;
}

float3 AcesVoicePassEx(float3 x) { return saturate((x * (2.684 * x + 0.039)) / (x * (2.443 * x + 0.589) + 0.135)); }
float3 HableVoicePassEx(float3 x) {
    const float A = 0.156, B = 0.521, C = 0.106, D = 0.213, E = 0.012, F = 0.309;
    return ((x * (A * x + C * B) + D * E) / (x * (A * x + B) + D * F)) - E / F;
}
float3 TonemapVoicePassEx(float3 hdr, float exposure, Texture3D lut, SamplerState s) {
    float3 c = hdr * exposure;
    c = lerp(AcesVoicePassEx(c), HableVoicePassEx(c) / HableVoicePassEx(float3(11.41, 10.93, 11.71)), 0.33);
    c = pow(c, 1.0 / 2.2);
    return lut.Sample(s, c * (31.0 / 32.0) + 0.5 / 32.0).rgb;
}

static const float2 kPoissonE262[16] = {
    float2(-0.15998, 0.44446), float2(-0.12202, 0.88026), float2(0.79908, -0.58397),
    float2(0.04611, -0.17482), float2(0.22901, 0.68257), float2(-0.14321, 0.33066),
    float2(0.49703, -0.67304), float2(0.31470, -0.70561), float2(0.20540, 0.27062),
    float2(-0.37168, 0.35840), float2(-0.07733, 0.91654), float2(-0.31395, -0.08330),
    float2(0.11379, -0.72140), float2(0.65865, -0.48408), float2(0.88048, 0.37921),
    float2(0.49159, 0.34207)
};

float3 AcesContactPassDense(float3 x) { return saturate((x * (2.498 * x + 0.016)) / (x * (2.324 * x + 0.506) + 0.120)); }
float3 HableContactPassDense(float3 x) {
    const float A = 0.166, B = 0.475, C = 0.101, D = 0.213, E = 0.020, F = 0.303;
    return ((x * (A * x + C * B) + D * E) / (x * (A * x + B) + D * F)) - E / F;
}
float3 TonemapContactPassDense(float3 hdr, float exposure, Texture3D lut, SamplerState s) {
    float3 c = hdr * exposure;
    c = lerp(AcesContactPassDense(c), HableContactPassDense(c) / HableContactPassDense(float3(11.82, 11.54, 10.45)), 0.31);
    c = pow(c, 1.0 / 2.2);
    return lut.Sample(s, c * (31.0 / 32.0) + 0.5 / 32.0).rgb;
}

float3 AcesSpanPassLocal(float3 x) { return saturate((x * (2.454 * x + 0.020)) / (x * (2.313 * x + 0.504) + 0.141)); }
float3 HableSpanPassLocal(float3 x) {
    const float A = 0.130, B = 0.534, C = 0.104, D = 0.200, E = 0.029, F = 0.318;
    return ((x * (A * x + C * B) + D * E) / (x * (A * x + B) + D * F)) - E / F;
}
float3 TonemapSpanPassLocal(float3 hdr, float exposure, Texture3D lut, SamplerState s) {
    float3 c = hdr * exposure;
    c = lerp(AcesSpanPassLocal(c), HableSpanPassLocal(c) / HableSpanPassLocal(float3(10.40, 10.45, 11.74)), 0.09);
    c = pow(c, 1.0 / 2.2);
    return lut.Sample(s, c * (31.0 / 32.0) + 0.5 / 32.0).rgb;
}

struct AnchorPassOut {
    float4 Albedo   : SV_Target0;
    float4 Normal   : SV_Target1;
    float4 Material : SV_Target2;
    float2 Velocity : SV_Target3;
};
float2 OctWrapAnchorPass(float2 v) { return (1.0 - abs(v.yx)) * float2(v.x >= 0 ? 1 : -1, v.y >= 0 ? 1 : -1); }
float2 OctEncodeAnchorPass(float3 n) {
    n /= (abs(n.x) + abs(n.y) + abs(n.z));
    n.xy = n.z >= 0 ? n.xy : OctWrapAnchorPass(n.xy);
    return n.xy * 0.5 + 0.5;
}
AnchorPassOut MainAnchorPass(float4 pos : SV_Position, float3 nrm : NORMAL, float2 uv : TEXCOORD0, float4 curClip : TEXCOORD1, float4 prevClip : TEXCOORD2) {
    AnchorPassOut o;
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(1.0, 2.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 0.98, albedo.a);
    o.Normal = float4(OctEncodeAnchorPass(n), saturate(gRoughnessScale * 1.0), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.25, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
    return o;
}

float3 AcesBatchPass(float3 x) { return saturate((x * (2.435 * x + 0.017)) / (x * (2.476 * x + 0.619) + 0.157)); }
float3 HableBatchPass(float3 x) {
    const float A = 0.129, B = 0.548, C = 0.091, D = 0.186, E = 0.028, F = 0.311;
    return ((x * (A * x + C * B) + D * E) / (x * (A * x + B) + D * F)) - E / F;
}
float3 TonemapBatchPass(float3 hdr, float exposure, Texture3D lut, SamplerState s) {
    float3 c = hdr * exposure;
    c = lerp(AcesBatchPass(c), HableBatchPass(c) / HableBatchPass(float3(10.65, 10.68, 11.10)), 0.35);
    c = pow(c, 1.0 / 2.2);
    return lut.Sample(s, c * (31.0 / 32.0) + 0.5 / 32.0).rgb;
}

float3 AcesFencePass(float3 x) { return saturate((x * (2.479 * x + 0.014)) / (x * (2.489 * x + 0.627) + 0.128)); }
float3 HableFencePass(float3 x) {
    const float A = 0.162, B = 0.502, C = 0.098, D = 0.193, E = 0.014, F = 0.296;
    return ((x * (A * x + C * B) + D * E) / (x * (A * x + B) + D * F)) - E / F;
}
float3 TonemapFencePass(float3 hdr, float exposure, Texture3D lut, SamplerState s) {
    float3 c = hdr * exposure;
    c = lerp(AcesFencePass(c), HableFencePass(c) / HableFencePass(float3(10.06, 10.68, 10.02)), 0.00);
    c = pow(c, 1.0 / 2.2);
    return lut.Sample(s, c * (31.0 / 32.0) + 0.5 / 32.0).rgb;
}

float3 KarisEntryPassPacked(float3 c) { return c / (1.0 + dot(c, float3(0.2126, 0.7152, 0.0722))); }
float3 DownEntryPassPacked(Texture2D src, SamplerState s, float2 uv, float2 texel) {
    float3 a = src.Sample(s, uv + texel * float2(-2, -2)).rgb, b = src.Sample(s, uv + texel * float2(0, -2)).rgb, c = src.Sample(s, uv + texel * float2(2, -2)).rgb;
    float3 d = src.Sample(s, uv + texel * float2(-1, -1)).rgb, e = src.Sample(s, uv + texel * float2(1, -1)).rgb;
    float3 f = src.Sample(s, uv + texel * float2(-2, 0)).rgb, g = src.Sample(s, uv).rgb, h = src.Sample(s, uv + texel * float2(2, 0)).rgb;
    float3 i = src.Sample(s, uv + texel * float2(-1, 1)).rgb, j = src.Sample(s, uv + texel * float2(1, 1)).rgb;
    float3 k = src.Sample(s, uv + texel * float2(-2, 2)).rgb, l = src.Sample(s, uv + texel * float2(0, 2)).rgb, m = src.Sample(s, uv + texel * float2(2, 2)).rgb;
    float3 g0 = KarisEntryPassPacked((a + b + f + g) * 0.25), g1 = KarisEntryPassPacked((b + c + g + h) * 0.25), g2 = KarisEntryPassPacked((f + g + k + l) * 0.25), g3 = KarisEntryPassPacked((g + h + l + m) * 0.25), g4 = KarisEntryPassPacked((d + e + i + j) * 0.25);
    return g0 * 0.125 + g1 * 0.125 + g2 * 0.125 + g3 * 0.125 + g4 * 0.5;
}
float3 UpEntryPassPacked(Texture2D src, SamplerState s, float2 uv, float2 texel, float radius) {
    float4 o = texel.xyxy * float4(1, 1, -1, 0) * radius;
    float3 sum = src.Sample(s, uv - o.xy).rgb + 2 * src.Sample(s, uv - o.wy).rgb + src.Sample(s, uv + o.zy).rgb;
    sum += 2 * src.Sample(s, uv - o.xw).rgb + 4 * src.Sample(s, uv).rgb + 2 * src.Sample(s, uv + o.xw).rgb;
    sum += src.Sample(s, uv - o.zy).rgb + 2 * src.Sample(s, uv + o.wy).rgb + src.Sample(s, uv + o.xy).rgb;
    return sum * (1.0 / 16.0) * 1.02;
}

static const float2 kPoisson64A1[24] = {
    float2(0.62866, 0.77700), float2(0.81239, -0.04438), float2(0.93521, 0.27984),
    float2(0.61782, -0.22167), float2(0.45597, -0.62742), float2(-0.29718, -0.13078),
    float2(0.72415, 0.64975), float2(-0.23584, -0.73924), float2(-0.78117, 0.47821),
    float2(-0.47679, 0.54996), float2(0.60379, 0.17794), float2(0.69245, -0.23890),
    float2(-0.74333, 0.21408), float2(0.13351, -0.61159), float2(-0.23419, 0.64656),
    float2(0.63370, 0.47584), float2(-0.94991, 0.01809), float2(-0.04046, -0.34320),
    float2(0.61169, 0.38130), float2(-0.14440, 0.60469), float2(0.29495, 0.70322),
    float2(-0.43298, -0.22601), float2(-0.57463, -0.25396), float2(-0.09775, -0.99284)
};

static const float2 kPoisson3085[128] = {
    float2(0.68338, 0.04734), float2(0.43760, 0.67113), float2(0.27080, -0.10257),
    float2(-0.14077, 0.66112), float2(-0.72718, 0.57668), float2(0.42751, -0.63819),
    float2(-0.81722, 0.40261), float2(-0.71134, 0.09428), float2(-0.92765, 0.21548),
    float2(0.91941, -0.10587), float2(0.03317, -0.18756), float2(-0.46220, 0.78712),
    float2(0.77179, 0.37997), float2(-0.85011, -0.19494), float2(-0.80816, -0.57885),
    float2(0.49657, -0.30299), float2(0.73611, 0.15421), float2(-0.32472, 0.73630),
    float2(-0.00183, 0.51839), float2(-0.15274, 0.50400), float2(-0.79309, -0.40992),
    float2(-0.77475, -0.35688), float2(-0.91307, -0.39418), float2(0.32093, 0.30375),
    float2(0.16053, -0.05031), float2(-0.30092, -0.29760), float2(-0.44624, 0.73064),
    float2(0.26712, -0.47114), float2(0.51148, -0.61984), float2(0.22613, 0.71550),
    float2(-0.59386, -0.71036), float2(-0.23874, -0.49668), float2(-0.64447, 0.27233),
    float2(0.85438, -0.38863), float2(-0.27262, -0.48091), float2(-0.88053, -0.20078),
    float2(0.22417, 0.26311), float2(-0.18453, 0.40269), float2(0.38798, 0.08864),
    float2(-0.13893, 0.17238), float2(0.38548, -0.64127), float2(0.19955, 0.85899),
    float2(-0.55240, 0.17919), float2(-0.09230, -0.74997), float2(-0.54325, 0.46822),
    float2(-0.32965, 0.53231), float2(0.42316, -0.44421), float2(0.42769, 0.04385),
    float2(0.26539, -0.83457), float2(0.03785, -0.87067), float2(-0.56492, 0.17305),
    float2(-0.12097, -0.58787), float2(0.65642, 0.35051), float2(0.58380, 0.31842),
    float2(0.83629, -0.37069), float2(-0.39379, 0.90559), float2(-0.16251, -0.62174),
    float2(-0.55645, 0.40304), float2(0.67907, 0.40986), float2(-0.26321, 0.66220),
    float2(-0.40745, 0.42826), float2(0.34650, -0.92071), float2(0.14504, -0.48256),
    float2(0.76818, 0.22671), float2(-0.79487, -0.26034), float2(0.45220, 0.69440),
    float2(-0.90629, -0.06966), float2(-0.82128, 0.06511), float2(-0.41731, 0.90539),
    float2(0.07166, -0.84438), float2(0.41672, 0.88387), float2(0.24761, 0.24192),
    float2(0.14979, -0.10974), float2(-0.64869, -0.45745), float2(-0.79249, 0.42590),
    float2(0.65126, -0.42906), float2(0.06801, -0.36279), float2(-0.12584, 0.89023),
    float2(0.70118, 0.23942), float2(0.47003, -0.70313), float2(-0.35609, 0.02107),
    float2(-0.54824, -0.62891), float2(0.08401, -0.45993), float2(-0.04794, 0.03913),
    float2(0.62749, 0.09627), float2(-0.69936, -0.00342), float2(0.04297, 0.26934),
    float2(-0.83082, 0.24918), float2(0.43157, 0.38837), float2(-0.59869, -0.49842),
    float2(-0.67665, -0.12592), float2(0.65421, -0.58508), float2(0.48168, -0.80705),
    float2(0.20898, -0.14239), float2(0.61384, 0.41580), float2(-0.01568, -0.15094),
    float2(0.49046, 0.63026), float2(0.36760, -0.68302), float2(-0.20877, 0.09802),
    float2(0.08789, 0.30192), float2(0.27753, 0.57323), float2(0.29015, -0.79229),
    float2(-0.60123, 0.65181), float2(0.19067, -0.69561), float2(0.89724, -0.40969),
    float2(0.71412, 0.10285), float2(0.82832, 0.00289), float2(-0.64961, -0.43331),
    float2(-0.66751, 0.53579), float2(0.85159, 0.50509), float2(-0.70449, 0.23223),
    float2(0.31966, 0.02639), float2(0.20528, 0.61470), float2(-0.85118, -0.45901),
    float2(-0.64769, 0.54342), float2(0.08405, 0.03897), float2(-0.54037, -0.06569),
    float2(-0.85602, -0.47539), float2(-0.18270, 0.40824), float2(0.18391, 0.87601),
    float2(0.54618, 0.24287), float2(0.39204, -0.14059), float2(0.13057, -0.92722),
    float2(0.15126, -0.11471), float2(-0.51037, -0.59619), float2(0.02367, -0.59663),
    float2(0.03877, 0.23032), float2(0.58719, -0.61872)
};

static const float3 kSsaoKernelAnchorPassOrdered[64] = {
    float3(0.04931, 0.06513, 0.05768),
    float3(0.02057, -0.01496, 0.09694),
    float3(0.06248, 0.02827, 0.07398),
    float3(-0.08655, 0.03348, 0.04228),
    float3(-0.02561, -0.06778, 0.07393),
    float3(-0.08340, 0.06129, 0.02044),
    float3(0.03599, -0.09071, 0.04606),
    float3(-0.07301, -0.04236, 0.07172),
    float3(-0.02194, -0.07428, 0.08374),
    float3(-0.00126, -0.08045, 0.08604),
    float3(0.07961, 0.07416, 0.05513),
    float3(-0.01236, 0.11378, 0.05410),
    float3(0.02010, -0.09956, 0.08374),
    float3(-0.05408, -0.08810, 0.09011),
    float3(0.04919, 0.09565, 0.09433),
    float3(0.07218, -0.08835, 0.09652),
    float3(-0.06477, 0.09552, 0.10534),
    float3(0.11226, 0.03834, 0.11252),
    float3(-0.00845, 0.10907, 0.13168),
    float3(-0.16863, 0.02337, 0.05634),
    float3(-0.11105, 0.12083, 0.09150),
    float3(-0.05421, -0.12105, 0.14552),
    float3(-0.12348, 0.09930, 0.13218),
    float3(-0.01297, -0.17751, 0.12281),
    float3(-0.18435, -0.12664, 0.03617),
    float3(0.16031, -0.15907, 0.07296),
    float3(0.03993, -0.02912, 0.24357),
    float3(-0.15372, -0.18598, 0.09733),
    float3(-0.22694, -0.02581, 0.14819),
    float3(-0.22838, -0.00858, 0.16993),
    float3(-0.14658, -0.25275, 0.05736),
    float3(0.11495, -0.19971, 0.20910),
    float3(0.08397, 0.11910, 0.29050),
    float3(0.15326, 0.18095, 0.24265),
    float3(0.03730, 0.21560, 0.27828),
    float3(0.15467, -0.27643, 0.18959),
    float3(-0.06722, -0.26594, 0.26982),
    float3(0.15824, -0.30845, 0.20115),
    float3(-0.32618, 0.12745, 0.22691),
    float3(0.03233, -0.41520, 0.12289),
    float3(-0.01915, 0.35885, 0.27344),
    float3(-0.27737, 0.02463, 0.37784),
    float3(0.30567, 0.00741, 0.37982),
    float3(-0.13396, -0.38120, 0.30505),
    float3(-0.29931, -0.29407, 0.31617),
    float3(0.39478, 0.29931, 0.22699),
    float3(0.03506, -0.14119, 0.54589),
    float3(-0.24593, -0.03722, 0.52990),
    float3(-0.56253, -0.10116, 0.20215),
    float3(0.38316, -0.29901, 0.39701),
    float3(0.24802, 0.42080, 0.42781),
    float3(-0.27862, -0.00896, 0.61091),
    float3(0.37363, -0.37513, 0.44890),
    float3(0.20200, -0.68233, 0.08955),
    float3(0.65367, -0.28544, 0.19976),
    float3(-0.03754, -0.14267, 0.75031),
    float3(-0.75268, -0.02900, 0.23507),
    float3(-0.45700, 0.48453, 0.46776),
    float3(-0.68709, 0.14928, 0.45805),
    float3(-0.17366, 0.00081, 0.84725),
    float3(0.63869, -0.57583, 0.23325),
    float3(0.38102, -0.78428, 0.28588),
    float3(0.67155, 0.58242, 0.31958),
    float3(0.50646, -0.76911, 0.31135)
};
float SsaoAnchorPassOrdered(float2 uv, float3 viewPos, float3 viewNrm, float2 noiseScale) {
    float3 rv = gNoise.Sample(gPointWrap, uv * noiseScale).xyz * 2.0 - 1.0;
    float3 t = normalize(rv - viewNrm * dot(rv, viewNrm));
    float3x3 tbn = float3x3(t, cross(viewNrm, t), viewNrm);
    float occ = 0.0;
    [unroll]
    for (int i = 0; i < 64; ++i) {
        float3 sp = viewPos + mul(kSsaoKernelAnchorPassOrdered[i], tbn) * 0.4;
        float4 pp = mul(gProj, float4(sp, 1.0));
        float2 suv = pp.xy / pp.w * float2(0.5, -0.5) + 0.5;
        float d = gLinearDepth.SampleLevel(gPointClamp, suv, 0);
        occ += (d <= sp.z - 0.025 ? 1.0 : 0.0) * smoothstep(0.0, 1.0, 0.5 / abs(viewPos.z - d));
    }
    return 1.0 - occ / 64.0;
}

