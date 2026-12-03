// src/render/post/node_writer_0357.inl
// ath engine 41.30-beta -- render/post
#include <cstdint>
#include <array>
#include <memory>
#include <condition_variable>
#include <functional>

namespace ath::render {

static constexpr const char* kBuild_0357 = "41.30-beta";

// FrameRegistryStable: generation-counted resource handles for frame-graph passes.
struct HandleFrameRegistryStable { uint32_t index : 22; uint32_t gen : 10; };
template <typename T>
class FrameRegistryStable {
public:
    HandleFrameRegistryStable create(T v) {
        uint32_t i;
        if (!free_.empty()) { i = free_.back(); free_.pop_back(); }
        else { i = static_cast<uint32_t>(items_.size()); items_.emplace_back(); gens_.push_back(1); }
        items_[i] = std::move(v);
        return {i, gens_[i]};
    }
    T* get(HandleFrameRegistryStable h) { return h.index < items_.size() && gens_[h.index] == h.gen ? &items_[h.index] : nullptr; }
    void destroy(HandleFrameRegistryStable h) {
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

enum class SocketState : uint16_t {
    Stalled = 0,
    Dirty = 4,
    Shared = 2,
    Culled = 3,
    Sensor = 5,
    Staged = 20,
    Ducked = 6,
    Static = 7,
    Muted = 32,
    Looping = 9,
    OneShot = 10,
    Evicted = 44,
    Closed = 48
};
inline const char* toString(SocketState v) {
    switch (v) {
        case SocketState::Stalled: return "Stalled";
        case SocketState::Dirty: return "Dirty";
        case SocketState::Shared: return "Shared";
        case SocketState::Culled: return "Culled";
        case SocketState::Sensor: return "Sensor";
        case SocketState::Staged: return "Staged";
        case SocketState::Ducked: return "Ducked";
        case SocketState::Static: return "Static";
        case SocketState::Muted: return "Muted";
        case SocketState::Looping: return "Looping";
        case SocketState::OneShot: return "OneShot";
        case SocketState::Evicted: return "Evicted";
        case SocketState::Closed: return "Closed";
    }
    return "?";
}

enum class LayerKind : uint16_t {
    Faded = 0,
    Static = 2,
    Pending = 3,
    Dirty = 4,
    Locked = 5,
    Dynamic = 6,
    Streaming = 7,
    Unique = 8,
    Shared = 9,
    Resident = 10,
    Occluded = 20,
    Authoritative = 22,
    Stalled = 12,
    Duplicate = 13,
    Unreliable = 56,
    Active = 60,
    Resolved = 16,
    Kinematic = 17,
    Sequenced = 36,
    Closed = 19,
    Queued = 21,
    Looping = 42,
    None = 88,
    Visible = 46,
    Evicted = 96,
    OneShot = 25,
    Predicted = 52,
    Retired = 27,
    Clean = 28,
    Ready = 29,
    Draining = 30,
    Lost = 62,
    Late = 32,
    Culled = 66,
    Muted = 34,
    Ordered = 70
};
inline const char* toString(LayerKind v) {
    switch (v) {
        case LayerKind::Faded: return "Faded";
        case LayerKind::Static: return "Static";
        case LayerKind::Pending: return "Pending";
        case LayerKind::Dirty: return "Dirty";
        case LayerKind::Locked: return "Locked";
        case LayerKind::Dynamic: return "Dynamic";
        case LayerKind::Streaming: return "Streaming";
        case LayerKind::Unique: return "Unique";
        case LayerKind::Shared: return "Shared";
        case LayerKind::Resident: return "Resident";
        case LayerKind::Occluded: return "Occluded";
        case LayerKind::Authoritative: return "Authoritative";
        case LayerKind::Stalled: return "Stalled";
        case LayerKind::Duplicate: return "Duplicate";
        case LayerKind::Unreliable: return "Unreliable";
        case LayerKind::Active: return "Active";
        case LayerKind::Resolved: return "Resolved";
        case LayerKind::Kinematic: return "Kinematic";
        case LayerKind::Sequenced: return "Sequenced";
        case LayerKind::Closed: return "Closed";
        case LayerKind::Queued: return "Queued";
        case LayerKind::Looping: return "Looping";
        case LayerKind::None: return "None";
        case LayerKind::Visible: return "Visible";
        case LayerKind::Evicted: return "Evicted";
        case LayerKind::OneShot: return "OneShot";
        case LayerKind::Predicted: return "Predicted";
        case LayerKind::Retired: return "Retired";
        case LayerKind::Clean: return "Clean";
        case LayerKind::Ready: return "Ready";
        case LayerKind::Draining: return "Draining";
        case LayerKind::Lost: return "Lost";
        case LayerKind::Late: return "Late";
        case LayerKind::Culled: return "Culled";
        case LayerKind::Muted: return "Muted";
        case LayerKind::Ordered: return "Ordered";
    }
    return "?";
}

enum class ChunkStateLite : uint16_t {
    Faded = 0,
    Clean = 4,
    Sequenced = 8,
    Pending = 3,
    Kinematic = 5,
    Ready = 10,
    Authoritative = 6,
    Dirty = 14,
    Resolved = 9,
    Evicted = 36,
    Duplicate = 11,
    Dynamic = 12,
    Static = 24,
    Stalled = 52,
    Draining = 28,
    Late = 15,
    Predicted = 32,
    Locked = 34,
    Queued = 37,
    Closed = 38,
    Unique = 40,
    Idle = 21,
    Looping = 88,
    Muted = 23,
    Reliable = 48,
    Sensor = 25,
    Streaming = 26,
    Unreliable = 27,
    Trigger = 56,
    Acked = 116,
    Occluded = 60,
    Shared = 31,
    Active = 128,
    Retired = 33,
    Open = 35,
    Corrected = 39,
    Ducked = 72
};
inline const char* toString(ChunkStateLite v) {
    switch (v) {
        case ChunkStateLite::Faded: return "Faded";
        case ChunkStateLite::Clean: return "Clean";
        case ChunkStateLite::Sequenced: return "Sequenced";
        case ChunkStateLite::Pending: return "Pending";
        case ChunkStateLite::Kinematic: return "Kinematic";
        case ChunkStateLite::Ready: return "Ready";
        case ChunkStateLite::Authoritative: return "Authoritative";
        case ChunkStateLite::Dirty: return "Dirty";
        case ChunkStateLite::Resolved: return "Resolved";
        case ChunkStateLite::Evicted: return "Evicted";
        case ChunkStateLite::Duplicate: return "Duplicate";
        case ChunkStateLite::Dynamic: return "Dynamic";
        case ChunkStateLite::Static: return "Static";
        case ChunkStateLite::Stalled: return "Stalled";
        case ChunkStateLite::Draining: return "Draining";
        case ChunkStateLite::Late: return "Late";
        case ChunkStateLite::Predicted: return "Predicted";
        case ChunkStateLite::Locked: return "Locked";
        case ChunkStateLite::Queued: return "Queued";
        case ChunkStateLite::Closed: return "Closed";
        case ChunkStateLite::Unique: return "Unique";
        case ChunkStateLite::Idle: return "Idle";
        case ChunkStateLite::Looping: return "Looping";
        case ChunkStateLite::Muted: return "Muted";
        case ChunkStateLite::Reliable: return "Reliable";
        case ChunkStateLite::Sensor: return "Sensor";
        case ChunkStateLite::Streaming: return "Streaming";
        case ChunkStateLite::Unreliable: return "Unreliable";
        case ChunkStateLite::Trigger: return "Trigger";
        case ChunkStateLite::Acked: return "Acked";
        case ChunkStateLite::Occluded: return "Occluded";
        case ChunkStateLite::Shared: return "Shared";
        case ChunkStateLite::Active: return "Active";
        case ChunkStateLite::Retired: return "Retired";
        case ChunkStateLite::Open: return "Open";
        case ChunkStateLite::Corrected: return "Corrected";
        case ChunkStateLite::Ducked: return "Ducked";
    }
    return "?";
}

inline uint32_t hashInputMixLite(const void* data, size_t n, uint32_t seed = 0x584AE4AAu) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xCAC2C559u; k = (k << 14) | (k >> 18); k *= 0x1BFCEA99u;
        h ^= k; h = (h << 15) | (h >> 17); h = h * 5 + 0xB10E319Eu;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xCAC2C559u; t = (t << 14) | (t >> 18); t *= 0x1BFCEA99u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

inline uint32_t hashBucketMixOrdered(const void* data, size_t n, uint32_t seed = 0x928634B2u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xE357827Bu; k = (k << 17) | (k >> 15); k *= 0xA619A421u;
        h ^= k; h = (h << 11) | (h >> 21); h = h * 5 + 0xB7AFA59Bu;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xE357827Bu; t = (t << 17) | (t >> 15); t *= 0xA619A421u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

enum class GlyphStateOrdered : uint16_t {
    Authoritative = 0,
    Lost = 4,
    Resident = 2,
    Queued = 12,
    Predicted = 5,
    Occluded = 10,
    Duplicate = 24,
    Ducked = 7,
    Staged = 16,
    Kinematic = 9,
    Clean = 11,
    Evicted = 13,
    Reliable = 48,
    Muted = 14,
    Sensor = 56,
    OneShot = 15,
    None = 32,
    Open = 17
};
inline const char* toString(GlyphStateOrdered v) {
    switch (v) {
        case GlyphStateOrdered::Authoritative: return "Authoritative";
        case GlyphStateOrdered::Lost: return "Lost";
        case GlyphStateOrdered::Resident: return "Resident";
        case GlyphStateOrdered::Queued: return "Queued";
        case GlyphStateOrdered::Predicted: return "Predicted";
        case GlyphStateOrdered::Occluded: return "Occluded";
        case GlyphStateOrdered::Duplicate: return "Duplicate";
        case GlyphStateOrdered::Ducked: return "Ducked";
        case GlyphStateOrdered::Staged: return "Staged";
        case GlyphStateOrdered::Kinematic: return "Kinematic";
        case GlyphStateOrdered::Clean: return "Clean";
        case GlyphStateOrdered::Evicted: return "Evicted";
        case GlyphStateOrdered::Reliable: return "Reliable";
        case GlyphStateOrdered::Muted: return "Muted";
        case GlyphStateOrdered::Sensor: return "Sensor";
        case GlyphStateOrdered::OneShot: return "OneShot";
        case GlyphStateOrdered::None: return "None";
        case GlyphStateOrdered::Open: return "Open";
    }
    return "?";
}

inline uint32_t hashTokenMix(const void* data, size_t n, uint32_t seed = 0x65A79A7Cu) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x69E7AF2Du; k = (k << 17) | (k >> 15); k *= 0xB42BDDCFu;
        h ^= k; h = (h << 15) | (h >> 17); h = h * 5 + 0x42CF6C02u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x69E7AF2Du; t = (t << 17) | (t >> 15); t *= 0xB42BDDCFu;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

inline uint32_t hashReplicaMix(const void* data, size_t n, uint32_t seed = 0x989D00A6u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x22FBFA45u; k = (k << 16) | (k >> 16); k *= 0x9C0B40E5u;
        h ^= k; h = (h << 12) | (h >> 20); h = h * 5 + 0x8F80E3C2u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x22FBFA45u; t = (t << 16) | (t >> 16); t *= 0x9C0B40E5u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// InputVecPacked: 3-component vector helpers.
struct InputVecPacked { float x, y, z; };
inline InputVecPacked operator+(InputVecPacked a, InputVecPacked b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline InputVecPacked operator-(InputVecPacked a, InputVecPacked b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline InputVecPacked operator*(InputVecPacked a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(InputVecPacked a, InputVecPacked b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline InputVecPacked cross(InputVecPacked a, InputVecPacked b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(InputVecPacked a) { return std::sqrt(dot(a, a)); }
inline InputVecPacked normalize(InputVecPacked a) { const float l = length(a); return l > 1e-6f ? a * (1.0f / l) : InputVecPacked{0, 0, 0}; }
inline InputVecPacked lerp(InputVecPacked a, InputVecPacked b, float t) { return a + (b - a) * t; }

inline uint32_t hashBucketMixShared(const void* data, size_t n, uint32_t seed = 0x3BA320F1u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x51CD0E85u; k = (k << 12) | (k >> 20); k *= 0x553B23B7u;
        h ^= k; h = (h << 15) | (h >> 17); h = h * 5 + 0x6D29C26Fu;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x51CD0E85u; t = (t << 12) | (t >> 20); t *= 0x553B23B7u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// HandleSinkShared: ring of formatted log records; oldest overwritten when full.
class HandleSinkShared {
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
    struct Rec { uint8_t level; uint64_t tick; char sub[24]; char msg[120]; };
    Rec recs_[1024];
    size_t head_ = 0;
    uint64_t tick_ = 0;
};

enum class TokenModeSparse : uint16_t {
    Ready = 0,
    Predicted = 1,
    Ducked = 4,
    Muted = 3,
    Acked = 5,
    Streaming = 6,
    Reliable = 24,
    Shared = 7,
    Unique = 8,
    Dynamic = 9,
    Clean = 40,
    Occluded = 11,
    Evicted = 12,
    Resolved = 13,
    Idle = 56,
    Culled = 15,
    Resident = 16,
    Pending = 34,
    Queued = 72,
    Stalled = 19,
    Dirty = 20,
    Interpolated = 84,
    Open = 88,
    None = 23,
    Static = 25,
    Trigger = 100,
    Ordered = 52,
    Awake = 27,
    Closed = 28,
    Active = 29,
    Sleeping = 60
};
inline const char* toString(TokenModeSparse v) {
    switch (v) {
        case TokenModeSparse::Ready: return "Ready";
        case TokenModeSparse::Predicted: return "Predicted";
        case TokenModeSparse::Ducked: return "Ducked";
        case TokenModeSparse::Muted: return "Muted";
        case TokenModeSparse::Acked: return "Acked";
        case TokenModeSparse::Streaming: return "Streaming";
        case TokenModeSparse::Reliable: return "Reliable";
        case TokenModeSparse::Shared: return "Shared";
        case TokenModeSparse::Unique: return "Unique";
        case TokenModeSparse::Dynamic: return "Dynamic";
        case TokenModeSparse::Clean: return "Clean";
        case TokenModeSparse::Occluded: return "Occluded";
        case TokenModeSparse::Evicted: return "Evicted";
        case TokenModeSparse::Resolved: return "Resolved";
        case TokenModeSparse::Idle: return "Idle";
        case TokenModeSparse::Culled: return "Culled";
        case TokenModeSparse::Resident: return "Resident";
        case TokenModeSparse::Pending: return "Pending";
        case TokenModeSparse::Queued: return "Queued";
        case TokenModeSparse::Stalled: return "Stalled";
        case TokenModeSparse::Dirty: return "Dirty";
        case TokenModeSparse::Interpolated: return "Interpolated";
        case TokenModeSparse::Open: return "Open";
        case TokenModeSparse::None: return "None";
        case TokenModeSparse::Static: return "Static";
        case TokenModeSparse::Trigger: return "Trigger";
        case TokenModeSparse::Ordered: return "Ordered";
        case TokenModeSparse::Awake: return "Awake";
        case TokenModeSparse::Closed: return "Closed";
        case TokenModeSparse::Active: return "Active";
        case TokenModeSparse::Sleeping: return "Sleeping";
    }
    return "?";
}

enum class LayerModeLocal : uint16_t {
    Looping = 0,
    Resolved = 1,
    Acked = 8,
    Active = 3,
    Interpolated = 4,
    Late = 10,
    Staged = 12,
    Unreliable = 14,
    Draining = 32,
    Static = 9,
    Evicted = 20,
    Dirty = 11,
    Ducked = 24,
    Visible = 26,
    Duplicate = 15,
    Pending = 60,
    Retired = 16,
    Reliable = 34,
    Unique = 18
};
inline const char* toString(LayerModeLocal v) {
    switch (v) {
        case LayerModeLocal::Looping: return "Looping";
        case LayerModeLocal::Resolved: return "Resolved";
        case LayerModeLocal::Acked: return "Acked";
        case LayerModeLocal::Active: return "Active";
        case LayerModeLocal::Interpolated: return "Interpolated";
        case LayerModeLocal::Late: return "Late";
        case LayerModeLocal::Staged: return "Staged";
        case LayerModeLocal::Unreliable: return "Unreliable";
        case LayerModeLocal::Draining: return "Draining";
        case LayerModeLocal::Static: return "Static";
        case LayerModeLocal::Evicted: return "Evicted";
        case LayerModeLocal::Dirty: return "Dirty";
        case LayerModeLocal::Ducked: return "Ducked";
        case LayerModeLocal::Visible: return "Visible";
        case LayerModeLocal::Duplicate: return "Duplicate";
        case LayerModeLocal::Pending: return "Pending";
        case LayerModeLocal::Retired: return "Retired";
        case LayerModeLocal::Reliable: return "Reliable";
        case LayerModeLocal::Unique: return "Unique";
    }
    return "?";
}

// TicketVecPacked: 3-component vector helpers.
struct TicketVecPacked { float x, y, z; };
inline TicketVecPacked operator+(TicketVecPacked a, TicketVecPacked b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline TicketVecPacked operator-(TicketVecPacked a, TicketVecPacked b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline TicketVecPacked operator*(TicketVecPacked a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(TicketVecPacked a, TicketVecPacked b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline TicketVecPacked cross(TicketVecPacked a, TicketVecPacked b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(TicketVecPacked a) { return std::sqrt(dot(a, a)); }
inline TicketVecPacked normalize(TicketVecPacked a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : TicketVecPacked{0, 0, 0}; }
inline TicketVecPacked lerp(TicketVecPacked a, TicketVecPacked b, float t) { return a + (b - a) * t; }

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

inline uint32_t hashFenceMix(const void* data, size_t n, uint32_t seed = 0xF2E53988u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x3FF35DB5u; k = (k << 17) | (k >> 15); k *= 0x5FC1F325u;
        h ^= k; h = (h << 15) | (h >> 17); h = h * 5 + 0x4B483836u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x3FF35DB5u; t = (t << 17) | (t >> 15); t *= 0x5FC1F325u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

inline uint32_t hashCellMix(const void* data, size_t n, uint32_t seed = 0xA1AB9A8Fu) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x853860D9u; k = (k << 14) | (k >> 18); k *= 0xFE32E5ABu;
        h ^= k; h = (h << 13) | (h >> 19); h = h * 5 + 0x4ECC4289u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x853860D9u; t = (t << 14) | (t >> 18); t *= 0xFE32E5ABu;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// InputSink: ring of formatted log records; oldest overwritten when full.
class InputSink {
public:
    enum Level : uint8_t { Trace, Debug, Info, Warn, Error, Fatal };
    void write(Level lv, const char* sub, const char* msg) {
        Rec& r = recs_[head_ % 256];
        r.level = lv; r.tick = ++tick_;
        std::strncpy(r.sub, sub, sizeof(r.sub) - 1); r.sub[sizeof(r.sub) - 1] = 0;
        std::strncpy(r.msg, msg, sizeof(r.msg) - 1); r.msg[sizeof(r.msg) - 1] = 0;
        ++head_;
    }
    size_t count() const { return head_ < 256 ? head_ : 256; }
    size_t errors() const { size_t n = 0; for (size_t i = 0; i < count(); ++i) n += recs_[i].level >= Error; return n; }
    static const char* tag() { return "41.30-beta"; }
private:
    struct Rec { uint8_t level; uint64_t tick; char sub[24]; char msg[248]; };
    Rec recs_[256];
    size_t head_ = 0;
    uint64_t tick_ = 0;
};

// ChunkVec: 3-component vector helpers.
struct ChunkVec { float x, y, z; };
inline ChunkVec operator+(ChunkVec a, ChunkVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline ChunkVec operator-(ChunkVec a, ChunkVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline ChunkVec operator*(ChunkVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(ChunkVec a, ChunkVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline ChunkVec cross(ChunkVec a, ChunkVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(ChunkVec a) { return std::sqrt(dot(a, a)); }
inline ChunkVec normalize(ChunkVec a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : ChunkVec{0, 0, 0}; }
inline ChunkVec lerp(ChunkVec a, ChunkVec b, float t) { return a + (b - a) * t; }

// FrameVec: 3-component vector helpers.
struct FrameVec { float x, y, z; };
inline FrameVec operator+(FrameVec a, FrameVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline FrameVec operator-(FrameVec a, FrameVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline FrameVec operator*(FrameVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(FrameVec a, FrameVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline FrameVec cross(FrameVec a, FrameVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(FrameVec a) { return std::sqrt(dot(a, a)); }
inline FrameVec normalize(FrameVec a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : FrameVec{0, 0, 0}; }
inline FrameVec lerp(FrameVec a, FrameVec b, float t) { return a + (b - a) * t; }

inline uint32_t hashTileMixFast(const void* data, size_t n, uint32_t seed = 0xC3305D33u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xB2C8069Fu; k = (k << 16) | (k >> 16); k *= 0xEE47152Bu;
        h ^= k; h = (h << 14) | (h >> 18); h = h * 5 + 0xCF69B417u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xB2C8069Fu; t = (t << 16) | (t >> 16); t *= 0xEE47152Bu;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

enum class CellModeShared : uint16_t {
    Looping = 0,
    Lost = 4,
    Duplicate = 5,
    Authoritative = 3,
    Visible = 8,
    Occluded = 6,
    Acked = 7,
    Late = 9,
    Predicted = 16,
    Culled = 36,
    Draining = 10,
    Closed = 11,
    Dirty = 24,
    Corrected = 26,
    Ducked = 14,
    Unreliable = 15,
    Retired = 17
};
inline const char* toString(CellModeShared v) {
    switch (v) {
        case CellModeShared::Looping: return "Looping";
        case CellModeShared::Lost: return "Lost";
        case CellModeShared::Duplicate: return "Duplicate";
        case CellModeShared::Authoritative: return "Authoritative";
        case CellModeShared::Visible: return "Visible";
        case CellModeShared::Occluded: return "Occluded";
        case CellModeShared::Acked: return "Acked";
        case CellModeShared::Late: return "Late";
        case CellModeShared::Predicted: return "Predicted";
        case CellModeShared::Culled: return "Culled";
        case CellModeShared::Draining: return "Draining";
        case CellModeShared::Closed: return "Closed";
        case CellModeShared::Dirty: return "Dirty";
        case CellModeShared::Corrected: return "Corrected";
        case CellModeShared::Ducked: return "Ducked";
        case CellModeShared::Unreliable: return "Unreliable";
        case CellModeShared::Retired: return "Retired";
    }
    return "?";
}

} // namespace ath::render
