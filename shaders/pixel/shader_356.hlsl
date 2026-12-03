// pixel/shader_356.hlsl -- ath shader 41.30-beta
#include "/Engine/Global/common.ush"
struct TilePassDenseOut {
    float4 Albedo   : SV_Target0;
    float4 Normal   : SV_Target1;
    float4 Material : SV_Target2;
    float2 Velocity : SV_Target3;
};
float2 OctWrapTilePassDense(float2 v) { return (1.0 - abs(v.yx)) * float2(v.x >= 0 ? 1 : -1, v.y >= 0 ? 1 : -1); }
float2 OctEncodeTilePassDense(float3 n) {
    n /= (abs(n.x) + abs(n.y) + abs(n.z));
    n.xy = n.z >= 0 ? n.xy : OctWrapTilePassDense(n.xy);
    return n.xy * 0.5 + 0.5;
}
TilePassDenseOut MainTilePassDense(float4 pos : SV_Position, float3 nrm : NORMAL, float2 uv : TEXCOORD0, float4 curClip : TEXCOORD1, float4 prevClip : TEXCOORD2) {
    TilePassDenseOut o;
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(2.0, 4.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 0.98, albedo.a);
    o.Normal = float4(OctEncodeTilePassDense(n), saturate(gRoughnessScale * 0.9), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.0, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
    return o;
}

static const float2 kPoissonA86F[96] = {
    float2(0.08988, 0.70094), float2(0.64480, 0.46800), float2(0.15524, 0.89069),
    float2(-0.18471, 0.20183), float2(-0.01918, -0.81038), float2(-0.46080, -0.30515),
    float2(-0.31170, 0.64229), float2(-0.13258, 0.66481), float2(-0.33439, -0.40901),
    float2(-0.48538, 0.81823), float2(0.56635, -0.63400), float2(-0.54030, -0.53015),
    float2(-0.45231, -0.50976), float2(0.30679, 0.57596), float2(0.36502, 0.65985),
    float2(0.60724, 0.49998), float2(0.56623, -0.28518), float2(-0.53020, -0.71566),
    float2(0.94743, 0.03224), float2(-0.08640, 0.09284), float2(-0.23288, 0.20651),
    float2(-0.74393, -0.17423), float2(0.94529, -0.19478), float2(0.43553, 0.31723),
    float2(-0.44653, -0.60260), float2(0.83075, 0.33535), float2(-0.04929, 0.54774),
    float2(0.60358, 0.22342), float2(-0.37175, 0.01326), float2(-0.36552, 0.90028),
    float2(-0.09961, -0.15999), float2(0.22388, 0.09247), float2(-0.05891, 0.06386),
    float2(-0.23196, -0.86956), float2(-0.31208, 0.18824), float2(-0.11634, 0.97689),
    float2(-0.50918, -0.26798), float2(0.12991, -0.83557), float2(-0.67864, 0.48439),
    float2(-0.35835, -0.79934), float2(0.78621, 0.17885), float2(-0.44382, 0.08470),
    float2(0.90179, -0.35734), float2(-0.00555, 0.80422), float2(0.29848, 0.33038),
    float2(0.84866, -0.37324), float2(-0.36602, 0.12223), float2(-0.03354, 0.37566),
    float2(-0.36795, -0.75775), float2(-0.24071, -0.96187), float2(-0.17277, 0.80364),
    float2(0.60211, 0.46382), float2(0.25060, 0.33177), float2(-0.84248, 0.50405),
    float2(-0.15950, -0.74854), float2(-0.87647, 0.23657), float2(-0.85629, 0.14272),
    float2(0.05781, -0.59249), float2(-0.78682, 0.53938), float2(0.48996, -0.15532),
    float2(-0.69447, -0.03598), float2(-0.12845, -0.92015), float2(0.46587, 0.57042),
    float2(0.29836, 0.20686), float2(0.03995, -0.22634), float2(-0.61251, -0.78925),
    float2(0.88771, -0.39767), float2(0.58997, -0.59919), float2(-0.14867, -0.28618),
    float2(-0.65383, 0.08706), float2(0.50389, 0.17732), float2(-0.69701, -0.62721),
    float2(-0.15771, 0.03113), float2(-0.91071, 0.23084), float2(0.63045, 0.00987),
    float2(0.07943, 0.46561), float2(-0.34465, 0.03881), float2(0.30603, 0.88040),
    float2(-0.29562, 0.07519), float2(0.61280, 0.34625), float2(-0.48390, -0.05336),
    float2(0.40548, -0.45505), float2(-0.81019, -0.02168), float2(-0.71376, 0.55296),
    float2(0.04572, -0.27055), float2(0.27565, 0.66209), float2(-0.01150, -0.65860),
    float2(-0.60939, 0.02371), float2(0.93751, 0.30105), float2(-0.53725, 0.27303),
    float2(-0.81293, 0.24080), float2(-0.41843, -0.78447), float2(0.21492, -0.24289),
    float2(-0.41530, -0.53278), float2(0.05493, 0.08821), float2(-0.06919, -0.47153)
};

