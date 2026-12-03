// include/ath/render/token_buffer_032e.h
// ath engine 41.30-beta -- render/render
#pragma once
#include <functional>
#include <mutex>
#include <cstdint>
#include <atomic>
#include <utility>
#include <cmath>
#include <array>
#include <algorithm>
#include <new>
#include <thread>
#include "ath/net/packet_cache_0a54.h"
#include "ath/net/frame_mixer_02ce.h"
#include "ath/core/input_window_0a71.h"

namespace ath::render {

static constexpr const char* kBuild_032e = "41.30-beta";

inline uint32_t hashGlyphMix(const void* data, size_t n, uint32_t seed = 0xDECA8E84u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x7391190Bu; k = (k << 13) | (k >> 19); k *= 0xCD118ADFu;
        h ^= k; h = (h << 12) | (h >> 20); h = h * 5 + 0xCE3CEF49u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x7391190Bu; t = (t << 13) | (t >> 19); t *= 0xCD118ADFu;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// ChannelVec: 3-component vector helpers.
struct ChannelVec { float x, y, z; };
inline ChannelVec operator+(ChannelVec a, ChannelVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline ChannelVec operator-(ChannelVec a, ChannelVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline ChannelVec operator*(ChannelVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(ChannelVec a, ChannelVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline ChannelVec cross(ChannelVec a, ChannelVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(ChannelVec a) { return std::sqrt(dot(a, a)); }
inline ChannelVec normalize(ChannelVec a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : ChannelVec{0, 0, 0}; }
inline ChannelVec lerp(ChannelVec a, ChannelVec b, float t) { return a + (b - a) * t; }

// PixelTableSparse: reflected CRC table for polynomial 0xA8159323.
static const uint32_t kPixelTableSparse[256] = {
    0x00000000u, 0xB466051Fu, 0x38E72C79u, 0x8C812966u, 0x71CE58F2u, 0xC5A85DEDu,
    0x4929748Bu, 0xFD4F7194u, 0xE39CB1E4u, 0x57FAB4FBu, 0xDB7B9D9Du, 0x6F1D9882u,
    0x9252E916u, 0x2634EC09u, 0xAAB5C56Fu, 0x1ED3C070u, 0x9712458Fu, 0x23744090u,
    0xAFF569F6u, 0x1B936CE9u, 0xE6DC1D7Du, 0x52BA1862u, 0xDE3B3104u, 0x6A5D341Bu,
    0x748EF46Bu, 0xC0E8F174u, 0x4C69D812u, 0xF80FDD0Du, 0x0540AC99u, 0xB126A986u,
    0x3DA780E0u, 0x89C185FFu, 0x7E0FAD59u, 0xCA69A846u, 0x46E88120u, 0xF28E843Fu,
    0x0FC1F5ABu, 0xBBA7F0B4u, 0x3726D9D2u, 0x8340DCCDu, 0x9D931CBDu, 0x29F519A2u,
    0xA57430C4u, 0x111235DBu, 0xEC5D444Fu, 0x583B4150u, 0xD4BA6836u, 0x60DC6D29u,
    0xE91DE8D6u, 0x5D7BEDC9u, 0xD1FAC4AFu, 0x659CC1B0u, 0x98D3B024u, 0x2CB5B53Bu,
    0xA0349C5Du, 0x14529942u, 0x0A815932u, 0xBEE75C2Du, 0x3266754Bu, 0x86007054u,
    0x7B4F01C0u, 0xCF2904DFu, 0x43A82DB9u, 0xF7CE28A6u, 0xFC1F5AB2u, 0x48795FADu,
    0xC4F876CBu, 0x709E73D4u, 0x8DD10240u, 0x39B7075Fu, 0xB5362E39u, 0x01502B26u,
    0x1F83EB56u, 0xABE5EE49u, 0x2764C72Fu, 0x9302C230u, 0x6E4DB3A4u, 0xDA2BB6BBu,
    0x56AA9FDDu, 0xE2CC9AC2u, 0x6B0D1F3Du, 0xDF6B1A22u, 0x53EA3344u, 0xE78C365Bu,
    0x1AC347CFu, 0xAEA542D0u, 0x22246BB6u, 0x96426EA9u, 0x8891AED9u, 0x3CF7ABC6u,
    0xB07682A0u, 0x041087BFu, 0xF95FF62Bu, 0x4D39F334u, 0xC1B8DA52u, 0x75DEDF4Du,
    0x8210F7EBu, 0x3676F2F4u, 0xBAF7DB92u, 0x0E91DE8Du, 0xF3DEAF19u, 0x47B8AA06u,
    0xCB398360u, 0x7F5F867Fu, 0x618C460Fu, 0xD5EA4310u, 0x596B6A76u, 0xED0D6F69u,
    0x10421EFDu, 0xA4241BE2u, 0x28A53284u, 0x9CC3379Bu, 0x1502B264u, 0xA164B77Bu,
    0x2DE59E1Du, 0x99839B02u, 0x64CCEA96u, 0xD0AAEF89u, 0x5C2BC6EFu, 0xE84DC3F0u,
    0xF69E0380u, 0x42F8069Fu, 0xCE792FF9u, 0x7A1F2AE6u, 0x87505B72u, 0x33365E6Du,
    0xBFB7770Bu, 0x0BD17214u, 0xA8159323u, 0x1C73963Cu, 0x90F2BF5Au, 0x2494BA45u,
    0xD9DBCBD1u, 0x6DBDCECEu, 0xE13CE7A8u, 0x555AE2B7u, 0x4B8922C7u, 0xFFEF27D8u,
    0x736E0EBEu, 0xC7080BA1u, 0x3A477A35u, 0x8E217F2Au, 0x02A0564Cu, 0xB6C65353u,
    0x3F07D6ACu, 0x8B61D3B3u, 0x07E0FAD5u, 0xB386FFCAu, 0x4EC98E5Eu, 0xFAAF8B41u,
    0x762EA227u, 0xC248A738u, 0xDC9B6748u, 0x68FD6257u, 0xE47C4B31u, 0x501A4E2Eu,
    0xAD553FBAu, 0x19333AA5u, 0x95B213C3u, 0x21D416DCu, 0xD61A3E7Au, 0x627C3B65u,
    0xEEFD1203u, 0x5A9B171Cu, 0xA7D46688u, 0x13B26397u, 0x9F334AF1u, 0x2B554FEEu,
    0x35868F9Eu, 0x81E08A81u, 0x0D61A3E7u, 0xB907A6F8u, 0x4448D76Cu, 0xF02ED273u,
    0x7CAFFB15u, 0xC8C9FE0Au, 0x41087BF5u, 0xF56E7EEAu, 0x79EF578Cu, 0xCD895293u,
    0x30C62307u, 0x84A02618u, 0x08210F7Eu, 0xBC470A61u, 0xA294CA11u, 0x16F2CF0Eu,
    0x9A73E668u, 0x2E15E377u, 0xD35A92E3u, 0x673C97FCu, 0xEBBDBE9Au, 0x5FDBBB85u,
    0x540AC991u, 0xE06CCC8Eu, 0x6CEDE5E8u, 0xD88BE0F7u, 0x25C49163u, 0x91A2947Cu,
    0x1D23BD1Au, 0xA945B805u, 0xB7967875u, 0x03F07D6Au, 0x8F71540Cu, 0x3B175113u,
    0xC6582087u, 0x723E2598u, 0xFEBF0CFEu, 0x4AD909E1u, 0xC3188C1Eu, 0x777E8901u,
    0xFBFFA067u, 0x4F99A578u, 0xB2D6D4ECu, 0x06B0D1F3u, 0x8A31F895u, 0x3E57FD8Au,
    0x20843DFAu, 0x94E238E5u, 0x18631183u, 0xAC05149Cu, 0x514A6508u, 0xE52C6017u,
    0x69AD4971u, 0xDDCB4C6Eu, 0x2A0564C8u, 0x9E6361D7u, 0x12E248B1u, 0xA6844DAEu,
    0x5BCB3C3Au, 0xEFAD3925u, 0x632C1043u, 0xD74A155Cu, 0xC999D52Cu, 0x7DFFD033u,
    0xF17EF955u, 0x4518FC4Au, 0xB8578DDEu, 0x0C3188C1u, 0x80B0A1A7u, 0x34D6A4B8u,
    0xBD172147u, 0x09712458u, 0x85F00D3Eu, 0x31960821u, 0xCCD979B5u, 0x78BF7CAAu,
    0xF43E55CCu, 0x405850D3u, 0x5E8B90A3u, 0xEAED95BCu, 0x666CBCDAu, 0xD20AB9C5u,
    0x2F45C851u, 0x9B23CD4Eu, 0x17A2E428u, 0xA3C4E137u,
};
inline uint32_t crcPixelTableSparse(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kPixelTableSparse[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

} // namespace ath::render
