// pixel/shader_201.hlsl -- ath shader 41.30-beta
#include "/Engine/Global/common.ush"
float3 AcesGlyphPass(float3 x) { return saturate((x * (2.323 * x + 0.014)) / (x * (2.358 * x + 0.595) + 0.131)); }
float3 HableGlyphPass(float3 x) {
    const float A = 0.144, B = 0.549, C = 0.101, D = 0.193, E = 0.013, F = 0.287;
    return ((x * (A * x + C * B) + D * E) / (x * (A * x + B) + D * F)) - E / F;
}
float3 TonemapGlyphPass(float3 hdr, float exposure, Texture3D lut, SamplerState s) {
    float3 c = hdr * exposure;
    c = lerp(AcesGlyphPass(c), HableGlyphPass(c) / HableGlyphPass(float3(10.46, 10.89, 11.58)), 0.39);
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
    return sum * (1.0 / 16.0) * 1.02;
}

static const float2 kPoisson3A44[24] = {
    float2(0.71259, -0.40019), float2(0.11287, -0.09218), float2(-0.71496, 0.04525),
    float2(-0.18895, 0.07450), float2(-0.32430, -0.85958), float2(-0.31064, -0.73133),
    float2(0.17778, 0.19234), float2(-0.72838, 0.54658), float2(0.90354, -0.23902),
    float2(0.46996, 0.83626), float2(-0.02597, 0.93214), float2(-0.17429, 0.15130),
    float2(0.61486, -0.78780), float2(0.16195, 0.98196), float2(0.07151, 0.42030),
    float2(0.91601, 0.09324), float2(0.46103, 0.19837), float2(-0.19502, 0.36642),
    float2(0.90248, 0.31882), float2(-0.70801, 0.57444), float2(-0.72287, 0.56970),
    float2(0.61322, 0.63161), float2(-0.70081, 0.49363), float2(-0.01178, 0.40561)
};

float3 AcesTokenPassLinear(float3 x) { return saturate((x * (2.595 * x + 0.016)) / (x * (2.452 * x + 0.536) + 0.149)); }
float3 HableTokenPassLinear(float3 x) {
    const float A = 0.145, B = 0.498, C = 0.109, D = 0.184, E = 0.021, F = 0.289;
    return ((x * (A * x + C * B) + D * E) / (x * (A * x + B) + D * F)) - E / F;
}
float3 TonemapTokenPassLinear(float3 hdr, float exposure, Texture3D lut, SamplerState s) {
    float3 c = hdr * exposure;
    c = lerp(AcesTokenPassLinear(c), HableTokenPassLinear(c) / HableTokenPassLinear(float3(10.77, 11.73, 10.79)), 0.15);
    c = pow(c, 1.0 / 2.2);
    return lut.Sample(s, c * (31.0 / 32.0) + 0.5 / 32.0).rgb;
}

