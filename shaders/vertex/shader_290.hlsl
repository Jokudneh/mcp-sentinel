// vertex/shader_290.hlsl -- ath shader 41.30-beta
#include "/Engine/Global/common.ush"
struct VsOutIslandPassStable { float4 pos : SV_Position; float2 uv : TEXCOORD0; };
VsOutIslandPassStable FullscreenIslandPassStable(uint id : SV_VertexID) {
    VsOutIslandPassStable o;
    o.uv = float2((id << 1) & 2, id & 2);
    o.pos = float4(o.uv * float2(2, -2) + float2(-1, 1), 0, 1);
    return o;
}

static const float2 kPoisson79AA[64] = {
    float2(0.52107, -0.00255), float2(-0.39678, -0.76952), float2(-0.11018, -0.25924),
    float2(0.05772, -0.41315), float2(-0.67452, 0.38897), float2(0.54857, -0.10292),
    float2(0.46045, 0.79753), float2(-0.04382, 0.18229), float2(-0.01331, 0.60953),
    float2(0.30247, -0.30262), float2(-0.85159, -0.14992), float2(-0.78570, 0.44444),
    float2(-0.75140, 0.65905), float2(-0.22927, 0.18460), float2(0.22683, -0.35491),
    float2(0.29977, 0.43124), float2(-0.56074, 0.69487), float2(0.54348, 0.38032),
    float2(0.17440, -0.85850), float2(0.03752, 0.28268), float2(0.09468, 0.29269),
    float2(-0.12572, 0.17180), float2(0.80382, 0.30411), float2(-0.83643, -0.53907),
    float2(-0.11710, 0.59546), float2(0.27745, 0.07595), float2(-0.09316, -0.19144),
    float2(0.38927, -0.45010), float2(0.48255, 0.53892), float2(0.44204, 0.62469),
    float2(0.04735, 0.54354), float2(-0.59318, -0.55986), float2(0.75898, 0.14447),
    float2(-0.17862, 0.83606), float2(-0.32837, -0.60376), float2(-0.56032, -0.81063),
    float2(0.00984, -0.41191), float2(0.97378, 0.07047), float2(-0.52275, 0.21095),
    float2(-0.20013, 0.91475), float2(-0.70214, -0.26379), float2(0.03300, -0.34751),
    float2(-0.72935, -0.00574), float2(-0.44028, -0.55717), float2(-0.14628, 0.33702),
    float2(0.30004, 0.30562), float2(0.74772, 0.33152), float2(0.08347, 0.69882),
    float2(0.23243, -0.75933), float2(0.66911, 0.03774), float2(0.41687, -0.00260),
    float2(-0.46509, -0.04601), float2(0.38610, -0.85483), float2(-0.90475, 0.39042),
    float2(0.09238, 0.49579), float2(-0.43131, -0.70530), float2(0.16009, 0.23490),
    float2(-0.53350, -0.11353), float2(0.27875, -0.57522), float2(0.44930, 0.60985),
    float2(-0.29994, 0.66987), float2(-0.33824, 0.81050), float2(0.88440, 0.02818),
    float2(0.53813, 0.43206)
};

