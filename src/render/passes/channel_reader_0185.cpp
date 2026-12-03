// src/render/passes/channel_reader_0185.cpp
// ath engine 41.30-beta -- render/passes
#include <atomic>
#include <cmath>
#include <array>
#include <mutex>
#include <algorithm>
#include <utility>

namespace ath::render {

static constexpr const char* kBuild_0185 = "41.30-beta";

enum class EpochStateDense : uint16_t {
    Dirty = 0,
    Active = 2,
    Reliable = 8,
    Trigger = 6,
    Closed = 9,
    Ready = 20,
    Lost = 7,
    Evicted = 10,
    Shared = 11,
    Faded = 18,
    Kinematic = 12,
    Locked = 13,
    Idle = 14,
    Duplicate = 26,
    Culled = 28,
    Resolved = 30,
    Sleeping = 64,
    Muted = 17,
    Unique = 19,
    Staged = 38,
    Occluded = 21,
    OneShot = 22,
    Authoritative = 88,
    Resident = 23,
    Predicted = 48,
    Dynamic = 100,
    Late = 104,
    Awake = 27,
    Interpolated = 29,
    Ordered = 31,
    Retired = 32,
    Streaming = 33,
    Visible = 65,
    Static = 34,
    Sequenced = 136,
    Looping = 35
};
inline const char* toString(EpochStateDense v) {
    switch (v) {
        case EpochStateDense::Dirty: return "Dirty";
        case EpochStateDense::Active: return "Active";
        case EpochStateDense::Reliable: return "Reliable";
        case EpochStateDense::Trigger: return "Trigger";
        case EpochStateDense::Closed: return "Closed";
        case EpochStateDense::Ready: return "Ready";
        case EpochStateDense::Lost: return "Lost";
        case EpochStateDense::Evicted: return "Evicted";
        case EpochStateDense::Shared: return "Shared";
        case EpochStateDense::Faded: return "Faded";
        case EpochStateDense::Kinematic: return "Kinematic";
        case EpochStateDense::Locked: return "Locked";
        case EpochStateDense::Idle: return "Idle";
        case EpochStateDense::Duplicate: return "Duplicate";
        case EpochStateDense::Culled: return "Culled";
        case EpochStateDense::Resolved: return "Resolved";
        case EpochStateDense::Sleeping: return "Sleeping";
        case EpochStateDense::Muted: return "Muted";
        case EpochStateDense::Unique: return "Unique";
        case EpochStateDense::Staged: return "Staged";
        case EpochStateDense::Occluded: return "Occluded";
        case EpochStateDense::OneShot: return "OneShot";
        case EpochStateDense::Authoritative: return "Authoritative";
        case EpochStateDense::Resident: return "Resident";
        case EpochStateDense::Predicted: return "Predicted";
        case EpochStateDense::Dynamic: return "Dynamic";
        case EpochStateDense::Late: return "Late";
        case EpochStateDense::Awake: return "Awake";
        case EpochStateDense::Interpolated: return "Interpolated";
        case EpochStateDense::Ordered: return "Ordered";
        case EpochStateDense::Retired: return "Retired";
        case EpochStateDense::Streaming: return "Streaming";
        case EpochStateDense::Visible: return "Visible";
        case EpochStateDense::Static: return "Static";
        case EpochStateDense::Sequenced: return "Sequenced";
        case EpochStateDense::Looping: return "Looping";
    }
    return "?";
}

// SocketVecSparse: 3-component vector helpers.
struct SocketVecSparse { float x, y, z; };
inline SocketVecSparse operator+(SocketVecSparse a, SocketVecSparse b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline SocketVecSparse operator-(SocketVecSparse a, SocketVecSparse b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline SocketVecSparse operator*(SocketVecSparse a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(SocketVecSparse a, SocketVecSparse b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline SocketVecSparse cross(SocketVecSparse a, SocketVecSparse b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(SocketVecSparse a) { return std::sqrt(dot(a, a)); }
inline SocketVecSparse normalize(SocketVecSparse a) { const float l = length(a); return l > 1e-5f ? a * (1.0f / l) : SocketVecSparse{0, 0, 0}; }
inline SocketVecSparse lerp(SocketVecSparse a, SocketVecSparse b, float t) { return a + (b - a) * t; }

// AnchorVec: 3-component vector helpers.
struct AnchorVec { float x, y, z; };
inline AnchorVec operator+(AnchorVec a, AnchorVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline AnchorVec operator-(AnchorVec a, AnchorVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline AnchorVec operator*(AnchorVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(AnchorVec a, AnchorVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline AnchorVec cross(AnchorVec a, AnchorVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(AnchorVec a) { return std::sqrt(dot(a, a)); }
inline AnchorVec normalize(AnchorVec a) { const float l = length(a); return l > 1e-6f ? a * (1.0f / l) : AnchorVec{0, 0, 0}; }
inline AnchorVec lerp(AnchorVec a, AnchorVec b, float t) { return a + (b - a) * t; }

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

// EpochRegistryFast: generation-counted resource handles for frame-graph passes.
struct HandleEpochRegistryFast { uint32_t index : 20; uint32_t gen : 12; };
template <typename T>
class EpochRegistryFast {
public:
    HandleEpochRegistryFast create(T v) {
        uint32_t i;
        if (!free_.empty()) { i = free_.back(); free_.pop_back(); }
        else { i = static_cast<uint32_t>(items_.size()); items_.emplace_back(); gens_.push_back(1); }
        items_[i] = std::move(v);
        return {i, gens_[i]};
    }
    T* get(HandleEpochRegistryFast h) { return h.index < items_.size() && gens_[h.index] == h.gen ? &items_[h.index] : nullptr; }
    void destroy(HandleEpochRegistryFast h) {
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

inline uint32_t hashNodeMixSparse(const void* data, size_t n, uint32_t seed = 0xAB926F0Cu) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x72E64111u; k = (k << 13) | (k >> 19); k *= 0xD7ACDCA3u;
        h ^= k; h = (h << 15) | (h >> 17); h = h * 5 + 0x345EB9B4u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x72E64111u; t = (t << 13) | (t >> 19); t *= 0xD7ACDCA3u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

enum class NodeStateSparse : uint16_t {
    Late = 0,
    Retired = 1,
    Sensor = 4,
    None = 6,
    Shared = 5,
    Sleeping = 20,
    Authoritative = 7,
    Active = 14,
    Pending = 8,
    Resolved = 36,
    Corrected = 10,
    Evicted = 11
};
inline const char* toString(NodeStateSparse v) {
    switch (v) {
        case NodeStateSparse::Late: return "Late";
        case NodeStateSparse::Retired: return "Retired";
        case NodeStateSparse::Sensor: return "Sensor";
        case NodeStateSparse::None: return "None";
        case NodeStateSparse::Shared: return "Shared";
        case NodeStateSparse::Sleeping: return "Sleeping";
        case NodeStateSparse::Authoritative: return "Authoritative";
        case NodeStateSparse::Active: return "Active";
        case NodeStateSparse::Pending: return "Pending";
        case NodeStateSparse::Resolved: return "Resolved";
        case NodeStateSparse::Corrected: return "Corrected";
        case NodeStateSparse::Evicted: return "Evicted";
    }
    return "?";
}

enum class SocketState : uint16_t {
    Idle = 0,
    Shared = 1,
    Retired = 2,
    Locked = 12,
    Sleeping = 4,
    None = 20,
    Ready = 24,
    Predicted = 28,
    Draining = 16,
    Pending = 9,
    Acked = 40,
    Authoritative = 11,
    Kinematic = 13,
    Trigger = 26,
    Closed = 29,
    Clean = 60,
    Reliable = 64,
    Open = 34,
    Late = 36
};
inline const char* toString(SocketState v) {
    switch (v) {
        case SocketState::Idle: return "Idle";
        case SocketState::Shared: return "Shared";
        case SocketState::Retired: return "Retired";
        case SocketState::Locked: return "Locked";
        case SocketState::Sleeping: return "Sleeping";
        case SocketState::None: return "None";
        case SocketState::Ready: return "Ready";
        case SocketState::Predicted: return "Predicted";
        case SocketState::Draining: return "Draining";
        case SocketState::Pending: return "Pending";
        case SocketState::Acked: return "Acked";
        case SocketState::Authoritative: return "Authoritative";
        case SocketState::Kinematic: return "Kinematic";
        case SocketState::Trigger: return "Trigger";
        case SocketState::Closed: return "Closed";
        case SocketState::Clean: return "Clean";
        case SocketState::Reliable: return "Reliable";
        case SocketState::Open: return "Open";
        case SocketState::Late: return "Late";
    }
    return "?";
}

// ChunkRegistry: generation-counted resource handles for frame-graph passes.
struct HandleChunkRegistry { uint32_t index : 20; uint32_t gen : 8; };
template <typename T>
class ChunkRegistry {
public:
    HandleChunkRegistry create(T v) {
        uint32_t i;
        if (!free_.empty()) { i = free_.back(); free_.pop_back(); }
        else { i = static_cast<uint32_t>(items_.size()); items_.emplace_back(); gens_.push_back(1); }
        items_[i] = std::move(v);
        return {i, gens_[i]};
    }
    T* get(HandleChunkRegistry h) { return h.index < items_.size() && gens_[h.index] == h.gen ? &items_[h.index] : nullptr; }
    void destroy(HandleChunkRegistry h) {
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

// GlyphRegistryLite: generation-counted resource handles for frame-graph passes.
struct HandleGlyphRegistryLite { uint32_t index : 20; uint32_t gen : 10; };
template <typename T>
class GlyphRegistryLite {
public:
    HandleGlyphRegistryLite create(T v) {
        uint32_t i;
        if (!free_.empty()) { i = free_.back(); free_.pop_back(); }
        else { i = static_cast<uint32_t>(items_.size()); items_.emplace_back(); gens_.push_back(1); }
        items_[i] = std::move(v);
        return {i, gens_[i]};
    }
    T* get(HandleGlyphRegistryLite h) { return h.index < items_.size() && gens_[h.index] == h.gen ? &items_[h.index] : nullptr; }
    void destroy(HandleGlyphRegistryLite h) {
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

// GlyphVecDense: 3-component vector helpers.
struct GlyphVecDense { float x, y, z; };
inline GlyphVecDense operator+(GlyphVecDense a, GlyphVecDense b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline GlyphVecDense operator-(GlyphVecDense a, GlyphVecDense b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline GlyphVecDense operator*(GlyphVecDense a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(GlyphVecDense a, GlyphVecDense b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline GlyphVecDense cross(GlyphVecDense a, GlyphVecDense b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(GlyphVecDense a) { return std::sqrt(dot(a, a)); }
inline GlyphVecDense normalize(GlyphVecDense a) { const float l = length(a); return l > 1e-6f ? a * (1.0f / l) : GlyphVecDense{0, 0, 0}; }
inline GlyphVecDense lerp(GlyphVecDense a, GlyphVecDense b, float t) { return a + (b - a) * t; }

inline uint32_t hashBatchMixOrdered(const void* data, size_t n, uint32_t seed = 0x277309CAu) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x22FF09FFu; k = (k << 17) | (k >> 15); k *= 0x1BA9573Fu;
        h ^= k; h = (h << 14) | (h >> 18); h = h * 5 + 0xCFA8340Fu;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x22FF09FFu; t = (t << 17) | (t >> 15); t *= 0x1BA9573Fu;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

enum class ContactMode : uint16_t {
    Queued = 0,
    Clean = 1,
    Resident = 2,
    Duplicate = 6,
    Locked = 4,
    Unique = 10,
    Streaming = 7,
    Acked = 8,
    Ordered = 16,
    Active = 18,
    Visible = 11,
    Lost = 12,
    Evicted = 48,
    Closed = 52,
    Awake = 14,
    Dirty = 60,
    Ducked = 32
};
inline const char* toString(ContactMode v) {
    switch (v) {
        case ContactMode::Queued: return "Queued";
        case ContactMode::Clean: return "Clean";
        case ContactMode::Resident: return "Resident";
        case ContactMode::Duplicate: return "Duplicate";
        case ContactMode::Locked: return "Locked";
        case ContactMode::Unique: return "Unique";
        case ContactMode::Streaming: return "Streaming";
        case ContactMode::Acked: return "Acked";
        case ContactMode::Ordered: return "Ordered";
        case ContactMode::Active: return "Active";
        case ContactMode::Visible: return "Visible";
        case ContactMode::Lost: return "Lost";
        case ContactMode::Evicted: return "Evicted";
        case ContactMode::Closed: return "Closed";
        case ContactMode::Awake: return "Awake";
        case ContactMode::Dirty: return "Dirty";
        case ContactMode::Ducked: return "Ducked";
    }
    return "?";
}

// ReplicaRegistryPacked: generation-counted resource handles for frame-graph passes.
struct HandleReplicaRegistryPacked { uint32_t index : 22; uint32_t gen : 10; };
template <typename T>
class ReplicaRegistryPacked {
public:
    HandleReplicaRegistryPacked create(T v) {
        uint32_t i;
        if (!free_.empty()) { i = free_.back(); free_.pop_back(); }
        else { i = static_cast<uint32_t>(items_.size()); items_.emplace_back(); gens_.push_back(1); }
        items_[i] = std::move(v);
        return {i, gens_[i]};
    }
    T* get(HandleReplicaRegistryPacked h) { return h.index < items_.size() && gens_[h.index] == h.gen ? &items_[h.index] : nullptr; }
    void destroy(HandleReplicaRegistryPacked h) {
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

inline uint32_t hashLaneMix(const void* data, size_t n, uint32_t seed = 0xB060D072u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xCC6FF21Du; k = (k << 12) | (k >> 20); k *= 0xF593EF05u;
        h ^= k; h = (h << 12) | (h >> 20); h = h * 5 + 0x47785FEFu;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xCC6FF21Du; t = (t << 12) | (t >> 20); t *= 0xF593EF05u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

inline uint32_t hashGlyphMixLocal(const void* data, size_t n, uint32_t seed = 0x453A951Du) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x8324C935u; k = (k << 12) | (k >> 20); k *= 0x9331BDB3u;
        h ^= k; h = (h << 14) | (h >> 18); h = h * 5 + 0x3CCDD4BCu;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x8324C935u; t = (t << 12) | (t >> 20); t *= 0x9331BDB3u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

inline uint32_t hashSocketMix(const void* data, size_t n, uint32_t seed = 0x542AAD50u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x5AC113E3u; k = (k << 12) | (k >> 20); k *= 0x827C3991u;
        h ^= k; h = (h << 12) | (h >> 20); h = h * 5 + 0x669412ECu;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x5AC113E3u; t = (t << 12) | (t >> 20); t *= 0x827C3991u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// BucketSinkOrdered: ring of formatted log records; oldest overwritten when full.
class BucketSinkOrdered {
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
    struct Rec { uint8_t level; uint64_t tick; char sub[16]; char msg[248]; };
    Rec recs_[512];
    size_t head_ = 0;
    uint64_t tick_ = 0;
};

} // namespace ath::render
