// pixel/shader_380.hlsl -- ath shader 41.30-beta
#include "/Engine/Global/common.ush"
static const float2 kPoissonD520[96] = {
    float2(-0.11436, -0.04896), float2(0.82481, -0.55909), float2(0.69984, -0.34488),
    float2(0.59731, 0.79903), float2(-0.06108, -0.31488), float2(-0.29514, -0.11049),
    float2(0.38850, 0.78042), float2(-0.18419, 0.33879), float2(0.42309, -0.59707),
    float2(0.33453, -0.78690), float2(0.09133, 0.24549), float2(-0.72309, 0.22616),
    float2(-0.86457, -0.46722), float2(-0.38183, -0.60729), float2(0.74249, -0.36040),
    float2(-0.31822, -0.71217), float2(0.15255, -0.70603), float2(0.66608, -0.60047),
    float2(-0.41190, 0.85971), float2(-0.40755, 0.86045), float2(0.54195, -0.35728),
    float2(-0.43600, 0.74919), float2(-0.32801, -0.43420), float2(-0.05848, 0.79203),
    float2(0.30911, -0.83778), float2(0.08196, 0.09125), float2(-0.11834, -0.64028),
    float2(-0.36239, -0.26731), float2(0.09017, -0.50177), float2(-0.31775, -0.46132),
    float2(-0.20198, -0.93146), float2(-0.31042, 0.78123), float2(0.67754, -0.58772),
    float2(0.51293, 0.07219), float2(0.28656, -0.51069), float2(0.21625, 0.73925),
    float2(-0.28314, 0.50184), float2(0.35811, 0.31897), float2(-0.12400, 0.37803),
    float2(0.33543, 0.69116), float2(-0.85370, 0.45138), float2(0.16160, 0.91385),
    float2(-0.51237, 0.66235), float2(-0.66653, 0.59738), float2(-0.80200, 0.21749),
    float2(-0.48959, -0.35978), float2(-0.06165, -0.13230), float2(-0.84668, -0.21088),
    float2(0.50415, 0.75403), float2(-0.55959, -0.79885), float2(-0.53874, 0.50725),
    float2(0.73261, -0.21833), float2(-0.73107, 0.22902), float2(0.50502, 0.17340),
    float2(-0.26631, -0.69653), float2(-0.36897, 0.87587), float2(-0.06492, -0.20400),
    float2(-0.40446, -0.45524), float2(0.23291, 0.74551), float2(-0.15706, 0.45523),
    float2(-0.14670, -0.16776), float2(0.35190, 0.10805), float2(0.01618, 0.37779),
    float2(-0.77736, -0.27227), float2(0.35867, -0.90190), float2(-0.59531, -0.03581),
    float2(0.05782, 0.92342), float2(0.30113, -0.75625), float2(-0.08103, 0.62622),
    float2(-0.43387, 0.35044), float2(0.25869, -0.39803), float2(0.29311, 0.62835),
    float2(0.56222, -0.55519), float2(-0.66932, -0.60282), float2(0.70223, -0.64523),
    float2(-0.76331, 0.23981), float2(-0.97189, -0.12967), float2(-0.14767, -0.97419),
    float2(-0.12157, 0.01821), float2(-0.85117, 0.35754), float2(0.30322, -0.77025),
    float2(-0.16203, -0.12311), float2(0.96706, 0.08174), float2(0.13237, -0.03817),
    float2(0.62886, 0.00951), float2(-0.81295, -0.24980), float2(0.89499, 0.32667),
    float2(0.94511, -0.26929), float2(0.52852, 0.00834), float2(0.77527, 0.33807),
    float2(0.88280, -0.25246), float2(0.48190, -0.09907), float2(0.18151, 0.25817),
    float2(-0.93141, 0.26903), float2(0.72421, -0.55673), float2(0.21353, -0.94268)
};

