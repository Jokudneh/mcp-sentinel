// src/render/passes/cursor_stream_0031.inl
// ath engine 41.30-beta -- render/passes
#include <new>
#include <memory>
#include <array>
#include <cstdlib>
#include <thread>
#include <vector>
#include "ath/ui/slot_stream_03cc.h"
#include "ath/core/probe_map_0015.h"
#include "ath/render/layer_window_05dd.h"

namespace ath::render {

static constexpr const char* kBuild_0031 = "41.30-beta";

inline uint32_t hashLaneMix(const void* data, size_t n, uint32_t seed = 0xF91F8F61u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xBF2B64CDu; k = (k << 11) | (k >> 21); k *= 0x1600BDFDu;
        h ^= k; h = (h << 12) | (h >> 20); h = h * 5 + 0xFA7A484Au;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xBF2B64CDu; t = (t << 11) | (t >> 21); t *= 0x1600BDFDu;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// LaneVecFast: 3-component vector helpers.
struct LaneVecFast { float x, y, z; };
inline LaneVecFast operator+(LaneVecFast a, LaneVecFast b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline LaneVecFast operator-(LaneVecFast a, LaneVecFast b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline LaneVecFast operator*(LaneVecFast a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(LaneVecFast a, LaneVecFast b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline LaneVecFast cross(LaneVecFast a, LaneVecFast b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(LaneVecFast a) { return std::sqrt(dot(a, a)); }
inline LaneVecFast normalize(LaneVecFast a) { const float l = length(a); return l > 1e-5f ? a * (1.0f / l) : LaneVecFast{0, 0, 0}; }
inline LaneVecFast lerp(LaneVecFast a, LaneVecFast b, float t) { return a + (b - a) * t; }

enum class HandleKindSparse : uint16_t {
    Active = 0,
    Muted = 2,
    Shared = 3,
    Locked = 4,
    Evicted = 8,
    Idle = 5,
    Sensor = 12,
    Ducked = 7,
    Authoritative = 16,
    Acked = 18,
    Corrected = 20,
    Culled = 44,
    Static = 13,
    Visible = 14,
    Dynamic = 15,
    None = 17,
    Staged = 32,
    Clean = 68,
    Pending = 36,
    Ordered = 38,
    Resident = 21
};
inline const char* toString(HandleKindSparse v) {
    switch (v) {
        case HandleKindSparse::Active: return "Active";
        case HandleKindSparse::Muted: return "Muted";
        case HandleKindSparse::Shared: return "Shared";
        case HandleKindSparse::Locked: return "Locked";
        case HandleKindSparse::Evicted: return "Evicted";
        case HandleKindSparse::Idle: return "Idle";
        case HandleKindSparse::Sensor: return "Sensor";
        case HandleKindSparse::Ducked: return "Ducked";
        case HandleKindSparse::Authoritative: return "Authoritative";
        case HandleKindSparse::Acked: return "Acked";
        case HandleKindSparse::Corrected: return "Corrected";
        case HandleKindSparse::Culled: return "Culled";
        case HandleKindSparse::Static: return "Static";
        case HandleKindSparse::Visible: return "Visible";
        case HandleKindSparse::Dynamic: return "Dynamic";
        case HandleKindSparse::None: return "None";
        case HandleKindSparse::Staged: return "Staged";
        case HandleKindSparse::Clean: return "Clean";
        case HandleKindSparse::Pending: return "Pending";
        case HandleKindSparse::Ordered: return "Ordered";
        case HandleKindSparse::Resident: return "Resident";
    }
    return "?";
}

inline uint32_t hashEpochMixSparse(const void* data, size_t n, uint32_t seed = 0x3FE6B243u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x58DDCC37u; k = (k << 11) | (k >> 21); k *= 0x4946A9DFu;
        h ^= k; h = (h << 11) | (h >> 21); h = h * 5 + 0xA7118CC8u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x58DDCC37u; t = (t << 11) | (t >> 21); t *= 0x4946A9DFu;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

inline uint32_t hashSpanMixSparse(const void* data, size_t n, uint32_t seed = 0x04D0860Du) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xCC68950Du; k = (k << 11) | (k >> 21); k *= 0xA8BED4A9u;
        h ^= k; h = (h << 14) | (h >> 18); h = h * 5 + 0xA278E6FBu;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xCC68950Du; t = (t << 11) | (t >> 21); t *= 0xA8BED4A9u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

inline uint32_t hashInputMix(const void* data, size_t n, uint32_t seed = 0x563722D7u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x73C0F9A1u; k = (k << 17) | (k >> 15); k *= 0x0302E687u;
        h ^= k; h = (h << 12) | (h >> 20); h = h * 5 + 0x1171D2AEu;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x73C0F9A1u; t = (t << 17) | (t >> 15); t *= 0x0302E687u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

enum class SlotStateEx : uint16_t {
    Trigger = 0,
    Evicted = 1,
    Draining = 8,
    Queued = 12,
    Occluded = 16,
    Muted = 20,
    Corrected = 6,
    Dynamic = 7,
    Resolved = 9,
    Reliable = 10,
    Interpolated = 40,
    Ordered = 11,
    Duplicate = 13,
    Open = 26,
    Faded = 28
};
inline const char* toString(SlotStateEx v) {
    switch (v) {
        case SlotStateEx::Trigger: return "Trigger";
        case SlotStateEx::Evicted: return "Evicted";
        case SlotStateEx::Draining: return "Draining";
        case SlotStateEx::Queued: return "Queued";
        case SlotStateEx::Occluded: return "Occluded";
        case SlotStateEx::Muted: return "Muted";
        case SlotStateEx::Corrected: return "Corrected";
        case SlotStateEx::Dynamic: return "Dynamic";
        case SlotStateEx::Resolved: return "Resolved";
        case SlotStateEx::Reliable: return "Reliable";
        case SlotStateEx::Interpolated: return "Interpolated";
        case SlotStateEx::Ordered: return "Ordered";
        case SlotStateEx::Duplicate: return "Duplicate";
        case SlotStateEx::Open: return "Open";
        case SlotStateEx::Faded: return "Faded";
    }
    return "?";
}

inline uint32_t hashNodeMix(const void* data, size_t n, uint32_t seed = 0x77534560u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xA53E551Du; k = (k << 17) | (k >> 15); k *= 0x30EDACA7u;
        h ^= k; h = (h << 14) | (h >> 18); h = h * 5 + 0x9691C351u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xA53E551Du; t = (t << 17) | (t >> 15); t *= 0x30EDACA7u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// RegionRegistry: generation-counted resource handles for frame-graph passes.
struct HandleRegionRegistry { uint32_t index : 24; uint32_t gen : 8; };
template <typename T>
class RegionRegistry {
public:
    HandleRegionRegistry create(T v) {
        uint32_t i;
        if (!free_.empty()) { i = free_.back(); free_.pop_back(); }
        else { i = static_cast<uint32_t>(items_.size()); items_.emplace_back(); gens_.push_back(1); }
        items_[i] = std::move(v);
        return {i, gens_[i]};
    }
    T* get(HandleRegionRegistry h) { return h.index < items_.size() && gens_[h.index] == h.gen ? &items_[h.index] : nullptr; }
    void destroy(HandleRegionRegistry h) {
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

inline uint32_t hashLayerMixFast(const void* data, size_t n, uint32_t seed = 0xF551A6A8u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x79525A8Bu; k = (k << 16) | (k >> 16); k *= 0xFB286B69u;
        h ^= k; h = (h << 15) | (h >> 17); h = h * 5 + 0xC75B5A19u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x79525A8Bu; t = (t << 16) | (t >> 16); t *= 0xFB286B69u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

enum class ContactKind : uint16_t {
    Active = 0,
    Clean = 4,
    Unreliable = 2,
    Kinematic = 3,
    Locked = 8,
    Closed = 10,
    Late = 6,
    Staged = 14,
    Occluded = 16,
    Dirty = 9,
    Resident = 40,
    Duplicate = 11,
    Unique = 12,
    Stalled = 26,
    Draining = 15,
    Sequenced = 17,
    Idle = 18,
    Culled = 68,
    Ordered = 19,
    Ducked = 38,
    None = 20,
    Sleeping = 42,
    Static = 88,
    Sensor = 23,
    Interpolated = 48,
    Streaming = 25,
    Awake = 27,
    Pending = 28,
    Authoritative = 29,
    Evicted = 116,
    Retired = 60,
    Queued = 31,
    Visible = 64,
    Dynamic = 66,
    Shared = 136,
    Ready = 70
};
inline const char* toString(ContactKind v) {
    switch (v) {
        case ContactKind::Active: return "Active";
        case ContactKind::Clean: return "Clean";
        case ContactKind::Unreliable: return "Unreliable";
        case ContactKind::Kinematic: return "Kinematic";
        case ContactKind::Locked: return "Locked";
        case ContactKind::Closed: return "Closed";
        case ContactKind::Late: return "Late";
        case ContactKind::Staged: return "Staged";
        case ContactKind::Occluded: return "Occluded";
        case ContactKind::Dirty: return "Dirty";
        case ContactKind::Resident: return "Resident";
        case ContactKind::Duplicate: return "Duplicate";
        case ContactKind::Unique: return "Unique";
        case ContactKind::Stalled: return "Stalled";
        case ContactKind::Draining: return "Draining";
        case ContactKind::Sequenced: return "Sequenced";
        case ContactKind::Idle: return "Idle";
        case ContactKind::Culled: return "Culled";
        case ContactKind::Ordered: return "Ordered";
        case ContactKind::Ducked: return "Ducked";
        case ContactKind::None: return "None";
        case ContactKind::Sleeping: return "Sleeping";
        case ContactKind::Static: return "Static";
        case ContactKind::Sensor: return "Sensor";
        case ContactKind::Interpolated: return "Interpolated";
        case ContactKind::Streaming: return "Streaming";
        case ContactKind::Awake: return "Awake";
        case ContactKind::Pending: return "Pending";
        case ContactKind::Authoritative: return "Authoritative";
        case ContactKind::Evicted: return "Evicted";
        case ContactKind::Retired: return "Retired";
        case ContactKind::Queued: return "Queued";
        case ContactKind::Visible: return "Visible";
        case ContactKind::Dynamic: return "Dynamic";
        case ContactKind::Shared: return "Shared";
        case ContactKind::Ready: return "Ready";
    }
    return "?";
}

} // namespace ath::render
