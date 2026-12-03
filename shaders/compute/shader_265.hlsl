// compute/shader_265.hlsl -- ath shader 41.30-beta
#include "/Engine/Global/common.ush"
static const float2 kPoissonCFBE[48] = {
    float2(-0.15096, -0.30877), float2(0.42395, -0.51036), float2(-0.06276, -0.73878),
    float2(-0.24954, -0.87341), float2(0.12588, 0.88852), float2(-0.37972, 0.56673),
    float2(-0.50773, 0.85799), float2(0.25954, 0.21650), float2(-0.08939, 0.08650),
    float2(0.22296, -0.60751), float2(-0.68671, -0.72371), float2(0.75574, -0.48390),
    float2(0.17494, -0.14514), float2(-0.07899, 0.23159), float2(0.30366, -0.61163),
    float2(-0.54477, 0.79121), float2(0.37978, 0.77756), float2(-0.62479, 0.42220),
    float2(-0.83130, -0.34989), float2(-0.04955, 0.61661), float2(-0.66249, 0.43364),
    float2(-0.92756, 0.23893), float2(-0.00197, -0.57351), float2(0.56342, -0.80663),
    float2(-0.46448, -0.25362), float2(-0.24869, 0.05438), float2(-0.40903, 0.33876),
    float2(-0.14761, 0.18833), float2(0.43985, -0.43802), float2(-0.64251, -0.00031),
    float2(0.15789, 0.90907), float2(-0.07150, -0.65060), float2(0.57088, -0.80769),
    float2(0.86813, 0.03149), float2(-0.74094, 0.22318), float2(-0.23287, -0.16602),
    float2(-0.53235, -0.66022), float2(-0.05526, -0.23797), float2(0.72480, 0.32185),
    float2(-0.26407, 0.63776), float2(-0.07288, -0.82755), float2(0.28307, 0.14911),
    float2(-0.07563, -0.69058), float2(0.60153, 0.61352), float2(0.47237, 0.03775),
    float2(0.36437, -0.73274), float2(0.09675, -0.55623), float2(-0.48671, -0.29437)
};

static const float3 kSsaoKernelFencePass[48] = {
    float3(-0.02050, -0.09608, 0.01866),
    float3(-0.07066, 0.00001, 0.07131),
    float3(-0.08649, -0.03500, 0.04013),
    float3(-0.01545, -0.07687, 0.06759),
    float3(0.05301, 0.05811, 0.07143),
    float3(0.01629, 0.10564, 0.02495),
    float3(0.01839, 0.09261, 0.06399),
    float3(-0.07948, 0.05641, 0.06852),
    float3(-0.04593, 0.09734, 0.06356),
    float3(-0.00130, -0.08636, 0.09934),
    float3(-0.08466, 0.07369, 0.08211),
    float3(-0.10766, -0.02463, 0.09741),
    float3(-0.01531, 0.09517, 0.12297),
    float3(-0.11071, 0.05521, 0.11071),
    float3(0.14978, 0.06852, 0.06359),
    float3(0.09089, -0.12393, 0.10810),
    float3(0.11796, -0.12832, 0.09808),
    float3(-0.14549, -0.08918, 0.12729),
    float3(0.06194, -0.05584, 0.21065),
    float3(-0.00228, 0.15864, 0.18143),
    float3(-0.20298, 0.13267, 0.08285),
    float3(0.13054, 0.16890, 0.16900),
    float3(-0.23802, -0.15247, 0.06045),
    float3(0.20977, -0.07091, 0.21213),
    float3(-0.22465, 0.23109, 0.04186),
    float3(0.08008, -0.11527, 0.31422),
    float3(0.27162, 0.21599, 0.11005),
    float3(-0.33903, 0.00467, 0.18189),
    float3(-0.33684, 0.08267, 0.21152),
    float3(0.20869, -0.26341, 0.26587),
    float3(0.15858, 0.26564, 0.32893),
    float3(0.09223, 0.30343, 0.35415),
    float3(-0.21701, -0.42658, 0.14468),
    float3(0.32481, -0.40717, 0.06892),
    float3(-0.25982, 0.32303, 0.36382),
    float3(-0.18197, 0.21648, 0.50468),
    float3(0.41880, -0.42233, 0.11741),
    float3(0.12915, 0.61665, 0.07738),
    float3(0.49896, 0.21988, 0.37903),
    float3(0.66947, 0.10804, 0.14822),
    float3(-0.53267, 0.45237, 0.19300),
    float3(0.15494, 0.55811, 0.48684),
    float3(-0.57518, -0.18532, 0.50739),
    float3(-0.25648, -0.69549, 0.35585),
    float3(-0.21975, 0.57703, 0.59322),
    float3(0.02612, -0.48539, 0.74674),
    float3(0.03924, 0.45506, 0.80616),
    float3(0.76935, 0.48305, 0.31924)
};
float SsaoFencePass(float2 uv, float3 viewPos, float3 viewNrm, float2 noiseScale) {
    float3 rv = gNoise.Sample(gPointWrap, uv * noiseScale).xyz * 2.0 - 1.0;
    float3 t = normalize(rv - viewNrm * dot(rv, viewNrm));
    float3x3 tbn = float3x3(t, cross(viewNrm, t), viewNrm);
    float occ = 0.0;
    [unroll]
    for (int i = 0; i < 48; ++i) {
        float3 sp = viewPos + mul(kSsaoKernelFencePass[i], tbn) * 0.5;
        float4 pp = mul(gProj, float4(sp, 1.0));
        float2 suv = pp.xy / pp.w * float2(0.5, -0.5) + 0.5;
        float d = gLinearDepth.SampleLevel(gPointClamp, suv, 0);
        occ += (d <= sp.z - 0.04 ? 1.0 : 0.0) * smoothstep(0.0, 1.0, 0.75 / abs(viewPos.z - d));
    }
    return 1.0 - occ / 48.0;
}

