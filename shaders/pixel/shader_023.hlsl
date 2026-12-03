// pixel/shader_023.hlsl -- ath shader 41.30-beta
#include "/Engine/Global/common.ush"
struct EntryPassLiteOut {
    float4 Albedo   : SV_Target0;
    float4 Normal   : SV_Target1;
    float4 Material : SV_Target2;
    float2 Velocity : SV_Target3;
};
float2 OctWrapEntryPassLite(float2 v) { return (1.0 - abs(v.yx)) * float2(v.x >= 0 ? 1 : -1, v.y >= 0 ? 1 : -1); }
float2 OctEncodeEntryPassLite(float3 n) {
    n /= (abs(n.x) + abs(n.y) + abs(n.z));
    n.xy = n.z >= 0 ? n.xy : OctWrapEntryPassLite(n.xy);
    return n.xy * 0.5 + 0.5;
}
EntryPassLiteOut MainEntryPassLite(float4 pos : SV_Position, float3 nrm : NORMAL, float2 uv : TEXCOORD0, float4 curClip : TEXCOORD1, float4 prevClip : TEXCOORD2) {
    EntryPassLiteOut o;
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(4.0, 2.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 1.0, albedo.a);
    o.Normal = float4(OctEncodeEntryPassLite(n), saturate(gRoughnessScale * 1.0), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.0, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
    return o;
}

struct ChunkPassLocalOut {
    float4 Albedo   : SV_Target0;
    float4 Normal   : SV_Target1;
    float4 Material : SV_Target2;
    float2 Velocity : SV_Target3;
};
float2 OctWrapChunkPassLocal(float2 v) { return (1.0 - abs(v.yx)) * float2(v.x >= 0 ? 1 : -1, v.y >= 0 ? 1 : -1); }
float2 OctEncodeChunkPassLocal(float3 n) {
    n /= (abs(n.x) + abs(n.y) + abs(n.z));
    n.xy = n.z >= 0 ? n.xy : OctWrapChunkPassLocal(n.xy);
    return n.xy * 0.5 + 0.5;
}
ChunkPassLocalOut MainChunkPassLocal(float4 pos : SV_Position, float3 nrm : NORMAL, float2 uv : TEXCOORD0, float4 curClip : TEXCOORD1, float4 prevClip : TEXCOORD2) {
    ChunkPassLocalOut o;
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(2.0, 1.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 1.0, albedo.a);
    o.Normal = float4(OctEncodeChunkPassLocal(n), saturate(gRoughnessScale * 0.9), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.0, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
    return o;
}

static const float3 kSsaoKernelShardPassMt[24] = {
    float3(0.05706, -0.00854, 0.08168),
    float3(0.01379, -0.09299, 0.03843),
    float3(0.04090, -0.04363, 0.08782),
    float3(0.09454, -0.00684, 0.06345),
    float3(0.09682, 0.01722, 0.07716),
    float3(0.01365, -0.10985, 0.08417),
    float3(-0.10762, -0.00168, 0.11327),
    float3(0.07370, -0.14533, 0.06799),
    float3(0.10385, 0.06491, 0.15812),
    float3(0.13100, -0.15635, 0.09860),
    float3(0.16300, 0.16914, 0.10241),
    float3(0.16162, 0.15045, 0.18656),
    float3(-0.17401, 0.26466, 0.07280),
    float3(-0.06174, 0.00028, 0.35879),
    float3(-0.21318, 0.11236, 0.32706),
    float3(0.11852, 0.36422, 0.23918),
    float3(-0.34866, -0.00933, 0.35826),
    float3(0.25239, 0.38858, 0.29920),
    float3(0.54163, 0.08892, 0.25742),
    float3(0.21553, -0.25364, 0.57462),
    float3(0.58764, 0.35415, 0.23428),
    float3(0.04209, 0.77565, 0.13862),
    float3(-0.79074, 0.00047, 0.32848),
    float3(0.00135, -0.48064, 0.79215)
};
float SsaoShardPassMt(float2 uv, float3 viewPos, float3 viewNrm, float2 noiseScale) {
    float3 rv = gNoise.Sample(gPointWrap, uv * noiseScale).xyz * 2.0 - 1.0;
    float3 t = normalize(rv - viewNrm * dot(rv, viewNrm));
    float3x3 tbn = float3x3(t, cross(viewNrm, t), viewNrm);
    float occ = 0.0;
    [unroll]
    for (int i = 0; i < 24; ++i) {
        float3 sp = viewPos + mul(kSsaoKernelShardPassMt[i], tbn) * 0.5;
        float4 pp = mul(gProj, float4(sp, 1.0));
        float2 suv = pp.xy / pp.w * float2(0.5, -0.5) + 0.5;
        float d = gLinearDepth.SampleLevel(gPointClamp, suv, 0);
        occ += (d <= sp.z - 0.025 ? 1.0 : 0.0) * smoothstep(0.0, 1.0, 1.0 / abs(viewPos.z - d));
    }
    return 1.0 - occ / 24.0;
}

static const float2 kPoisson1AA3[32] = {
    float2(-0.45595, -0.35496), float2(-0.95841, 0.14617), float2(0.36130, -0.85843),
    float2(0.32560, 0.64883), float2(0.20478, -0.54372), float2(0.85009, 0.52352),
    float2(-0.34089, 0.86744), float2(-0.25740, -0.62875), float2(0.40156, 0.68073),
    float2(-0.07604, 0.26631), float2(-0.89163, 0.21678), float2(-0.20221, 0.19420),
    float2(0.35375, 0.12304), float2(0.18305, 0.92780), float2(0.41176, 0.40115),
    float2(-0.16264, -0.40493), float2(-0.68309, -0.56859), float2(0.76564, -0.41236),
    float2(0.73213, 0.14418), float2(-0.47675, 0.09856), float2(-0.41917, 0.70443),
    float2(0.66950, -0.63960), float2(0.56511, -0.32154), float2(0.20410, 0.04714),
    float2(0.60993, 0.07690), float2(0.35097, -0.18022), float2(-0.66701, -0.05841),
    float2(-0.39948, 0.88154), float2(0.81182, -0.38505), float2(-0.73834, -0.22727),
    float2(-0.26336, 0.50519), float2(0.13539, 0.15593)
};

