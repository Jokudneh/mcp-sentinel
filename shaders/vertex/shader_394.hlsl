// vertex/shader_394.hlsl -- ath shader 41.30-beta
#include "/Engine/Global/common.ush"
struct HandlePassOut {
    float4 Albedo   : SV_Target0;
    float4 Normal   : SV_Target1;
    float4 Material : SV_Target2;
    float2 Velocity : SV_Target3;
};
float2 OctWrapHandlePass(float2 v) { return (1.0 - abs(v.yx)) * float2(v.x >= 0 ? 1 : -1, v.y >= 0 ? 1 : -1); }
float2 OctEncodeHandlePass(float3 n) {
    n /= (abs(n.x) + abs(n.y) + abs(n.z));
    n.xy = n.z >= 0 ? n.xy : OctWrapHandlePass(n.xy);
    return n.xy * 0.5 + 0.5;
}
HandlePassOut MainHandlePass(float4 pos : SV_Position, float3 nrm : NORMAL, float2 uv : TEXCOORD0, float4 curClip : TEXCOORD1, float4 prevClip : TEXCOORD2) {
    HandlePassOut o;
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(2.0, 4.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 1.0, albedo.a);
    o.Normal = float4(OctEncodeHandlePass(n), saturate(gRoughnessScale * 1.0), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.0, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
    return o;
}

struct EpochPassOut {
    float4 Albedo   : SV_Target0;
    float4 Normal   : SV_Target1;
    float4 Material : SV_Target2;
    float2 Velocity : SV_Target3;
};
float2 OctWrapEpochPass(float2 v) { return (1.0 - abs(v.yx)) * float2(v.x >= 0 ? 1 : -1, v.y >= 0 ? 1 : -1); }
float2 OctEncodeEpochPass(float3 n) {
    n /= (abs(n.x) + abs(n.y) + abs(n.z));
    n.xy = n.z >= 0 ? n.xy : OctWrapEpochPass(n.xy);
    return n.xy * 0.5 + 0.5;
}
EpochPassOut MainEpochPass(float4 pos : SV_Position, float3 nrm : NORMAL, float2 uv : TEXCOORD0, float4 curClip : TEXCOORD1, float4 prevClip : TEXCOORD2) {
    EpochPassOut o;
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(4.0, 1.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 1.0, albedo.a);
    o.Normal = float4(OctEncodeEpochPass(n), saturate(gRoughnessScale * 1.1), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.25, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
    return o;
}

struct FramePassFastOut {
    float4 Albedo   : SV_Target0;
    float4 Normal   : SV_Target1;
    float4 Material : SV_Target2;
    float2 Velocity : SV_Target3;
};
float2 OctWrapFramePassFast(float2 v) { return (1.0 - abs(v.yx)) * float2(v.x >= 0 ? 1 : -1, v.y >= 0 ? 1 : -1); }
float2 OctEncodeFramePassFast(float3 n) {
    n /= (abs(n.x) + abs(n.y) + abs(n.z));
    n.xy = n.z >= 0 ? n.xy : OctWrapFramePassFast(n.xy);
    return n.xy * 0.5 + 0.5;
}
FramePassFastOut MainFramePassFast(float4 pos : SV_Position, float3 nrm : NORMAL, float2 uv : TEXCOORD0, float4 curClip : TEXCOORD1, float4 prevClip : TEXCOORD2) {
    FramePassFastOut o;
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(2.0, 4.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 1.05, albedo.a);
    o.Normal = float4(OctEncodeFramePassFast(n), saturate(gRoughnessScale * 1.1), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.25, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
    return o;
}

static const float2 kPoisson2F7E[128] = {
    float2(-0.57620, -0.32332), float2(0.45408, -0.04081), float2(-0.13426, 0.65016),
    float2(-0.97469, -0.22181), float2(-0.95709, 0.23202), float2(0.03974, -0.99705),
    float2(0.21036, -0.19217), float2(0.15551, 0.46257), float2(-0.85202, -0.35090),
    float2(-0.04626, 0.27427), float2(-0.73358, -0.51454), float2(-0.36647, -0.28106),
    float2(0.65318, -0.13941), float2(0.93768, -0.14442), float2(-0.23447, 0.87689),
    float2(0.32573, -0.56025), float2(-0.04026, -0.02099), float2(-0.72822, 0.67608),
    float2(0.20844, -0.07222), float2(0.67697, 0.35667), float2(-0.31617, -0.88608),
    float2(-0.19276, 0.05500), float2(0.41974, 0.04169), float2(0.34202, -0.78198),
    float2(0.62357, 0.15758), float2(0.30952, 0.53097), float2(-0.77072, 0.42950),
    float2(0.68285, 0.35088), float2(0.55297, 0.76073), float2(-0.56144, 0.03370),
    float2(-0.16888, -0.76836), float2(-0.43394, -0.00826), float2(0.61768, 0.23359),
    float2(-0.10182, 0.58937), float2(-0.69290, -0.35692), float2(-0.02456, 0.01624),
    float2(-0.87733, -0.37544), float2(0.31721, -0.11296), float2(-0.32237, 0.12914),
    float2(-0.64885, 0.57320), float2(0.08769, 0.25622), float2(-0.50553, 0.28255),
    float2(0.48881, -0.68445), float2(-0.61618, -0.48540), float2(0.64749, 0.59699),
    float2(-0.71204, 0.67462), float2(-0.68007, 0.02445), float2(0.15727, -0.12060),
    float2(-0.06148, 0.21254), float2(-0.32067, 0.09554), float2(0.76446, -0.28826),
    float2(-0.49152, 0.32556), float2(-0.19725, -0.80308), float2(0.68093, 0.11996),
    float2(-0.26719, 0.46183), float2(0.41486, 0.11901), float2(0.35032, 0.82150),
    float2(-0.06034, -0.48803), float2(-0.24727, 0.87077), float2(0.29147, 0.55123),
    float2(-0.21001, 0.97152), float2(0.68232, -0.50629), float2(-0.03384, -0.70604),
    float2(0.43045, 0.60709), float2(-0.50839, 0.61890), float2(-0.08712, 0.96261),
    float2(-0.33454, -0.56878), float2(-0.39715, 0.09204), float2(-0.24612, 0.00117),
    float2(0.37805, -0.39971), float2(-0.62977, 0.13334), float2(0.64544, 0.26095),
    float2(-0.63059, -0.52490), float2(0.82833, 0.16512), float2(0.72637, 0.39888),
    float2(-0.61025, -0.02835), float2(0.58230, 0.69520), float2(0.21202, -0.90437),
    float2(0.57496, -0.81714), float2(-0.18575, 0.47472), float2(0.20966, 0.43636),
    float2(0.04873, -0.35931), float2(0.57575, -0.49529), float2(-0.77109, -0.11082),
    float2(-0.52114, 0.03677), float2(0.82678, -0.13640), float2(0.07393, -0.57542),
    float2(-0.03332, 0.38875), float2(0.39736, 0.27851), float2(0.62379, 0.01390),
    float2(0.84613, 0.10502), float2(0.89146, -0.36261), float2(-0.35513, -0.56965),
    float2(0.13497, -0.14971), float2(-0.29944, 0.26912), float2(0.31621, 0.24463),
    float2(0.71883, -0.09969), float2(0.63125, -0.74191), float2(0.04741, -0.60133),
    float2(-0.08993, -0.62119), float2(0.15683, 0.13033), float2(-0.37475, -0.88488),
    float2(-0.28583, -0.69440), float2(0.12333, -0.79102), float2(-0.25287, 0.96337),
    float2(-0.04362, 0.07834), float2(-0.45770, -0.80734), float2(-0.69966, -0.24493),
    float2(-0.04046, -0.16144), float2(0.37568, 0.03762), float2(0.63649, 0.07060),
    float2(0.60316, 0.70786), float2(-0.37117, -0.41451), float2(0.24261, -0.95755),
    float2(0.47414, -0.56005), float2(-0.42341, -0.42057), float2(0.32585, -0.13237),
    float2(-0.50452, 0.78074), float2(-0.08258, -0.11045), float2(0.63417, -0.73859),
    float2(-0.31977, 0.75471), float2(-0.44304, -0.62724), float2(0.37746, 0.84803),
    float2(0.68586, 0.72068), float2(0.20383, 0.49831), float2(0.77605, 0.45693),
    float2(-0.97241, -0.09231), float2(-0.09265, 0.42405)
};

static const float2 kPoisson829E[64] = {
    float2(0.34629, 0.40654), float2(-0.21542, 0.01587), float2(-0.44761, 0.04782),
    float2(-0.80011, -0.51130), float2(-0.05498, 0.19616), float2(-0.49078, -0.80019),
    float2(-0.02454, -0.29631), float2(0.42535, 0.58862), float2(-0.51651, -0.20572),
    float2(-0.15265, -0.13824), float2(-0.10084, -0.68344), float2(-0.86081, 0.25019),
    float2(0.21930, 0.20033), float2(-0.33911, 0.85139), float2(0.71870, -0.02260),
    float2(-0.43060, -0.68537), float2(-0.57136, 0.31844), float2(-0.49231, 0.56078),
    float2(0.76881, -0.16299), float2(-0.86757, 0.40350), float2(-0.85197, -0.15689),
    float2(0.71962, -0.60303), float2(0.08667, -0.59130), float2(-0.58040, -0.09282),
    float2(-0.26881, 0.75987), float2(-0.32561, -0.49381), float2(0.44455, -0.14551),
    float2(-0.12811, 0.56188), float2(0.71209, -0.44347), float2(0.56507, -0.76617),
    float2(0.15210, 0.38251), float2(0.81510, 0.18098), float2(-0.04629, -0.97448),
    float2(-0.15538, -0.33634), float2(0.29277, 0.91850), float2(0.09465, -0.06884),
    float2(-0.71812, 0.16915), float2(0.01783, 0.21856), float2(-0.37989, 0.74135),
    float2(-0.16742, -0.16978), float2(-0.62967, -0.41824), float2(-0.24990, 0.11807),
    float2(-0.57005, -0.36630), float2(-0.83087, 0.48281), float2(-0.57198, -0.42070),
    float2(-0.53722, -0.18751), float2(0.74623, 0.48623), float2(0.55021, 0.75436),
    float2(-0.62786, -0.43550), float2(0.34287, -0.55261), float2(0.88870, 0.06592),
    float2(-0.05606, -0.81457), float2(0.58769, -0.79130), float2(-0.70338, -0.35210),
    float2(-0.16432, 0.33435), float2(0.30352, 0.01258), float2(0.02440, 0.14748),
    float2(0.44473, 0.63314), float2(-0.77493, -0.38677), float2(0.05972, 0.03505),
    float2(-0.04675, 0.38859), float2(-0.93747, 0.22973), float2(-0.10103, -0.75484),
    float2(0.67866, -0.33647)
};

