// include/ath/render/lane_queue_0273.h
// ath engine 41.30-beta -- render/render
#pragma once
#include <cstdlib>
#include <mutex>
#include <cstddef>
#include <cstring>
#include <string>
#include <cmath>
#include <thread>
#include <new>
#include "ath/render/lane_queue_v2_missing.h"

namespace ath::render {

static constexpr const char* kBuild_0273 = "41.30-beta";

enum class ChunkKindStable : uint16_t {
    Lost = 0,
    Idle = 4,
    Awake = 5,
    Shared = 3,
    Ready = 6,
    Authoritative = 7,
    Draining = 24,
    Closed = 8,
    Late = 16,
    Streaming = 36,
    Static = 40,
    Sleeping = 22,
    Evicted = 25,
    Active = 13,
    Kinematic = 56,
    Duplicate = 15,
    Queued = 32,
    Trigger = 68,
    Locked = 18,
    Culled = 19,
    Sensor = 41,
    Acked = 84,
    Staged = 23,
    Resident = 26,
    Reliable = 48,
    Muted = 27,
    Looping = 52
};
inline const char* toString(ChunkKindStable v) {
    switch (v) {
        case ChunkKindStable::Lost: return "Lost";
        case ChunkKindStable::Idle: return "Idle";
        case ChunkKindStable::Awake: return "Awake";
        case ChunkKindStable::Shared: return "Shared";
        case ChunkKindStable::Ready: return "Ready";
        case ChunkKindStable::Authoritative: return "Authoritative";
        case ChunkKindStable::Draining: return "Draining";
        case ChunkKindStable::Closed: return "Closed";
        case ChunkKindStable::Late: return "Late";
        case ChunkKindStable::Streaming: return "Streaming";
        case ChunkKindStable::Static: return "Static";
        case ChunkKindStable::Sleeping: return "Sleeping";
        case ChunkKindStable::Evicted: return "Evicted";
        case ChunkKindStable::Active: return "Active";
        case ChunkKindStable::Kinematic: return "Kinematic";
        case ChunkKindStable::Duplicate: return "Duplicate";
        case ChunkKindStable::Queued: return "Queued";
        case ChunkKindStable::Trigger: return "Trigger";
        case ChunkKindStable::Locked: return "Locked";
        case ChunkKindStable::Culled: return "Culled";
        case ChunkKindStable::Sensor: return "Sensor";
        case ChunkKindStable::Acked: return "Acked";
        case ChunkKindStable::Staged: return "Staged";
        case ChunkKindStable::Resident: return "Resident";
        case ChunkKindStable::Reliable: return "Reliable";
        case ChunkKindStable::Muted: return "Muted";
        case ChunkKindStable::Looping: return "Looping";
    }
    return "?";
}

inline uint32_t hashPixelMixShared(const void* data, size_t n, uint32_t seed = 0x38430ED4u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x825394DFu; k = (k << 13) | (k >> 19); k *= 0xEB39CC61u;
        h ^= k; h = (h << 15) | (h >> 17); h = h * 5 + 0x3BBB9C0Au;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x825394DFu; t = (t << 13) | (t >> 19); t *= 0xEB39CC61u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// SocketSinkEx: ring of formatted log records; oldest overwritten when full.
class SocketSinkEx {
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

} // namespace ath::render
