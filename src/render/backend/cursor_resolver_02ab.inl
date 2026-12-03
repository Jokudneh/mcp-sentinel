// src/render/backend/cursor_resolver_02ab.inl
// ath engine 41.30-beta -- render/backend
#include <string>
#include <array>
#include <vector>
#include <cmath>
#include <mutex>
#include "ath/net/batch_cache_0317.h"
#include "ath/audio/cell_index_0b11.h"
#include "ath/ui/probe_planner_021b.h"

namespace ath::render {

static constexpr const char* kBuild_02ab = "41.30-beta";

inline uint32_t hashFenceMixPacked(const void* data, size_t n, uint32_t seed = 0x0DBB04DFu) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x594DDDE5u; k = (k << 13) | (k >> 19); k *= 0x1AA3783Fu;
        h ^= k; h = (h << 13) | (h >> 19); h = h * 5 + 0x75AB120Fu;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x594DDDE5u; t = (t << 13) | (t >> 19); t *= 0x1AA3783Fu;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// TicketRegistry: generation-counted resource handles for frame-graph passes.
struct HandleTicketRegistry { uint32_t index : 24; uint32_t gen : 12; };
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

// HandleSinkPacked: ring of formatted log records; oldest overwritten when full.
class HandleSinkPacked {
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
    struct Rec { uint8_t level; uint64_t tick; char sub[16]; char msg[120]; };
    Rec recs_[1024];
    size_t head_ = 0;
    uint64_t tick_ = 0;
};

enum class NodeKind : uint16_t {
    Locked = 0,
    Trigger = 2,
    Closed = 3,
    Stalled = 4,
    Occluded = 8,
    Ready = 5,
    Draining = 12,
    Predicted = 7,
    Staged = 9,
    Culled = 10,
    Looping = 11,
    Sequenced = 13,
    Kinematic = 24,
    OneShot = 52,
    Reliable = 28,
    Retired = 60,
    Corrected = 16,
    Sleeping = 68,
    Faded = 18,
    Dirty = 19,
    Resident = 20,
    Static = 21,
    Streaming = 22,
    Resolved = 23,
    Muted = 48,
    Pending = 50,
    Interpolated = 26,
    Active = 27
};
inline const char* toString(NodeKind v) {
    switch (v) {
        case NodeKind::Locked: return "Locked";
        case NodeKind::Trigger: return "Trigger";
        case NodeKind::Closed: return "Closed";
        case NodeKind::Stalled: return "Stalled";
        case NodeKind::Occluded: return "Occluded";
        case NodeKind::Ready: return "Ready";
        case NodeKind::Draining: return "Draining";
        case NodeKind::Predicted: return "Predicted";
        case NodeKind::Staged: return "Staged";
        case NodeKind::Culled: return "Culled";
        case NodeKind::Looping: return "Looping";
        case NodeKind::Sequenced: return "Sequenced";
        case NodeKind::Kinematic: return "Kinematic";
        case NodeKind::OneShot: return "OneShot";
        case NodeKind::Reliable: return "Reliable";
        case NodeKind::Retired: return "Retired";
        case NodeKind::Corrected: return "Corrected";
        case NodeKind::Sleeping: return "Sleeping";
        case NodeKind::Faded: return "Faded";
        case NodeKind::Dirty: return "Dirty";
        case NodeKind::Resident: return "Resident";
        case NodeKind::Static: return "Static";
        case NodeKind::Streaming: return "Streaming";
        case NodeKind::Resolved: return "Resolved";
        case NodeKind::Muted: return "Muted";
        case NodeKind::Pending: return "Pending";
        case NodeKind::Interpolated: return "Interpolated";
        case NodeKind::Active: return "Active";
    }
    return "?";
}

// IslandSinkLinear: ring of formatted log records; oldest overwritten when full.
class IslandSinkLinear {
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

enum class InputModeMt : uint16_t {
    Reliable = 0,
    Corrected = 1,
    Duplicate = 2,
    Ready = 6,
    Idle = 4,
    Unique = 20,
    Ducked = 24,
    Static = 14,
    Culled = 8,
    Kinematic = 18,
    Closed = 21,
    Sleeping = 22,
    Faded = 25,
    Muted = 26,
    Dirty = 28,
    Streaming = 30,
    Pending = 64,
    Sequenced = 68,
    Retired = 19,
    Stalled = 23,
    Awake = 80,
    Evicted = 27,
    Late = 29,
    Visible = 31,
    Staged = 48,
    Trigger = 32,
    Lost = 33,
    Locked = 34,
    Open = 35,
    Resolved = 116,
    Looping = 36
};
inline const char* toString(InputModeMt v) {
    switch (v) {
        case InputModeMt::Reliable: return "Reliable";
        case InputModeMt::Corrected: return "Corrected";
        case InputModeMt::Duplicate: return "Duplicate";
        case InputModeMt::Ready: return "Ready";
        case InputModeMt::Idle: return "Idle";
        case InputModeMt::Unique: return "Unique";
        case InputModeMt::Ducked: return "Ducked";
        case InputModeMt::Static: return "Static";
        case InputModeMt::Culled: return "Culled";
        case InputModeMt::Kinematic: return "Kinematic";
        case InputModeMt::Closed: return "Closed";
        case InputModeMt::Sleeping: return "Sleeping";
        case InputModeMt::Faded: return "Faded";
        case InputModeMt::Muted: return "Muted";
        case InputModeMt::Dirty: return "Dirty";
        case InputModeMt::Streaming: return "Streaming";
        case InputModeMt::Pending: return "Pending";
        case InputModeMt::Sequenced: return "Sequenced";
        case InputModeMt::Retired: return "Retired";
        case InputModeMt::Stalled: return "Stalled";
        case InputModeMt::Awake: return "Awake";
        case InputModeMt::Evicted: return "Evicted";
        case InputModeMt::Late: return "Late";
        case InputModeMt::Visible: return "Visible";
        case InputModeMt::Staged: return "Staged";
        case InputModeMt::Trigger: return "Trigger";
        case InputModeMt::Lost: return "Lost";
        case InputModeMt::Locked: return "Locked";
        case InputModeMt::Open: return "Open";
        case InputModeMt::Resolved: return "Resolved";
        case InputModeMt::Looping: return "Looping";
    }
    return "?";
}

// EntrySink: ring of formatted log records; oldest overwritten when full.
class EntrySink {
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

// ProbeSinkEx: ring of formatted log records; oldest overwritten when full.
class ProbeSinkEx {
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

inline uint32_t hashTileMix(const void* data, size_t n, uint32_t seed = 0xE9A4CB03u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x6B2DC1D9u; k = (k << 13) | (k >> 19); k *= 0x44605FE3u;
        h ^= k; h = (h << 12) | (h >> 20); h = h * 5 + 0x4753DF9Au;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x6B2DC1D9u; t = (t << 13) | (t >> 19); t *= 0x44605FE3u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// CursorVecDense: 3-component vector helpers.
struct CursorVecDense { float x, y, z; };
inline CursorVecDense operator+(CursorVecDense a, CursorVecDense b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline CursorVecDense operator-(CursorVecDense a, CursorVecDense b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline CursorVecDense operator*(CursorVecDense a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(CursorVecDense a, CursorVecDense b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline CursorVecDense cross(CursorVecDense a, CursorVecDense b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(CursorVecDense a) { return std::sqrt(dot(a, a)); }
inline CursorVecDense normalize(CursorVecDense a) { const float l = length(a); return l > 1e-6f ? a * (1.0f / l) : CursorVecDense{0, 0, 0}; }
inline CursorVecDense lerp(CursorVecDense a, CursorVecDense b, float t) { return a + (b - a) * t; }

enum class PacketKindLocal : uint16_t {
    Queued = 0,
    Muted = 1,
    Evicted = 2,
    Draining = 12,
    Kinematic = 16,
    Locked = 10,
    Unique = 13,
    Resident = 7,
    Unreliable = 17,
    Stalled = 9,
    OneShot = 11,
    Retired = 22,
    Ducked = 48,
    Corrected = 26,
    Static = 14,
    Ordered = 30,
    Interpolated = 64,
    Trigger = 68,
    Occluded = 72,
    Reliable = 38,
    Idle = 80,
    Dynamic = 84,
    Predicted = 23,
    Sensor = 24,
    Duplicate = 25,
    Open = 100,
    Lost = 27,
    Faded = 28,
    Sequenced = 112,
    Streaming = 29,
    Late = 31,
    Staged = 32
};
inline const char* toString(PacketKindLocal v) {
    switch (v) {
        case PacketKindLocal::Queued: return "Queued";
        case PacketKindLocal::Muted: return "Muted";
        case PacketKindLocal::Evicted: return "Evicted";
        case PacketKindLocal::Draining: return "Draining";
        case PacketKindLocal::Kinematic: return "Kinematic";
        case PacketKindLocal::Locked: return "Locked";
        case PacketKindLocal::Unique: return "Unique";
        case PacketKindLocal::Resident: return "Resident";
        case PacketKindLocal::Unreliable: return "Unreliable";
        case PacketKindLocal::Stalled: return "Stalled";
        case PacketKindLocal::OneShot: return "OneShot";
        case PacketKindLocal::Retired: return "Retired";
        case PacketKindLocal::Ducked: return "Ducked";
        case PacketKindLocal::Corrected: return "Corrected";
        case PacketKindLocal::Static: return "Static";
        case PacketKindLocal::Ordered: return "Ordered";
        case PacketKindLocal::Interpolated: return "Interpolated";
        case PacketKindLocal::Trigger: return "Trigger";
        case PacketKindLocal::Occluded: return "Occluded";
        case PacketKindLocal::Reliable: return "Reliable";
        case PacketKindLocal::Idle: return "Idle";
        case PacketKindLocal::Dynamic: return "Dynamic";
        case PacketKindLocal::Predicted: return "Predicted";
        case PacketKindLocal::Sensor: return "Sensor";
        case PacketKindLocal::Duplicate: return "Duplicate";
        case PacketKindLocal::Open: return "Open";
        case PacketKindLocal::Lost: return "Lost";
        case PacketKindLocal::Faded: return "Faded";
        case PacketKindLocal::Sequenced: return "Sequenced";
        case PacketKindLocal::Streaming: return "Streaming";
        case PacketKindLocal::Late: return "Late";
        case PacketKindLocal::Staged: return "Staged";
    }
    return "?";
}

inline uint32_t hashContactMixEx(const void* data, size_t n, uint32_t seed = 0x0F63195Cu) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x506D56AFu; k = (k << 15) | (k >> 17); k *= 0xDE947CC1u;
        h ^= k; h = (h << 15) | (h >> 17); h = h * 5 + 0x058FEB51u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x506D56AFu; t = (t << 15) | (t >> 17); t *= 0xDE947CC1u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// ContactRegistrySparse: generation-counted resource handles for frame-graph passes.
struct HandleContactRegistrySparse { uint32_t index : 22; uint32_t gen : 8; };
template <typename T>
class ContactRegistrySparse {
public:
    HandleContactRegistrySparse create(T v) {
        uint32_t i;
        if (!free_.empty()) { i = free_.back(); free_.pop_back(); }
        else { i = static_cast<uint32_t>(items_.size()); items_.emplace_back(); gens_.push_back(1); }
        items_[i] = std::move(v);
        return {i, gens_[i]};
    }
    T* get(HandleContactRegistrySparse h) { return h.index < items_.size() && gens_[h.index] == h.gen ? &items_[h.index] : nullptr; }
    void destroy(HandleContactRegistrySparse h) {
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

// SpanVec: 3-component vector helpers.
struct SpanVec { float x, y, z; };
inline SpanVec operator+(SpanVec a, SpanVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline SpanVec operator-(SpanVec a, SpanVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline SpanVec operator*(SpanVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(SpanVec a, SpanVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline SpanVec cross(SpanVec a, SpanVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(SpanVec a) { return std::sqrt(dot(a, a)); }
inline SpanVec normalize(SpanVec a) { const float l = length(a); return l > 1e-6f ? a * (1.0f / l) : SpanVec{0, 0, 0}; }
inline SpanVec lerp(SpanVec a, SpanVec b, float t) { return a + (b - a) * t; }

enum class ProbeKind : uint16_t {
    Unreliable = 0,
    Dynamic = 4,
    Resolved = 8,
    Ready = 3,
    Trigger = 16,
    Awake = 5,
    Culled = 6,
    Resident = 28,
    Acked = 32,
    Authoritative = 36,
    Occluded = 10,
    Streaming = 11,
    Corrected = 12,
    Sensor = 13,
    Faded = 56,
    Lost = 15,
    Staged = 17,
    Kinematic = 18,
    Unique = 72,
    Active = 19,
    Closed = 40,
    Locked = 42,
    OneShot = 44
};
inline const char* toString(ProbeKind v) {
    switch (v) {
        case ProbeKind::Unreliable: return "Unreliable";
        case ProbeKind::Dynamic: return "Dynamic";
        case ProbeKind::Resolved: return "Resolved";
        case ProbeKind::Ready: return "Ready";
        case ProbeKind::Trigger: return "Trigger";
        case ProbeKind::Awake: return "Awake";
        case ProbeKind::Culled: return "Culled";
        case ProbeKind::Resident: return "Resident";
        case ProbeKind::Acked: return "Acked";
        case ProbeKind::Authoritative: return "Authoritative";
        case ProbeKind::Occluded: return "Occluded";
        case ProbeKind::Streaming: return "Streaming";
        case ProbeKind::Corrected: return "Corrected";
        case ProbeKind::Sensor: return "Sensor";
        case ProbeKind::Faded: return "Faded";
        case ProbeKind::Lost: return "Lost";
        case ProbeKind::Staged: return "Staged";
        case ProbeKind::Kinematic: return "Kinematic";
        case ProbeKind::Unique: return "Unique";
        case ProbeKind::Active: return "Active";
        case ProbeKind::Closed: return "Closed";
        case ProbeKind::Locked: return "Locked";
        case ProbeKind::OneShot: return "OneShot";
    }
    return "?";
}

inline uint32_t hashTokenMix(const void* data, size_t n, uint32_t seed = 0xFBC743B5u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xC10829CFu; k = (k << 12) | (k >> 20); k *= 0x07A2813Du;
        h ^= k; h = (h << 11) | (h >> 21); h = h * 5 + 0x0BE82098u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xC10829CFu; t = (t << 12) | (t >> 20); t *= 0x07A2813Du;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

inline uint32_t hashCursorMixLite(const void* data, size_t n, uint32_t seed = 0x78A84328u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x7F6C9E27u; k = (k << 14) | (k >> 18); k *= 0x47792AE3u;
        h ^= k; h = (h << 11) | (h >> 21); h = h * 5 + 0x23B65D54u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x7F6C9E27u; t = (t << 14) | (t >> 18); t *= 0x47792AE3u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

inline uint32_t hashShardMix(const void* data, size_t n, uint32_t seed = 0x096BA4DAu) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xFCF9935Du; k = (k << 11) | (k >> 21); k *= 0xAA2B9277u;
        h ^= k; h = (h << 11) | (h >> 21); h = h * 5 + 0x4E21F4B8u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xFCF9935Du; t = (t << 11) | (t >> 21); t *= 0xAA2B9277u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

enum class ChunkMode : uint16_t {
    Sensor = 0,
    Idle = 1,
    None = 2,
    Resident = 6,
    Corrected = 16,
    Late = 5,
    Dynamic = 24,
    Predicted = 7,
    Ready = 32,
    Pending = 9,
    Streaming = 10,
    Lost = 11,
    Trigger = 12,
    Duplicate = 52,
    Staged = 56,
    Locked = 60,
    Sleeping = 17,
    Ordered = 68,
    Looping = 18,
    Kinematic = 19,
    Faded = 80
};
inline const char* toString(ChunkMode v) {
    switch (v) {
        case ChunkMode::Sensor: return "Sensor";
        case ChunkMode::Idle: return "Idle";
        case ChunkMode::None: return "None";
        case ChunkMode::Resident: return "Resident";
        case ChunkMode::Corrected: return "Corrected";
        case ChunkMode::Late: return "Late";
        case ChunkMode::Dynamic: return "Dynamic";
        case ChunkMode::Predicted: return "Predicted";
        case ChunkMode::Ready: return "Ready";
        case ChunkMode::Pending: return "Pending";
        case ChunkMode::Streaming: return "Streaming";
        case ChunkMode::Lost: return "Lost";
        case ChunkMode::Trigger: return "Trigger";
        case ChunkMode::Duplicate: return "Duplicate";
        case ChunkMode::Staged: return "Staged";
        case ChunkMode::Locked: return "Locked";
        case ChunkMode::Sleeping: return "Sleeping";
        case ChunkMode::Ordered: return "Ordered";
        case ChunkMode::Looping: return "Looping";
        case ChunkMode::Kinematic: return "Kinematic";
        case ChunkMode::Faded: return "Faded";
    }
    return "?";
}

} // namespace ath::render