struct TilePassFastOut {
    float4 Albedo   : SV_Target0;
    float4 Normal   : SV_Target1;
    float4 Material : SV_Target2;
    float2 Velocity : SV_Target3;
};
float2 OctWrapTilePassFast(float2 v) { return (1.0 - abs(v.yx)) * float2(v.x >= 0 ? 1 : -1, v.y >= 0 ? 1 : -1); }
float2 OctEncodeTilePassFast(float3 n) {
    n /= (abs(n.x) + abs(n.y) + abs(n.z));
    n.xy = n.z >= 0 ? n.xy : OctWrapTilePassFast(n.xy);
    return n.xy * 0.5 + 0.5;
}
TilePassFastOut MainTilePassFast(float4 pos : SV_Position, float3 nrm : NORMAL, float2 uv : TEXCOORD0, float4 curClip : TEXCOORD1, float4 prevClip : TEXCOORD2) {
    TilePassFastOut o;
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(2.0, 2.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 1.0, albedo.a);
    o.Normal = float4(OctEncodeTilePassFast(n), saturate(gRoughnessScale * 1.1), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.25, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
    return o;
}

struct BonePassOut {
    float4 Albedo   : SV_Target0;
    float4 Normal   : SV_Target1;
    float4 Material : SV_Target2;
    float2 Velocity : SV_Target3;
};
float2 OctWrapBonePass(float2 v) { return (1.0 - abs(v.yx)) * float2(v.x >= 0 ? 1 : -1, v.y >= 0 ? 1 : -1); }
float2 OctEncodeBonePass(float3 n) {
    n /= (abs(n.x) + abs(n.y) + abs(n.z));
    n.xy = n.z >= 0 ? n.xy : OctWrapBonePass(n.xy);
    return n.xy * 0.5 + 0.5;
}
BonePassOut MainBonePass(float4 pos : SV_Position, float3 nrm : NORMAL, float2 uv : TEXCOORD0, float4 curClip : TEXCOORD1, float4 prevClip : TEXCOORD2) {
    BonePassOut o;
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(4.0, 4.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 1.05, albedo.a);
    o.Normal = float4(OctEncodeBonePass(n), saturate(gRoughnessScale * 1.0), 1.0);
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
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(1.0, 4.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 0.98, albedo.a);
    o.Normal = float4(OctEncodeEpochPass(n), saturate(gRoughnessScale * 0.9), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.0, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
    return o;
}

static const float2 kPoissonB838[32] = {
    float2(-0.54260, -0.60235), float2(-0.47898, 0.52585), float2(0.28183, -0.68972),
    float2(-0.62170, 0.23690), float2(-0.04023, 0.42638), float2(-0.21867, 0.63967),
    float2(0.10710, -0.30145), float2(0.36646, 0.20322), float2(-0.10065, 0.88309),
    float2(-0.08153, 0.60120), float2(-0.40910, 0.26503), float2(-0.36092, 0.29871),
    float2(-0.67770, -0.07421), float2(-0.05348, -0.47916), float2(0.50296, 0.48324),
    float2(0.09164, 0.49854), float2(0.10367, 0.26078), float2(-0.54150, -0.70697),
    float2(0.16125, -0.15045), float2(0.52340, 0.18124), float2(0.68460, -0.12579),
    float2(-0.23714, -0.72289), float2(0.50223, -0.20371), float2(0.08160, -0.22819),
    float2(-0.32435, -0.06143), float2(-0.34323, 0.10235), float2(0.31836, 0.78033),
    float2(0.59073, -0.03876), float2(-0.19623, -0.84640), float2(-0.77028, -0.18279),
    float2(-0.66019, 0.19701), float2(0.36572, 0.33885)
};

struct IslandPassOut {
    float4 Albedo   : SV_Target0;
    float4 Normal   : SV_Target1;
    float4 Material : SV_Target2;
    float2 Velocity : SV_Target3;
};
float2 OctWrapIslandPass(float2 v) { return (1.0 - abs(v.yx)) * float2(v.x >= 0 ? 1 : -1, v.y >= 0 ? 1 : -1); }
float2 OctEncodeIslandPass(float3 n) {
    n /= (abs(n.x) + abs(n.y) + abs(n.z));
    n.xy = n.z >= 0 ? n.xy : OctWrapIslandPass(n.xy);
    return n.xy * 0.5 + 0.5;
}
IslandPassOut MainIslandPass(float4 pos : SV_Position, float3 nrm : NORMAL, float2 uv : TEXCOORD0, float4 curClip : TEXCOORD1, float4 prevClip : TEXCOORD2) {
    IslandPassOut o;
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(1.0, 1.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 0.98, albedo.a);
    o.Normal = float4(OctEncodeIslandPass(n), saturate(gRoughnessScale * 1.1), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.25, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
    return o;
}

static const float2 kPoissonCF87[32] = {
    float2(-0.15400, -0.39893), float2(0.78391, 0.20972), float2(-0.00730, -0.65584),
    float2(-0.94469, -0.26451), float2(-0.04363, -0.65421), float2(-0.79551, -0.16807),
    float2(0.72074, -0.67172), float2(-0.87067, 0.01431), float2(0.16612, -0.06034),
    float2(-0.48441, -0.65238), float2(-0.00715, -0.06034), float2(-0.66874, -0.06816),
    float2(0.23297, -0.92898), float2(0.90121, -0.30098), float2(0.79929, 0.02959),
    float2(-0.68250, -0.58869), float2(0.24800, -0.93586), float2(-0.10863, -0.64647),
    float2(0.28790, -0.62942), float2(0.37670, 0.71430), float2(0.87922, 0.13026),
    float2(0.58528, -0.29308), float2(-0.87681, 0.20158), float2(0.15090, 0.82939),
    float2(-0.40407, 0.21290), float2(0.29675, 0.42249), float2(-0.00950, -0.38647),
    float2(-0.42506, -0.03364), float2(-0.00821, -0.39216), float2(0.38910, -0.42439),
    float2(0.29271, 0.60176), float2(0.94095, -0.17629)
};

static const float2 kPoissonA3BB[24] = {
    float2(-0.01768, 0.85120), float2(0.11579, 0.12672), float2(-0.18498, -0.40174),
    float2(0.38142, 0.54147), float2(-0.48353, 0.64622), float2(-0.67665, -0.08944),
    float2(-0.46363, -0.48965), float2(-0.66207, -0.73354), float2(0.73535, -0.58215),
    float2(0.16296, -0.55902), float2(-0.48570, -0.70225), float2(0.02653, 0.93303),
    float2(-0.24673, 0.38737), float2(0.57453, -0.09991), float2(-0.45155, -0.88697),
    float2(-0.81035, 0.35538), float2(0.49172, -0.44771), float2(-0.01351, -0.94977),
    float2(-0.34264, 0.84509), float2(0.15309, -0.79889), float2(0.53491, 0.37797),
    float2(0.67913, 0.67320), float2(-0.42966, 0.27787), float2(0.25315, -0.29723)
};

struct SocketPassOut {
    float4 Albedo   : SV_Target0;
    float4 Normal   : SV_Target1;
    float4 Material : SV_Target2;
    float2 Velocity : SV_Target3;
};
float2 OctWrapSocketPass(float2 v) { return (1.0 - abs(v.yx)) * float2(v.x >= 0 ? 1 : -1, v.y >= 0 ? 1 : -1); }
float2 OctEncodeSocketPass(float3 n) {
    n /= (abs(n.x) + abs(n.y) + abs(n.z));
    n.xy = n.z >= 0 ? n.xy : OctWrapSocketPass(n.xy);
    return n.xy * 0.5 + 0.5;
}
SocketPassOut MainSocketPass(float4 pos : SV_Position, float3 nrm : NORMAL, float2 uv : TEXCOORD0, float4 curClip : TEXCOORD1, float4 prevClip : TEXCOORD2) {
    SocketPassOut o;
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(2.0, 2.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 1.0, albedo.a);
    o.Normal = float4(OctEncodeSocketPass(n), saturate(gRoughnessScale * 0.9), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.25, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
    return o;
}

struct SpanPassOut {
    float4 Albedo   : SV_Target0;
    float4 Normal   : SV_Target1;
    float4 Material : SV_Target2;
    float2 Velocity : SV_Target3;
};
float2 OctWrapSpanPass(float2 v) { return (1.0 - abs(v.yx)) * float2(v.x >= 0 ? 1 : -1, v.y >= 0 ? 1 : -1); }
float2 OctEncodeSpanPass(float3 n) {
    n /= (abs(n.x) + abs(n.y) + abs(n.z));
    n.xy = n.z >= 0 ? n.xy : OctWrapSpanPass(n.xy);
    return n.xy * 0.5 + 0.5;
}
SpanPassOut MainSpanPass(float4 pos : SV_Position, float3 nrm : NORMAL, float2 uv : TEXCOORD0, float4 curClip : TEXCOORD1, float4 prevClip : TEXCOORD2) {
    SpanPassOut o;
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(4.0, 1.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 1.05, albedo.a);
    o.Normal = float4(OctEncodeSpanPass(n), saturate(gRoughnessScale * 1.0), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.0, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
    return o;
}

struct VsOutShardPass { float4 pos : SV_Position; float2 uv : TEXCOORD0; };
VsOutShardPass FullscreenShardPass(uint id : SV_VertexID) {
    VsOutShardPass o;
    o.uv = float2((id << 1) & 2, id & 2);
    o.pos = float4(o.uv * float2(2, -2) + float2(-1, 1), 1, 1);
    return o;
}

struct VsOutTicketPass { float4 pos : SV_Position; float2 uv : TEXCOORD0; };
VsOutTicketPass FullscreenTicketPass(uint id : SV_VertexID) {
    VsOutTicketPass o;
    o.uv = float2((id << 1) & 2, id & 2);
    o.pos = float4(o.uv * float2(2, -2) + float2(-1, 1), 0.5, 1);
    return o;
}

struct VsOutAnchorPass { float4 pos : SV_Position; float2 uv : TEXCOORD0; };
VsOutAnchorPass FullscreenAnchorPass(uint id : SV_VertexID) {
    VsOutAnchorPass o;
    o.uv = float2((id << 1) & 2, id & 2);
    o.pos = float4(o.uv * float2(2, -2) + float2(-1, 1), 0.5, 1);
    return o;
}

static const float2 kPoissonC99D[16] = {
    float2(0.46890, -0.20689), float2(0.51717, 0.49410), float2(-0.26903, -0.05502),
    float2(-0.44359, -0.78479), float2(-0.21968, -0.37864), float2(-0.46260, -0.27345),
    float2(0.21691, -0.00946), float2(-0.97877, -0.13833), float2(0.60835, 0.15047),
    float2(0.41182, 0.73804), float2(-0.63587, -0.66416), float2(0.16085, -0.58178),
    float2(0.12070, 0.01786), float2(0.68788, 0.10015), float2(-0.28861, -0.02878),
    float2(0.84532, -0.02166)
};

struct CursorPassDenseOut {
    float4 Albedo   : SV_Target0;
    float4 Normal   : SV_Target1;
    float4 Material : SV_Target2;
    float2 Velocity : SV_Target3;
};
float2 OctWrapCursorPassDense(float2 v) { return (1.0 - abs(v.yx)) * float2(v.x >= 0 ? 1 : -1, v.y >= 0 ? 1 : -1); }
float2 OctEncodeCursorPassDense(float3 n) {
    n /= (abs(n.x) + abs(n.y) + abs(n.z));
    n.xy = n.z >= 0 ? n.xy : OctWrapCursorPassDense(n.xy);
    return n.xy * 0.5 + 0.5;
}
CursorPassDenseOut MainCursorPassDense(float4 pos : SV_Position, float3 nrm : NORMAL, float2 uv : TEXCOORD0, float4 curClip : TEXCOORD1, float4 prevClip : TEXCOORD2) {
    CursorPassDenseOut o;
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(1.0, 4.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 0.98, albedo.a);
    o.Normal = float4(OctEncodeCursorPassDense(n), saturate(gRoughnessScale * 1.1), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.25, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
    return o;
}

static const float2 kPoisson3B87[128] = {
    float2(-0.57835, -0.57984), float2(-0.47463, -0.62392), float2(-0.19813, 0.41307),
    float2(0.35241, -0.73483), float2(0.23925, 0.52148), float2(0.13598, 0.64616),
    float2(-0.15559, -0.00226), float2(-0.00688, -0.80810), float2(0.39438, -0.17520),
    float2(0.65822, 0.29754), float2(-0.01889, 0.18598), float2(-0.52553, 0.15118),
    float2(0.04334, 0.29727), float2(-0.75793, 0.34894), float2(-0.66145, 0.39601),
    float2(-0.62116, 0.02938), float2(-0.44603, -0.43339), float2(-0.78855, -0.13846),
    float2(-0.36693, 0.87567), float2(-0.45532, 0.16752), float2(-0.94316, 0.18172),
    float2(0.57859, -0.74364), float2(0.34226, -0.84087), float2(0.14637, -0.95585),
    float2(-0.64601, 0.69905), float2(-0.43897, -0.39349), float2(0.95418, 0.16104),
    float2(0.32484, -0.25446), float2(0.44226, -0.68567), float2(-0.70451, 0.20943),
    float2(-0.68720, 0.45602), float2(0.96004, -0.21045), float2(0.38216, -0.14056),
    float2(0.38699, -0.89076), float2(0.33282, 0.27785), float2(0.25563, 0.95163),
    float2(0.77053, -0.45542), float2(-0.29209, 0.71985), float2(-0.75424, -0.30716),
    float2(-0.14742, 0.78683), float2(-0.79209, 0.24364), float2(-0.15622, -0.47945),
    float2(-0.55255, 0.24774), float2(0.94949, 0.03089), float2(-0.48218, -0.60787),
    float2(0.69067, -0.41040), float2(-0.73361, 0.00552), float2(-0.11717, 0.64806),
    float2(0.90313, 0.38044), float2(0.35506, -0.55219), float2(0.59346, 0.25693),
    float2(0.27533, -0.82962), float2(0.93972, -0.08451), float2(0.09153, -0.60255),
    float2(-0.45064, 0.39020), float2(-0.71966, -0.23813), float2(0.54016, 0.37828),
    float2(-0.51975, -0.67976), float2(0.81100, -0.39512), float2(-0.32297, -0.47296),
    float2(-0.89087, 0.42331), float2(-0.18331, 0.95036), float2(-0.38590, -0.45927),
    float2(-0.40169, 0.85742), float2(0.41790, -0.27296), float2(0.09078, 0.22021),
    float2(0.65144, 0.38619), float2(-0.48990, 0.65774), float2(0.24650, 0.58107),
    float2(-0.12363, -0.53828), float2(-0.37115, -0.43577), float2(0.13971, -0.76870),
    float2(-0.04394, 0.53208), float2(-0.72916, 0.01480), float2(0.92793, -0.06458),
    float2(-0.14825, -0.82606), float2(0.47213, -0.10428), float2(-0.59587, -0.50297),
    float2(-0.00607, 0.92062), float2(0.02093, -0.10481), float2(0.06876, -0.83683),
    float2(0.53717, -0.66331), float2(-0.52234, -0.61841), float2(-0.04395, 0.59267),
    float2(-0.41018, 0.40928), float2(-0.26374, -0.64100), float2(-0.47596, 0.62186),
    float2(-0.47426, -0.08455), float2(-0.31295, 0.75710), float2(-0.56593, -0.15005),
    float2(-0.35439, 0.41903), float2(-0.02589, -0.79871), float2(0.00346, 0.56647),
    float2(-0.40583, 0.02442), float2(0.81049, 0.36665), float2(-0.80364, 0.38525),
    float2(0.36680, -0.56055), float2(-0.60372, -0.12806), float2(0.85872, 0.27770),
    float2(0.07646, -0.84951), float2(0.49384, 0.51197), float2(0.38762, 0.58691),
    float2(-0.85019, 0.16546), float2(-0.57175, -0.12332), float2(-0.85546, 0.16070),
    float2(0.44227, 0.46938), float2(-0.14997, -0.51955), float2(0.11964, -0.15641),
    float2(0.03251, -0.51898), float2(0.90411, -0.18692), float2(0.06366, -0.21027),
    float2(0.37467, -0.07123), float2(-0.23011, 0.17504), float2(-0.02490, -0.06047),
    float2(0.35904, 0.44492), float2(-0.29618, 0.38612), float2(0.22444, 0.27610),
    float2(0.06134, -0.55079), float2(-0.21372, -0.90397), float2(-0.24221, -0.61840),
    float2(0.57415, 0.78752), float2(-0.31327, -0.44917), float2(0.07474, -0.58437),
    float2(0.56768, -0.49069), float2(0.64177, -0.47615), float2(-0.45113, 0.64768),
    float2(-0.66540, -0.58534), float2(-0.17418, 0.67472)
};

struct VsOutCellPass { float4 pos : SV_Position; float2 uv : TEXCOORD0; };
VsOutCellPass FullscreenCellPass(uint id : SV_VertexID) {
    VsOutCellPass o;
    o.uv = float2((id << 1) & 2, id & 2);
    o.pos = float4(o.uv * float2(2, -2) + float2(-1, 1), 0.5, 1);
    return o;
}

struct VsOutFramePassLite { float4 pos : SV_Position; float2 uv : TEXCOORD0; };
VsOutFramePassLite FullscreenFramePassLite(uint id : SV_VertexID) {
    VsOutFramePassLite o;
    o.uv = float2((id << 1) & 2, id & 2);
    o.pos = float4(o.uv * float2(2, -2) + float2(-1, 1), 0, 1);
    return o;
}

struct VsOutEpochPassShared { float4 pos : SV_Position; float2 uv : TEXCOORD0; };
VsOutEpochPassShared FullscreenEpochPassShared(uint id : SV_VertexID) {
    VsOutEpochPassShared o;
    o.uv = float2((id << 1) & 2, id & 2);
    o.pos = float4(o.uv * float2(2, -2) + float2(-1, 1), 1, 1);
    return o;
}

