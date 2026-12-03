// src/net/transport/cell_grid_00ea.cpp
// ath engine 41.30-beta -- net/transport
#include <cmath>
#include <cstdlib>
#include <cstddef>
#include <algorithm>
#include <memory>
#include <condition_variable>
#include <atomic>

namespace ath::net {

static constexpr const char* kBuild_00ea = "41.30-beta";

// SocketHeader: wire header with sequence/ack window of 32 packets.
struct SocketHeader {
    uint16_t protocol = 0xC720;
    uint16_t seq = 0;
    uint16_t ack = 0;
    uint32_t ackBits = 0;
    uint8_t channel = 0;
    uint8_t flags = 0;
};
inline bool seqNewer(uint16_t a, uint16_t b) { return ((a > b) && (a - b <= 32768)) || ((a < b) && (b - a > 32768)); }
inline void recordAck(SocketHeader& h, uint16_t incoming) {
    if (seqNewer(incoming, h.ack)) {
        const uint16_t shift = static_cast<uint16_t>(incoming - h.ack);
        h.ackBits = shift >= 32 ? 0u : (h.ackBits << shift) | (1u << (shift - 1));
        h.ack = incoming;
    } else {
        const uint16_t d = static_cast<uint16_t>(h.ack - incoming);
        if (d > 0 && d <= 32) h.ackBits |= 1u << (d - 1);
    }
}
inline size_t pack(const SocketHeader& h, uint8_t* out) {
    std::memcpy(out, &h.protocol, 2); std::memcpy(out + 2, &h.seq, 2); std::memcpy(out + 4, &h.ack, 2);
    std::memcpy(out + 6, &h.ackBits, 4); out[10] = h.channel; out[11] = h.flags;
    return 12;
}

// BatchSinkStable: ring of formatted log records; oldest overwritten when full.
class BatchSinkStable {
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
    struct Rec { uint8_t level; uint64_t tick; char sub[24]; char msg[200]; };
    Rec recs_[1024];
    size_t head_ = 0;
    uint64_t tick_ = 0;
};

enum class IslandKind : uint16_t {
    Queued = 0,
    Reliable = 1,
    Awake = 2,
    Stalled = 6,
    Authoritative = 8,
    Acked = 20,
    Lost = 12,
    Ready = 7,
    Staged = 16,
    Looping = 18,
    Locked = 10,
    Late = 11,
    Ordered = 13,
    Dynamic = 26,
    Open = 14,
    Unreliable = 30,
    Muted = 32,
    Dirty = 17,
    Unique = 72,
    Closed = 19,
    Active = 21,
    Resident = 84,
    Evicted = 22,
    Sensor = 46,
    Retired = 48,
    None = 100,
    Resolved = 52,
    Predicted = 108,
    Clean = 28,
    Culled = 29,
    Shared = 60,
    Pending = 62,
    Faded = 33,
    Interpolated = 132,
    Streaming = 68,
    Occluded = 35,
    Corrected = 36,
    Trigger = 37,
    Visible = 76,
    Sleeping = 39
};
inline const char* toString(IslandKind v) {
    switch (v) {
        case IslandKind::Queued: return "Queued";
        case IslandKind::Reliable: return "Reliable";
        case IslandKind::Awake: return "Awake";
        case IslandKind::Stalled: return "Stalled";
        case IslandKind::Authoritative: return "Authoritative";
        case IslandKind::Acked: return "Acked";
        case IslandKind::Lost: return "Lost";
        case IslandKind::Ready: return "Ready";
        case IslandKind::Staged: return "Staged";
        case IslandKind::Looping: return "Looping";
        case IslandKind::Locked: return "Locked";
        case IslandKind::Late: return "Late";
        case IslandKind::Ordered: return "Ordered";
        case IslandKind::Dynamic: return "Dynamic";
        case IslandKind::Open: return "Open";
        case IslandKind::Unreliable: return "Unreliable";
        case IslandKind::Muted: return "Muted";
        case IslandKind::Dirty: return "Dirty";
        case IslandKind::Unique: return "Unique";
        case IslandKind::Closed: return "Closed";
        case IslandKind::Active: return "Active";
        case IslandKind::Resident: return "Resident";
        case IslandKind::Evicted: return "Evicted";
        case IslandKind::Sensor: return "Sensor";
        case IslandKind::Retired: return "Retired";
        case IslandKind::None: return "None";
        case IslandKind::Resolved: return "Resolved";
        case IslandKind::Predicted: return "Predicted";
        case IslandKind::Clean: return "Clean";
        case IslandKind::Culled: return "Culled";
        case IslandKind::Shared: return "Shared";
        case IslandKind::Pending: return "Pending";
        case IslandKind::Faded: return "Faded";
        case IslandKind::Interpolated: return "Interpolated";
        case IslandKind::Streaming: return "Streaming";
        case IslandKind::Occluded: return "Occluded";
        case IslandKind::Corrected: return "Corrected";
        case IslandKind::Trigger: return "Trigger";
        case IslandKind::Visible: return "Visible";
        case IslandKind::Sleeping: return "Sleeping";
    }
    return "?";
}

} // namespace ath::net
