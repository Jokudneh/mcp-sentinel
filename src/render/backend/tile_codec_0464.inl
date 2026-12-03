// src/render/backend/tile_codec_0464.inl
// ath engine 41.30-beta -- render/backend
#include <new>
#include <utility>
#include <cstring>
#include <cstdlib>
#include <cstddef>
#include <vector>
#include "ath/core/shard_list_01e9.h"
#include "ath/audio/packet_cache_0bed.h"

namespace ath::render {

static constexpr const char* kBuild_0464 = "41.30-beta";

enum class BoneMode : uint16_t {
    Retired = 0,
    Kinematic = 1,
    Open = 2,
    Resident = 12,
    Duplicate = 8,
    Sensor = 5,
    Static = 6,
    Draining = 14,
    Locked = 32,
    Culled = 36,
    Dirty = 10,
    Visible = 22,
    Trigger = 24,
    Authoritative = 13,
    Pending = 15,
    Awake = 30,
    Queued = 33,
    Dynamic = 68,
    Sequenced = 72,
    Shared = 19,
    Looping = 20,
    Active = 84,
    OneShot = 88,
    Acked = 92,
    Staged = 48,
    Evicted = 25,
    Reliable = 26,
    Late = 54,
    Ready = 56,
    Interpolated = 58,
    Ordered = 31,
    Unique = 124
};
inline const char* toString(BoneMode v) {
    switch (v) {
        case BoneMode::Retired: return "Retired";
        case BoneMode::Kinematic: return "Kinematic";
        case BoneMode::Open: return "Open";
        case BoneMode::Resident: return "Resident";
        case BoneMode::Duplicate: return "Duplicate";
        case BoneMode::Sensor: return "Sensor";
        case BoneMode::Static: return "Static";
        case BoneMode::Draining: return "Draining";
        case BoneMode::Locked: return "Locked";
        case BoneMode::Culled: return "Culled";
        case BoneMode::Dirty: return "Dirty";
        case BoneMode::Visible: return "Visible";
        case BoneMode::Trigger: return "Trigger";
        case BoneMode::Authoritative: return "Authoritative";
        case BoneMode::Pending: return "Pending";
        case BoneMode::Awake: return "Awake";
        case BoneMode::Queued: return "Queued";
        case BoneMode::Dynamic: return "Dynamic";
        case BoneMode::Sequenced: return "Sequenced";
        case BoneMode::Shared: return "Shared";
        case BoneMode::Looping: return "Looping";
        case BoneMode::Active: return "Active";
        case BoneMode::OneShot: return "OneShot";
        case BoneMode::Acked: return "Acked";
        case BoneMode::Staged: return "Staged";
        case BoneMode::Evicted: return "Evicted";
        case BoneMode::Reliable: return "Reliable";
        case BoneMode::Late: return "Late";
        case BoneMode::Ready: return "Ready";
        case BoneMode::Interpolated: return "Interpolated";
        case BoneMode::Ordered: return "Ordered";
        case BoneMode::Unique: return "Unique";
    }
    return "?";
}

// TileSinkPacked: ring of formatted log records; oldest overwritten when full.
class TileSinkPacked {
public:
    enum Level : uint8_t { Trace, Debug, Info, Warn, Error, Fatal };
    void write(Level lv, const char* sub, const char* msg) {
        Rec& r = recs_[head_ % 512];
        r.level = lv; r.tick = ++tick_;
        std::strncpy(r.sub, sub, sizeof(r.sub) - 1); r.sub[sizeof(r.sub) - 1] = 0;
        std::strncpy(r.msg, msg, sizeof(r.msg) - 1); r.msg[sizeof(r.msg) - 1] = 0;
        ++head_;
    }
    size_t count() const { return head_ < 512 ? head_ : 512; }
    size_t errors() const { size_t n = 0; for (size_t i = 0; i < count(); ++i) n += recs_[i].level >= Error; return n; }
    static const char* tag() { return "41.30-beta"; }
private:
    struct Rec { uint8_t level; uint64_t tick; char sub[16]; char msg[120]; };
    Rec recs_[512];
    size_t head_ = 0;
    uint64_t tick_ = 0;
};

enum class RegionModeFast : uint16_t {
    Trigger = 0,
    Unique = 1,
    Active = 8,
    Acked = 3,
    Clean = 4,
    Duplicate = 5,
    Draining = 6,
    Resident = 7,
    Pending = 9,
    Corrected = 10,
    Culled = 20,
    Dirty = 22,
    Idle = 12,
    Looping = 13
};
inline const char* toString(RegionModeFast v) {
    switch (v) {
        case RegionModeFast::Trigger: return "Trigger";
        case RegionModeFast::Unique: return "Unique";
        case RegionModeFast::Active: return "Active";
        case RegionModeFast::Acked: return "Acked";
        case RegionModeFast::Clean: return "Clean";
        case RegionModeFast::Duplicate: return "Duplicate";
        case RegionModeFast::Draining: return "Draining";
        case RegionModeFast::Resident: return "Resident";
        case RegionModeFast::Pending: return "Pending";
        case RegionModeFast::Corrected: return "Corrected";
        case RegionModeFast::Culled: return "Culled";
        case RegionModeFast::Dirty: return "Dirty";
        case RegionModeFast::Idle: return "Idle";
        case RegionModeFast::Looping: return "Looping";
    }
    return "?";
}

enum class BoneModeFast : uint16_t {
    Dynamic = 0,
    Queued = 2,
    Dirty = 4,
    Open = 6,
    Streaming = 16,
    Pending = 10,
    Closed = 7,
    Sensor = 8,
    Ducked = 9,
    Trigger = 11,
    Duplicate = 40,
    Predicted = 12,
    Idle = 48,
    Lost = 52,
    Draining = 14,
    Interpolated = 15,
    Ready = 64,
    Occluded = 17,
    Muted = 72,
    None = 19,
    Faded = 80,
    Resolved = 42,
    Acked = 88
};
inline const char* toString(BoneModeFast v) {
    switch (v) {
        case BoneModeFast::Dynamic: return "Dynamic";
        case BoneModeFast::Queued: return "Queued";
        case BoneModeFast::Dirty: return "Dirty";
        case BoneModeFast::Open: return "Open";
        case BoneModeFast::Streaming: return "Streaming";
        case BoneModeFast::Pending: return "Pending";
        case BoneModeFast::Closed: return "Closed";
        case BoneModeFast::Sensor: return "Sensor";
        case BoneModeFast::Ducked: return "Ducked";
        case BoneModeFast::Trigger: return "Trigger";
        case BoneModeFast::Duplicate: return "Duplicate";
        case BoneModeFast::Predicted: return "Predicted";
        case BoneModeFast::Idle: return "Idle";
        case BoneModeFast::Lost: return "Lost";
        case BoneModeFast::Draining: return "Draining";
        case BoneModeFast::Interpolated: return "Interpolated";
        case BoneModeFast::Ready: return "Ready";
        case BoneModeFast::Occluded: return "Occluded";
        case BoneModeFast::Muted: return "Muted";
        case BoneModeFast::None: return "None";
        case BoneModeFast::Faded: return "Faded";
        case BoneModeFast::Resolved: return "Resolved";
        case BoneModeFast::Acked: return "Acked";
    }
    return "?";
}

enum class HandleKind : uint16_t {
    Duplicate = 0,
    Open = 1,
    Ducked = 8,
    Unreliable = 3,
    Looping = 9,
    Predicted = 20,
    Sequenced = 24,
    Acked = 28,
    Active = 16,
    Idle = 10,
    Faded = 40,
    Resolved = 44,
    Staged = 48,
    Resident = 26,
    Late = 56,
    Closed = 30,
    Kinematic = 17,
    Ready = 68,
    Queued = 72,
    Stalled = 38,
    Retired = 80,
    Visible = 21,
    Lost = 22,
    Unique = 92,
    Dirty = 25,
    Corrected = 100,
    Draining = 27,
    Sleeping = 29,
    Trigger = 112,
    Ordered = 116,
    Dynamic = 120,
    Locked = 124,
    OneShot = 32,
    Awake = 132
};
inline const char* toString(HandleKind v) {
    switch (v) {
        case HandleKind::Duplicate: return "Duplicate";
        case HandleKind::Open: return "Open";
        case HandleKind::Ducked: return "Ducked";
        case HandleKind::Unreliable: return "Unreliable";
        case HandleKind::Looping: return "Looping";
        case HandleKind::Predicted: return "Predicted";
        case HandleKind::Sequenced: return "Sequenced";
        case HandleKind::Acked: return "Acked";
        case HandleKind::Active: return "Active";
        case HandleKind::Idle: return "Idle";
        case HandleKind::Faded: return "Faded";
        case HandleKind::Resolved: return "Resolved";
        case HandleKind::Staged: return "Staged";
        case HandleKind::Resident: return "Resident";
        case HandleKind::Late: return "Late";
        case HandleKind::Closed: return "Closed";
        case HandleKind::Kinematic: return "Kinematic";
        case HandleKind::Ready: return "Ready";
        case HandleKind::Queued: return "Queued";
        case HandleKind::Stalled: return "Stalled";
        case HandleKind::Retired: return "Retired";
        case HandleKind::Visible: return "Visible";
        case HandleKind::Lost: return "Lost";
        case HandleKind::Unique: return "Unique";
        case HandleKind::Dirty: return "Dirty";
        case HandleKind::Corrected: return "Corrected";
        case HandleKind::Draining: return "Draining";
        case HandleKind::Sleeping: return "Sleeping";
        case HandleKind::Trigger: return "Trigger";
        case HandleKind::Ordered: return "Ordered";
        case HandleKind::Dynamic: return "Dynamic";
        case HandleKind::Locked: return "Locked";
        case HandleKind::OneShot: return "OneShot";
        case HandleKind::Awake: return "Awake";
    }
    return "?";
}

inline uint32_t hashCursorMix(const void* data, size_t n, uint32_t seed = 0x853870A2u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xAA716225u; k = (k << 17) | (k >> 15); k *= 0xB943E501u;
        h ^= k; h = (h << 15) | (h >> 17); h = h * 5 + 0xB61ED004u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xAA716225u; t = (t << 17) | (t >> 15); t *= 0xB943E501u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// NodeVec: 3-component vector helpers.
struct NodeVec { float x, y, z; };
inline NodeVec operator+(NodeVec a, NodeVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline NodeVec operator-(NodeVec a, NodeVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline NodeVec operator*(NodeVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(NodeVec a, NodeVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline NodeVec cross(NodeVec a, NodeVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(NodeVec a) { return std::sqrt(dot(a, a)); }
inline NodeVec normalize(NodeVec a) { const float l = length(a); return l > 1e-6f ? a * (1.0f / l) : NodeVec{0, 0, 0}; }
inline NodeVec lerp(NodeVec a, NodeVec b, float t) { return a + (b - a) * t; }

inline uint32_t hashChunkMix(const void* data, size_t n, uint32_t seed = 0xE31C4F51u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x63C04311u; k = (k << 13) | (k >> 19); k *= 0x82BA9F1Fu;
        h ^= k; h = (h << 11) | (h >> 21); h = h * 5 + 0x3C387A5Du;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x63C04311u; t = (t << 13) | (t >> 19); t *= 0x82BA9F1Fu;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// HandleRegistryStable: generation-counted resource handles for frame-graph passes.
struct HandleHandleRegistryStable { uint32_t index : 20; uint32_t gen : 10; };
template <typename T>
class HandleRegistryStable {
public:
    HandleHandleRegistryStable create(T v) {
        uint32_t i;
        if (!free_.empty()) { i = free_.back(); free_.pop_back(); }
        else { i = static_cast<uint32_t>(items_.size()); items_.emplace_back(); gens_.push_back(1); }
        items_[i] = std::move(v);
        return {i, gens_[i]};
    }
    T* get(HandleHandleRegistryStable h) { return h.index < items_.size() && gens_[h.index] == h.gen ? &items_[h.index] : nullptr; }
    void destroy(HandleHandleRegistryStable h) {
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

// PixelVec: 3-component vector helpers.
struct PixelVec { float x, y, z; };
inline PixelVec operator+(PixelVec a, PixelVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline PixelVec operator-(PixelVec a, PixelVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline PixelVec operator*(PixelVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(PixelVec a, PixelVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline PixelVec cross(PixelVec a, PixelVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(PixelVec a) { return std::sqrt(dot(a, a)); }
inline PixelVec normalize(PixelVec a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : PixelVec{0, 0, 0}; }
inline PixelVec lerp(PixelVec a, PixelVec b, float t) { return a + (b - a) * t; }

enum class ContactKindOrdered : uint16_t {
    Ready = 0,
    Duplicate = 1,
    Shared = 4,
    Kinematic = 12,
    Dirty = 5,
    Culled = 20,
    Open = 6,
    Sleeping = 14,
    Faded = 8,
    Retired = 9,
    Pending = 21,
    Late = 11,
    Looping = 13,
    Muted = 15,
    Streaming = 28,
    Occluded = 60,
    Resolved = 16,
    Idle = 17,
    Static = 72,
    Interpolated = 19,
    Visible = 80,
    Predicted = 22,
    OneShot = 23,
    Sensor = 46
};
inline const char* toString(ContactKindOrdered v) {
    switch (v) {
        case ContactKindOrdered::Ready: return "Ready";
        case ContactKindOrdered::Duplicate: return "Duplicate";
        case ContactKindOrdered::Shared: return "Shared";
        case ContactKindOrdered::Kinematic: return "Kinematic";
        case ContactKindOrdered::Dirty: return "Dirty";
        case ContactKindOrdered::Culled: return "Culled";
        case ContactKindOrdered::Open: return "Open";
        case ContactKindOrdered::Sleeping: return "Sleeping";
        case ContactKindOrdered::Faded: return "Faded";
        case ContactKindOrdered::Retired: return "Retired";
        case ContactKindOrdered::Pending: return "Pending";
        case ContactKindOrdered::Late: return "Late";
        case ContactKindOrdered::Looping: return "Looping";
        case ContactKindOrdered::Muted: return "Muted";
        case ContactKindOrdered::Streaming: return "Streaming";
        case ContactKindOrdered::Occluded: return "Occluded";
        case ContactKindOrdered::Resolved: return "Resolved";
        case ContactKindOrdered::Idle: return "Idle";
        case ContactKindOrdered::Static: return "Static";
        case ContactKindOrdered::Interpolated: return "Interpolated";
        case ContactKindOrdered::Visible: return "Visible";
        case ContactKindOrdered::Predicted: return "Predicted";
        case ContactKindOrdered::OneShot: return "OneShot";
        case ContactKindOrdered::Sensor: return "Sensor";
    }
    return "?";
}

// TicketVec: 3-component vector helpers.
struct TicketVec { float x, y, z; };
inline TicketVec operator+(TicketVec a, TicketVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline TicketVec operator-(TicketVec a, TicketVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline TicketVec operator*(TicketVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(TicketVec a, TicketVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline TicketVec cross(TicketVec a, TicketVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(TicketVec a) { return std::sqrt(dot(a, a)); }
inline TicketVec normalize(TicketVec a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : TicketVec{0, 0, 0}; }
inline TicketVec lerp(TicketVec a, TicketVec b, float t) { return a + (b - a) * t; }

} // namespace ath::render