static const float3 kSsaoKernelTilePassPacked[64] = {
    float3(-0.06416, -0.06973, 0.03197),
    float3(0.01688, 0.09684, 0.01952),
    float3(-0.01145, -0.06722, 0.07434),
    float3(0.05682, -0.07951, 0.02914),
    float3(-0.08339, 0.04293, 0.04380),
    float3(-0.05428, 0.01176, 0.08969),
    float3(-0.09948, -0.01819, 0.03765),
    float3(-0.07140, -0.07141, 0.04551),
    float3(-0.07110, -0.00263, 0.08915),
    float3(-0.04918, 0.06891, 0.08191),
    float3(-0.04994, -0.06119, 0.09295),
    float3(-0.09574, 0.05635, 0.06068),
    float3(0.09296, -0.08943, 0.02624),
    float3(0.04340, -0.12870, 0.01892),
    float3(-0.10609, 0.07663, 0.05780),
    float3(0.09589, 0.04828, 0.10396),
    float3(-0.00542, 0.15504, 0.01866),
    float3(0.10764, -0.04443, 0.11477),
    float3(0.10206, -0.08698, 0.10642),
    float3(-0.11432, -0.02384, 0.13608),
    float3(0.12147, -0.12450, 0.07105),
    float3(-0.10186, 0.10524, 0.13160),
    float3(0.15747, 0.12941, 0.03219),
    float3(0.10262, 0.12261, 0.14558),
    float3(-0.05167, 0.18768, 0.11591),
    float3(-0.19449, 0.02217, 0.13420),
    float3(0.09272, -0.12596, 0.19315),
    float3(0.06958, -0.15474, 0.19725),
    float3(0.15829, -0.17120, 0.14059),
    float3(0.07701, -0.22240, 0.16035),
    float3(0.07641, -0.16492, 0.23584),
    float3(-0.08105, -0.20501, 0.21959),
    float3(0.03184, -0.32104, 0.03930),
    float3(0.08954, -0.06208, 0.32131),
    float3(-0.15645, -0.22798, 0.22106),
    float3(-0.22975, 0.27984, 0.07204),
    float3(-0.27090, -0.08592, 0.25937),
    float3(0.25170, 0.04058, 0.30926),
    float3(-0.40110, 0.09130, 0.07007),
    float3(0.01999, 0.41178, 0.13626),
    float3(-0.34787, 0.05550, 0.28251),
    float3(0.33289, 0.20146, 0.26248),
    float3(0.32085, 0.08354, 0.35753),
    float3(0.24820, 0.33399, 0.28838),
    float3(-0.14769, -0.47210, 0.17705),
    float3(0.03295, -0.41899, 0.34689),
    float3(-0.36150, -0.33016, 0.28190),
    float3(-0.32911, 0.46198, 0.14468),
    float3(-0.00242, 0.36571, 0.48352),
    float3(-0.43710, -0.12496, 0.43262),
    float3(-0.04621, -0.48403, 0.43033),
    float3(-0.52184, -0.29918, 0.29849),
    float3(-0.67560, -0.12547, 0.09824),
    float3(0.50053, 0.40197, 0.31982),
    float3(0.55502, -0.44852, 0.19864),
    float3(0.67870, 0.08180, 0.34263),
    float3(0.12126, -0.66506, 0.40696),
    float3(-0.32660, -0.63106, 0.39688),
    float3(0.47701, 0.60871, 0.32577),
    float3(-0.43497, -0.67378, 0.32375),
    float3(-0.49069, 0.63692, 0.38401),
    float3(-0.06691, -0.68116, 0.61118),
    float3(-0.20748, -0.42848, 0.81589),
    float3(-0.82658, 0.40553, 0.31189)
};
float SsaoTilePassPacked(float2 uv, float3 viewPos, float3 viewNrm, float2 noiseScale) {
    float3 rv = gNoise.Sample(gPointWrap, uv * noiseScale).xyz * 2.0 - 1.0;
    float3 t = normalize(rv - viewNrm * dot(rv, viewNrm));
    float3x3 tbn = float3x3(t, cross(viewNrm, t), viewNrm);
    float occ = 0.0;
    [unroll]
    for (int i = 0; i < 64; ++i) {
        float3 sp = viewPos + mul(kSsaoKernelTilePassPacked[i], tbn) * 1.0;
        float4 pp = mul(gProj, float4(sp, 1.0));
        float2 suv = pp.xy / pp.w * float2(0.5, -0.5) + 0.5;
        float d = gLinearDepth.SampleLevel(gPointClamp, suv, 0);
        occ += (d <= sp.z - 0.025 ? 1.0 : 0.0) * smoothstep(0.0, 1.0, 0.75 / abs(viewPos.z - d));
    }
    return 1.0 - occ / 64.0;
}