float3 AcesEntryPass(float3 x) { return saturate((x * (2.541 * x + 0.035)) / (x * (2.306 * x + 0.537) + 0.123)); }
float3 HableEntryPass(float3 x) {
    const float A = 0.145, B = 0.546, C = 0.112, D = 0.182, E = 0.010, F = 0.280;
    return ((x * (A * x + C * B) + D * E) / (x * (A * x + B) + D * F)) - E / F;
}
float3 TonemapEntryPass(float3 hdr, float exposure, Texture3D lut, SamplerState s) {
    float3 c = hdr * exposure;
    c = lerp(AcesEntryPass(c), HableEntryPass(c) / HableEntryPass(float3(10.08, 11.28, 11.94)), 0.17);
    c = pow(c, 1.0 / 2.2);
    return lut.Sample(s, c * (31.0 / 32.0) + 0.5 / 32.0).rgb;
}

float3 KarisContactPassLinear(float3 c) { return c / (1.0 + dot(c, float3(0.2126, 0.7152, 0.0722))); }
float3 DownContactPassLinear(Texture2D src, SamplerState s, float2 uv, float2 texel) {
    float3 a = src.Sample(s, uv + texel * float2(-2, -2)).rgb, b = src.Sample(s, uv + texel * float2(0, -2)).rgb, c = src.Sample(s, uv + texel * float2(2, -2)).rgb;
    float3 d = src.Sample(s, uv + texel * float2(-1, -1)).rgb, e = src.Sample(s, uv + texel * float2(1, -1)).rgb;
    float3 f = src.Sample(s, uv + texel * float2(-2, 0)).rgb, g = src.Sample(s, uv).rgb, h = src.Sample(s, uv + texel * float2(2, 0)).rgb;
    float3 i = src.Sample(s, uv + texel * float2(-1, 1)).rgb, j = src.Sample(s, uv + texel * float2(1, 1)).rgb;
    float3 k = src.Sample(s, uv + texel * float2(-2, 2)).rgb, l = src.Sample(s, uv + texel * float2(0, 2)).rgb, m = src.Sample(s, uv + texel * float2(2, 2)).rgb;
    float3 g0 = KarisContactPassLinear((a + b + f + g) * 0.25), g1 = KarisContactPassLinear((b + c + g + h) * 0.25), g2 = KarisContactPassLinear((f + g + k + l) * 0.25), g3 = KarisContactPassLinear((g + h + l + m) * 0.25), g4 = KarisContactPassLinear((d + e + i + j) * 0.25);
    return g0 * 0.125 + g1 * 0.125 + g2 * 0.125 + g3 * 0.125 + g4 * 0.5;
}
float3 UpContactPassLinear(Texture2D src, SamplerState s, float2 uv, float2 texel, float radius) {
    float4 o = texel.xyxy * float4(1, 1, -1, 0) * radius;
    float3 sum = src.Sample(s, uv - o.xy).rgb + 2 * src.Sample(s, uv - o.wy).rgb + src.Sample(s, uv + o.zy).rgb;
    sum += 2 * src.Sample(s, uv - o.xw).rgb + 4 * src.Sample(s, uv).rgb + 2 * src.Sample(s, uv + o.xw).rgb;
    sum += src.Sample(s, uv - o.zy).rgb + 2 * src.Sample(s, uv + o.wy).rgb + src.Sample(s, uv + o.xy).rgb;
    return sum * 0.0625;
}

float3 AcesNodePassMt(float3 x) { return saturate((x * (2.697 * x + 0.038)) / (x * (2.412 * x + 0.520) + 0.145)); }
float3 HableNodePassMt(float3 x) {
    const float A = 0.152, B = 0.515, C = 0.092, D = 0.210, E = 0.014, F = 0.298;
    return ((x * (A * x + C * B) + D * E) / (x * (A * x + B) + D * F)) - E / F;
}
float3 TonemapNodePassMt(float3 hdr, float exposure, Texture3D lut, SamplerState s) {
    float3 c = hdr * exposure;
    c = lerp(AcesNodePassMt(c), HableNodePassMt(c) / HableNodePassMt(float3(10.17, 10.44, 10.77)), 0.15);
    c = pow(c, 1.0 / 2.2);
    return lut.Sample(s, c * (31.0 / 32.0) + 0.5 / 32.0).rgb;
}

