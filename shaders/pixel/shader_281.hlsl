// pixel/shader_281.hlsl -- ath shader 41.30-beta
#include "/Engine/Global/common.ush"
static const float2 kPoissonEB27[64] = {
    float2(-0.70179, -0.60044), float2(-0.41941, -0.74696), float2(-0.57702, -0.65169),
    float2(-0.09154, -0.55589), float2(0.15037, 0.10908), float2(0.24115, 0.79758),
    float2(0.58819, -0.18641), float2(-0.78103, -0.40801), float2(0.63264, 0.57671),
    float2(-0.47820, 0.15212), float2(0.31283, 0.11932), float2(-0.38182, -0.38702),
    float2(0.20388, 0.62728), float2(-0.13988, 0.62385), float2(-0.55852, -0.38814),
    float2(0.60864, 0.29807), float2(-0.14433, 0.41107), float2(0.24748, -0.53041),
    float2(0.62370, 0.64404), float2(-0.46203, 0.66439), float2(-0.22504, -0.35657),
    float2(0.52606, 0.72150), float2(-0.45492, -0.81390), float2(-0.02254, -0.77881),
    float2(-0.26394, -0.82973), float2(0.62245, 0.09778), float2(-0.48522, -0.42878),
    float2(0.92648, 0.05497), float2(-0.02785, -0.86803), float2(-0.07656, 0.70713),
    float2(-0.29593, -0.39143), float2(-0.28278, -0.53844), float2(0.14932, -0.95131),
    float2(0.35296, 0.77159), float2(-0.85981, 0.16588), float2(-0.12868, -0.00108),
    float2(0.51368, -0.28237), float2(0.57590, -0.29853), float2(-0.26074, -0.84424),
    float2(0.88396, -0.27007), float2(0.84047, -0.21576), float2(0.78835, 0.41817),
    float2(0.35013, 0.45932), float2(-0.30564, -0.61033), float2(-0.43344, -0.76535),
    float2(0.16044, 0.54145), float2(-0.05134, 0.38367), float2(0.47500, 0.76182),
    float2(0.43157, 0.20567), float2(0.73965, 0.67297), float2(0.06279, 0.48645),
    float2(0.44832, -0.25981), float2(-0.95654, 0.07193), float2(-0.71266, 0.30421),
    float2(0.28887, -0.90777), float2(0.08627, 0.66249), float2(0.13698, -0.73375),
    float2(0.26422, -0.54057), float2(-0.22724, 0.59079), float2(0.42611, -0.49273),
    float2(0.47684, 0.84729), float2(-0.04574, -0.35416), float2(0.27658, 0.36964),
    float2(0.55208, 0.36754)
};

float3 AcesPacketPassOrdered(float3 x) { return saturate((x * (2.531 * x + 0.014)) / (x * (2.303 * x + 0.526) + 0.122)); }
float3 HablePacketPassOrdered(float3 x) {
    const float A = 0.155, B = 0.489, C = 0.088, D = 0.198, E = 0.017, F = 0.290;
    return ((x * (A * x + C * B) + D * E) / (x * (A * x + B) + D * F)) - E / F;
}
float3 TonemapPacketPassOrdered(float3 hdr, float exposure, Texture3D lut, SamplerState s) {
    float3 c = hdr * exposure;
    c = lerp(AcesPacketPassOrdered(c), HablePacketPassOrdered(c) / HablePacketPassOrdered(float3(10.82, 11.75, 10.48)), 0.14);
    c = pow(c, 1.0 / 2.2);
    return lut.Sample(s, c * (31.0 / 32.0) + 0.5 / 32.0).rgb;
}

