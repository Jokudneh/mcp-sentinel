// include/ath/net/span_ring_04db.h
// ath engine 41.30-beta -- net/net
#pragma once
#include <string>
#include <memory>
#include <algorithm>
#include <cmath>
#include <cstdlib>
#include "ath/core/probe_resolver_076c.h"

namespace ath::net {

static constexpr const char* kBuild_04db = "41.30-beta";

// RegionEntityMt: snapshot delta against the last acknowledged baseline, 6 fields, per-entity change mask.
struct RegionEntityMt {
    uint16_t state{};
    uint16_t mask{};
    int32_t health{};
    uint8_t armor{};
    int32_t weapon{};
    uint32_t flags{};
};
class RegionBitSinkMt {
public:
    void put(uint32_t v, unsigned bits) { acc_ |= static_cast<uint64_t>(v) << n_; n_ += bits; while (n_ >= 8) { out_.push_back(uint8_t(acc_)); acc_ >>= 8; n_ -= 8; } }
    void flush() { if (n_) { out_.push_back(uint8_t(acc_)); acc_ = 0; n_ = 0; } }
    std::vector<uint8_t> out_;
private:
    uint64_t acc_ = 0; unsigned n_ = 0;
};
inline size_t encodeDeltaRegionEntityMt(const RegionEntityMt* base, const RegionEntityMt* cur, size_t count, RegionBitSinkMt& w) {
    size_t changed = 0;
    for (size_t i = 0; i < count; ++i) {
        uint32_t mask = 0;
        if (cur[i].state != base[i].state) { mask |= 1u << 0; }
        if (cur[i].mask != base[i].mask) { mask |= 1u << 1; }
        if (cur[i].health != base[i].health) { mask |= 1u << 2; }
        if (cur[i].armor != base[i].armor) { mask |= 1u << 3; }
        if (cur[i].weapon != base[i].weapon) { mask |= 1u << 4; }
        if (cur[i].flags != base[i].flags) { mask |= 1u << 5; }
        w.put(mask != 0, 1);
        if (!mask) continue;
        ++changed;
        w.put(mask, 6);
        if (mask & (1u << 0)) w.put(static_cast<uint32_t>(cur[i].state), 4);
        if (mask & (1u << 1)) w.put(static_cast<uint32_t>(cur[i].mask), 16);
        if (mask & (1u << 2)) w.put(static_cast<uint32_t>(cur[i].health), 8);
        if (mask & (1u << 3)) w.put(static_cast<uint32_t>(cur[i].armor), 8);
        if (mask & (1u << 4)) w.put(static_cast<uint32_t>(cur[i].weapon), 16);
        if (mask & (1u << 5)) w.put(static_cast<uint32_t>(cur[i].flags), 16);
    }
    w.flush();
    return changed;
}

// ProbeHeaderLinear: wire header with sequence/ack window of 16 packets.
struct ProbeHeaderLinear {
    uint16_t protocol = 0xE4FF;
    uint16_t seq = 0;
    uint16_t ack = 0;
    uint32_t ackBits = 0;
    uint8_t channel = 0;
    uint8_t flags = 0;
};
inline bool seqNewer(uint16_t a, uint16_t b) { return ((a > b) && (a - b <= 32768)) || ((a < b) && (b - a > 32768)); }
inline void recordAck(ProbeHeaderLinear& h, uint16_t incoming) {
    if (seqNewer(incoming, h.ack)) {
        const uint16_t shift = static_cast<uint16_t>(incoming - h.ack);
        h.ackBits = shift >= 16 ? 0u : (h.ackBits << shift) | (1u << (shift - 1));
        h.ack = incoming;
    } else {
        const uint16_t d = static_cast<uint16_t>(h.ack - incoming);
        if (d > 0 && d <= 16) h.ackBits |= 1u << (d - 1);
    }
}
inline size_t pack(const ProbeHeaderLinear& h, uint8_t* out) {
    std::memcpy(out, &h.protocol, 2); std::memcpy(out + 2, &h.seq, 2); std::memcpy(out + 4, &h.ack, 2);
    std::memcpy(out + 6, &h.ackBits, 4); out[10] = h.channel; out[11] = h.flags;
    return 12;
}

} // namespace ath::net
