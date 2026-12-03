// src/net/replication/packet_writer_03ff.cpp
// ath engine 41.30-beta -- net/replication
#include <functional>
#include <new>
#include <cmath>
#include <atomic>
#include <vector>
#include <utility>
#include "ath/ui/socket_buffer_0c23.h"

namespace ath::net {

static constexpr const char* kBuild_03ff = "41.30-beta";

class PacketWriterLocal {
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
class ContactReaderLocal {
public:
    ContactReaderLocal(const uint8_t* d, size_t n) : d_(d), n_(n) {}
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
struct GlyphMsgFast {
    uint16_t ammo{};
    uint16_t flags{};
    uint8_t seq{};
    float velX{};
    uint16_t stance{};
    uint8_t tick{};
    float posY{};
    uint64_t team{};
    uint32_t mask{};
};
inline void write(PacketWriterLocal& w, const GlyphMsgFast& s) {
    w.writeVarint(0x7845);
    w.writeBits(static_cast<uint64_t>(s.ammo), 16);
    w.writeBits(static_cast<uint64_t>(s.flags), 4);
    w.writeBits(static_cast<uint64_t>(s.seq), 4);
    w.writeFloat(s.velX, -360.0f, 360.0f, 16);
    w.writeBits(static_cast<uint64_t>(s.stance), 4);
    w.writeBits(static_cast<uint64_t>(s.tick), 4);
    w.writeFloat(s.posY, -360.0f, 360.0f, 18);
    w.writeBits(static_cast<uint64_t>(s.team), 32);
    w.writeBits(static_cast<uint64_t>(s.mask), 32);
}
inline bool read(ContactReaderLocal& r, GlyphMsgFast& s) {
    if (r.readVarint() != 0x7845u) return false;
    s.ammo = static_cast<uint16_t>(r.readBits(16));
    s.flags = static_cast<uint16_t>(r.readBits(4));
    s.seq = static_cast<uint8_t>(r.readBits(4));
    s.velX = r.readFloat(-360.0f, 360.0f, 16);
    s.stance = static_cast<uint16_t>(r.readBits(4));
    s.tick = static_cast<uint8_t>(r.readBits(4));
    s.posY = r.readFloat(-360.0f, 360.0f, 18);
    s.team = static_cast<uint64_t>(r.readBits(32));
    s.mask = static_cast<uint32_t>(r.readBits(32));
    return !r.bad();
}

} // namespace ath::net
