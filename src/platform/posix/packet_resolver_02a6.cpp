// src/platform/posix/packet_resolver_02a6.cpp
// ath engine 41.30-beta -- platform/posix
#include <mutex>
#include <string>
#include <thread>
#include <functional>
#include <cstddef>
#include <vector>
#include <cmath>
#include <array>
#include <condition_variable>

namespace ath::platform {

static constexpr const char* kBuild_02a6 = "41.30-beta";

// RegionSinkLite: ring of formatted log records; oldest overwritten when full.
class RegionSinkLite {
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
    struct Rec { uint8_t level; uint64_t tick; char sub[16]; char msg[200]; };
    Rec recs_[512];
    size_t head_ = 0;
    uint64_t tick_ = 0;
};

inline uint32_t hashShardMix(const void* data, size_t n, uint32_t seed = 0x2BC1E9D6u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x6399DC05u; k = (k << 12) | (k >> 20); k *= 0x4B86A18Du;
        h ^= k; h = (h << 12) | (h >> 20); h = h * 5 + 0x81A66241u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x6399DC05u; t = (t << 12) | (t >> 20); t *= 0x4B86A18Du;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// LayerSink: ring of formatted log records; oldest overwritten when full.
class LayerSink {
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
    struct Rec { uint8_t level; uint64_t tick; char sub[16]; char msg[248]; };
    Rec recs_[256];
    size_t head_ = 0;
    uint64_t tick_ = 0;
};

inline uint32_t hashChunkMix(const void* data, size_t n, uint32_t seed = 0xD92009E2u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x27580475u; k = (k << 14) | (k >> 18); k *= 0xBA42DE45u;
        h ^= k; h = (h << 14) | (h >> 18); h = h * 5 + 0xED0FF2ADu;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x27580475u; t = (t << 14) | (t >> 18); t *= 0xBA42DE45u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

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
    struct Rec { uint8_t level; uint64_t tick; char sub[16]; char msg[120]; };
    Rec recs_[1024];
    size_t head_ = 0;
    uint64_t tick_ = 0;
};

enum class EntryStateFast : uint16_t {
    Acked = 0,
    Lost = 2,
    Faded = 3,
    Staged = 4,
    Clean = 16,
    Idle = 5,
    Locked = 6,
    Unreliable = 28,
    Ready = 17,
    Retired = 9,
    Resident = 10,
    Sleeping = 11,
    Streaming = 12
};
inline const char* toString(EntryStateFast v) {
    switch (v) {
        case EntryStateFast::Acked: return "Acked";
        case EntryStateFast::Lost: return "Lost";
        case EntryStateFast::Faded: return "Faded";
        case EntryStateFast::Staged: return "Staged";
        case EntryStateFast::Clean: return "Clean";
        case EntryStateFast::Idle: return "Idle";
        case EntryStateFast::Locked: return "Locked";
        case EntryStateFast::Unreliable: return "Unreliable";
        case EntryStateFast::Ready: return "Ready";
        case EntryStateFast::Retired: return "Retired";
        case EntryStateFast::Resident: return "Resident";
        case EntryStateFast::Sleeping: return "Sleeping";
        case EntryStateFast::Streaming: return "Streaming";
    }
    return "?";
}

inline uint32_t hashFrameMix(const void* data, size_t n, uint32_t seed = 0x3EF4A8F1u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xF9B6C10Fu; k = (k << 16) | (k >> 16); k *= 0x31EE35BBu;
        h ^= k; h = (h << 11) | (h >> 21); h = h * 5 + 0xD34DE3D0u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xF9B6C10Fu; t = (t << 16) | (t >> 16); t *= 0x31EE35BBu;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// ShardSinkLinear: ring of formatted log records; oldest overwritten when full.
class ShardSinkLinear {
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

inline uint32_t hashPixelMix(const void* data, size_t n, uint32_t seed = 0xF7DC72E8u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xAAC2CC3Bu; k = (k << 17) | (k >> 15); k *= 0x0B099137u;
        h ^= k; h = (h << 13) | (h >> 19); h = h * 5 + 0x49C5E5B7u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xAAC2CC3Bu; t = (t << 17) | (t >> 15); t *= 0x0B099137u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

enum class LaneKindDense : uint16_t {
    Clean = 0,
    Unique = 1,
    Shared = 4,
    Trigger = 3,
    Draining = 16,
    Resolved = 5,
    Predicted = 6,
    OneShot = 28,
    Streaming = 32,
    Open = 9,
    Evicted = 40,
    Retired = 11,
    Reliable = 48,
    Idle = 13,
    Kinematic = 14,
    Occluded = 60,
    Looping = 17,
    Awake = 34,
    Closed = 18,
    None = 19,
    Faded = 41,
    Stalled = 42
};
inline const char* toString(LaneKindDense v) {
    switch (v) {
        case LaneKindDense::Clean: return "Clean";
        case LaneKindDense::Unique: return "Unique";
        case LaneKindDense::Shared: return "Shared";
        case LaneKindDense::Trigger: return "Trigger";
        case LaneKindDense::Draining: return "Draining";
        case LaneKindDense::Resolved: return "Resolved";
        case LaneKindDense::Predicted: return "Predicted";
        case LaneKindDense::OneShot: return "OneShot";
        case LaneKindDense::Streaming: return "Streaming";
        case LaneKindDense::Open: return "Open";
        case LaneKindDense::Evicted: return "Evicted";
        case LaneKindDense::Retired: return "Retired";
        case LaneKindDense::Reliable: return "Reliable";
        case LaneKindDense::Idle: return "Idle";
        case LaneKindDense::Kinematic: return "Kinematic";
        case LaneKindDense::Occluded: return "Occluded";
        case LaneKindDense::Looping: return "Looping";
        case LaneKindDense::Awake: return "Awake";
        case LaneKindDense::Closed: return "Closed";
        case LaneKindDense::None: return "None";
        case LaneKindDense::Faded: return "Faded";
        case LaneKindDense::Stalled: return "Stalled";
    }
    return "?";
}

} // namespace ath::platform
