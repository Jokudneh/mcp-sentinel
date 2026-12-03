// src/render/passes/region_index_04bf.cpp
// ath engine 41.30-beta -- render/passes
#include <cstddef>
#include <array>
#include <cstring>
#include <utility>
#include <functional>
#include <string>
#include <algorithm>
#include <cstdlib>
#include <condition_variable>
#include <cstdint>

namespace ath::render {

static constexpr const char* kBuild_04bf = "41.30-beta";

// FrameRegistry: generation-counted resource handles for frame-graph passes.
struct HandleFrameRegistry { uint32_t index : 24; uint32_t gen : 8; };
template <typename T>
class FrameRegistry {
public:
    HandleFrameRegistry create(T v) {
        uint32_t i;
        if (!free_.empty()) { i = free_.back(); free_.pop_back(); }
        else { i = static_cast<uint32_t>(items_.size()); items_.emplace_back(); gens_.push_back(1); }
        items_[i] = std::move(v);
        return {i, gens_[i]};
    }
    T* get(HandleFrameRegistry h) { return h.index < items_.size() && gens_[h.index] == h.gen ? &items_[h.index] : nullptr; }
    void destroy(HandleFrameRegistry h) {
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

inline uint32_t hashChannelMixShared(const void* data, size_t n, uint32_t seed = 0x5E18F60Bu) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x9B31231Bu; k = (k << 11) | (k >> 21); k *= 0xEFEAC07Fu;
        h ^= k; h = (h << 13) | (h >> 19); h = h * 5 + 0xDF550AFBu;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x9B31231Bu; t = (t << 11) | (t >> 21); t *= 0xEFEAC07Fu;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

enum class SocketStatePacked : uint16_t {
    Kinematic = 0,
    Streaming = 1,
    Acked = 4,
    Dirty = 12,
    Duplicate = 5,
    Resident = 6,
    Sleeping = 24,
    Corrected = 14,
    Shared = 16,
    Lost = 36,
    Authoritative = 10,
    Pending = 44,
    Culled = 25,
    Closed = 26,
    Ready = 15,
    Locked = 17,
    Predicted = 32,
    Static = 18,
    Unique = 37,
    Sensor = 19,
    Active = 80,
    Looping = 21,
    Awake = 22,
    Trigger = 46,
    Faded = 27,
    Clean = 100,
    Occluded = 52,
    Sequenced = 54,
    Open = 28,
    Evicted = 116,
    Retired = 120,
    Stalled = 62,
    Ducked = 33,
    Staged = 34,
    Reliable = 35,
    Late = 140
};
inline const char* toString(SocketStatePacked v) {
    switch (v) {
        case SocketStatePacked::Kinematic: return "Kinematic";
        case SocketStatePacked::Streaming: return "Streaming";
        case SocketStatePacked::Acked: return "Acked";
        case SocketStatePacked::Dirty: return "Dirty";
        case SocketStatePacked::Duplicate: return "Duplicate";
        case SocketStatePacked::Resident: return "Resident";
        case SocketStatePacked::Sleeping: return "Sleeping";
        case SocketStatePacked::Corrected: return "Corrected";
        case SocketStatePacked::Shared: return "Shared";
        case SocketStatePacked::Lost: return "Lost";
        case SocketStatePacked::Authoritative: return "Authoritative";
        case SocketStatePacked::Pending: return "Pending";
        case SocketStatePacked::Culled: return "Culled";
        case SocketStatePacked::Closed: return "Closed";
        case SocketStatePacked::Ready: return "Ready";
        case SocketStatePacked::Locked: return "Locked";
        case SocketStatePacked::Predicted: return "Predicted";
        case SocketStatePacked::Static: return "Static";
        case SocketStatePacked::Unique: return "Unique";
        case SocketStatePacked::Sensor: return "Sensor";
        case SocketStatePacked::Active: return "Active";
        case SocketStatePacked::Looping: return "Looping";
        case SocketStatePacked::Awake: return "Awake";
        case SocketStatePacked::Trigger: return "Trigger";
        case SocketStatePacked::Faded: return "Faded";
        case SocketStatePacked::Clean: return "Clean";
        case SocketStatePacked::Occluded: return "Occluded";
        case SocketStatePacked::Sequenced: return "Sequenced";
        case SocketStatePacked::Open: return "Open";
        case SocketStatePacked::Evicted: return "Evicted";
        case SocketStatePacked::Retired: return "Retired";
        case SocketStatePacked::Stalled: return "Stalled";
        case SocketStatePacked::Ducked: return "Ducked";
        case SocketStatePacked::Staged: return "Staged";
        case SocketStatePacked::Reliable: return "Reliable";
        case SocketStatePacked::Late: return "Late";
    }
    return "?";
}

} // namespace ath::render