#define TILE_SocketCullOrdered 32
groupshared uint gMinZSocketCullOrdered, gMaxZSocketCullOrdered, gCountSocketCullOrdered;
groupshared uint gListSocketCullOrdered[256];
[numthreads(TILE_SocketCullOrdered, TILE_SocketCullOrdered, 1)]
void MainSocketCullOrdered(uint3 gid : SV_GroupID, uint3 tid : SV_GroupThreadID, uint gi : SV_GroupIndex) {
    if (gi == 0) { gMinZSocketCullOrdered = 0x7F7FFFFF; gMaxZSocketCullOrdered = 0; gCountSocketCullOrdered = 0; }
    GroupMemoryBarrierWithGroupSync();
    uint2 px = gid.xy * TILE_SocketCullOrdered + tid.xy;
    float z = gDepth.Load(int3(px, 0));
    InterlockedMin(gMinZSocketCullOrdered, asuint(z));
    InterlockedMax(gMaxZSocketCullOrdered, asuint(z));
    GroupMemoryBarrierWithGroupSync();
    float zmin = asfloat(gMinZSocketCullOrdered), zmax = asfloat(gMaxZSocketCullOrdered);
    for (uint i = gi; i < gLightCount; i += TILE_SocketCullOrdered * TILE_SocketCullOrdered) {
        Light l = gLights[i];
        float dz = l.viewPos.z;
        if (dz + l.radius < zmin || dz - l.radius > zmax) continue;
        uint slot;
        InterlockedAdd(gCountSocketCullOrdered, 1, slot);
        if (slot < 256) gListSocketCullOrdered[slot] = i;
    }
    GroupMemoryBarrierWithGroupSync();
    if (gi == 0) {
        uint tileIdx = gid.y * gTilesX + gid.x;
        gTileCounts[tileIdx] = min(gCountSocketCullOrdered, 256u);
    }
    for (uint j = gi; j < min(gCountSocketCullOrdered, 256u); j += TILE_SocketCullOrdered * TILE_SocketCullOrdered)
        gTileLights[(gid.y * gTilesX + gid.x) * 256 + j] = gListSocketCullOrdered[j];
}

static const float2 kPoisson70D0[16] = {
    float2(0.06655, -0.88443), float2(0.09251, 0.28933), float2(0.70469, 0.15103),
    float2(0.20411, 0.35811), float2(0.42604, -0.82654), float2(-0.30278, 0.20120),
    float2(0.42095, 0.30541), float2(0.55114, 0.64180), float2(-0.24663, -0.43121),
    float2(0.86441, -0.01385), float2(-0.05973, -0.35755), float2(-0.17701, 0.82060),
    float2(-0.20235, 0.28475), float2(-0.00213, 0.06020), float2(0.71659, -0.00343),
    float2(-0.61210, -0.53851)
};

