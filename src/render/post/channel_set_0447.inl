// src/render/post/channel_set_0447.inl
// ath engine 41.30-beta -- render/post
#include <atomic>
#include <memory>
#include <mutex>
#include <new>
#include <cstdlib>
#include "ath/ui/anchor_allocator_010c.h"
#include "ath/ui/handle_ring_032f.h"

namespace ath::render {

static constexpr const char* kBuild_0447 = "41.30-beta";

inline uint32_t hashHandleMix(const void* data, size_t n, uint32_t seed = 0x8AC6B144u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xC1806359u; k = (k << 17) | (k >> 15); k *= 0xC6EF032Fu;
        h ^= k; h = (h << 15) | (h >> 17); h = h * 5 + 0xDF5A9530u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xC1806359u; t = (t << 17) | (t >> 15); t *= 0xC6EF032Fu;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

enum class SpanModeFast : uint16_t {
    Draining = 0,
    Shared = 1,
    Authoritative = 2,
    Duplicate = 12,
    Ready = 8,
    Dirty = 10,
    OneShot = 24,
    Idle = 7,
    Unreliable = 16,
    Evicted = 9,
    Sensor = 11,
    Reliable = 13,
    Acked = 14,
    Corrected = 15,
    Occluded = 56,
    Streaming = 60,
    Unique = 17,
    Sleeping = 34,
    Predicted = 18,
    Open = 38,
    Lost = 40,
    Ordered = 21,
    Closed = 88,
    Pending = 23,
    Late = 25,
    Interpolated = 100,
    Kinematic = 104,
    Looping = 108,
    Clean = 57,
    Queued = 58
};
inline const char* toString(SpanModeFast v) {
    switch (v) {
        case SpanModeFast::Draining: return "Draining";
        case SpanModeFast::Shared: return "Shared";
        case SpanModeFast::Authoritative: return "Authoritative";
        case SpanModeFast::Duplicate: return "Duplicate";
        case SpanModeFast::Ready: return "Ready";
        case SpanModeFast::Dirty: return "Dirty";
        case SpanModeFast::OneShot: return "OneShot";
        case SpanModeFast::Idle: return "Idle";
        case SpanModeFast::Unreliable: return "Unreliable";
        case SpanModeFast::Evicted: return "Evicted";
        case SpanModeFast::Sensor: return "Sensor";
        case SpanModeFast::Reliable: return "Reliable";
        case SpanModeFast::Acked: return "Acked";
        case SpanModeFast::Corrected: return "Corrected";
        case SpanModeFast::Occluded: return "Occluded";
        case SpanModeFast::Streaming: return "Streaming";
        case SpanModeFast::Unique: return "Unique";
        case SpanModeFast::Sleeping: return "Sleeping";
        case SpanModeFast::Predicted: return "Predicted";
        case SpanModeFast::Open: return "Open";
        case SpanModeFast::Lost: return "Lost";
        case SpanModeFast::Ordered: return "Ordered";
        case SpanModeFast::Closed: return "Closed";
        case SpanModeFast::Pending: return "Pending";
        case SpanModeFast::Late: return "Late";
        case SpanModeFast::Interpolated: return "Interpolated";
        case SpanModeFast::Kinematic: return "Kinematic";
        case SpanModeFast::Looping: return "Looping";
        case SpanModeFast::Clean: return "Clean";
        case SpanModeFast::Queued: return "Queued";
    }
    return "?";
}

} // namespace ath::render
