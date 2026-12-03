// pixel/shader_175.hlsl -- ath shader 41.30-beta
#include "/Engine/Global/common.ush"
static const float3 kSsaoKernelPixelPassLinear[64] = {
    float3(-0.04786, -0.06793, 0.05563),
    float3(0.06953, -0.05876, 0.04191),
    float3(-0.00869, -0.09700, 0.02632),
    float3(-0.05483, -0.02209, 0.08310),
    float3(0.03701, 0.08678, 0.04261),
    float3(0.00892, 0.01331, 0.10427),
    float3(0.04388, -0.08178, 0.05506),
    float3(0.05123, 0.06395, 0.07453),
    float3(0.08094, -0.01158, 0.07953),
    float3(0.11230, 0.03176, 0.01602),
    float3(-0.09394, -0.07711, 0.01036),
    float3(0.03194, 0.03887, 0.11616),
    float3(0.09079, -0.07387, 0.06025),
    float3(0.05836, 0.05108, 0.11310),
    float3(0.07779, -0.06971, 0.09776),
    float3(0.08256, -0.09821, 0.07662),
    float3(0.05117, -0.02028, 0.14624),
    float3(0.08155, -0.14096, 0.01455),
    float3(0.10266, -0.08845, 0.10461),
    float3(0.05750, 0.03664, 0.16585),
    float3(0.08629, 0.05593, 0.15725),
    float3(0.08611, 0.16743, 0.05765),
    float3(-0.10892, 0.13368, 0.11334),
    float3(-0.19864, 0.06079, 0.06003),
    float3(-0.16164, -0.15288, 0.04278),
    float3(-0.02801, 0.06411, 0.22678),
    float3(0.03570, -0.18137, 0.16613),
    float3(0.21965, -0.04939, 0.13041),
    float3(-0.10660, 0.17816, 0.17614),
    float3(0.18262, -0.21809, 0.01384),
    float3(0.15014, -0.20295, 0.15788),
    float3(0.13424, 0.18417, 0.21185),
    float3(-0.12089, 0.06049, 0.29555),
    float3(-0.09880, 0.21435, 0.24373),
    float3(0.14458, 0.25299, 0.20102),
    float3(-0.30144, 0.19377, 0.08871),
    float3(-0.24485, 0.11091, 0.27531),
    float3(-0.20707, -0.25636, 0.22814),
    float3(0.35806, -0.13559, 0.16594),
    float3(-0.17883, -0.11392, 0.37891),
    float3(0.23591, 0.28379, 0.26022),
    float3(-0.39112, 0.22450, 0.13009),
    float3(0.28733, 0.32699, 0.21971),
    float3(-0.37020, -0.01245, 0.34512),
    float3(-0.44786, -0.11003, 0.25169),
    float3(-0.48803, 0.01172, 0.24219),
    float3(0.05509, -0.42389, 0.36937),
    float3(0.24333, 0.45502, 0.27643),
    float3(-0.31109, -0.48220, 0.19556),
    float3(-0.08051, -0.60901, 0.12828),
    float3(-0.50944, -0.21910, 0.33775),
    float3(-0.07815, -0.35752, 0.56303),
    float3(-0.33388, 0.07130, 0.60438),
    float3(0.23564, -0.09780, 0.67030),
    float3(0.03035, -0.55277, 0.49213),
    float3(-0.35271, -0.63204, 0.24667),
    float3(-0.44810, 0.56168, 0.32611),
    float3(0.48028, 0.39822, 0.52265),
    float3(-0.16972, -0.69349, 0.44097),
    float3(0.60632, -0.46589, 0.40412),
    float3(0.71076, -0.51121, 0.16552),
    float3(0.56496, 0.70015, 0.18056),
    float3(-0.29200, 0.26224, 0.85924),
    float3(0.08652, 0.69894, 0.67004)
};
float SsaoPixelPassLinear(float2 uv, float3 viewPos, float3 viewNrm, float2 noiseScale) {
    float3 rv = gNoise.Sample(gPointWrap, uv * noiseScale).xyz * 2.0 - 1.0;
    float3 t = normalize(rv - viewNrm * dot(rv, viewNrm));
    float3x3 tbn = float3x3(t, cross(viewNrm, t), viewNrm);
    float occ = 0.0;
    [unroll]
    for (int i = 0; i < 64; ++i) {
        float3 sp = viewPos + mul(kSsaoKernelPixelPassLinear[i], tbn) * 0.4;
        float4 pp = mul(gProj, float4(sp, 1.0));
        float2 suv = pp.xy / pp.w * float2(0.5, -0.5) + 0.5;
        float d = gLinearDepth.SampleLevel(gPointClamp, suv, 0);
        occ += (d <= sp.z - 0.04 ? 1.0 : 0.0) * smoothstep(0.0, 1.0, 0.75 / abs(viewPos.z - d));
    }
    return 1.0 - occ / 64.0;
}