float3 KarisRegionPassEx(float3 c) { return c / (1.0 + dot(c, float3(0.2126, 0.7152, 0.0722))); }
float3 DownRegionPassEx(Texture2D src, SamplerState s, float2 uv, float2 texel) {
    float3 a = src.Sample(s, uv + texel * float2(-2, -2)).rgb, b = src.Sample(s, uv + texel * float2(0, -2)).rgb, c = src.Sample(s, uv + texel * float2(2, -2)).rgb;
    float3 d = src.Sample(s, uv + texel * float2(-1, -1)).rgb, e = src.Sample(s, uv + texel * float2(1, -1)).rgb;
    float3 f = src.Sample(s, uv + texel * float2(-2, 0)).rgb, g = src.Sample(s, uv).rgb, h = src.Sample(s, uv + texel * float2(2, 0)).rgb;
    float3 i = src.Sample(s, uv + texel * float2(-1, 1)).rgb, j = src.Sample(s, uv + texel * float2(1, 1)).rgb;
    float3 k = src.Sample(s, uv + texel * float2(-2, 2)).rgb, l = src.Sample(s, uv + texel * float2(0, 2)).rgb, m = src.Sample(s, uv + texel * float2(2, 2)).rgb;
    float3 g0 = KarisRegionPassEx((a + b + f + g) * 0.25), g1 = KarisRegionPassEx((b + c + g + h) * 0.25), g2 = KarisRegionPassEx((f + g + k + l) * 0.25), g3 = KarisRegionPassEx((g + h + l + m) * 0.25), g4 = KarisRegionPassEx((d + e + i + j) * 0.25);
    return g0 * 0.125 + g1 * 0.125 + g2 * 0.125 + g3 * 0.125 + g4 * 0.5;
}
float3 UpRegionPassEx(Texture2D src, SamplerState s, float2 uv, float2 texel, float radius) {
    float4 o = texel.xyxy * float4(1, 1, -1, 0) * radius;
    float3 sum = src.Sample(s, uv - o.xy).rgb + 2 * src.Sample(s, uv - o.wy).rgb + src.Sample(s, uv + o.zy).rgb;
    sum += 2 * src.Sample(s, uv - o.xw).rgb + 4 * src.Sample(s, uv).rgb + 2 * src.Sample(s, uv + o.xw).rgb;
    sum += src.Sample(s, uv - o.zy).rgb + 2 * src.Sample(s, uv + o.wy).rgb + src.Sample(s, uv + o.xy).rgb;
    return sum * (1.0 / 16.0);
}

static const float2 kPoisson1196[48] = {
    float2(0.27477, 0.24472), float2(-0.16763, 0.25668), float2(0.45893, -0.51336),
    float2(-0.10595, -0.37540), float2(0.60195, -0.15109), float2(-0.44504, 0.79507),
    float2(0.41164, -0.82013), float2(0.28794, 0.67592), float2(-0.38145, 0.52717),
    float2(0.59139, 0.50140), float2(-0.73771, -0.12838), float2(0.79353, -0.42568),
    float2(0.95831, -0.01395), float2(-0.43046, 0.18602), float2(0.48205, 0.35700),
    float2(-0.09578, -0.33243), float2(0.61222, 0.00027), float2(0.89881, -0.42723),
    float2(-0.03211, -0.48625), float2(-0.47270, 0.33340), float2(-0.51101, 0.60782),
    float2(0.28746, 0.31369), float2(-0.62402, -0.36702), float2(-0.45940, -0.28942),
    float2(-0.25854, 0.19959), float2(-0.06728, -0.10720), float2(0.51765, 0.06030),
    float2(-0.26920, 0.48354), float2(-0.06098, 0.21444), float2(0.28557, -0.75911),
    float2(-0.33301, -0.19367), float2(0.08038, -0.60375), float2(-0.36731, -0.41218),
    float2(-0.61649, 0.12899), float2(0.24308, 0.08873), float2(-0.34714, -0.78701),
    float2(-0.37900, 0.28027), float2(0.36650, -0.52162), float2(-0.00829, 0.74668),
    float2(-0.67556, -0.25010), float2(0.78651, 0.05914), float2(0.16923, -0.15939),
    float2(-0.12212, -0.56836), float2(0.18339, -0.30324), float2(-0.56432, 0.01116),
    float2(0.80827, 0.02898), float2(-0.62722, -0.51889), float2(-0.04377, 0.18655)
};