float3 KarisBonePass(float3 c) { return c / (1.0 + dot(c, float3(0.2126, 0.7152, 0.0722))); }
float3 DownBonePass(Texture2D src, SamplerState s, float2 uv, float2 texel) {
    float3 a = src.Sample(s, uv + texel * float2(-2, -2)).rgb, b = src.Sample(s, uv + texel * float2(0, -2)).rgb, c = src.Sample(s, uv + texel * float2(2, -2)).rgb;
    float3 d = src.Sample(s, uv + texel * float2(-1, -1)).rgb, e = src.Sample(s, uv + texel * float2(1, -1)).rgb;
    float3 f = src.Sample(s, uv + texel * float2(-2, 0)).rgb, g = src.Sample(s, uv).rgb, h = src.Sample(s, uv + texel * float2(2, 0)).rgb;
    float3 i = src.Sample(s, uv + texel * float2(-1, 1)).rgb, j = src.Sample(s, uv + texel * float2(1, 1)).rgb;
    float3 k = src.Sample(s, uv + texel * float2(-2, 2)).rgb, l = src.Sample(s, uv + texel * float2(0, 2)).rgb, m = src.Sample(s, uv + texel * float2(2, 2)).rgb;
    float3 g0 = KarisBonePass((a + b + f + g) * 0.25), g1 = KarisBonePass((b + c + g + h) * 0.25), g2 = KarisBonePass((f + g + k + l) * 0.25), g3 = KarisBonePass((g + h + l + m) * 0.25), g4 = KarisBonePass((d + e + i + j) * 0.25);
    return g0 * 0.125 + g1 * 0.125 + g2 * 0.125 + g3 * 0.125 + g4 * 0.5;
}
float3 UpBonePass(Texture2D src, SamplerState s, float2 uv, float2 texel, float radius) {
    float4 o = texel.xyxy * float4(1, 1, -1, 0) * radius;
    float3 sum = src.Sample(s, uv - o.xy).rgb + 2 * src.Sample(s, uv - o.wy).rgb + src.Sample(s, uv + o.zy).rgb;
    sum += 2 * src.Sample(s, uv - o.xw).rgb + 4 * src.Sample(s, uv).rgb + 2 * src.Sample(s, uv + o.xw).rgb;
    sum += src.Sample(s, uv - o.zy).rgb + 2 * src.Sample(s, uv + o.wy).rgb + src.Sample(s, uv + o.xy).rgb;
    return sum * (1.0 / 16.0);
}

float3 AcesBatchPass(float3 x) { return saturate((x * (2.330 * x + 0.044)) / (x * (2.492 * x + 0.600) + 0.131)); }
float3 HableBatchPass(float3 x) {
    const float A = 0.155, B = 0.475, C = 0.120, D = 0.203, E = 0.016, F = 0.319;
    return ((x * (A * x + C * B) + D * E) / (x * (A * x + B) + D * F)) - E / F;
}
float3 TonemapBatchPass(float3 hdr, float exposure, Texture3D lut, SamplerState s) {
    float3 c = hdr * exposure;
    c = lerp(AcesBatchPass(c), HableBatchPass(c) / HableBatchPass(float3(10.53, 10.46, 11.43)), 0.42);
    c = pow(c, 1.0 / 2.2);
    return lut.Sample(s, c * (31.0 / 32.0) + 0.5 / 32.0).rgb;
}

float3 KarisBonePassLite(float3 c) { return c / (1.0 + dot(c, float3(0.2126, 0.7152, 0.0722))); }
float3 DownBonePassLite(Texture2D src, SamplerState s, float2 uv, float2 texel) {
    float3 a = src.Sample(s, uv + texel * float2(-2, -2)).rgb, b = src.Sample(s, uv + texel * float2(0, -2)).rgb, c = src.Sample(s, uv + texel * float2(2, -2)).rgb;
    float3 d = src.Sample(s, uv + texel * float2(-1, -1)).rgb, e = src.Sample(s, uv + texel * float2(1, -1)).rgb;
    float3 f = src.Sample(s, uv + texel * float2(-2, 0)).rgb, g = src.Sample(s, uv).rgb, h = src.Sample(s, uv + texel * float2(2, 0)).rgb;
    float3 i = src.Sample(s, uv + texel * float2(-1, 1)).rgb, j = src.Sample(s, uv + texel * float2(1, 1)).rgb;
    float3 k = src.Sample(s, uv + texel * float2(-2, 2)).rgb, l = src.Sample(s, uv + texel * float2(0, 2)).rgb, m = src.Sample(s, uv + texel * float2(2, 2)).rgb;
    float3 g0 = KarisBonePassLite((a + b + f + g) * 0.25), g1 = KarisBonePassLite((b + c + g + h) * 0.25), g2 = KarisBonePassLite((f + g + k + l) * 0.25), g3 = KarisBonePassLite((g + h + l + m) * 0.25), g4 = KarisBonePassLite((d + e + i + j) * 0.25);
    return g0 * 0.125 + g1 * 0.125 + g2 * 0.125 + g3 * 0.125 + g4 * 0.5;
}
float3 UpBonePassLite(Texture2D src, SamplerState s, float2 uv, float2 texel, float radius) {
    float4 o = texel.xyxy * float4(1, 1, -1, 0) * radius;
    float3 sum = src.Sample(s, uv - o.xy).rgb + 2 * src.Sample(s, uv - o.wy).rgb + src.Sample(s, uv + o.zy).rgb;
    sum += 2 * src.Sample(s, uv - o.xw).rgb + 4 * src.Sample(s, uv).rgb + 2 * src.Sample(s, uv + o.xw).rgb;
    sum += src.Sample(s, uv - o.zy).rgb + 2 * src.Sample(s, uv + o.wy).rgb + src.Sample(s, uv + o.xy).rgb;
    return sum * (1.0 / 16.0) * 1.02;
}

