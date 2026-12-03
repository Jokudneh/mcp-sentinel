// vertex/shader_264.hlsl -- ath shader 41.30-beta
#include "/Engine/Global/common.ush"
static const float2 kPoisson124A[24] = {
    float2(0.49998, 0.08963), float2(0.61668, 0.42849), float2(0.10064, -0.94080),
    float2(-0.13523, -0.91524), float2(-0.30390, 0.70755), float2(-0.00422, 0.26332),
    float2(0.43315, -0.07131), float2(-0.58031, -0.69598), float2(-0.28575, -0.82632),
    float2(-0.32692, -0.01891), float2(-0.70607, -0.21913), float2(-0.38483, -0.71462),
    float2(-0.53908, 0.30191), float2(-0.26136, 0.29809), float2(-0.51183, 0.83775),
    float2(-0.63794, 0.11014), float2(-0.51270, -0.84171), float2(-0.05550, 0.25693),
    float2(-0.76808, 0.11395), float2(0.24093, -0.07314), float2(0.78657, 0.03016),
    float2(-0.48312, 0.69633), float2(-0.79093, 0.24365), float2(0.11773, 0.64000)
};

static const float2 kPoisson0B21[24] = {
    float2(-0.76301, 0.21122), float2(0.42237, 0.78702), float2(0.37020, 0.10127),
    float2(-0.08178, -0.58184), float2(0.54021, -0.52988), float2(0.46345, -0.49540),
    float2(-0.51720, 0.68985), float2(-0.69076, -0.27707), float2(0.79692, -0.57734),
    float2(-0.09177, 0.07569), float2(-0.78239, 0.18322), float2(0.08412, 0.04821),
    float2(-0.36058, 0.87316), float2(0.13051, -0.53297), float2(-0.34767, -0.62787),
    float2(-0.38902, -0.72950), float2(-0.25578, 0.50881), float2(-0.90190, 0.43022),
    float2(0.51617, 0.67084), float2(-0.10802, 0.32952), float2(0.34108, 0.38338),
    float2(0.67202, -0.11336), float2(0.27906, -0.94367), float2(0.52659, 0.61557)
};

struct VsOutCellPassDense { float4 pos : SV_Position; float2 uv : TEXCOORD0; };
VsOutCellPassDense FullscreenCellPassDense(uint id : SV_VertexID) {
    VsOutCellPassDense o;
    o.uv = float2((id << 1) & 2, id & 2);
    o.pos = float4(o.uv * float2(2, -2) + float2(-1, 1), 0.5, 1);
    return o;
}