struct RegionPassPackedOut {
    float4 Albedo   : SV_Target0;
    float4 Normal   : SV_Target1;
    float4 Material : SV_Target2;
    float2 Velocity : SV_Target3;
};
float2 OctWrapRegionPassPacked(float2 v) { return (1.0 - abs(v.yx)) * float2(v.x >= 0 ? 1 : -1, v.y >= 0 ? 1 : -1); }
float2 OctEncodeRegionPassPacked(float3 n) {
    n /= (abs(n.x) + abs(n.y) + abs(n.z));
    n.xy = n.z >= 0 ? n.xy : OctWrapRegionPassPacked(n.xy);
    return n.xy * 0.5 + 0.5;
}
RegionPassPackedOut MainRegionPassPacked(float4 pos : SV_Position, float3 nrm : NORMAL, float2 uv : TEXCOORD0, float4 curClip : TEXCOORD1, float4 prevClip : TEXCOORD2) {
    RegionPassPackedOut o;
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(1.0, 1.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 0.98, albedo.a);
    o.Normal = float4(OctEncodeRegionPassPacked(n), saturate(gRoughnessScale * 1.0), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.25, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
    return o;
}

static const float3 kSsaoKernelChannelPass[48] = {
    float3(0.05993, -0.03670, 0.07115),
    float3(-0.06499, -0.04609, 0.06108),
    float3(-0.07520, -0.04718, 0.04933),
    float3(0.03162, -0.06015, 0.07809),
    float3(-0.04839, -0.06812, 0.06562),
    float3(-0.07178, 0.01314, 0.08200),
    float3(0.02471, 0.07584, 0.08154),
    float3(-0.00482, -0.07898, 0.08907),
    float3(-0.05218, 0.08110, 0.07954),
    float3(-0.03627, -0.08582, 0.09300),
    float3(0.06452, 0.12195, 0.01744),
    float3(-0.04873, -0.00015, 0.13897),
    float3(0.06551, 0.01016, 0.14149),
    float3(-0.09898, 0.04625, 0.12500),
    float3(-0.10034, 0.13522, 0.05311),
    float3(-0.01645, -0.18496, 0.02867),
    float3(0.07025, -0.09023, 0.16408),
    float3(0.06416, 0.16306, 0.12091),
    float3(0.08818, 0.12741, 0.16529),
    float3(-0.12697, -0.07009, 0.19250),
    float3(0.14787, 0.17141, 0.12008),
    float3(-0.15383, -0.12196, 0.18865),
    float3(-0.12210, 0.25883, 0.04069),
    float3(-0.21941, -0.10530, 0.18654),
    float3(-0.16428, 0.18671, 0.20923),
    float3(-0.22155, -0.04513, 0.25945),
    float3(-0.21017, 0.22047, 0.19941),
    float3(-0.04517, 0.37408, 0.07791),
    float3(-0.00800, 0.40364, 0.04527),
    float3(0.24127, 0.35184, 0.04023),
    float3(0.21035, -0.27797, 0.28704),
    float3(0.22498, -0.29522, 0.29703),
    float3(-0.26273, 0.34783, 0.24493),
    float3(-0.48170, -0.09071, 0.18913),
    float3(0.15834, 0.48566, 0.20805),
    float3(-0.29063, 0.31179, 0.39116),
    float3(0.32949, -0.34335, 0.37562),
    float3(-0.24448, -0.05575, 0.58314),
    float3(-0.06795, -0.40850, 0.51913),
    float3(0.20764, 0.09064, 0.65613),
    float3(-0.61595, 0.31881, 0.21117),
    float3(-0.54030, 0.40807, 0.33773),
    float3(-0.73381, -0.26471, 0.11861),
    float3(0.43979, 0.57621, 0.38819),
    float3(-0.09037, 0.73514, 0.42962),
    float3(-0.45833, -0.28536, 0.70881),
    float3(0.87320, 0.07779, 0.29997),
    float3(-0.50486, -0.63445, 0.51937)
};
float SsaoChannelPass(float2 uv, float3 viewPos, float3 viewNrm, float2 noiseScale) {
    float3 rv = gNoise.Sample(gPointWrap, uv * noiseScale).xyz * 2.0 - 1.0;
    float3 t = normalize(rv - viewNrm * dot(rv, viewNrm));
    float3x3 tbn = float3x3(t, cross(viewNrm, t), viewNrm);
    float occ = 0.0;
    [unroll]
    for (int i = 0; i < 48; ++i) {
        float3 sp = viewPos + mul(kSsaoKernelChannelPass[i], tbn) * 0.5;
        float4 pp = mul(gProj, float4(sp, 1.0));
        float2 suv = pp.xy / pp.w * float2(0.5, -0.5) + 0.5;
        float d = gLinearDepth.SampleLevel(gPointClamp, suv, 0);
        occ += (d <= sp.z - 0.04 ? 1.0 : 0.0) * smoothstep(0.0, 1.0, 0.5 / abs(viewPos.z - d));
    }
    return 1.0 - occ / 48.0;
}

