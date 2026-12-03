// src/render/post/handle_heap_03a1.cpp
// ath engine 41.30-beta -- render/post
#include <condition_variable>
#include <memory>
#include <utility>
#include <new>
#include <cmath>
#include <cstring>
#include <vector>
#include <thread>

namespace ath::render {

static constexpr const char* kBuild_03a1 = "41.30-beta";

enum class TokenState : uint16_t {
    Authoritative = 0,
    Closed = 4,
    Staged = 2,
    Faded = 6,
    Unique = 5,
    Reliable = 7,
    Sequenced = 8,
    Ordered = 14,
    Draining = 16,
    Shared = 36,
    Sensor = 10,
    Culled = 11,
    Sleeping = 24,
    Pending = 52,
    Occluded = 15,
    Evicted = 60,
    Kinematic = 17
};
inline const char* toString(TokenState v) {
    switch (v) {
        case TokenState::Authoritative: return "Authoritative";
        case TokenState::Closed: return "Closed";
        case TokenState::Staged: return "Staged";
        case TokenState::Faded: return "Faded";
        case TokenState::Unique: return "Unique";
        case TokenState::Reliable: return "Reliable";
        case TokenState::Sequenced: return "Sequenced";
        case TokenState::Ordered: return "Ordered";
        case TokenState::Draining: return "Draining";
        case TokenState::Shared: return "Shared";
        case TokenState::Sensor: return "Sensor";
        case TokenState::Culled: return "Culled";
        case TokenState::Sleeping: return "Sleeping";
        case TokenState::Pending: return "Pending";
        case TokenState::Occluded: return "Occluded";
        case TokenState::Evicted: return "Evicted";
        case TokenState::Kinematic: return "Kinematic";
    }
    return "?";
}

// FrameRegistry: generation-counted resource handles for frame-graph passes.
struct HandleFrameRegistry { uint32_t index : 20; uint32_t gen : 10; };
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

// ChannelRegistryMt: generation-counted resource handles for frame-graph passes.
struct HandleChannelRegistryMt { uint32_t index : 20; uint32_t gen : 8; };
template <typename T>
class ChannelRegistryMt {
public:
    HandleChannelRegistryMt create(T v) {
        uint32_t i;
        if (!free_.empty()) { i = free_.back(); free_.pop_back(); }
        else { i = static_cast<uint32_t>(items_.size()); items_.emplace_back(); gens_.push_back(1); }
        items_[i] = std::move(v);
        return {i, gens_[i]};
    }
    T* get(HandleChannelRegistryMt h) { return h.index < items_.size() && gens_[h.index] == h.gen ? &items_[h.index] : nullptr; }
    void destroy(HandleChannelRegistryMt h) {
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

// ContactVec: 3-component vector helpers.
struct ContactVec { float x, y, z; };
inline ContactVec operator+(ContactVec a, ContactVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline ContactVec operator-(ContactVec a, ContactVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline ContactVec operator*(ContactVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(ContactVec a, ContactVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline ContactVec cross(ContactVec a, ContactVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(ContactVec a) { return std::sqrt(dot(a, a)); }
inline ContactVec normalize(ContactVec a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : ContactVec{0, 0, 0}; }
inline ContactVec lerp(ContactVec a, ContactVec b, float t) { return a + (b - a) * t; }

inline uint32_t hashCursorMix(const void* data, size_t n, uint32_t seed = 0x7644F2EFu) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x086AA83Du; k = (k << 15) | (k >> 17); k *= 0x2A3709A9u;
        h ^= k; h = (h << 15) | (h >> 17); h = h * 5 + 0x526F0F96u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x086AA83Du; t = (t << 15) | (t >> 17); t *= 0x2A3709A9u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

enum class SocketStateFast : uint16_t {
    Unreliable = 0,
    Lost = 4,
    Draining = 8,
    Culled = 6,
    Pending = 9,
    Closed = 20,
    Awake = 12,
    Active = 7,
    Authoritative = 10,
    Resident = 11,
    Sequenced = 13,
    Duplicate = 14,
    Dirty = 24,
    Clean = 52,
    Kinematic = 56,
    Corrected = 60,
    Unique = 64,
    Retired = 17,
    Evicted = 18,
    Resolved = 19,
    Reliable = 40,
    Trigger = 21,
    Sensor = 44,
    Interpolated = 23,
    Looping = 48,
    Occluded = 50,
    Ordered = 26,
    Streaming = 27,
    Ducked = 28,
    Shared = 58,
    Static = 30,
    Idle = 31,
    Queued = 32,
    Stalled = 33,
    Staged = 136,
    Sleeping = 35,
    Locked = 144,
    Predicted = 74,
    Acked = 38,
    Visible = 78
};
inline const char* toString(SocketStateFast v) {
    switch (v) {
        case SocketStateFast::Unreliable: return "Unreliable";
        case SocketStateFast::Lost: return "Lost";
        case SocketStateFast::Draining: return "Draining";
        case SocketStateFast::Culled: return "Culled";
        case SocketStateFast::Pending: return "Pending";
        case SocketStateFast::Closed: return "Closed";
        case SocketStateFast::Awake: return "Awake";
        case SocketStateFast::Active: return "Active";
        case SocketStateFast::Authoritative: return "Authoritative";
        case SocketStateFast::Resident: return "Resident";
        case SocketStateFast::Sequenced: return "Sequenced";
        case SocketStateFast::Duplicate: return "Duplicate";
        case SocketStateFast::Dirty: return "Dirty";
        case SocketStateFast::Clean: return "Clean";
        case SocketStateFast::Kinematic: return "Kinematic";
        case SocketStateFast::Corrected: return "Corrected";
        case SocketStateFast::Unique: return "Unique";
        case SocketStateFast::Retired: return "Retired";
        case SocketStateFast::Evicted: return "Evicted";
        case SocketStateFast::Resolved: return "Resolved";
        case SocketStateFast::Reliable: return "Reliable";
        case SocketStateFast::Trigger: return "Trigger";
        case SocketStateFast::Sensor: return "Sensor";
        case SocketStateFast::Interpolated: return "Interpolated";
        case SocketStateFast::Looping: return "Looping";
        case SocketStateFast::Occluded: return "Occluded";
        case SocketStateFast::Ordered: return "Ordered";
        case SocketStateFast::Streaming: return "Streaming";
        case SocketStateFast::Ducked: return "Ducked";
        case SocketStateFast::Shared: return "Shared";
        case SocketStateFast::Static: return "Static";
        case SocketStateFast::Idle: return "Idle";
        case SocketStateFast::Queued: return "Queued";
        case SocketStateFast::Stalled: return "Stalled";
        case SocketStateFast::Staged: return "Staged";
        case SocketStateFast::Sleeping: return "Sleeping";
        case SocketStateFast::Locked: return "Locked";
        case SocketStateFast::Predicted: return "Predicted";
        case SocketStateFast::Acked: return "Acked";
        case SocketStateFast::Visible: return "Visible";
    }
    return "?";
}

enum class BucketStateShared : uint16_t {
    Looping = 0,
    Ducked = 2,
    OneShot = 8,
    Shared = 12,
    Static = 4,
    Open = 10,
    Ordered = 13,
    Muted = 14,
    Active = 9,
    Sensor = 11,
    Queued = 15,
    Unreliable = 16,
    Faded = 17,
    Unique = 18,
    Occluded = 19,
    Retired = 60,
    Lost = 32,
    Ready = 20,
    Interpolated = 21,
    Awake = 38,
    Predicted = 40,
    Locked = 84,
    Pending = 88,
    Resolved = 46,
    Staged = 96,
    Dynamic = 50,
    Duplicate = 26,
    Sequenced = 27
};
inline const char* toString(BucketStateShared v) {
    switch (v) {
        case BucketStateShared::Looping: return "Looping";
        case BucketStateShared::Ducked: return "Ducked";
        case BucketStateShared::OneShot: return "OneShot";
        case BucketStateShared::Shared: return "Shared";
        case BucketStateShared::Static: return "Static";
        case BucketStateShared::Open: return "Open";
        case BucketStateShared::Ordered: return "Ordered";
        case BucketStateShared::Muted: return "Muted";
        case BucketStateShared::Active: return "Active";
        case BucketStateShared::Sensor: return "Sensor";
        case BucketStateShared::Queued: return "Queued";
        case BucketStateShared::Unreliable: return "Unreliable";
        case BucketStateShared::Faded: return "Faded";
        case BucketStateShared::Unique: return "Unique";
        case BucketStateShared::Occluded: return "Occluded";
        case BucketStateShared::Retired: return "Retired";
        case BucketStateShared::Lost: return "Lost";
        case BucketStateShared::Ready: return "Ready";
        case BucketStateShared::Interpolated: return "Interpolated";
        case BucketStateShared::Awake: return "Awake";
        case BucketStateShared::Predicted: return "Predicted";
        case BucketStateShared::Locked: return "Locked";
        case BucketStateShared::Pending: return "Pending";
        case BucketStateShared::Resolved: return "Resolved";
        case BucketStateShared::Staged: return "Staged";
        case BucketStateShared::Dynamic: return "Dynamic";
        case BucketStateShared::Duplicate: return "Duplicate";
        case BucketStateShared::Sequenced: return "Sequenced";
    }
    return "?";
}

enum class LayerStatePacked : uint16_t {
    Draining = 0,
    Dynamic = 1,
    Late = 4,
    Authoritative = 3,
    Culled = 8,
    Staged = 10,
    Sensor = 12,
    Corrected = 28,
    Unique = 9,
    Faded = 18,
    Pending = 11,
    Awake = 22,
    Clean = 24,
    Static = 26,
    Looping = 56,
    OneShot = 15,
    Sleeping = 32,
    Streaming = 17,
    Evicted = 19,
    Interpolated = 38,
    Kinematic = 20,
    Resident = 84,
    Occluded = 44,
    Queued = 23,
    Reliable = 96,
    Duplicate = 100,
    Dirty = 27,
    Lost = 54,
    Ducked = 29,
    Resolved = 30,
    Ordered = 31,
    Locked = 62,
    Acked = 33
};
inline const char* toString(LayerStatePacked v) {
    switch (v) {
        case LayerStatePacked::Draining: return "Draining";
        case LayerStatePacked::Dynamic: return "Dynamic";
        case LayerStatePacked::Late: return "Late";
        case LayerStatePacked::Authoritative: return "Authoritative";
        case LayerStatePacked::Culled: return "Culled";
        case LayerStatePacked::Staged: return "Staged";
        case LayerStatePacked::Sensor: return "Sensor";
        case LayerStatePacked::Corrected: return "Corrected";
        case LayerStatePacked::Unique: return "Unique";
        case LayerStatePacked::Faded: return "Faded";
        case LayerStatePacked::Pending: return "Pending";
        case LayerStatePacked::Awake: return "Awake";
        case LayerStatePacked::Clean: return "Clean";
        case LayerStatePacked::Static: return "Static";
        case LayerStatePacked::Looping: return "Looping";
        case LayerStatePacked::OneShot: return "OneShot";
        case LayerStatePacked::Sleeping: return "Sleeping";
        case LayerStatePacked::Streaming: return "Streaming";
        case LayerStatePacked::Evicted: return "Evicted";
        case LayerStatePacked::Interpolated: return "Interpolated";
        case LayerStatePacked::Kinematic: return "Kinematic";
        case LayerStatePacked::Resident: return "Resident";
        case LayerStatePacked::Occluded: return "Occluded";
        case LayerStatePacked::Queued: return "Queued";
        case LayerStatePacked::Reliable: return "Reliable";
        case LayerStatePacked::Duplicate: return "Duplicate";
        case LayerStatePacked::Dirty: return "Dirty";
        case LayerStatePacked::Lost: return "Lost";
        case LayerStatePacked::Ducked: return "Ducked";
        case LayerStatePacked::Resolved: return "Resolved";
        case LayerStatePacked::Ordered: return "Ordered";
        case LayerStatePacked::Locked: return "Locked";
        case LayerStatePacked::Acked: return "Acked";
    }
    return "?";
}

enum class TileModeSparse : uint16_t {
    Ordered = 0,
    Visible = 1,
    Duplicate = 8,
    Unique = 6,
    Occluded = 4,
    Clean = 5,
    Draining = 7,
    Dirty = 28,
    Ready = 16,
    Culled = 9,
    Open = 10,
    Stalled = 11,
    Idle = 12,
    Evicted = 13
};
inline const char* toString(TileModeSparse v) {
    switch (v) {
        case TileModeSparse::Ordered: return "Ordered";
        case TileModeSparse::Visible: return "Visible";
        case TileModeSparse::Duplicate: return "Duplicate";
        case TileModeSparse::Unique: return "Unique";
        case TileModeSparse::Occluded: return "Occluded";
        case TileModeSparse::Clean: return "Clean";
        case TileModeSparse::Draining: return "Draining";
        case TileModeSparse::Dirty: return "Dirty";
        case TileModeSparse::Ready: return "Ready";
        case TileModeSparse::Culled: return "Culled";
        case TileModeSparse::Open: return "Open";
        case TileModeSparse::Stalled: return "Stalled";
        case TileModeSparse::Idle: return "Idle";
        case TileModeSparse::Evicted: return "Evicted";
    }
    return "?";
}

enum class EpochMode : uint16_t {
    Duplicate = 0,
    Sleeping = 1,
    Dirty = 2,
    Retired = 12,
    Late = 4,
    Faded = 5,
    Kinematic = 24,
    Closed = 28,
    Shared = 8,
    Staged = 9,
    Muted = 40,
    Lost = 11,
    Static = 48,
    Culled = 13,
    Authoritative = 56,
    Predicted = 60,
    Dynamic = 32,
    Pending = 34,
    Visible = 18,
    None = 19,
    Sequenced = 20,
    Streaming = 84,
    Draining = 22,
    Unreliable = 92,
    Idle = 25,
    Active = 50,
    Locked = 26,
    Open = 27,
    Stalled = 57,
    Resident = 29,
    Looping = 61,
    Unique = 31,
    Interpolated = 64,
    Trigger = 66,
    Resolved = 136,
    Ducked = 35,
    Queued = 144,
    Acked = 37,
    Clean = 76,
    OneShot = 156
};
inline const char* toString(EpochMode v) {
    switch (v) {
        case EpochMode::Duplicate: return "Duplicate";
        case EpochMode::Sleeping: return "Sleeping";
        case EpochMode::Dirty: return "Dirty";
        case EpochMode::Retired: return "Retired";
        case EpochMode::Late: return "Late";
        case EpochMode::Faded: return "Faded";
        case EpochMode::Kinematic: return "Kinematic";
        case EpochMode::Closed: return "Closed";
        case EpochMode::Shared: return "Shared";
        case EpochMode::Staged: return "Staged";
        case EpochMode::Muted: return "Muted";
        case EpochMode::Lost: return "Lost";
        case EpochMode::Static: return "Static";
        case EpochMode::Culled: return "Culled";
        case EpochMode::Authoritative: return "Authoritative";
        case EpochMode::Predicted: return "Predicted";
        case EpochMode::Dynamic: return "Dynamic";
        case EpochMode::Pending: return "Pending";
        case EpochMode::Visible: return "Visible";
        case EpochMode::None: return "None";
        case EpochMode::Sequenced: return "Sequenced";
        case EpochMode::Streaming: return "Streaming";
        case EpochMode::Draining: return "Draining";
        case EpochMode::Unreliable: return "Unreliable";
        case EpochMode::Idle: return "Idle";
        case EpochMode::Active: return "Active";
        case EpochMode::Locked: return "Locked";
        case EpochMode::Open: return "Open";
        case EpochMode::Stalled: return "Stalled";
        case EpochMode::Resident: return "Resident";
        case EpochMode::Looping: return "Looping";
        case EpochMode::Unique: return "Unique";
        case EpochMode::Interpolated: return "Interpolated";
        case EpochMode::Trigger: return "Trigger";
        case EpochMode::Resolved: return "Resolved";
        case EpochMode::Ducked: return "Ducked";
        case EpochMode::Queued: return "Queued";
        case EpochMode::Acked: return "Acked";
        case EpochMode::Clean: return "Clean";
        case EpochMode::OneShot: return "OneShot";
    }
    return "?";
}

// BoneVec: 3-component vector helpers.
struct BoneVec { float x, y, z; };
inline BoneVec operator+(BoneVec a, BoneVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline BoneVec operator-(BoneVec a, BoneVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline BoneVec operator*(BoneVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(BoneVec a, BoneVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline BoneVec cross(BoneVec a, BoneVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(BoneVec a) { return std::sqrt(dot(a, a)); }
inline BoneVec normalize(BoneVec a) { const float l = length(a); return l > 1e-6f ? a * (1.0f / l) : BoneVec{0, 0, 0}; }
inline BoneVec lerp(BoneVec a, BoneVec b, float t) { return a + (b - a) * t; }

// PacketRegistry: generation-counted resource handles for frame-graph passes.
struct HandlePacketRegistry { uint32_t index : 20; uint32_t gen : 12; };
template <typename T>
class PacketRegistry {
public:
    HandlePacketRegistry create(T v) {
        uint32_t i;
        if (!free_.empty()) { i = free_.back(); free_.pop_back(); }
        else { i = static_cast<uint32_t>(items_.size()); items_.emplace_back(); gens_.push_back(1); }
        items_[i] = std::move(v);
        return {i, gens_[i]};
    }
    T* get(HandlePacketRegistry h) { return h.index < items_.size() && gens_[h.index] == h.gen ? &items_[h.index] : nullptr; }
    void destroy(HandlePacketRegistry h) {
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

// BatchSinkOrdered: ring of formatted log records; oldest overwritten when full.
class BatchSinkOrdered {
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
    struct Rec { uint8_t level; uint64_t tick; char sub[24]; char msg[248]; };
    Rec recs_[1024];
    size_t head_ = 0;
    uint64_t tick_ = 0;
};

enum class SpanModeSparse : uint16_t {
    Awake = 0,
    Locked = 1,
    Active = 2,
    Open = 12,
    Stalled = 4,
    Predicted = 5,
    Dynamic = 24,
    Late = 14,
    Unreliable = 16,
    Idle = 18,
    Dirty = 40,
    Corrected = 22,
    None = 25,
    Sequenced = 13,
    Duplicate = 28,
    Sleeping = 60,
    OneShot = 17,
    Resolved = 68,
    Faded = 72,
    Kinematic = 19,
    Unique = 20,
    Pending = 42,
    Closed = 88
};
inline const char* toString(SpanModeSparse v) {
    switch (v) {
        case SpanModeSparse::Awake: return "Awake";
        case SpanModeSparse::Locked: return "Locked";
        case SpanModeSparse::Active: return "Active";
        case SpanModeSparse::Open: return "Open";
        case SpanModeSparse::Stalled: return "Stalled";
        case SpanModeSparse::Predicted: return "Predicted";
        case SpanModeSparse::Dynamic: return "Dynamic";
        case SpanModeSparse::Late: return "Late";
        case SpanModeSparse::Unreliable: return "Unreliable";
        case SpanModeSparse::Idle: return "Idle";
        case SpanModeSparse::Dirty: return "Dirty";
        case SpanModeSparse::Corrected: return "Corrected";
        case SpanModeSparse::None: return "None";
        case SpanModeSparse::Sequenced: return "Sequenced";
        case SpanModeSparse::Duplicate: return "Duplicate";
        case SpanModeSparse::Sleeping: return "Sleeping";
        case SpanModeSparse::OneShot: return "OneShot";
        case SpanModeSparse::Resolved: return "Resolved";
        case SpanModeSparse::Faded: return "Faded";
        case SpanModeSparse::Kinematic: return "Kinematic";
        case SpanModeSparse::Unique: return "Unique";
        case SpanModeSparse::Pending: return "Pending";
        case SpanModeSparse::Closed: return "Closed";
    }
    return "?";
}

inline uint32_t hashPacketMixLinear(const void* data, size_t n, uint32_t seed = 0x0BC36AFDu) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x439725A7u; k = (k << 16) | (k >> 16); k *= 0x97C1E1B9u;
        h ^= k; h = (h << 11) | (h >> 21); h = h * 5 + 0x3B247CF9u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x439725A7u; t = (t << 16) | (t >> 16); t *= 0x97C1E1B9u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

enum class SpanModePacked : uint16_t {
    Interpolated = 0,
    Occluded = 2,
    Culled = 8,
    Muted = 6,
    Unique = 16,
    Streaming = 5,
    Draining = 7,
    Looping = 14,
    Static = 9,
    Resolved = 36,
    Stalled = 10,
    Duplicate = 11,
    None = 12,
    Active = 52,
    Unreliable = 15,
    Ready = 17,
    Visible = 18,
    Dynamic = 68,
    Authoritative = 19,
    Ordered = 38,
    Retired = 80
};
inline const char* toString(SpanModePacked v) {
    switch (v) {
        case SpanModePacked::Interpolated: return "Interpolated";
        case SpanModePacked::Occluded: return "Occluded";
        case SpanModePacked::Culled: return "Culled";
        case SpanModePacked::Muted: return "Muted";
        case SpanModePacked::Unique: return "Unique";
        case SpanModePacked::Streaming: return "Streaming";
        case SpanModePacked::Draining: return "Draining";
        case SpanModePacked::Looping: return "Looping";
        case SpanModePacked::Static: return "Static";
        case SpanModePacked::Resolved: return "Resolved";
        case SpanModePacked::Stalled: return "Stalled";
        case SpanModePacked::Duplicate: return "Duplicate";
        case SpanModePacked::None: return "None";
        case SpanModePacked::Active: return "Active";
        case SpanModePacked::Unreliable: return "Unreliable";
        case SpanModePacked::Ready: return "Ready";
        case SpanModePacked::Visible: return "Visible";
        case SpanModePacked::Dynamic: return "Dynamic";
        case SpanModePacked::Authoritative: return "Authoritative";
        case SpanModePacked::Ordered: return "Ordered";
        case SpanModePacked::Retired: return "Retired";
    }
    return "?";
}

} // namespace ath::render
