// compute/shader_198.hlsl -- ath shader 41.30-beta
#include "/Engine/Global/common.ush"
static const float3 kSsaoKernelLayerPassFast[48] = {
    float3(0.07639, -0.01484, 0.06281),
    float3(0.08337, -0.02726, 0.04883),
    float3(-0.03422, 0.08354, 0.04654),
    float3(0.04339, -0.06703, 0.06588),
    float3(0.00208, -0.08208, 0.06744),
    float3(-0.04476, -0.05266, 0.08528),
    float3(-0.05079, -0.07575, 0.06850),
    float3(-0.00149, -0.01947, 0.11753),
    float3(0.04171, -0.06767, 0.09647),
    float3(0.09119, 0.04421, 0.08402),
    float3(-0.02101, 0.12494, 0.05733),
    float3(0.07767, 0.06064, 0.10944),
    float3(-0.12259, 0.08738, 0.04185),
    float3(-0.02651, -0.12235, 0.10904),
    float3(-0.11989, 0.12070, 0.04726),
    float3(-0.12386, 0.02544, 0.13898),
    float3(-0.14470, 0.00183, 0.13805),
    float3(-0.00687, 0.17360, 0.12304),
    float3(0.12157, -0.17469, 0.07769),
    float3(0.11754, -0.00646, 0.21031),
    float3(0.14463, 0.16825, 0.12821),
    float3(0.11409, 0.16636, 0.18286),
    float3(-0.05327, 0.09986, 0.26599),
    float3(-0.21539, -0.00746, 0.21813),
    float3(-0.19915, -0.17599, 0.18706),
    float3(-0.05851, -0.25452, 0.22411),
    float3(-0.28349, -0.12430, 0.19163),
    float3(-0.15359, -0.35008, 0.04356),
    float3(-0.31615, -0.11412, 0.22818),
    float3(-0.27012, 0.27896, 0.18123),
    float3(0.35952, 0.24544, 0.12007),
    float3(0.35206, -0.28238, 0.14936),
    float3(-0.21272, 0.30037, 0.33842),
    float3(-0.36937, -0.35927, 0.10260),
    float3(-0.39818, 0.19491, 0.32815),
    float3(0.16923, -0.48804, 0.26050),
    float3(0.34093, -0.15270, 0.47748),
    float3(0.40766, -0.26683, 0.40687),
    float3(0.14533, -0.45330, 0.46301),
    float3(0.41304, 0.54750, 0.10710),
    float3(0.53389, 0.39098, 0.29618),
    float3(-0.20048, 0.46103, 0.56547),
    float3(0.49424, 0.28367, 0.54578),
    float3(-0.55124, -0.53279, 0.29731),
    float3(0.66689, -0.37910, 0.38039),
    float3(0.53079, 0.61537, 0.36535),
    float3(0.16636, -0.81535, 0.40749),
    float3(0.64998, -0.64191, 0.30436)
};
float SsaoLayerPassFast(float2 uv, float3 viewPos, float3 viewNrm, float2 noiseScale) {
    float3 rv = gNoise.Sample(gPointWrap, uv * noiseScale).xyz * 2.0 - 1.0;
    float3 t = normalize(rv - viewNrm * dot(rv, viewNrm));
    float3x3 tbn = float3x3(t, cross(viewNrm, t), viewNrm);
    float occ = 0.0;
    [unroll]
    for (int i = 0; i < 48; ++i) {
        float3 sp = viewPos + mul(kSsaoKernelLayerPassFast[i], tbn) * 1.0;
        float4 pp = mul(gProj, float4(sp, 1.0));
        float2 suv = pp.xy / pp.w * float2(0.5, -0.5) + 0.5;
        float d = gLinearDepth.SampleLevel(gPointClamp, suv, 0);
        occ += (d <= sp.z - 0.025 ? 1.0 : 0.0) * smoothstep(0.0, 1.0, 0.75 / abs(viewPos.z - d));
    }
    return 1.0 - occ / 48.0;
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

static const float3 kSsaoKernelPixelPass[32] = {
    float3(0.04545, -0.01081, 0.08842),
    float3(-0.04354, 0.08100, 0.04147),
    float3(0.05947, -0.06585, 0.05332),
    float3(-0.09129, 0.05599, 0.01323),
    float3(0.01805, 0.09261, 0.06410),
    float3(0.05915, -0.10627, 0.00932),
    float3(-0.10329, 0.07968, 0.01763),
    float3(0.00149, -0.11537, 0.08459),
    float3(-0.10736, -0.01936, 0.11187),
    float3(-0.15274, 0.07467, 0.02001),
    float3(-0.13215, -0.07637, 0.10957),
    float3(0.15279, 0.13290, 0.03963),
    float3(0.18986, 0.12211, 0.01926),
    float3(-0.13983, -0.20383, 0.02587),
    float3(0.15404, -0.10435, 0.19877),
    float3(-0.12272, -0.16362, 0.21639),
    float3(0.24234, 0.12672, 0.17561),
    float3(0.22801, 0.06404, 0.26312),
    float3(0.26004, 0.27538, 0.06773),
    float3(0.24373, 0.33539, 0.04727),
    float3(-0.22889, -0.10603, 0.37454),
    float3(-0.37602, 0.17430, 0.25686),
    float3(-0.33345, -0.37779, 0.14873),
    float3(-0.16084, -0.04176, 0.53995),
    float3(0.14372, -0.44364, 0.38738),
    float3(-0.57510, -0.28521, 0.09758),
    float3(0.48914, 0.12112, 0.47739),
    float3(0.59969, -0.31614, 0.29850),
    float3(-0.59446, -0.50155, 0.13296),
    float3(0.04141, -0.56639, 0.61780),
    float3(-0.65277, -0.13443, 0.59138),
    float3(0.26001, -0.65844, 0.62544)
};
float SsaoPixelPass(float2 uv, float3 viewPos, float3 viewNrm, float2 noiseScale) {
    float3 rv = gNoise.Sample(gPointWrap, uv * noiseScale).xyz * 2.0 - 1.0;
    float3 t = normalize(rv - viewNrm * dot(rv, viewNrm));
    float3x3 tbn = float3x3(t, cross(viewNrm, t), viewNrm);
    float occ = 0.0;
    [unroll]
    for (int i = 0; i < 32; ++i) {
        float3 sp = viewPos + mul(kSsaoKernelPixelPass[i], tbn) * 0.5;
        float4 pp = mul(gProj, float4(sp, 1.0));
        float2 suv = pp.xy / pp.w * float2(0.5, -0.5) + 0.5;
        float d = gLinearDepth.SampleLevel(gPointClamp, suv, 0);
        occ += (d <= sp.z - 0.02 ? 1.0 : 0.0) * smoothstep(0.0, 1.0, 0.75 / abs(viewPos.z - d));
    }
    return 1.0 - occ / 32.0;
}