struct LayerPassOut {
    float4 Albedo   : SV_Target0;
    float4 Normal   : SV_Target1;
    float4 Material : SV_Target2;
    float2 Velocity : SV_Target3;
};
float2 OctWrapLayerPass(float2 v) { return (1.0 - abs(v.yx)) * float2(v.x >= 0 ? 1 : -1, v.y >= 0 ? 1 : -1); }
float2 OctEncodeLayerPass(float3 n) {
    n /= (abs(n.x) + abs(n.y) + abs(n.z));
    n.xy = n.z >= 0 ? n.xy : OctWrapLayerPass(n.xy);
    return n.xy * 0.5 + 0.5;
}
LayerPassOut MainLayerPass(float4 pos : SV_Position, float3 nrm : NORMAL, float2 uv : TEXCOORD0, float4 curClip : TEXCOORD1, float4 prevClip : TEXCOORD2) {
    LayerPassOut o;
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(2.0, 2.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 1.05, albedo.a);
    o.Normal = float4(OctEncodeLayerPass(n), saturate(gRoughnessScale * 1.1), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.25, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
    return o;
}

struct FencePassOut {
    float4 Albedo   : SV_Target0;
    float4 Normal   : SV_Target1;
    float4 Material : SV_Target2;
    float2 Velocity : SV_Target3;
};
float2 OctWrapFencePass(float2 v) { return (1.0 - abs(v.yx)) * float2(v.x >= 0 ? 1 : -1, v.y >= 0 ? 1 : -1); }
float2 OctEncodeFencePass(float3 n) {
    n /= (abs(n.x) + abs(n.y) + abs(n.z));
    n.xy = n.z >= 0 ? n.xy : OctWrapFencePass(n.xy);
    return n.xy * 0.5 + 0.5;
}
FencePassOut MainFencePass(float4 pos : SV_Position, float3 nrm : NORMAL, float2 uv : TEXCOORD0, float4 curClip : TEXCOORD1, float4 prevClip : TEXCOORD2) {
    FencePassOut o;
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(2.0, 1.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 1.0, albedo.a);
    o.Normal = float4(OctEncodeFencePass(n), saturate(gRoughnessScale * 1.1), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.25, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
    return o;
}

struct BucketPassOut {
    float4 Albedo   : SV_Target0;
    float4 Normal   : SV_Target1;
    float4 Material : SV_Target2;
    float2 Velocity : SV_Target3;
};
float2 OctWrapBucketPass(float2 v) { return (1.0 - abs(v.yx)) * float2(v.x >= 0 ? 1 : -1, v.y >= 0 ? 1 : -1); }
float2 OctEncodeBucketPass(float3 n) {
    n /= (abs(n.x) + abs(n.y) + abs(n.z));
    n.xy = n.z >= 0 ? n.xy : OctWrapBucketPass(n.xy);
    return n.xy * 0.5 + 0.5;
}
BucketPassOut MainBucketPass(float4 pos : SV_Position, float3 nrm : NORMAL, float2 uv : TEXCOORD0, float4 curClip : TEXCOORD1, float4 prevClip : TEXCOORD2) {
    BucketPassOut o;
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(1.0, 4.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 0.98, albedo.a);
    o.Normal = float4(OctEncodeBucketPass(n), saturate(gRoughnessScale * 1.1), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.0, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
    return o;
}

float3 KarisTilePassPacked(float3 c) { return c / (1.0 + dot(c, float3(0.2126, 0.7152, 0.0722))); }
float3 DownTilePassPacked(Texture2D src, SamplerState s, float2 uv, float2 texel) {
    float3 a = src.Sample(s, uv + texel * float2(-2, -2)).rgb, b = src.Sample(s, uv + texel * float2(0, -2)).rgb, c = src.Sample(s, uv + texel * float2(2, -2)).rgb;
    float3 d = src.Sample(s, uv + texel * float2(-1, -1)).rgb, e = src.Sample(s, uv + texel * float2(1, -1)).rgb;
    float3 f = src.Sample(s, uv + texel * float2(-2, 0)).rgb, g = src.Sample(s, uv).rgb, h = src.Sample(s, uv + texel * float2(2, 0)).rgb;
    float3 i = src.Sample(s, uv + texel * float2(-1, 1)).rgb, j = src.Sample(s, uv + texel * float2(1, 1)).rgb;
    float3 k = src.Sample(s, uv + texel * float2(-2, 2)).rgb, l = src.Sample(s, uv + texel * float2(0, 2)).rgb, m = src.Sample(s, uv + texel * float2(2, 2)).rgb;
    float3 g0 = KarisTilePassPacked((a + b + f + g) * 0.25), g1 = KarisTilePassPacked((b + c + g + h) * 0.25), g2 = KarisTilePassPacked((f + g + k + l) * 0.25), g3 = KarisTilePassPacked((g + h + l + m) * 0.25), g4 = KarisTilePassPacked((d + e + i + j) * 0.25);
    return g0 * 0.125 + g1 * 0.125 + g2 * 0.125 + g3 * 0.125 + g4 * 0.5;
}
float3 UpTilePassPacked(Texture2D src, SamplerState s, float2 uv, float2 texel, float radius) {
    float4 o = texel.xyxy * float4(1, 1, -1, 0) * radius;
    float3 sum = src.Sample(s, uv - o.xy).rgb + 2 * src.Sample(s, uv - o.wy).rgb + src.Sample(s, uv + o.zy).rgb;
    sum += 2 * src.Sample(s, uv - o.xw).rgb + 4 * src.Sample(s, uv).rgb + 2 * src.Sample(s, uv + o.xw).rgb;
    sum += src.Sample(s, uv - o.zy).rgb + 2 * src.Sample(s, uv + o.wy).rgb + src.Sample(s, uv + o.xy).rgb;
    return sum * 0.0625;
}

float3 AcesReplicaPass(float3 x) { return saturate((x * (2.651 * x + 0.046)) / (x * (2.372 * x + 0.521) + 0.147)); }
float3 HableReplicaPass(float3 x) {
    const float A = 0.138, B = 0.539, C = 0.102, D = 0.211, E = 0.017, F = 0.284;
    return ((x * (A * x + C * B) + D * E) / (x * (A * x + B) + D * F)) - E / F;
}
float3 TonemapReplicaPass(float3 hdr, float exposure, Texture3D lut, SamplerState s) {
    float3 c = hdr * exposure;
    c = lerp(AcesReplicaPass(c), HableReplicaPass(c) / HableReplicaPass(float3(10.48, 10.08, 10.89)), 0.15);
    c = pow(c, 1.0 / 2.2);
    return lut.Sample(s, c * (31.0 / 32.0) + 0.5 / 32.0).rgb;
}

float3 AcesHandlePass(float3 x) { return saturate((x * (2.563 * x + 0.031)) / (x * (2.354 * x + 0.551) + 0.158)); }
float3 HableHandlePass(float3 x) {
    const float A = 0.124, B = 0.467, C = 0.103, D = 0.196, E = 0.012, F = 0.298;
    return ((x * (A * x + C * B) + D * E) / (x * (A * x + B) + D * F)) - E / F;
}
float3 TonemapHandlePass(float3 hdr, float exposure, Texture3D lut, SamplerState s) {
    float3 c = hdr * exposure;
    c = lerp(AcesHandlePass(c), HableHandlePass(c) / HableHandlePass(float3(10.97, 10.86, 11.40)), 0.07);
    c = pow(c, 1.0 / 2.2);
    return lut.Sample(s, c * (31.0 / 32.0) + 0.5 / 32.0).rgb;
}

struct ChannelPassOut {
    float4 Albedo   : SV_Target0;
    float4 Normal   : SV_Target1;
    float4 Material : SV_Target2;
    float2 Velocity : SV_Target3;
};
float2 OctWrapChannelPass(float2 v) { return (1.0 - abs(v.yx)) * float2(v.x >= 0 ? 1 : -1, v.y >= 0 ? 1 : -1); }
float2 OctEncodeChannelPass(float3 n) {
    n /= (abs(n.x) + abs(n.y) + abs(n.z));
    n.xy = n.z >= 0 ? n.xy : OctWrapChannelPass(n.xy);
    return n.xy * 0.5 + 0.5;
}
ChannelPassOut MainChannelPass(float4 pos : SV_Position, float3 nrm : NORMAL, float2 uv : TEXCOORD0, float4 curClip : TEXCOORD1, float4 prevClip : TEXCOORD2) {
    ChannelPassOut o;
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(4.0, 2.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 0.98, albedo.a);
    o.Normal = float4(OctEncodeChannelPass(n), saturate(gRoughnessScale * 0.9), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.0, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
    return o;
}

static const float2 kPoisson4A47[48] = {
    float2(0.09325, -0.54251), float2(-0.72038, -0.08375), float2(0.17831, 0.77317),
    float2(0.47462, 0.24191), float2(-0.35219, -0.36241), float2(-0.08676, -0.81289),
    float2(0.26020, -0.91085), float2(-0.52360, -0.24590), float2(0.19315, 0.31466),
    float2(0.12114, 0.05078), float2(-0.21792, -0.39343), float2(0.25709, 0.08468),
    float2(0.05405, 0.64424), float2(-0.06740, 0.06098), float2(0.12048, -0.29879),
    float2(0.08986, -0.52673), float2(-0.30113, 0.21194), float2(0.01471, -0.49193),
    float2(0.09288, -0.22639), float2(0.77494, -0.50822), float2(-0.74072, 0.67055),
    float2(-0.38827, -0.90745), float2(-0.47736, -0.74466), float2(-0.26743, 0.26374),
    float2(-0.64899, 0.75147), float2(-0.39895, 0.24739), float2(-0.08946, 0.71534),
    float2(-0.58361, 0.44495), float2(0.17028, -0.82467), float2(0.54068, -0.72129),
    float2(0.17035, 0.28491), float2(0.10079, -0.59175), float2(0.02393, -0.07882),
    float2(0.10946, 0.85872), float2(0.38434, -0.08057), float2(0.01632, -0.38199),
    float2(-0.01855, 0.85897), float2(-0.59401, 0.48263), float2(0.10758, 0.14794),
    float2(-0.78354, 0.25046), float2(-0.19350, 0.56774), float2(-0.90185, -0.29488),
    float2(-0.57381, -0.42996), float2(0.25022, -0.52993), float2(-0.49705, 0.08128),
    float2(0.10848, 0.89109), float2(-0.37667, -0.25302), float2(0.79597, -0.52107)
};

static const float3 kSsaoKernelEpochPassStable[48] = {
    float3(0.00851, 0.09153, 0.03938),
    float3(-0.07157, -0.01851, 0.06792),
    float3(-0.05266, -0.04950, 0.07136),
    float3(0.05825, -0.00013, 0.08557),
    float3(0.07112, -0.07341, 0.02902),
    float3(0.01486, -0.06673, 0.08587),
    float3(0.04080, -0.08424, 0.06519),
    float3(-0.10377, 0.04164, 0.04114),
    float3(-0.07149, 0.09547, 0.03742),
    float3(0.07010, -0.02198, 0.10923),
    float3(0.13403, 0.00046, 0.03706),
    float3(0.02960, 0.00422, 0.14420),
    float3(0.00281, 0.10873, 0.11218),
    float3(0.11962, -0.08798, 0.07424),
    float3(-0.03764, -0.12403, 0.11989),
    float3(0.04363, -0.18224, 0.01368),
    float3(-0.16009, -0.07699, 0.09190),
    float3(0.16523, -0.11757, 0.06478),
    float3(0.04728, -0.18193, 0.12648),
    float3(0.15917, 0.13821, 0.11684),
    float3(-0.15890, 0.17346, 0.10161),
    float3(-0.08868, -0.15269, 0.20725),
    float3(-0.25121, -0.09346, 0.10824),
    float3(0.12634, 0.21513, 0.17828),
    float3(0.09856, 0.27761, 0.13726),
    float3(-0.07021, -0.32208, 0.09884),
    float3(-0.29669, -0.06242, 0.20155),
    float3(0.19068, -0.17123, 0.28699),
    float3(0.04096, 0.31464, 0.25370),
    float3(-0.30846, 0.12889, 0.26807),
    float3(0.10878, 0.39384, 0.19227),
    float3(0.05293, 0.43936, 0.17367),
    float3(0.11835, 0.31592, 0.36903),
    float3(0.28740, 0.24079, 0.36805),
    float3(0.46124, 0.10601, 0.28326),
    float3(-0.10901, 0.50728, 0.25586),
    float3(-0.54159, 0.11271, 0.24804),
    float3(-0.30885, -0.37692, 0.40679),
    float3(0.47253, -0.32258, 0.33710),
    float3(0.26573, 0.15239, 0.62289),
    float3(0.46083, -0.24384, 0.50379),
    float3(0.10140, -0.53749, 0.52281),
    float3(0.01853, -0.20263, 0.76238),
    float3(0.51046, 0.37752, 0.52252),
    float3(-0.05239, 0.61072, 0.59787),
    float3(0.71195, 0.23409, 0.48191),
    float3(0.32176, -0.76307, 0.41559),
    float3(-0.28357, -0.71007, 0.58528)
};
float SsaoEpochPassStable(float2 uv, float3 viewPos, float3 viewNrm, float2 noiseScale) {
    float3 rv = gNoise.Sample(gPointWrap, uv * noiseScale).xyz * 2.0 - 1.0;
    float3 t = normalize(rv - viewNrm * dot(rv, viewNrm));
    float3x3 tbn = float3x3(t, cross(viewNrm, t), viewNrm);
    float occ = 0.0;
    [unroll]
    for (int i = 0; i < 48; ++i) {
        float3 sp = viewPos + mul(kSsaoKernelEpochPassStable[i], tbn) * 0.4;
        float4 pp = mul(gProj, float4(sp, 1.0));
        float2 suv = pp.xy / pp.w * float2(0.5, -0.5) + 0.5;
        float d = gLinearDepth.SampleLevel(gPointClamp, suv, 0);
        occ += (d <= sp.z - 0.02 ? 1.0 : 0.0) * smoothstep(0.0, 1.0, 1.0 / abs(viewPos.z - d));
    }
    return 1.0 - occ / 48.0;
}

float3 KarisFencePassSparse(float3 c) { return c / (1.0 + dot(c, float3(0.2126, 0.7152, 0.0722))); }
float3 DownFencePassSparse(Texture2D src, SamplerState s, float2 uv, float2 texel) {
    float3 a = src.Sample(s, uv + texel * float2(-2, -2)).rgb, b = src.Sample(s, uv + texel * float2(0, -2)).rgb, c = src.Sample(s, uv + texel * float2(2, -2)).rgb;
    float3 d = src.Sample(s, uv + texel * float2(-1, -1)).rgb, e = src.Sample(s, uv + texel * float2(1, -1)).rgb;
    float3 f = src.Sample(s, uv + texel * float2(-2, 0)).rgb, g = src.Sample(s, uv).rgb, h = src.Sample(s, uv + texel * float2(2, 0)).rgb;
    float3 i = src.Sample(s, uv + texel * float2(-1, 1)).rgb, j = src.Sample(s, uv + texel * float2(1, 1)).rgb;
    float3 k = src.Sample(s, uv + texel * float2(-2, 2)).rgb, l = src.Sample(s, uv + texel * float2(0, 2)).rgb, m = src.Sample(s, uv + texel * float2(2, 2)).rgb;
    float3 g0 = KarisFencePassSparse((a + b + f + g) * 0.25), g1 = KarisFencePassSparse((b + c + g + h) * 0.25), g2 = KarisFencePassSparse((f + g + k + l) * 0.25), g3 = KarisFencePassSparse((g + h + l + m) * 0.25), g4 = KarisFencePassSparse((d + e + i + j) * 0.25);
    return g0 * 0.125 + g1 * 0.125 + g2 * 0.125 + g3 * 0.125 + g4 * 0.5;
}
float3 UpFencePassSparse(Texture2D src, SamplerState s, float2 uv, float2 texel, float radius) {
    float4 o = texel.xyxy * float4(1, 1, -1, 0) * radius;
    float3 sum = src.Sample(s, uv - o.xy).rgb + 2 * src.Sample(s, uv - o.wy).rgb + src.Sample(s, uv + o.zy).rgb;
    sum += 2 * src.Sample(s, uv - o.xw).rgb + 4 * src.Sample(s, uv).rgb + 2 * src.Sample(s, uv + o.xw).rgb;
    sum += src.Sample(s, uv - o.zy).rgb + 2 * src.Sample(s, uv + o.wy).rgb + src.Sample(s, uv + o.xy).rgb;
    return sum * 0.0625;
}

float3 AcesIslandPass(float3 x) { return saturate((x * (2.533 * x + 0.020)) / (x * (2.432 * x + 0.531) + 0.127)); }
float3 HableIslandPass(float3 x) {
    const float A = 0.147, B = 0.507, C = 0.101, D = 0.194, E = 0.015, F = 0.304;
    return ((x * (A * x + C * B) + D * E) / (x * (A * x + B) + D * F)) - E / F;
}
float3 TonemapIslandPass(float3 hdr, float exposure, Texture3D lut, SamplerState s) {
    float3 c = hdr * exposure;
    c = lerp(AcesIslandPass(c), HableIslandPass(c) / HableIslandPass(float3(10.19, 11.62, 11.91)), 0.19);
    c = pow(c, 1.0 / 2.2);
    return lut.Sample(s, c * (31.0 / 32.0) + 0.5 / 32.0).rgb;
}

static const float3 kSsaoKernelNodePassOrdered[48] = {
    float3(0.07323, 0.04736, 0.04893),
    float3(0.03661, 0.03843, 0.08521),
    float3(-0.08901, -0.03215, 0.03685),
    float3(-0.03928, 0.06617, 0.06924),
    float3(0.10028, -0.03329, 0.01116),
    float3(-0.06845, 0.04902, 0.07043),
    float3(0.05053, -0.00513, 0.10213),
    float3(0.08740, 0.01715, 0.07913),
    float3(-0.12379, 0.01270, 0.01182),
    float3(0.09482, 0.08203, 0.04011),
    float3(0.04408, 0.03970, 0.12577),
    float3(-0.00292, -0.00190, 0.14722),
    float3(-0.13920, 0.03474, 0.06188),
    float3(0.00014, 0.16546, 0.01352),
    float3(-0.09863, -0.08560, 0.11882),
    float3(0.14205, -0.02356, 0.12070),
    float3(0.05848, -0.03458, 0.18811),
    float3(0.03229, -0.06555, 0.19996),
    float3(-0.14954, 0.07278, 0.15386),
    float3(-0.12863, -0.06656, 0.19265),
    float3(0.18867, 0.14550, 0.09432),
    float3(0.18303, -0.17278, 0.10380),
    float3(0.13773, -0.22184, 0.12400),
    float3(-0.07312, 0.20533, 0.21568),
    float3(0.15619, -0.11224, 0.26198),
    float3(0.05011, -0.23120, 0.24994),
    float3(0.18682, 0.25604, 0.17912),
    float3(0.30495, -0.06073, 0.22664),
    float3(-0.28886, -0.20337, 0.20060),
    float3(0.16378, -0.38629, 0.08707),
    float3(-0.29675, -0.32404, 0.10414),
    float3(0.12346, -0.35961, 0.28537),
    float3(0.17573, 0.41529, 0.21599),
    float3(-0.19546, -0.28838, 0.39328),
    float3(0.30415, 0.23712, 0.39432),
    float3(0.39578, -0.23646, 0.34947),
    float3(0.31750, -0.39246, 0.33572),
    float3(0.52568, 0.29175, 0.20363),
    float3(-0.43210, 0.48256, 0.14632),
    float3(0.46039, 0.17110, 0.49051),
    float3(0.61643, -0.08570, 0.37188),
    float3(0.18047, -0.01913, 0.73455),
    float3(-0.15190, -0.71058, 0.30761),
    float3(-0.20786, 0.53568, 0.58818),
    float3(0.78308, -0.31524, 0.14343),
    float3(0.47945, -0.47052, 0.58536),
    float3(-0.62934, 0.45497, 0.50542),
    float3(0.23390, 0.39016, 0.84866)
};
float SsaoNodePassOrdered(float2 uv, float3 viewPos, float3 viewNrm, float2 noiseScale) {
    float3 rv = gNoise.Sample(gPointWrap, uv * noiseScale).xyz * 2.0 - 1.0;
    float3 t = normalize(rv - viewNrm * dot(rv, viewNrm));
    float3x3 tbn = float3x3(t, cross(viewNrm, t), viewNrm);
    float occ = 0.0;
    [unroll]
    for (int i = 0; i < 48; ++i) {
        float3 sp = viewPos + mul(kSsaoKernelNodePassOrdered[i], tbn) * 1.0;
        float4 pp = mul(gProj, float4(sp, 1.0));
        float2 suv = pp.xy / pp.w * float2(0.5, -0.5) + 0.5;
        float d = gLinearDepth.SampleLevel(gPointClamp, suv, 0);
        occ += (d <= sp.z - 0.025 ? 1.0 : 0.0) * smoothstep(0.0, 1.0, 1.0 / abs(viewPos.z - d));
    }
    return 1.0 - occ / 48.0;
}

float3 KarisProbePassMt(float3 c) { return c / (1.0 + dot(c, float3(0.2126, 0.7152, 0.0722))); }
float3 DownProbePassMt(Texture2D src, SamplerState s, float2 uv, float2 texel) {
    float3 a = src.Sample(s, uv + texel * float2(-2, -2)).rgb, b = src.Sample(s, uv + texel * float2(0, -2)).rgb, c = src.Sample(s, uv + texel * float2(2, -2)).rgb;
    float3 d = src.Sample(s, uv + texel * float2(-1, -1)).rgb, e = src.Sample(s, uv + texel * float2(1, -1)).rgb;
    float3 f = src.Sample(s, uv + texel * float2(-2, 0)).rgb, g = src.Sample(s, uv).rgb, h = src.Sample(s, uv + texel * float2(2, 0)).rgb;
    float3 i = src.Sample(s, uv + texel * float2(-1, 1)).rgb, j = src.Sample(s, uv + texel * float2(1, 1)).rgb;
    float3 k = src.Sample(s, uv + texel * float2(-2, 2)).rgb, l = src.Sample(s, uv + texel * float2(0, 2)).rgb, m = src.Sample(s, uv + texel * float2(2, 2)).rgb;
    float3 g0 = KarisProbePassMt((a + b + f + g) * 0.25), g1 = KarisProbePassMt((b + c + g + h) * 0.25), g2 = KarisProbePassMt((f + g + k + l) * 0.25), g3 = KarisProbePassMt((g + h + l + m) * 0.25), g4 = KarisProbePassMt((d + e + i + j) * 0.25);
    return g0 * 0.125 + g1 * 0.125 + g2 * 0.125 + g3 * 0.125 + g4 * 0.5;
}
float3 UpProbePassMt(Texture2D src, SamplerState s, float2 uv, float2 texel, float radius) {
    float4 o = texel.xyxy * float4(1, 1, -1, 0) * radius;
    float3 sum = src.Sample(s, uv - o.xy).rgb + 2 * src.Sample(s, uv - o.wy).rgb + src.Sample(s, uv + o.zy).rgb;
    sum += 2 * src.Sample(s, uv - o.xw).rgb + 4 * src.Sample(s, uv).rgb + 2 * src.Sample(s, uv + o.xw).rgb;
    sum += src.Sample(s, uv - o.zy).rgb + 2 * src.Sample(s, uv + o.wy).rgb + src.Sample(s, uv + o.xy).rgb;
    return sum * (1.0 / 16.0);
}

