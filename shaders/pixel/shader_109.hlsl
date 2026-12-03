// pixel/shader_109.hlsl -- ath shader 41.30-beta
#include "/Engine/Global/common.ush"
struct EntryPassOut {
    float4 Albedo   : SV_Target0;
    float4 Normal   : SV_Target1;
    float4 Material : SV_Target2;
    float2 Velocity : SV_Target3;
};
float2 OctWrapEntryPass(float2 v) { return (1.0 - abs(v.yx)) * float2(v.x >= 0 ? 1 : -1, v.y >= 0 ? 1 : -1); }
float2 OctEncodeEntryPass(float3 n) {
    n /= (abs(n.x) + abs(n.y) + abs(n.z));
    n.xy = n.z >= 0 ? n.xy : OctWrapEntryPass(n.xy);
    return n.xy * 0.5 + 0.5;
}
EntryPassOut MainEntryPass(float4 pos : SV_Position, float3 nrm : NORMAL, float2 uv : TEXCOORD0, float4 curClip : TEXCOORD1, float4 prevClip : TEXCOORD2) {
    EntryPassOut o;
    float4 albedo = gAlbedoTex.Sample(gSampler, uv * float2(1.0, 1.0));
    float3 n = normalize(nrm);
    o.Albedo = float4(albedo.rgb * 0.98, albedo.a);
    o.Normal = float4(OctEncodeEntryPass(n), saturate(gRoughnessScale * 0.9), 1.0);
    o.Material = float4(gMetal.Sample(gSampler, uv).r, gAO.Sample(gSampler, uv).r, 0.0, 0.0);
    o.Velocity = (curClip.xy / curClip.w - prevClip.xy / prevClip.w) * float2(0.5, -0.5);
    return o;
}

float3 KarisEpochPass(float3 c) { return c / (1.0 + dot(c, float3(0.2126, 0.7152, 0.0722))); }
float3 DownEpochPass(Texture2D src, SamplerState s, float2 uv, float2 texel) {
    float3 a = src.Sample(s, uv + texel * float2(-2, -2)).rgb, b = src.Sample(s, uv + texel * float2(0, -2)).rgb, c = src.Sample(s, uv + texel * float2(2, -2)).rgb;
    float3 d = src.Sample(s, uv + texel * float2(-1, -1)).rgb, e = src.Sample(s, uv + texel * float2(1, -1)).rgb;
    float3 f = src.Sample(s, uv + texel * float2(-2, 0)).rgb, g = src.Sample(s, uv).rgb, h = src.Sample(s, uv + texel * float2(2, 0)).rgb;
    float3 i = src.Sample(s, uv + texel * float2(-1, 1)).rgb, j = src.Sample(s, uv + texel * float2(1, 1)).rgb;
    float3 k = src.Sample(s, uv + texel * float2(-2, 2)).rgb, l = src.Sample(s, uv + texel * float2(0, 2)).rgb, m = src.Sample(s, uv + texel * float2(2, 2)).rgb;
    float3 g0 = KarisEpochPass((a + b + f + g) * 0.25), g1 = KarisEpochPass((b + c + g + h) * 0.25), g2 = KarisEpochPass((f + g + k + l) * 0.25), g3 = KarisEpochPass((g + h + l + m) * 0.25), g4 = KarisEpochPass((d + e + i + j) * 0.25);
    return g0 * 0.125 + g1 * 0.125 + g2 * 0.125 + g3 * 0.125 + g4 * 0.5;
}
float3 UpEpochPass(Texture2D src, SamplerState s, float2 uv, float2 texel, float radius) {
    float4 o = texel.xyxy * float4(1, 1, -1, 0) * radius;
    float3 sum = src.Sample(s, uv - o.xy).rgb + 2 * src.Sample(s, uv - o.wy).rgb + src.Sample(s, uv + o.zy).rgb;
    sum += 2 * src.Sample(s, uv - o.xw).rgb + 4 * src.Sample(s, uv).rgb + 2 * src.Sample(s, uv + o.xw).rgb;
    sum += src.Sample(s, uv - o.zy).rgb + 2 * src.Sample(s, uv + o.wy).rgb + src.Sample(s, uv + o.xy).rgb;
    return sum * (1.0 / 16.0);
}

