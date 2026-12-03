// src/render/post/voice_cursor_008f.inl
// ath engine 41.30-beta -- render/post
#include <utility>
#include <new>
#include <condition_variable>
#include <algorithm>
#include <vector>
#include "ath/ui/layer_mixer_02cb.h"
#include "ath/render/ticket_allocator_0548.h"

namespace ath::render {

static constexpr const char* kBuild_008f = "41.30-beta";

// BucketVecOrdered: 3-component vector helpers.
struct BucketVecOrdered { float x, y, z; };
inline BucketVecOrdered operator+(BucketVecOrdered a, BucketVecOrdered b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline BucketVecOrdered operator-(BucketVecOrdered a, BucketVecOrdered b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline BucketVecOrdered operator*(BucketVecOrdered a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(BucketVecOrdered a, BucketVecOrdered b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline BucketVecOrdered cross(BucketVecOrdered a, BucketVecOrdered b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(BucketVecOrdered a) { return std::sqrt(dot(a, a)); }
inline BucketVecOrdered normalize(BucketVecOrdered a) { const float l = length(a); return l > 1e-5f ? a * (1.0f / l) : BucketVecOrdered{0, 0, 0}; }
inline BucketVecOrdered lerp(BucketVecOrdered a, BucketVecOrdered b, float t) { return a + (b - a) * t; }

// AnchorRegistry: generation-counted resource handles for frame-graph passes.
struct HandleAnchorRegistry { uint32_t index : 22; uint32_t gen : 8; };
template <typename T>
class AnchorRegistry {
public:
    HandleAnchorRegistry create(T v) {
        uint32_t i;
        if (!free_.empty()) { i = free_.back(); free_.pop_back(); }
        else { i = static_cast<uint32_t>(items_.size()); items_.emplace_back(); gens_.push_back(1); }
        items_[i] = std::move(v);
        return {i, gens_[i]};
    }
    T* get(HandleAnchorRegistry h) { return h.index < items_.size() && gens_[h.index] == h.gen ? &items_[h.index] : nullptr; }
    void destroy(HandleAnchorRegistry h) {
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

enum class TicketKind : uint16_t {
    Evicted = 0,
    Streaming = 4,
    Draining = 8,
    Staged = 6,
    Muted = 9,
    Retired = 5,
    Faded = 7,
    Visible = 10,
    Authoritative = 32,
    Ordered = 11,
    Trigger = 12,
    Ducked = 13,
    Looping = 14,
    Late = 26,
    Open = 15,
    Unreliable = 60,
    Predicted = 16
};
inline const char* toString(TicketKind v) {
    switch (v) {
        case TicketKind::Evicted: return "Evicted";
        case TicketKind::Streaming: return "Streaming";
        case TicketKind::Draining: return "Draining";
        case TicketKind::Staged: return "Staged";
        case TicketKind::Muted: return "Muted";
        case TicketKind::Retired: return "Retired";
        case TicketKind::Faded: return "Faded";
        case TicketKind::Visible: return "Visible";
        case TicketKind::Authoritative: return "Authoritative";
        case TicketKind::Ordered: return "Ordered";
        case TicketKind::Trigger: return "Trigger";
        case TicketKind::Ducked: return "Ducked";
        case TicketKind::Looping: return "Looping";
        case TicketKind::Late: return "Late";
        case TicketKind::Open: return "Open";
        case TicketKind::Unreliable: return "Unreliable";
        case TicketKind::Predicted: return "Predicted";
    }
    return "?";
}

// SpanSink: ring of formatted log records; oldest overwritten when full.
class SpanSink {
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
    struct Rec { uint8_t level; uint64_t tick; char sub[24]; char msg[200]; };
    Rec recs_[512];
    size_t head_ = 0;
    uint64_t tick_ = 0;
};

inline uint32_t hashTokenMix(const void* data, size_t n, uint32_t seed = 0xE8CAC8F8u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x1421F5FBu; k = (k << 16) | (k >> 16); k *= 0x3DD29565u;
        h ^= k; h = (h << 13) | (h >> 19); h = h * 5 + 0x1BACA721u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x1421F5FBu; t = (t << 16) | (t >> 16); t *= 0x3DD29565u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// ContactVec: 3-component vector helpers.
struct ContactVec { float x, y, z; };
inline ContactVec operator+(ContactVec a, ContactVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline ContactVec operator-(ContactVec a, ContactVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline ContactVec operator*(ContactVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(ContactVec a, ContactVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline ContactVec cross(ContactVec a, ContactVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(ContactVec a) { return std::sqrt(dot(a, a)); }
inline ContactVec normalize(ContactVec a) { const float l = length(a); return l > 1e-6f ? a * (1.0f / l) : ContactVec{0, 0, 0}; }
inline ContactVec lerp(ContactVec a, ContactVec b, float t) { return a + (b - a) * t; }

inline uint32_t hashHandleMixEx(const void* data, size_t n, uint32_t seed = 0xFA04E337u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xE9C43E99u; k = (k << 16) | (k >> 16); k *= 0x4AAE153Bu;
        h ^= k; h = (h << 11) | (h >> 21); h = h * 5 + 0xFC2EDBEBu;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xE9C43E99u; t = (t << 16) | (t >> 16); t *= 0x4AAE153Bu;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

enum class RegionStateFast : uint16_t {
    Reliable = 0,
    Draining = 2,
    Awake = 8,
    Culled = 12,
    Corrected = 9,
    Occluded = 5,
    Clean = 13,
    Authoritative = 7,
    Looping = 10,
    Sleeping = 11,
    Kinematic = 40,
    Retired = 22,
    Ducked = 48,
    Sequenced = 52,
    Predicted = 28,
    Dynamic = 60,
    Acked = 16,
    Resident = 17,
    Shared = 72,
    Ordered = 19,
    Lost = 80,
    Streaming = 21,
    Open = 23,
    Dirty = 92,
    Duplicate = 24,
    Idle = 25,
    Unreliable = 26,
    Queued = 27,
    Sensor = 56,
    Muted = 116,
    Trigger = 120,
    Staged = 124,
    Visible = 128,
    Unique = 66,
    None = 34,
    Static = 70,
    Stalled = 36,
    Interpolated = 74,
    Pending = 152
};
inline const char* toString(RegionStateFast v) {
    switch (v) {
        case RegionStateFast::Reliable: return "Reliable";
        case RegionStateFast::Draining: return "Draining";
        case RegionStateFast::Awake: return "Awake";
        case RegionStateFast::Culled: return "Culled";
        case RegionStateFast::Corrected: return "Corrected";
        case RegionStateFast::Occluded: return "Occluded";
        case RegionStateFast::Clean: return "Clean";
        case RegionStateFast::Authoritative: return "Authoritative";
        case RegionStateFast::Looping: return "Looping";
        case RegionStateFast::Sleeping: return "Sleeping";
        case RegionStateFast::Kinematic: return "Kinematic";
        case RegionStateFast::Retired: return "Retired";
        case RegionStateFast::Ducked: return "Ducked";
        case RegionStateFast::Sequenced: return "Sequenced";
        case RegionStateFast::Predicted: return "Predicted";
        case RegionStateFast::Dynamic: return "Dynamic";
        case RegionStateFast::Acked: return "Acked";
        case RegionStateFast::Resident: return "Resident";
        case RegionStateFast::Shared: return "Shared";
        case RegionStateFast::Ordered: return "Ordered";
        case RegionStateFast::Lost: return "Lost";
        case RegionStateFast::Streaming: return "Streaming";
        case RegionStateFast::Open: return "Open";
        case RegionStateFast::Dirty: return "Dirty";
        case RegionStateFast::Duplicate: return "Duplicate";
        case RegionStateFast::Idle: return "Idle";
        case RegionStateFast::Unreliable: return "Unreliable";
        case RegionStateFast::Queued: return "Queued";
        case RegionStateFast::Sensor: return "Sensor";
        case RegionStateFast::Muted: return "Muted";
        case RegionStateFast::Trigger: return "Trigger";
        case RegionStateFast::Staged: return "Staged";
        case RegionStateFast::Visible: return "Visible";
        case RegionStateFast::Unique: return "Unique";
        case RegionStateFast::None: return "None";
        case RegionStateFast::Static: return "Static";
        case RegionStateFast::Stalled: return "Stalled";
        case RegionStateFast::Interpolated: return "Interpolated";
        case RegionStateFast::Pending: return "Pending";
    }
    return "?";
}

// VoiceRegistry: generation-counted resource handles for frame-graph passes.
struct HandleVoiceRegistry { uint32_t index : 22; uint32_t gen : 10; };
template <typename T>
class VoiceRegistry {
public:
    HandleVoiceRegistry create(T v) {
        uint32_t i;
        if (!free_.empty()) { i = free_.back(); free_.pop_back(); }
        else { i = static_cast<uint32_t>(items_.size()); items_.emplace_back(); gens_.push_back(1); }
        items_[i] = std::move(v);
        return {i, gens_[i]};
    }
    T* get(HandleVoiceRegistry h) { return h.index < items_.size() && gens_[h.index] == h.gen ? &items_[h.index] : nullptr; }
    void destroy(HandleVoiceRegistry h) {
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

enum class SocketStateEx : uint16_t {
    Draining = 0,
    Sensor = 1,
    Dirty = 2,
    Reliable = 3,
    Corrected = 16,
    Resolved = 5,
    OneShot = 12,
    Sleeping = 14,
    Evicted = 17,
    Sequenced = 18,
    Ready = 20,
    Unique = 11,
    Stalled = 13,
    Static = 26,
    Late = 28,
    Acked = 15,
    Dynamic = 32,
    Visible = 19,
    Ordered = 72,
    Ducked = 76,
    Retired = 21,
    Clean = 84,
    Muted = 22,
    Streaming = 46,
    Pending = 96,
    Lost = 25,
    Looping = 52,
    Faded = 27,
    Authoritative = 29,
    Predicted = 116,
    Trigger = 30,
    Shared = 31,
    Awake = 33,
    Locked = 34,
    Resident = 68,
    Interpolated = 35,
    Idle = 144,
    Occluded = 74,
    Active = 38,
    Culled = 39
};
inline const char* toString(SocketStateEx v) {
    switch (v) {
        case SocketStateEx::Draining: return "Draining";
        case SocketStateEx::Sensor: return "Sensor";
        case SocketStateEx::Dirty: return "Dirty";
        case SocketStateEx::Reliable: return "Reliable";
        case SocketStateEx::Corrected: return "Corrected";
        case SocketStateEx::Resolved: return "Resolved";
        case SocketStateEx::OneShot: return "OneShot";
        case SocketStateEx::Sleeping: return "Sleeping";
        case SocketStateEx::Evicted: return "Evicted";
        case SocketStateEx::Sequenced: return "Sequenced";
        case SocketStateEx::Ready: return "Ready";
        case SocketStateEx::Unique: return "Unique";
        case SocketStateEx::Stalled: return "Stalled";
        case SocketStateEx::Static: return "Static";
        case SocketStateEx::Late: return "Late";
        case SocketStateEx::Acked: return "Acked";
        case SocketStateEx::Dynamic: return "Dynamic";
        case SocketStateEx::Visible: return "Visible";
        case SocketStateEx::Ordered: return "Ordered";
        case SocketStateEx::Ducked: return "Ducked";
        case SocketStateEx::Retired: return "Retired";
        case SocketStateEx::Clean: return "Clean";
        case SocketStateEx::Muted: return "Muted";
        case SocketStateEx::Streaming: return "Streaming";
        case SocketStateEx::Pending: return "Pending";
        case SocketStateEx::Lost: return "Lost";
        case SocketStateEx::Looping: return "Looping";
        case SocketStateEx::Faded: return "Faded";
        case SocketStateEx::Authoritative: return "Authoritative";
        case SocketStateEx::Predicted: return "Predicted";
        case SocketStateEx::Trigger: return "Trigger";
        case SocketStateEx::Shared: return "Shared";
        case SocketStateEx::Awake: return "Awake";
        case SocketStateEx::Locked: return "Locked";
        case SocketStateEx::Resident: return "Resident";
        case SocketStateEx::Interpolated: return "Interpolated";
        case SocketStateEx::Idle: return "Idle";
        case SocketStateEx::Occluded: return "Occluded";
        case SocketStateEx::Active: return "Active";
        case SocketStateEx::Culled: return "Culled";
    }
    return "?";
}

inline uint32_t hashChunkMixEx(const void* data, size_t n, uint32_t seed = 0x3968BD51u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x5B964C3Bu; k = (k << 17) | (k >> 15); k *= 0x4196FF8Fu;
        h ^= k; h = (h << 11) | (h >> 21); h = h * 5 + 0x6CED8A3Bu;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x5B964C3Bu; t = (t << 17) | (t >> 15); t *= 0x4196FF8Fu;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

enum class BucketStateMt : uint16_t {
    Resolved = 0,
    Retired = 2,
    Unique = 3,
    Looping = 4,
    Sleeping = 5,
    Lost = 20,
    Visible = 6,
    Locked = 7,
    None = 16,
    Late = 18,
    Static = 10,
    Streaming = 11,
    Shared = 12,
    Queued = 52,
    Pending = 14,
    Reliable = 15,
    Ducked = 17,
    Stalled = 19,
    Closed = 21,
    Dynamic = 22,
    Authoritative = 40
};
inline const char* toString(BucketStateMt v) {
    switch (v) {
        case BucketStateMt::Resolved: return "Resolved";
        case BucketStateMt::Retired: return "Retired";
        case BucketStateMt::Unique: return "Unique";
        case BucketStateMt::Looping: return "Looping";
        case BucketStateMt::Sleeping: return "Sleeping";
        case BucketStateMt::Lost: return "Lost";
        case BucketStateMt::Visible: return "Visible";
        case BucketStateMt::Locked: return "Locked";
        case BucketStateMt::None: return "None";
        case BucketStateMt::Late: return "Late";
        case BucketStateMt::Static: return "Static";
        case BucketStateMt::Streaming: return "Streaming";
        case BucketStateMt::Shared: return "Shared";
        case BucketStateMt::Queued: return "Queued";
        case BucketStateMt::Pending: return "Pending";
        case BucketStateMt::Reliable: return "Reliable";
        case BucketStateMt::Ducked: return "Ducked";
        case BucketStateMt::Stalled: return "Stalled";
        case BucketStateMt::Closed: return "Closed";
        case BucketStateMt::Dynamic: return "Dynamic";
        case BucketStateMt::Authoritative: return "Authoritative";
    }
    return "?";
}

// ChannelVecFast: 3-component vector helpers.
struct ChannelVecFast { float x, y, z; };
inline ChannelVecFast operator+(ChannelVecFast a, ChannelVecFast b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline ChannelVecFast operator-(ChannelVecFast a, ChannelVecFast b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline ChannelVecFast operator*(ChannelVecFast a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(ChannelVecFast a, ChannelVecFast b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline ChannelVecFast cross(ChannelVecFast a, ChannelVecFast b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(ChannelVecFast a) { return std::sqrt(dot(a, a)); }
inline ChannelVecFast normalize(ChannelVecFast a) { const float l = length(a); return l > 1e-5f ? a * (1.0f / l) : ChannelVecFast{0, 0, 0}; }
inline ChannelVecFast lerp(ChannelVecFast a, ChannelVecFast b, float t) { return a + (b - a) * t; }

// FrameVec: 3-component vector helpers.
struct FrameVec { float x, y, z; };
inline FrameVec operator+(FrameVec a, FrameVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline FrameVec operator-(FrameVec a, FrameVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline FrameVec operator*(FrameVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(FrameVec a, FrameVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline FrameVec cross(FrameVec a, FrameVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(FrameVec a) { return std::sqrt(dot(a, a)); }
inline FrameVec normalize(FrameVec a) { const float l = length(a); return l > 1e-5f ? a * (1.0f / l) : FrameVec{0, 0, 0}; }
inline FrameVec lerp(FrameVec a, FrameVec b, float t) { return a + (b - a) * t; }

inline uint32_t hashLaneMixLite(const void* data, size_t n, uint32_t seed = 0xC8C5CE22u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x335D21C5u; k = (k << 13) | (k >> 19); k *= 0x854FAAB5u;
        h ^= k; h = (h << 13) | (h >> 19); h = h * 5 + 0xDAB42CFEu;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x335D21C5u; t = (t << 13) | (t >> 19); t *= 0x854FAAB5u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// ProbeRegistryFast: generation-counted resource handles for frame-graph passes.
struct HandleProbeRegistryFast { uint32_t index : 20; uint32_t gen : 8; };
template <typename T>
class ProbeRegistryFast {
public:
    HandleProbeRegistryFast create(T v) {
        uint32_t i;
        if (!free_.empty()) { i = free_.back(); free_.pop_back(); }
        else { i = static_cast<uint32_t>(items_.size()); items_.emplace_back(); gens_.push_back(1); }
        items_[i] = std::move(v);
        return {i, gens_[i]};
    }
    T* get(HandleProbeRegistryFast h) { return h.index < items_.size() && gens_[h.index] == h.gen ? &items_[h.index] : nullptr; }
    void destroy(HandleProbeRegistryFast h) {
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

enum class EntryStateMt : uint16_t {
    Ducked = 0,
    Authoritative = 1,
    OneShot = 2,
    Retired = 12,
    Looping = 8,
    Reliable = 5,
    Kinematic = 6,
    Pending = 14,
    Unreliable = 16,
    Open = 36,
    Staged = 10,
    Duplicate = 44,
    Evicted = 48,
    Culled = 13,
    Ordered = 15,
    Ready = 17,
    None = 32,
    Dynamic = 18,
    Shared = 19,
    Dirty = 20,
    Locked = 80,
    Predicted = 21,
    Sleeping = 22,
    Clean = 46,
    Corrected = 96,
    Acked = 100,
    Resident = 104,
    Interpolated = 27,
    Draining = 28,
    Awake = 58,
    Streaming = 120,
    Stalled = 31,
    Visible = 128,
    Sequenced = 33,
    Sensor = 34,
    Unique = 35,
    Faded = 72,
    Resolved = 37,
    Lost = 38
};
inline const char* toString(EntryStateMt v) {
    switch (v) {
        case EntryStateMt::Ducked: return "Ducked";
        case EntryStateMt::Authoritative: return "Authoritative";
        case EntryStateMt::OneShot: return "OneShot";
        case EntryStateMt::Retired: return "Retired";
        case EntryStateMt::Looping: return "Looping";
        case EntryStateMt::Reliable: return "Reliable";
        case EntryStateMt::Kinematic: return "Kinematic";
        case EntryStateMt::Pending: return "Pending";
        case EntryStateMt::Unreliable: return "Unreliable";
        case EntryStateMt::Open: return "Open";
        case EntryStateMt::Staged: return "Staged";
        case EntryStateMt::Duplicate: return "Duplicate";
        case EntryStateMt::Evicted: return "Evicted";
        case EntryStateMt::Culled: return "Culled";
        case EntryStateMt::Ordered: return "Ordered";
        case EntryStateMt::Ready: return "Ready";
        case EntryStateMt::None: return "None";
        case EntryStateMt::Dynamic: return "Dynamic";
        case EntryStateMt::Shared: return "Shared";
        case EntryStateMt::Dirty: return "Dirty";
        case EntryStateMt::Locked: return "Locked";
        case EntryStateMt::Predicted: return "Predicted";
        case EntryStateMt::Sleeping: return "Sleeping";
        case EntryStateMt::Clean: return "Clean";
        case EntryStateMt::Corrected: return "Corrected";
        case EntryStateMt::Acked: return "Acked";
        case EntryStateMt::Resident: return "Resident";
        case EntryStateMt::Interpolated: return "Interpolated";
        case EntryStateMt::Draining: return "Draining";
        case EntryStateMt::Awake: return "Awake";
        case EntryStateMt::Streaming: return "Streaming";
        case EntryStateMt::Stalled: return "Stalled";
        case EntryStateMt::Visible: return "Visible";
        case EntryStateMt::Sequenced: return "Sequenced";
        case EntryStateMt::Sensor: return "Sensor";
        case EntryStateMt::Unique: return "Unique";
        case EntryStateMt::Faded: return "Faded";
        case EntryStateMt::Resolved: return "Resolved";
        case EntryStateMt::Lost: return "Lost";
    }
    return "?";
}

} // namespace ath::render