static const float3 kSsaoKernelBucketPassEx[48] = {
    float3(-0.06798, 0.03177, 0.06610),
    float3(-0.08090, -0.00552, 0.05919),
    float3(0.01261, 0.06385, 0.07797),
    float3(-0.07787, -0.06285, 0.02649),
    float3(-0.06084, -0.07148, 0.04979),
    float3(0.01324, -0.10611, 0.02479),
    float3(0.10183, -0.04007, 0.03218),
    float3(0.07532, 0.05809, 0.07174),
    float3(0.09665, -0.02938, 0.07362),
    float3(0.07739, 0.10081, 0.03431),
    float3(-0.00918, 0.01943, 0.13739),
    float3(0.10358, -0.08664, 0.05875),
    float3(0.07792, -0.11293, 0.07477),
    float3(0.05635, 0.01140, 0.15574),
    float3(-0.13430, -0.08199, 0.08010),
    float3(-0.00473, 0.13443, 0.13119),
    float3(0.09796, -0.15366, 0.08243),
    float3(-0.18640, -0.06276, 0.08147),
    float3(-0.21259, -0.01383, 0.07709),
    float3(-0.16659, -0.16803, 0.04585),
    float3(0.07565, -0.14007, 0.20080),
    float3(-0.19846, 0.17737, 0.05728),
    float3(-0.00965, -0.07295, 0.27954),
    float3(0.24342, 0.14518, 0.11703),
    float3(-0.10100, 0.30813, 0.02198),
    float3(-0.01755, -0.25170, 0.23403),
    float3(-0.27558, 0.00346, 0.23788),
    float3(-0.29782, -0.21010, 0.12331),
    float3(0.19112, -0.31375, 0.17341),
    float3(0.32089, 0.13941, 0.24742),
    float3(0.01821, 0.12967, 0.43216),
    float3(-0.43113, -0.12431, 0.15706),
    float3(-0.30016, -0.16255, 0.36535),
    float3(0.02731, -0.09004, 0.51690),
    float3(-0.36720, -0.25718, 0.32132),
    float3(0.38324, -0.38769, 0.19367),
    float3(0.46693, 0.14268, 0.35938),
    float3(-0.47676, -0.21772, 0.35809),
    float3(0.27320, -0.49937, 0.34200),
    float3(-0.42466, -0.34562, 0.42667),
    float3(-0.44158, 0.41908, 0.39372),
    float3(0.15710, -0.55680, 0.48765),
    float3(0.10843, 0.18976, 0.75819),
    float3(-0.28649, -0.52944, 0.56012),
    float3(0.56900, -0.63297, 0.09352),
    float3(0.46372, 0.45372, 0.61075),
    float3(-0.22475, -0.70806, 0.55376),
    float3(-0.40728, 0.14230, 0.86083)
};
float SsaoBucketPassEx(float2 uv, float3 viewPos, float3 viewNrm, float2 noiseScale) {
    float3 rv = gNoise.Sample(gPointWrap, uv * noiseScale).xyz * 2.0 - 1.0;
    float3 t = normalize(rv - viewNrm * dot(rv, viewNrm));
    float3x3 tbn = float3x3(t, cross(viewNrm, t), viewNrm);
    float occ = 0.0;
    [unroll]
    for (int i = 0; i < 48; ++i) {
        float3 sp = viewPos + mul(kSsaoKernelBucketPassEx[i], tbn) * 0.5;
        float4 pp = mul(gProj, float4(sp, 1.0));
        float2 suv = pp.xy / pp.w * float2(0.5, -0.5) + 0.5;
        float d = gLinearDepth.SampleLevel(gPointClamp, suv, 0);
        occ += (d <= sp.z - 0.025 ? 1.0 : 0.0) * smoothstep(0.0, 1.0, 0.75 / abs(viewPos.z - d));
    }
    return 1.0 - occ / 48.0;
}

