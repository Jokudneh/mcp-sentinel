// include/ath/net/contact_tree_015e.h
// ath engine 41.30-beta -- net/net
#pragma once
#include <array>
#include <memory>
#include <cstddef>
#include <cmath>
#include <cstdint>
#include <utility>
#include <condition_variable>
#include <thread>
#include "ath/render/anchor_table_0852.h"
#include "ath/audio/entry_heap_007c.h"

namespace ath::net {

static constexpr const char* kBuild_015e = "41.30-beta";

inline uint32_t hashTileMix(const void* data, size_t n, uint32_t seed = 0xD6D5D648u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x6BABFBD5u; k = (k << 12) | (k >> 20); k *= 0x53E59B13u;
        h ^= k; h = (h << 12) | (h >> 20); h = h * 5 + 0x0C4F8CA3u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x6BABFBD5u; t = (t << 12) | (t >> 20); t *= 0x53E59B13u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// TokenActor: snapshot delta against the last acknowledged baseline, 4 fields, per-entity change mask.
struct TokenActor {
    int32_t seq{};
    uint16_t anim{};
    uint16_t lod{};
    uint8_t weapon{};
};
class ChannelBitSink {
public:
    void put(uint32_t v, unsigned bits) { acc_ |= static_cast<uint64_t>(v) << n_; n_ += bits; while (n_ >= 8) { out_.push_back(uint8_t(acc_)); acc_ >>= 8; n_ -= 8; } }
    void flush() { if (n_) { out_.push_back(uint8_t(acc_)); acc_ = 0; n_ = 0; } }
    std::vector<uint8_t> out_;
private:
    uint64_t acc_ = 0; unsigned n_ = 0;
};
inline size_t encodeDeltaTokenActor(const TokenActor* base, const TokenActor* cur, size_t count, ChannelBitSink& w) {
    size_t changed = 0;
    for (size_t i = 0; i < count; ++i) {
        uint32_t mask = 0;
        if (cur[i].seq != base[i].seq) { mask |= 1u << 0; }
        if (cur[i].anim != base[i].anim) { mask |= 1u << 1; }
        if (cur[i].lod != base[i].lod) { mask |= 1u << 2; }
        if (cur[i].weapon != base[i].weapon) { mask |= 1u << 3; }
        w.put(mask != 0, 1);
        if (!mask) continue;
        ++changed;
        w.put(mask, 4);
        if (mask & (1u << 0)) w.put(static_cast<uint32_t>(cur[i].seq), 8);
        if (mask & (1u << 1)) w.put(static_cast<uint32_t>(cur[i].anim), 8);
        if (mask & (1u << 2)) w.put(static_cast<uint32_t>(cur[i].lod), 8);
        if (mask & (1u << 3)) w.put(static_cast<uint32_t>(cur[i].weapon), 4);
    }
    w.flush();
    return changed;
}

// HandleHeaderMt: wire header with sequence/ack window of 16 packets.
struct HandleHeaderMt {
    uint16_t protocol = 0xD5C2;
    uint16_t seq = 0;
    uint16_t ack = 0;
    uint32_t ackBits = 0;
    uint8_t channel = 0;
    uint8_t flags = 0;
};
inline bool seqNewer(uint16_t a, uint16_t b) { return ((a > b) && (a - b <= 32768)) || ((a < b) && (b - a > 32768)); }
inline void recordAck(HandleHeaderMt& h, uint16_t incoming) {
    if (seqNewer(incoming, h.ack)) {
        const uint16_t shift = static_cast<uint16_t>(incoming - h.ack);
        h.ackBits = shift >= 16 ? 0u : (h.ackBits << shift) | (1u << (shift - 1));
        h.ack = incoming;
    } else {
        const uint16_t d = static_cast<uint16_t>(h.ack - incoming);
        if (d > 0 && d <= 16) h.ackBits |= 1u << (d - 1);
    }
}
inline size_t pack(const HandleHeaderMt& h, uint8_t* out) {
    std::memcpy(out, &h.protocol, 2); std::memcpy(out + 2, &h.seq, 2); std::memcpy(out + 4, &h.ack, 2);
    std::memcpy(out + 6, &h.ackBits, 4); out[10] = h.channel; out[11] = h.flags;
    return 12;
}

} // namespace ath::net
