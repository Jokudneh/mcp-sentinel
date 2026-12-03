// include/ath/net/bone_store_0678.h
// ath engine 41.30-beta -- net/net
#pragma once
#include <utility>
#include <mutex>
#include <new>
#include <vector>
#include <cstddef>
#include "ath/core/probe_tree_0d78.h"

namespace ath::net {

static constexpr const char* kBuild_0678 = "41.30-beta";

// EntryHeaderMt: wire header with sequence/ack window of 32 packets.
struct EntryHeaderMt {
    uint16_t protocol = 0xDA70;
    uint16_t seq = 0;
    uint16_t ack = 0;
    uint32_t ackBits = 0;
    uint8_t channel = 0;
    uint8_t flags = 0;
};
inline bool seqNewer(uint16_t a, uint16_t b) { return ((a > b) && (a - b <= 32768)) || ((a < b) && (b - a > 32768)); }
inline void recordAck(EntryHeaderMt& h, uint16_t incoming) {
    if (seqNewer(incoming, h.ack)) {
        const uint16_t shift = static_cast<uint16_t>(incoming - h.ack);
        h.ackBits = shift >= 32 ? 0u : (h.ackBits << shift) | (1u << (shift - 1));
        h.ack = incoming;
    } else {
        const uint16_t d = static_cast<uint16_t>(h.ack - incoming);
        if (d > 0 && d <= 32) h.ackBits |= 1u << (d - 1);
    }
}
inline size_t pack(const EntryHeaderMt& h, uint8_t* out) {
    std::memcpy(out, &h.protocol, 2); std::memcpy(out + 2, &h.seq, 2); std::memcpy(out + 4, &h.ack, 2);
    std::memcpy(out + 6, &h.ackBits, 4); out[10] = h.channel; out[11] = h.flags;
    return 12;
}

class FenceWriter {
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
class TicketReader {
public:
    TicketReader(const uint8_t* d, size_t n) : d_(d), n_(n) {}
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
struct NodeMsg {
    uint16_t mask{};
    uint16_t team{};
    uint16_t weapon{};
    uint16_t armor{};
    float pitch{};
    uint32_t entityId{};
    int32_t score{};
    uint8_t tick{};
    float velZ{};
};
inline void write(FenceWriter& w, const NodeMsg& s) {
    w.writeVarint(0xBFFF);
    w.writeBits(static_cast<uint64_t>(s.mask), 16);
    w.writeBits(static_cast<uint64_t>(s.team), 4);
    w.writeBits(static_cast<uint64_t>(s.weapon), 4);
    w.writeBits(static_cast<uint64_t>(s.armor), 16);
    w.writeFloat(s.pitch, -1024.0f, 1024.0f, 14);
    w.writeBits(static_cast<uint64_t>(s.entityId), 8);
    w.writeBits(static_cast<uint64_t>(s.score), 16);
    w.writeBits(static_cast<uint64_t>(s.tick), 8);
    w.writeFloat(s.velZ, -360.0f, 360.0f, 18);
}
inline bool read(TicketReader& r, NodeMsg& s) {
    if (r.readVarint() != 0xBFFFu) return false;
    s.mask = static_cast<uint16_t>(r.readBits(16));
    s.team = static_cast<uint16_t>(r.readBits(4));
    s.weapon = static_cast<uint16_t>(r.readBits(4));
    s.armor = static_cast<uint16_t>(r.readBits(16));
    s.pitch = r.readFloat(-1024.0f, 1024.0f, 14);
    s.entityId = static_cast<uint32_t>(r.readBits(8));
    s.score = static_cast<int32_t>(r.readBits(16));
    s.tick = static_cast<uint8_t>(r.readBits(8));
    s.velZ = r.readFloat(-360.0f, 360.0f, 18);
    return !r.bad();
}

} // namespace ath::net
