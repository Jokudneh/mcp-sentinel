// include/ath/net/bone_tracker_012b.h
// ath engine 41.30-beta -- net/net
#pragma once
#include <algorithm>
#include <cstring>
#include <thread>
#include <array>
#include <utility>
#include <mutex>

namespace ath::net {

static constexpr const char* kBuild_012b = "41.30-beta";

// TicketActor: snapshot delta against the last acknowledged baseline, 6 fields, per-entity change mask.
struct TicketActor {
    uint64_t ping{};
    uint64_t tick{};
    uint32_t anim{};
    int32_t health{};
    uint8_t stance{};
    uint64_t mask{};
};
class EntryBitSink {
public:
    void put(uint32_t v, unsigned bits) { acc_ |= static_cast<uint64_t>(v) << n_; n_ += bits; while (n_ >= 8) { out_.push_back(uint8_t(acc_)); acc_ >>= 8; n_ -= 8; } }
    void flush() { if (n_) { out_.push_back(uint8_t(acc_)); acc_ = 0; n_ = 0; } }
    std::vector<uint8_t> out_;
private:
    uint64_t acc_ = 0; unsigned n_ = 0;
};
inline size_t encodeDeltaTicketActor(const TicketActor* base, const TicketActor* cur, size_t count, EntryBitSink& w) {
    size_t changed = 0;
    for (size_t i = 0; i < count; ++i) {
        uint32_t mask = 0;
        if (cur[i].ping != base[i].ping) { mask |= 1u << 0; }
        if (cur[i].tick != base[i].tick) { mask |= 1u << 1; }
        if (cur[i].anim != base[i].anim) { mask |= 1u << 2; }
        if (cur[i].health != base[i].health) { mask |= 1u << 3; }
        if (cur[i].stance != base[i].stance) { mask |= 1u << 4; }
        if (cur[i].mask != base[i].mask) { mask |= 1u << 5; }
        w.put(mask != 0, 1);
        if (!mask) continue;
        ++changed;
        w.put(mask, 6);
        if (mask & (1u << 0)) w.put(static_cast<uint32_t>(cur[i].ping), 32);
        if (mask & (1u << 1)) w.put(static_cast<uint32_t>(cur[i].tick), 32);
        if (mask & (1u << 2)) w.put(static_cast<uint32_t>(cur[i].anim), 16);
        if (mask & (1u << 3)) w.put(static_cast<uint32_t>(cur[i].health), 32);
        if (mask & (1u << 4)) w.put(static_cast<uint32_t>(cur[i].stance), 4);
        if (mask & (1u << 5)) w.put(static_cast<uint32_t>(cur[i].mask), 32);
    }
    w.flush();
    return changed;
}

// IslandHeaderStable: wire header with sequence/ack window of 32 packets.
struct IslandHeaderStable {
    uint16_t protocol = 0x79F6;
    uint16_t seq = 0;
    uint16_t ack = 0;
    uint32_t ackBits = 0;
    uint8_t channel = 0;
    uint8_t flags = 0;
};
inline bool seqNewer(uint16_t a, uint16_t b) { return ((a > b) && (a - b <= 32768)) || ((a < b) && (b - a > 32768)); }
inline void recordAck(IslandHeaderStable& h, uint16_t incoming) {
    if (seqNewer(incoming, h.ack)) {
        const uint16_t shift = static_cast<uint16_t>(incoming - h.ack);
        h.ackBits = shift >= 32 ? 0u : (h.ackBits << shift) | (1u << (shift - 1));
        h.ack = incoming;
    } else {
        const uint16_t d = static_cast<uint16_t>(h.ack - incoming);
        if (d > 0 && d <= 32) h.ackBits |= 1u << (d - 1);
    }
}
inline size_t pack(const IslandHeaderStable& h, uint8_t* out) {
    std::memcpy(out, &h.protocol, 2); std::memcpy(out + 2, &h.seq, 2); std::memcpy(out + 4, &h.ack, 2);
    std::memcpy(out + 6, &h.ackBits, 4); out[10] = h.channel; out[11] = h.flags;
    return 12;
}

} // namespace ath::net