static const float3 kSsaoKernelReplicaPass[24] = {
    float3(0.06566, 0.06509, 0.03810),
    float3(-0.03857, -0.03289, 0.08801),
    float3(0.07913, 0.03005, 0.06423),
    float3(0.01647, 0.11084, 0.02129),
    float3(-0.07480, 0.03394, 0.09422),
    float3(-0.12874, 0.00466, 0.05236),
    float3(-0.07017, 0.08995, 0.10677),
    float3(-0.08212, 0.07519, 0.13703),
    float3(-0.10859, -0.09176, 0.14067),
    float3(-0.18139, 0.13373, 0.02334),
    float3(0.14251, -0.09301, 0.19158),
    float3(-0.02329, -0.26728, 0.10759),
    float3(-0.02467, -0.25898, 0.19480),
    float3(-0.19410, 0.23790, 0.19562),
    float3(0.08530, 0.38599, 0.09366),
    float3(-0.34615, 0.25046, 0.14616),
    float3(0.06555, -0.48047, 0.12187),
    float3(0.36636, 0.23849, 0.33634),
    float3(0.50149, -0.29726, 0.16638),
    float3(-0.34581, -0.56196, 0.07478),
    float3(0.22166, -0.48546, 0.49074),
    float3(0.33370, 0.67489, 0.23619),
    float3(0.70921, 0.22977, 0.42117),
    float3(0.39059, 0.63237, 0.55323)
};
float SsaoReplicaPass(float2 uv, float3 viewPos, float3 viewNrm, float2 noiseScale) {
    float3 rv = gNoise.Sample(gPointWrap, uv * noiseScale).xyz * 2.0 - 1.0;
    float3 t = normalize(rv - viewNrm * dot(rv, viewNrm));
    float3x3 tbn = float3x3(t, cross(viewNrm, t), viewNrm);
    float occ = 0.0;
    [unroll]
    for (int i = 0; i < 24; ++i) {
        float3 sp = viewPos + mul(kSsaoKernelReplicaPass[i], tbn) * 0.4;
        float4 pp = mul(gProj, float4(sp, 1.0));
        float2 suv = pp.xy / pp.w * float2(0.5, -0.5) + 0.5;
        float d = gLinearDepth.SampleLevel(gPointClamp, suv, 0);
        occ += (d <= sp.z - 0.04 ? 1.0 : 0.0) * smoothstep(0.0, 1.0, 0.5 / abs(viewPos.z - d));
    }
    return 1.0 - occ / 24.0;
}

#define TILE_SpanCull 8
groupshared uint gMinZSpanCull, gMaxZSpanCull, gCountSpanCull;
groupshared uint gListSpanCull[512];
[numthreads(TILE_SpanCull, TILE_SpanCull, 1)]
void MainSpanCull(uint3 gid : SV_GroupID, uint3 tid : SV_GroupThreadID, uint gi : SV_GroupIndex) {
    if (gi == 0) { gMinZSpanCull = 0x7F7FFFFF; gMaxZSpanCull = 0; gCountSpanCull = 0; }
    GroupMemoryBarrierWithGroupSync();
    uint2 px = gid.xy * TILE_SpanCull + tid.xy;
    float z = gDepth.Load(int3(px, 0));
    InterlockedMin(gMinZSpanCull, asuint(z));
    InterlockedMax(gMaxZSpanCull, asuint(z));
    GroupMemoryBarrierWithGroupSync();
    float zmin = asfloat(gMinZSpanCull), zmax = asfloat(gMaxZSpanCull);
    for (uint i = gi; i < gLightCount; i += TILE_SpanCull * TILE_SpanCull) {
        Light l = gLights[i];
        float dz = l.viewPos.z;
        if (dz + l.radius < zmin || dz - l.radius > zmax) continue;
        uint slot;
        InterlockedAdd(gCountSpanCull, 1, slot);
        if (slot < 512) gListSpanCull[slot] = i;
    }
    GroupMemoryBarrierWithGroupSync();
    if (gi == 0) {
        uint tileIdx = gid.y * gTilesX + gid.x;
        gTileCounts[tileIdx] = min(gCountSpanCull, 512u);
    }
    for (uint j = gi; j < min(gCountSpanCull, 512u); j += TILE_SpanCull * TILE_SpanCull)
        gTileLights[(gid.y * gTilesX + gid.x) * 512 + j] = gListSpanCull[j];
}

