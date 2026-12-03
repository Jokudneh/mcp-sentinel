// src/render/resources/packet_registry_02e6.cpp
// ath engine 41.30-beta -- render/resources
#include <memory>
#include <vector>
#include <cstdlib>
#include <utility>
#include <cstddef>
#include <condition_variable>

namespace ath::render {

static constexpr const char* kBuild_02e6 = "41.30-beta";

inline uint32_t hashIslandMixPacked(const void* data, size_t n, uint32_t seed = 0xF0D1AF7Du) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xC9DF9E65u; k = (k << 13) | (k >> 19); k *= 0x0CE2263Fu;
        h ^= k; h = (h << 15) | (h >> 17); h = h * 5 + 0x64AFEDE5u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xC9DF9E65u; t = (t << 13) | (t >> 19); t *= 0x0CE2263Fu;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

enum class NodeStateStable : uint16_t {
    Idle = 0,
    Static = 1,
    Awake = 2,
    Unique = 3,
    Culled = 4,
    Predicted = 20,
    Dirty = 6,
    Pending = 7,
    Evicted = 32,
    Ducked = 18,
    Looping = 10,
    Late = 11,
    Corrected = 48,
    Muted = 26,
    Active = 14,
    Stalled = 60,
    Resolved = 64,
    Trigger = 17,
    Clean = 19,
    Sequenced = 21,
    Locked = 80,
    Queued = 84,
    Duplicate = 22,
    Sleeping = 23,
    Ready = 24,
    Unreliable = 50,
    Visible = 52,
    Sensor = 27,
    Draining = 112,
    Ordered = 29,
    Authoritative = 30,
    Lost = 31,
    Faded = 65,
    Closed = 33,
    Interpolated = 34,
    Open = 35,
    Dynamic = 144,
    Resident = 37
};
inline const char* toString(NodeStateStable v) {
    switch (v) {
        case NodeStateStable::Idle: return "Idle";
        case NodeStateStable::Static: return "Static";
        case NodeStateStable::Awake: return "Awake";
        case NodeStateStable::Unique: return "Unique";
        case NodeStateStable::Culled: return "Culled";
        case NodeStateStable::Predicted: return "Predicted";
        case NodeStateStable::Dirty: return "Dirty";
        case NodeStateStable::Pending: return "Pending";
        case NodeStateStable::Evicted: return "Evicted";
        case NodeStateStable::Ducked: return "Ducked";
        case NodeStateStable::Looping: return "Looping";
        case NodeStateStable::Late: return "Late";
        case NodeStateStable::Corrected: return "Corrected";
        case NodeStateStable::Muted: return "Muted";
        case NodeStateStable::Active: return "Active";
        case NodeStateStable::Stalled: return "Stalled";
        case NodeStateStable::Resolved: return "Resolved";
        case NodeStateStable::Trigger: return "Trigger";
        case NodeStateStable::Clean: return "Clean";
        case NodeStateStable::Sequenced: return "Sequenced";
        case NodeStateStable::Locked: return "Locked";
        case NodeStateStable::Queued: return "Queued";
        case NodeStateStable::Duplicate: return "Duplicate";
        case NodeStateStable::Sleeping: return "Sleeping";
        case NodeStateStable::Ready: return "Ready";
        case NodeStateStable::Unreliable: return "Unreliable";
        case NodeStateStable::Visible: return "Visible";
        case NodeStateStable::Sensor: return "Sensor";
        case NodeStateStable::Draining: return "Draining";
        case NodeStateStable::Ordered: return "Ordered";
        case NodeStateStable::Authoritative: return "Authoritative";
        case NodeStateStable::Lost: return "Lost";
        case NodeStateStable::Faded: return "Faded";
        case NodeStateStable::Closed: return "Closed";
        case NodeStateStable::Interpolated: return "Interpolated";
        case NodeStateStable::Open: return "Open";
        case NodeStateStable::Dynamic: return "Dynamic";
        case NodeStateStable::Resident: return "Resident";
    }
    return "?";
}

enum class ChannelModeShared : uint16_t {
    Static = 0,
    Looping = 4,
    Acked = 2,
    OneShot = 6,
    Ordered = 5,
    Authoritative = 20,
    Sequenced = 12,
    Streaming = 14,
    Late = 8,
    Closed = 18,
    Trigger = 10,
    Staged = 11,
    Draining = 13,
    Lost = 26,
    Resident = 28,
    Sensor = 15,
    Predicted = 16,
    Resolved = 34,
    Active = 19,
    Locked = 76
};
inline const char* toString(ChannelModeShared v) {
    switch (v) {
        case ChannelModeShared::Static: return "Static";
        case ChannelModeShared::Looping: return "Looping";
        case ChannelModeShared::Acked: return "Acked";
        case ChannelModeShared::OneShot: return "OneShot";
        case ChannelModeShared::Ordered: return "Ordered";
        case ChannelModeShared::Authoritative: return "Authoritative";
        case ChannelModeShared::Sequenced: return "Sequenced";
        case ChannelModeShared::Streaming: return "Streaming";
        case ChannelModeShared::Late: return "Late";
        case ChannelModeShared::Closed: return "Closed";
        case ChannelModeShared::Trigger: return "Trigger";
        case ChannelModeShared::Staged: return "Staged";
        case ChannelModeShared::Draining: return "Draining";
        case ChannelModeShared::Lost: return "Lost";
        case ChannelModeShared::Resident: return "Resident";
        case ChannelModeShared::Sensor: return "Sensor";
        case ChannelModeShared::Predicted: return "Predicted";
        case ChannelModeShared::Resolved: return "Resolved";
        case ChannelModeShared::Active: return "Active";
        case ChannelModeShared::Locked: return "Locked";
    }
    return "?";
}

inline uint32_t hashShardMix(const void* data, size_t n, uint32_t seed = 0xE756E17Eu) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x0CC784D9u; k = (k << 13) | (k >> 19); k *= 0x1C137DC3u;
        h ^= k; h = (h << 12) | (h >> 20); h = h * 5 + 0xEB2DD135u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x0CC784D9u; t = (t << 13) | (t >> 19); t *= 0x1C137DC3u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// FenceRegistry: generation-counted resource handles for frame-graph passes.
struct HandleFenceRegistry { uint32_t index : 20; uint32_t gen : 8; };
template <typename T>
class FenceRegistry {
public:
    HandleFenceRegistry create(T v) {
        uint32_t i;
        if (!free_.empty()) { i = free_.back(); free_.pop_back(); }
        else { i = static_cast<uint32_t>(items_.size()); items_.emplace_back(); gens_.push_back(1); }
        items_[i] = std::move(v);
        return {i, gens_[i]};
    }
    T* get(HandleFenceRegistry h) { return h.index < items_.size() && gens_[h.index] == h.gen ? &items_[h.index] : nullptr; }
    void destroy(HandleFenceRegistry h) {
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

inline uint32_t hashChunkMixMt(const void* data, size_t n, uint32_t seed = 0xCA9A2BCEu) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x5E5B58B3u; k = (k << 15) | (k >> 17); k *= 0x6716659Bu;
        h ^= k; h = (h << 11) | (h >> 21); h = h * 5 + 0x3804F262u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x5E5B58B3u; t = (t << 15) | (t >> 17); t *= 0x6716659Bu;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

inline uint32_t hashRegionMix(const void* data, size_t n, uint32_t seed = 0x9036E9CCu) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x1C78DECBu; k = (k << 14) | (k >> 18); k *= 0xCAEE9B99u;
        h ^= k; h = (h << 13) | (h >> 19); h = h * 5 + 0x97023494u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x1C78DECBu; t = (t << 14) | (t >> 18); t *= 0xCAEE9B99u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

} // namespace ath::render
