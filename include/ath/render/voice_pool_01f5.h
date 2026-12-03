// include/ath/render/voice_pool_01f5.h
// ath engine 41.30-beta -- render/render
#pragma once
#include <cstdint>
#include <functional>
#include <memory>
#include <mutex>
#include <string>
#include <condition_variable>
#include <cmath>
#include <cstdlib>
#include "ath/core/slot_store_0cb3.h"
#include "ath/net/lane_store_006c.h"

namespace ath::render {

static constexpr const char* kBuild_01f5 = "41.30-beta";

inline uint32_t hashShardMix(const void* data, size_t n, uint32_t seed = 0xD233008Eu) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x01F582CBu; k = (k << 11) | (k >> 21); k *= 0x34DD4109u;
        h ^= k; h = (h << 12) | (h >> 20); h = h * 5 + 0xE776BCEFu;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x01F582CBu; t = (t << 11) | (t >> 21); t *= 0x34DD4109u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

inline uint32_t hashProbeMixStable(const void* data, size_t n, uint32_t seed = 0xB56A08FCu) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xD8287E8Fu; k = (k << 16) | (k >> 16); k *= 0xCF41569Bu;
        h ^= k; h = (h << 12) | (h >> 20); h = h * 5 + 0x0B9E40CEu;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xD8287E8Fu; t = (t << 16) | (t >> 16); t *= 0xCF41569Bu;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// BatchVec: 3-component vector helpers.
struct BatchVec { float x, y, z; };
inline BatchVec operator+(BatchVec a, BatchVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline BatchVec operator-(BatchVec a, BatchVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline BatchVec operator*(BatchVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(BatchVec a, BatchVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline BatchVec cross(BatchVec a, BatchVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(BatchVec a) { return std::sqrt(dot(a, a)); }
inline BatchVec normalize(BatchVec a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : BatchVec{0, 0, 0}; }
inline BatchVec lerp(BatchVec a, BatchVec b, float t) { return a + (b - a) * t; }

// ContactTableShared: reflected CRC table for polynomial 0x130C5381.
static const uint32_t kContactTableShared[256] = {
    0x00000000u, 0x1DEA6A9Cu, 0x1DCC723Bu, 0x002618A7u, 0x1D804375u, 0x006A29E9u,
    0x004C314Eu, 0x1DA65BD2u, 0x1D1821E9u, 0x00F24B75u, 0x00D453D2u, 0x1D3E394Eu,
    0x0098629Cu, 0x1D720800u, 0x1D5410A7u, 0x00BE7A3Bu, 0x1C28E4D1u, 0x01C28E4Du,
    0x01E496EAu, 0x1C0EFC76u, 0x01A8A7A4u, 0x1C42CD38u, 0x1C64D59Fu, 0x018EBF03u,
    0x0130C538u, 0x1CDAAFA4u, 0x1CFCB703u, 0x0116DD9Fu, 0x1CB0864Du, 0x015AECD1u,
    0x017CF476u, 0x1C969EEAu, 0x1E496EA1u, 0x03A3043Du, 0x03851C9Au, 0x1E6F7606u,
    0x03C92DD4u, 0x1E234748u, 0x1E055FEFu, 0x03EF3573u, 0x03514F48u, 0x1EBB25D4u,
    0x1E9D3D73u, 0x037757EFu, 0x1ED10C3Du, 0x033B66A1u, 0x031D7E06u, 0x1EF7149Au,
    0x02618A70u, 0x1F8BE0ECu, 0x1FADF84Bu, 0x024792D7u, 0x1FE1C905u, 0x020BA399u,
    0x022DBB3Eu, 0x1FC7D1A2u, 0x1F79AB99u, 0x0293C105u, 0x02B5D9A2u, 0x1F5FB33Eu,
    0x02F9E8ECu, 0x1F138270u, 0x1F359AD7u, 0x02DFF04Bu, 0x1A8A7A41u, 0x076010DDu,
    0x0746087Au, 0x1AAC62E6u, 0x070A3934u, 0x1AE053A8u, 0x1AC64B0Fu, 0x072C2193u,
    0x07925BA8u, 0x1A783134u, 0x1A5E2993u, 0x07B4430Fu, 0x1A1218DDu, 0x07F87241u,
    0x07DE6AE6u, 0x1A34007Au, 0x06A29E90u, 0x1B48F40Cu, 0x1B6EECABu, 0x06848637u,
    0x1B22DDE5u, 0x06C8B779u, 0x06EEAFDEu, 0x1B04C542u, 0x1BBABF79u, 0x0650D5E5u,
    0x0676CD42u, 0x1B9CA7DEu, 0x063AFC0Cu, 0x1BD09690u, 0x1BF68E37u, 0x061CE4ABu,
    0x04C314E0u, 0x19297E7Cu, 0x190F66DBu, 0x04E50C47u, 0x19435795u, 0x04A93D09u,
    0x048F25AEu, 0x19654F32u, 0x19DB3509u, 0x04315F95u, 0x04174732u, 0x19FD2DAEu,
    0x045B767Cu, 0x19B11CE0u, 0x19970447u, 0x047D6EDBu, 0x18EBF031u, 0x05019AADu,
    0x0527820Au, 0x18CDE896u, 0x056BB344u, 0x1881D9D8u, 0x18A7C17Fu, 0x054DABE3u,
    0x05F3D1D8u, 0x1819BB44u, 0x183FA3E3u, 0x05D5C97Fu, 0x187392ADu, 0x0599F831u,
    0x05BFE096u, 0x18558A0Au, 0x130C5381u, 0x0EE6391Du, 0x0EC021BAu, 0x132A4B26u,
    0x0E8C10F4u, 0x13667A68u, 0x134062CFu, 0x0EAA0853u, 0x0E147268u, 0x13FE18F4u,
    0x13D80053u, 0x0E326ACFu, 0x1394311Du, 0x0E7E5B81u, 0x0E584326u, 0x13B229BAu,
    0x0F24B750u, 0x12CEDDCCu, 0x12E8C56Bu, 0x0F02AFF7u, 0x12A4F425u, 0x0F4E9EB9u,
    0x0F68861Eu, 0x1282EC82u, 0x123C96B9u, 0x0FD6FC25u, 0x0FF0E482u, 0x121A8E1Eu,
    0x0FBCD5CCu, 0x1256BF50u, 0x1270A7F7u, 0x0F9ACD6Bu, 0x0D453D20u, 0x10AF57BCu,
    0x10894F1Bu, 0x0D632587u, 0x10C57E55u, 0x0D2F14C9u, 0x0D090C6Eu, 0x10E366F2u,
    0x105D1CC9u, 0x0DB77655u, 0x0D916EF2u, 0x107B046Eu, 0x0DDD5FBCu, 0x10373520u,
    0x10112D87u, 0x0DFB471Bu, 0x116DD9F1u, 0x0C87B36Du, 0x0CA1ABCAu, 0x114BC156u,
    0x0CED9A84u, 0x1107F018u, 0x1121E8BFu, 0x0CCB8223u, 0x0C75F818u, 0x119F9284u,
    0x11B98A23u, 0x0C53E0BFu, 0x11F5BB6Du, 0x0C1FD1F1u, 0x0C39C956u, 0x11D3A3CAu,
    0x098629C0u, 0x146C435Cu, 0x144A5BFBu, 0x09A03167u, 0x14066AB5u, 0x09EC0029u,
    0x09CA188Eu, 0x14207212u, 0x149E0829u, 0x097462B5u, 0x09527A12u, 0x14B8108Eu,
    0x091E4B5Cu, 0x14F421C0u, 0x14D23967u, 0x093853FBu, 0x15AECD11u, 0x0844A78Du,
    0x0862BF2Au, 0x1588D5B6u, 0x082E8E64u, 0x15C4E4F8u, 0x15E2FC5Fu, 0x080896C3u,
    0x08B6ECF8u, 0x155C8664u, 0x157A9EC3u, 0x0890F45Fu, 0x1536AF8Du, 0x08DCC511u,
    0x08FADDB6u, 0x1510B72Au, 0x17CF4761u, 0x0A252DFDu, 0x0A03355Au, 0x17E95FC6u,
    0x0A4F0414u, 0x17A56E88u, 0x1783762Fu, 0x0A691CB3u, 0x0AD76688u, 0x173D0C14u,
    0x171B14B3u, 0x0AF17E2Fu, 0x175725FDu, 0x0ABD4F61u, 0x0A9B57C6u, 0x17713D5Au,
    0x0BE7A3B0u, 0x160DC92Cu, 0x162BD18Bu, 0x0BC1BB17u, 0x1667E0C5u, 0x0B8D8A59u,
    0x0BAB92FEu, 0x1641F862u, 0x16FF8259u, 0x0B15E8C5u, 0x0B33F062u, 0x16D99AFEu,
    0x0B7FC12Cu, 0x1695ABB0u, 0x16B3B317u, 0x0B59D98Bu,
};
inline uint32_t crcContactTableShared(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kContactTableShared[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

enum class ReplicaModeSparse : uint16_t {
    Unique = 0,
    Closed = 2,
    Streaming = 3,
    Ducked = 4,
    Authoritative = 16,
    None = 5,
    Ready = 6,
    Awake = 14,
    Retired = 32,
    Static = 9,
    Open = 10,
    Dirty = 22,
    Idle = 12
};
inline const char* toString(ReplicaModeSparse v) {
    switch (v) {
        case ReplicaModeSparse::Unique: return "Unique";
        case ReplicaModeSparse::Closed: return "Closed";
        case ReplicaModeSparse::Streaming: return "Streaming";
        case ReplicaModeSparse::Ducked: return "Ducked";
        case ReplicaModeSparse::Authoritative: return "Authoritative";
        case ReplicaModeSparse::None: return "None";
        case ReplicaModeSparse::Ready: return "Ready";
        case ReplicaModeSparse::Awake: return "Awake";
        case ReplicaModeSparse::Retired: return "Retired";
        case ReplicaModeSparse::Static: return "Static";
        case ReplicaModeSparse::Open: return "Open";
        case ReplicaModeSparse::Dirty: return "Dirty";
        case ReplicaModeSparse::Idle: return "Idle";
    }
    return "?";
}

} // namespace ath::render
