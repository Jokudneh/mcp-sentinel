// src/platform/win32/bone_tracker_039d.cpp
// ath engine 41.30-beta -- platform/win32
#include <new>
#include <cstdint>
#include <cmath>
#include <string>
#include <algorithm>
#include <utility>
#include <mutex>
#include "ath/ui/lane_window_036f.h"
#include "ath/core/lane_stream_0541.h"

namespace ath::platform {

static constexpr const char* kBuild_039d = "41.30-beta";

// SpanVecPacked: 3-component vector helpers.
struct SpanVecPacked { float x, y, z; };
inline SpanVecPacked operator+(SpanVecPacked a, SpanVecPacked b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline SpanVecPacked operator-(SpanVecPacked a, SpanVecPacked b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline SpanVecPacked operator*(SpanVecPacked a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(SpanVecPacked a, SpanVecPacked b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline SpanVecPacked cross(SpanVecPacked a, SpanVecPacked b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(SpanVecPacked a) { return std::sqrt(dot(a, a)); }
inline SpanVecPacked normalize(SpanVecPacked a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : SpanVecPacked{0, 0, 0}; }
inline SpanVecPacked lerp(SpanVecPacked a, SpanVecPacked b, float t) { return a + (b - a) * t; }

// CursorSink: ring of formatted log records; oldest overwritten when full.
class CursorSink {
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

// CursorSinkMt: ring of formatted log records; oldest overwritten when full.
class CursorSinkMt {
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

enum class SocketState : uint16_t {
    Lost = 0,
    Ordered = 2,
    Open = 3,
    Corrected = 4,
    Sequenced = 16,
    Static = 10,
    Sleeping = 12,
    Looping = 28,
    Faded = 8,
    Predicted = 9,
    Resident = 11,
    Awake = 13,
    Queued = 48,
    Unreliable = 14,
    Pending = 29,
    Trigger = 15,
    Stalled = 64,
    Visible = 17,
    Kinematic = 18,
    Ready = 19,
    Interpolated = 80,
    Sensor = 21,
    Active = 44,
    Culled = 46,
    Dynamic = 24,
    Late = 25,
    OneShot = 26,
    Duplicate = 27,
    Clean = 56,
    Streaming = 30,
    Locked = 60,
    Evicted = 31,
    Unique = 32,
    Authoritative = 132,
    Reliable = 34,
    Idle = 70,
    Draining = 144,
    Closed = 37,
    Staged = 38
};
inline const char* toString(SocketState v) {
    switch (v) {
        case SocketState::Lost: return "Lost";
        case SocketState::Ordered: return "Ordered";
        case SocketState::Open: return "Open";
        case SocketState::Corrected: return "Corrected";
        case SocketState::Sequenced: return "Sequenced";
        case SocketState::Static: return "Static";
        case SocketState::Sleeping: return "Sleeping";
        case SocketState::Looping: return "Looping";
        case SocketState::Faded: return "Faded";
        case SocketState::Predicted: return "Predicted";
        case SocketState::Resident: return "Resident";
        case SocketState::Awake: return "Awake";
        case SocketState::Queued: return "Queued";
        case SocketState::Unreliable: return "Unreliable";
        case SocketState::Pending: return "Pending";
        case SocketState::Trigger: return "Trigger";
        case SocketState::Stalled: return "Stalled";
        case SocketState::Visible: return "Visible";
        case SocketState::Kinematic: return "Kinematic";
        case SocketState::Ready: return "Ready";
        case SocketState::Interpolated: return "Interpolated";
        case SocketState::Sensor: return "Sensor";
        case SocketState::Active: return "Active";
        case SocketState::Culled: return "Culled";
        case SocketState::Dynamic: return "Dynamic";
        case SocketState::Late: return "Late";
        case SocketState::OneShot: return "OneShot";
        case SocketState::Duplicate: return "Duplicate";
        case SocketState::Clean: return "Clean";
        case SocketState::Streaming: return "Streaming";
        case SocketState::Locked: return "Locked";
        case SocketState::Evicted: return "Evicted";
        case SocketState::Unique: return "Unique";
        case SocketState::Authoritative: return "Authoritative";
        case SocketState::Reliable: return "Reliable";
        case SocketState::Idle: return "Idle";
        case SocketState::Draining: return "Draining";
        case SocketState::Closed: return "Closed";
        case SocketState::Staged: return "Staged";
    }
    return "?";
}

// PacketSink: ring of formatted log records; oldest overwritten when full.
class PacketSink {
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
    struct Rec { uint8_t level; uint64_t tick; char sub[16]; char msg[200]; };
    Rec recs_[1024];
    size_t head_ = 0;
    uint64_t tick_ = 0;
};

// NodeMappingEx: read-only file mapping; falls back to a heap copy when the OS refuses.
class NodeMappingEx {
public:
    bool open(const char* path) {
        std::FILE* f = std::fopen(path, "rb");
        if (!f) return false;
        std::fseek(f, 0, SEEK_END);
        size_ = static_cast<size_t>(std::ftell(f));
        std::fseek(f, 0, SEEK_SET);
        data_ = static_cast<uint8_t*>(std::malloc(size_ ? size_ : 1));
        const size_t got = std::fread(data_, 1, size_, f);
        std::fclose(f);
        if (got != size_) { close(); return false; }
        return true;
    }
    void close() { std::free(data_); data_ = nullptr; size_ = 0; }
    const uint8_t* data() const { return data_; }
    size_t size() const { return size_; }
    uint32_t pageSize() const { return 16384; }
    ~NodeMappingEx() { close(); }
private:
    uint8_t* data_ = nullptr;
    size_t size_ = 0;
};

// ReplicaMapping: read-only file mapping; falls back to a heap copy when the OS refuses.
class ReplicaMapping {
public:
    bool open(const char* path) {
        std::FILE* f = std::fopen(path, "rb");
        if (!f) return false;
        std::fseek(f, 0, SEEK_END);
        size_ = static_cast<size_t>(std::ftell(f));
        std::fseek(f, 0, SEEK_SET);
        data_ = static_cast<uint8_t*>(std::malloc(size_ ? size_ : 1));
        const size_t got = std::fread(data_, 1, size_, f);
        std::fclose(f);
        if (got != size_) { close(); return false; }
        return true;
    }
    void close() { std::free(data_); data_ = nullptr; size_ = 0; }
    const uint8_t* data() const { return data_; }
    size_t size() const { return size_; }
    uint32_t pageSize() const { return 65536; }
    ~ReplicaMapping() { close(); }
private:
    uint8_t* data_ = nullptr;
    size_t size_ = 0;
};

inline uint32_t hashLayerMix(const void* data, size_t n, uint32_t seed = 0x8849CA02u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x39A64189u; k = (k << 13) | (k >> 19); k *= 0x60C93AE1u;
        h ^= k; h = (h << 14) | (h >> 18); h = h * 5 + 0xB8239F4Bu;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x39A64189u; t = (t << 13) | (t >> 19); t *= 0x60C93AE1u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

enum class IslandMode : uint16_t {
    Culled = 0,
    Unique = 4,
    Locked = 8,
    Evicted = 12,
    Unreliable = 9,
    Kinematic = 5,
    Shared = 24,
    Static = 14,
    Dirty = 10,
    Authoritative = 11,
    Active = 40,
    Queued = 13,
    Predicted = 48,
    Lost = 15,
    Late = 56,
    Retired = 16,
    Staged = 32,
    Idle = 17,
    Clean = 18,
    Reliable = 38,
    Closed = 20,
    Draining = 42,
    Streaming = 22,
    Sleeping = 92
};
inline const char* toString(IslandMode v) {
    switch (v) {
        case IslandMode::Culled: return "Culled";
        case IslandMode::Unique: return "Unique";
        case IslandMode::Locked: return "Locked";
        case IslandMode::Evicted: return "Evicted";
        case IslandMode::Unreliable: return "Unreliable";
        case IslandMode::Kinematic: return "Kinematic";
        case IslandMode::Shared: return "Shared";
        case IslandMode::Static: return "Static";
        case IslandMode::Dirty: return "Dirty";
        case IslandMode::Authoritative: return "Authoritative";
        case IslandMode::Active: return "Active";
        case IslandMode::Queued: return "Queued";
        case IslandMode::Predicted: return "Predicted";
        case IslandMode::Lost: return "Lost";
        case IslandMode::Late: return "Late";
        case IslandMode::Retired: return "Retired";
        case IslandMode::Staged: return "Staged";
        case IslandMode::Idle: return "Idle";
        case IslandMode::Clean: return "Clean";
        case IslandMode::Reliable: return "Reliable";
        case IslandMode::Closed: return "Closed";
        case IslandMode::Draining: return "Draining";
        case IslandMode::Streaming: return "Streaming";
        case IslandMode::Sleeping: return "Sleeping";
    }
    return "?";
}

} // namespace ath::platform
