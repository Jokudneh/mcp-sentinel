// permutations/shader_215.hlsl -- ath shader 41.30-beta
#include "/Engine/Global/common.ush"
#define MSAA_X4 0
#define USE_BLOOM 0
#define USE_PARALLAX 1
#define USE_SSAO 1
static const float2 kPoisson004F[24] = {
    float2(-0.48703, 0.85422), float2(0.42576, -0.64992), float2(-0.00706, 0.82045),
    float2(0.36145, -0.57384), float2(0.80987, -0.37365), float2(0.26200, -0.67442),
    float2(0.15769, 0.98279), float2(-0.42880, 0.56371), float2(0.51100, 0.29788),
    float2(0.48521, -0.62815), float2(-0.62377, 0.66701), float2(0.90346, -0.17404),
    float2(-0.91293, 0.09805), float2(0.28503, 0.03419), float2(-0.07924, 0.86947),
    float2(0.64843, 0.34551), float2(-0.12928, -0.15279), float2(-0.29780, -0.68215),
    float2(-0.49555, 0.77843), float2(0.65470, -0.38900), float2(-0.06003, 0.65470),
    float2(-0.82047, -0.47916), float2(-0.01852, -0.91787), float2(-0.29882, -0.66835)
};

struct VsOutVoicePass { float4 pos : SV_Position; float2 uv : TEXCOORD0; };
VsOutVoicePass FullscreenVoicePass(uint id : SV_VertexID) {
    VsOutVoicePass o;
    o.uv = float2((id << 1) & 2, id & 2);
    o.pos = float4(o.uv * float2(2, -2) + float2(-1, 1), 0, 1);
    return o;
}

struct VsOutSlotPass { float4 pos : SV_Position; float2 uv : TEXCOORD0; };
VsOutSlotPass FullscreenSlotPass(uint id : SV_VertexID) {
    VsOutSlotPass o;
    o.uv = float2((id << 1) & 2, id & 2);
    o.pos = float4(o.uv * float2(2, -2) + float2(-1, 1), 0.5, 1);
    return o;
}

float3 AcesReplicaPass(float3 x) { return saturate((x * (2.322 * x + 0.042)) / (x * (2.430 * x + 0.595) + 0.127)); }
float3 HableReplicaPass(float3 x) {
    const float A = 0.128, B = 0.509, C = 0.111, D = 0.190, E = 0.020, F = 0.282;
    return ((x * (A * x + C * B) + D * E) / (x * (A * x + B) + D * F)) - E / F;
}
float3 TonemapReplicaPass(float3 hdr, float exposure, Texture3D lut, SamplerState s) {
    float3 c = hdr * exposure;
    c = lerp(AcesReplicaPass(c), HableReplicaPass(c) / HableReplicaPass(float3(11.42, 10.32, 10.94)), 0.38);
    c = pow(c, 1.0 / 2.2);
    return lut.Sample(s, c * (31.0 / 32.0) + 0.5 / 32.0).rgb;
}

static const float2 kPoissonCE1D[48] = {
    float2(-0.16054, -0.67774), float2(-0.05473, 0.36112), float2(-0.44393, 0.83642),
    float2(-0.59128, -0.44113), float2(0.68188, 0.08483), float2(0.85080, -0.14378),
    float2(-0.26507, -0.20107), float2(0.30911, 0.06421), float2(-0.39993, -0.24372),
    float2(0.43138, 0.61401), float2(0.01827, -0.99723), float2(-0.55493, -0.16287),
    float2(0.26560, -0.88950), float2(-0.34237, 0.23569), float2(-0.78412, -0.10277),
    float2(-0.14332, -0.32112), float2(-0.04400, -0.34245), float2(-0.57340, -0.69277),
    float2(0.37955, -0.81806), float2(0.31486, -0.31310), float2(0.02519, -0.40713),
    float2(0.30531, -0.78259), float2(-0.03150, 0.35742), float2(-0.38819, 0.86128),
    float2(0.13596, 0.23514), float2(-0.65120, -0.13640), float2(-0.29431, 0.04290),
    float2(-0.13544, 0.98807), float2(-0.04665, -0.47819), float2(0.22862, -0.02995),
    float2(-0.70020, 0.06405), float2(0.33514, 0.23497), float2(0.05864, -0.21046),
    float2(-0.61285, -0.52014), float2(0.42144, -0.63050), float2(0.82777, 0.02067),
    float2(-0.62786, -0.44334), float2(-0.25599, -0.00560), float2(0.06152, 0.74196),
    float2(0.81788, 0.30440), float2(-0.14716, -0.83949), float2(0.80958, 0.47949),
    float2(0.36908, -0.78369), float2(0.89951, 0.14156), float2(-0.16855, 0.71278),
    float2(0.34094, 0.61832), float2(0.09618, 0.33909), float2(-0.11051, -0.38450)
};