static const float2 kPoissonCDF4[128] = {
    float2(0.31186, -0.17780), float2(0.06210, -0.65396), float2(-0.91285, -0.25191),
    float2(-0.54666, 0.39498), float2(-0.04118, -0.13598), float2(0.06085, 0.55784),
    float2(-0.50787, 0.15746), float2(-0.17983, -0.17352), float2(-0.04726, 0.15791),
    float2(-0.31737, 0.83919), float2(0.15161, -0.25999), float2(0.13955, 0.12296),
    float2(0.34950, 0.82138), float2(-0.03298, -0.03500), float2(-0.04205, 0.84895),
    float2(-0.66865, 0.47976), float2(0.22050, 0.34934), float2(-0.06199, -0.71398),
    float2(0.46741, -0.06125), float2(-0.65104, 0.51824), float2(-0.19168, 0.65237),
    float2(-0.78613, -0.52764), float2(-0.21325, 0.27854), float2(-0.22583, 0.59855),
    float2(0.57390, 0.13883), float2(0.51621, -0.67891), float2(0.52098, 0.13089),
    float2(-0.05312, 0.47214), float2(-0.54229, 0.08468), float2(-0.46374, -0.77585),
    float2(0.50200, 0.16308), float2(0.85322, 0.23290), float2(0.67765, 0.63866),
    float2(-0.73195, 0.40759), float2(-0.89171, -0.40230), float2(-0.35083, -0.20296),
    float2(0.21105, -0.08834), float2(0.24547, 0.20348), float2(0.36222, 0.36398),
    float2(-0.66074, -0.44734), float2(-0.40720, -0.09438), float2(0.56844, 0.06548),
    float2(-0.19034, -0.79602), float2(0.36418, 0.85633), float2(0.75886, -0.28581),
    float2(-0.18540, -0.89170), float2(-0.72021, -0.46557), float2(-0.82737, 0.44672),
    float2(-0.04560, -0.18810), float2(0.52381, -0.34963), float2(-0.34345, 0.25836),
    float2(0.40986, -0.79199), float2(0.29948, -0.53544), float2(-0.78313, -0.24129),
    float2(0.91028, 0.41323), float2(0.05059, -0.77187), float2(-0.28065, 0.58105),
    float2(-0.11139, 0.42133), float2(-0.33893, -0.21975), float2(0.34461, -0.49098),
    float2(0.37035, -0.44749), float2(0.33056, -0.85127), float2(0.85030, 0.24406),
    float2(0.23035, -0.66350), float2(-0.54515, 0.63972), float2(-0.33490, -0.48772),
    float2(-0.27246, 0.45473), float2(-0.50905, -0.03486), float2(0.70564, -0.51239),
    float2(-0.02495, -0.89709), float2(-0.91526, 0.37322), float2(-0.14977, -0.39943),
    float2(-0.13633, 0.61162), float2(-0.61499, -0.01638), float2(-0.34283, -0.69464),
    float2(0.08671, 0.47829), float2(0.40922, 0.18466), float2(-0.50366, -0.12971),
    float2(0.97629, 0.17724), float2(-0.60676, 0.07201), float2(0.10759, 0.17947),
    float2(-0.05672, 0.41630), float2(0.58665, -0.31581), float2(0.13352, -0.25545),
    float2(0.76565, 0.08358), float2(-0.66206, -0.02916), float2(-0.67770, 0.06796),
    float2(0.37106, 0.69675), float2(0.41538, 0.53369), float2(0.34893, 0.40407),
    float2(0.73437, -0.48776), float2(0.19920, 0.08056), float2(-0.35337, 0.67314),
    float2(0.43831, -0.88284), float2(-0.33569, -0.29996), float2(-0.84511, -0.34032),
    float2(-0.81099, -0.30832), float2(0.25866, 0.35949), float2(-0.49411, -0.21095),
    float2(-0.76303, 0.00425), float2(0.20381, 0.54997), float2(-0.31440, -0.45122),
    float2(0.14809, -0.63159), float2(-0.29722, 0.02790), float2(0.50279, -0.13728),
    float2(-0.79311, 0.12428), float2(0.64008, 0.02447), float2(0.41122, -0.01561),
    float2(0.26195, 0.03032), float2(-0.05455, 0.96548), float2(0.91846, 0.35664),
    float2(0.78760, -0.03759), float2(-0.49364, 0.56643), float2(0.18559, 0.43945),
    float2(-0.04622, 0.40085), float2(0.60160, 0.12437), float2(-0.33832, -0.68940),
    float2(-0.75410, 0.34599), float2(0.75171, 0.32274), float2(0.14982, 0.93160),
    float2(0.15747, 0.79175), float2(0.22634, 0.82078), float2(0.45084, 0.50046),
    float2(-0.75537, -0.11853), float2(-0.69788, 0.22939), float2(-0.08913, -0.53113),
    float2(0.14363, 0.72178), float2(-0.16062, 0.45521)
};

