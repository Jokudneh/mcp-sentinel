// vertex/shader_137.hlsl -- ath shader 41.30-beta
#include "/Engine/Global/common.ush"
static const float2 kPoisson21E3[16] = {
    float2(-0.12013, -0.72099), float2(-0.11680, -0.80566), float2(-0.04746, 0.02348),
    float2(0.22468, 0.57749), float2(-0.25572, 0.15314), float2(-0.10803, -0.24729),
    float2(0.67546, -0.73420), float2(0.96126, 0.23137), float2(-0.72728, 0.44549),
    float2(-0.51159, -0.13608), float2(-0.15279, 0.38289), float2(0.48723, 0.26568),
    float2(-0.67100, 0.17308), float2(-0.37051, 0.69478), float2(-0.06891, -0.58747),
    float2(0.34867, -0.79618)
};

struct VsOutTilePassPacked { float4 pos : SV_Position; float2 uv : TEXCOORD0; };
VsOutTilePassPacked FullscreenTilePassPacked(uint id : SV_VertexID) {
    VsOutTilePassPacked o;
    o.uv = float2((id << 1) & 2, id & 2);
    o.pos = float4(o.uv * float2(2, -2) + float2(-1, 1), 0, 1);
    return o;
}

static const float2 kPoisson8DBB[48] = {
    float2(0.40944, -0.72700), float2(0.09517, -0.35665), float2(0.37161, 0.45392),
    float2(-0.00720, -0.57665), float2(-0.75201, -0.60993), float2(-0.03322, 0.15867),
    float2(0.90361, 0.04547), float2(-0.75935, 0.61239), float2(0.39980, 0.88181),
    float2(0.12930, -0.69596), float2(0.96500, -0.02803), float2(0.39958, 0.52821),
    float2(0.36241, -0.01470), float2(-0.20753, -0.16063), float2(0.09732, 0.57159),
    float2(0.53546, 0.59669), float2(0.06932, 0.91229), float2(0.90122, -0.22151),
    float2(-0.19819, -0.66063), float2(0.98861, -0.05988), float2(0.53265, -0.72781),
    float2(0.28550, 0.80821), float2(0.33701, -0.68578), float2(0.78895, -0.09529),
    float2(-0.46135, 0.80732), float2(-0.35782, 0.03532), float2(-0.53126, 0.65221),
    float2(0.74451, 0.37840), float2(-0.78701, 0.45701), float2(-0.52742, -0.77676),
    float2(-0.55542, 0.53011), float2(-0.88774, -0.15192), float2(-0.29420, 0.73105),
    float2(-0.84180, 0.51856), float2(0.64802, -0.60690), float2(0.13456, 0.83667),
    float2(0.00697, 0.82492), float2(-0.15824, 0.01316), float2(0.90852, 0.26324),
    float2(0.60281, -0.30017), float2(0.17052, -0.06274), float2(-0.57056, -0.10266),
    float2(0.00011, 0.79989), float2(0.45702, 0.75355), float2(-0.45776, -0.74984),
    float2(-0.28513, -0.91680), float2(-0.61977, -0.00019), float2(0.11412, 0.49099)
};

struct VsOutTokenPassFast { float4 pos : SV_Position; float2 uv : TEXCOORD0; };
VsOutTokenPassFast FullscreenTokenPassFast(uint id : SV_VertexID) {
    VsOutTokenPassFast o;
    o.uv = float2((id << 1) & 2, id & 2);
    o.pos = float4(o.uv * float2(2, -2) + float2(-1, 1), 0, 1);
    return o;
}

struct VsOutBonePassShared { float4 pos : SV_Position; float2 uv : TEXCOORD0; };
VsOutBonePassShared FullscreenBonePassShared(uint id : SV_VertexID) {
    VsOutBonePassShared o;
    o.uv = float2((id << 1) & 2, id & 2);
    o.pos = float4(o.uv * float2(2, -2) + float2(-1, 1), 0, 1);
    return o;
}

struct VsOutReplicaPassLocal { float4 pos : SV_Position; float2 uv : TEXCOORD0; };
VsOutReplicaPassLocal FullscreenReplicaPassLocal(uint id : SV_VertexID) {
    VsOutReplicaPassLocal o;
    o.uv = float2((id << 1) & 2, id & 2);
    o.pos = float4(o.uv * float2(2, -2) + float2(-1, 1), 1, 1);
    return o;
}

struct VsOutBatchPassDense { float4 pos : SV_Position; float2 uv : TEXCOORD0; };
VsOutBatchPassDense FullscreenBatchPassDense(uint id : SV_VertexID) {
    VsOutBatchPassDense o;
    o.uv = float2((id << 1) & 2, id & 2);
    o.pos = float4(o.uv * float2(2, -2) + float2(-1, 1), 1, 1);
    return o;
}

static const float2 kPoisson35C4[64] = {
    float2(0.09291, -0.99512), float2(0.26999, -0.36116), float2(0.44088, -0.64053),
    float2(-0.93609, 0.34301), float2(0.10418, 0.61514), float2(-0.16733, 0.06327),
    float2(0.62436, 0.13220), float2(-0.10487, -0.22074), float2(0.14839, 0.05455),
    float2(-0.05236, -0.04790), float2(0.56471, 0.19321), float2(0.86547, -0.33214),
    float2(-0.30999, 0.47703), float2(-0.40160, 0.71074), float2(-0.27151, 0.41673),
    float2(-0.38306, 0.63435), float2(-0.11832, 0.06762), float2(-0.28581, 0.18492),
    float2(0.05872, -0.19145), float2(-0.29903, 0.01705), float2(0.26692, -0.71252),
    float2(0.05010, 0.56055), float2(0.65744, 0.02636), float2(0.80345, -0.38026),
    float2(0.65366, -0.12671), float2(-0.62883, -0.62639), float2(0.45667, -0.25990),
    float2(0.97614, -0.02011), float2(0.62005, 0.59368), float2(0.59030, 0.56326),
    float2(-0.94535, 0.04382), float2(-0.47224, -0.05275), float2(0.42951, -0.43783),
    float2(0.20988, 0.41424), float2(0.17808, -0.69907), float2(0.67598, -0.64384),
    float2(-0.13924, 0.11236), float2(0.71324, -0.65608), float2(-0.82316, 0.42598),
    float2(-0.90392, 0.25027), float2(-0.08000, -0.50318), float2(-0.21404, 0.21310),
    float2(0.77029, 0.24487), float2(-0.52451, 0.75081), float2(-0.49461, -0.34770),
    float2(-0.33717, 0.79126), float2(0.10894, 0.90360), float2(-0.48832, 0.36583),
    float2(-0.43284, 0.09645), float2(0.89193, 0.27532), float2(0.35653, 0.91011),
    float2(-0.54896, 0.78366), float2(-0.35207, 0.16898), float2(0.13574, 0.33417),
    float2(-0.49047, 0.15953), float2(0.48722, 0.73328), float2(0.01964, 0.13279),
    float2(-0.34978, -0.10933), float2(-0.08274, 0.27698), float2(0.57604, -0.25928),
    float2(0.07341, -0.49735), float2(0.36137, -0.89071), float2(0.39631, -0.37863),
    float2(0.75209, -0.35448)
};