static const float3 kSsaoKernelShardPassLite[64] = {
    float3(-0.09163, -0.03104, 0.02532),
    float3(-0.01807, -0.03182, 0.09330),
    float3(-0.02696, -0.01193, 0.09648),
    float3(0.06280, 0.03464, 0.07249),
    float3(0.08180, 0.02227, 0.05940),
    float3(0.01461, -0.06223, 0.08392),
    float3(0.06328, 0.07088, 0.05115),
    float3(-0.08122, 0.06569, 0.03684),
    float3(-0.06297, -0.08499, 0.04267),
    float3(-0.10105, -0.04360, 0.04201),
    float3(-0.06721, 0.06458, 0.07867),
    float3(0.01590, 0.07743, 0.09887),
    float3(0.05577, 0.09331, 0.07424),
    float3(0.02141, 0.03697, 0.13031),
    float3(-0.06050, 0.07939, 0.10250),
    float3(0.02927, -0.07686, 0.12477),
    float3(0.06054, 0.12995, 0.06215),
    float3(0.09671, -0.12726, 0.03443),
    float3(0.05069, -0.16211, 0.02137),
    float3(-0.02099, 0.02205, 0.17672),
    float3(0.02002, -0.11802, 0.14482),
    float3(-0.10996, 0.10011, 0.12905),
    float3(0.18294, -0.05983, 0.07438),
    float3(0.14928, -0.12946, 0.08783),
    float3(-0.12803, 0.16442, 0.08890),
    float3(0.16415, -0.02226, 0.16996),
    float3(0.03926, 0.22331, 0.10180),
    float3(0.07873, -0.24040, 0.06084),
    float3(0.17894, -0.18386, 0.09114),
    float3(-0.07898, 0.19712, 0.18977),
    float3(0.20849, 0.19838, 0.07638),
    float3(-0.31012, 0.00173, 0.02529),
    float3(0.17885, 0.24260, 0.12159),
    float3(-0.06978, -0.22400, 0.24508),
    float3(0.12903, 0.23901, 0.22703),
    float3(-0.09602, 0.18674, 0.30363),
    float3(-0.27845, 0.24030, 0.11299),
    float3(-0.25954, 0.09872, 0.28903),
    float3(0.35422, -0.20991, 0.06781),
    float3(0.08616, -0.15040, 0.39811),
    float3(-0.19420, -0.33115, 0.23777),
    float3(0.22755, -0.32790, 0.24698),
    float3(-0.05847, 0.17338, 0.45196),
    float3(0.48238, 0.07512, 0.13409),
    float3(-0.29717, -0.37478, 0.21740),
    float3(0.34725, -0.05000, 0.41699),
    float3(0.41462, -0.35456, 0.14676),
    float3(-0.41866, 0.33871, 0.22948),
    float3(0.41871, 0.34493, 0.27063),
    float3(-0.33559, 0.51883, 0.10968),
    float3(-0.01045, 0.38439, 0.52321),
    float3(0.03097, 0.48988, 0.45824),
    float3(-0.31981, -0.40482, 0.46441),
    float3(0.03977, -0.29422, 0.65288),
    float3(-0.50091, 0.52802, 0.13767),
    float3(0.27076, -0.62639, 0.34503),
    float3(-0.60901, 0.46073, 0.19864),
    float3(0.53909, 0.60200, 0.09692),
    float3(0.06810, 0.33701, 0.76549),
    float3(-0.36089, -0.64433, 0.45010),
    float3(-0.66845, -0.47110, 0.35376),
    float3(0.46726, 0.57320, 0.54324),
    float3(-0.31981, -0.45348, 0.76446),
    float3(0.21690, -0.90557, 0.27903)
};
float SsaoShardPassLite(float2 uv, float3 viewPos, float3 viewNrm, float2 noiseScale) {
    float3 rv = gNoise.Sample(gPointWrap, uv * noiseScale).xyz * 2.0 - 1.0;
    float3 t = normalize(rv - viewNrm * dot(rv, viewNrm));
    float3x3 tbn = float3x3(t, cross(viewNrm, t), viewNrm);
    float occ = 0.0;
    [unroll]
    for (int i = 0; i < 64; ++i) {
        float3 sp = viewPos + mul(kSsaoKernelShardPassLite[i], tbn) * 1.0;
        float4 pp = mul(gProj, float4(sp, 1.0));
        float2 suv = pp.xy / pp.w * float2(0.5, -0.5) + 0.5;
        float d = gLinearDepth.SampleLevel(gPointClamp, suv, 0);
        occ += (d <= sp.z - 0.025 ? 1.0 : 0.0) * smoothstep(0.0, 1.0, 0.5 / abs(viewPos.z - d));
    }
    return 1.0 - occ / 64.0;
}

