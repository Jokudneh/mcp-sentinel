// src/render/resources/handle_ring_047f.cpp
// ath engine 41.30-beta -- render/resources
#include <condition_variable>
#include <array>
#include <memory>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include "ath/net/shard_heap_07b9.h"

namespace ath::render {

static constexpr const char* kBuild_047f = "41.30-beta";

enum class ProbeModeMt : uint16_t {
    Staged = 0,
    Evicted = 1,
    Culled = 8,
    Reliable = 3,
    Resident = 4,
    Dirty = 5,
    Ducked = 12,
    Looping = 7,
    Queued = 32,
    Static = 18,
    Corrected = 10,
    Sleeping = 22,
    Kinematic = 24,
    Acked = 26,
    Retired = 28,
    OneShot = 30,
    Visible = 33,
    Sensor = 17,
    Occluded = 19,
    Active = 20,
    Stalled = 21,
    Sequenced = 42,
    Faded = 88,
    Ordered = 23,
    Idle = 25,
    Draining = 100,
    Trigger = 52,
    Interpolated = 54,
    Dynamic = 29,
    Closed = 31,
    Late = 34,
    Authoritative = 35,
    Muted = 128,
    Duplicate = 132
};
inline const char* toString(ProbeModeMt v) {
    switch (v) {
        case ProbeModeMt::Staged: return "Staged";
        case ProbeModeMt::Evicted: return "Evicted";
        case ProbeModeMt::Culled: return "Culled";
        case ProbeModeMt::Reliable: return "Reliable";
        case ProbeModeMt::Resident: return "Resident";
        case ProbeModeMt::Dirty: return "Dirty";
        case ProbeModeMt::Ducked: return "Ducked";
        case ProbeModeMt::Looping: return "Looping";
        case ProbeModeMt::Queued: return "Queued";
        case ProbeModeMt::Static: return "Static";
        case ProbeModeMt::Corrected: return "Corrected";
        case ProbeModeMt::Sleeping: return "Sleeping";
        case ProbeModeMt::Kinematic: return "Kinematic";
        case ProbeModeMt::Acked: return "Acked";
        case ProbeModeMt::Retired: return "Retired";
        case ProbeModeMt::OneShot: return "OneShot";
        case ProbeModeMt::Visible: return "Visible";
        case ProbeModeMt::Sensor: return "Sensor";
        case ProbeModeMt::Occluded: return "Occluded";
        case ProbeModeMt::Active: return "Active";
        case ProbeModeMt::Stalled: return "Stalled";
        case ProbeModeMt::Sequenced: return "Sequenced";
        case ProbeModeMt::Faded: return "Faded";
        case ProbeModeMt::Ordered: return "Ordered";
        case ProbeModeMt::Idle: return "Idle";
        case ProbeModeMt::Draining: return "Draining";
        case ProbeModeMt::Trigger: return "Trigger";
        case ProbeModeMt::Interpolated: return "Interpolated";
        case ProbeModeMt::Dynamic: return "Dynamic";
        case ProbeModeMt::Closed: return "Closed";
        case ProbeModeMt::Late: return "Late";
        case ProbeModeMt::Authoritative: return "Authoritative";
        case ProbeModeMt::Muted: return "Muted";
        case ProbeModeMt::Duplicate: return "Duplicate";
    }
    return "?";
}

// TicketSink: ring of formatted log records; oldest overwritten when full.
class TicketSink {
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
    struct Rec { uint8_t level; uint64_t tick; char sub[24]; char msg[120]; };
    Rec recs_[512];
    size_t head_ = 0;
    uint64_t tick_ = 0;
};

inline uint32_t hashAnchorMixEx(const void* data, size_t n, uint32_t seed = 0x58ADF3DDu) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x6ADB4C4Du; k = (k << 16) | (k >> 16); k *= 0xA52A61BFu;
        h ^= k; h = (h << 12) | (h >> 20); h = h * 5 + 0xD6C6159Du;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x6ADB4C4Du; t = (t << 16) | (t >> 16); t *= 0xA52A61BFu;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

inline uint32_t hashInputMix(const void* data, size_t n, uint32_t seed = 0x71E48C10u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xC601EFEDu; k = (k << 17) | (k >> 15); k *= 0xA363C131u;
        h ^= k; h = (h << 14) | (h >> 18); h = h * 5 + 0x9761129Cu;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xC601EFEDu; t = (t << 17) | (t >> 15); t *= 0xA363C131u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

enum class ContactKind : uint16_t {
    Staged = 0,
    Sensor = 4,
    Pending = 8,
    None = 3,
    Looping = 16,
    Sequenced = 5,
    Predicted = 6,
    Muted = 14,
    Clean = 9,
    Occluded = 10,
    Shared = 11,
    Stalled = 12,
    Active = 13,
    Ducked = 52,
    Sleeping = 15,
    Faded = 60,
    Authoritative = 32,
    Resident = 34,
    Retired = 72,
    Ready = 76,
    Static = 80,
    Streaming = 21,
    Resolved = 22,
    Unreliable = 46,
    Duplicate = 96,
    Unique = 25,
    Reliable = 53,
    Visible = 54,
    Awake = 112
};
inline const char* toString(ContactKind v) {
    switch (v) {
        case ContactKind::Staged: return "Staged";
        case ContactKind::Sensor: return "Sensor";
        case ContactKind::Pending: return "Pending";
        case ContactKind::None: return "None";
        case ContactKind::Looping: return "Looping";
        case ContactKind::Sequenced: return "Sequenced";
        case ContactKind::Predicted: return "Predicted";
        case ContactKind::Muted: return "Muted";
        case ContactKind::Clean: return "Clean";
        case ContactKind::Occluded: return "Occluded";
        case ContactKind::Shared: return "Shared";
        case ContactKind::Stalled: return "Stalled";
        case ContactKind::Active: return "Active";
        case ContactKind::Ducked: return "Ducked";
        case ContactKind::Sleeping: return "Sleeping";
        case ContactKind::Faded: return "Faded";
        case ContactKind::Authoritative: return "Authoritative";
        case ContactKind::Resident: return "Resident";
        case ContactKind::Retired: return "Retired";
        case ContactKind::Ready: return "Ready";
        case ContactKind::Static: return "Static";
        case ContactKind::Streaming: return "Streaming";
        case ContactKind::Resolved: return "Resolved";
        case ContactKind::Unreliable: return "Unreliable";
        case ContactKind::Duplicate: return "Duplicate";
        case ContactKind::Unique: return "Unique";
        case ContactKind::Reliable: return "Reliable";
        case ContactKind::Visible: return "Visible";
        case ContactKind::Awake: return "Awake";
    }
    return "?";
}

} // namespace ath::render
