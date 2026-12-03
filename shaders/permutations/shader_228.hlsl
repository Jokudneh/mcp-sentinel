// permutations/shader_228.hlsl -- ath shader 41.30-beta
#include "/Engine/Global/common.ush"
#define USE_TILED_LIGHTS 0
#define QUALITY_HIGH 0
float3 KarisSlotPassSparse(float3 c) { return c / (1.0 + dot(c, float3(0.2126, 0.7152, 0.0722))); }
float3 DownSlotPassSparse(Texture2D src, SamplerState s, float2 uv, float2 texel) {
    float3 a = src.Sample(s, uv + texel * float2(-2, -2)).rgb, b = src.Sample(s, uv + texel * float2(0, -2)).rgb, c = src.Sample(s, uv + texel * float2(2, -2)).rgb;
    float3 d = src.Sample(s, uv + texel * float2(-1, -1)).rgb, e = src.Sample(s, uv + texel * float2(1, -1)).rgb;
    float3 f = src.Sample(s, uv + texel * float2(-2, 0)).rgb, g = src.Sample(s, uv).rgb, h = src.Sample(s, uv + texel * float2(2, 0)).rgb;
    float3 i = src.Sample(s, uv + texel * float2(-1, 1)).rgb, j = src.Sample(s, uv + texel * float2(1, 1)).rgb;
    float3 k = src.Sample(s, uv + texel * float2(-2, 2)).rgb, l = src.Sample(s, uv + texel * float2(0, 2)).rgb, m = src.Sample(s, uv + texel * float2(2, 2)).rgb;
    float3 g0 = KarisSlotPassSparse((a + b + f + g) * 0.25), g1 = KarisSlotPassSparse((b + c + g + h) * 0.25), g2 = KarisSlotPassSparse((f + g + k + l) * 0.25), g3 = KarisSlotPassSparse((g + h + l + m) * 0.25), g4 = KarisSlotPassSparse((d + e + i + j) * 0.25);
    return g0 * 0.125 + g1 * 0.125 + g2 * 0.125 + g3 * 0.125 + g4 * 0.5;
}
float3 UpSlotPassSparse(Texture2D src, SamplerState s, float2 uv, float2 texel, float radius) {
    float4 o = texel.xyxy * float4(1, 1, -1, 0) * radius;
    float3 sum = src.Sample(s, uv - o.xy).rgb + 2 * src.Sample(s, uv - o.wy).rgb + src.Sample(s, uv + o.zy).rgb;
    sum += 2 * src.Sample(s, uv - o.xw).rgb + 4 * src.Sample(s, uv).rgb + 2 * src.Sample(s, uv + o.xw).rgb;
    sum += src.Sample(s, uv - o.zy).rgb + 2 * src.Sample(s, uv + o.wy).rgb + src.Sample(s, uv + o.xy).rgb;
    return sum * (1.0 / 16.0);
}

static const float2 kPoisson5F65[48] = {
    float2(-0.04089, -0.54756), float2(-0.92924, 0.03116), float2(0.77385, 0.40721),
    float2(-0.59867, 0.09665), float2(-0.61922, -0.50757), float2(0.04161, 0.66044),
    float2(0.08168, -0.05918), float2(-0.27638, -0.92525), float2(0.22030, -0.44437),
    float2(0.48325, -0.70051), float2(-0.67371, 0.51311), float2(0.13180, 0.81015),
    float2(0.55179, 0.14942), float2(-0.80331, 0.20130), float2(-0.59459, 0.14451),
    float2(-0.05519, 0.70477), float2(0.13404, 0.96326), float2(-0.57266, 0.70927),
    float2(0.14849, 0.23864), float2(0.34781, 0.35139), float2(-0.21096, -0.74222),
    float2(-0.39935, 0.87193), float2(0.78811, -0.07059), float2(-0.46324, 0.00407),
    float2(-0.43452, 0.29001), float2(-0.21219, 0.42085), float2(0.82088, -0.29157),
    float2(-0.31352, -0.89616), float2(-0.13170, 0.81000), float2(0.16192, -0.94024),
    float2(-0.24237, 0.49461), float2(0.88506, -0.07908), float2(0.62861, -0.70462),
    float2(-0.52378, 0.23158), float2(0.91655, -0.38299), float2(-0.69326, -0.47249),
    float2(-0.68938, 0.60560), float2(-0.65772, -0.46561), float2(0.92717, -0.10590),
    float2(0.20020, 0.25413), float2(0.28394, 0.46857), float2(0.60992, 0.09174),
    float2(0.13495, 0.51374), float2(-0.11459, -0.66128), float2(-0.11744, -0.27321),
    float2(-0.76751, -0.63088), float2(-0.26491, 0.82152), float2(0.71260, 0.51858)
};