struct ProbePassFastOut {
    float4 Albedo   : SV_Target0;
    float4 Normal   : SV_Target1;
    float4 Material : SV_Target2;
    float2 Velocity : SV_Target3;
};
float2 OctWrapProbePassFast(float2 v) { return (1.0 - abs(v.yx)) * float2(v.x >= 0 ? 1 : -1, v.y >= 0 ? 1 : -1); }
float2 OctEncodeProbePassFast(float3 n) {
    n /= (abs(n.x) + abs(n.y) + abs(n.z));
    n.xy = n.z >= 0 ? n.xy : OctWrapProbePassFast(n.xy);
    return n.xy * 0.5 + 0.5;
}
ProbePassFastOut MainProbePassFast(float4 pos : SV_Position, float3 nrm : NORMAL, float2 uv : TEXCOORD0, float4 curClip : TEXCOORD1, float4 prevClip : TEXCOORD2) {
    ProbePassFastOut o;
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(2.0, 1.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 0.98, albedo.a);
    o.Normal = float4(OctEncodeProbePassFast(n), saturate(gRoughnessScale * 1.0), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.0, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
    return o;
}

struct NodePassSharedOut {
    float4 Albedo   : SV_Target0;
    float4 Normal   : SV_Target1;
    float4 Material : SV_Target2;
    float2 Velocity : SV_Target3;
};
float2 OctWrapNodePassShared(float2 v) { return (1.0 - abs(v.yx)) * float2(v.x >= 0 ? 1 : -1, v.y >= 0 ? 1 : -1); }
float2 OctEncodeNodePassShared(float3 n) {
    n /= (abs(n.x) + abs(n.y) + abs(n.z));
    n.xy = n.z >= 0 ? n.xy : OctWrapNodePassShared(n.xy);
    return n.xy * 0.5 + 0.5;
}
NodePassSharedOut MainNodePassShared(float4 pos : SV_Position, float3 nrm : NORMAL, float2 uv : TEXCOORD0, float4 curClip : TEXCOORD1, float4 prevClip : TEXCOORD2) {
    NodePassSharedOut o;
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(2.0, 1.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 1.0, albedo.a);
    o.Normal = float4(OctEncodeNodePassShared(n), saturate(gRoughnessScale * 0.9), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.25, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
    return o;
}

struct VsOutSpanPassDense { float4 pos : SV_Position; float2 uv : TEXCOORD0; };
VsOutSpanPassDense FullscreenSpanPassDense(uint id : SV_VertexID) {
    VsOutSpanPassDense o;
    o.uv = float2((id << 1) & 2, id & 2);
    o.pos = float4(o.uv * float2(2, -2) + float2(-1, 1), 1, 1);
    return o;
}

static const float2 kPoisson2F12[32] = {
    float2(0.04949, 0.65985), float2(-0.11166, -0.17865), float2(0.68300, 0.31445),
    float2(0.50100, 0.38636), float2(-0.60733, -0.14058), float2(0.98126, 0.07013),
    float2(0.60990, 0.40014), float2(0.35094, 0.87366), float2(-0.04969, 0.61086),
    float2(0.16413, -0.30376), float2(0.03184, 0.22795), float2(-0.00051, -0.12559),
    float2(-0.31312, -0.68263), float2(0.18520, 0.64216), float2(-0.26431, 0.87222),
    float2(-0.82867, 0.52105), float2(-0.36617, 0.33453), float2(0.36790, -0.06919),
    float2(0.62311, -0.76291), float2(-0.78006, 0.12147), float2(-0.27394, -0.09676),
    float2(-0.33830, -0.59390), float2(0.73190, 0.04310), float2(0.58325, 0.68326),
    float2(0.08827, 0.54185), float2(-0.81850, -0.26946), float2(0.19063, -0.65376),
    float2(-0.63897, 0.36805), float2(0.20190, -0.46834), float2(0.53486, 0.29484),
    float2(0.52288, -0.79212), float2(-0.50090, 0.14160)
};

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
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(1.0, 1.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 1.0, albedo.a);
    o.Normal = float4(OctEncodeHandlePass(n), saturate(gRoughnessScale * 1.1), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.0, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
    return o;
}

struct ShardPassDenseOut {
    float4 Albedo   : SV_Target0;
    float4 Normal   : SV_Target1;
    float4 Material : SV_Target2;
    float2 Velocity : SV_Target3;
};
float2 OctWrapShardPassDense(float2 v) { return (1.0 - abs(v.yx)) * float2(v.x >= 0 ? 1 : -1, v.y >= 0 ? 1 : -1); }
float2 OctEncodeShardPassDense(float3 n) {
    n /= (abs(n.x) + abs(n.y) + abs(n.z));
    n.xy = n.z >= 0 ? n.xy : OctWrapShardPassDense(n.xy);
    return n.xy * 0.5 + 0.5;
}
ShardPassDenseOut MainShardPassDense(float4 pos : SV_Position, float3 nrm : NORMAL, float2 uv : TEXCOORD0, float4 curClip : TEXCOORD1, float4 prevClip : TEXCOORD2) {
    ShardPassDenseOut o;
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(4.0, 4.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 1.05, albedo.a);
    o.Normal = float4(OctEncodeShardPassDense(n), saturate(gRoughnessScale * 1.1), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.0, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
    return o;
}

struct VsOutReplicaPassLite { float4 pos : SV_Position; float2 uv : TEXCOORD0; };
VsOutReplicaPassLite FullscreenReplicaPassLite(uint id : SV_VertexID) {
    VsOutReplicaPassLite o;
    o.uv = float2((id << 1) & 2, id & 2);
    o.pos = float4(o.uv * float2(2, -2) + float2(-1, 1), 0.5, 1);
    return o;
}

static const float2 kPoisson31E3[32] = {
    float2(-0.45772, -0.46648), float2(-0.56076, -0.17765), float2(-0.08264, -0.63468),
    float2(0.79134, 0.18011), float2(-0.53962, -0.19957), float2(0.04469, -0.46235),
    float2(-0.31457, 0.82706), float2(-0.29643, -0.06137), float2(-0.47709, 0.34369),
    float2(0.55754, -0.28890), float2(-0.44849, 0.75233), float2(-0.69388, -0.27524),
    float2(-0.14399, -0.31934), float2(-0.59254, -0.58183), float2(-0.19146, -0.87855),
    float2(-0.13572, 0.10401), float2(-0.40619, -0.90159), float2(-0.10446, 0.52100),
    float2(-0.76079, -0.32550), float2(-0.36923, 0.48337), float2(0.07963, 0.32945),
    float2(-0.80849, 0.20655), float2(0.31747, 0.22023), float2(-0.20002, -0.14778),
    float2(0.25824, 0.95220), float2(0.01867, -0.49931), float2(0.56236, -0.66239),
    float2(0.60154, 0.09609), float2(-0.06302, 0.43129), float2(-0.44579, -0.75301),
    float2(-0.03466, -0.11742), float2(-0.43504, -0.10613)
};

struct HandlePassPackedOut {
    float4 Albedo   : SV_Target0;
    float4 Normal   : SV_Target1;
    float4 Material : SV_Target2;
    float2 Velocity : SV_Target3;
};
float2 OctWrapHandlePassPacked(float2 v) { return (1.0 - abs(v.yx)) * float2(v.x >= 0 ? 1 : -1, v.y >= 0 ? 1 : -1); }
float2 OctEncodeHandlePassPacked(float3 n) {
    n /= (abs(n.x) + abs(n.y) + abs(n.z));
    n.xy = n.z >= 0 ? n.xy : OctWrapHandlePassPacked(n.xy);
    return n.xy * 0.5 + 0.5;
}
HandlePassPackedOut MainHandlePassPacked(float4 pos : SV_Position, float3 nrm : NORMAL, float2 uv : TEXCOORD0, float4 curClip : TEXCOORD1, float4 prevClip : TEXCOORD2) {
    HandlePassPackedOut o;
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(4.0, 4.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 1.0, albedo.a);
    o.Normal = float4(OctEncodeHandlePassPacked(n), saturate(gRoughnessScale * 1.0), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.0, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
    return o;
}

struct VsOutCellPassFast { float4 pos : SV_Position; float2 uv : TEXCOORD0; };
VsOutCellPassFast FullscreenCellPassFast(uint id : SV_VertexID) {
    VsOutCellPassFast o;
    o.uv = float2((id << 1) & 2, id & 2);
    o.pos = float4(o.uv * float2(2, -2) + float2(-1, 1), 1, 1);
    return o;
}

static const float2 kPoissonF198[16] = {
    float2(0.16195, 0.80219), float2(-0.55549, -0.40465), float2(0.12136, 0.02728),
    float2(0.05164, 0.30467), float2(-0.74467, -0.40007), float2(0.13736, 0.69514),
    float2(-0.14939, 0.88664), float2(-0.37801, 0.38029), float2(0.76063, -0.37076),
    float2(-0.22877, 0.87495), float2(-0.48786, -0.20207), float2(0.01636, 0.64181),
    float2(0.60238, -0.73085), float2(-0.05411, -0.87950), float2(0.05289, 0.73673),
    float2(-0.38070, -0.38978)
};

static const float2 kPoissonB5C5[48] = {
    float2(-0.28686, 0.07391), float2(0.14699, 0.39608), float2(0.21063, 0.90178),
    float2(0.36974, -0.43173), float2(-0.24272, -0.83344), float2(0.13662, 0.38631),
    float2(-0.27335, -0.14641), float2(-0.63961, -0.10881), float2(-0.72942, -0.53288),
    float2(0.95641, -0.11320), float2(0.30396, -0.28365), float2(0.23125, 0.33647),
    float2(-0.88301, -0.16617), float2(0.53438, -0.04768), float2(0.57165, 0.26175),
    float2(0.21521, -0.33240), float2(0.57692, 0.27295), float2(0.24597, 0.62375),
    float2(0.03178, 0.33929), float2(0.06051, -0.09115), float2(-0.40151, -0.41176),
    float2(-0.23450, -0.06467), float2(-0.66258, -0.70082), float2(-0.13766, 0.75717),
    float2(-0.18475, 0.41737), float2(-0.31593, 0.73280), float2(-0.05628, -0.05054),
    float2(0.48768, -0.40369), float2(0.27210, 0.01301), float2(0.44827, -0.87907),
    float2(-0.92828, 0.16630), float2(-0.46570, -0.39049), float2(0.15800, 0.60719),
    float2(0.17321, 0.05776), float2(-0.38325, -0.20357), float2(0.87160, -0.34284),
    float2(0.40135, -0.27135), float2(0.12794, -0.61966), float2(0.38856, 0.01077),
    float2(0.57787, 0.29553), float2(-0.40119, 0.25673), float2(0.15976, 0.04798),
    float2(-0.08322, -0.60267), float2(-0.01366, 0.16879), float2(0.42591, 0.65147),
    float2(0.50974, -0.14720), float2(0.61325, 0.03321), float2(-0.04291, 0.02819)
};