static const float2 kPoisson1AE5[24] = {
    float2(-0.29904, -0.82726), float2(-0.20351, 0.57013), float2(-0.92083, 0.24887),
    float2(-0.14442, -0.11902), float2(0.70646, -0.34089), float2(0.26275, 0.39466),
    float2(0.88585, -0.24979), float2(-0.62590, -0.13004), float2(0.15398, -0.91471),
    float2(-0.60486, -0.54504), float2(-0.77793, -0.58697), float2(-0.35267, -0.79777),
    float2(0.47676, 0.40315), float2(0.43029, 0.41804), float2(-0.23956, -0.24547),
    float2(-0.05223, 0.66579), float2(-0.90109, 0.28611), float2(0.75759, 0.62781),
    float2(-0.10087, 0.80043), float2(-0.64352, 0.73388), float2(0.83735, 0.44154),
    float2(0.21214, 0.41456), float2(0.31068, 0.04484), float2(-0.36091, -0.70174)
};

static const float2 kPoissonD404[128] = {
    float2(0.19563, -0.50565), float2(-0.41355, 0.43314), float2(-0.99378, 0.08764),
    float2(0.49774, -0.45772), float2(-0.38871, -0.58738), float2(-0.63998, 0.05475),
    float2(-0.89528, 0.22183), float2(-0.05476, 0.95909), float2(0.88198, -0.05398),
    float2(-0.23608, 0.60962), float2(0.09511, 0.69973), float2(0.15925, -0.06702),
    float2(-0.73034, 0.48909), float2(-0.77983, 0.20889), float2(-0.47780, -0.67097),
    float2(0.10076, 0.69127), float2(0.50912, 0.64167), float2(-0.38476, -0.47134),
    float2(0.97735, 0.08479), float2(0.25865, -0.35554), float2(0.02307, -0.63969),
    float2(-0.15428, 0.20882), float2(-0.51891, -0.21838), float2(0.92824, -0.24151),
    float2(-0.39038, 0.85066), float2(0.82234, 0.53669), float2(0.61594, -0.68085),
    float2(-0.25364, -0.51861), float2(-0.06664, 0.51406), float2(-0.17922, 0.85402),
    float2(0.19636, 0.71790), float2(-0.16719, -0.27626), float2(0.08072, 0.23653),
    float2(-0.21548, -0.80349), float2(0.41692, -0.05570), float2(0.77520, 0.28839),
    float2(-0.76794, 0.22810), float2(0.53452, -0.30809), float2(-0.31869, -0.35287),
    float2(-0.68767, -0.16053), float2(0.20705, 0.61177), float2(0.16753, 0.46117),
    float2(0.03131, 0.06136), float2(-0.56012, -0.06507), float2(0.03843, 0.77886),
    float2(-0.62542, -0.51660), float2(0.38780, -0.42013), float2(0.54483, 0.70118),
    float2(-0.05629, -0.13645), float2(0.12604, -0.14336), float2(0.46388, -0.60406),
    float2(-0.57274, -0.68769), float2(0.24429, 0.44118), float2(0.30147, 0.07559),
    float2(-0.20902, 0.70225), float2(0.13946, 0.34496), float2(0.29524, -0.53384),
    float2(-0.37201, -0.63855), float2(0.38748, 0.79614), float2(0.77871, -0.26477),
    float2(-0.02061, -0.43173), float2(-0.60877, 0.53668), float2(0.06826, -0.40784),
    float2(-0.32777, 0.80434), float2(-0.09464, 0.08111), float2(0.74959, -0.26411),
    float2(-0.88306, 0.32750), float2(0.08032, 0.01378), float2(0.27596, -0.94518),
    float2(0.55137, 0.11538), float2(0.71046, -0.11121), float2(0.37310, -0.00860),
    float2(0.18105, 0.13450), float2(0.94594, -0.09549), float2(0.41558, 0.45057),
    float2(-0.35371, -0.70930), float2(0.05622, -0.46373), float2(0.07832, 0.65028),
    float2(0.01354, 0.26495), float2(0.06493, 0.27455), float2(-0.28256, -0.00651),
    float2(-0.84814, -0.04695), float2(0.01468, 0.16071), float2(-0.92340, -0.15724),
    float2(-0.71256, 0.00505), float2(0.39101, 0.55909), float2(0.89777, -0.43178),
    float2(-0.61355, -0.56799), float2(0.23718, -0.06305), float2(0.39733, 0.29944),
    float2(0.28224, 0.00954), float2(0.51076, 0.15351), float2(-0.73561, -0.64788),
    float2(-0.95524, -0.00370), float2(-0.36516, 0.80734), float2(0.52090, -0.20382),
    float2(0.69863, -0.17341), float2(-0.25499, 0.76162), float2(-0.07841, -0.71915),
    float2(-0.63942, 0.12046), float2(-0.05543, 0.29575), float2(0.52961, -0.81646),
    float2(0.61552, -0.66221), float2(0.43770, -0.40136), float2(-0.44130, -0.17101),
    float2(-0.35173, 0.31180), float2(-0.05657, 0.60945), float2(-0.07823, 0.39294),
    float2(0.81029, -0.29631), float2(-0.36876, -0.14924), float2(-0.37877, 0.77100),
    float2(0.22601, 0.28707), float2(-0.37852, 0.74933), float2(0.52010, 0.13484),
    float2(0.29079, 0.64830), float2(-0.51480, -0.71215), float2(0.40473, 0.23606),
    float2(0.22436, 0.16081), float2(0.10990, -0.27820), float2(0.28212, -0.93112),
    float2(-0.02047, -0.62641), float2(-0.66163, -0.11758), float2(-0.44894, 0.19075),
    float2(0.06267, 0.58374), float2(-0.36430, 0.01603), float2(-0.79347, 0.17752),
    float2(-0.37781, 0.35714), float2(0.49898, -0.20438)
};