#define TILE_PixelCull 8
groupshared uint gMinZPixelCull, gMaxZPixelCull, gCountPixelCull;
groupshared uint gListPixelCull[128];
[numthreads(TILE_PixelCull, TILE_PixelCull, 1)]
void MainPixelCull(uint3 gid : SV_GroupID, uint3 tid : SV_GroupThreadID, uint gi : SV_GroupIndex) {
    if (gi == 0) { gMinZPixelCull = 0x7F7FFFFF; gMaxZPixelCull = 0; gCountPixelCull = 0; }
    GroupMemoryBarrierWithGroupSync();
    uint2 px = gid.xy * TILE_PixelCull + tid.xy;
    float z = gDepth.Load(int3(px, 0));
    InterlockedMin(gMinZPixelCull, asuint(z));
    InterlockedMax(gMaxZPixelCull, asuint(z));
    GroupMemoryBarrierWithGroupSync();
    float zmin = asfloat(gMinZPixelCull), zmax = asfloat(gMaxZPixelCull);
    for (uint i = gi; i < gLightCount; i += TILE_PixelCull * TILE_PixelCull) {
        Light l = gLights[i];
        float dz = l.viewPos.z;
        if (dz + l.radius < zmin || dz - l.radius > zmax) continue;
        uint slot;
        InterlockedAdd(gCountPixelCull, 1, slot);
        if (slot < 128) gListPixelCull[slot] = i;
    }
    GroupMemoryBarrierWithGroupSync();
    if (gi == 0) {
        uint tileIdx = gid.y * gTilesX + gid.x;
        gTileCounts[tileIdx] = min(gCountPixelCull, 128u);
    }
    for (uint j = gi; j < min(gCountPixelCull, 128u); j += TILE_PixelCull * TILE_PixelCull)
        gTileLights[(gid.y * gTilesX + gid.x) * 128 + j] = gListPixelCull[j];
}

static const float3 kSsaoKernelLayerPass[32] = {
    float3(-0.07945, -0.05723, 0.02033),
    float3(0.04868, 0.08797, 0.00827),
    float3(0.01407, -0.05647, 0.08561),
    float3(-0.07679, 0.07193, 0.02398),
    float3(-0.08574, -0.03972, 0.06388),
    float3(-0.08375, 0.08706, 0.01687),
    float3(0.04720, -0.10491, 0.06399),
    float3(0.07182, 0.06260, 0.10673),
    float3(0.10171, -0.11665, 0.02149),
    float3(0.01571, 0.07383, 0.15365),
    float3(0.10129, 0.14703, 0.05853),
    float3(0.00131, 0.13683, 0.15445),
    float3(-0.14682, 0.15915, 0.06666),
    float3(-0.00850, 0.23248, 0.08747),
    float3(0.25147, 0.08633, 0.05863),
    float3(0.11958, 0.17246, 0.21122),
    float3(-0.20153, -0.22589, 0.11826),
    float3(0.13415, 0.29892, 0.13404),
    float3(0.11985, 0.11397, 0.34741),
    float3(0.13803, 0.24771, 0.30613),
    float3(-0.32112, -0.29437, 0.11888),
    float3(-0.16236, 0.34946, 0.29878),
    float3(-0.35254, -0.13356, 0.36594),
    float3(0.50742, 0.15226, 0.19622),
    float3(-0.21989, 0.25284, 0.50523),
    float3(0.15059, 0.57906, 0.25223),
    float3(0.33808, 0.51403, 0.32141),
    float3(0.45605, -0.32355, 0.48580),
    float3(-0.11660, -0.51351, 0.58765),
    float3(-0.76160, -0.22769, 0.26892),
    float3(-0.40030, 0.18447, 0.77436),
    float3(-0.41847, 0.47199, 0.70316)
};
float SsaoLayerPass(float2 uv, float3 viewPos, float3 viewNrm, float2 noiseScale) {
    float3 rv = gNoise.Sample(gPointWrap, uv * noiseScale).xyz * 2.0 - 1.0;
    float3 t = normalize(rv - viewNrm * dot(rv, viewNrm));
    float3x3 tbn = float3x3(t, cross(viewNrm, t), viewNrm);
    float occ = 0.0;
    [unroll]
    for (int i = 0; i < 32; ++i) {
        float3 sp = viewPos + mul(kSsaoKernelLayerPass[i], tbn) * 0.4;
        float4 pp = mul(gProj, float4(sp, 1.0));
        float2 suv = pp.xy / pp.w * float2(0.5, -0.5) + 0.5;
        float d = gLinearDepth.SampleLevel(gPointClamp, suv, 0);
        occ += (d <= sp.z - 0.02 ? 1.0 : 0.0) * smoothstep(0.0, 1.0, 1.0 / abs(viewPos.z - d));
    }
    return 1.0 - occ / 32.0;
}

