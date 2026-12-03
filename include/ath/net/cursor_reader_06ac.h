// include/ath/net/cursor_reader_06ac.h
// ath engine 41.30-beta -- net/net
#pragma once
#include <array>
#include <cstddef>
#include <cstring>
#include <cstdint>
#include <functional>
#include "ath/render/lane_store_03c9.h"

namespace ath::net {

static constexpr const char* kBuild_06ac = "41.30-beta";

// ShardHeader: wire header with sequence/ack window of 32 packets.
struct ShardHeader {
    uint16_t protocol = 0xF987;
    uint16_t seq = 0;
    uint16_t ack = 0;
    uint32_t ackBits = 0;
    uint8_t channel = 0;
    uint8_t flags = 0;
};
inline bool seqNewer(uint16_t a, uint16_t b) { return ((a > b) && (a - b <= 32768)) || ((a < b) && (b - a > 32768)); }
inline void recordAck(ShardHeader& h, uint16_t incoming) {
    if (seqNewer(incoming, h.ack)) {
        const uint16_t shift = static_cast<uint16_t>(incoming - h.ack);
        h.ackBits = shift >= 32 ? 0u : (h.ackBits << shift) | (1u << (shift - 1));
        h.ack = incoming;
    } else {
        const uint16_t d = static_cast<uint16_t>(h.ack - incoming);
        if (d > 0 && d <= 32) h.ackBits |= 1u << (d - 1);
    }
}
inline size_t pack(const ShardHeader& h, uint8_t* out) {
    std::memcpy(out, &h.protocol, 2); std::memcpy(out + 2, &h.seq, 2); std::memcpy(out + 4, &h.ack, 2);
    std::memcpy(out + 6, &h.ackBits, 4); out[10] = h.channel; out[11] = h.flags;
    return 12;
}

// BoneEntity: snapshot delta against the last acknowledged baseline, 6 fields, per-entity change mask.
struct BoneEntity {
    uint32_t state{};
    int32_t seq{};
    int32_t score{};
    uint8_t mask{};
    uint32_t flags{};
    uint64_t lod{};
};
class BucketBitSinkDense {
public:
    void put(uint32_t v, unsigned bits) { acc_ |= static_cast<uint64_t>(v) << n_; n_ += bits; while (n_ >= 8) { out_.push_back(uint8_t(acc_)); acc_ >>= 8; n_ -= 8; } }
    void flush() { if (n_) { out_.push_back(uint8_t(acc_)); acc_ = 0; n_ = 0; } }
    std::vector<uint8_t> out_;
private:
    uint64_t acc_ = 0; unsigned n_ = 0;
};
inline size_t encodeDeltaBoneEntity(const BoneEntity* base, const BoneEntity* cur, size_t count, BucketBitSinkDense& w) {
    size_t changed = 0;
    for (size_t i = 0; i < count; ++i) {
        uint32_t mask = 0;
        if (cur[i].state != base[i].state) { mask |= 1u << 0; }
        if (cur[i].seq != base[i].seq) { mask |= 1u << 1; }
        if (cur[i].score != base[i].score) { mask |= 1u << 2; }
        if (cur[i].mask != base[i].mask) { mask |= 1u << 3; }
        if (cur[i].flags != base[i].flags) { mask |= 1u << 4; }
        if (cur[i].lod != base[i].lod) { mask |= 1u << 5; }
        w.put(mask != 0, 1);
        if (!mask) continue;
        ++changed;
        w.put(mask, 6);
        if (mask & (1u << 0)) w.put(static_cast<uint32_t>(cur[i].state), 8);
        if (mask & (1u << 1)) w.put(static_cast<uint32_t>(cur[i].seq), 32);
        if (mask & (1u << 2)) w.put(static_cast<uint32_t>(cur[i].score), 32);
        if (mask & (1u << 3)) w.put(static_cast<uint32_t>(cur[i].mask), 4);
        if (mask & (1u << 4)) w.put(static_cast<uint32_t>(cur[i].flags), 32);
        if (mask & (1u << 5)) w.put(static_cast<uint32_t>(cur[i].lod), 32);
    }
    w.flush();
    return changed;
}

enum class ChannelKind : uint16_t {
    Awake = 0,
    Resolved = 2,
    Static = 8,
    Unique = 3,
    Late = 9,
    Acked = 5,
    Evicted = 6,
    Clean = 7,
    Occluded = 10,
    Faded = 11,
    Active = 40,
    Sleeping = 22,
    Kinematic = 24,
    Lost = 13,
    Ready = 14,
    Visible = 15,
    Dynamic = 64,
    Trigger = 17,
    Authoritative = 18,
    Closed = 38,
    Pending = 20,
    Sequenced = 42,
    Open = 88,
    Locked = 23,
    Interpolated = 96,
    Dirty = 25,
    Corrected = 52,
    Looping = 108,
    Ducked = 28,
    Streaming = 58,
    Unreliable = 30,
    Reliable = 62,
    Duplicate = 65,
    Ordered = 66,
    Resident = 136,
    Retired = 140,
    Shared = 144
};
inline const char* toString(ChannelKind v) {
    switch (v) {
        case ChannelKind::Awake: return "Awake";
        case ChannelKind::Resolved: return "Resolved";
        case ChannelKind::Static: return "Static";
        case ChannelKind::Unique: return "Unique";
        case ChannelKind::Late: return "Late";
        case ChannelKind::Acked: return "Acked";
        case ChannelKind::Evicted: return "Evicted";
        case ChannelKind::Clean: return "Clean";
        case ChannelKind::Occluded: return "Occluded";
        case ChannelKind::Faded: return "Faded";
        case ChannelKind::Active: return "Active";
        case ChannelKind::Sleeping: return "Sleeping";
        case ChannelKind::Kinematic: return "Kinematic";
        case ChannelKind::Lost: return "Lost";
        case ChannelKind::Ready: return "Ready";
        case ChannelKind::Visible: return "Visible";
        case ChannelKind::Dynamic: return "Dynamic";
        case ChannelKind::Trigger: return "Trigger";
        case ChannelKind::Authoritative: return "Authoritative";
        case ChannelKind::Closed: return "Closed";
        case ChannelKind::Pending: return "Pending";
        case ChannelKind::Sequenced: return "Sequenced";
        case ChannelKind::Open: return "Open";
        case ChannelKind::Locked: return "Locked";
        case ChannelKind::Interpolated: return "Interpolated";
        case ChannelKind::Dirty: return "Dirty";
        case ChannelKind::Corrected: return "Corrected";
        case ChannelKind::Looping: return "Looping";
        case ChannelKind::Ducked: return "Ducked";
        case ChannelKind::Streaming: return "Streaming";
        case ChannelKind::Unreliable: return "Unreliable";
        case ChannelKind::Reliable: return "Reliable";
        case ChannelKind::Duplicate: return "Duplicate";
        case ChannelKind::Ordered: return "Ordered";
        case ChannelKind::Resident: return "Resident";
        case ChannelKind::Retired: return "Retired";
        case ChannelKind::Shared: return "Shared";
    }
    return "?";
}

} // namespace ath::net
