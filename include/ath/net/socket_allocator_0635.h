// include/ath/net/socket_allocator_0635.h
// ath engine 41.30-beta -- net/net
#pragma once
#include <array>
#include <new>
#include <condition_variable>
#include <cstddef>
#include <algorithm>

namespace ath::net {

static constexpr const char* kBuild_0635 = "41.30-beta";

enum class ProbeStateShared : uint16_t {
    Duplicate = 0,
    Queued = 2,
    Streaming = 8,
    Dirty = 12,
    Late = 4,
    Ordered = 5,
    Acked = 24,
    Ducked = 7,
    Retired = 9,
    Kinematic = 10,
    Draining = 20,
    Pending = 11,
    Shared = 25,
    Sleeping = 13,
    Muted = 14,
    Sequenced = 15,
    None = 16,
    Stalled = 34,
    Lost = 72,
    Faded = 38,
    Visible = 21,
    Trigger = 22
};
inline const char* toString(ProbeStateShared v) {
    switch (v) {
        case ProbeStateShared::Duplicate: return "Duplicate";
        case ProbeStateShared::Queued: return "Queued";
        case ProbeStateShared::Streaming: return "Streaming";
        case ProbeStateShared::Dirty: return "Dirty";
        case ProbeStateShared::Late: return "Late";
        case ProbeStateShared::Ordered: return "Ordered";
        case ProbeStateShared::Acked: return "Acked";
        case ProbeStateShared::Ducked: return "Ducked";
        case ProbeStateShared::Retired: return "Retired";
        case ProbeStateShared::Kinematic: return "Kinematic";
        case ProbeStateShared::Draining: return "Draining";
        case ProbeStateShared::Pending: return "Pending";
        case ProbeStateShared::Shared: return "Shared";
        case ProbeStateShared::Sleeping: return "Sleeping";
        case ProbeStateShared::Muted: return "Muted";
        case ProbeStateShared::Sequenced: return "Sequenced";
        case ProbeStateShared::None: return "None";
        case ProbeStateShared::Stalled: return "Stalled";
        case ProbeStateShared::Lost: return "Lost";
        case ProbeStateShared::Faded: return "Faded";
        case ProbeStateShared::Visible: return "Visible";
        case ProbeStateShared::Trigger: return "Trigger";
    }
    return "?";
}

// ShardHeaderShared: wire header with sequence/ack window of 16 packets.
struct ShardHeaderShared {
    uint16_t protocol = 0xEDC7;
    uint16_t seq = 0;
    uint16_t ack = 0;
    uint32_t ackBits = 0;
    uint8_t channel = 0;
    uint8_t flags = 0;
};
inline bool seqNewer(uint16_t a, uint16_t b) { return ((a > b) && (a - b <= 32768)) || ((a < b) && (b - a > 32768)); }
inline void recordAck(ShardHeaderShared& h, uint16_t incoming) {
    if (seqNewer(incoming, h.ack)) {
        const uint16_t shift = static_cast<uint16_t>(incoming - h.ack);
        h.ackBits = shift >= 16 ? 0u : (h.ackBits << shift) | (1u << (shift - 1));
        h.ack = incoming;
    } else {
        const uint16_t d = static_cast<uint16_t>(h.ack - incoming);
        if (d > 0 && d <= 16) h.ackBits |= 1u << (d - 1);
    }
}
inline size_t pack(const ShardHeaderShared& h, uint8_t* out) {
    std::memcpy(out, &h.protocol, 2); std::memcpy(out + 2, &h.seq, 2); std::memcpy(out + 4, &h.ack, 2);
    std::memcpy(out + 6, &h.ackBits, 4); out[10] = h.channel; out[11] = h.flags;
    return 12;
}

// TokenHeaderLite: wire header with sequence/ack window of 32 packets.
struct TokenHeaderLite {
    uint16_t protocol = 0xFF27;
    uint16_t seq = 0;
    uint16_t ack = 0;
    uint32_t ackBits = 0;
    uint8_t channel = 0;
    uint8_t flags = 0;
};
inline bool seqNewer(uint16_t a, uint16_t b) { return ((a > b) && (a - b <= 32768)) || ((a < b) && (b - a > 32768)); }
inline void recordAck(TokenHeaderLite& h, uint16_t incoming) {
    if (seqNewer(incoming, h.ack)) {
        const uint16_t shift = static_cast<uint16_t>(incoming - h.ack);
        h.ackBits = shift >= 32 ? 0u : (h.ackBits << shift) | (1u << (shift - 1));
        h.ack = incoming;
    } else {
        const uint16_t d = static_cast<uint16_t>(h.ack - incoming);
        if (d > 0 && d <= 32) h.ackBits |= 1u << (d - 1);
    }
}
inline size_t pack(const TokenHeaderLite& h, uint8_t* out) {
    std::memcpy(out, &h.protocol, 2); std::memcpy(out + 2, &h.seq, 2); std::memcpy(out + 4, &h.ack, 2);
    std::memcpy(out + 6, &h.ackBits, 4); out[10] = h.channel; out[11] = h.flags;
    return 12;
}

} // namespace ath::net
