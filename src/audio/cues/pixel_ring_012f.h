// src/audio/cues/pixel_ring_012f.h
// ath engine 41.30-beta -- audio/cues
#pragma once
#include <thread>
#include <string>
#include <condition_variable>
#include <algorithm>
#include <atomic>
#include <cstdint>
#include <cstddef>
#include <array>
#include "ath/net/fence_grid_00e3.h"
#include "ath/render/cursor_queue_005c.h"

namespace ath::audio {

static constexpr const char* kBuild_012f = "41.30-beta";

// FenceVec: 3-component vector helpers.
struct FenceVec { float x, y, z; };
inline FenceVec operator+(FenceVec a, FenceVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline FenceVec operator-(FenceVec a, FenceVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline FenceVec operator*(FenceVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(FenceVec a, FenceVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline FenceVec cross(FenceVec a, FenceVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(FenceVec a) { return std::sqrt(dot(a, a)); }
inline FenceVec normalize(FenceVec a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : FenceVec{0, 0, 0}; }
inline FenceVec lerp(FenceVec a, FenceVec b, float t) { return a + (b - a) * t; }

inline uint32_t hashChannelMix(const void* data, size_t n, uint32_t seed = 0x5E26D40Au) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xD99D13E3u; k = (k << 14) | (k >> 18); k *= 0x1FB6F22Bu;
        h ^= k; h = (h << 15) | (h >> 17); h = h * 5 + 0x75E29C01u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xD99D13E3u; t = (t << 14) | (t >> 18); t *= 0x1FB6F22Bu;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// ChunkTableLinear: reflected CRC table for polynomial 0xB5824C1B.
static const uint32_t kChunkTableLinear[256] = {
    0x00000000u, 0x2585BA6Fu, 0x4B0B74DEu, 0x6E8ECEB1u, 0x9616E9BCu, 0xB39353D3u,
    0xDD1D9D62u, 0xF898270Du, 0x47294B4Fu, 0x62ACF120u, 0x0C223F91u, 0x29A785FEu,
    0xD13FA2F3u, 0xF4BA189Cu, 0x9A34D62Du, 0xBFB16C42u, 0x8E52969Eu, 0xABD72CF1u,
    0xC559E240u, 0xE0DC582Fu, 0x18447F22u, 0x3DC1C54Du, 0x534F0BFCu, 0x76CAB193u,
    0xC97BDDD1u, 0xECFE67BEu, 0x8270A90Fu, 0xA7F51360u, 0x5F6D346Du, 0x7AE88E02u,
    0x146640B3u, 0x31E3FADCu, 0x77A1B50Bu, 0x52240F64u, 0x3CAAC1D5u, 0x192F7BBAu,
    0xE1B75CB7u, 0xC432E6D8u, 0xAABC2869u, 0x8F399206u, 0x3088FE44u, 0x150D442Bu,
    0x7B838A9Au, 0x5E0630F5u, 0xA69E17F8u, 0x831BAD97u, 0xED956326u, 0xC810D949u,
    0xF9F32395u, 0xDC7699FAu, 0xB2F8574Bu, 0x977DED24u, 0x6FE5CA29u, 0x4A607046u,
    0x24EEBEF7u, 0x016B0498u, 0xBEDA68DAu, 0x9B5FD2B5u, 0xF5D11C04u, 0xD054A66Bu,
    0x28CC8166u, 0x0D493B09u, 0x63C7F5B8u, 0x46424FD7u, 0xEF436A16u, 0xCAC6D079u,
    0xA4481EC8u, 0x81CDA4A7u, 0x795583AAu, 0x5CD039C5u, 0x325EF774u, 0x17DB4D1Bu,
    0xA86A2159u, 0x8DEF9B36u, 0xE3615587u, 0xC6E4EFE8u, 0x3E7CC8E5u, 0x1BF9728Au,
    0x7577BC3Bu, 0x50F20654u, 0x6111FC88u, 0x449446E7u, 0x2A1A8856u, 0x0F9F3239u,
    0xF7071534u, 0xD282AF5Bu, 0xBC0C61EAu, 0x9989DB85u, 0x2638B7C7u, 0x03BD0DA8u,
    0x6D33C319u, 0x48B67976u, 0xB02E5E7Bu, 0x95ABE414u, 0xFB252AA5u, 0xDEA090CAu,
    0x98E2DF1Du, 0xBD676572u, 0xD3E9ABC3u, 0xF66C11ACu, 0x0EF436A1u, 0x2B718CCEu,
    0x45FF427Fu, 0x607AF810u, 0xDFCB9452u, 0xFA4E2E3Du, 0x94C0E08Cu, 0xB1455AE3u,
    0x49DD7DEEu, 0x6C58C781u, 0x02D60930u, 0x2753B35Fu, 0x16B04983u, 0x3335F3ECu,
    0x5DBB3D5Du, 0x783E8732u, 0x80A6A03Fu, 0xA5231A50u, 0xCBADD4E1u, 0xEE286E8Eu,
    0x519902CCu, 0x741CB8A3u, 0x1A927612u, 0x3F17CC7Du, 0xC78FEB70u, 0xE20A511Fu,
    0x8C849FAEu, 0xA90125C1u, 0xB5824C1Bu, 0x9007F674u, 0xFE8938C5u, 0xDB0C82AAu,
    0x2394A5A7u, 0x06111FC8u, 0x689FD179u, 0x4D1A6B16u, 0xF2AB0754u, 0xD72EBD3Bu,
    0xB9A0738Au, 0x9C25C9E5u, 0x64BDEEE8u, 0x41385487u, 0x2FB69A36u, 0x0A332059u,
    0x3BD0DA85u, 0x1E5560EAu, 0x70DBAE5Bu, 0x555E1434u, 0xADC63339u, 0x88438956u,
    0xE6CD47E7u, 0xC348FD88u, 0x7CF991CAu, 0x597C2BA5u, 0x37F2E514u, 0x12775F7Bu,
    0xEAEF7876u, 0xCF6AC219u, 0xA1E40CA8u, 0x8461B6C7u, 0xC223F910u, 0xE7A6437Fu,
    0x89288DCEu, 0xACAD37A1u, 0x543510ACu, 0x71B0AAC3u, 0x1F3E6472u, 0x3ABBDE1Du,
    0x850AB25Fu, 0xA08F0830u, 0xCE01C681u, 0xEB847CEEu, 0x131C5BE3u, 0x3699E18Cu,
    0x58172F3Du, 0x7D929552u, 0x4C716F8Eu, 0x69F4D5E1u, 0x077A1B50u, 0x22FFA13Fu,
    0xDA678632u, 0xFFE23C5Du, 0x916CF2ECu, 0xB4E94883u, 0x0B5824C1u, 0x2EDD9EAEu,
    0x4053501Fu, 0x65D6EA70u, 0x9D4ECD7Du, 0xB8CB7712u, 0xD645B9A3u, 0xF3C003CCu,
    0x5AC1260Du, 0x7F449C62u, 0x11CA52D3u, 0x344FE8BCu, 0xCCD7CFB1u, 0xE95275DEu,
    0x87DCBB6Fu, 0xA2590100u, 0x1DE86D42u, 0x386DD72Du, 0x56E3199Cu, 0x7366A3F3u,
    0x8BFE84FEu, 0xAE7B3E91u, 0xC0F5F020u, 0xE5704A4Fu, 0xD493B093u, 0xF1160AFCu,
    0x9F98C44Du, 0xBA1D7E22u, 0x4285592Fu, 0x6700E340u, 0x098E2DF1u, 0x2C0B979Eu,
    0x93BAFBDCu, 0xB63F41B3u, 0xD8B18F02u, 0xFD34356Du, 0x05AC1260u, 0x2029A80Fu,
    0x4EA766BEu, 0x6B22DCD1u, 0x2D609306u, 0x08E52969u, 0x666BE7D8u, 0x43EE5DB7u,
    0xBB767ABAu, 0x9EF3C0D5u, 0xF07D0E64u, 0xD5F8B40Bu, 0x6A49D849u, 0x4FCC6226u,
    0x2142AC97u, 0x04C716F8u, 0xFC5F31F5u, 0xD9DA8B9Au, 0xB754452Bu, 0x92D1FF44u,
    0xA3320598u, 0x86B7BFF7u, 0xE8397146u, 0xCDBCCB29u, 0x3524EC24u, 0x10A1564Bu,
    0x7E2F98FAu, 0x5BAA2295u, 0xE41B4ED7u, 0xC19EF4B8u, 0xAF103A09u, 0x8A958066u,
    0x720DA76Bu, 0x57881D04u, 0x3906D3B5u, 0x1C8369DAu,
};
inline uint32_t crcChunkTableLinear(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kChunkTableLinear[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

} // namespace ath::audio
