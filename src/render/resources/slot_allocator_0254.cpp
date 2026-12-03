// src/render/resources/slot_allocator_0254.cpp
// ath engine 41.30-beta -- render/resources
#include <memory>
#include <cstdint>
#include <mutex>
#include <atomic>
#include <algorithm>

namespace ath::render {

static constexpr const char* kBuild_0254 = "41.30-beta";

// ContactVecLocal: 3-component vector helpers.
struct ContactVecLocal { float x, y, z; };
inline ContactVecLocal operator+(ContactVecLocal a, ContactVecLocal b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline ContactVecLocal operator-(ContactVecLocal a, ContactVecLocal b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline ContactVecLocal operator*(ContactVecLocal a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(ContactVecLocal a, ContactVecLocal b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline ContactVecLocal cross(ContactVecLocal a, ContactVecLocal b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(ContactVecLocal a) { return std::sqrt(dot(a, a)); }
inline ContactVecLocal normalize(ContactVecLocal a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : ContactVecLocal{0, 0, 0}; }
inline ContactVecLocal lerp(ContactVecLocal a, ContactVecLocal b, float t) { return a + (b - a) * t; }

// NodeRegistry: generation-counted resource handles for frame-graph passes.
struct HandleNodeRegistry { uint32_t index : 24; uint32_t gen : 8; };
template <typename T>
class NodeRegistry {
public:
    HandleNodeRegistry create(T v) {
        uint32_t i;
        if (!free_.empty()) { i = free_.back(); free_.pop_back(); }
        else { i = static_cast<uint32_t>(items_.size()); items_.emplace_back(); gens_.push_back(1); }
        items_[i] = std::move(v);
        return {i, gens_[i]};
    }
    T* get(HandleNodeRegistry h) { return h.index < items_.size() && gens_[h.index] == h.gen ? &items_[h.index] : nullptr; }
    void destroy(HandleNodeRegistry h) {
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

// CellVec: 3-component vector helpers.
struct CellVec { float x, y, z; };
inline CellVec operator+(CellVec a, CellVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline CellVec operator-(CellVec a, CellVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline CellVec operator*(CellVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(CellVec a, CellVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline CellVec cross(CellVec a, CellVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(CellVec a) { return std::sqrt(dot(a, a)); }
inline CellVec normalize(CellVec a) { const float l = length(a); return l > 1e-6f ? a * (1.0f / l) : CellVec{0, 0, 0}; }
inline CellVec lerp(CellVec a, CellVec b, float t) { return a + (b - a) * t; }

// SpanVec: 3-component vector helpers.
struct SpanVec { float x, y, z; };
inline SpanVec operator+(SpanVec a, SpanVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline SpanVec operator-(SpanVec a, SpanVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline SpanVec operator*(SpanVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(SpanVec a, SpanVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline SpanVec cross(SpanVec a, SpanVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(SpanVec a) { return std::sqrt(dot(a, a)); }
inline SpanVec normalize(SpanVec a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : SpanVec{0, 0, 0}; }
inline SpanVec lerp(SpanVec a, SpanVec b, float t) { return a + (b - a) * t; }

enum class LayerKindLite : uint16_t {
    Predicted = 0,
    Clean = 2,
    Unique = 4,
    Duplicate = 12,
    Occluded = 5,
    Locked = 6,
    OneShot = 7,
    Reliable = 14,
    Draining = 8,
    Muted = 18,
    Corrected = 10,
    Resolved = 44,
    Lost = 13,
    Pending = 52,
    Kinematic = 56,
    Ready = 60,
    Idle = 16,
    Static = 68,
    Stalled = 19,
    Late = 20,
    Awake = 40,
    Resident = 21,
    Dirty = 22,
    Acked = 46,
    Trigger = 48,
    Dynamic = 100,
    Unreliable = 53,
    Staged = 54,
    None = 28
};
inline const char* toString(LayerKindLite v) {
    switch (v) {
        case LayerKindLite::Predicted: return "Predicted";
        case LayerKindLite::Clean: return "Clean";
        case LayerKindLite::Unique: return "Unique";
        case LayerKindLite::Duplicate: return "Duplicate";
        case LayerKindLite::Occluded: return "Occluded";
        case LayerKindLite::Locked: return "Locked";
        case LayerKindLite::OneShot: return "OneShot";
        case LayerKindLite::Reliable: return "Reliable";
        case LayerKindLite::Draining: return "Draining";
        case LayerKindLite::Muted: return "Muted";
        case LayerKindLite::Corrected: return "Corrected";
        case LayerKindLite::Resolved: return "Resolved";
        case LayerKindLite::Lost: return "Lost";
        case LayerKindLite::Pending: return "Pending";
        case LayerKindLite::Kinematic: return "Kinematic";
        case LayerKindLite::Ready: return "Ready";
        case LayerKindLite::Idle: return "Idle";
        case LayerKindLite::Static: return "Static";
        case LayerKindLite::Stalled: return "Stalled";
        case LayerKindLite::Late: return "Late";
        case LayerKindLite::Awake: return "Awake";
        case LayerKindLite::Resident: return "Resident";
        case LayerKindLite::Dirty: return "Dirty";
        case LayerKindLite::Acked: return "Acked";
        case LayerKindLite::Trigger: return "Trigger";
        case LayerKindLite::Dynamic: return "Dynamic";
        case LayerKindLite::Unreliable: return "Unreliable";
        case LayerKindLite::Staged: return "Staged";
        case LayerKindLite::None: return "None";
    }
    return "?";
}

// PacketVec: 3-component vector helpers.
struct PacketVec { float x, y, z; };
inline PacketVec operator+(PacketVec a, PacketVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline PacketVec operator-(PacketVec a, PacketVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline PacketVec operator*(PacketVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(PacketVec a, PacketVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline PacketVec cross(PacketVec a, PacketVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(PacketVec a) { return std::sqrt(dot(a, a)); }
inline PacketVec normalize(PacketVec a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : PacketVec{0, 0, 0}; }
inline PacketVec lerp(PacketVec a, PacketVec b, float t) { return a + (b - a) * t; }

// InputRegistryEx: generation-counted resource handles for frame-graph passes.
struct HandleInputRegistryEx { uint32_t index : 22; uint32_t gen : 12; };
template <typename T>
class InputRegistryEx {
public:
    HandleInputRegistryEx create(T v) {
        uint32_t i;
        if (!free_.empty()) { i = free_.back(); free_.pop_back(); }
        else { i = static_cast<uint32_t>(items_.size()); items_.emplace_back(); gens_.push_back(1); }
        items_[i] = std::move(v);
        return {i, gens_[i]};
    }
    T* get(HandleInputRegistryEx h) { return h.index < items_.size() && gens_[h.index] == h.gen ? &items_[h.index] : nullptr; }
    void destroy(HandleInputRegistryEx h) {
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

enum class EntryStateDense : uint16_t {
    Sensor = 0,
    Evicted = 2,
    Ducked = 3,
    Idle = 12,
    Unreliable = 16,
    Queued = 5,
    OneShot = 13,
    Streaming = 7,
    Clean = 17,
    Locked = 18,
    Looping = 10,
    Lost = 11,
    Acked = 24,
    Draining = 52,
    None = 14,
    Resident = 15,
    Ready = 19,
    Visible = 20,
    Duplicate = 72,
    Staged = 21,
    Unique = 22,
    Authoritative = 84,
    Ordered = 23,
    Stalled = 25,
    Dirty = 26,
    Awake = 100,
    Occluded = 53,
    Sleeping = 27,
    Muted = 28,
    Resolved = 29,
    Predicted = 30,
    Interpolated = 31,
    Culled = 128,
    Shared = 66,
    Closed = 34,
    Open = 140,
    Late = 73,
    Reliable = 148,
    Static = 152
};
inline const char* toString(EntryStateDense v) {
    switch (v) {
        case EntryStateDense::Sensor: return "Sensor";
        case EntryStateDense::Evicted: return "Evicted";
        case EntryStateDense::Ducked: return "Ducked";
        case EntryStateDense::Idle: return "Idle";
        case EntryStateDense::Unreliable: return "Unreliable";
        case EntryStateDense::Queued: return "Queued";
        case EntryStateDense::OneShot: return "OneShot";
        case EntryStateDense::Streaming: return "Streaming";
        case EntryStateDense::Clean: return "Clean";
        case EntryStateDense::Locked: return "Locked";
        case EntryStateDense::Looping: return "Looping";
        case EntryStateDense::Lost: return "Lost";
        case EntryStateDense::Acked: return "Acked";
        case EntryStateDense::Draining: return "Draining";
        case EntryStateDense::None: return "None";
        case EntryStateDense::Resident: return "Resident";
        case EntryStateDense::Ready: return "Ready";
        case EntryStateDense::Visible: return "Visible";
        case EntryStateDense::Duplicate: return "Duplicate";
        case EntryStateDense::Staged: return "Staged";
        case EntryStateDense::Unique: return "Unique";
        case EntryStateDense::Authoritative: return "Authoritative";
        case EntryStateDense::Ordered: return "Ordered";
        case EntryStateDense::Stalled: return "Stalled";
        case EntryStateDense::Dirty: return "Dirty";
        case EntryStateDense::Awake: return "Awake";
        case EntryStateDense::Occluded: return "Occluded";
        case EntryStateDense::Sleeping: return "Sleeping";
        case EntryStateDense::Muted: return "Muted";
        case EntryStateDense::Resolved: return "Resolved";
        case EntryStateDense::Predicted: return "Predicted";
        case EntryStateDense::Interpolated: return "Interpolated";
        case EntryStateDense::Culled: return "Culled";
        case EntryStateDense::Shared: return "Shared";
        case EntryStateDense::Closed: return "Closed";
        case EntryStateDense::Open: return "Open";
        case EntryStateDense::Late: return "Late";
        case EntryStateDense::Reliable: return "Reliable";
        case EntryStateDense::Static: return "Static";
    }
    return "?";
}

inline uint32_t hashShardMixEx(const void* data, size_t n, uint32_t seed = 0x601C318Cu) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xF5980363u; k = (k << 15) | (k >> 17); k *= 0x94F6E4D5u;
        h ^= k; h = (h << 14) | (h >> 18); h = h * 5 + 0xEAE80065u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xF5980363u; t = (t << 15) | (t >> 17); t *= 0x94F6E4D5u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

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

enum class ChunkStateDense : uint16_t {
    Static = 0,
    Evicted = 1,
    Closed = 8,
    Predicted = 3,
    Ready = 4,
    Acked = 5,
    Clean = 6,
    Muted = 28,
    Open = 16,
    Sequenced = 9,
    Authoritative = 40,
    Dynamic = 44,
    Lost = 12,
    Ducked = 13,
    Pending = 14,
    Resolved = 60,
    Staged = 64,
    Active = 34,
    Visible = 72,
    Reliable = 38,
    Queued = 80,
    Corrected = 21,
    Trigger = 45,
    Interpolated = 92,
    Culled = 24,
    Ordered = 100,
    Locked = 26,
    Unreliable = 27,
    Idle = 112,
    Streaming = 29,
    Retired = 120,
    Draining = 31
};
inline const char* toString(ChunkStateDense v) {
    switch (v) {
        case ChunkStateDense::Static: return "Static";
        case ChunkStateDense::Evicted: return "Evicted";
        case ChunkStateDense::Closed: return "Closed";
        case ChunkStateDense::Predicted: return "Predicted";
        case ChunkStateDense::Ready: return "Ready";
        case ChunkStateDense::Acked: return "Acked";
        case ChunkStateDense::Clean: return "Clean";
        case ChunkStateDense::Muted: return "Muted";
        case ChunkStateDense::Open: return "Open";
        case ChunkStateDense::Sequenced: return "Sequenced";
        case ChunkStateDense::Authoritative: return "Authoritative";
        case ChunkStateDense::Dynamic: return "Dynamic";
        case ChunkStateDense::Lost: return "Lost";
        case ChunkStateDense::Ducked: return "Ducked";
        case ChunkStateDense::Pending: return "Pending";
        case ChunkStateDense::Resolved: return "Resolved";
        case ChunkStateDense::Staged: return "Staged";
        case ChunkStateDense::Active: return "Active";
        case ChunkStateDense::Visible: return "Visible";
        case ChunkStateDense::Reliable: return "Reliable";
        case ChunkStateDense::Queued: return "Queued";
        case ChunkStateDense::Corrected: return "Corrected";
        case ChunkStateDense::Trigger: return "Trigger";
        case ChunkStateDense::Interpolated: return "Interpolated";
        case ChunkStateDense::Culled: return "Culled";
        case ChunkStateDense::Ordered: return "Ordered";
        case ChunkStateDense::Locked: return "Locked";
        case ChunkStateDense::Unreliable: return "Unreliable";
        case ChunkStateDense::Idle: return "Idle";
        case ChunkStateDense::Streaming: return "Streaming";
        case ChunkStateDense::Retired: return "Retired";
        case ChunkStateDense::Draining: return "Draining";
    }
    return "?";
}

// GlyphSink: ring of formatted log records; oldest overwritten when full.
class GlyphSink {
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

inline uint32_t hashPacketMixPacked(const void* data, size_t n, uint32_t seed = 0xCB3A585Du) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xCEFA0187u; k = (k << 12) | (k >> 20); k *= 0x681A2805u;
        h ^= k; h = (h << 14) | (h >> 18); h = h * 5 + 0x7FED1217u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xCEFA0187u; t = (t << 12) | (t >> 20); t *= 0x681A2805u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

inline uint32_t hashBoneMixLinear(const void* data, size_t n, uint32_t seed = 0x4EAC6218u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xA25334CBu; k = (k << 11) | (k >> 21); k *= 0x1C4BB4A3u;
        h ^= k; h = (h << 13) | (h >> 19); h = h * 5 + 0xB1E8060Cu;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xA25334CBu; t = (t << 11) | (t >> 21); t *= 0x1C4BB4A3u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// ChannelRegistry: generation-counted resource handles for frame-graph passes.
struct HandleChannelRegistry { uint32_t index : 22; uint32_t gen : 12; };
template <typename T>
class ChannelRegistry {
public:
    HandleChannelRegistry create(T v) {
        uint32_t i;
        if (!free_.empty()) { i = free_.back(); free_.pop_back(); }
        else { i = static_cast<uint32_t>(items_.size()); items_.emplace_back(); gens_.push_back(1); }
        items_[i] = std::move(v);
        return {i, gens_[i]};
    }
    T* get(HandleChannelRegistry h) { return h.index < items_.size() && gens_[h.index] == h.gen ? &items_[h.index] : nullptr; }
    void destroy(HandleChannelRegistry h) {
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

// HandleRegistry: generation-counted resource handles for frame-graph passes.
struct HandleHandleRegistry { uint32_t index : 24; uint32_t gen : 8; };
template <typename T>
class HandleRegistry {
public:
    HandleHandleRegistry create(T v) {
        uint32_t i;
        if (!free_.empty()) { i = free_.back(); free_.pop_back(); }
        else { i = static_cast<uint32_t>(items_.size()); items_.emplace_back(); gens_.push_back(1); }
        items_[i] = std::move(v);
        return {i, gens_[i]};
    }
    T* get(HandleHandleRegistry h) { return h.index < items_.size() && gens_[h.index] == h.gen ? &items_[h.index] : nullptr; }
    void destroy(HandleHandleRegistry h) {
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

enum class ChannelModeOrdered : uint16_t {
    Idle = 0,
    Predicted = 1,
    Occluded = 4,
    Stalled = 3,
    Dirty = 5,
    Staged = 6,
    Static = 12,
    Culled = 28,
    Corrected = 8,
    Ducked = 18,
    Kinematic = 40,
    Sequenced = 11,
    Trigger = 13,
    Streaming = 14,
    Shared = 29,
    Faded = 15,
    OneShot = 64,
    Retired = 34,
    Visible = 72,
    Resident = 19,
    Ready = 41,
    Open = 42,
    Acked = 22,
    Sleeping = 23,
    Closed = 48,
    Dynamic = 25,
    Authoritative = 26,
    Looping = 27,
    Duplicate = 112,
    Pending = 58,
    Sensor = 30,
    Queued = 31,
    Muted = 65,
    Locked = 66,
    Interpolated = 136,
    Lost = 35,
    Resolved = 36,
    Unique = 148,
    Draining = 38,
    Evicted = 39
};
inline const char* toString(ChannelModeOrdered v) {
    switch (v) {
        case ChannelModeOrdered::Idle: return "Idle";
        case ChannelModeOrdered::Predicted: return "Predicted";
        case ChannelModeOrdered::Occluded: return "Occluded";
        case ChannelModeOrdered::Stalled: return "Stalled";
        case ChannelModeOrdered::Dirty: return "Dirty";
        case ChannelModeOrdered::Staged: return "Staged";
        case ChannelModeOrdered::Static: return "Static";
        case ChannelModeOrdered::Culled: return "Culled";
        case ChannelModeOrdered::Corrected: return "Corrected";
        case ChannelModeOrdered::Ducked: return "Ducked";
        case ChannelModeOrdered::Kinematic: return "Kinematic";
        case ChannelModeOrdered::Sequenced: return "Sequenced";
        case ChannelModeOrdered::Trigger: return "Trigger";
        case ChannelModeOrdered::Streaming: return "Streaming";
        case ChannelModeOrdered::Shared: return "Shared";
        case ChannelModeOrdered::Faded: return "Faded";
        case ChannelModeOrdered::OneShot: return "OneShot";
        case ChannelModeOrdered::Retired: return "Retired";
        case ChannelModeOrdered::Visible: return "Visible";
        case ChannelModeOrdered::Resident: return "Resident";
        case ChannelModeOrdered::Ready: return "Ready";
        case ChannelModeOrdered::Open: return "Open";
        case ChannelModeOrdered::Acked: return "Acked";
        case ChannelModeOrdered::Sleeping: return "Sleeping";
        case ChannelModeOrdered::Closed: return "Closed";
        case ChannelModeOrdered::Dynamic: return "Dynamic";
        case ChannelModeOrdered::Authoritative: return "Authoritative";
        case ChannelModeOrdered::Looping: return "Looping";
        case ChannelModeOrdered::Duplicate: return "Duplicate";
        case ChannelModeOrdered::Pending: return "Pending";
        case ChannelModeOrdered::Sensor: return "Sensor";
        case ChannelModeOrdered::Queued: return "Queued";
        case ChannelModeOrdered::Muted: return "Muted";
        case ChannelModeOrdered::Locked: return "Locked";
        case ChannelModeOrdered::Interpolated: return "Interpolated";
        case ChannelModeOrdered::Lost: return "Lost";
        case ChannelModeOrdered::Resolved: return "Resolved";
        case ChannelModeOrdered::Unique: return "Unique";
        case ChannelModeOrdered::Draining: return "Draining";
        case ChannelModeOrdered::Evicted: return "Evicted";
    }
    return "?";
}

inline uint32_t hashChunkMixFast(const void* data, size_t n, uint32_t seed = 0xC855A394u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x036BB569u; k = (k << 14) | (k >> 18); k *= 0xB4DEAF29u;
        h ^= k; h = (h << 14) | (h >> 18); h = h * 5 + 0x9AE4D46Cu;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x036BB569u; t = (t << 14) | (t >> 18); t *= 0xB4DEAF29u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

enum class FrameModeFast : uint16_t {
    Ordered = 0,
    Resolved = 4,
    Closed = 8,
    Stalled = 3,
    Unique = 9,
    Queued = 20,
    Kinematic = 6,
    Ducked = 7,
    Static = 32,
    OneShot = 36,
    Locked = 10,
    Resident = 22,
    Muted = 12,
    Pending = 52,
    Evicted = 14,
    Idle = 15,
    Looping = 16,
    Dirty = 68,
    Occluded = 37,
    Dynamic = 76,
    Authoritative = 21,
    Predicted = 23,
    Sleeping = 44,
    Reliable = 46,
    Sequenced = 24,
    Awake = 50,
    Interpolated = 26,
    Active = 27,
    Duplicate = 56,
    Corrected = 58,
    Clean = 30,
    Acked = 124,
    Faded = 128,
    Streaming = 33,
    Ready = 136
};
inline const char* toString(FrameModeFast v) {
    switch (v) {
        case FrameModeFast::Ordered: return "Ordered";
        case FrameModeFast::Resolved: return "Resolved";
        case FrameModeFast::Closed: return "Closed";
        case FrameModeFast::Stalled: return "Stalled";
        case FrameModeFast::Unique: return "Unique";
        case FrameModeFast::Queued: return "Queued";
        case FrameModeFast::Kinematic: return "Kinematic";
        case FrameModeFast::Ducked: return "Ducked";
        case FrameModeFast::Static: return "Static";
        case FrameModeFast::OneShot: return "OneShot";
        case FrameModeFast::Locked: return "Locked";
        case FrameModeFast::Resident: return "Resident";
        case FrameModeFast::Muted: return "Muted";
        case FrameModeFast::Pending: return "Pending";
        case FrameModeFast::Evicted: return "Evicted";
        case FrameModeFast::Idle: return "Idle";
        case FrameModeFast::Looping: return "Looping";
        case FrameModeFast::Dirty: return "Dirty";
        case FrameModeFast::Occluded: return "Occluded";
        case FrameModeFast::Dynamic: return "Dynamic";
        case FrameModeFast::Authoritative: return "Authoritative";
        case FrameModeFast::Predicted: return "Predicted";
        case FrameModeFast::Sleeping: return "Sleeping";
        case FrameModeFast::Reliable: return "Reliable";
        case FrameModeFast::Sequenced: return "Sequenced";
        case FrameModeFast::Awake: return "Awake";
        case FrameModeFast::Interpolated: return "Interpolated";
        case FrameModeFast::Active: return "Active";
        case FrameModeFast::Duplicate: return "Duplicate";
        case FrameModeFast::Corrected: return "Corrected";
        case FrameModeFast::Clean: return "Clean";
        case FrameModeFast::Acked: return "Acked";
        case FrameModeFast::Faded: return "Faded";
        case FrameModeFast::Streaming: return "Streaming";
        case FrameModeFast::Ready: return "Ready";
    }
    return "?";
}

enum class RegionState : uint16_t {
    Locked = 0,
    Kinematic = 4,
    Faded = 2,
    Retired = 12,
    Late = 8,
    OneShot = 20,
    Dynamic = 13,
    Muted = 7,
    Occluded = 16,
    Queued = 18,
    Draining = 40,
    Pending = 44,
    Dirty = 14,
    Trigger = 15,
    Awake = 17,
    Closed = 19,
    Staged = 21,
    Culled = 22,
    Static = 23
};
inline const char* toString(RegionState v) {
    switch (v) {
        case RegionState::Locked: return "Locked";
        case RegionState::Kinematic: return "Kinematic";
        case RegionState::Faded: return "Faded";
        case RegionState::Retired: return "Retired";
        case RegionState::Late: return "Late";
        case RegionState::OneShot: return "OneShot";
        case RegionState::Dynamic: return "Dynamic";
        case RegionState::Muted: return "Muted";
        case RegionState::Occluded: return "Occluded";
        case RegionState::Queued: return "Queued";
        case RegionState::Draining: return "Draining";
        case RegionState::Pending: return "Pending";
        case RegionState::Dirty: return "Dirty";
        case RegionState::Trigger: return "Trigger";
        case RegionState::Awake: return "Awake";
        case RegionState::Closed: return "Closed";
        case RegionState::Staged: return "Staged";
        case RegionState::Culled: return "Culled";
        case RegionState::Static: return "Static";
    }
    return "?";
}

enum class ReplicaStateDense : uint16_t {
    Looping = 0,
    Stalled = 2,
    Open = 3,
    Visible = 6,
    Dirty = 4,
    Interpolated = 20,
    Retired = 7,
    Sensor = 28,
    Ducked = 8,
    OneShot = 9,
    Culled = 40,
    Authoritative = 11,
    Late = 12,
    Queued = 13,
    Staged = 56,
    Draining = 15,
    Ready = 64,
    Occluded = 68,
    Active = 18,
    Awake = 76,
    Shared = 41,
    Closed = 21,
    Predicted = 22,
    Ordered = 46,
    Streaming = 24,
    Clean = 100
};
inline const char* toString(ReplicaStateDense v) {
    switch (v) {
        case ReplicaStateDense::Looping: return "Looping";
        case ReplicaStateDense::Stalled: return "Stalled";
        case ReplicaStateDense::Open: return "Open";
        case ReplicaStateDense::Visible: return "Visible";
        case ReplicaStateDense::Dirty: return "Dirty";
        case ReplicaStateDense::Interpolated: return "Interpolated";
        case ReplicaStateDense::Retired: return "Retired";
        case ReplicaStateDense::Sensor: return "Sensor";
        case ReplicaStateDense::Ducked: return "Ducked";
        case ReplicaStateDense::OneShot: return "OneShot";
        case ReplicaStateDense::Culled: return "Culled";
        case ReplicaStateDense::Authoritative: return "Authoritative";
        case ReplicaStateDense::Late: return "Late";
        case ReplicaStateDense::Queued: return "Queued";
        case ReplicaStateDense::Staged: return "Staged";
        case ReplicaStateDense::Draining: return "Draining";
        case ReplicaStateDense::Ready: return "Ready";
        case ReplicaStateDense::Occluded: return "Occluded";
        case ReplicaStateDense::Active: return "Active";
        case ReplicaStateDense::Awake: return "Awake";
        case ReplicaStateDense::Shared: return "Shared";
        case ReplicaStateDense::Closed: return "Closed";
        case ReplicaStateDense::Predicted: return "Predicted";
        case ReplicaStateDense::Ordered: return "Ordered";
        case ReplicaStateDense::Streaming: return "Streaming";
        case ReplicaStateDense::Clean: return "Clean";
    }
    return "?";
}

} // namespace ath::render