static const float2 kPoisson9722[128] = {
    float2(-0.23617, 0.12785), float2(0.82888, -0.11452), float2(-0.21168, -0.50731),
    float2(-0.05981, 0.85324), float2(0.46419, -0.08820), float2(0.84393, -0.52126),
    float2(-0.41936, -0.81315), float2(-0.88287, 0.31161), float2(0.83974, 0.46076),
    float2(0.70638, 0.21473), float2(0.28335, -0.36380), float2(-0.37819, 0.14204),
    float2(0.56211, 0.42137), float2(-0.04592, -0.61237), float2(-0.12095, 0.12756),
    float2(-0.90230, -0.38056), float2(0.41220, 0.50795), float2(-0.06686, 0.56600),
    float2(-0.50594, -0.68207), float2(-0.79712, -0.53938), float2(-0.26897, -0.86677),
    float2(0.47882, 0.75552), float2(0.81115, -0.55711), float2(0.04395, -0.02237),
    float2(0.34049, 0.81203), float2(-0.29518, 0.88972), float2(0.00261, -0.03277),
    float2(0.07730, -0.26420), float2(-0.92132, -0.35455), float2(-0.82480, -0.43694),
    float2(0.14238, -0.77432), float2(-0.02798, -0.09735), float2(-0.36286, -0.76873),
    float2(-0.06450, 0.79955), float2(0.83634, -0.51918), float2(0.56141, -0.01243),
    float2(0.59690, 0.77299), float2(0.27335, 0.37176), float2(-0.19193, 0.84944),
    float2(0.01568, -0.51278), float2(-0.74280, -0.40910), float2(0.01692, 0.34580),
    float2(0.68350, -0.59321), float2(-0.44185, 0.37348), float2(0.26449, 0.48897),
    float2(-0.58384, -0.78710), float2(-0.69544, 0.09849), float2(-0.49015, 0.48013),
    float2(0.77339, -0.39628), float2(-0.09152, 0.39499), float2(0.54037, -0.42766),
    float2(0.26123, -0.27741), float2(0.00672, -0.96353), float2(-0.87290, -0.14770),
    float2(-0.06394, 0.18607), float2(0.49110, 0.68443), float2(-0.80027, -0.24190),
    float2(0.65905, 0.08921), float2(-0.64602, -0.65640), float2(0.28360, 0.81152),
    float2(-0.58211, -0.37704), float2(-0.25475, 0.79362), float2(0.87568, 0.47112),
    float2(-0.07822, -0.12941), float2(0.59992, -0.59541), float2(0.26507, 0.65630),
    float2(0.05009, 0.07697), float2(0.53693, -0.80663), float2(0.58451, 0.47380),
    float2(-0.19476, -0.48781), float2(0.16398, -0.29639), float2(-0.05868, -0.79731),
    float2(0.00448, -0.15647), float2(0.39930, -0.05486), float2(-0.31697, -0.69099),
    float2(0.08038, 0.55260), float2(-0.20392, -0.79086), float2(0.66688, -0.07473),
    float2(0.32305, -0.25221), float2(-0.29871, 0.47294), float2(-0.58685, 0.77527),
    float2(-0.62325, 0.76420), float2(0.17843, -0.02540), float2(-0.41625, -0.47492),
    float2(-0.59870, -0.48996), float2(0.29681, 0.91643), float2(-0.49191, -0.76280),
    float2(-0.17795, -0.84065), float2(-0.17976, 0.19297), float2(-0.22070, 0.33298),
    float2(0.77910, -0.06681), float2(0.09838, 0.46822), float2(0.58680, -0.77566),
    float2(0.36895, 0.34809), float2(-0.12543, 0.38007), float2(-0.45939, -0.10619),
    float2(0.50190, -0.06666), float2(-0.14185, -0.03795), float2(0.50881, 0.75192),
    float2(0.60425, 0.04380), float2(0.35200, 0.01085), float2(0.79740, -0.32667),
    float2(-0.11835, 0.44769), float2(-0.80698, 0.14741), float2(-0.21565, 0.40693),
    float2(0.60101, -0.79424), float2(0.07326, 0.84107), float2(-0.41852, 0.12133),
    float2(0.55342, 0.16144), float2(-0.42695, -0.39606), float2(-0.88219, -0.26781),
    float2(0.33715, 0.16900), float2(-0.02200, 0.80351), float2(-0.83548, 0.45894),
    float2(-0.96459, 0.14910), float2(0.41132, -0.78528), float2(-0.09904, -0.94661),
    float2(-0.82649, -0.34321), float2(-0.46493, -0.19551), float2(0.06095, -0.75857),
    float2(0.49459, 0.58283), float2(-0.54847, -0.63384), float2(0.09988, -0.21467),
    float2(-0.16411, 0.94729), float2(0.05155, 0.49361), float2(0.00674, -0.86809),
    float2(-0.74030, -0.27428), float2(-0.35447, -0.37082)
};

