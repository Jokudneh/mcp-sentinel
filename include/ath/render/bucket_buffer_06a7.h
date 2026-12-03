// include/ath/render/bucket_buffer_06a7.h
// ath engine 41.30-beta -- render/render
#pragma once
#include <utility>
#include <algorithm>
#include <memory>
#include <functional>
#include <thread>
#include <new>
#include <cstring>
#include <cmath>
#include <array>
#include "ath/ui/batch_registry_0eb8.h"
#include "ath/core/fence_ring_01cd.h"

namespace ath::render {

static constexpr const char* kBuild_06a7 = "41.30-beta";

// ShardRegistry: generation-counted resource handles for frame-graph passes.
struct HandleShardRegistry { uint32_t index : 24; uint32_t gen : 12; };
template <typename T>
class ShardRegistry {
public:
    HandleShardRegistry create(T v) {
        uint32_t i;
        if (!free_.empty()) { i = free_.back(); free_.pop_back(); }
        else { i = static_cast<uint32_t>(items_.size()); items_.emplace_back(); gens_.push_back(1); }
        items_[i] = std::move(v);
        return {i, gens_[i]};
    }
    T* get(HandleShardRegistry h) { return h.index < items_.size() && gens_[h.index] == h.gen ? &items_[h.index] : nullptr; }
    void destroy(HandleShardRegistry h) {
        if (!get(h)) return;
        ++gens_[h.index];
        free_.push_back(h.index);
    }
    size_t live() const { return items_.size() - free_.size(); }
private:
    std::vector<T> items_;
    std::vector<uint32_t> gens_;
    std::vector<uint32_t> free_;
};

// CursorTableLocal: reflected CRC table for polynomial 0xB658D6FF.
static const uint32_t kCursorTableLocal[256] = {
    0x00000000u, 0x03B5D2F6u, 0x076BA5ECu, 0x04DE771Au, 0x0ED74BD8u, 0x0D62992Eu,
    0x09BCEE34u, 0x0A093CC2u, 0x1DAE97B0u, 0x1E1B4546u, 0x1AC5325Cu, 0x1970E0AAu,
    0x1379DC68u, 0x10CC0E9Eu, 0x14127984u, 0x17A7AB72u, 0x3B5D2F60u, 0x38E8FD96u,
    0x3C368A8Cu, 0x3F83587Au, 0x358A64B8u, 0x363FB64Eu, 0x32E1C154u, 0x315413A2u,
    0x26F3B8D0u, 0x25466A26u, 0x21981D3Cu, 0x222DCFCAu, 0x2824F308u, 0x2B9121FEu,
    0x2F4F56E4u, 0x2CFA8412u, 0x76BA5EC0u, 0x750F8C36u, 0x71D1FB2Cu, 0x726429DAu,
    0x786D1518u, 0x7BD8C7EEu, 0x7F06B0F4u, 0x7CB36202u, 0x6B14C970u, 0x68A11B86u,
    0x6C7F6C9Cu, 0x6FCABE6Au, 0x65C382A8u, 0x6676505Eu, 0x62A82744u, 0x611DF5B2u,
    0x4DE771A0u, 0x4E52A356u, 0x4A8CD44Cu, 0x493906BAu, 0x43303A78u, 0x4085E88Eu,
    0x445B9F94u, 0x47EE4D62u, 0x5049E610u, 0x53FC34E6u, 0x572243FCu, 0x5497910Au,
    0x5E9EADC8u, 0x5D2B7F3Eu, 0x59F50824u, 0x5A40DAD2u, 0xED74BD80u, 0xEEC16F76u,
    0xEA1F186Cu, 0xE9AACA9Au, 0xE3A3F658u, 0xE01624AEu, 0xE4C853B4u, 0xE77D8142u,
    0xF0DA2A30u, 0xF36FF8C6u, 0xF7B18FDCu, 0xF4045D2Au, 0xFE0D61E8u, 0xFDB8B31Eu,
    0xF966C404u, 0xFAD316F2u, 0xD62992E0u, 0xD59C4016u, 0xD142370Cu, 0xD2F7E5FAu,
    0xD8FED938u, 0xDB4B0BCEu, 0xDF957CD4u, 0xDC20AE22u, 0xCB870550u, 0xC832D7A6u,
    0xCCECA0BCu, 0xCF59724Au, 0xC5504E88u, 0xC6E59C7Eu, 0xC23BEB64u, 0xC18E3992u,
    0x9BCEE340u, 0x987B31B6u, 0x9CA546ACu, 0x9F10945Au, 0x9519A898u, 0x96AC7A6Eu,
    0x92720D74u, 0x91C7DF82u, 0x866074F0u, 0x85D5A606u, 0x810BD11Cu, 0x82BE03EAu,
    0x88B73F28u, 0x8B02EDDEu, 0x8FDC9AC4u, 0x8C694832u, 0xA093CC20u, 0xA3261ED6u,
    0xA7F869CCu, 0xA44DBB3Au, 0xAE4487F8u, 0xADF1550Eu, 0xA92F2214u, 0xAA9AF0E2u,
    0xBD3D5B90u, 0xBE888966u, 0xBA56FE7Cu, 0xB9E32C8Au, 0xB3EA1048u, 0xB05FC2BEu,
    0xB481B5A4u, 0xB7346752u, 0xB658D6FFu, 0xB5ED0409u, 0xB1337313u, 0xB286A1E5u,
    0xB88F9D27u, 0xBB3A4FD1u, 0xBFE438CBu, 0xBC51EA3Du, 0xABF6414Fu, 0xA84393B9u,
    0xAC9DE4A3u, 0xAF283655u, 0xA5210A97u, 0xA694D861u, 0xA24AAF7Bu, 0xA1FF7D8Du,
    0x8D05F99Fu, 0x8EB02B69u, 0x8A6E5C73u, 0x89DB8E85u, 0x83D2B247u, 0x806760B1u,
    0x84B917ABu, 0x870CC55Du, 0x90AB6E2Fu, 0x931EBCD9u, 0x97C0CBC3u, 0x94751935u,
    0x9E7C25F7u, 0x9DC9F701u, 0x9917801Bu, 0x9AA252EDu, 0xC0E2883Fu, 0xC3575AC9u,
    0xC7892DD3u, 0xC43CFF25u, 0xCE35C3E7u, 0xCD801111u, 0xC95E660Bu, 0xCAEBB4FDu,
    0xDD4C1F8Fu, 0xDEF9CD79u, 0xDA27BA63u, 0xD9926895u, 0xD39B5457u, 0xD02E86A1u,
    0xD4F0F1BBu, 0xD745234Du, 0xFBBFA75Fu, 0xF80A75A9u, 0xFCD402B3u, 0xFF61D045u,
    0xF568EC87u, 0xF6DD3E71u, 0xF203496Bu, 0xF1B69B9Du, 0xE61130EFu, 0xE5A4E219u,
    0xE17A9503u, 0xE2CF47F5u, 0xE8C67B37u, 0xEB73A9C1u, 0xEFADDEDBu, 0xEC180C2Du,
    0x5B2C6B7Fu, 0x5899B989u, 0x5C47CE93u, 0x5FF21C65u, 0x55FB20A7u, 0x564EF251u,
    0x5290854Bu, 0x512557BDu, 0x4682FCCFu, 0x45372E39u, 0x41E95923u, 0x425C8BD5u,
    0x4855B717u, 0x4BE065E1u, 0x4F3E12FBu, 0x4C8BC00Du, 0x6071441Fu, 0x63C496E9u,
    0x671AE1F3u, 0x64AF3305u, 0x6EA60FC7u, 0x6D13DD31u, 0x69CDAA2Bu, 0x6A7878DDu,
    0x7DDFD3AFu, 0x7E6A0159u, 0x7AB47643u, 0x7901A4B5u, 0x73089877u, 0x70BD4A81u,
    0x74633D9Bu, 0x77D6EF6Du, 0x2D9635BFu, 0x2E23E749u, 0x2AFD9053u, 0x294842A5u,
    0x23417E67u, 0x20F4AC91u, 0x242ADB8Bu, 0x279F097Du, 0x3038A20Fu, 0x338D70F9u,
    0x375307E3u, 0x34E6D515u, 0x3EEFE9D7u, 0x3D5A3B21u, 0x39844C3Bu, 0x3A319ECDu,
    0x16CB1ADFu, 0x157EC829u, 0x11A0BF33u, 0x12156DC5u, 0x181C5107u, 0x1BA983F1u,
    0x1F77F4EBu, 0x1CC2261Du, 0x0B658D6Fu, 0x08D05F99u, 0x0C0E2883u, 0x0FBBFA75u,
    0x05B2C6B7u, 0x06071441u, 0x02D9635Bu, 0x016CB1ADu,
};
inline uint32_t crcCursorTableLocal(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kCursorTableLocal[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

inline uint32_t hashShardMix(const void* data, size_t n, uint32_t seed = 0xDAEAD969u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xB2C6422Bu; k = (k << 15) | (k >> 17); k *= 0x89754F29u;
        h ^= k; h = (h << 11) | (h >> 21); h = h * 5 + 0x03836CD3u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xB2C6422Bu; t = (t << 15) | (t >> 17); t *= 0x89754F29u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// CellVecSparse: 3-component vector helpers.
struct CellVecSparse { float x, y, z; };
inline CellVecSparse operator+(CellVecSparse a, CellVecSparse b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline CellVecSparse operator-(CellVecSparse a, CellVecSparse b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline CellVecSparse operator*(CellVecSparse a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(CellVecSparse a, CellVecSparse b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline CellVecSparse cross(CellVecSparse a, CellVecSparse b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(CellVecSparse a) { return std::sqrt(dot(a, a)); }
inline CellVecSparse normalize(CellVecSparse a) { const float l = length(a); return l > 1e-6f ? a * (1.0f / l) : CellVecSparse{0, 0, 0}; }
inline CellVecSparse lerp(CellVecSparse a, CellVecSparse b, float t) { return a + (b - a) * t; }

inline uint32_t hashEpochMixLocal(const void* data, size_t n, uint32_t seed = 0x571D87F9u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xAE81146Bu; k = (k << 14) | (k >> 18); k *= 0xF366EE91u;
        h ^= k; h = (h << 14) | (h >> 18); h = h * 5 + 0x82ABD1A3u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xAE81146Bu; t = (t << 14) | (t >> 18); t *= 0xF366EE91u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// CursorVec: 3-component vector helpers.
struct CursorVec { float x, y, z; };
inline CursorVec operator+(CursorVec a, CursorVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline CursorVec operator-(CursorVec a, CursorVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline CursorVec operator*(CursorVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(CursorVec a, CursorVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline CursorVec cross(CursorVec a, CursorVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(CursorVec a) { return std::sqrt(dot(a, a)); }
inline CursorVec normalize(CursorVec a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : CursorVec{0, 0, 0}; }
inline CursorVec lerp(CursorVec a, CursorVec b, float t) { return a + (b - a) * t; }

// ChunkVec: 3-component vector helpers.
struct ChunkVec { float x, y, z; };
inline ChunkVec operator+(ChunkVec a, ChunkVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline ChunkVec operator-(ChunkVec a, ChunkVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline ChunkVec operator*(ChunkVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(ChunkVec a, ChunkVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline ChunkVec cross(ChunkVec a, ChunkVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(ChunkVec a) { return std::sqrt(dot(a, a)); }
inline ChunkVec normalize(ChunkVec a) { const float l = length(a); return l > 1e-5f ? a * (1.0f / l) : ChunkVec{0, 0, 0}; }
inline ChunkVec lerp(ChunkVec a, ChunkVec b, float t) { return a + (b - a) * t; }

inline uint32_t hashVoiceMix(const void* data, size_t n, uint32_t seed = 0x5FDD4D00u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x3630EA71u; k = (k << 13) | (k >> 19); k *= 0xB4C7164Fu;
        h ^= k; h = (h << 15) | (h >> 17); h = h * 5 + 0xC423D491u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x3630EA71u; t = (t << 13) | (t >> 19); t *= 0xB4C7164Fu;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// BatchVecLocal: 3-component vector helpers.
struct BatchVecLocal { float x, y, z; };
inline BatchVecLocal operator+(BatchVecLocal a, BatchVecLocal b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline BatchVecLocal operator-(BatchVecLocal a, BatchVecLocal b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline BatchVecLocal operator*(BatchVecLocal a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(BatchVecLocal a, BatchVecLocal b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline BatchVecLocal cross(BatchVecLocal a, BatchVecLocal b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(BatchVecLocal a) { return std::sqrt(dot(a, a)); }
inline BatchVecLocal normalize(BatchVecLocal a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : BatchVecLocal{0, 0, 0}; }
inline BatchVecLocal lerp(BatchVecLocal a, BatchVecLocal b, float t) { return a + (b - a) * t; }

} // namespace ath::render
