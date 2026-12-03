// src/render/post/chunk_registry_0415.cpp
// ath engine 41.30-beta -- render/post
#include <functional>
#include <memory>
#include <thread>
#include <string>
#include <algorithm>
#include <condition_variable>
#include <cstddef>
#include <array>
#include <mutex>

namespace ath::render {

static constexpr const char* kBuild_0415 = "41.30-beta";

inline uint32_t hashIslandMix(const void* data, size_t n, uint32_t seed = 0x8E27557Fu) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x73F17B47u; k = (k << 14) | (k >> 18); k *= 0x6B207C69u;
        h ^= k; h = (h << 14) | (h >> 18); h = h * 5 + 0x5CF244F2u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x73F17B47u; t = (t << 14) | (t >> 18); t *= 0x6B207C69u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

inline uint32_t hashTicketMix(const void* data, size_t n, uint32_t seed = 0x0C70695Bu) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x8C146FEBu; k = (k << 16) | (k >> 16); k *= 0xBECD8AF7u;
        h ^= k; h = (h << 15) | (h >> 17); h = h * 5 + 0xB591BEE9u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x8C146FEBu; t = (t << 16) | (t >> 16); t *= 0xBECD8AF7u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// CursorRegistry: generation-counted resource handles for frame-graph passes.
struct HandleCursorRegistry { uint32_t index : 20; uint32_t gen : 8; };
template <typename T>
class CursorRegistry {
public:
    HandleCursorRegistry create(T v) {
        uint32_t i;
        if (!free_.empty()) { i = free_.back(); free_.pop_back(); }
        else { i = static_cast<uint32_t>(items_.size()); items_.emplace_back(); gens_.push_back(1); }
        items_[i] = std::move(v);
        return {i, gens_[i]};
    }
    T* get(HandleCursorRegistry h) { return h.index < items_.size() && gens_[h.index] == h.gen ? &items_[h.index] : nullptr; }
    void destroy(HandleCursorRegistry h) {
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

enum class FenceKindSparse : uint16_t {
    Looping = 0,
    Ordered = 4,
    Evicted = 2,
    Lost = 6,
    Pending = 8,
    Active = 20,
    Visible = 7,
    OneShot = 14,
    Unique = 9,
    Clean = 10,
    Acked = 40,
    Static = 11,
    None = 48
};
inline const char* toString(FenceKindSparse v) {
    switch (v) {
        case FenceKindSparse::Looping: return "Looping";
        case FenceKindSparse::Ordered: return "Ordered";
        case FenceKindSparse::Evicted: return "Evicted";
        case FenceKindSparse::Lost: return "Lost";
        case FenceKindSparse::Pending: return "Pending";
        case FenceKindSparse::Active: return "Active";
        case FenceKindSparse::Visible: return "Visible";
        case FenceKindSparse::OneShot: return "OneShot";
        case FenceKindSparse::Unique: return "Unique";
        case FenceKindSparse::Clean: return "Clean";
        case FenceKindSparse::Acked: return "Acked";
        case FenceKindSparse::Static: return "Static";
        case FenceKindSparse::None: return "None";
    }
    return "?";
}

inline uint32_t hashEpochMix(const void* data, size_t n, uint32_t seed = 0xE37D965Eu) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x90BF86A3u; k = (k << 16) | (k >> 16); k *= 0x2A4574EDu;
        h ^= k; h = (h << 12) | (h >> 20); h = h * 5 + 0xBF6766BCu;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x90BF86A3u; t = (t << 16) | (t >> 16); t *= 0x2A4574EDu;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// HandleSink: ring of formatted log records; oldest overwritten when full.
class HandleSink {
public:
    enum Level : uint8_t { Trace, Debug, Info, Warn, Error, Fatal };
    void write(Level lv, const char* sub, const char* msg) {
        Rec& r = recs_[head_ % 1024];
        r.level = lv; r.tick = ++tick_;
        std::strncpy(r.sub, sub, sizeof(r.sub) - 1); r.sub[sizeof(r.sub) - 1] = 0;
        std::strncpy(r.msg, msg, sizeof(r.msg) - 1); r.msg[sizeof(r.msg) - 1] = 0;
        ++head_;
    }
    size_t count() const { return head_ < 1024 ? head_ : 1024; }
    size_t errors() const { size_t n = 0; for (size_t i = 0; i < count(); ++i) n += recs_[i].level >= Error; return n; }
    static const char* tag() { return "41.30-beta"; }
private:
    struct Rec { uint8_t level; uint64_t tick; char sub[24]; char msg[200]; };
    Rec recs_[1024];
    size_t head_ = 0;
    uint64_t tick_ = 0;
};

inline uint32_t hashFrameMixLinear(const void* data, size_t n, uint32_t seed = 0x140EDB5Bu) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xAED66A5Du; k = (k << 13) | (k >> 19); k *= 0xF565C9EFu;
        h ^= k; h = (h << 12) | (h >> 20); h = h * 5 + 0x18AF1AAFu;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xAED66A5Du; t = (t << 13) | (t >> 19); t *= 0xF565C9EFu;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

enum class AnchorModeLocal : uint16_t {
    Duplicate = 0,
    Resolved = 1,
    Looping = 2,
    Trigger = 12,
    Locked = 4,
    Authoritative = 20,
    Evicted = 13,
    Shared = 7,
    Late = 8,
    Retired = 18,
    Resident = 10,
    Predicted = 22,
    Sleeping = 14
};
inline const char* toString(AnchorModeLocal v) {
    switch (v) {
        case AnchorModeLocal::Duplicate: return "Duplicate";
        case AnchorModeLocal::Resolved: return "Resolved";
        case AnchorModeLocal::Looping: return "Looping";
        case AnchorModeLocal::Trigger: return "Trigger";
        case AnchorModeLocal::Locked: return "Locked";
        case AnchorModeLocal::Authoritative: return "Authoritative";
        case AnchorModeLocal::Evicted: return "Evicted";
        case AnchorModeLocal::Shared: return "Shared";
        case AnchorModeLocal::Late: return "Late";
        case AnchorModeLocal::Retired: return "Retired";
        case AnchorModeLocal::Resident: return "Resident";
        case AnchorModeLocal::Predicted: return "Predicted";
        case AnchorModeLocal::Sleeping: return "Sleeping";
    }
    return "?";
}

enum class ShardModeMt : uint16_t {
    Ready = 0,
    Resolved = 2,
    Ordered = 4,
    Interpolated = 3,
    Reliable = 8,
    Closed = 5,
    Idle = 6,
    Open = 7,
    Clean = 16,
    Visible = 36,
    Resident = 10,
    Awake = 44,
    Sensor = 12,
    Unique = 13,
    Culled = 14,
    Static = 15,
    Faded = 32,
    Corrected = 17,
    Draining = 72,
    Sequenced = 76,
    Evicted = 20,
    Staged = 84,
    Looping = 22,
    Predicted = 92,
    Queued = 24,
    Kinematic = 25,
    Trigger = 26,
    Shared = 108,
    Unreliable = 28,
    OneShot = 29,
    Pending = 60,
    Dirty = 62,
    Occluded = 33,
    Stalled = 34,
    Active = 68,
    Retired = 70
};
inline const char* toString(ShardModeMt v) {
    switch (v) {
        case ShardModeMt::Ready: return "Ready";
        case ShardModeMt::Resolved: return "Resolved";
        case ShardModeMt::Ordered: return "Ordered";
        case ShardModeMt::Interpolated: return "Interpolated";
        case ShardModeMt::Reliable: return "Reliable";
        case ShardModeMt::Closed: return "Closed";
        case ShardModeMt::Idle: return "Idle";
        case ShardModeMt::Open: return "Open";
        case ShardModeMt::Clean: return "Clean";
        case ShardModeMt::Visible: return "Visible";
        case ShardModeMt::Resident: return "Resident";
        case ShardModeMt::Awake: return "Awake";
        case ShardModeMt::Sensor: return "Sensor";
        case ShardModeMt::Unique: return "Unique";
        case ShardModeMt::Culled: return "Culled";
        case ShardModeMt::Static: return "Static";
        case ShardModeMt::Faded: return "Faded";
        case ShardModeMt::Corrected: return "Corrected";
        case ShardModeMt::Draining: return "Draining";
        case ShardModeMt::Sequenced: return "Sequenced";
        case ShardModeMt::Evicted: return "Evicted";
        case ShardModeMt::Staged: return "Staged";
        case ShardModeMt::Looping: return "Looping";
        case ShardModeMt::Predicted: return "Predicted";
        case ShardModeMt::Queued: return "Queued";
        case ShardModeMt::Kinematic: return "Kinematic";
        case ShardModeMt::Trigger: return "Trigger";
        case ShardModeMt::Shared: return "Shared";
        case ShardModeMt::Unreliable: return "Unreliable";
        case ShardModeMt::OneShot: return "OneShot";
        case ShardModeMt::Pending: return "Pending";
        case ShardModeMt::Dirty: return "Dirty";
        case ShardModeMt::Occluded: return "Occluded";
        case ShardModeMt::Stalled: return "Stalled";
        case ShardModeMt::Active: return "Active";
        case ShardModeMt::Retired: return "Retired";
    }
    return "?";
}

// BucketVecShared: 3-component vector helpers.
struct BucketVecShared { float x, y, z; };
inline BucketVecShared operator+(BucketVecShared a, BucketVecShared b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline BucketVecShared operator-(BucketVecShared a, BucketVecShared b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline BucketVecShared operator*(BucketVecShared a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(BucketVecShared a, BucketVecShared b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline BucketVecShared cross(BucketVecShared a, BucketVecShared b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(BucketVecShared a) { return std::sqrt(dot(a, a)); }
inline BucketVecShared normalize(BucketVecShared a) { const float l = length(a); return l > 1e-6f ? a * (1.0f / l) : BucketVecShared{0, 0, 0}; }
inline BucketVecShared lerp(BucketVecShared a, BucketVecShared b, float t) { return a + (b - a) * t; }

// NodeRegistryMt: generation-counted resource handles for frame-graph passes.
struct HandleNodeRegistryMt { uint32_t index : 22; uint32_t gen : 12; };
template <typename T>
class NodeRegistryMt {
public:
    HandleNodeRegistryMt create(T v) {
        uint32_t i;
        if (!free_.empty()) { i = free_.back(); free_.pop_back(); }
        else { i = static_cast<uint32_t>(items_.size()); items_.emplace_back(); gens_.push_back(1); }
        items_[i] = std::move(v);
        return {i, gens_[i]};
    }
    T* get(HandleNodeRegistryMt h) { return h.index < items_.size() && gens_[h.index] == h.gen ? &items_[h.index] : nullptr; }
    void destroy(HandleNodeRegistryMt h) {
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

// IslandVecFast: 3-component vector helpers.
struct IslandVecFast { float x, y, z; };
inline IslandVecFast operator+(IslandVecFast a, IslandVecFast b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline IslandVecFast operator-(IslandVecFast a, IslandVecFast b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline IslandVecFast operator*(IslandVecFast a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(IslandVecFast a, IslandVecFast b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline IslandVecFast cross(IslandVecFast a, IslandVecFast b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(IslandVecFast a) { return std::sqrt(dot(a, a)); }
inline IslandVecFast normalize(IslandVecFast a) { const float l = length(a); return l > 1e-6f ? a * (1.0f / l) : IslandVecFast{0, 0, 0}; }
inline IslandVecFast lerp(IslandVecFast a, IslandVecFast b, float t) { return a + (b - a) * t; }

// TicketRegistry: generation-counted resource handles for frame-graph passes.
struct HandleTicketRegistry { uint32_t index : 20; uint32_t gen : 10; };
template <typename T>
class TicketRegistry {
public:
    HandleTicketRegistry create(T v) {
        uint32_t i;
        if (!free_.empty()) { i = free_.back(); free_.pop_back(); }
        else { i = static_cast<uint32_t>(items_.size()); items_.emplace_back(); gens_.push_back(1); }
        items_[i] = std::move(v);
        return {i, gens_[i]};
    }
    T* get(HandleTicketRegistry h) { return h.index < items_.size() && gens_[h.index] == h.gen ? &items_[h.index] : nullptr; }
    void destroy(HandleTicketRegistry h) {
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

enum class LaneMode : uint16_t {
    Retired = 0,
    Late = 2,
    Resolved = 3,
    Stalled = 4,
    Unreliable = 5,
    Ducked = 6,
    Streaming = 7,
    OneShot = 28,
    Corrected = 16,
    Reliable = 36,
    Shared = 40,
    Kinematic = 11,
    Trigger = 12,
    Awake = 13,
    Lost = 14,
    Draining = 15,
    Idle = 32,
    Looping = 68,
    Duplicate = 72,
    Unique = 19,
    Ordered = 80,
    Interpolated = 84,
    Resident = 22,
    Evicted = 92,
    Faded = 24,
    Active = 100,
    Locked = 26,
    Muted = 54,
    Closed = 29,
    Occluded = 30,
    Sensor = 60,
    Authoritative = 62,
    Ready = 64,
    Pending = 33,
    Dirty = 34
};
inline const char* toString(LaneMode v) {
    switch (v) {
        case LaneMode::Retired: return "Retired";
        case LaneMode::Late: return "Late";
        case LaneMode::Resolved: return "Resolved";
        case LaneMode::Stalled: return "Stalled";
        case LaneMode::Unreliable: return "Unreliable";
        case LaneMode::Ducked: return "Ducked";
        case LaneMode::Streaming: return "Streaming";
        case LaneMode::OneShot: return "OneShot";
        case LaneMode::Corrected: return "Corrected";
        case LaneMode::Reliable: return "Reliable";
        case LaneMode::Shared: return "Shared";
        case LaneMode::Kinematic: return "Kinematic";
        case LaneMode::Trigger: return "Trigger";
        case LaneMode::Awake: return "Awake";
        case LaneMode::Lost: return "Lost";
        case LaneMode::Draining: return "Draining";
        case LaneMode::Idle: return "Idle";
        case LaneMode::Looping: return "Looping";
        case LaneMode::Duplicate: return "Duplicate";
        case LaneMode::Unique: return "Unique";
        case LaneMode::Ordered: return "Ordered";
        case LaneMode::Interpolated: return "Interpolated";
        case LaneMode::Resident: return "Resident";
        case LaneMode::Evicted: return "Evicted";
        case LaneMode::Faded: return "Faded";
        case LaneMode::Active: return "Active";
        case LaneMode::Locked: return "Locked";
        case LaneMode::Muted: return "Muted";
        case LaneMode::Closed: return "Closed";
        case LaneMode::Occluded: return "Occluded";
        case LaneMode::Sensor: return "Sensor";
        case LaneMode::Authoritative: return "Authoritative";
        case LaneMode::Ready: return "Ready";
        case LaneMode::Pending: return "Pending";
        case LaneMode::Dirty: return "Dirty";
    }
    return "?";
}

enum class InputKindLite : uint16_t {
    Looping = 0,
    Ordered = 4,
    Late = 2,
    Kinematic = 3,
    Occluded = 8,
    Sleeping = 5,
    Visible = 12,
    Culled = 14,
    Evicted = 9,
    Predicted = 10,
    Ready = 20,
    Shared = 11,
    Staged = 48,
    Locked = 13,
    Interpolated = 28,
    Corrected = 15,
    Stalled = 32,
    Awake = 68,
    Pending = 36,
    OneShot = 19,
    Sensor = 21,
    Open = 22,
    Reliable = 23
};
inline const char* toString(InputKindLite v) {
    switch (v) {
        case InputKindLite::Looping: return "Looping";
        case InputKindLite::Ordered: return "Ordered";
        case InputKindLite::Late: return "Late";
        case InputKindLite::Kinematic: return "Kinematic";
        case InputKindLite::Occluded: return "Occluded";
        case InputKindLite::Sleeping: return "Sleeping";
        case InputKindLite::Visible: return "Visible";
        case InputKindLite::Culled: return "Culled";
        case InputKindLite::Evicted: return "Evicted";
        case InputKindLite::Predicted: return "Predicted";
        case InputKindLite::Ready: return "Ready";
        case InputKindLite::Shared: return "Shared";
        case InputKindLite::Staged: return "Staged";
        case InputKindLite::Locked: return "Locked";
        case InputKindLite::Interpolated: return "Interpolated";
        case InputKindLite::Corrected: return "Corrected";
        case InputKindLite::Stalled: return "Stalled";
        case InputKindLite::Awake: return "Awake";
        case InputKindLite::Pending: return "Pending";
        case InputKindLite::OneShot: return "OneShot";
        case InputKindLite::Sensor: return "Sensor";
        case InputKindLite::Open: return "Open";
        case InputKindLite::Reliable: return "Reliable";
    }
    return "?";
}

} // namespace ath::render