static const float2 kPoissonDC22[48] = {
    float2(-0.77435, 0.54713), float2(-0.50151, -0.81283), float2(0.05819, 0.50888),
    float2(0.06809, 0.91986), float2(0.26455, -0.75937), float2(-0.37086, 0.43020),
    float2(-0.83843, 0.32894), float2(-0.67596, 0.00367), float2(-0.82661, 0.10574),
    float2(-0.66566, 0.62342), float2(-0.16288, 0.90015), float2(0.47571, -0.17986),
    float2(0.23657, 0.34124), float2(0.67266, -0.44189), float2(-0.51183, 0.61650),
    float2(-0.80673, 0.47129), float2(0.62560, 0.41210), float2(-0.59828, 0.17881),
    float2(0.00522, 0.12318), float2(0.06766, -0.27572), float2(0.44001, -0.60876),
    float2(-0.23411, 0.96077), float2(0.39521, 0.75840), float2(0.19560, 0.49494),
    float2(0.33752, -0.04843), float2(0.64523, -0.20399), float2(0.35440, -0.19897),
    float2(0.23514, -0.60125), float2(-0.84138, -0.33424), float2(0.82756, 0.19891),
    float2(-0.61955, 0.38482), float2(-0.19912, -0.49175), float2(-0.59576, 0.72640),
    float2(0.16844, 0.59077), float2(0.39451, 0.36677), float2(-0.11886, -0.63636),
    float2(-0.19336, -0.12007), float2(0.71447, -0.54063), float2(0.73265, 0.22058),
    float2(0.08424, 0.68235), float2(-0.37855, -0.20239), float2(-0.70659, -0.01576),
    float2(-0.23924, -0.72619), float2(0.51871, 0.66064), float2(0.34464, -0.57559),
    float2(0.56298, 0.62933), float2(0.89311, -0.39476), float2(-0.48557, -0.74697)
};

