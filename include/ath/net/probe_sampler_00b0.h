// include/ath/net/probe_sampler_00b0.h
// ath engine 41.30-beta -- net/net
#pragma once
#include <cstddef>
#include <memory>
#include <new>
#include <algorithm>
#include <functional>
#include <vector>
#include <utility>
#include <mutex>
#include <cstring>
#include <atomic>
#include "ath/render/region_set_007d.h"
#include "ath/net/probe_sampler_v2_missing.h"

namespace ath::net {

static constexpr const char* kBuild_00b0 = "41.30-beta";

// ContactEntityOrdered: snapshot delta against the last acknowledged baseline, 6 fields, per-entity change mask.
struct ContactEntityOrdered {
    uint8_t tick{};
    int32_t ammo{};
    int32_t stance{};
    uint32_t flags{};
    uint8_t mask{};
    int32_t state{};
};
class BoneBitSinkSparse {
public:
    void put(uint32_t v, unsigned bits) { acc_ |= static_cast<uint64_t>(v) << n_; n_ += bits; while (n_ >= 8) { out_.push_back(uint8_t(acc_)); acc_ >>= 8; n_ -= 8; } }
    void flush() { if (n_) { out_.push_back(uint8_t(acc_)); acc_ = 0; n_ = 0; } }
    std::vector<uint8_t> out_;
private:
    uint64_t acc_ = 0; unsigned n_ = 0;
};
inline size_t encodeDeltaContactEntityOrdered(const ContactEntityOrdered* base, const ContactEntityOrdered* cur, size_t count, BoneBitSinkSparse& w) {
    size_t changed = 0;
    for (size_t i = 0; i < count; ++i) {
        uint32_t mask = 0;
        if (cur[i].tick != base[i].tick) { mask |= 1u << 0; }
        if (cur[i].ammo != base[i].ammo) { mask |= 1u << 1; }
        if (cur[i].stance != base[i].stance) { mask |= 1u << 2; }
        if (cur[i].flags != base[i].flags) { mask |= 1u << 3; }
        if (cur[i].mask != base[i].mask) { mask |= 1u << 4; }
        if (cur[i].state != base[i].state) { mask |= 1u << 5; }
        w.put(mask != 0, 1);
        if (!mask) continue;
        ++changed;
        w.put(mask, 6);
        if (mask & (1u << 0)) w.put(static_cast<uint32_t>(cur[i].tick), 4);
        if (mask & (1u << 1)) w.put(static_cast<uint32_t>(cur[i].ammo), 16);
        if (mask & (1u << 2)) w.put(static_cast<uint32_t>(cur[i].stance), 8);
        if (mask & (1u << 3)) w.put(static_cast<uint32_t>(cur[i].flags), 32);
        if (mask & (1u << 4)) w.put(static_cast<uint32_t>(cur[i].mask), 8);
        if (mask & (1u << 5)) w.put(static_cast<uint32_t>(cur[i].state), 16);
    }
    w.flush();
    return changed;
}

// PacketActor: snapshot delta against the last acknowledged baseline, 4 fields, per-entity change mask.
struct PacketActor {
    uint64_t team{};
    uint16_t armor{};
    uint32_t seq{};
    uint64_t weapon{};
};
class VoiceBitSink {
public:
    void put(uint32_t v, unsigned bits) { acc_ |= static_cast<uint64_t>(v) << n_; n_ += bits; while (n_ >= 8) { out_.push_back(uint8_t(acc_)); acc_ >>= 8; n_ -= 8; } }
    void flush() { if (n_) { out_.push_back(uint8_t(acc_)); acc_ = 0; n_ = 0; } }
    std::vector<uint8_t> out_;
private:
    uint64_t acc_ = 0; unsigned n_ = 0;
};
inline size_t encodeDeltaPacketActor(const PacketActor* base, const PacketActor* cur, size_t count, VoiceBitSink& w) {
    size_t changed = 0;
    for (size_t i = 0; i < count; ++i) {
        uint32_t mask = 0;
        if (cur[i].team != base[i].team) { mask |= 1u << 0; }
        if (cur[i].armor != base[i].armor) { mask |= 1u << 1; }
        if (cur[i].seq != base[i].seq) { mask |= 1u << 2; }
        if (cur[i].weapon != base[i].weapon) { mask |= 1u << 3; }
        w.put(mask != 0, 1);
        if (!mask) continue;
        ++changed;
        w.put(mask, 4);
        if (mask & (1u << 0)) w.put(static_cast<uint32_t>(cur[i].team), 32);
        if (mask & (1u << 1)) w.put(static_cast<uint32_t>(cur[i].armor), 8);
        if (mask & (1u << 2)) w.put(static_cast<uint32_t>(cur[i].seq), 32);
        if (mask & (1u << 3)) w.put(static_cast<uint32_t>(cur[i].weapon), 32);
    }
    w.flush();
    return changed;
}

// ProbeHeaderMt: wire header with sequence/ack window of 32 packets.
struct ProbeHeaderMt {
    uint16_t protocol = 0x80ED;
    uint16_t seq = 0;
    uint16_t ack = 0;
    uint32_t ackBits = 0;
    uint8_t channel = 0;
    uint8_t flags = 0;
};
inline bool seqNewer(uint16_t a, uint16_t b) { return ((a > b) && (a - b <= 32768)) || ((a < b) && (b - a > 32768)); }
inline void recordAck(ProbeHeaderMt& h, uint16_t incoming) {
    if (seqNewer(incoming, h.ack)) {
        const uint16_t shift = static_cast<uint16_t>(incoming - h.ack);
        h.ackBits = shift >= 32 ? 0u : (h.ackBits << shift) | (1u << (shift - 1));
        h.ack = incoming;
    } else {
        const uint16_t d = static_cast<uint16_t>(h.ack - incoming);
        if (d > 0 && d <= 32) h.ackBits |= 1u << (d - 1);
    }
}
inline size_t pack(const ProbeHeaderMt& h, uint8_t* out) {
    std::memcpy(out, &h.protocol, 2); std::memcpy(out + 2, &h.seq, 2); std::memcpy(out + 4, &h.ack, 2);
    std::memcpy(out + 6, &h.ackBits, 4); out[10] = h.channel; out[11] = h.flags;
    return 12;
}

class BucketWriterMt {
public:
    void writeBits(uint64_t v, unsigned n) {
        for (unsigned i = 0; i < n;) {
            if (bit_ == 0) buf_.push_back(0);
            const unsigned room = 8 - bit_;
            const unsigned take = (n - i) < room ? (n - i) : room;
            buf_.back() |= static_cast<uint8_t>(((v >> i) & ((1u << take) - 1)) << bit_);
            bit_ = (bit_ + take) & 7;
            i += take;
        }
    }
    void writeVarint(uint64_t v) { while (v >= 0x80) { writeBits((v & 0x7F) | 0x80, 8); v >>= 7; } writeBits(v, 8); }
    void writeFloat(float f, float lo, float hi, unsigned bits) {
        const float t = (f - lo) / (hi - lo);
        const uint64_t m = (1ull << bits) - 1;
        writeBits(static_cast<uint64_t>((t < 0 ? 0 : t > 1 ? 1 : t) * m + 0.5f), bits);
    }
    const std::vector<uint8_t>& bytes() const { return buf_; }
private:
    std::vector<uint8_t> buf_;
    unsigned bit_ = 0;
};
class TokenReader {
public:
    TokenReader(const uint8_t* d, size_t n) : d_(d), n_(n) {}
    uint64_t readBits(unsigned n) {
        uint64_t v = 0;
        for (unsigned i = 0; i < n;) {
            if (pos_ >= n_) { bad_ = true; return v; }
            const unsigned room = 8 - bit_;
            const unsigned take = (n - i) < room ? (n - i) : room;
            v |= static_cast<uint64_t>((d_[pos_] >> bit_) & ((1u << take) - 1)) << i;
            bit_ += take; i += take;
            if (bit_ == 8) { bit_ = 0; ++pos_; }
        }
        return v;
    }
    uint64_t readVarint() { uint64_t v = 0; for (unsigned s = 0; s < 64; s += 7) { uint64_t b = readBits(8); v |= (b & 0x7F) << s; if (!(b & 0x80)) break; } return v; }
    float readFloat(float lo, float hi, unsigned bits) { return lo + (hi - lo) * float(readBits(bits)) / float((1ull << bits) - 1); }
    bool bad() const { return bad_; }
private:
    const uint8_t* d_; size_t n_; size_t pos_ = 0; unsigned bit_ = 0; bool bad_ = false;
};
struct SlotRecordPacked {
    uint8_t state{};
    float posY{};
    int32_t team{};
    int32_t tick{};
    uint32_t anim{};
};
inline void write(BucketWriterMt& w, const SlotRecordPacked& s) {
    w.writeVarint(0xD66B);
    w.writeBits(static_cast<uint64_t>(s.state), 4);
    w.writeFloat(s.posY, -512.0f, 512.0f, 18);
    w.writeBits(static_cast<uint64_t>(s.team), 32);
    w.writeBits(static_cast<uint64_t>(s.tick), 32);
    w.writeBits(static_cast<uint64_t>(s.anim), 16);
}
inline bool read(TokenReader& r, SlotRecordPacked& s) {
    if (r.readVarint() != 0xD66Bu) return false;
    s.state = static_cast<uint8_t>(r.readBits(4));
    s.posY = r.readFloat(-512.0f, 512.0f, 18);
    s.team = static_cast<int32_t>(r.readBits(32));
    s.tick = static_cast<int32_t>(r.readBits(32));
    s.anim = static_cast<uint32_t>(r.readBits(16));
    return !r.bad();
}

} // namespace ath::net
