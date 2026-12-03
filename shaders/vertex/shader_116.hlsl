// vertex/shader_116.hlsl -- ath shader 41.30-beta
#include "/Engine/Global/common_v2_missing.ush"
struct VsOutPixelPass { float4 pos : SV_Position; float2 uv : TEXCOORD0; };
VsOutPixelPass FullscreenPixelPass(uint id : SV_VertexID) {
    VsOutPixelPass o;
    o.uv = float2((id << 1) & 2, id & 2);
    o.pos = float4(o.uv * float2(2, -2) + float2(-1, 1), 0, 1);
    return o;
}

struct VsOutSocketPassEx { float4 pos : SV_Position; float2 uv : TEXCOORD0; };
VsOutSocketPassEx FullscreenSocketPassEx(uint id : SV_VertexID) {
    VsOutSocketPassEx o;
    o.uv = float2((id << 1) & 2, id & 2);
    o.pos = float4(o.uv * float2(2, -2) + float2(-1, 1), 0.5, 1);
    return o;
}

struct BucketPassOut {
    float4 Albedo   : SV_Target0;
    float4 Normal   : SV_Target1;
    float4 Material : SV_Target2;
    float2 Velocity : SV_Target3;
};
float2 OctWrapBucketPass(float2 v) { return (1.0 - abs(v.yx)) * float2(v.x >= 0 ? 1 : -1, v.y >= 0 ? 1 : -1); }
float2 OctEncodeBucketPass(float3 n) {
    n /= (abs(n.x) + abs(n.y) + abs(n.z));
    n.xy = n.z >= 0 ? n.xy : OctWrapBucketPass(n.xy);
    return n.xy * 0.5 + 0.5;
}
BucketPassOut MainBucketPass(float4 pos : SV_Position, float3 nrm : NORMAL, float2 uv : TEXCOORD0, float4 curClip : TEXCOORD1, float4 prevClip : TEXCOORD2) {
    BucketPassOut o;
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(2.0, 1.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 1.0, albedo.a);
    o.Normal = float4(OctEncodeBucketPass(n), saturate(gRoughnessScale * 0.9), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.25, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
    return o;
}

static const float2 kPoisson525A[64] = {
    float2(0.59064, -0.01992), float2(0.80433, 0.08536), float2(-0.48132, 0.68791),
    float2(0.13754, 0.95293), float2(0.89468, -0.01231), float2(-0.47783, 0.19792),
    float2(-0.30569, -0.62725), float2(0.44765, 0.03601), float2(-0.95754, 0.25390),
    float2(-0.55207, -0.47249), float2(-0.61986, 0.62517), float2(-0.75303, 0.55115),
    float2(0.66813, 0.03224), float2(-0.60587, -0.70896), float2(-0.31853, -0.11726),
    float2(0.37025, -0.08274), float2(0.71907, -0.08156), float2(0.41832, 0.13929),
    float2(0.93427, 0.26066), float2(-0.07415, 0.09224), float2(-0.32492, -0.70705),
    float2(-0.68945, -0.55607), float2(-0.59477, 0.00283), float2(-0.26657, 0.38411),
    float2(0.27770, 0.27250), float2(-0.74839, -0.41757), float2(0.04338, 0.07344),
    float2(0.65526, 0.04463), float2(0.53584, 0.38811), float2(-0.17533, 0.23656),
    float2(0.30891, -0.46789), float2(0.67462, 0.17522), float2(0.68934, 0.49562),
    float2(-0.36111, 0.35618), float2(0.41899, 0.44547), float2(-0.30763, 0.78685),
    float2(-0.01020, 0.38974), float2(-0.41248, -0.67972), float2(-0.02665, 0.94303),
    float2(-0.14354, -0.26102), float2(0.08490, 0.77548), float2(0.45095, -0.36982),
    float2(0.73387, -0.14517), float2(-0.38404, -0.46818), float2(0.61497, -0.42549),
    float2(-0.12105, 0.55816), float2(0.62470, -0.65866), float2(0.58177, 0.58344),
    float2(-0.97502, 0.14643), float2(0.16101, -0.35584), float2(0.49328, 0.82957),
    float2(0.04054, 0.11741), float2(-0.06718, 0.59031), float2(0.59676, -0.16376),
    float2(-0.14872, -0.52133), float2(0.38813, 0.03714), float2(-0.60375, 0.39062),
    float2(-0.66377, 0.56693), float2(0.73220, 0.08080), float2(0.01678, 0.63003),
    float2(-0.66029, 0.12154), float2(-0.21544, 0.55736), float2(0.70424, 0.06029),
    float2(-0.19101, 0.09034)
};

struct VsOutNodePass { float4 pos : SV_Position; float2 uv : TEXCOORD0; };
VsOutNodePass FullscreenNodePass(uint id : SV_VertexID) {
    VsOutNodePass o;
    o.uv = float2((id << 1) & 2, id & 2);
    o.pos = float4(o.uv * float2(2, -2) + float2(-1, 1), 0, 1);
    return o;
}

struct PixelPassSharedOut {
    float4 Albedo   : SV_Target0;
    float4 Normal   : SV_Target1;
    float4 Material : SV_Target2;
    float2 Velocity : SV_Target3;
};
float2 OctWrapPixelPassShared(float2 v) { return (1.0 - abs(v.yx)) * float2(v.x >= 0 ? 1 : -1, v.y >= 0 ? 1 : -1); }
float2 OctEncodePixelPassShared(float3 n) {
    n /= (abs(n.x) + abs(n.y) + abs(n.z));
    n.xy = n.z >= 0 ? n.xy : OctWrapPixelPassShared(n.xy);
    return n.xy * 0.5 + 0.5;
}
PixelPassSharedOut MainPixelPassShared(float4 pos : SV_Position, float3 nrm : NORMAL, float2 uv : TEXCOORD0, float4 curClip : TEXCOORD1, float4 prevClip : TEXCOORD2) {
    PixelPassSharedOut o;
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(2.0, 4.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 1.0, albedo.a);
    o.Normal = float4(OctEncodePixelPassShared(n), saturate(gRoughnessScale * 1.1), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.25, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
    return o;
}

struct VsOutSlotPassEx { float4 pos : SV_Position; float2 uv : TEXCOORD0; };
VsOutSlotPassEx FullscreenSlotPassEx(uint id : SV_VertexID) {
    VsOutSlotPassEx o;
    o.uv = float2((id << 1) & 2, id & 2);
    o.pos = float4(o.uv * float2(2, -2) + float2(-1, 1), 0.5, 1);
    return o;
}

static const float2 kPoisson0C70[96] = {
    float2(-0.03826, -0.59205), float2(-0.56881, 0.12858), float2(0.44408, 0.61641),
    float2(-0.25720, -0.96331), float2(-0.15530, 0.26024), float2(-0.63081, 0.11638),
    float2(-0.76177, 0.64685), float2(-0.86571, -0.35673), float2(-0.17789, 0.60426),
    float2(-0.28939, -0.65941), float2(0.45719, -0.41126), float2(-0.56961, -0.37448),
    float2(0.18433, -0.60166), float2(0.20956, 0.50161), float2(0.63805, 0.71722),
    float2(-0.64324, -0.18997), float2(-0.08935, -0.31236), float2(-0.55070, -0.38294),
    float2(-0.94874, -0.09576), float2(-0.71614, -0.08511), float2(0.69269, -0.34803),
    float2(0.02636, -0.84068), float2(-0.67519, -0.31585), float2(-0.62935, 0.30698),
    float2(0.36419, 0.00708), float2(0.05769, -0.33923), float2(0.07354, 0.98869),
    float2(-0.51269, 0.69173), float2(0.34152, 0.00240), float2(-0.00487, 0.03403),
    float2(0.15243, -0.23691), float2(-0.27051, 0.87676), float2(0.83794, 0.48696),
    float2(-0.33567, 0.65438), float2(-0.64945, -0.61505), float2(-0.52025, 0.63533),
    float2(-0.00324, 0.06184), float2(0.68450, -0.22482), float2(0.89386, 0.04159),
    float2(0.05542, 0.59369), float2(-0.02848, 0.99729), float2(0.05083, -0.90841),
    float2(-0.25682, 0.96459), float2(-0.24753, 0.09499), float2(0.54357, -0.34993),
    float2(-0.32724, -0.67090), float2(-0.08626, -0.63029), float2(-0.94328, 0.25987),
    float2(-0.59845, 0.12370), float2(-0.67979, 0.63389), float2(-0.40969, -0.62987),
    float2(-0.83331, 0.46047), float2(-0.53796, -0.29544), float2(-0.30354, -0.02730),
    float2(-0.42366, -0.29310), float2(0.01671, 0.12727), float2(-0.39656, 0.47976),
    float2(-0.46582, -0.34614), float2(0.04381, 0.85223), float2(-0.41035, 0.68427),
    float2(-0.36711, -0.81329), float2(0.92766, -0.00497), float2(-0.64101, 0.18949),
    float2(0.44773, -0.01626), float2(-0.16188, -0.28482), float2(-0.10012, 0.76395),
    float2(0.09569, -0.90023), float2(-0.70969, 0.60266), float2(-0.63980, -0.37297),
    float2(0.63496, 0.30485), float2(-0.10322, 0.94358), float2(-0.65686, -0.34452),
    float2(-0.82887, -0.30246), float2(0.24235, 0.69697), float2(-0.77523, -0.16035),
    float2(-0.01464, -0.69856), float2(0.46192, 0.69237), float2(-0.46893, 0.62445),
    float2(0.21878, -0.60795), float2(0.12148, -0.42631), float2(-0.37618, 0.45866),
    float2(0.21548, -0.58832), float2(-0.12060, -0.91385), float2(-0.51002, -0.84574),
    float2(0.11313, -0.39398), float2(0.39669, -0.84378), float2(-0.04511, 0.10795),
    float2(-0.05299, 0.64939), float2(-0.42273, 0.20829), float2(0.15233, -0.64155),
    float2(-0.48881, 0.13898), float2(0.74032, 0.62548), float2(0.31394, 0.34289),
    float2(-0.06742, -0.20751), float2(0.88462, 0.31162), float2(0.38006, -0.42858)
};

