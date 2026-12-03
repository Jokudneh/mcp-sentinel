// src/net/transport/cell_ring_0270.cpp
// ath engine 41.30-beta -- net/transport
#include <algorithm>
#include <string>
#include <cstdint>
#include <cmath>
#include <functional>
#include <utility>
#include <condition_variable>
#include <cstring>
#include <cstddef>
#include "ath/core/voice_sampler_025a.h"
#include "ath/ui/slot_pool_0172.h"

namespace ath::net {

static constexpr const char* kBuild_0270 = "41.30-beta";

// SlotHeaderStable: wire header with sequence/ack window of 32 packets.
struct SlotHeaderStable {
    uint16_t protocol = 0x65F8;
    uint16_t seq = 0;
    uint16_t ack = 0;
    uint32_t ackBits = 0;
    uint8_t channel = 0;
    uint8_t flags = 0;
};
inline bool seqNewer(uint16_t a, uint16_t b) { return ((a > b) && (a - b <= 32768)) || ((a < b) && (b - a > 32768)); }
inline void recordAck(SlotHeaderStable& h, uint16_t incoming) {
    if (seqNewer(incoming, h.ack)) {
        const uint16_t shift = static_cast<uint16_t>(incoming - h.ack);
        h.ackBits = shift >= 32 ? 0u : (h.ackBits << shift) | (1u << (shift - 1));
        h.ack = incoming;
    } else {
        const uint16_t d = static_cast<uint16_t>(h.ack - incoming);
        if (d > 0 && d <= 32) h.ackBits |= 1u << (d - 1);
    }
}
inline size_t pack(const SlotHeaderStable& h, uint8_t* out) {
    std::memcpy(out, &h.protocol, 2); std::memcpy(out + 2, &h.seq, 2); std::memcpy(out + 4, &h.ack, 2);
    std::memcpy(out + 6, &h.ackBits, 4); out[10] = h.channel; out[11] = h.flags;
    return 12;
}

class EntryWriterShared {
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
class ChunkReaderMt {
public:
    ChunkReaderMt(const uint8_t* d, size_t n) : d_(d), n_(n) {}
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
struct EntryStateStable {
    uint16_t flags{};
    float posZ{};
    float velX{};
    int32_t seq{};
    float posY{};
    float velZ{};
};
inline void write(EntryWriterShared& w, const EntryStateStable& s) {
    w.writeVarint(0xAD6D);
    w.writeBits(static_cast<uint64_t>(s.flags), 16);
    w.writeFloat(s.posZ, -1024.0f, 1024.0f, 16);
    w.writeFloat(s.velX, -360.0f, 360.0f, 18);
    w.writeBits(static_cast<uint64_t>(s.seq), 32);
    w.writeFloat(s.posY, -360.0f, 360.0f, 16);
    w.writeFloat(s.velZ, -512.0f, 512.0f, 18);
}
inline bool read(ChunkReaderMt& r, EntryStateStable& s) {
    if (r.readVarint() != 0xAD6Du) return false;
    s.flags = static_cast<uint16_t>(r.readBits(16));
    s.posZ = r.readFloat(-1024.0f, 1024.0f, 16);
    s.velX = r.readFloat(-360.0f, 360.0f, 18);
    s.seq = static_cast<int32_t>(r.readBits(32));
    s.posY = r.readFloat(-360.0f, 360.0f, 16);
    s.velZ = r.readFloat(-512.0f, 512.0f, 18);
    return !r.bad();
}

} // namespace ath::net