#define TILE_EpochCull 8
groupshared uint gMinZEpochCull, gMaxZEpochCull, gCountEpochCull;
groupshared uint gListEpochCull[128];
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
        if (slot < 128) gListEpochCull[slot] = i;
    }
    GroupMemoryBarrierWithGroupSync();
    if (gi == 0) {
        uint tileIdx = gid.y * gTilesX + gid.x;
        gTileCounts[tileIdx] = min(gCountEpochCull, 128u);
    }
    for (uint j = gi; j < min(gCountEpochCull, 128u); j += TILE_EpochCull * TILE_EpochCull)
        gTileLights[(gid.y * gTilesX + gid.x) * 128 + j] = gListEpochCull[j];
}

static const float2 kPoisson339E[64] = {
    float2(0.20785, -0.17334), float2(-0.14604, -0.54501), float2(0.46391, -0.33526),
    float2(0.24853, 0.56571), float2(0.16442, 0.73055), float2(-0.22091, -0.29464),
    float2(-0.52317, -0.11605), float2(-0.65791, -0.30633), float2(-0.56420, -0.74014),
    float2(-0.92651, 0.02016), float2(-0.63997, 0.20512), float2(0.76475, 0.18035),
    float2(0.83166, -0.11832), float2(0.09099, 0.55808), float2(0.70911, -0.51185),
    float2(0.09981, -0.77613), float2(-0.10832, -0.43532), float2(-0.92803, -0.08362),
    float2(-0.80434, -0.01673), float2(0.85256, 0.46379), float2(-0.17252, 0.55996),
    float2(0.54295, -0.36541), float2(-0.20893, 0.42654), float2(0.60915, 0.49106),
    float2(-0.23417, -0.61940), float2(-0.34445, -0.70601), float2(-0.15957, 0.03672),
    float2(0.13382, -0.13031), float2(-0.41927, 0.62123), float2(-0.03214, -0.58597),
    float2(-0.69237, -0.14390), float2(-0.77635, -0.42554), float2(0.15748, 0.66080),
    float2(-0.03973, -0.00902), float2(-0.52472, -0.75412), float2(0.60603, 0.20659),
    float2(-0.02142, 0.75527), float2(0.61576, -0.48167), float2(0.83279, -0.15400),
    float2(0.40596, -0.38414), float2(-0.88651, 0.25253), float2(0.60104, -0.77503),
    float2(-0.08504, 0.45176), float2(-0.75077, -0.63039), float2(-0.88329, -0.30829),
    float2(-0.65738, -0.48527), float2(-0.02949, -0.56333), float2(0.27389, 0.35747),
    float2(-0.47265, -0.79259), float2(0.92516, -0.00435), float2(0.38319, -0.34887),
    float2(0.35097, 0.45190), float2(0.12360, 0.15499), float2(-0.18023, -0.47114),
    float2(0.06351, -0.25067), float2(0.00232, -0.06953), float2(-0.27459, -0.37120),
    float2(0.21677, 0.12578), float2(0.11397, 0.06878), float2(-0.30261, -0.20617),
    float2(-0.15928, -0.43826), float2(-0.38646, -0.04068), float2(-0.74511, -0.37049),
    float2(0.02354, 0.62800)
};

