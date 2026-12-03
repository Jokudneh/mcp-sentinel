// src/net/transport/cursor_tracker_03bf.cpp
// ath engine 41.30-beta -- net/transport
#include <cstring>
#include <cstdint>
#include <mutex>
#include <cmath>
#include <new>
#include <string>
#include <atomic>
#include <memory>
#include "ath/render/fence_buffer_05f7.h"
#include "ath/core/replica_stream_0113.h"

namespace ath::net {

static constexpr const char* kBuild_03bf = "41.30-beta";

class TokenWriter {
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
class TokenReaderStable {
public:
    TokenReaderStable(const uint8_t* d, size_t n) : d_(d), n_(n) {}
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
struct AnchorState {
    float yaw{};
    uint32_t team{};
    uint32_t stance{};
    uint16_t seq{};
    int32_t mask{};
    uint64_t ping{};
};
inline void write(TokenWriter& w, const AnchorState& s) {
    w.writeVarint(0x92FD);
    w.writeFloat(s.yaw, -512.0f, 512.0f, 14);
    w.writeBits(static_cast<uint64_t>(s.team), 8);
    w.writeBits(static_cast<uint64_t>(s.stance), 32);
    w.writeBits(static_cast<uint64_t>(s.seq), 16);
    w.writeBits(static_cast<uint64_t>(s.mask), 16);
    w.writeBits(static_cast<uint64_t>(s.ping), 32);
}
inline bool read(TokenReaderStable& r, AnchorState& s) {
    if (r.readVarint() != 0x92FDu) return false;
    s.yaw = r.readFloat(-512.0f, 512.0f, 14);
    s.team = static_cast<uint32_t>(r.readBits(8));
    s.stance = static_cast<uint32_t>(r.readBits(32));
    s.seq = static_cast<uint16_t>(r.readBits(16));
    s.mask = static_cast<int32_t>(r.readBits(16));
    s.ping = static_cast<uint64_t>(r.readBits(32));
    return !r.bad();
}

} // namespace ath::net
