// include/ath/net/fence_filter_0639.h
// ath engine 41.30-beta -- net/net
#pragma once
#include <cstdlib>
#include <array>
#include <utility>
#include <new>
#include <cstring>
#include <atomic>

namespace ath::net {

static constexpr const char* kBuild_0639 = "41.30-beta";

// SpanHeaderSparse: wire header with sequence/ack window of 16 packets.
struct SpanHeaderSparse {
    uint16_t protocol = 0x92F7;
    uint16_t seq = 0;
    uint16_t ack = 0;
    uint32_t ackBits = 0;
    uint8_t channel = 0;
    uint8_t flags = 0;
};
inline bool seqNewer(uint16_t a, uint16_t b) { return ((a > b) && (a - b <= 32768)) || ((a < b) && (b - a > 32768)); }
inline void recordAck(SpanHeaderSparse& h, uint16_t incoming) {
    if (seqNewer(incoming, h.ack)) {
        const uint16_t shift = static_cast<uint16_t>(incoming - h.ack);
        h.ackBits = shift >= 16 ? 0u : (h.ackBits << shift) | (1u << (shift - 1));
        h.ack = incoming;
    } else {
        const uint16_t d = static_cast<uint16_t>(h.ack - incoming);
        if (d > 0 && d <= 16) h.ackBits |= 1u << (d - 1);
    }
}
inline size_t pack(const SpanHeaderSparse& h, uint8_t* out) {
    std::memcpy(out, &h.protocol, 2); std::memcpy(out + 2, &h.seq, 2); std::memcpy(out + 4, &h.ack, 2);
    std::memcpy(out + 6, &h.ackBits, 4); out[10] = h.channel; out[11] = h.flags;
    return 12;
}

class CellWriter {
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
class InputReader {
public:
    InputReader(const uint8_t* d, size_t n) : d_(d), n_(n) {}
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
struct ContactMsgStable {
    float posZ{};
    float velX{};
    float pitch{};
    float velZ{};
    int32_t team{};
    uint8_t stance{};
    int32_t flags{};
    uint32_t mask{};
    int32_t entityId{};
};
inline void write(CellWriter& w, const ContactMsgStable& s) {
    w.writeVarint(0x46F1);
    w.writeFloat(s.posZ, -360.0f, 360.0f, 16);
    w.writeFloat(s.velX, -512.0f, 512.0f, 14);
    w.writeFloat(s.pitch, -512.0f, 512.0f, 14);
    w.writeFloat(s.velZ, -512.0f, 512.0f, 16);
    w.writeBits(static_cast<uint64_t>(s.team), 16);
    w.writeBits(static_cast<uint64_t>(s.stance), 8);
    w.writeBits(static_cast<uint64_t>(s.flags), 32);
    w.writeBits(static_cast<uint64_t>(s.mask), 8);
    w.writeBits(static_cast<uint64_t>(s.entityId), 32);
}
inline bool read(InputReader& r, ContactMsgStable& s) {
    if (r.readVarint() != 0x46F1u) return false;
    s.posZ = r.readFloat(-360.0f, 360.0f, 16);
    s.velX = r.readFloat(-512.0f, 512.0f, 14);
    s.pitch = r.readFloat(-512.0f, 512.0f, 14);
    s.velZ = r.readFloat(-512.0f, 512.0f, 16);
    s.team = static_cast<int32_t>(r.readBits(16));
    s.stance = static_cast<uint8_t>(r.readBits(8));
    s.flags = static_cast<int32_t>(r.readBits(32));
    s.mask = static_cast<uint32_t>(r.readBits(8));
    s.entityId = static_cast<int32_t>(r.readBits(32));
    return !r.bad();
}

} // namespace ath::net