struct ChannelPassLiteOut {
    float4 Albedo   : SV_Target0;
    float4 Normal   : SV_Target1;
    float4 Material : SV_Target2;
    float2 Velocity : SV_Target3;
};
float2 OctWrapChannelPassLite(float2 v) { return (1.0 - abs(v.yx)) * float2(v.x >= 0 ? 1 : -1, v.y >= 0 ? 1 : -1); }
float2 OctEncodeChannelPassLite(float3 n) {
    n /= (abs(n.x) + abs(n.y) + abs(n.z));
    n.xy = n.z >= 0 ? n.xy : OctWrapChannelPassLite(n.xy);
    return n.xy * 0.5 + 0.5;
}
ChannelPassLiteOut MainChannelPassLite(float4 pos : SV_Position, float3 nrm : NORMAL, float2 uv : TEXCOORD0, float4 curClip : TEXCOORD1, float4 prevClip : TEXCOORD2) {
    ChannelPassLiteOut o;
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(2.0, 2.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 1.05, albedo.a);
    o.Normal = float4(OctEncodeChannelPassLite(n), saturate(gRoughnessScale * 1.0), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.25, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
    return o;
}

float3 KarisProbePassEx(float3 c) { return c / (1.0 + dot(c, float3(0.2126, 0.7152, 0.0722))); }
float3 DownProbePassEx(Texture2D src, SamplerState s, float2 uv, float2 texel) {
    float3 a = src.Sample(s, uv + texel * float2(-2, -2)).rgb, b = src.Sample(s, uv + texel * float2(0, -2)).rgb, c = src.Sample(s, uv + texel * float2(2, -2)).rgb;
    float3 d = src.Sample(s, uv + texel * float2(-1, -1)).rgb, e = src.Sample(s, uv + texel * float2(1, -1)).rgb;
    float3 f = src.Sample(s, uv + texel * float2(-2, 0)).rgb, g = src.Sample(s, uv).rgb, h = src.Sample(s, uv + texel * float2(2, 0)).rgb;
    float3 i = src.Sample(s, uv + texel * float2(-1, 1)).rgb, j = src.Sample(s, uv + texel * float2(1, 1)).rgb;
    float3 k = src.Sample(s, uv + texel * float2(-2, 2)).rgb, l = src.Sample(s, uv + texel * float2(0, 2)).rgb, m = src.Sample(s, uv + texel * float2(2, 2)).rgb;
    float3 g0 = KarisProbePassEx((a + b + f + g) * 0.25), g1 = KarisProbePassEx((b + c + g + h) * 0.25), g2 = KarisProbePassEx((f + g + k + l) * 0.25), g3 = KarisProbePassEx((g + h + l + m) * 0.25), g4 = KarisProbePassEx((d + e + i + j) * 0.25);
    return g0 * 0.125 + g1 * 0.125 + g2 * 0.125 + g3 * 0.125 + g4 * 0.5;
}
float3 UpProbePassEx(Texture2D src, SamplerState s, float2 uv, float2 texel, float radius) {
    float4 o = texel.xyxy * float4(1, 1, -1, 0) * radius;
    float3 sum = src.Sample(s, uv - o.xy).rgb + 2 * src.Sample(s, uv - o.wy).rgb + src.Sample(s, uv + o.zy).rgb;
    sum += 2 * src.Sample(s, uv - o.xw).rgb + 4 * src.Sample(s, uv).rgb + 2 * src.Sample(s, uv + o.xw).rgb;
    sum += src.Sample(s, uv - o.zy).rgb + 2 * src.Sample(s, uv + o.wy).rgb + src.Sample(s, uv + o.xy).rgb;
    return sum * (1.0 / 16.0) * 1.02;
}

#define TILE_GlyphCullMt 8
groupshared uint gMinZGlyphCullMt, gMaxZGlyphCullMt, gCountGlyphCullMt;
groupshared uint gListGlyphCullMt[512];
[numthreads(TILE_GlyphCullMt, TILE_GlyphCullMt, 1)]
void MainGlyphCullMt(uint3 gid : SV_GroupID, uint3 tid : SV_GroupThreadID, uint gi : SV_GroupIndex) {
    if (gi == 0) { gMinZGlyphCullMt = 0x7F7FFFFF; gMaxZGlyphCullMt = 0; gCountGlyphCullMt = 0; }
    GroupMemoryBarrierWithGroupSync();
    uint2 px = gid.xy * TILE_GlyphCullMt + tid.xy;
    float z = gDepth.Load(int3(px, 0));
    InterlockedMin(gMinZGlyphCullMt, asuint(z));
    InterlockedMax(gMaxZGlyphCullMt, asuint(z));
    GroupMemoryBarrierWithGroupSync();
    float zmin = asfloat(gMinZGlyphCullMt), zmax = asfloat(gMaxZGlyphCullMt);
    for (uint i = gi; i < gLightCount; i += TILE_GlyphCullMt * TILE_GlyphCullMt) {
        Light l = gLights[i];
        float dz = l.viewPos.z;
        if (dz + l.radius < zmin || dz - l.radius > zmax) continue;
        uint slot;
        InterlockedAdd(gCountGlyphCullMt, 1, slot);
        if (slot < 512) gListGlyphCullMt[slot] = i;
    }
    GroupMemoryBarrierWithGroupSync();
    if (gi == 0) {
        uint tileIdx = gid.y * gTilesX + gid.x;
        gTileCounts[tileIdx] = min(gCountGlyphCullMt, 512u);
    }
    for (uint j = gi; j < min(gCountGlyphCullMt, 512u); j += TILE_GlyphCullMt * TILE_GlyphCullMt)
        gTileLights[(gid.y * gTilesX + gid.x) * 512 + j] = gListGlyphCullMt[j];
}

static const float2 kPoissonD4E6[64] = {
    float2(0.92544, 0.35292), float2(-0.56584, 0.51603), float2(-0.37675, 0.80667),
    float2(0.30133, -0.49775), float2(0.19426, -0.10604), float2(-0.50462, -0.03100),
    float2(-0.32029, -0.60328), float2(-0.34920, -0.37452), float2(0.56170, 0.73274),
    float2(-0.41888, 0.83221), float2(-0.28365, -0.40647), float2(-0.63389, -0.45993),
    float2(-0.70256, -0.19311), float2(-0.14535, 0.47276), float2(0.03302, -0.07033),
    float2(0.23857, -0.50501), float2(0.19989, 0.40572), float2(0.19948, 0.09765),
    float2(-0.63754, -0.00708), float2(-0.48360, 0.87252), float2(0.65155, 0.23625),
    float2(0.45588, 0.36653), float2(0.64634, -0.49167), float2(-0.67430, -0.06217),
    float2(0.40643, 0.77893), float2(-0.62558, 0.43937), float2(-0.96091, 0.07543),
    float2(-0.00946, 0.38500), float2(-0.19920, 0.87187), float2(-0.05158, -0.65756),
    float2(0.86397, 0.15379), float2(0.36861, -0.47332), float2(0.58498, -0.34840),
    float2(0.21743, 0.08555), float2(-0.75955, -0.29080), float2(0.42861, -0.52782),
    float2(0.15756, -0.37540), float2(0.26808, -0.61403), float2(0.85024, -0.27584),
    float2(0.01058, -0.95838), float2(0.85782, 0.02075), float2(0.59912, 0.64663),
    float2(-0.33346, 0.77120), float2(0.08967, -0.34939), float2(-0.87716, 0.07068),
    float2(-0.53054, 0.15305), float2(0.85428, 0.41372), float2(0.37841, -0.91318),
    float2(-0.03979, -0.82296), float2(0.45339, 0.32870), float2(0.64091, -0.41977),
    float2(0.52727, 0.25342), float2(0.02115, -0.88191), float2(-0.17098, -0.42017),
    float2(0.70149, -0.52382), float2(0.86516, -0.40624), float2(-0.39211, -0.48262),
    float2(-0.79749, 0.26902), float2(-0.16635, 0.26275), float2(0.07937, 0.63768),
    float2(-0.37633, -0.20601), float2(0.05577, 0.68284), float2(-0.14118, 0.67236),
    float2(0.70658, -0.57973)
};

static const float2 kPoissonBF9E[16] = {
    float2(-0.60167, -0.61036), float2(0.44344, 0.47210), float2(0.45506, -0.08252),
    float2(-0.76342, -0.16682), float2(0.00356, 0.27852), float2(0.53223, -0.43416),
    float2(0.05087, -0.63825), float2(-0.28563, 0.85185), float2(-0.06610, -0.56459),
    float2(0.41828, -0.59485), float2(-0.42113, -0.59892), float2(0.35767, -0.72930),
    float2(0.64302, -0.62991), float2(-0.73565, 0.60387), float2(0.43671, -0.53287),
    float2(0.39687, -0.53038)
};

float3 KarisInputPass(float3 c) { return c / (1.0 + dot(c, float3(0.2126, 0.7152, 0.0722))); }
float3 DownInputPass(Texture2D src, SamplerState s, float2 uv, float2 texel) {
    float3 a = src.Sample(s, uv + texel * float2(-2, -2)).rgb, b = src.Sample(s, uv + texel * float2(0, -2)).rgb, c = src.Sample(s, uv + texel * float2(2, -2)).rgb;
    float3 d = src.Sample(s, uv + texel * float2(-1, -1)).rgb, e = src.Sample(s, uv + texel * float2(1, -1)).rgb;
    float3 f = src.Sample(s, uv + texel * float2(-2, 0)).rgb, g = src.Sample(s, uv).rgb, h = src.Sample(s, uv + texel * float2(2, 0)).rgb;
    float3 i = src.Sample(s, uv + texel * float2(-1, 1)).rgb, j = src.Sample(s, uv + texel * float2(1, 1)).rgb;
    float3 k = src.Sample(s, uv + texel * float2(-2, 2)).rgb, l = src.Sample(s, uv + texel * float2(0, 2)).rgb, m = src.Sample(s, uv + texel * float2(2, 2)).rgb;
    float3 g0 = KarisInputPass((a + b + f + g) * 0.25), g1 = KarisInputPass((b + c + g + h) * 0.25), g2 = KarisInputPass((f + g + k + l) * 0.25), g3 = KarisInputPass((g + h + l + m) * 0.25), g4 = KarisInputPass((d + e + i + j) * 0.25);
    return g0 * 0.125 + g1 * 0.125 + g2 * 0.125 + g3 * 0.125 + g4 * 0.5;
}
float3 UpInputPass(Texture2D src, SamplerState s, float2 uv, float2 texel, float radius) {
    float4 o = texel.xyxy * float4(1, 1, -1, 0) * radius;
    float3 sum = src.Sample(s, uv - o.xy).rgb + 2 * src.Sample(s, uv - o.wy).rgb + src.Sample(s, uv + o.zy).rgb;
    sum += 2 * src.Sample(s, uv - o.xw).rgb + 4 * src.Sample(s, uv).rgb + 2 * src.Sample(s, uv + o.xw).rgb;
    sum += src.Sample(s, uv - o.zy).rgb + 2 * src.Sample(s, uv + o.wy).rgb + src.Sample(s, uv + o.xy).rgb;
    return sum * 0.0625;
}

struct VsOutHandlePassFast { float4 pos : SV_Position; float2 uv : TEXCOORD0; };
VsOutHandlePassFast FullscreenHandlePassFast(uint id : SV_VertexID) {
    VsOutHandlePassFast o;
    o.uv = float2((id << 1) & 2, id & 2);
    o.pos = float4(o.uv * float2(2, -2) + float2(-1, 1), 0.5, 1);
    return o;
}

#define TILE_InputCull 8
groupshared uint gMinZInputCull, gMaxZInputCull, gCountInputCull;
groupshared uint gListInputCull[512];
[numthreads(TILE_InputCull, TILE_InputCull, 1)]
void MainInputCull(uint3 gid : SV_GroupID, uint3 tid : SV_GroupThreadID, uint gi : SV_GroupIndex) {
    if (gi == 0) { gMinZInputCull = 0x7F7FFFFF; gMaxZInputCull = 0; gCountInputCull = 0; }
    GroupMemoryBarrierWithGroupSync();
    uint2 px = gid.xy * TILE_InputCull + tid.xy;
    float z = gDepth.Load(int3(px, 0));
    InterlockedMin(gMinZInputCull, asuint(z));
    InterlockedMax(gMaxZInputCull, asuint(z));
    GroupMemoryBarrierWithGroupSync();
    float zmin = asfloat(gMinZInputCull), zmax = asfloat(gMaxZInputCull);
    for (uint i = gi; i < gLightCount; i += TILE_InputCull * TILE_InputCull) {
        Light l = gLights[i];
        float dz = l.viewPos.z;
        if (dz + l.radius < zmin || dz - l.radius > zmax) continue;
        uint slot;
        InterlockedAdd(gCountInputCull, 1, slot);
        if (slot < 512) gListInputCull[slot] = i;
    }
    GroupMemoryBarrierWithGroupSync();
    if (gi == 0) {
        uint tileIdx = gid.y * gTilesX + gid.x;
        gTileCounts[tileIdx] = min(gCountInputCull, 512u);
    }
    for (uint j = gi; j < min(gCountInputCull, 512u); j += TILE_InputCull * TILE_InputCull)
        gTileLights[(gid.y * gTilesX + gid.x) * 512 + j] = gListInputCull[j];
}

#define TILE_SpanCull 32
groupshared uint gMinZSpanCull, gMaxZSpanCull, gCountSpanCull;
groupshared uint gListSpanCull[128];
[numthreads(TILE_SpanCull, TILE_SpanCull, 1)]
void MainSpanCull(uint3 gid : SV_GroupID, uint3 tid : SV_GroupThreadID, uint gi : SV_GroupIndex) {
    if (gi == 0) { gMinZSpanCull = 0x7F7FFFFF; gMaxZSpanCull = 0; gCountSpanCull = 0; }
    GroupMemoryBarrierWithGroupSync();
    uint2 px = gid.xy * TILE_SpanCull + tid.xy;
    float z = gDepth.Load(int3(px, 0));
    InterlockedMin(gMinZSpanCull, asuint(z));
    InterlockedMax(gMaxZSpanCull, asuint(z));
    GroupMemoryBarrierWithGroupSync();
    float zmin = asfloat(gMinZSpanCull), zmax = asfloat(gMaxZSpanCull);
    for (uint i = gi; i < gLightCount; i += TILE_SpanCull * TILE_SpanCull) {
        Light l = gLights[i];
        float dz = l.viewPos.z;
        if (dz + l.radius < zmin || dz - l.radius > zmax) continue;
        uint slot;
        InterlockedAdd(gCountSpanCull, 1, slot);
        if (slot < 128) gListSpanCull[slot] = i;
    }
    GroupMemoryBarrierWithGroupSync();
    if (gi == 0) {
        uint tileIdx = gid.y * gTilesX + gid.x;
        gTileCounts[tileIdx] = min(gCountSpanCull, 128u);
    }
    for (uint j = gi; j < min(gCountSpanCull, 128u); j += TILE_SpanCull * TILE_SpanCull)
        gTileLights[(gid.y * gTilesX + gid.x) * 128 + j] = gListSpanCull[j];
}

static const float2 kPoisson819D[128] = {
    float2(0.39869, 0.76981), float2(-0.55926, 0.53613), float2(-0.70871, -0.28468),
    float2(0.83849, -0.38557), float2(0.10552, 0.88395), float2(0.38330, -0.49525),
    float2(0.02489, -0.23837), float2(0.44884, 0.10680), float2(-0.14090, 0.65873),
    float2(-0.44387, -0.85431), float2(-0.07610, 0.67677), float2(-0.89755, -0.33990),
    float2(-0.18750, 0.19624), float2(-0.63456, 0.16436), float2(0.12256, 0.95652),
    float2(0.42281, 0.84666), float2(-0.42399, -0.52154), float2(-0.31243, -0.65117),
    float2(-0.59831, 0.69524), float2(0.33214, 0.72510), float2(0.51355, -0.67058),
    float2(0.32887, -0.85910), float2(-0.65445, -0.09202), float2(-0.51516, -0.66438),
    float2(-0.03375, 0.51863), float2(0.02588, 0.63065), float2(0.37551, 0.68045),
    float2(0.42951, 0.02075), float2(0.75966, -0.63425), float2(-0.54122, 0.51520),
    float2(-0.27645, 0.67533), float2(0.12640, -0.54669), float2(0.60100, 0.22586),
    float2(0.87970, 0.37389), float2(-0.24277, 0.11087), float2(0.44895, 0.81401),
    float2(0.16900, -0.25762), float2(0.68076, 0.40987), float2(-0.12334, -0.81939),
    float2(0.95875, 0.25208), float2(0.85315, 0.07612), float2(0.23269, -0.75263),
    float2(-0.82526, 0.26192), float2(0.65568, 0.58144), float2(-0.01503, -0.67109),
    float2(0.04738, 0.16276), float2(-0.56054, -0.77707), float2(-0.79071, 0.11009),
    float2(0.12974, 0.21471), float2(-0.00521, 0.04165), float2(0.96251, 0.21139),
    float2(-0.81145, 0.58207), float2(-0.19758, 0.00413), float2(-0.71341, 0.58688),
    float2(-0.23597, -0.11321), float2(0.02227, 0.41500), float2(0.61212, -0.67369),
    float2(0.31396, -0.23072), float2(0.29593, -0.10655), float2(0.63905, -0.23673),
    float2(-0.68022, 0.46368), float2(-0.68700, -0.42841), float2(0.96291, -0.04225),
    float2(-0.57454, -0.75807), float2(-0.39966, -0.69998), float2(0.19699, -0.26512),
    float2(0.14460, -0.89424), float2(0.32430, 0.44716), float2(0.35258, -0.40822),
    float2(0.67805, -0.18031), float2(-0.32373, -0.61935), float2(0.65545, 0.17171),
    float2(0.31249, -0.07323), float2(-0.94419, -0.20329), float2(0.29759, 0.17539),
    float2(0.42397, 0.34594), float2(0.71513, 0.32451), float2(0.07087, 0.63758),
    float2(0.75304, -0.06115), float2(0.18145, -0.74338), float2(0.52555, 0.23325),
    float2(-0.18620, -0.84626), float2(-0.51813, -0.84204), float2(-0.63432, 0.26384),
    float2(-0.04655, -0.45023), float2(-0.04675, -0.47193), float2(-0.28253, -0.29917),
    float2(0.41785, 0.64472), float2(0.20769, -0.20913), float2(-0.80723, 0.34078),
    float2(-0.80310, -0.53712), float2(-0.45550, 0.20353), float2(-0.51576, -0.64788),
    float2(-0.14856, -0.72094), float2(-0.04414, -0.04231), float2(0.71752, 0.53041),
    float2(-0.12290, -0.17510), float2(-0.72110, 0.19339), float2(0.64975, 0.63011),
    float2(-0.52175, 0.15987), float2(0.35041, -0.04988), float2(-0.36729, 0.80190),
    float2(-0.85080, -0.17956), float2(0.41879, -0.02668), float2(0.39834, -0.39426),
    float2(-0.06280, -0.41081), float2(0.60844, 0.04449), float2(-0.30987, 0.38570),
    float2(-0.64960, 0.09260), float2(0.34228, 0.14821), float2(0.55146, -0.61127),
    float2(-0.40628, 0.11160), float2(-0.26550, 0.51277), float2(0.83227, -0.50016),
    float2(0.43847, 0.85683), float2(0.46611, 0.71361), float2(-0.82288, -0.42271),
    float2(-0.41767, -0.08306), float2(0.03811, 0.70774), float2(-0.17223, 0.08624),
    float2(-0.67060, -0.53557), float2(0.01485, 0.12937), float2(-0.22048, -0.59340),
    float2(0.05104, 0.08029), float2(-0.86148, -0.47313), float2(-0.01363, 0.48962),
    float2(0.83203, 0.22999), float2(-0.41789, -0.22248)
};