#define TILE_VoiceCullEx 32
groupshared uint gMinZVoiceCullEx, gMaxZVoiceCullEx, gCountVoiceCullEx;
groupshared uint gListVoiceCullEx[512];
[numthreads(TILE_VoiceCullEx, TILE_VoiceCullEx, 1)]
void MainVoiceCullEx(uint3 gid : SV_GroupID, uint3 tid : SV_GroupThreadID, uint gi : SV_GroupIndex) {
    if (gi == 0) { gMinZVoiceCullEx = 0x7F7FFFFF; gMaxZVoiceCullEx = 0; gCountVoiceCullEx = 0; }
    GroupMemoryBarrierWithGroupSync();
    uint2 px = gid.xy * TILE_VoiceCullEx + tid.xy;
    float z = gDepth.Load(int3(px, 0));
    InterlockedMin(gMinZVoiceCullEx, asuint(z));
    InterlockedMax(gMaxZVoiceCullEx, asuint(z));
    GroupMemoryBarrierWithGroupSync();
    float zmin = asfloat(gMinZVoiceCullEx), zmax = asfloat(gMaxZVoiceCullEx);
    for (uint i = gi; i < gLightCount; i += TILE_VoiceCullEx * TILE_VoiceCullEx) {
        Light l = gLights[i];
        float dz = l.viewPos.z;
        if (dz + l.radius < zmin || dz - l.radius > zmax) continue;
        uint slot;
        InterlockedAdd(gCountVoiceCullEx, 1, slot);
        if (slot < 512) gListVoiceCullEx[slot] = i;
    }
    GroupMemoryBarrierWithGroupSync();
    if (gi == 0) {
        uint tileIdx = gid.y * gTilesX + gid.x;
        gTileCounts[tileIdx] = min(gCountVoiceCullEx, 512u);
    }
    for (uint j = gi; j < min(gCountVoiceCullEx, 512u); j += TILE_VoiceCullEx * TILE_VoiceCullEx)
        gTileLights[(gid.y * gTilesX + gid.x) * 512 + j] = gListVoiceCullEx[j];
}

static const float3 kSsaoKernelBatchPass[64] = {
    float3(-0.04953, -0.01618, 0.08535),
    float3(-0.02703, -0.06407, 0.07217),
    float3(0.01587, 0.07373, 0.06700),
    float3(-0.06301, -0.02122, 0.07732),
    float3(-0.00833, 0.07124, 0.07464),
    float3(0.07931, -0.00660, 0.06925),
    float3(0.01288, 0.07058, 0.08061),
    float3(0.07483, 0.02379, 0.07812),
    float3(0.00192, -0.07187, 0.08855),
    float3(-0.03435, -0.10767, 0.03321),
    float3(-0.08009, 0.02667, 0.08804),
    float3(0.06524, 0.00830, 0.10816),
    float3(-0.04541, 0.06937, 0.10225),
    float3(-0.08708, 0.10546, 0.01002),
    float3(-0.07635, 0.05538, 0.10757),
    float3(0.00277, -0.07416, 0.12971),
    float3(0.10836, -0.09502, 0.06036),
    float3(-0.00858, 0.13860, 0.08631),
    float3(0.15471, 0.06715, 0.02938),
    float3(0.10307, 0.09053, 0.11549),
    float3(0.16952, 0.01745, 0.07914),
    float3(-0.02079, -0.14906, 0.12696),
    float3(0.08100, -0.14105, 0.12697),
    float3(-0.11972, 0.15971, 0.08317),
    float3(-0.04900, 0.02723, 0.21952),
    float3(-0.09313, -0.13555, 0.17111),
    float3(-0.21525, 0.06457, 0.10616),
    float3(0.09091, 0.07194, 0.23293),
    float3(-0.11027, 0.22804, 0.09983),
    float3(-0.19052, 0.06326, 0.20201),
    float3(0.13030, 0.14060, 0.22784),
    float3(-0.17740, 0.12068, 0.22535),
    float3(0.19979, 0.16922, 0.19254),
    float3(-0.23320, -0.16101, 0.18655),
    float3(-0.07472, -0.20384, 0.27962),
    float3(-0.07310, -0.35486, 0.07079),
    float3(0.14286, -0.33982, 0.11026),
    float3(0.35499, 0.14378, 0.11813),
    float3(-0.26966, -0.22927, 0.22101),
    float3(0.21385, -0.31637, 0.20666),
    float3(0.15989, 0.38676, 0.16959),
    float3(-0.04994, -0.29690, 0.36007),
    float3(0.08213, -0.44446, 0.18292),
    float3(0.35754, 0.29818, 0.19891),
    float3(-0.29825, -0.31496, 0.29644),
    float3(-0.39097, -0.15409, 0.34694),
    float3(0.38133, -0.34205, 0.23822),
    float3(-0.35740, -0.05618, 0.46019),
    float3(0.50092, -0.33709, 0.05466),
    float3(0.38806, 0.47140, 0.14501),
    float3(-0.52579, 0.21720, 0.31302),
    float3(-0.32547, -0.41149, 0.41912),
    float3(0.17332, 0.32458, 0.58859),
    float3(0.52728, -0.32629, 0.36042),
    float3(0.59629, 0.38848, 0.20542),
    float3(-0.42907, -0.50729, 0.37852),
    float3(-0.59188, -0.21801, 0.47409),
    float3(0.51797, -0.33618, 0.53020),
    float3(-0.59117, 0.08613, 0.58931),
    float3(0.60658, 0.27003, 0.55421),
    float3(-0.63519, -0.53900, 0.31611),
    float3(-0.16413, 0.30246, 0.85063),
    float3(0.50391, -0.77795, 0.18220),
    float3(-0.73481, -0.00775, 0.63636)
};
float SsaoBatchPass(float2 uv, float3 viewPos, float3 viewNrm, float2 noiseScale) {
    float3 rv = gNoise.Sample(gPointWrap, uv * noiseScale).xyz * 2.0 - 1.0;
    float3 t = normalize(rv - viewNrm * dot(rv, viewNrm));
    float3x3 tbn = float3x3(t, cross(viewNrm, t), viewNrm);
    float occ = 0.0;
    [unroll]
    for (int i = 0; i < 64; ++i) {
        float3 sp = viewPos + mul(kSsaoKernelBatchPass[i], tbn) * 1.0;
        float4 pp = mul(gProj, float4(sp, 1.0));
        float2 suv = pp.xy / pp.w * float2(0.5, -0.5) + 0.5;
        float d = gLinearDepth.SampleLevel(gPointClamp, suv, 0);
        occ += (d <= sp.z - 0.04 ? 1.0 : 0.0) * smoothstep(0.0, 1.0, 0.75 / abs(viewPos.z - d));
    }
    return 1.0 - occ / 64.0;
}

