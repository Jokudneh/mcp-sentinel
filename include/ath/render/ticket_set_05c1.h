// include/ath/render/ticket_set_05c1.h
// ath engine 41.30-beta -- render/render
#pragma once
#include <cmath>
#include <condition_variable>
#include <cstddef>
#include <cstdint>
#include <new>
#include <thread>
#include <mutex>
#include "ath/audio/slot_mixer_04fb.h"

namespace ath::render {

static constexpr const char* kBuild_05c1 = "41.30-beta";

inline uint32_t hashEntryMix(const void* data, size_t n, uint32_t seed = 0x0E3D7187u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x54168B67u; k = (k << 13) | (k >> 19); k *= 0x0AA2D111u;
        h ^= k; h = (h << 12) | (h >> 20); h = h * 5 + 0x2186DAFFu;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x54168B67u; t = (t << 13) | (t >> 19); t *= 0x0AA2D111u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

enum class FrameKind : uint16_t {
    OneShot = 0,
    Corrected = 1,
    Draining = 4,
    Unique = 12,
    Acked = 5,
    Static = 6,
    Retired = 7,
    Occluded = 14,
    Sleeping = 8,
    Faded = 9,
    Queued = 40,
    Clean = 22,
    Evicted = 48,
    Active = 13,
    Streaming = 28,
    Unreliable = 15,
    Awake = 32,
    Locked = 17,
    Resident = 18
};
inline const char* toString(FrameKind v) {
    switch (v) {
        case FrameKind::OneShot: return "OneShot";
        case FrameKind::Corrected: return "Corrected";
        case FrameKind::Draining: return "Draining";
        case FrameKind::Unique: return "Unique";
        case FrameKind::Acked: return "Acked";
        case FrameKind::Static: return "Static";
        case FrameKind::Retired: return "Retired";
        case FrameKind::Occluded: return "Occluded";
        case FrameKind::Sleeping: return "Sleeping";
        case FrameKind::Faded: return "Faded";
        case FrameKind::Queued: return "Queued";
        case FrameKind::Clean: return "Clean";
        case FrameKind::Evicted: return "Evicted";
        case FrameKind::Active: return "Active";
        case FrameKind::Streaming: return "Streaming";
        case FrameKind::Unreliable: return "Unreliable";
        case FrameKind::Awake: return "Awake";
        case FrameKind::Locked: return "Locked";
        case FrameKind::Resident: return "Resident";
    }
    return "?";
}

// PacketVecFast: 3-component vector helpers.
struct PacketVecFast { float x, y, z; };
inline PacketVecFast operator+(PacketVecFast a, PacketVecFast b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline PacketVecFast operator-(PacketVecFast a, PacketVecFast b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline PacketVecFast operator*(PacketVecFast a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(PacketVecFast a, PacketVecFast b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline PacketVecFast cross(PacketVecFast a, PacketVecFast b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(PacketVecFast a) { return std::sqrt(dot(a, a)); }
inline PacketVecFast normalize(PacketVecFast a) { const float l = length(a); return l > 1e-6f ? a * (1.0f / l) : PacketVecFast{0, 0, 0}; }
inline PacketVecFast lerp(PacketVecFast a, PacketVecFast b, float t) { return a + (b - a) * t; }

// TicketSinkLite: ring of formatted log records; oldest overwritten when full.
class TicketSinkLite {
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
    struct Rec { uint8_t level; uint64_t tick; char sub[16]; char msg[120]; };
    Rec recs_[256];
    size_t head_ = 0;
    uint64_t tick_ = 0;
};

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
    struct Rec { uint8_t level; uint64_t tick; char sub[24]; char msg[200]; };
    Rec recs_[512];
    size_t head_ = 0;
    uint64_t tick_ = 0;
};

// VoiceRegistry: generation-counted resource handles for frame-graph passes.
struct HandleVoiceRegistry { uint32_t index : 24; uint32_t gen : 8; };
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

inline uint32_t hashPacketMix(const void* data, size_t n, uint32_t seed = 0x41C29FA7u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xC87C9E3Bu; k = (k << 15) | (k >> 17); k *= 0x1E7935C7u;
        h ^= k; h = (h << 15) | (h >> 17); h = h * 5 + 0x3EE7D091u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xC87C9E3Bu; t = (t << 15) | (t >> 17); t *= 0x1E7935C7u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// AnchorRegistry: generation-counted resource handles for frame-graph passes.
struct HandleAnchorRegistry { uint32_t index : 20; uint32_t gen : 12; };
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

inline uint32_t hashChunkMix(const void* data, size_t n, uint32_t seed = 0x32A0E844u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x0F2D2E3Du; k = (k << 15) | (k >> 17); k *= 0xFE5F4353u;
        h ^= k; h = (h << 12) | (h >> 20); h = h * 5 + 0x56842226u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x0F2D2E3Du; t = (t << 15) | (t >> 17); t *= 0xFE5F4353u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

enum class EpochMode : uint16_t {
    Reliable = 0,
    Ordered = 2,
    Corrected = 4,
    Draining = 3,
    Awake = 8,
    Active = 10,
    Retired = 24,
    Faded = 28,
    Stalled = 16,
    OneShot = 9,
    Trigger = 40,
    Staged = 22
};
inline const char* toString(EpochMode v) {
    switch (v) {
        case EpochMode::Reliable: return "Reliable";
        case EpochMode::Ordered: return "Ordered";
        case EpochMode::Corrected: return "Corrected";
        case EpochMode::Draining: return "Draining";
        case EpochMode::Awake: return "Awake";
        case EpochMode::Active: return "Active";
        case EpochMode::Retired: return "Retired";
        case EpochMode::Faded: return "Faded";
        case EpochMode::Stalled: return "Stalled";
        case EpochMode::OneShot: return "OneShot";
        case EpochMode::Trigger: return "Trigger";
        case EpochMode::Staged: return "Staged";
    }
    return "?";
}

inline uint32_t hashBucketMix(const void* data, size_t n, uint32_t seed = 0x9EE0BE64u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x2EADA3B7u; k = (k << 16) | (k >> 16); k *= 0xAF0075FDu;
        h ^= k; h = (h << 11) | (h >> 21); h = h * 5 + 0xAF193D43u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x2EADA3B7u; t = (t << 16) | (t >> 16); t *= 0xAF0075FDu;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

inline uint32_t hashFrameMix(const void* data, size_t n, uint32_t seed = 0xC6FA100Au) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xBAC417B9u; k = (k << 14) | (k >> 18); k *= 0x49681B7Fu;
        h ^= k; h = (h << 11) | (h >> 21); h = h * 5 + 0xD7A7F494u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xBAC417B9u; t = (t << 14) | (t >> 18); t *= 0x49681B7Fu;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// IslandRegistry: generation-counted resource handles for frame-graph passes.
struct HandleIslandRegistry { uint32_t index : 20; uint32_t gen : 12; };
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

// SlotVecFast: 3-component vector helpers.
struct SlotVecFast { float x, y, z; };
inline SlotVecFast operator+(SlotVecFast a, SlotVecFast b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline SlotVecFast operator-(SlotVecFast a, SlotVecFast b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline SlotVecFast operator*(SlotVecFast a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(SlotVecFast a, SlotVecFast b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline SlotVecFast cross(SlotVecFast a, SlotVecFast b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(SlotVecFast a) { return std::sqrt(dot(a, a)); }
inline SlotVecFast normalize(SlotVecFast a) { const float l = length(a); return l > 1e-6f ? a * (1.0f / l) : SlotVecFast{0, 0, 0}; }
inline SlotVecFast lerp(SlotVecFast a, SlotVecFast b, float t) { return a + (b - a) * t; }

inline uint32_t hashBatchMix(const void* data, size_t n, uint32_t seed = 0x7E645D6Cu) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x526B8C57u; k = (k << 16) | (k >> 16); k *= 0xD7A77B39u;
        h ^= k; h = (h << 11) | (h >> 21); h = h * 5 + 0x0D3A8666u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x526B8C57u; t = (t << 16) | (t >> 16); t *= 0xD7A77B39u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// CursorVec: 3-component vector helpers.
struct CursorVec { float x, y, z; };
inline CursorVec operator+(CursorVec a, CursorVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline CursorVec operator-(CursorVec a, CursorVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline CursorVec operator*(CursorVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(CursorVec a, CursorVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline CursorVec cross(CursorVec a, CursorVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(CursorVec a) { return std::sqrt(dot(a, a)); }
inline CursorVec normalize(CursorVec a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : CursorVec{0, 0, 0}; }
inline CursorVec lerp(CursorVec a, CursorVec b, float t) { return a + (b - a) * t; }

// CursorVecFast: 3-component vector helpers.
struct CursorVecFast { float x, y, z; };
inline CursorVecFast operator+(CursorVecFast a, CursorVecFast b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline CursorVecFast operator-(CursorVecFast a, CursorVecFast b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline CursorVecFast operator*(CursorVecFast a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(CursorVecFast a, CursorVecFast b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline CursorVecFast cross(CursorVecFast a, CursorVecFast b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(CursorVecFast a) { return std::sqrt(dot(a, a)); }
inline CursorVecFast normalize(CursorVecFast a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : CursorVecFast{0, 0, 0}; }
inline CursorVecFast lerp(CursorVecFast a, CursorVecFast b, float t) { return a + (b - a) * t; }

enum class PacketModeLocal : uint16_t {
    Culled = 0,
    Retired = 2,
    Occluded = 4,
    Idle = 3,
    Clean = 5,
    Static = 20,
    Streaming = 6,
    Shared = 7,
    Duplicate = 8,
    Visible = 9,
    Awake = 21,
    Locked = 11,
    Muted = 24,
    Lost = 13,
    Late = 14,
    Dynamic = 30,
    Closed = 64,
    Dirty = 34,
    Authoritative = 36,
    Ordered = 76,
    OneShot = 40,
    Ducked = 42,
    Stalled = 22,
    Sleeping = 46,
    Staged = 25,
    Queued = 100,
    Corrected = 26,
    Interpolated = 108,
    Acked = 112,
    Pending = 58,
    Predicted = 120,
    Faded = 62,
    Ready = 32,
    Unique = 132,
    Kinematic = 68
};
inline const char* toString(PacketModeLocal v) {
    switch (v) {
        case PacketModeLocal::Culled: return "Culled";
        case PacketModeLocal::Retired: return "Retired";
        case PacketModeLocal::Occluded: return "Occluded";
        case PacketModeLocal::Idle: return "Idle";
        case PacketModeLocal::Clean: return "Clean";
        case PacketModeLocal::Static: return "Static";
        case PacketModeLocal::Streaming: return "Streaming";
        case PacketModeLocal::Shared: return "Shared";
        case PacketModeLocal::Duplicate: return "Duplicate";
        case PacketModeLocal::Visible: return "Visible";
        case PacketModeLocal::Awake: return "Awake";
        case PacketModeLocal::Locked: return "Locked";
        case PacketModeLocal::Muted: return "Muted";
        case PacketModeLocal::Lost: return "Lost";
        case PacketModeLocal::Late: return "Late";
        case PacketModeLocal::Dynamic: return "Dynamic";
        case PacketModeLocal::Closed: return "Closed";
        case PacketModeLocal::Dirty: return "Dirty";
        case PacketModeLocal::Authoritative: return "Authoritative";
        case PacketModeLocal::Ordered: return "Ordered";
        case PacketModeLocal::OneShot: return "OneShot";
        case PacketModeLocal::Ducked: return "Ducked";
        case PacketModeLocal::Stalled: return "Stalled";
        case PacketModeLocal::Sleeping: return "Sleeping";
        case PacketModeLocal::Staged: return "Staged";
        case PacketModeLocal::Queued: return "Queued";
        case PacketModeLocal::Corrected: return "Corrected";
        case PacketModeLocal::Interpolated: return "Interpolated";
        case PacketModeLocal::Acked: return "Acked";
        case PacketModeLocal::Pending: return "Pending";
        case PacketModeLocal::Predicted: return "Predicted";
        case PacketModeLocal::Faded: return "Faded";
        case PacketModeLocal::Ready: return "Ready";
        case PacketModeLocal::Unique: return "Unique";
        case PacketModeLocal::Kinematic: return "Kinematic";
    }
    return "?";
}

// RegionVec: 3-component vector helpers.
struct RegionVec { float x, y, z; };
inline RegionVec operator+(RegionVec a, RegionVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline RegionVec operator-(RegionVec a, RegionVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline RegionVec operator*(RegionVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(RegionVec a, RegionVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline RegionVec cross(RegionVec a, RegionVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(RegionVec a) { return std::sqrt(dot(a, a)); }
inline RegionVec normalize(RegionVec a) { const float l = length(a); return l > 1e-6f ? a * (1.0f / l) : RegionVec{0, 0, 0}; }
inline RegionVec lerp(RegionVec a, RegionVec b, float t) { return a + (b - a) * t; }

// AnchorTable: reflected CRC table for polynomial 0x492FE2E5.
static const uint32_t kAnchorTable[256] = {
    0x00000000u, 0x2E4D9277u, 0x5C9B24EEu, 0x72D6B699u, 0x2B698C17u, 0x05241E60u,
    0x77F2A8F9u, 0x59BF3A8Eu, 0x56D3182Eu, 0x789E8A59u, 0x0A483CC0u, 0x2405AEB7u,
    0x7DBA9439u, 0x53F7064Eu, 0x2121B0D7u, 0x0F6C22A0u, 0x3FF9F597u, 0x11B467E0u,
    0x6362D179u, 0x4D2F430Eu, 0x14907980u, 0x3ADDEBF7u, 0x480B5D6Eu, 0x6646CF19u,
    0x692AEDB9u, 0x47677FCEu, 0x35B1C957u, 0x1BFC5B20u, 0x424361AEu, 0x6C0EF3D9u,
    0x1ED84540u, 0x3095D737u, 0x7FF3EB2Eu, 0x51BE7959u, 0x2368CFC0u, 0x0D255DB7u,
    0x549A6739u, 0x7AD7F54Eu, 0x080143D7u, 0x264CD1A0u, 0x2920F300u, 0x076D6177u,
    0x75BBD7EEu, 0x5BF64599u, 0x02497F17u, 0x2C04ED60u, 0x5ED25BF9u, 0x709FC98Eu,
    0x400A1EB9u, 0x6E478CCEu, 0x1C913A57u, 0x32DCA820u, 0x6B6392AEu, 0x452E00D9u,
    0x37F8B640u, 0x19B52437u, 0x16D90697u, 0x389494E0u, 0x4A422279u, 0x640FB00Eu,
    0x3DB08A80u, 0x13FD18F7u, 0x612BAE6Eu, 0x4F663C19u, 0x6DB81397u, 0x43F581E0u,
    0x31233779u, 0x1F6EA50Eu, 0x46D19F80u, 0x689C0DF7u, 0x1A4ABB6Eu, 0x34072919u,
    0x3B6B0BB9u, 0x152699CEu, 0x67F02F57u, 0x49BDBD20u, 0x100287AEu, 0x3E4F15D9u,
    0x4C99A340u, 0x62D43137u, 0x5241E600u, 0x7C0C7477u, 0x0EDAC2EEu, 0x20975099u,
    0x79286A17u, 0x5765F860u, 0x25B34EF9u, 0x0BFEDC8Eu, 0x0492FE2Eu, 0x2ADF6C59u,
    0x5809DAC0u, 0x764448B7u, 0x2FFB7239u, 0x01B6E04Eu, 0x736056D7u, 0x5D2DC4A0u,
    0x124BF8B9u, 0x3C066ACEu, 0x4ED0DC57u, 0x609D4E20u, 0x392274AEu, 0x176FE6D9u,
    0x65B95040u, 0x4BF4C237u, 0x4498E097u, 0x6AD572E0u, 0x1803C479u, 0x364E560Eu,
    0x6FF16C80u, 0x41BCFEF7u, 0x336A486Eu, 0x1D27DA19u, 0x2DB20D2Eu, 0x03FF9F59u,
    0x712929C0u, 0x5F64BBB7u, 0x06DB8139u, 0x2896134Eu, 0x5A40A5D7u, 0x740D37A0u,
    0x7B611500u, 0x552C8777u, 0x27FA31EEu, 0x09B7A399u, 0x50089917u, 0x7E450B60u,
    0x0C93BDF9u, 0x22DE2F8Eu, 0x492FE2E5u, 0x67627092u, 0x15B4C60Bu, 0x3BF9547Cu,
    0x62466EF2u, 0x4C0BFC85u, 0x3EDD4A1Cu, 0x1090D86Bu, 0x1FFCFACBu, 0x31B168BCu,
    0x4367DE25u, 0x6D2A4C52u, 0x349576DCu, 0x1AD8E4ABu, 0x680E5232u, 0x4643C045u,
    0x76D61772u, 0x589B8505u, 0x2A4D339Cu, 0x0400A1EBu, 0x5DBF9B65u, 0x73F20912u,
    0x0124BF8Bu, 0x2F692DFCu, 0x20050F5Cu, 0x0E489D2Bu, 0x7C9E2BB2u, 0x52D3B9C5u,
    0x0B6C834Bu, 0x2521113Cu, 0x57F7A7A5u, 0x79BA35D2u, 0x36DC09CBu, 0x18919BBCu,
    0x6A472D25u, 0x440ABF52u, 0x1DB585DCu, 0x33F817ABu, 0x412EA132u, 0x6F633345u,
    0x600F11E5u, 0x4E428392u, 0x3C94350Bu, 0x12D9A77Cu, 0x4B669DF2u, 0x652B0F85u,
    0x17FDB91Cu, 0x39B02B6Bu, 0x0925FC5Cu, 0x27686E2Bu, 0x55BED8B2u, 0x7BF34AC5u,
    0x224C704Bu, 0x0C01E23Cu, 0x7ED754A5u, 0x509AC6D2u, 0x5FF6E472u, 0x71BB7605u,
    0x036DC09Cu, 0x2D2052EBu, 0x749F6865u, 0x5AD2FA12u, 0x28044C8Bu, 0x0649DEFCu,
    0x2497F172u, 0x0ADA6305u, 0x780CD59Cu, 0x564147EBu, 0x0FFE7D65u, 0x21B3EF12u,
    0x5365598Bu, 0x7D28CBFCu, 0x7244E95Cu, 0x5C097B2Bu, 0x2EDFCDB2u, 0x00925FC5u,
    0x592D654Bu, 0x7760F73Cu, 0x05B641A5u, 0x2BFBD3D2u, 0x1B6E04E5u, 0x35239692u,
    0x47F5200Bu, 0x69B8B27Cu, 0x300788F2u, 0x1E4A1A85u, 0x6C9CAC1Cu, 0x42D13E6Bu,
    0x4DBD1CCBu, 0x63F08EBCu, 0x11263825u, 0x3F6BAA52u, 0x66D490DCu, 0x489902ABu,
    0x3A4FB432u, 0x14022645u, 0x5B641A5Cu, 0x7529882Bu, 0x07FF3EB2u, 0x29B2ACC5u,
    0x700D964Bu, 0x5E40043Cu, 0x2C96B2A5u, 0x02DB20D2u, 0x0DB70272u, 0x23FA9005u,
    0x512C269Cu, 0x7F61B4EBu, 0x26DE8E65u, 0x08931C12u, 0x7A45AA8Bu, 0x540838FCu,
    0x649DEFCBu, 0x4AD07DBCu, 0x3806CB25u, 0x164B5952u, 0x4FF463DCu, 0x61B9F1ABu,
    0x136F4732u, 0x3D22D545u, 0x324EF7E5u, 0x1C036592u, 0x6ED5D30Bu, 0x4098417Cu,
    0x19277BF2u, 0x376AE985u, 0x45BC5F1Cu, 0x6BF1CD6Bu,
};
inline uint32_t crcAnchorTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kAnchorTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// SpanRegistry: generation-counted resource handles for frame-graph passes.
struct HandleSpanRegistry { uint32_t index : 24; uint32_t gen : 10; };
template <typename T>
class SpanRegistry {
public:
    HandleSpanRegistry create(T v) {
        uint32_t i;
        if (!free_.empty()) { i = free_.back(); free_.pop_back(); }
        else { i = static_cast<uint32_t>(items_.size()); items_.emplace_back(); gens_.push_back(1); }
        items_[i] = std::move(v);
        return {i, gens_[i]};
    }
    T* get(HandleSpanRegistry h) { return h.index < items_.size() && gens_[h.index] == h.gen ? &items_[h.index] : nullptr; }
    void destroy(HandleSpanRegistry h) {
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

// PixelRegistry: generation-counted resource handles for frame-graph passes.
struct HandlePixelRegistry { uint32_t index : 20; uint32_t gen : 12; };
template <typename T>
class PixelRegistry {
public:
    HandlePixelRegistry create(T v) {
        uint32_t i;
        if (!free_.empty()) { i = free_.back(); free_.pop_back(); }
        else { i = static_cast<uint32_t>(items_.size()); items_.emplace_back(); gens_.push_back(1); }
        items_[i] = std::move(v);
        return {i, gens_[i]};
    }
    T* get(HandlePixelRegistry h) { return h.index < items_.size() && gens_[h.index] == h.gen ? &items_[h.index] : nullptr; }
    void destroy(HandlePixelRegistry h) {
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
    struct Rec { uint8_t level; uint64_t tick; char sub[16]; char msg[120]; };
    Rec recs_[512];
    size_t head_ = 0;
    uint64_t tick_ = 0;
};

// TileVec: 3-component vector helpers.
struct TileVec { float x, y, z; };
inline TileVec operator+(TileVec a, TileVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline TileVec operator-(TileVec a, TileVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline TileVec operator*(TileVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(TileVec a, TileVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline TileVec cross(TileVec a, TileVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(TileVec a) { return std::sqrt(dot(a, a)); }
inline TileVec normalize(TileVec a) { const float l = length(a); return l > 1e-5f ? a * (1.0f / l) : TileVec{0, 0, 0}; }
inline TileVec lerp(TileVec a, TileVec b, float t) { return a + (b - a) * t; }

enum class ChunkModeSparse : uint16_t {
    Awake = 0,
    Dirty = 4,
    Late = 5,
    Dynamic = 3,
    Locked = 8,
    Culled = 20,
    Draining = 6,
    Sequenced = 7,
    Retired = 9,
    Looping = 36,
    Static = 10,
    Sleeping = 44,
    Ready = 12,
    Staged = 26,
    Unique = 56,
    Unreliable = 30
};
inline const char* toString(ChunkModeSparse v) {
    switch (v) {
        case ChunkModeSparse::Awake: return "Awake";
        case ChunkModeSparse::Dirty: return "Dirty";
        case ChunkModeSparse::Late: return "Late";
        case ChunkModeSparse::Dynamic: return "Dynamic";
        case ChunkModeSparse::Locked: return "Locked";
        case ChunkModeSparse::Culled: return "Culled";
        case ChunkModeSparse::Draining: return "Draining";
        case ChunkModeSparse::Sequenced: return "Sequenced";
        case ChunkModeSparse::Retired: return "Retired";
        case ChunkModeSparse::Looping: return "Looping";
        case ChunkModeSparse::Static: return "Static";
        case ChunkModeSparse::Sleeping: return "Sleeping";
        case ChunkModeSparse::Ready: return "Ready";
        case ChunkModeSparse::Staged: return "Staged";
        case ChunkModeSparse::Unique: return "Unique";
        case ChunkModeSparse::Unreliable: return "Unreliable";
    }
    return "?";
}

inline uint32_t hashIslandMix(const void* data, size_t n, uint32_t seed = 0x0ACCDF78u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x9245A7B7u; k = (k << 16) | (k >> 16); k *= 0xA06A746Fu;
        h ^= k; h = (h << 15) | (h >> 17); h = h * 5 + 0x6EDD7738u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x9245A7B7u; t = (t << 16) | (t >> 16); t *= 0xA06A746Fu;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

inline uint32_t hashCellMix(const void* data, size_t n, uint32_t seed = 0x68D828F8u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x8E9FA335u; k = (k << 15) | (k >> 17); k *= 0x1DD9AE3Bu;
        h ^= k; h = (h << 11) | (h >> 21); h = h * 5 + 0x3151CEC2u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x8E9FA335u; t = (t << 15) | (t >> 17); t *= 0x1DD9AE3Bu;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

inline uint32_t hashRegionMixLocal(const void* data, size_t n, uint32_t seed = 0x294FF7C9u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xD666B4ABu; k = (k << 16) | (k >> 16); k *= 0xCF9CE3D9u;
        h ^= k; h = (h << 12) | (h >> 20); h = h * 5 + 0x4729FB80u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xD666B4ABu; t = (t << 16) | (t >> 16); t *= 0xCF9CE3D9u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// IslandSinkShared: ring of formatted log records; oldest overwritten when full.
class IslandSinkShared {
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
    struct Rec { uint8_t level; uint64_t tick; char sub[24]; char msg[200]; };
    Rec recs_[256];
    size_t head_ = 0;
    uint64_t tick_ = 0;
};

inline uint32_t hashRegionMix(const void* data, size_t n, uint32_t seed = 0x837C1702u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x31695669u; k = (k << 14) | (k >> 18); k *= 0x32AD49B5u;
        h ^= k; h = (h << 13) | (h >> 19); h = h * 5 + 0x2862A23Cu;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x31695669u; t = (t << 14) | (t >> 18); t *= 0x32AD49B5u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

enum class ReplicaState : uint16_t {
    Queued = 0,
    Acked = 1,
    Static = 8,
    None = 3,
    Lost = 16,
    Muted = 20,
    Active = 6,
    Kinematic = 7,
    Duplicate = 32,
    Looping = 9,
    Clean = 21,
    Shared = 11,
    Faded = 12,
    Ordered = 26,
    Stalled = 28,
    Resolved = 60,
    Pending = 17,
    Draining = 18,
    Dynamic = 36,
    Awake = 38,
    Locked = 80
};
inline const char* toString(ReplicaState v) {
    switch (v) {
        case ReplicaState::Queued: return "Queued";
        case ReplicaState::Acked: return "Acked";
        case ReplicaState::Static: return "Static";
        case ReplicaState::None: return "None";
        case ReplicaState::Lost: return "Lost";
        case ReplicaState::Muted: return "Muted";
        case ReplicaState::Active: return "Active";
        case ReplicaState::Kinematic: return "Kinematic";
        case ReplicaState::Duplicate: return "Duplicate";
        case ReplicaState::Looping: return "Looping";
        case ReplicaState::Clean: return "Clean";
        case ReplicaState::Shared: return "Shared";
        case ReplicaState::Faded: return "Faded";
        case ReplicaState::Ordered: return "Ordered";
        case ReplicaState::Stalled: return "Stalled";
        case ReplicaState::Resolved: return "Resolved";
        case ReplicaState::Pending: return "Pending";
        case ReplicaState::Draining: return "Draining";
        case ReplicaState::Dynamic: return "Dynamic";
        case ReplicaState::Awake: return "Awake";
        case ReplicaState::Locked: return "Locked";
    }
    return "?";
}

// BatchRegistry: generation-counted resource handles for frame-graph passes.
struct HandleBatchRegistry { uint32_t index : 24; uint32_t gen : 8; };
template <typename T>
class BatchRegistry {
public:
    HandleBatchRegistry create(T v) {
        uint32_t i;
        if (!free_.empty()) { i = free_.back(); free_.pop_back(); }
        else { i = static_cast<uint32_t>(items_.size()); items_.emplace_back(); gens_.push_back(1); }
        items_[i] = std::move(v);
        return {i, gens_[i]};
    }
    T* get(HandleBatchRegistry h) { return h.index < items_.size() && gens_[h.index] == h.gen ? &items_[h.index] : nullptr; }
    void destroy(HandleBatchRegistry h) {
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

// CursorRegistry: generation-counted resource handles for frame-graph passes.
struct HandleCursorRegistry { uint32_t index : 22; uint32_t gen : 8; };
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

} // namespace ath::render