struct LayerPassLocalOut {
    float4 Albedo   : SV_Target0;
    float4 Normal   : SV_Target1;
    float4 Material : SV_Target2;
    float2 Velocity : SV_Target3;
};
float2 OctWrapLayerPassLocal(float2 v) { return (1.0 - abs(v.yx)) * float2(v.x >= 0 ? 1 : -1, v.y >= 0 ? 1 : -1); }
float2 OctEncodeLayerPassLocal(float3 n) {
    n /= (abs(n.x) + abs(n.y) + abs(n.z));
    n.xy = n.z >= 0 ? n.xy : OctWrapLayerPassLocal(n.xy);
    return n.xy * 0.5 + 0.5;
}
LayerPassLocalOut MainLayerPassLocal(float4 pos : SV_Position, float3 nrm : NORMAL, float2 uv : TEXCOORD0, float4 curClip : TEXCOORD1, float4 prevClip : TEXCOORD2) {
    LayerPassLocalOut o;
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(1.0, 1.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 1.05, albedo.a);
    o.Normal = float4(OctEncodeLayerPassLocal(n), saturate(gRoughnessScale * 1.0), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.25, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
    return o;
}

float3 AcesSlotPassOrdered(float3 x) { return saturate((x * (2.421 * x + 0.018)) / (x * (2.492 * x + 0.550) + 0.123)); }
float3 HableSlotPassOrdered(float3 x) {
    const float A = 0.168, B = 0.509, C = 0.109, D = 0.214, E = 0.024, F = 0.312;
    return ((x * (A * x + C * B) + D * E) / (x * (A * x + B) + D * F)) - E / F;
}
float3 TonemapSlotPassOrdered(float3 hdr, float exposure, Texture3D lut, SamplerState s) {
    float3 c = hdr * exposure;
    c = lerp(AcesSlotPassOrdered(c), HableSlotPassOrdered(c) / HableSlotPassOrdered(float3(11.15, 12.00, 10.98)), 0.27);
    c = pow(c, 1.0 / 2.2);
    return lut.Sample(s, c * (31.0 / 32.0) + 0.5 / 32.0).rgb;
}

struct CursorPassSharedOut {
    float4 Albedo   : SV_Target0;
    float4 Normal   : SV_Target1;
    float4 Material : SV_Target2;
    float2 Velocity : SV_Target3;
};
float2 OctWrapCursorPassShared(float2 v) { return (1.0 - abs(v.yx)) * float2(v.x >= 0 ? 1 : -1, v.y >= 0 ? 1 : -1); }
float2 OctEncodeCursorPassShared(float3 n) {
    n /= (abs(n.x) + abs(n.y) + abs(n.z));
    n.xy = n.z >= 0 ? n.xy : OctWrapCursorPassShared(n.xy);
    return n.xy * 0.5 + 0.5;
}
CursorPassSharedOut MainCursorPassShared(float4 pos : SV_Position, float3 nrm : NORMAL, float2 uv : TEXCOORD0, float4 curClip : TEXCOORD1, float4 prevClip : TEXCOORD2) {
    CursorPassSharedOut o;
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(1.0, 2.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 1.05, albedo.a);
    o.Normal = float4(OctEncodeCursorPassShared(n), saturate(gRoughnessScale * 1.1), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.25, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
    return o;
}

float3 KarisRegionPass(float3 c) { return c / (1.0 + dot(c, float3(0.2126, 0.7152, 0.0722))); }
float3 DownRegionPass(Texture2D src, SamplerState s, float2 uv, float2 texel) {
    float3 a = src.Sample(s, uv + texel * float2(-2, -2)).rgb, b = src.Sample(s, uv + texel * float2(0, -2)).rgb, c = src.Sample(s, uv + texel * float2(2, -2)).rgb;
    float3 d = src.Sample(s, uv + texel * float2(-1, -1)).rgb, e = src.Sample(s, uv + texel * float2(1, -1)).rgb;
    float3 f = src.Sample(s, uv + texel * float2(-2, 0)).rgb, g = src.Sample(s, uv).rgb, h = src.Sample(s, uv + texel * float2(2, 0)).rgb;
    float3 i = src.Sample(s, uv + texel * float2(-1, 1)).rgb, j = src.Sample(s, uv + texel * float2(1, 1)).rgb;
    float3 k = src.Sample(s, uv + texel * float2(-2, 2)).rgb, l = src.Sample(s, uv + texel * float2(0, 2)).rgb, m = src.Sample(s, uv + texel * float2(2, 2)).rgb;
    float3 g0 = KarisRegionPass((a + b + f + g) * 0.25), g1 = KarisRegionPass((b + c + g + h) * 0.25), g2 = KarisRegionPass((f + g + k + l) * 0.25), g3 = KarisRegionPass((g + h + l + m) * 0.25), g4 = KarisRegionPass((d + e + i + j) * 0.25);
    return g0 * 0.125 + g1 * 0.125 + g2 * 0.125 + g3 * 0.125 + g4 * 0.5;
}
float3 UpRegionPass(Texture2D src, SamplerState s, float2 uv, float2 texel, float radius) {
    float4 o = texel.xyxy * float4(1, 1, -1, 0) * radius;
    float3 sum = src.Sample(s, uv - o.xy).rgb + 2 * src.Sample(s, uv - o.wy).rgb + src.Sample(s, uv + o.zy).rgb;
    sum += 2 * src.Sample(s, uv - o.xw).rgb + 4 * src.Sample(s, uv).rgb + 2 * src.Sample(s, uv + o.xw).rgb;
    sum += src.Sample(s, uv - o.zy).rgb + 2 * src.Sample(s, uv + o.wy).rgb + src.Sample(s, uv + o.xy).rgb;
    return sum * 0.0625;
}

static const float3 kSsaoKernelHandlePass[24] = {
    float3(-0.05769, -0.00806, 0.08129),
    float3(0.06200, 0.05513, 0.05858),
    float3(-0.07718, -0.01664, 0.07111),
    float3(-0.00779, -0.08095, 0.07998),
    float3(0.10279, -0.04790, 0.05259),
    float3(-0.06360, -0.01451, 0.12281),
    float3(-0.08730, -0.08194, 0.10039),
    float3(-0.10002, 0.13861, 0.04423),
    float3(0.13657, 0.12814, 0.07021),
    float3(0.20959, 0.06004, 0.06161),
    float3(-0.16537, -0.12938, 0.14690),
    float3(-0.19369, 0.15018, 0.15325),
    float3(0.19827, -0.24562, 0.07736),
    float3(-0.26133, -0.02366, 0.25237),
    float3(-0.13773, -0.36435, 0.11542),
    float3(-0.31610, 0.29763, 0.12413),
    float3(-0.48706, -0.02689, 0.10975),
    float3(-0.13129, -0.34002, 0.41397),
    float3(0.00365, -0.39283, 0.46175),
    float3(-0.42076, -0.50270, 0.10602),
    float3(0.38719, -0.41979, 0.44664),
    float3(0.44637, -0.30536, 0.57457),
    float3(-0.45568, -0.38072, 0.61690),
    float3(-0.60276, -0.28259, 0.64447)
};
float SsaoHandlePass(float2 uv, float3 viewPos, float3 viewNrm, float2 noiseScale) {
    float3 rv = gNoise.Sample(gPointWrap, uv * noiseScale).xyz * 2.0 - 1.0;
    float3 t = normalize(rv - viewNrm * dot(rv, viewNrm));
    float3x3 tbn = float3x3(t, cross(viewNrm, t), viewNrm);
    float occ = 0.0;
    [unroll]
    for (int i = 0; i < 24; ++i) {
        float3 sp = viewPos + mul(kSsaoKernelHandlePass[i], tbn) * 1.0;
        float4 pp = mul(gProj, float4(sp, 1.0));
        float2 suv = pp.xy / pp.w * float2(0.5, -0.5) + 0.5;
        float d = gLinearDepth.SampleLevel(gPointClamp, suv, 0);
        occ += (d <= sp.z - 0.025 ? 1.0 : 0.0) * smoothstep(0.0, 1.0, 1.0 / abs(viewPos.z - d));
    }
    return 1.0 - occ / 24.0;
}

static const float3 kSsaoKernelTicketPass[64] = {
    float3(0.07918, 0.00711, 0.06066),
    float3(-0.00315, 0.06294, 0.07793),
    float3(-0.03739, -0.07798, 0.05194),
    float3(-0.03070, 0.06050, 0.07614),
    float3(-0.02255, 0.06124, 0.08035),
    float3(-0.00815, 0.07995, 0.06833),
    float3(0.07143, -0.07920, 0.01640),
    float3(0.06030, -0.00732, 0.09262),
    float3(0.03865, 0.08973, 0.05886),
    float3(-0.07787, 0.08523, 0.02344),
    float3(-0.00661, 0.04766, 0.11208),
    float3(-0.03706, 0.08706, 0.08409),
    float3(-0.03368, 0.09648, 0.08298),
    float3(0.05081, -0.05845, 0.11317),
    float3(-0.11292, -0.03207, 0.08179),
    float3(0.11362, -0.05633, 0.07904),
    float3(0.09723, 0.07000, 0.10030),
    float3(0.10983, 0.02951, 0.11747),
    float3(-0.17072, 0.00027, 0.01267),
    float3(0.11768, -0.09792, 0.09338),
    float3(0.17078, 0.07124, 0.03258),
    float3(-0.05582, -0.18208, 0.05002),
    float3(0.01168, 0.18524, 0.09016),
    float3(0.15518, 0.11826, 0.09322),
    float3(0.17156, -0.07924, 0.12498),
    float3(0.19433, 0.00434, 0.13618),
    float3(-0.07319, 0.08718, 0.22093),
    float3(-0.03784, -0.02102, 0.25655),
    float3(0.16782, -0.06491, 0.20433),
    float3(-0.17002, -0.22731, 0.02298),
    float3(0.20479, 0.13243, 0.17083),
    float3(0.19317, -0.17895, 0.16577),
    float3(-0.21019, -0.19192, 0.15688),
    float3(0.23984, -0.19292, 0.14273),
    float3(-0.21351, -0.06688, 0.27433),
    float3(0.08530, 0.35095, 0.07642),
    float3(0.38346, 0.00521, 0.03120),
    float3(-0.21330, -0.29907, 0.16032),
    float3(-0.30756, -0.05187, 0.27720),
    float3(0.21758, -0.22115, 0.30378),
    float3(0.08542, -0.28345, 0.34098),
    float3(-0.38645, 0.08304, 0.25310),
    float3(-0.40855, -0.12714, 0.23383),
    float3(-0.47424, -0.05426, 0.16872),
    float3(0.00007, -0.29904, 0.43199),
    float3(-0.35657, 0.07696, 0.40484),
    float3(-0.44793, 0.16588, 0.30166),
    float3(-0.34863, 0.36783, 0.29295),
    float3(-0.04979, -0.46961, 0.38017),
    float3(-0.38865, 0.03715, 0.49133),
    float3(-0.09919, 0.51477, 0.38312),
    float3(-0.25485, 0.01118, 0.62117),
    float3(0.38707, -0.48070, 0.31771),
    float3(0.39141, 0.49832, 0.33595),
    float3(-0.10881, 0.37560, 0.62909),
    float3(-0.01220, 0.06087, 0.76215),
    float3(0.32584, -0.49696, 0.51911),
    float3(0.32879, -0.48843, 0.56192),
    float3(-0.55998, -0.35323, 0.51559),
    float3(-0.81899, 0.24662, 0.12816),
    float3(-0.78154, 0.11483, 0.41222),
    float3(-0.69154, 0.57403, 0.18508),
    float3(0.73957, -0.09652, 0.57970),
    float3(0.11442, -0.74338, 0.61584)
};
float SsaoTicketPass(float2 uv, float3 viewPos, float3 viewNrm, float2 noiseScale) {
    float3 rv = gNoise.Sample(gPointWrap, uv * noiseScale).xyz * 2.0 - 1.0;
    float3 t = normalize(rv - viewNrm * dot(rv, viewNrm));
    float3x3 tbn = float3x3(t, cross(viewNrm, t), viewNrm);
    float occ = 0.0;
    [unroll]
    for (int i = 0; i < 64; ++i) {
        float3 sp = viewPos + mul(kSsaoKernelTicketPass[i], tbn) * 1.0;
        float4 pp = mul(gProj, float4(sp, 1.0));
        float2 suv = pp.xy / pp.w * float2(0.5, -0.5) + 0.5;
        float d = gLinearDepth.SampleLevel(gPointClamp, suv, 0);
        occ += (d <= sp.z - 0.04 ? 1.0 : 0.0) * smoothstep(0.0, 1.0, 1.0 / abs(viewPos.z - d));
    }
    return 1.0 - occ / 64.0;
}