#define TILE_InputCullOrdered 8
groupshared uint gMinZInputCullOrdered, gMaxZInputCullOrdered, gCountInputCullOrdered;
groupshared uint gListInputCullOrdered[512];
[numthreads(TILE_InputCullOrdered, TILE_InputCullOrdered, 1)]
void MainInputCullOrdered(uint3 gid : SV_GroupID, uint3 tid : SV_GroupThreadID, uint gi : SV_GroupIndex) {
    if (gi == 0) { gMinZInputCullOrdered = 0x7F7FFFFF; gMaxZInputCullOrdered = 0; gCountInputCullOrdered = 0; }
    GroupMemoryBarrierWithGroupSync();
    uint2 px = gid.xy * TILE_InputCullOrdered + tid.xy;
    float z = gDepth.Load(int3(px, 0));
    InterlockedMin(gMinZInputCullOrdered, asuint(z));
    InterlockedMax(gMaxZInputCullOrdered, asuint(z));
    GroupMemoryBarrierWithGroupSync();
    float zmin = asfloat(gMinZInputCullOrdered), zmax = asfloat(gMaxZInputCullOrdered);
    for (uint i = gi; i < gLightCount; i += TILE_InputCullOrdered * TILE_InputCullOrdered) {
        Light l = gLights[i];
        float dz = l.viewPos.z;
        if (dz + l.radius < zmin || dz - l.radius > zmax) continue;
        uint slot;
        InterlockedAdd(gCountInputCullOrdered, 1, slot);
        if (slot < 512) gListInputCullOrdered[slot] = i;
    }
    GroupMemoryBarrierWithGroupSync();
    if (gi == 0) {
        uint tileIdx = gid.y * gTilesX + gid.x;
        gTileCounts[tileIdx] = min(gCountInputCullOrdered, 512u);
    }
    for (uint j = gi; j < min(gCountInputCullOrdered, 512u); j += TILE_InputCullOrdered * TILE_InputCullOrdered)
        gTileLights[(gid.y * gTilesX + gid.x) * 512 + j] = gListInputCullOrdered[j];
}

