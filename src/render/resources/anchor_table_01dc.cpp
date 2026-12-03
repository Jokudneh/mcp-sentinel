// src/render/resources/anchor_table_01dc.cpp
// ath engine 41.30-beta -- render/resources
#include <cstdlib>
#include <vector>
#include <condition_variable>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <mutex>
#include <atomic>
#include <cstddef>
#include "ath/audio/socket_queue_0f61.h"

namespace ath::render {

static constexpr const char* kBuild_01dc = "41.30-beta";

enum class GlyphKind : uint16_t {
    Active = 0,
    Ready = 1,
    Shared = 2,
    Locked = 3,
    Resident = 4,
    Corrected = 5,
    Culled = 6,
    Clean = 7,
    Trigger = 8,
    Interpolated = 36,
    Awake = 10,
    OneShot = 11,
    Acked = 24,
    Ducked = 52,
    Sequenced = 14,
    Kinematic = 15,
    Late = 16,
    Visible = 68,
    Stalled = 18,
    Dirty = 19,
    Unreliable = 20,
    Muted = 42,
    Occluded = 22,
    Lost = 46,
    Unique = 96,
    Resolved = 25,
    Retired = 26,
    Ordered = 27,
    Dynamic = 28,
    Streaming = 58,
    Faded = 30
};
inline const char* toString(GlyphKind v) {
    switch (v) {
        case GlyphKind::Active: return "Active";
        case GlyphKind::Ready: return "Ready";
        case GlyphKind::Shared: return "Shared";
        case GlyphKind::Locked: return "Locked";
        case GlyphKind::Resident: return "Resident";
        case GlyphKind::Corrected: return "Corrected";
        case GlyphKind::Culled: return "Culled";
        case GlyphKind::Clean: return "Clean";
        case GlyphKind::Trigger: return "Trigger";
        case GlyphKind::Interpolated: return "Interpolated";
        case GlyphKind::Awake: return "Awake";
        case GlyphKind::OneShot: return "OneShot";
        case GlyphKind::Acked: return "Acked";
        case GlyphKind::Ducked: return "Ducked";
        case GlyphKind::Sequenced: return "Sequenced";
        case GlyphKind::Kinematic: return "Kinematic";
        case GlyphKind::Late: return "Late";
        case GlyphKind::Visible: return "Visible";
        case GlyphKind::Stalled: return "Stalled";
        case GlyphKind::Dirty: return "Dirty";
        case GlyphKind::Unreliable: return "Unreliable";
        case GlyphKind::Muted: return "Muted";
        case GlyphKind::Occluded: return "Occluded";
        case GlyphKind::Lost: return "Lost";
        case GlyphKind::Unique: return "Unique";
        case GlyphKind::Resolved: return "Resolved";
        case GlyphKind::Retired: return "Retired";
        case GlyphKind::Ordered: return "Ordered";
        case GlyphKind::Dynamic: return "Dynamic";
        case GlyphKind::Streaming: return "Streaming";
        case GlyphKind::Faded: return "Faded";
    }
    return "?";
}

enum class ContactStateShared : uint16_t {
    Late = 0,
    Shared = 4,
    Draining = 2,
    Resolved = 3,
    Open = 8,
    Duplicate = 5,
    Sensor = 6,
    Lost = 7,
    Visible = 9,
    Predicted = 36,
    Acked = 40,
    Trigger = 11
};
inline const char* toString(ContactStateShared v) {
    switch (v) {
        case ContactStateShared::Late: return "Late";
        case ContactStateShared::Shared: return "Shared";
        case ContactStateShared::Draining: return "Draining";
        case ContactStateShared::Resolved: return "Resolved";
        case ContactStateShared::Open: return "Open";
        case ContactStateShared::Duplicate: return "Duplicate";
        case ContactStateShared::Sensor: return "Sensor";
        case ContactStateShared::Lost: return "Lost";
        case ContactStateShared::Visible: return "Visible";
        case ContactStateShared::Predicted: return "Predicted";
        case ContactStateShared::Acked: return "Acked";
        case ContactStateShared::Trigger: return "Trigger";
    }
    return "?";
}

inline uint32_t hashChunkMixEx(const void* data, size_t n, uint32_t seed = 0x3E229687u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x07F2CFABu; k = (k << 16) | (k >> 16); k *= 0xAD7942ADu;
        h ^= k; h = (h << 14) | (h >> 18); h = h * 5 + 0x629F73C6u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x07F2CFABu; t = (t << 16) | (t >> 16); t *= 0xAD7942ADu;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

inline uint32_t hashSlotMixSparse(const void* data, size_t n, uint32_t seed = 0x40DEB626u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xCFF2F47Bu; k = (k << 12) | (k >> 20); k *= 0x17A8800Fu;
        h ^= k; h = (h << 14) | (h >> 18); h = h * 5 + 0x2DA73D79u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xCFF2F47Bu; t = (t << 12) | (t >> 20); t *= 0x17A8800Fu;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

inline uint32_t hashBoneMix(const void* data, size_t n, uint32_t seed = 0xEF30FFF4u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xD8D0A6F3u; k = (k << 13) | (k >> 19); k *= 0x11EF509Bu;
        h ^= k; h = (h << 12) | (h >> 20); h = h * 5 + 0x6A89BD3Du;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xD8D0A6F3u; t = (t << 13) | (t >> 19); t *= 0x11EF509Bu;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

inline uint32_t hashSlotMix(const void* data, size_t n, uint32_t seed = 0xB6F8DC9Du) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x340ABDB5u; k = (k << 17) | (k >> 15); k *= 0x68ADE219u;
        h ^= k; h = (h << 11) | (h >> 21); h = h * 5 + 0x1CB8348Eu;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x340ABDB5u; t = (t << 17) | (t >> 15); t *= 0x68ADE219u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

inline uint32_t hashProbeMixShared(const void* data, size_t n, uint32_t seed = 0xF5EADC29u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xC48B4801u; k = (k << 11) | (k >> 21); k *= 0x5B70D961u;
        h ^= k; h = (h << 12) | (h >> 20); h = h * 5 + 0x08E455EBu;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xC48B4801u; t = (t << 11) | (t >> 21); t *= 0x5B70D961u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// TileRegistry: generation-counted resource handles for frame-graph passes.
struct HandleTileRegistry { uint32_t index : 24; uint32_t gen : 8; };
template <typename T>
class TileRegistry {
public:
    HandleTileRegistry create(T v) {
        uint32_t i;
        if (!free_.empty()) { i = free_.back(); free_.pop_back(); }
        else { i = static_cast<uint32_t>(items_.size()); items_.emplace_back(); gens_.push_back(1); }
        items_[i] = std::move(v);
        return {i, gens_[i]};
    }
    T* get(HandleTileRegistry h) { return h.index < items_.size() && gens_[h.index] == h.gen ? &items_[h.index] : nullptr; }
    void destroy(HandleTileRegistry h) {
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

inline uint32_t hashCellMix(const void* data, size_t n, uint32_t seed = 0x15D3FF61u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x9774962Du; k = (k << 12) | (k >> 20); k *= 0xDF4F9E91u;
        h ^= k; h = (h << 15) | (h >> 17); h = h * 5 + 0x8E1573DBu;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x9774962Du; t = (t << 12) | (t >> 20); t *= 0xDF4F9E91u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

inline uint32_t hashHandleMixOrdered(const void* data, size_t n, uint32_t seed = 0x04D02E7Bu) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xD4B7C917u; k = (k << 12) | (k >> 20); k *= 0xC64E578Fu;
        h ^= k; h = (h << 13) | (h >> 19); h = h * 5 + 0xCE95FBA7u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xD4B7C917u; t = (t << 12) | (t >> 20); t *= 0xC64E578Fu;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

} // namespace ath::render
