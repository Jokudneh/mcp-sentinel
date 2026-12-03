// vertex/shader_076.hlsl -- ath shader 41.30-beta
#include "/Engine/Global/common.ush"
struct ShardPassExOut {
    float4 Albedo   : SV_Target0;
    float4 Normal   : SV_Target1;
    float4 Material : SV_Target2;
    float2 Velocity : SV_Target3;
};
float2 OctWrapShardPassEx(float2 v) { return (1.0 - abs(v.yx)) * float2(v.x >= 0 ? 1 : -1, v.y >= 0 ? 1 : -1); }
float2 OctEncodeShardPassEx(float3 n) {
    n /= (abs(n.x) + abs(n.y) + abs(n.z));
    n.xy = n.z >= 0 ? n.xy : OctWrapShardPassEx(n.xy);
    return n.xy * 0.5 + 0.5;
}
ShardPassExOut MainShardPassEx(float4 pos : SV_Position, float3 nrm : NORMAL, float2 uv : TEXCOORD0, float4 curClip : TEXCOORD1, float4 prevClip : TEXCOORD2) {
    ShardPassExOut o;
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(1.0, 2.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 1.0, albedo.a);
    o.Normal = float4(OctEncodeShardPassEx(n), saturate(gRoughnessScale * 1.0), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.25, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
    return o;
}

static const float2 kPoisson3500[64] = {
    float2(0.01337, 0.55051), float2(0.95263, -0.11734), float2(-0.39532, 0.69599),
    float2(-0.10949, -0.28214), float2(0.48283, 0.70062), float2(0.38051, -0.33300),
    float2(-0.84974, -0.42761), float2(-0.42841, -0.38574), float2(-0.44791, -0.46767),
    float2(0.60250, 0.13202), float2(0.16368, -0.05266), float2(0.49383, -0.37682),
    float2(-0.30504, -0.12952), float2(-0.36956, -0.48048), float2(0.78281, -0.47710),
    float2(-0.01012, -0.21200), float2(-0.06155, -0.33499), float2(0.79997, -0.01609),
    float2(0.17753, -0.15155), float2(0.29143, -0.15990), float2(-0.95807, -0.07482),
    float2(0.08014, -0.29364), float2(0.39673, 0.31983), float2(-0.21565, 0.75047),
    float2(-0.77270, -0.54668), float2(0.22985, -0.30607), float2(0.66369, -0.64380),
    float2(-0.14215, -0.26851), float2(-0.03245, 0.12615), float2(-0.09015, 0.38282),
    float2(0.63032, -0.45493), float2(0.57697, 0.02697), float2(0.00092, -0.89703),
    float2(-0.31271, -0.28475), float2(0.14662, -0.28234), float2(0.42534, 0.86197),
    float2(0.62314, 0.17658), float2(0.45392, -0.11690), float2(0.48313, 0.07005),
    float2(-0.88404, 0.20858), float2(0.01649, -0.03637), float2(0.46053, -0.39840),
    float2(-0.46763, -0.65806), float2(0.41348, -0.29835), float2(-0.17155, -0.69201),
    float2(-0.14635, 0.36407), float2(0.40145, -0.86164), float2(0.54603, 0.73419),
    float2(-0.00668, -0.23959), float2(-0.17453, -0.92395), float2(0.22054, -0.37880),
    float2(-0.68626, 0.20302), float2(-0.75186, 0.41486), float2(-0.69288, 0.42894),
    float2(-0.42087, -0.87999), float2(-0.59766, -0.51989), float2(0.69702, 0.38133),
    float2(-0.05274, -0.74634), float2(0.28349, 0.23749), float2(0.29058, -0.71501),
    float2(0.55726, 0.40572), float2(0.85678, -0.04973), float2(0.47746, -0.70992),
    float2(0.23863, -0.41757)
};

struct CellPassFastOut {
    float4 Albedo   : SV_Target0;
    float4 Normal   : SV_Target1;
    float4 Material : SV_Target2;
    float2 Velocity : SV_Target3;
};
float2 OctWrapCellPassFast(float2 v) { return (1.0 - abs(v.yx)) * float2(v.x >= 0 ? 1 : -1, v.y >= 0 ? 1 : -1); }
float2 OctEncodeCellPassFast(float3 n) {
    n /= (abs(n.x) + abs(n.y) + abs(n.z));
    n.xy = n.z >= 0 ? n.xy : OctWrapCellPassFast(n.xy);
    return n.xy * 0.5 + 0.5;
}
CellPassFastOut MainCellPassFast(float4 pos : SV_Position, float3 nrm : NORMAL, float2 uv : TEXCOORD0, float4 curClip : TEXCOORD1, float4 prevClip : TEXCOORD2) {
    CellPassFastOut o;
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(1.0, 2.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 1.0, albedo.a);
    o.Normal = float4(OctEncodeCellPassFast(n), saturate(gRoughnessScale * 1.0), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.0, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
    return o;
}