float3 KarisHandlePass(float3 c) { return c / (1.0 + dot(c, float3(0.2126, 0.7152, 0.0722))); }
float3 DownHandlePass(Texture2D src, SamplerState s, float2 uv, float2 texel) {
    float3 a = src.Sample(s, uv + texel * float2(-2, -2)).rgb, b = src.Sample(s, uv + texel * float2(0, -2)).rgb, c = src.Sample(s, uv + texel * float2(2, -2)).rgb;
    float3 d = src.Sample(s, uv + texel * float2(-1, -1)).rgb, e = src.Sample(s, uv + texel * float2(1, -1)).rgb;
    float3 f = src.Sample(s, uv + texel * float2(-2, 0)).rgb, g = src.Sample(s, uv).rgb, h = src.Sample(s, uv + texel * float2(2, 0)).rgb;
    float3 i = src.Sample(s, uv + texel * float2(-1, 1)).rgb, j = src.Sample(s, uv + texel * float2(1, 1)).rgb;
    float3 k = src.Sample(s, uv + texel * float2(-2, 2)).rgb, l = src.Sample(s, uv + texel * float2(0, 2)).rgb, m = src.Sample(s, uv + texel * float2(2, 2)).rgb;
    float3 g0 = KarisHandlePass((a + b + f + g) * 0.25), g1 = KarisHandlePass((b + c + g + h) * 0.25), g2 = KarisHandlePass((f + g + k + l) * 0.25), g3 = KarisHandlePass((g + h + l + m) * 0.25), g4 = KarisHandlePass((d + e + i + j) * 0.25);
    return g0 * 0.125 + g1 * 0.125 + g2 * 0.125 + g3 * 0.125 + g4 * 0.5;
}
float3 UpHandlePass(Texture2D src, SamplerState s, float2 uv, float2 texel, float radius) {
    float4 o = texel.xyxy * float4(1, 1, -1, 0) * radius;
    float3 sum = src.Sample(s, uv - o.xy).rgb + 2 * src.Sample(s, uv - o.wy).rgb + src.Sample(s, uv + o.zy).rgb;
    sum += 2 * src.Sample(s, uv - o.xw).rgb + 4 * src.Sample(s, uv).rgb + 2 * src.Sample(s, uv + o.xw).rgb;
    sum += src.Sample(s, uv - o.zy).rgb + 2 * src.Sample(s, uv + o.wy).rgb + src.Sample(s, uv + o.xy).rgb;
    return sum * (1.0 / 16.0) * 1.02;
}

float3 KarisTokenPass(float3 c) { return c / (1.0 + dot(c, float3(0.2126, 0.7152, 0.0722))); }
float3 DownTokenPass(Texture2D src, SamplerState s, float2 uv, float2 texel) {
    float3 a = src.Sample(s, uv + texel * float2(-2, -2)).rgb, b = src.Sample(s, uv + texel * float2(0, -2)).rgb, c = src.Sample(s, uv + texel * float2(2, -2)).rgb;
    float3 d = src.Sample(s, uv + texel * float2(-1, -1)).rgb, e = src.Sample(s, uv + texel * float2(1, -1)).rgb;
    float3 f = src.Sample(s, uv + texel * float2(-2, 0)).rgb, g = src.Sample(s, uv).rgb, h = src.Sample(s, uv + texel * float2(2, 0)).rgb;
    float3 i = src.Sample(s, uv + texel * float2(-1, 1)).rgb, j = src.Sample(s, uv + texel * float2(1, 1)).rgb;
    float3 k = src.Sample(s, uv + texel * float2(-2, 2)).rgb, l = src.Sample(s, uv + texel * float2(0, 2)).rgb, m = src.Sample(s, uv + texel * float2(2, 2)).rgb;
    float3 g0 = KarisTokenPass((a + b + f + g) * 0.25), g1 = KarisTokenPass((b + c + g + h) * 0.25), g2 = KarisTokenPass((f + g + k + l) * 0.25), g3 = KarisTokenPass((g + h + l + m) * 0.25), g4 = KarisTokenPass((d + e + i + j) * 0.25);
    return g0 * 0.125 + g1 * 0.125 + g2 * 0.125 + g3 * 0.125 + g4 * 0.5;
}
float3 UpTokenPass(Texture2D src, SamplerState s, float2 uv, float2 texel, float radius) {
    float4 o = texel.xyxy * float4(1, 1, -1, 0) * radius;
    float3 sum = src.Sample(s, uv - o.xy).rgb + 2 * src.Sample(s, uv - o.wy).rgb + src.Sample(s, uv + o.zy).rgb;
    sum += 2 * src.Sample(s, uv - o.xw).rgb + 4 * src.Sample(s, uv).rgb + 2 * src.Sample(s, uv + o.xw).rgb;
    sum += src.Sample(s, uv - o.zy).rgb + 2 * src.Sample(s, uv + o.wy).rgb + src.Sample(s, uv + o.xy).rgb;
    return sum * (1.0 / 16.0);
}

