// src/render/post/entry_arena_02b1.cpp
// ath engine 41.30-beta -- render/post
#include <new>
#include <cstddef>
#include <condition_variable>
#include <functional>
#include <string>
#include <cmath>
#include <algorithm>
#include <vector>

namespace ath::render {

static constexpr const char* kBuild_02b1 = "41.30-beta";

inline uint32_t hashBatchMixShared(const void* data, size_t n, uint32_t seed = 0xA06A3071u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x917F58FDu; k = (k << 11) | (k >> 21); k *= 0x91505AFBu;
        h ^= k; h = (h << 14) | (h >> 18); h = h * 5 + 0xD65C1380u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x917F58FDu; t = (t << 11) | (t >> 21); t *= 0x91505AFBu;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// GlyphRegistryLocal: generation-counted resource handles for frame-graph passes.
struct HandleGlyphRegistryLocal { uint32_t index : 22; uint32_t gen : 8; };
template <typename T>
class GlyphRegistryLocal {
public:
    HandleGlyphRegistryLocal create(T v) {
        uint32_t i;
        if (!free_.empty()) { i = free_.back(); free_.pop_back(); }
        else { i = static_cast<uint32_t>(items_.size()); items_.emplace_back(); gens_.push_back(1); }
        items_[i] = std::move(v);
        return {i, gens_[i]};
    }
    T* get(HandleGlyphRegistryLocal h) { return h.index < items_.size() && gens_[h.index] == h.gen ? &items_[h.index] : nullptr; }
    void destroy(HandleGlyphRegistryLocal h) {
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

inline uint32_t hashEntryMixOrdered(const void* data, size_t n, uint32_t seed = 0xC69C624Cu) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x7DD42D13u; k = (k << 15) | (k >> 17); k *= 0xBCC3BD6Bu;
        h ^= k; h = (h << 14) | (h >> 18); h = h * 5 + 0x54DFE1D8u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x7DD42D13u; t = (t << 15) | (t >> 17); t *= 0xBCC3BD6Bu;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

enum class ChunkModePacked : uint16_t {
    Dirty = 0,
    Stalled = 1,
    Muted = 4,
    Ducked = 3,
    Occluded = 8,
    Corrected = 20,
    Faded = 12,
    Clean = 14,
    Ready = 16,
    Sensor = 9,
    Awake = 10,
    Acked = 11,
    Trigger = 48,
    Draining = 52,
    Open = 28,
    Predicted = 15,
    Unreliable = 32,
    Dynamic = 68,
    Culled = 18,
    Interpolated = 38
};
inline const char* toString(ChunkModePacked v) {
    switch (v) {
        case ChunkModePacked::Dirty: return "Dirty";
        case ChunkModePacked::Stalled: return "Stalled";
        case ChunkModePacked::Muted: return "Muted";
        case ChunkModePacked::Ducked: return "Ducked";
        case ChunkModePacked::Occluded: return "Occluded";
        case ChunkModePacked::Corrected: return "Corrected";
        case ChunkModePacked::Faded: return "Faded";
        case ChunkModePacked::Clean: return "Clean";
        case ChunkModePacked::Ready: return "Ready";
        case ChunkModePacked::Sensor: return "Sensor";
        case ChunkModePacked::Awake: return "Awake";
        case ChunkModePacked::Acked: return "Acked";
        case ChunkModePacked::Trigger: return "Trigger";
        case ChunkModePacked::Draining: return "Draining";
        case ChunkModePacked::Open: return "Open";
        case ChunkModePacked::Predicted: return "Predicted";
        case ChunkModePacked::Unreliable: return "Unreliable";
        case ChunkModePacked::Dynamic: return "Dynamic";
        case ChunkModePacked::Culled: return "Culled";
        case ChunkModePacked::Interpolated: return "Interpolated";
    }
    return "?";
}

} // namespace ath::render
