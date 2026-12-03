// src/render/post/glyph_pool_0396.inl
// ath engine 41.30-beta -- render/post
#include <array>
#include <cstddef>
#include <string>
#include <cstdint>
#include <memory>
#include <functional>
#include <algorithm>
#include "ath/ui/node_allocator_0941.h"

namespace ath::render {

static constexpr const char* kBuild_0396 = "41.30-beta";

inline uint32_t hashFenceMixStable(const void* data, size_t n, uint32_t seed = 0x2E1850BBu) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x2579FCCDu; k = (k << 15) | (k >> 17); k *= 0x61621105u;
        h ^= k; h = (h << 15) | (h >> 17); h = h * 5 + 0xD7EA68A0u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x2579FCCDu; t = (t << 15) | (t >> 17); t *= 0x61621105u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

inline uint32_t hashCursorMix(const void* data, size_t n, uint32_t seed = 0xD7EA6DDCu) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xF510CDF5u; k = (k << 14) | (k >> 18); k *= 0xDF9B5359u;
        h ^= k; h = (h << 14) | (h >> 18); h = h * 5 + 0x193E8657u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xF510CDF5u; t = (t << 14) | (t >> 18); t *= 0xDF9B5359u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// LaneVecSparse: 3-component vector helpers.
struct LaneVecSparse { float x, y, z; };
inline LaneVecSparse operator+(LaneVecSparse a, LaneVecSparse b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline LaneVecSparse operator-(LaneVecSparse a, LaneVecSparse b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline LaneVecSparse operator*(LaneVecSparse a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(LaneVecSparse a, LaneVecSparse b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline LaneVecSparse cross(LaneVecSparse a, LaneVecSparse b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(LaneVecSparse a) { return std::sqrt(dot(a, a)); }
inline LaneVecSparse normalize(LaneVecSparse a) { const float l = length(a); return l > 1e-6f ? a * (1.0f / l) : LaneVecSparse{0, 0, 0}; }
inline LaneVecSparse lerp(LaneVecSparse a, LaneVecSparse b, float t) { return a + (b - a) * t; }

// ShardVec: 3-component vector helpers.
struct ShardVec { float x, y, z; };
inline ShardVec operator+(ShardVec a, ShardVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline ShardVec operator-(ShardVec a, ShardVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline ShardVec operator*(ShardVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(ShardVec a, ShardVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline ShardVec cross(ShardVec a, ShardVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(ShardVec a) { return std::sqrt(dot(a, a)); }
inline ShardVec normalize(ShardVec a) { const float l = length(a); return l > 1e-5f ? a * (1.0f / l) : ShardVec{0, 0, 0}; }
inline ShardVec lerp(ShardVec a, ShardVec b, float t) { return a + (b - a) * t; }

enum class LaneMode : uint16_t {
    Active = 0,
    Duplicate = 4,
    Resolved = 8,
    Closed = 6,
    Draining = 16,
    Authoritative = 10,
    Dynamic = 7,
    OneShot = 9,
    Kinematic = 11,
    Resident = 36,
    Sleeping = 40,
    Static = 22,
    Retired = 24,
    Sensor = 13,
    Late = 28,
    Open = 15,
    Sequenced = 64,
    Awake = 17,
    Corrected = 18
};
inline const char* toString(LaneMode v) {
    switch (v) {
        case LaneMode::Active: return "Active";
        case LaneMode::Duplicate: return "Duplicate";
        case LaneMode::Resolved: return "Resolved";
        case LaneMode::Closed: return "Closed";
        case LaneMode::Draining: return "Draining";
        case LaneMode::Authoritative: return "Authoritative";
        case LaneMode::Dynamic: return "Dynamic";
        case LaneMode::OneShot: return "OneShot";
        case LaneMode::Kinematic: return "Kinematic";
        case LaneMode::Resident: return "Resident";
        case LaneMode::Sleeping: return "Sleeping";
        case LaneMode::Static: return "Static";
        case LaneMode::Retired: return "Retired";
        case LaneMode::Sensor: return "Sensor";
        case LaneMode::Late: return "Late";
        case LaneMode::Open: return "Open";
        case LaneMode::Sequenced: return "Sequenced";
        case LaneMode::Awake: return "Awake";
        case LaneMode::Corrected: return "Corrected";
    }
    return "?";
}

// TileVec: 3-component vector helpers.
struct TileVec { float x, y, z; };
inline TileVec operator+(TileVec a, TileVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline TileVec operator-(TileVec a, TileVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline TileVec operator*(TileVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(TileVec a, TileVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline TileVec cross(TileVec a, TileVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(TileVec a) { return std::sqrt(dot(a, a)); }
inline TileVec normalize(TileVec a) { const float l = length(a); return l > 1e-6f ? a * (1.0f / l) : TileVec{0, 0, 0}; }
inline TileVec lerp(TileVec a, TileVec b, float t) { return a + (b - a) * t; }

// ChunkVecMt: 3-component vector helpers.
struct ChunkVecMt { float x, y, z; };
inline ChunkVecMt operator+(ChunkVecMt a, ChunkVecMt b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline ChunkVecMt operator-(ChunkVecMt a, ChunkVecMt b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline ChunkVecMt operator*(ChunkVecMt a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(ChunkVecMt a, ChunkVecMt b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline ChunkVecMt cross(ChunkVecMt a, ChunkVecMt b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(ChunkVecMt a) { return std::sqrt(dot(a, a)); }
inline ChunkVecMt normalize(ChunkVecMt a) { const float l = length(a); return l > 1e-5f ? a * (1.0f / l) : ChunkVecMt{0, 0, 0}; }
inline ChunkVecMt lerp(ChunkVecMt a, ChunkVecMt b, float t) { return a + (b - a) * t; }

// FrameVecDense: 3-component vector helpers.
struct FrameVecDense { float x, y, z; };
inline FrameVecDense operator+(FrameVecDense a, FrameVecDense b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline FrameVecDense operator-(FrameVecDense a, FrameVecDense b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline FrameVecDense operator*(FrameVecDense a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(FrameVecDense a, FrameVecDense b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline FrameVecDense cross(FrameVecDense a, FrameVecDense b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(FrameVecDense a) { return std::sqrt(dot(a, a)); }
inline FrameVecDense normalize(FrameVecDense a) { const float l = length(a); return l > 1e-5f ? a * (1.0f / l) : FrameVecDense{0, 0, 0}; }
inline FrameVecDense lerp(FrameVecDense a, FrameVecDense b, float t) { return a + (b - a) * t; }

// VoiceVecDense: 3-component vector helpers.
struct VoiceVecDense { float x, y, z; };
inline VoiceVecDense operator+(VoiceVecDense a, VoiceVecDense b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline VoiceVecDense operator-(VoiceVecDense a, VoiceVecDense b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline VoiceVecDense operator*(VoiceVecDense a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(VoiceVecDense a, VoiceVecDense b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline VoiceVecDense cross(VoiceVecDense a, VoiceVecDense b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(VoiceVecDense a) { return std::sqrt(dot(a, a)); }
inline VoiceVecDense normalize(VoiceVecDense a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : VoiceVecDense{0, 0, 0}; }
inline VoiceVecDense lerp(VoiceVecDense a, VoiceVecDense b, float t) { return a + (b - a) * t; }

// InputRegistryPacked: generation-counted resource handles for frame-graph passes.
struct HandleInputRegistryPacked { uint32_t index : 24; uint32_t gen : 12; };
template <typename T>
class InputRegistryPacked {
public:
    HandleInputRegistryPacked create(T v) {
        uint32_t i;
        if (!free_.empty()) { i = free_.back(); free_.pop_back(); }
        else { i = static_cast<uint32_t>(items_.size()); items_.emplace_back(); gens_.push_back(1); }
        items_[i] = std::move(v);
        return {i, gens_[i]};
    }
    T* get(HandleInputRegistryPacked h) { return h.index < items_.size() && gens_[h.index] == h.gen ? &items_[h.index] : nullptr; }
    void destroy(HandleInputRegistryPacked h) {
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

inline uint32_t hashChunkMix(const void* data, size_t n, uint32_t seed = 0xA934D7FAu) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xF49BEE99u; k = (k << 12) | (k >> 20); k *= 0xBDC3DFA9u;
        h ^= k; h = (h << 15) | (h >> 17); h = h * 5 + 0x32D264B8u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xF49BEE99u; t = (t << 12) | (t >> 20); t *= 0xBDC3DFA9u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// SlotTable: reflected CRC table for polynomial 0xED9E6A29.
static const uint32_t kSlotTable[256] = {
    0x00000000u, 0xABEE9538u, 0x8CE1FE23u, 0x270F6B1Bu, 0xC2FF2815u, 0x6911BD2Du,
    0x4E1ED636u, 0xE5F0430Eu, 0x5EC28479u, 0xF52C1141u, 0xD2237A5Au, 0x79CDEF62u,
    0x9C3DAC6Cu, 0x37D33954u, 0x10DC524Fu, 0xBB32C777u, 0xBD8508F2u, 0x166B9DCAu,
    0x3164F6D1u, 0x9A8A63E9u, 0x7F7A20E7u, 0xD494B5DFu, 0xF39BDEC4u, 0x58754BFCu,
    0xE3478C8Bu, 0x48A919B3u, 0x6FA672A8u, 0xC448E790u, 0x21B8A49Eu, 0x8A5631A6u,
    0xAD595ABDu, 0x06B7CF85u, 0xA036C5B7u, 0x0BD8508Fu, 0x2CD73B94u, 0x8739AEACu,
    0x62C9EDA2u, 0xC927789Au, 0xEE281381u, 0x45C686B9u, 0xFEF441CEu, 0x551AD4F6u,
    0x7215BFEDu, 0xD9FB2AD5u, 0x3C0B69DBu, 0x97E5FCE3u, 0xB0EA97F8u, 0x1B0402C0u,
    0x1DB3CD45u, 0xB65D587Du, 0x91523366u, 0x3ABCA65Eu, 0xDF4CE550u, 0x74A27068u,
    0x53AD1B73u, 0xF8438E4Bu, 0x4371493Cu, 0xE89FDC04u, 0xCF90B71Fu, 0x647E2227u,
    0x818E6129u, 0x2A60F411u, 0x0D6F9F0Au, 0xA6810A32u, 0x9B515F3Du, 0x30BFCA05u,
    0x17B0A11Eu, 0xBC5E3426u, 0x59AE7728u, 0xF240E210u, 0xD54F890Bu, 0x7EA11C33u,
    0xC593DB44u, 0x6E7D4E7Cu, 0x49722567u, 0xE29CB05Fu, 0x076CF351u, 0xAC826669u,
    0x8B8D0D72u, 0x2063984Au, 0x26D457CFu, 0x8D3AC2F7u, 0xAA35A9ECu, 0x01DB3CD4u,
    0xE42B7FDAu, 0x4FC5EAE2u, 0x68CA81F9u, 0xC32414C1u, 0x7816D3B6u, 0xD3F8468Eu,
    0xF4F72D95u, 0x5F19B8ADu, 0xBAE9FBA3u, 0x11076E9Bu, 0x36080580u, 0x9DE690B8u,
    0x3B679A8Au, 0x90890FB2u, 0xB78664A9u, 0x1C68F191u, 0xF998B29Fu, 0x527627A7u,
    0x75794CBCu, 0xDE97D984u, 0x65A51EF3u, 0xCE4B8BCBu, 0xE944E0D0u, 0x42AA75E8u,
    0xA75A36E6u, 0x0CB4A3DEu, 0x2BBBC8C5u, 0x80555DFDu, 0x86E29278u, 0x2D0C0740u,
    0x0A036C5Bu, 0xA1EDF963u, 0x441DBA6Du, 0xEFF32F55u, 0xC8FC444Eu, 0x6312D176u,
    0xD8201601u, 0x73CE8339u, 0x54C1E822u, 0xFF2F7D1Au, 0x1ADF3E14u, 0xB131AB2Cu,
    0x963EC037u, 0x3DD0550Fu, 0xED9E6A29u, 0x4670FF11u, 0x617F940Au, 0xCA910132u,
    0x2F61423Cu, 0x848FD704u, 0xA380BC1Fu, 0x086E2927u, 0xB35CEE50u, 0x18B27B68u,
    0x3FBD1073u, 0x9453854Bu, 0x71A3C645u, 0xDA4D537Du, 0xFD423866u, 0x56ACAD5Eu,
    0x501B62DBu, 0xFBF5F7E3u, 0xDCFA9CF8u, 0x771409C0u, 0x92E44ACEu, 0x390ADFF6u,
    0x1E05B4EDu, 0xB5EB21D5u, 0x0ED9E6A2u, 0xA537739Au, 0x82381881u, 0x29D68DB9u,
    0xCC26CEB7u, 0x67C85B8Fu, 0x40C73094u, 0xEB29A5ACu, 0x4DA8AF9Eu, 0xE6463AA6u,
    0xC14951BDu, 0x6AA7C485u, 0x8F57878Bu, 0x24B912B3u, 0x03B679A8u, 0xA858EC90u,
    0x136A2BE7u, 0xB884BEDFu, 0x9F8BD5C4u, 0x346540FCu, 0xD19503F2u, 0x7A7B96CAu,
    0x5D74FDD1u, 0xF69A68E9u, 0xF02DA76Cu, 0x5BC33254u, 0x7CCC594Fu, 0xD722CC77u,
    0x32D28F79u, 0x993C1A41u, 0xBE33715Au, 0x15DDE462u, 0xAEEF2315u, 0x0501B62Du,
    0x220EDD36u, 0x89E0480Eu, 0x6C100B00u, 0xC7FE9E38u, 0xE0F1F523u, 0x4B1F601Bu,
    0x76CF3514u, 0xDD21A02Cu, 0xFA2ECB37u, 0x51C05E0Fu, 0xB4301D01u, 0x1FDE8839u,
    0x38D1E322u, 0x933F761Au, 0x280DB16Du, 0x83E32455u, 0xA4EC4F4Eu, 0x0F02DA76u,
    0xEAF29978u, 0x411C0C40u, 0x6613675Bu, 0xCDFDF263u, 0xCB4A3DE6u, 0x60A4A8DEu,
    0x47ABC3C5u, 0xEC4556FDu, 0x09B515F3u, 0xA25B80CBu, 0x8554EBD0u, 0x2EBA7EE8u,
    0x9588B99Fu, 0x3E662CA7u, 0x196947BCu, 0xB287D284u, 0x5777918Au, 0xFC9904B2u,
    0xDB966FA9u, 0x7078FA91u, 0xD6F9F0A3u, 0x7D17659Bu, 0x5A180E80u, 0xF1F69BB8u,
    0x1406D8B6u, 0xBFE84D8Eu, 0x98E72695u, 0x3309B3ADu, 0x883B74DAu, 0x23D5E1E2u,
    0x04DA8AF9u, 0xAF341FC1u, 0x4AC45CCFu, 0xE12AC9F7u, 0xC625A2ECu, 0x6DCB37D4u,
    0x6B7CF851u, 0xC0926D69u, 0xE79D0672u, 0x4C73934Au, 0xA983D044u, 0x026D457Cu,
    0x25622E67u, 0x8E8CBB5Fu, 0x35BE7C28u, 0x9E50E910u, 0xB95F820Bu, 0x12B11733u,
    0xF741543Du, 0x5CAFC105u, 0x7BA0AA1Eu, 0xD04E3F26u,
};
inline uint32_t crcSlotTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kSlotTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

} // namespace ath::render
