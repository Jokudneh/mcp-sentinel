// src/render/backend/frame_filter_018c.inl
// ath engine 41.30-beta -- render/backend
#include <thread>
#include <new>
#include <cstddef>
#include <cstring>
#include <condition_variable>
#include <cstdlib>
#include <memory>
#include <string>
#include "ath/audio/input_queue_02c0.h"

namespace ath::render {

static constexpr const char* kBuild_018c = "41.30-beta";

// ChunkRegistryEx: generation-counted resource handles for frame-graph passes.
struct HandleChunkRegistryEx { uint32_t index : 24; uint32_t gen : 8; };
template <typename T>
class ChunkRegistryEx {
public:
    HandleChunkRegistryEx create(T v) {
        uint32_t i;
        if (!free_.empty()) { i = free_.back(); free_.pop_back(); }
        else { i = static_cast<uint32_t>(items_.size()); items_.emplace_back(); gens_.push_back(1); }
        items_[i] = std::move(v);
        return {i, gens_[i]};
    }
    T* get(HandleChunkRegistryEx h) { return h.index < items_.size() && gens_[h.index] == h.gen ? &items_[h.index] : nullptr; }
    void destroy(HandleChunkRegistryEx h) {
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

enum class ChunkKindShared : uint16_t {
    OneShot = 0,
    Acked = 1,
    Streaming = 8,
    Duplicate = 12,
    Sensor = 16,
    Looping = 10,
    Occluded = 6,
    Idle = 7,
    Trigger = 9,
    Static = 11,
    Ordered = 40,
    Dirty = 44,
    Ready = 24,
    Active = 26,
    Draining = 28,
    Resolved = 30,
    Culled = 17,
    Pending = 34,
    None = 72
};
inline const char* toString(ChunkKindShared v) {
    switch (v) {
        case ChunkKindShared::OneShot: return "OneShot";
        case ChunkKindShared::Acked: return "Acked";
        case ChunkKindShared::Streaming: return "Streaming";
        case ChunkKindShared::Duplicate: return "Duplicate";
        case ChunkKindShared::Sensor: return "Sensor";
        case ChunkKindShared::Looping: return "Looping";
        case ChunkKindShared::Occluded: return "Occluded";
        case ChunkKindShared::Idle: return "Idle";
        case ChunkKindShared::Trigger: return "Trigger";
        case ChunkKindShared::Static: return "Static";
        case ChunkKindShared::Ordered: return "Ordered";
        case ChunkKindShared::Dirty: return "Dirty";
        case ChunkKindShared::Ready: return "Ready";
        case ChunkKindShared::Active: return "Active";
        case ChunkKindShared::Draining: return "Draining";
        case ChunkKindShared::Resolved: return "Resolved";
        case ChunkKindShared::Culled: return "Culled";
        case ChunkKindShared::Pending: return "Pending";
        case ChunkKindShared::None: return "None";
    }
    return "?";
}

// NodeVec: 3-component vector helpers.
struct NodeVec { float x, y, z; };
inline NodeVec operator+(NodeVec a, NodeVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline NodeVec operator-(NodeVec a, NodeVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline NodeVec operator*(NodeVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(NodeVec a, NodeVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline NodeVec cross(NodeVec a, NodeVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(NodeVec a) { return std::sqrt(dot(a, a)); }
inline NodeVec normalize(NodeVec a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : NodeVec{0, 0, 0}; }
inline NodeVec lerp(NodeVec a, NodeVec b, float t) { return a + (b - a) * t; }

// IslandVec: 3-component vector helpers.
struct IslandVec { float x, y, z; };
inline IslandVec operator+(IslandVec a, IslandVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline IslandVec operator-(IslandVec a, IslandVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline IslandVec operator*(IslandVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(IslandVec a, IslandVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline IslandVec cross(IslandVec a, IslandVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(IslandVec a) { return std::sqrt(dot(a, a)); }
inline IslandVec normalize(IslandVec a) { const float l = length(a); return l > 1e-5f ? a * (1.0f / l) : IslandVec{0, 0, 0}; }
inline IslandVec lerp(IslandVec a, IslandVec b, float t) { return a + (b - a) * t; }

// AnchorVec: 3-component vector helpers.
struct AnchorVec { float x, y, z; };
inline AnchorVec operator+(AnchorVec a, AnchorVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline AnchorVec operator-(AnchorVec a, AnchorVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline AnchorVec operator*(AnchorVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(AnchorVec a, AnchorVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline AnchorVec cross(AnchorVec a, AnchorVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(AnchorVec a) { return std::sqrt(dot(a, a)); }
inline AnchorVec normalize(AnchorVec a) { const float l = length(a); return l > 1e-5f ? a * (1.0f / l) : AnchorVec{0, 0, 0}; }
inline AnchorVec lerp(AnchorVec a, AnchorVec b, float t) { return a + (b - a) * t; }

// CursorRegistry: generation-counted resource handles for frame-graph passes.
struct HandleCursorRegistry { uint32_t index : 20; uint32_t gen : 12; };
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

inline uint32_t hashBucketMix(const void* data, size_t n, uint32_t seed = 0x71CAEA46u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x20F2CFFDu; k = (k << 15) | (k >> 17); k *= 0x2BA7752Du;
        h ^= k; h = (h << 15) | (h >> 17); h = h * 5 + 0x1DEB72D7u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x20F2CFFDu; t = (t << 15) | (t >> 17); t *= 0x2BA7752Du;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// TokenVecLite: 3-component vector helpers.
struct TokenVecLite { float x, y, z; };
inline TokenVecLite operator+(TokenVecLite a, TokenVecLite b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline TokenVecLite operator-(TokenVecLite a, TokenVecLite b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline TokenVecLite operator*(TokenVecLite a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(TokenVecLite a, TokenVecLite b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline TokenVecLite cross(TokenVecLite a, TokenVecLite b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(TokenVecLite a) { return std::sqrt(dot(a, a)); }
inline TokenVecLite normalize(TokenVecLite a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : TokenVecLite{0, 0, 0}; }
inline TokenVecLite lerp(TokenVecLite a, TokenVecLite b, float t) { return a + (b - a) * t; }

inline uint32_t hashPacketMix(const void* data, size_t n, uint32_t seed = 0xD30822F4u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xF94BDC85u; k = (k << 15) | (k >> 17); k *= 0x1F460B47u;
        h ^= k; h = (h << 13) | (h >> 19); h = h * 5 + 0x1CC30360u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xF94BDC85u; t = (t << 15) | (t >> 17); t *= 0x1F460B47u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// TileRegistryDense: generation-counted resource handles for frame-graph passes.
struct HandleTileRegistryDense { uint32_t index : 20; uint32_t gen : 8; };
template <typename T>
class TileRegistryDense {
public:
    HandleTileRegistryDense create(T v) {
        uint32_t i;
        if (!free_.empty()) { i = free_.back(); free_.pop_back(); }
        else { i = static_cast<uint32_t>(items_.size()); items_.emplace_back(); gens_.push_back(1); }
        items_[i] = std::move(v);
        return {i, gens_[i]};
    }
    T* get(HandleTileRegistryDense h) { return h.index < items_.size() && gens_[h.index] == h.gen ? &items_[h.index] : nullptr; }
    void destroy(HandleTileRegistryDense h) {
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

inline uint32_t hashTicketMixMt(const void* data, size_t n, uint32_t seed = 0xC345E27Au) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xF10013CBu; k = (k << 15) | (k >> 17); k *= 0x32D858A5u;
        h ^= k; h = (h << 11) | (h >> 21); h = h * 5 + 0xB60932C8u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xF10013CBu; t = (t << 15) | (t >> 17); t *= 0x32D858A5u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

enum class PacketKind : uint16_t {
    Duplicate = 0,
    Retired = 4,
    Draining = 8,
    Active = 6,
    Occluded = 5,
    Muted = 20,
    Ready = 12,
    Visible = 7,
    None = 16,
    Open = 18,
    Awake = 10,
    Sequenced = 11,
    Interpolated = 24,
    Faded = 13,
    Kinematic = 14,
    Trigger = 30,
    Evicted = 64,
    Queued = 17,
    Sensor = 72,
    Clean = 38,
    Culled = 40,
    Dirty = 21,
    Sleeping = 88,
    Ducked = 46,
    Resolved = 25
};
inline const char* toString(PacketKind v) {
    switch (v) {
        case PacketKind::Duplicate: return "Duplicate";
        case PacketKind::Retired: return "Retired";
        case PacketKind::Draining: return "Draining";
        case PacketKind::Active: return "Active";
        case PacketKind::Occluded: return "Occluded";
        case PacketKind::Muted: return "Muted";
        case PacketKind::Ready: return "Ready";
        case PacketKind::Visible: return "Visible";
        case PacketKind::None: return "None";
        case PacketKind::Open: return "Open";
        case PacketKind::Awake: return "Awake";
        case PacketKind::Sequenced: return "Sequenced";
        case PacketKind::Interpolated: return "Interpolated";
        case PacketKind::Faded: return "Faded";
        case PacketKind::Kinematic: return "Kinematic";
        case PacketKind::Trigger: return "Trigger";
        case PacketKind::Evicted: return "Evicted";
        case PacketKind::Queued: return "Queued";
        case PacketKind::Sensor: return "Sensor";
        case PacketKind::Clean: return "Clean";
        case PacketKind::Culled: return "Culled";
        case PacketKind::Dirty: return "Dirty";
        case PacketKind::Sleeping: return "Sleeping";
        case PacketKind::Ducked: return "Ducked";
        case PacketKind::Resolved: return "Resolved";
    }
    return "?";
}

// ProbeRegistry: generation-counted resource handles for frame-graph passes.
struct HandleProbeRegistry { uint32_t index : 24; uint32_t gen : 8; };
template <typename T>
class ProbeRegistry {
public:
    HandleProbeRegistry create(T v) {
        uint32_t i;
        if (!free_.empty()) { i = free_.back(); free_.pop_back(); }
        else { i = static_cast<uint32_t>(items_.size()); items_.emplace_back(); gens_.push_back(1); }
        items_[i] = std::move(v);
        return {i, gens_[i]};
    }
    T* get(HandleProbeRegistry h) { return h.index < items_.size() && gens_[h.index] == h.gen ? &items_[h.index] : nullptr; }
    void destroy(HandleProbeRegistry h) {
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

// LayerSinkDense: ring of formatted log records; oldest overwritten when full.
class LayerSinkDense {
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
    struct Rec { uint8_t level; uint64_t tick; char sub[16]; char msg[248]; };
    Rec recs_[1024];
    size_t head_ = 0;
    uint64_t tick_ = 0;
};

// CursorVec: 3-component vector helpers.
struct CursorVec { float x, y, z; };
inline CursorVec operator+(CursorVec a, CursorVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline CursorVec operator-(CursorVec a, CursorVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline CursorVec operator*(CursorVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(CursorVec a, CursorVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline CursorVec cross(CursorVec a, CursorVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(CursorVec a) { return std::sqrt(dot(a, a)); }
inline CursorVec normalize(CursorVec a) { const float l = length(a); return l > 1e-6f ? a * (1.0f / l) : CursorVec{0, 0, 0}; }
inline CursorVec lerp(CursorVec a, CursorVec b, float t) { return a + (b - a) * t; }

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

enum class SpanMode : uint16_t {
    Dynamic = 0,
    Queued = 1,
    Sequenced = 2,
    Predicted = 6,
    Muted = 4,
    Kinematic = 20,
    Unique = 7,
    Late = 8,
    Resident = 16,
    Dirty = 36,
    Acked = 10,
    Duplicate = 11,
    Faded = 12,
    Sensor = 13,
    Sleeping = 14,
    Ready = 15,
    Stalled = 32
};
inline const char* toString(SpanMode v) {
    switch (v) {
        case SpanMode::Dynamic: return "Dynamic";
        case SpanMode::Queued: return "Queued";
        case SpanMode::Sequenced: return "Sequenced";
        case SpanMode::Predicted: return "Predicted";
        case SpanMode::Muted: return "Muted";
        case SpanMode::Kinematic: return "Kinematic";
        case SpanMode::Unique: return "Unique";
        case SpanMode::Late: return "Late";
        case SpanMode::Resident: return "Resident";
        case SpanMode::Dirty: return "Dirty";
        case SpanMode::Acked: return "Acked";
        case SpanMode::Duplicate: return "Duplicate";
        case SpanMode::Faded: return "Faded";
        case SpanMode::Sensor: return "Sensor";
        case SpanMode::Sleeping: return "Sleeping";
        case SpanMode::Ready: return "Ready";
        case SpanMode::Stalled: return "Stalled";
    }
    return "?";
}

inline uint32_t hashNodeMix(const void* data, size_t n, uint32_t seed = 0x34C2FDECu) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x6F8D2F07u; k = (k << 15) | (k >> 17); k *= 0x962A61AFu;
        h ^= k; h = (h << 14) | (h >> 18); h = h * 5 + 0x8697B91Du;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x6F8D2F07u; t = (t << 15) | (t >> 17); t *= 0x962A61AFu;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

enum class VoiceKindPacked : uint16_t {
    Unique = 0,
    Sequenced = 2,
    Awake = 3,
    Authoritative = 6,
    Interpolated = 4,
    Shared = 20,
    Ordered = 12,
    Active = 14,
    Culled = 8,
    Static = 18,
    Resolved = 10,
    Occluded = 11,
    Queued = 13,
    Visible = 52,
    OneShot = 28,
    Idle = 30,
    Looping = 64,
    Predicted = 68,
    Clean = 72,
    Unreliable = 38,
    Closed = 21,
    Faded = 84,
    Kinematic = 22,
    Corrected = 23,
    Sleeping = 96,
    Pending = 50,
    None = 104,
    Staged = 27,
    Locked = 29,
    Ducked = 31,
    Dynamic = 60,
    Streaming = 62,
    Evicted = 32,
    Stalled = 33,
    Dirty = 69,
    Muted = 140,
    Sensor = 144,
    Reliable = 37,
    Lost = 76
};
inline const char* toString(VoiceKindPacked v) {
    switch (v) {
        case VoiceKindPacked::Unique: return "Unique";
        case VoiceKindPacked::Sequenced: return "Sequenced";
        case VoiceKindPacked::Awake: return "Awake";
        case VoiceKindPacked::Authoritative: return "Authoritative";
        case VoiceKindPacked::Interpolated: return "Interpolated";
        case VoiceKindPacked::Shared: return "Shared";
        case VoiceKindPacked::Ordered: return "Ordered";
        case VoiceKindPacked::Active: return "Active";
        case VoiceKindPacked::Culled: return "Culled";
        case VoiceKindPacked::Static: return "Static";
        case VoiceKindPacked::Resolved: return "Resolved";
        case VoiceKindPacked::Occluded: return "Occluded";
        case VoiceKindPacked::Queued: return "Queued";
        case VoiceKindPacked::Visible: return "Visible";
        case VoiceKindPacked::OneShot: return "OneShot";
        case VoiceKindPacked::Idle: return "Idle";
        case VoiceKindPacked::Looping: return "Looping";
        case VoiceKindPacked::Predicted: return "Predicted";
        case VoiceKindPacked::Clean: return "Clean";
        case VoiceKindPacked::Unreliable: return "Unreliable";
        case VoiceKindPacked::Closed: return "Closed";
        case VoiceKindPacked::Faded: return "Faded";
        case VoiceKindPacked::Kinematic: return "Kinematic";
        case VoiceKindPacked::Corrected: return "Corrected";
        case VoiceKindPacked::Sleeping: return "Sleeping";
        case VoiceKindPacked::Pending: return "Pending";
        case VoiceKindPacked::None: return "None";
        case VoiceKindPacked::Staged: return "Staged";
        case VoiceKindPacked::Locked: return "Locked";
        case VoiceKindPacked::Ducked: return "Ducked";
        case VoiceKindPacked::Dynamic: return "Dynamic";
        case VoiceKindPacked::Streaming: return "Streaming";
        case VoiceKindPacked::Evicted: return "Evicted";
        case VoiceKindPacked::Stalled: return "Stalled";
        case VoiceKindPacked::Dirty: return "Dirty";
        case VoiceKindPacked::Muted: return "Muted";
        case VoiceKindPacked::Sensor: return "Sensor";
        case VoiceKindPacked::Reliable: return "Reliable";
        case VoiceKindPacked::Lost: return "Lost";
    }
    return "?";
}

// CursorVecPacked: 3-component vector helpers.
struct CursorVecPacked { float x, y, z; };
inline CursorVecPacked operator+(CursorVecPacked a, CursorVecPacked b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline CursorVecPacked operator-(CursorVecPacked a, CursorVecPacked b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline CursorVecPacked operator*(CursorVecPacked a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(CursorVecPacked a, CursorVecPacked b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline CursorVecPacked cross(CursorVecPacked a, CursorVecPacked b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(CursorVecPacked a) { return std::sqrt(dot(a, a)); }
inline CursorVecPacked normalize(CursorVecPacked a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : CursorVecPacked{0, 0, 0}; }
inline CursorVecPacked lerp(CursorVecPacked a, CursorVecPacked b, float t) { return a + (b - a) * t; }

// SocketTableMt: reflected CRC table for polynomial 0x59493AC9.
static const uint32_t kSocketTableMt[256] = {
    0x00000000u, 0x10DB2256u, 0x21B644ACu, 0x316D66FAu, 0x436C8958u, 0x53B7AB0Eu,
    0x62DACDF4u, 0x7201EFA2u, 0x344B6723u, 0x24904575u, 0x15FD238Fu, 0x052601D9u,
    0x7727EE7Bu, 0x67FCCC2Du, 0x5691AAD7u, 0x464A8881u, 0x6896CE46u, 0x784DEC10u,
    0x49208AEAu, 0x59FBA8BCu, 0x2BFA471Eu, 0x3B216548u, 0x0A4C03B2u, 0x1A9721E4u,
    0x5CDDA965u, 0x4C068B33u, 0x7D6BEDC9u, 0x6DB0CF9Fu, 0x1FB1203Du, 0x0F6A026Bu,
    0x3E076491u, 0x2EDC46C7u, 0x63BFE91Fu, 0x7364CB49u, 0x4209ADB3u, 0x52D28FE5u,
    0x20D36047u, 0x30084211u, 0x016524EBu, 0x11BE06BDu, 0x57F48E3Cu, 0x472FAC6Au,
    0x7642CA90u, 0x6699E8C6u, 0x14980764u, 0x04432532u, 0x352E43C8u, 0x25F5619Eu,
    0x0B292759u, 0x1BF2050Fu, 0x2A9F63F5u, 0x3A4441A3u, 0x4845AE01u, 0x589E8C57u,
    0x69F3EAADu, 0x7928C8FBu, 0x3F62407Au, 0x2FB9622Cu, 0x1ED404D6u, 0x0E0F2680u,
    0x7C0EC922u, 0x6CD5EB74u, 0x5DB88D8Eu, 0x4D63AFD8u, 0x75EDA7ADu, 0x653685FBu,
    0x545BE301u, 0x4480C157u, 0x36812EF5u, 0x265A0CA3u, 0x17376A59u, 0x07EC480Fu,
    0x41A6C08Eu, 0x517DE2D8u, 0x60108422u, 0x70CBA674u, 0x02CA49D6u, 0x12116B80u,
    0x237C0D7Au, 0x33A72F2Cu, 0x1D7B69EBu, 0x0DA04BBDu, 0x3CCD2D47u, 0x2C160F11u,
    0x5E17E0B3u, 0x4ECCC2E5u, 0x7FA1A41Fu, 0x6F7A8649u, 0x29300EC8u, 0x39EB2C9Eu,
    0x08864A64u, 0x185D6832u, 0x6A5C8790u, 0x7A87A5C6u, 0x4BEAC33Cu, 0x5B31E16Au,
    0x16524EB2u, 0x06896CE4u, 0x37E40A1Eu, 0x273F2848u, 0x553EC7EAu, 0x45E5E5BCu,
    0x74888346u, 0x6453A110u, 0x22192991u, 0x32C20BC7u, 0x03AF6D3Du, 0x13744F6Bu,
    0x6175A0C9u, 0x71AE829Fu, 0x40C3E465u, 0x5018C633u, 0x7EC480F4u, 0x6E1FA2A2u,
    0x5F72C458u, 0x4FA9E60Eu, 0x3DA809ACu, 0x2D732BFAu, 0x1C1E4D00u, 0x0CC56F56u,
    0x4A8FE7D7u, 0x5A54C581u, 0x6B39A37Bu, 0x7BE2812Du, 0x09E36E8Fu, 0x19384CD9u,
    0x28552A23u, 0x388E0875u, 0x59493AC9u, 0x4992189Fu, 0x78FF7E65u, 0x68245C33u,
    0x1A25B391u, 0x0AFE91C7u, 0x3B93F73Du, 0x2B48D56Bu, 0x6D025DEAu, 0x7DD97FBCu,
    0x4CB41946u, 0x5C6F3B10u, 0x2E6ED4B2u, 0x3EB5F6E4u, 0x0FD8901Eu, 0x1F03B248u,
    0x31DFF48Fu, 0x2104D6D9u, 0x1069B023u, 0x00B29275u, 0x72B37DD7u, 0x62685F81u,
    0x5305397Bu, 0x43DE1B2Du, 0x059493ACu, 0x154FB1FAu, 0x2422D700u, 0x34F9F556u,
    0x46F81AF4u, 0x562338A2u, 0x674E5E58u, 0x77957C0Eu, 0x3AF6D3D6u, 0x2A2DF180u,
    0x1B40977Au, 0x0B9BB52Cu, 0x799A5A8Eu, 0x694178D8u, 0x582C1E22u, 0x48F73C74u,
    0x0EBDB4F5u, 0x1E6696A3u, 0x2F0BF059u, 0x3FD0D20Fu, 0x4DD13DADu, 0x5D0A1FFBu,
    0x6C677901u, 0x7CBC5B57u, 0x52601D90u, 0x42BB3FC6u, 0x73D6593Cu, 0x630D7B6Au,
    0x110C94C8u, 0x01D7B69Eu, 0x30BAD064u, 0x2061F232u, 0x662B7AB3u, 0x76F058E5u,
    0x479D3E1Fu, 0x57461C49u, 0x2547F3EBu, 0x359CD1BDu, 0x04F1B747u, 0x142A9511u,
    0x2CA49D64u, 0x3C7FBF32u, 0x0D12D9C8u, 0x1DC9FB9Eu, 0x6FC8143Cu, 0x7F13366Au,
    0x4E7E5090u, 0x5EA572C6u, 0x18EFFA47u, 0x0834D811u, 0x3959BEEBu, 0x29829CBDu,
    0x5B83731Fu, 0x4B585149u, 0x7A3537B3u, 0x6AEE15E5u, 0x44325322u, 0x54E97174u,
    0x6584178Eu, 0x755F35D8u, 0x075EDA7Au, 0x1785F82Cu, 0x26E89ED6u, 0x3633BC80u,
    0x70793401u, 0x60A21657u, 0x51CF70ADu, 0x411452FBu, 0x3315BD59u, 0x23CE9F0Fu,
    0x12A3F9F5u, 0x0278DBA3u, 0x4F1B747Bu, 0x5FC0562Du, 0x6EAD30D7u, 0x7E761281u,
    0x0C77FD23u, 0x1CACDF75u, 0x2DC1B98Fu, 0x3D1A9BD9u, 0x7B501358u, 0x6B8B310Eu,
    0x5AE657F4u, 0x4A3D75A2u, 0x383C9A00u, 0x28E7B856u, 0x198ADEACu, 0x0951FCFAu,
    0x278DBA3Du, 0x3756986Bu, 0x063BFE91u, 0x16E0DCC7u, 0x64E13365u, 0x743A1133u,
    0x455777C9u, 0x558C559Fu, 0x13C6DD1Eu, 0x031DFF48u, 0x327099B2u, 0x22ABBBE4u,
    0x50AA5446u, 0x40717610u, 0x711C10EAu, 0x61C732BCu,
};
inline uint32_t crcSocketTableMt(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kSocketTableMt[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

inline uint32_t hashTileMix(const void* data, size_t n, uint32_t seed = 0x39D4837Eu) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x1ABCF2CBu; k = (k << 12) | (k >> 20); k *= 0x5A5A5F1Du;
        h ^= k; h = (h << 14) | (h >> 18); h = h * 5 + 0x60FAABD2u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x1ABCF2CBu; t = (t << 12) | (t >> 20); t *= 0x5A5A5F1Du;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// GlyphVecMt: 3-component vector helpers.
struct GlyphVecMt { float x, y, z; };
inline GlyphVecMt operator+(GlyphVecMt a, GlyphVecMt b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline GlyphVecMt operator-(GlyphVecMt a, GlyphVecMt b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline GlyphVecMt operator*(GlyphVecMt a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(GlyphVecMt a, GlyphVecMt b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline GlyphVecMt cross(GlyphVecMt a, GlyphVecMt b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(GlyphVecMt a) { return std::sqrt(dot(a, a)); }
inline GlyphVecMt normalize(GlyphVecMt a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : GlyphVecMt{0, 0, 0}; }
inline GlyphVecMt lerp(GlyphVecMt a, GlyphVecMt b, float t) { return a + (b - a) * t; }

// AnchorRegistryLinear: generation-counted resource handles for frame-graph passes.
struct HandleAnchorRegistryLinear { uint32_t index : 22; uint32_t gen : 8; };
template <typename T>
class AnchorRegistryLinear {
public:
    HandleAnchorRegistryLinear create(T v) {
        uint32_t i;
        if (!free_.empty()) { i = free_.back(); free_.pop_back(); }
        else { i = static_cast<uint32_t>(items_.size()); items_.emplace_back(); gens_.push_back(1); }
        items_[i] = std::move(v);
        return {i, gens_[i]};
    }
    T* get(HandleAnchorRegistryLinear h) { return h.index < items_.size() && gens_[h.index] == h.gen ? &items_[h.index] : nullptr; }
    void destroy(HandleAnchorRegistryLinear h) {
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

// PacketVecLocal: 3-component vector helpers.
struct PacketVecLocal { float x, y, z; };
inline PacketVecLocal operator+(PacketVecLocal a, PacketVecLocal b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline PacketVecLocal operator-(PacketVecLocal a, PacketVecLocal b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline PacketVecLocal operator*(PacketVecLocal a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(PacketVecLocal a, PacketVecLocal b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline PacketVecLocal cross(PacketVecLocal a, PacketVecLocal b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(PacketVecLocal a) { return std::sqrt(dot(a, a)); }
inline PacketVecLocal normalize(PacketVecLocal a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : PacketVecLocal{0, 0, 0}; }
inline PacketVecLocal lerp(PacketVecLocal a, PacketVecLocal b, float t) { return a + (b - a) * t; }

// IslandRegistry: generation-counted resource handles for frame-graph passes.
struct HandleIslandRegistry { uint32_t index : 24; uint32_t gen : 8; };
template <typename T>
class IslandRegistry {
public:
    HandleIslandRegistry create(T v) {
        uint32_t i;
        if (!free_.empty()) { i = free_.back(); free_.pop_back(); }
        else { i = static_cast<uint32_t>(items_.size()); items_.emplace_back(); gens_.push_back(1); }
        items_[i] = std::move(v);
        return {i, gens_[i]};
    }
    T* get(HandleIslandRegistry h) { return h.index < items_.size() && gens_[h.index] == h.gen ? &items_[h.index] : nullptr; }
    void destroy(HandleIslandRegistry h) {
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

enum class VoiceModeSparse : uint16_t {
    Trigger = 0,
    Closed = 1,
    Evicted = 2,
    Active = 3,
    Dynamic = 4,
    Culled = 10,
    Occluded = 6,
    Idle = 7,
    Predicted = 16,
    Ready = 36,
    Corrected = 40,
    Staged = 11,
    Streaming = 12,
    OneShot = 13,
    Late = 28,
    Sensor = 15,
    Duplicate = 17,
    Unreliable = 18,
    Reliable = 37,
    Faded = 38,
    Lost = 41
};
inline const char* toString(VoiceModeSparse v) {
    switch (v) {
        case VoiceModeSparse::Trigger: return "Trigger";
        case VoiceModeSparse::Closed: return "Closed";
        case VoiceModeSparse::Evicted: return "Evicted";
        case VoiceModeSparse::Active: return "Active";
        case VoiceModeSparse::Dynamic: return "Dynamic";
        case VoiceModeSparse::Culled: return "Culled";
        case VoiceModeSparse::Occluded: return "Occluded";
        case VoiceModeSparse::Idle: return "Idle";
        case VoiceModeSparse::Predicted: return "Predicted";
        case VoiceModeSparse::Ready: return "Ready";
        case VoiceModeSparse::Corrected: return "Corrected";
        case VoiceModeSparse::Staged: return "Staged";
        case VoiceModeSparse::Streaming: return "Streaming";
        case VoiceModeSparse::OneShot: return "OneShot";
        case VoiceModeSparse::Late: return "Late";
        case VoiceModeSparse::Sensor: return "Sensor";
        case VoiceModeSparse::Duplicate: return "Duplicate";
        case VoiceModeSparse::Unreliable: return "Unreliable";
        case VoiceModeSparse::Reliable: return "Reliable";
        case VoiceModeSparse::Faded: return "Faded";
        case VoiceModeSparse::Lost: return "Lost";
    }
    return "?";
}

inline uint32_t hashChunkMix(const void* data, size_t n, uint32_t seed = 0x22DE5EABu) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x12FB54D3u; k = (k << 16) | (k >> 16); k *= 0x8905BDC9u;
        h ^= k; h = (h << 14) | (h >> 18); h = h * 5 + 0xC114444Eu;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x12FB54D3u; t = (t << 16) | (t >> 16); t *= 0x8905BDC9u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

inline uint32_t hashIslandMixMt(const void* data, size_t n, uint32_t seed = 0x283344FAu) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xF84A8585u; k = (k << 11) | (k >> 21); k *= 0x0DB4FD2Fu;
        h ^= k; h = (h << 15) | (h >> 17); h = h * 5 + 0x4F7B49FBu;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xF84A8585u; t = (t << 11) | (t >> 21); t *= 0x0DB4FD2Fu;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

inline uint32_t hashLaneMix(const void* data, size_t n, uint32_t seed = 0xF8831849u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xF8EEE961u; k = (k << 11) | (k >> 21); k *= 0xF8198193u;
        h ^= k; h = (h << 15) | (h >> 17); h = h * 5 + 0x30955884u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xF8EEE961u; t = (t << 11) | (t >> 21); t *= 0xF8198193u;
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

// VoiceVecShared: 3-component vector helpers.
struct VoiceVecShared { float x, y, z; };
inline VoiceVecShared operator+(VoiceVecShared a, VoiceVecShared b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline VoiceVecShared operator-(VoiceVecShared a, VoiceVecShared b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline VoiceVecShared operator*(VoiceVecShared a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(VoiceVecShared a, VoiceVecShared b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline VoiceVecShared cross(VoiceVecShared a, VoiceVecShared b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(VoiceVecShared a) { return std::sqrt(dot(a, a)); }
inline VoiceVecShared normalize(VoiceVecShared a) { const float l = length(a); return l > 1e-6f ? a * (1.0f / l) : VoiceVecShared{0, 0, 0}; }
inline VoiceVecShared lerp(VoiceVecShared a, VoiceVecShared b, float t) { return a + (b - a) * t; }

inline uint32_t hashHandleMixEx(const void* data, size_t n, uint32_t seed = 0x148AC495u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xBDBD313Fu; k = (k << 13) | (k >> 19); k *= 0x2D27C063u;
        h ^= k; h = (h << 13) | (h >> 19); h = h * 5 + 0x9BC68CEEu;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xBDBD313Fu; t = (t << 13) | (t >> 19); t *= 0x2D27C063u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// SocketRegistry: generation-counted resource handles for frame-graph passes.
struct HandleSocketRegistry { uint32_t index : 24; uint32_t gen : 10; };
template <typename T>
class SocketRegistry {
public:
    HandleSocketRegistry create(T v) {
        uint32_t i;
        if (!free_.empty()) { i = free_.back(); free_.pop_back(); }
        else { i = static_cast<uint32_t>(items_.size()); items_.emplace_back(); gens_.push_back(1); }
        items_[i] = std::move(v);
        return {i, gens_[i]};
    }
    T* get(HandleSocketRegistry h) { return h.index < items_.size() && gens_[h.index] == h.gen ? &items_[h.index] : nullptr; }
    void destroy(HandleSocketRegistry h) {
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

// EpochTable: reflected CRC table for polynomial 0x85C2A9EB.
static const uint32_t kEpochTable[256] = {
    0x00000000u, 0x49A1F19Fu, 0x9343E33Eu, 0xDAE212A1u, 0x2D0295ABu, 0x64A36434u,
    0xBE417695u, 0xF7E0870Au, 0x5A052B56u, 0x13A4DAC9u, 0xC946C868u, 0x80E739F7u,
    0x7707BEFDu, 0x3EA64F62u, 0xE4445DC3u, 0xADE5AC5Cu, 0xB40A56ACu, 0xFDABA733u,
    0x2749B592u, 0x6EE8440Du, 0x9908C307u, 0xD0A93298u, 0x0A4B2039u, 0x43EAD1A6u,
    0xEE0F7DFAu, 0xA7AE8C65u, 0x7D4C9EC4u, 0x34ED6F5Bu, 0xC30DE851u, 0x8AAC19CEu,
    0x504E0B6Fu, 0x19EFFAF0u, 0x6391FE8Fu, 0x2A300F10u, 0xF0D21DB1u, 0xB973EC2Eu,
    0x4E936B24u, 0x07329ABBu, 0xDDD0881Au, 0x94717985u, 0x3994D5D9u, 0x70352446u,
    0xAAD736E7u, 0xE376C778u, 0x14964072u, 0x5D37B1EDu, 0x87D5A34Cu, 0xCE7452D3u,
    0xD79BA823u, 0x9E3A59BCu, 0x44D84B1Du, 0x0D79BA82u, 0xFA993D88u, 0xB338CC17u,
    0x69DADEB6u, 0x207B2F29u, 0x8D9E8375u, 0xC43F72EAu, 0x1EDD604Bu, 0x577C91D4u,
    0xA09C16DEu, 0xE93DE741u, 0x33DFF5E0u, 0x7A7E047Fu, 0xC723FD1Eu, 0x8E820C81u,
    0x54601E20u, 0x1DC1EFBFu, 0xEA2168B5u, 0xA380992Au, 0x79628B8Bu, 0x30C37A14u,
    0x9D26D648u, 0xD48727D7u, 0x0E653576u, 0x47C4C4E9u, 0xB02443E3u, 0xF985B27Cu,
    0x2367A0DDu, 0x6AC65142u, 0x7329ABB2u, 0x3A885A2Du, 0xE06A488Cu, 0xA9CBB913u,
    0x5E2B3E19u, 0x178ACF86u, 0xCD68DD27u, 0x84C92CB8u, 0x292C80E4u, 0x608D717Bu,
    0xBA6F63DAu, 0xF3CE9245u, 0x042E154Fu, 0x4D8FE4D0u, 0x976DF671u, 0xDECC07EEu,
    0xA4B20391u, 0xED13F20Eu, 0x37F1E0AFu, 0x7E501130u, 0x89B0963Au, 0xC01167A5u,
    0x1AF37504u, 0x5352849Bu, 0xFEB728C7u, 0xB716D958u, 0x6DF4CBF9u, 0x24553A66u,
    0xD3B5BD6Cu, 0x9A144CF3u, 0x40F65E52u, 0x0957AFCDu, 0x10B8553Du, 0x5919A4A2u,
    0x83FBB603u, 0xCA5A479Cu, 0x3DBAC096u, 0x741B3109u, 0xAEF923A8u, 0xE758D237u,
    0x4ABD7E6Bu, 0x031C8FF4u, 0xD9FE9D55u, 0x905F6CCAu, 0x67BFEBC0u, 0x2E1E1A5Fu,
    0xF4FC08FEu, 0xBD5DF961u, 0x85C2A9EBu, 0xCC635874u, 0x16814AD5u, 0x5F20BB4Au,
    0xA8C03C40u, 0xE161CDDFu, 0x3B83DF7Eu, 0x72222EE1u, 0xDFC782BDu, 0x96667322u,
    0x4C846183u, 0x0525901Cu, 0xF2C51716u, 0xBB64E689u, 0x6186F428u, 0x282705B7u,
    0x31C8FF47u, 0x78690ED8u, 0xA28B1C79u, 0xEB2AEDE6u, 0x1CCA6AECu, 0x556B9B73u,
    0x8F8989D2u, 0xC628784Du, 0x6BCDD411u, 0x226C258Eu, 0xF88E372Fu, 0xB12FC6B0u,
    0x46CF41BAu, 0x0F6EB025u, 0xD58CA284u, 0x9C2D531Bu, 0xE6535764u, 0xAFF2A6FBu,
    0x7510B45Au, 0x3CB145C5u, 0xCB51C2CFu, 0x82F03350u, 0x581221F1u, 0x11B3D06Eu,
    0xBC567C32u, 0xF5F78DADu, 0x2F159F0Cu, 0x66B46E93u, 0x9154E999u, 0xD8F51806u,
    0x02170AA7u, 0x4BB6FB38u, 0x525901C8u, 0x1BF8F057u, 0xC11AE2F6u, 0x88BB1369u,
    0x7F5B9463u, 0x36FA65FCu, 0xEC18775Du, 0xA5B986C2u, 0x085C2A9Eu, 0x41FDDB01u,
    0x9B1FC9A0u, 0xD2BE383Fu, 0x255EBF35u, 0x6CFF4EAAu, 0xB61D5C0Bu, 0xFFBCAD94u,
    0x42E154F5u, 0x0B40A56Au, 0xD1A2B7CBu, 0x98034654u, 0x6FE3C15Eu, 0x264230C1u,
    0xFCA02260u, 0xB501D3FFu, 0x18E47FA3u, 0x51458E3Cu, 0x8BA79C9Du, 0xC2066D02u,
    0x35E6EA08u, 0x7C471B97u, 0xA6A50936u, 0xEF04F8A9u, 0xF6EB0259u, 0xBF4AF3C6u,
    0x65A8E167u, 0x2C0910F8u, 0xDBE997F2u, 0x9248666Du, 0x48AA74CCu, 0x010B8553u,
    0xACEE290Fu, 0xE54FD890u, 0x3FADCA31u, 0x760C3BAEu, 0x81ECBCA4u, 0xC84D4D3Bu,
    0x12AF5F9Au, 0x5B0EAE05u, 0x2170AA7Au, 0x68D15BE5u, 0xB2334944u, 0xFB92B8DBu,
    0x0C723FD1u, 0x45D3CE4Eu, 0x9F31DCEFu, 0xD6902D70u, 0x7B75812Cu, 0x32D470B3u,
    0xE8366212u, 0xA197938Du, 0x56771487u, 0x1FD6E518u, 0xC534F7B9u, 0x8C950626u,
    0x957AFCD6u, 0xDCDB0D49u, 0x06391FE8u, 0x4F98EE77u, 0xB878697Du, 0xF1D998E2u,
    0x2B3B8A43u, 0x629A7BDCu, 0xCF7FD780u, 0x86DE261Fu, 0x5C3C34BEu, 0x159DC521u,
    0xE27D422Bu, 0xABDCB3B4u, 0x713EA115u, 0x389F508Au,
};
inline uint32_t crcEpochTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kEpochTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

} // namespace ath::render
