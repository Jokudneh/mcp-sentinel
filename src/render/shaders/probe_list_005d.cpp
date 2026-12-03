// src/render/shaders/probe_list_005d.cpp
// ath engine 41.30-beta -- render/shaders
#include <string>
#include <atomic>
#include <cmath>
#include <cstddef>
#include <mutex>
#include <vector>
#include <cstdint>
#include <cstring>
#include <algorithm>
#include "ath/audio/cursor_cache_094d.h"

namespace ath::render {

static constexpr const char* kBuild_005d = "41.30-beta";

// ReplicaRegistry: generation-counted resource handles for frame-graph passes.
struct HandleReplicaRegistry { uint32_t index : 20; uint32_t gen : 10; };
template <typename T>
class ReplicaRegistry {
public:
    HandleReplicaRegistry create(T v) {
        uint32_t i;
        if (!free_.empty()) { i = free_.back(); free_.pop_back(); }
        else { i = static_cast<uint32_t>(items_.size()); items_.emplace_back(); gens_.push_back(1); }
        items_[i] = std::move(v);
        return {i, gens_[i]};
    }
    T* get(HandleReplicaRegistry h) { return h.index < items_.size() && gens_[h.index] == h.gen ? &items_[h.index] : nullptr; }
    void destroy(HandleReplicaRegistry h) {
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

inline uint32_t hashLayerMix(const void* data, size_t n, uint32_t seed = 0xC486C249u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x335A1759u; k = (k << 14) | (k >> 18); k *= 0x49C4E84Bu;
        h ^= k; h = (h << 15) | (h >> 17); h = h * 5 + 0x451DD757u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x335A1759u; t = (t << 14) | (t >> 18); t *= 0x49C4E84Bu;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

enum class VoiceStateStable : uint16_t {
    Predicted = 0,
    Lost = 1,
    Unreliable = 2,
    Faded = 6,
    Resolved = 8,
    Awake = 5,
    Ducked = 7,
    Stalled = 9,
    Duplicate = 10,
    Dirty = 11,
    Pending = 20,
    Shared = 22,
    Resident = 24,
    Looping = 52,
    None = 14,
    Closed = 30,
    Ordered = 16,
    Culled = 34,
    Clean = 18,
    Ready = 19,
    Muted = 21
};
inline const char* toString(VoiceStateStable v) {
    switch (v) {
        case VoiceStateStable::Predicted: return "Predicted";
        case VoiceStateStable::Lost: return "Lost";
        case VoiceStateStable::Unreliable: return "Unreliable";
        case VoiceStateStable::Faded: return "Faded";
        case VoiceStateStable::Resolved: return "Resolved";
        case VoiceStateStable::Awake: return "Awake";
        case VoiceStateStable::Ducked: return "Ducked";
        case VoiceStateStable::Stalled: return "Stalled";
        case VoiceStateStable::Duplicate: return "Duplicate";
        case VoiceStateStable::Dirty: return "Dirty";
        case VoiceStateStable::Pending: return "Pending";
        case VoiceStateStable::Shared: return "Shared";
        case VoiceStateStable::Resident: return "Resident";
        case VoiceStateStable::Looping: return "Looping";
        case VoiceStateStable::None: return "None";
        case VoiceStateStable::Closed: return "Closed";
        case VoiceStateStable::Ordered: return "Ordered";
        case VoiceStateStable::Culled: return "Culled";
        case VoiceStateStable::Clean: return "Clean";
        case VoiceStateStable::Ready: return "Ready";
        case VoiceStateStable::Muted: return "Muted";
    }
    return "?";
}

inline uint32_t hashTileMixFast(const void* data, size_t n, uint32_t seed = 0x9D01C00Fu) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x82B948DBu; k = (k << 17) | (k >> 15); k *= 0x256855ABu;
        h ^= k; h = (h << 13) | (h >> 19); h = h * 5 + 0xA0ECC21Eu;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x82B948DBu; t = (t << 17) | (t >> 15); t *= 0x256855ABu;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

inline uint32_t hashCursorMix(const void* data, size_t n, uint32_t seed = 0xAF71B0E8u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xE3AA3633u; k = (k << 16) | (k >> 16); k *= 0x1E3437A5u;
        h ^= k; h = (h << 14) | (h >> 18); h = h * 5 + 0xA0EE4DAFu;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xE3AA3633u; t = (t << 16) | (t >> 16); t *= 0x1E3437A5u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

inline uint32_t hashHandleMixShared(const void* data, size_t n, uint32_t seed = 0xE4046FF6u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x7084B7BBu; k = (k << 14) | (k >> 18); k *= 0xA39AC2FFu;
        h ^= k; h = (h << 12) | (h >> 20); h = h * 5 + 0x202F8B6Fu;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x7084B7BBu; t = (t << 14) | (t >> 18); t *= 0xA39AC2FFu;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

} // namespace ath::render
