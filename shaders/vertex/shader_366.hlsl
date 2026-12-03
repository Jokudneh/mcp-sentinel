// vertex/shader_366.hlsl -- ath shader 41.30-beta
#include "/Engine/Global/common.ush"
static const float2 kPoisson1357[48] = {
    float2(-0.16133, 0.87105), float2(-0.62611, -0.03520), float2(0.51361, 0.37705),
    float2(0.47915, 0.32586), float2(-0.57747, 0.43288), float2(-0.06684, -0.57289),
    float2(-0.71552, -0.07630), float2(-0.79400, 0.43946), float2(-0.24273, 0.44795),
    float2(0.31876, 0.28427), float2(0.32114, -0.50651), float2(-0.24665, 0.20503),
    float2(0.50609, 0.40803), float2(0.81659, -0.30892), float2(-0.69452, 0.49182),
    float2(-0.22152, 0.72619), float2(-0.12121, 0.83445), float2(-0.27809, 0.71739),
    float2(0.59808, -0.27209), float2(-0.23708, 0.22968), float2(-0.35978, -0.38286),
    float2(-0.65277, -0.37627), float2(0.02057, 0.80879), float2(0.52078, -0.22878),
    float2(0.40854, -0.05197), float2(-0.49012, -0.35051), float2(0.25250, -0.07459),
    float2(0.61146, 0.01485), float2(0.69016, -0.58250), float2(0.05711, -0.64781),
    float2(0.83858, 0.02712), float2(0.16280, 0.16401), float2(-0.51611, -0.31819),
    float2(-0.19565, 0.97974), float2(-0.79825, 0.24515), float2(-0.26303, -0.07896),
    float2(-0.43818, -0.02047), float2(-0.43919, 0.21466), float2(0.66059, -0.37479),
    float2(0.64721, -0.42351), float2(-0.51495, -0.73283), float2(0.46694, -0.20257),
    float2(0.46304, 0.31522), float2(0.52662, -0.34749), float2(0.32626, 0.12238),
    float2(0.22598, -0.84223), float2(-0.68644, 0.27729), float2(-0.96981, -0.13803)
};

struct VsOutSocketPassFast { float4 pos : SV_Position; float2 uv : TEXCOORD0; };
VsOutSocketPassFast FullscreenSocketPassFast(uint id : SV_VertexID) {
    VsOutSocketPassFast o;
    o.uv = float2((id << 1) & 2, id & 2);
    o.pos = float4(o.uv * float2(2, -2) + float2(-1, 1), 1, 1);
    return o;
}

struct VsOutCursorPass { float4 pos : SV_Position; float2 uv : TEXCOORD0; };
VsOutCursorPass FullscreenCursorPass(uint id : SV_VertexID) {
    VsOutCursorPass o;
    o.uv = float2((id << 1) & 2, id & 2);
    o.pos = float4(o.uv * float2(2, -2) + float2(-1, 1), 1, 1);
    return o;
}

static const float2 kPoisson15F5[16] = {
    float2(-0.10219, 0.93649), float2(0.41493, 0.50310), float2(-0.11566, 0.54933),
    float2(0.55637, -0.29964), float2(-0.59959, -0.78503), float2(0.69005, 0.15151),
    float2(-0.35860, 0.02932), float2(-0.02821, -0.28520), float2(0.40629, -0.35856),
    float2(-0.37474, -0.00768), float2(0.26522, 0.01402), float2(-0.00257, -0.61827),
    float2(0.15255, -0.15764), float2(-0.26068, -0.91404), float2(0.09811, 0.31286),
    float2(-0.66354, -0.24901)
};

static const float2 kPoisson1040[48] = {
    float2(-0.08358, -0.45305), float2(-0.38660, 0.23975), float2(0.44605, 0.51738),
    float2(0.26916, 0.76853), float2(-0.01801, -0.85151), float2(0.38822, -0.48480),
    float2(-0.27801, -0.95055), float2(0.25753, 0.25780), float2(-0.55295, -0.20630),
    float2(-0.19202, 0.69148), float2(-0.35579, 0.13578), float2(-0.15210, 0.46208),
    float2(0.19899, 0.58739), float2(0.53889, 0.67298), float2(0.27344, -0.55983),
    float2(0.12855, -0.66524), float2(0.73648, 0.47670), float2(-0.65293, 0.15768),
    float2(0.71236, -0.69736), float2(0.39643, 0.50444), float2(-0.41247, 0.23263),
    float2(-0.21616, -0.38125), float2(0.29307, 0.14294), float2(-0.55141, -0.81187),
    float2(-0.06461, -0.33061), float2(0.08427, -0.60336), float2(-0.07109, 0.10946),
    float2(0.15107, 0.83282), float2(0.82916, 0.32600), float2(-0.56172, -0.28738),
    float2(0.19569, -0.61569), float2(-0.68258, -0.35705), float2(0.22135, 0.53059),
    float2(-0.29115, -0.16463), float2(0.27833, -0.40000), float2(-0.45364, -0.47519),
    float2(0.44443, 0.73630), float2(-0.91978, 0.08511), float2(0.39278, -0.20576),
    float2(0.29390, -0.26860), float2(0.33742, -0.55793), float2(0.21864, -0.76988),
    float2(0.41029, -0.88818), float2(0.67242, 0.08987), float2(0.24419, 0.40250),
    float2(-0.52882, -0.08139), float2(-0.83250, -0.12050), float2(0.70056, -0.68159)
};

struct AnchorPassOut {
    float4 Albedo   : SV_Target0;
    float4 Normal   : SV_Target1;
    float4 Material : SV_Target2;
    float2 Velocity : SV_Target3;
};
float2 OctWrapAnchorPass(float2 v) { return (1.0 - abs(v.yx)) * float2(v.x >= 0 ? 1 : -1, v.y >= 0 ? 1 : -1); }
float2 OctEncodeAnchorPass(float3 n) {
    n /= (abs(n.x) + abs(n.y) + abs(n.z));
    n.xy = n.z >= 0 ? n.xy : OctWrapAnchorPass(n.xy);
    return n.xy * 0.5 + 0.5;
}
AnchorPassOut MainAnchorPass(float4 pos : SV_Position, float3 nrm : NORMAL, float2 uv : TEXCOORD0, float4 curClip : TEXCOORD1, float4 prevClip : TEXCOORD2) {
    AnchorPassOut o;
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(1.0, 4.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 1.0, albedo.a);
    o.Normal = float4(OctEncodeAnchorPass(n), saturate(gRoughnessScale * 1.0), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.25, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
    return o;
}