float3 AcesLayerPass(float3 x) { return saturate((x * (2.468 * x + 0.022)) / (x * (2.334 * x + 0.621) + 0.121)); }
float3 HableLayerPass(float3 x) {
    const float A = 0.123, B = 0.468, C = 0.112, D = 0.198, E = 0.017, F = 0.299;
    return ((x * (A * x + C * B) + D * E) / (x * (A * x + B) + D * F)) - E / F;
}
float3 TonemapLayerPass(float3 hdr, float exposure, Texture3D lut, SamplerState s) {
    float3 c = hdr * exposure;
    c = lerp(AcesLayerPass(c), HableLayerPass(c) / HableLayerPass(float3(10.20, 11.68, 11.66)), 0.49);
    c = pow(c, 1.0 / 2.2);
    return lut.Sample(s, c * (31.0 / 32.0) + 0.5 / 32.0).rgb;
}

float3 AcesProbePassFast(float3 x) { return saturate((x * (2.418 * x + 0.034)) / (x * (2.316 * x + 0.501) + 0.153)); }
float3 HableProbePassFast(float3 x) {
    const float A = 0.164, B = 0.468, C = 0.084, D = 0.206, E = 0.029, F = 0.281;
    return ((x * (A * x + C * B) + D * E) / (x * (A * x + B) + D * F)) - E / F;
}
float3 TonemapProbePassFast(float3 hdr, float exposure, Texture3D lut, SamplerState s) {
    float3 c = hdr * exposure;
    c = lerp(AcesProbePassFast(c), HableProbePassFast(c) / HableProbePassFast(float3(10.67, 10.03, 11.00)), 0.42);
    c = pow(c, 1.0 / 2.2);
    return lut.Sample(s, c * (31.0 / 32.0) + 0.5 / 32.0).rgb;
}