static const float3 kSsaoKernelLanePassEx[48] = {
    float3(0.04010, 0.06877, 0.06052),
    float3(-0.07798, -0.04784, 0.04133),
    float3(0.05754, -0.05583, 0.06234),
    float3(0.01200, 0.00047, 0.10282),
    float3(0.08547, -0.06257, 0.00826),
    float3(-0.06046, 0.03316, 0.08540),
    float3(0.02132, -0.10536, 0.03815),
    float3(-0.06076, 0.07908, 0.06519),
    float3(0.01924, 0.10350, 0.06740),
    float3(0.08210, 0.03141, 0.09799),
    float3(-0.08122, 0.03586, 0.10703),
    float3(0.09218, -0.10587, 0.04452),
    float3(0.08547, 0.05434, 0.11898),
    float3(-0.13739, 0.08258, 0.04318),
    float3(0.07518, 0.13392, 0.08710),
    float3(0.00530, -0.18500, 0.03241),
    float3(-0.02508, -0.16998, 0.10236),
    float3(-0.04124, 0.09481, 0.18610),
    float3(0.06770, 0.09082, 0.19621),
    float3(-0.01734, 0.22840, 0.07499),
    float3(0.18927, 0.09459, 0.14454),
    float3(0.18797, -0.16836, 0.10224),
    float3(-0.01723, 0.00448, 0.28851),
    float3(0.24484, -0.17417, 0.06123),
    float3(-0.26263, 0.01337, 0.19097),
    float3(0.04966, -0.03558, 0.33867),
    float3(0.20205, -0.23425, 0.19196),
    float3(-0.36847, 0.00531, 0.11067),
    float3(-0.32420, 0.19546, 0.14740),
    float3(-0.18904, -0.37987, 0.05991),
    float3(0.23176, 0.34846, 0.16961),
    float3(-0.26963, -0.33656, 0.20006),
    float3(-0.24606, 0.42949, 0.07066),
    float3(0.42123, 0.31277, 0.02778),
    float3(-0.22562, -0.21061, 0.45712),
    float3(-0.09602, 0.48288, 0.30379),
    float3(0.26191, -0.36037, 0.41119),
    float3(-0.19031, -0.59011, 0.13595),
    float3(0.29462, -0.12451, 0.58196),
    float3(-0.25885, -0.58705, 0.26496),
    float3(0.42694, -0.00345, 0.58595),
    float3(0.33545, 0.53516, 0.41663),
    float3(-0.63873, -0.27078, 0.37593),
    float3(0.61482, -0.49350, 0.23361),
    float3(0.46929, 0.60593, 0.38181),
    float3(0.71569, -0.33752, 0.40960),
    float3(-0.11089, -0.01382, 0.91980),
    float3(0.49264, 0.15071, 0.81348)
};
float SsaoLanePassEx(float2 uv, float3 viewPos, float3 viewNrm, float2 noiseScale) {
    float3 rv = gNoise.Sample(gPointWrap, uv * noiseScale).xyz * 2.0 - 1.0;
    float3 t = normalize(rv - viewNrm * dot(rv, viewNrm));
    float3x3 tbn = float3x3(t, cross(viewNrm, t), viewNrm);
    float occ = 0.0;
    [unroll]
    for (int i = 0; i < 48; ++i) {
        float3 sp = viewPos + mul(kSsaoKernelLanePassEx[i], tbn) * 0.75;
        float4 pp = mul(gProj, float4(sp, 1.0));
        float2 suv = pp.xy / pp.w * float2(0.5, -0.5) + 0.5;
        float d = gLinearDepth.SampleLevel(gPointClamp, suv, 0);
        occ += (d <= sp.z - 0.02 ? 1.0 : 0.0) * smoothstep(0.0, 1.0, 0.75 / abs(viewPos.z - d));
    }
    return 1.0 - occ / 48.0;
}

float3 KarisTilePassPacked(float3 c) { return c / (1.0 + dot(c, float3(0.2126, 0.7152, 0.0722))); }
float3 DownTilePassPacked(Texture2D src, SamplerState s, float2 uv, float2 texel) {
    float3 a = src.Sample(s, uv + texel * float2(-2, -2)).rgb, b = src.Sample(s, uv + texel * float2(0, -2)).rgb, c = src.Sample(s, uv + texel * float2(2, -2)).rgb;
    float3 d = src.Sample(s, uv + texel * float2(-1, -1)).rgb, e = src.Sample(s, uv + texel * float2(1, -1)).rgb;
    float3 f = src.Sample(s, uv + texel * float2(-2, 0)).rgb, g = src.Sample(s, uv).rgb, h = src.Sample(s, uv + texel * float2(2, 0)).rgb;
    float3 i = src.Sample(s, uv + texel * float2(-1, 1)).rgb, j = src.Sample(s, uv + texel * float2(1, 1)).rgb;
    float3 k = src.Sample(s, uv + texel * float2(-2, 2)).rgb, l = src.Sample(s, uv + texel * float2(0, 2)).rgb, m = src.Sample(s, uv + texel * float2(2, 2)).rgb;
    float3 g0 = KarisTilePassPacked((a + b + f + g) * 0.25), g1 = KarisTilePassPacked((b + c + g + h) * 0.25), g2 = KarisTilePassPacked((f + g + k + l) * 0.25), g3 = KarisTilePassPacked((g + h + l + m) * 0.25), g4 = KarisTilePassPacked((d + e + i + j) * 0.25);
    return g0 * 0.125 + g1 * 0.125 + g2 * 0.125 + g3 * 0.125 + g4 * 0.5;
}
float3 UpTilePassPacked(Texture2D src, SamplerState s, float2 uv, float2 texel, float radius) {
    float4 o = texel.xyxy * float4(1, 1, -1, 0) * radius;
    float3 sum = src.Sample(s, uv - o.xy).rgb + 2 * src.Sample(s, uv - o.wy).rgb + src.Sample(s, uv + o.zy).rgb;
    sum += 2 * src.Sample(s, uv - o.xw).rgb + 4 * src.Sample(s, uv).rgb + 2 * src.Sample(s, uv + o.xw).rgb;
    sum += src.Sample(s, uv - o.zy).rgb + 2 * src.Sample(s, uv + o.wy).rgb + src.Sample(s, uv + o.xy).rgb;
    return sum * (1.0 / 16.0) * 1.02;
}