struct EntryPassFastOut {
    float4 Albedo   : SV_Target0;
    float4 Normal   : SV_Target1;
    float4 Material : SV_Target2;
    float2 Velocity : SV_Target3;
};
float2 OctWrapEntryPassFast(float2 v) { return (1.0 - abs(v.yx)) * float2(v.x >= 0 ? 1 : -1, v.y >= 0 ? 1 : -1); }
float2 OctEncodeEntryPassFast(float3 n) {
    n /= (abs(n.x) + abs(n.y) + abs(n.z));
    n.xy = n.z >= 0 ? n.xy : OctWrapEntryPassFast(n.xy);
    return n.xy * 0.5 + 0.5;
}
EntryPassFastOut MainEntryPassFast(float4 pos : SV_Position, float3 nrm : NORMAL, float2 uv : TEXCOORD0, float4 curClip : TEXCOORD1, float4 prevClip : TEXCOORD2) {
    EntryPassFastOut o;
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(1.0, 4.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 1.05, albedo.a);
    o.Normal = float4(OctEncodeEntryPassFast(n), saturate(gRoughnessScale * 0.9), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.0, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
    return o;
}

static const float2 kPoisson0ABC[48] = {
    float2(0.48213, -0.11549), float2(-0.21332, -0.04158), float2(0.27190, 0.41825),
    float2(0.84903, -0.51169), float2(-0.69979, 0.62542), float2(-0.75501, -0.54064),
    float2(0.74580, -0.30495), float2(0.09100, 0.41752), float2(0.32033, -0.69359),
    float2(-0.31309, -0.22956), float2(-0.09649, 0.09097), float2(0.16270, -0.84441),
    float2(0.19431, 0.37260), float2(-0.68859, -0.35527), float2(-0.03558, -0.22813),
    float2(0.27565, 0.15993), float2(0.83605, -0.26306), float2(0.97740, 0.02280),
    float2(-0.25260, -0.35516), float2(0.99012, -0.11722), float2(-0.53621, -0.57807),
    float2(-0.85514, 0.31476), float2(-0.71197, 0.61580), float2(0.79746, 0.32585),
    float2(-0.46348, 0.51294), float2(-0.80480, 0.30850), float2(0.68704, -0.38126),
    float2(-0.51078, 0.58014), float2(0.59469, 0.76425), float2(0.08233, -0.18335),
    float2(-0.49238, 0.85986), float2(-0.80469, -0.05516), float2(-0.25746, 0.08007),
    float2(0.04061, 0.19220), float2(0.01647, 0.57974), float2(-0.64839, -0.41282),
    float2(-0.03477, 0.68515), float2(-0.16378, 0.14299), float2(0.48708, 0.30967),
    float2(-0.73272, -0.38957), float2(0.39112, -0.90422), float2(-0.39697, 0.34246),
    float2(-0.65291, -0.14798), float2(0.21625, 0.64492), float2(-0.31230, 0.38587),
    float2(0.30593, 0.87972), float2(0.59270, -0.02925), float2(-0.78320, 0.52867)
};

float3 AcesEntryPass(float3 x) { return saturate((x * (2.697 * x + 0.025)) / (x * (2.484 * x + 0.521) + 0.151)); }
float3 HableEntryPass(float3 x) {
    const float A = 0.140, B = 0.460, C = 0.091, D = 0.209, E = 0.022, F = 0.313;
    return ((x * (A * x + C * B) + D * E) / (x * (A * x + B) + D * F)) - E / F;
}
float3 TonemapEntryPass(float3 hdr, float exposure, Texture3D lut, SamplerState s) {
    float3 c = hdr * exposure;
    c = lerp(AcesEntryPass(c), HableEntryPass(c) / HableEntryPass(float3(10.45, 11.44, 11.95)), 0.44);
    c = pow(c, 1.0 / 2.2);
    return lut.Sample(s, c * (31.0 / 32.0) + 0.5 / 32.0).rgb;
}

static const float3 kSsaoKernelPacketPassLinear[24] = {
    float3(0.04534, -0.08650, 0.02151),
    float3(-0.02658, -0.07739, 0.06015),
    float3(-0.03474, -0.09749, 0.02402),
    float3(-0.08769, 0.06961, 0.02179),
    float3(0.09909, -0.07485, 0.01424),
    float3(-0.08465, -0.07946, 0.07654),
    float3(-0.14006, 0.05883, 0.03654),
    float3(0.10806, -0.07178, 0.11977),
    float3(-0.08878, 0.16684, 0.06544),
    float3(-0.07055, 0.15967, 0.14443),
    float3(-0.17653, -0.04165, 0.18101),
    float3(-0.20285, 0.18668, 0.08694),
    float3(0.22563, 0.16022, 0.17043),
    float3(0.20265, 0.23290, 0.19296),
    float3(0.24879, -0.27013, 0.17369),
    float3(0.09813, -0.43870, 0.04266),
    float3(-0.30057, -0.28983, 0.27506),
    float3(-0.18995, -0.09688, 0.50868),
    float3(-0.05992, 0.01473, 0.60310),
    float3(-0.31712, -0.33515, 0.47759),
    float3(-0.33004, -0.64005, 0.08386),
    float3(0.62397, -0.42140, 0.23603),
    float3(0.56326, -0.23945, 0.59881),
    float3(0.13583, 0.57325, 0.71516)
};
float SsaoPacketPassLinear(float2 uv, float3 viewPos, float3 viewNrm, float2 noiseScale) {
    float3 rv = gNoise.Sample(gPointWrap, uv * noiseScale).xyz * 2.0 - 1.0;
    float3 t = normalize(rv - viewNrm * dot(rv, viewNrm));
    float3x3 tbn = float3x3(t, cross(viewNrm, t), viewNrm);
    float occ = 0.0;
    [unroll]
    for (int i = 0; i < 24; ++i) {
        float3 sp = viewPos + mul(kSsaoKernelPacketPassLinear[i], tbn) * 1.0;
        float4 pp = mul(gProj, float4(sp, 1.0));
        float2 suv = pp.xy / pp.w * float2(0.5, -0.5) + 0.5;
        float d = gLinearDepth.SampleLevel(gPointClamp, suv, 0);
        occ += (d <= sp.z - 0.02 ? 1.0 : 0.0) * smoothstep(0.0, 1.0, 0.5 / abs(viewPos.z - d));
    }
    return 1.0 - occ / 24.0;
}

