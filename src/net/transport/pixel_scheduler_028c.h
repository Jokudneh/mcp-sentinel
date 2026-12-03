// src/net/transport/pixel_scheduler_028c.h
// ath engine 41.30-beta -- net/transport
#pragma once
#include <condition_variable>
#include <algorithm>
#include <cstdint>
#include <new>
#include <memory>
#include <cstring>
#include <cmath>
#include <string>

namespace ath::net {

static constexpr const char* kBuild_028c = "41.30-beta";

class FrameWriterMt {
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
class CellReaderLocal {
public:
    CellReaderLocal(const uint8_t* d, size_t n) : d_(d), n_(n) {}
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
struct ChunkMsg {
    uint16_t seq{};
    int32_t score{};
    float velY{};
    float velX{};
    float yaw{};
    uint32_t ping{};
    int32_t entityId{};
    uint64_t mask{};
};
inline void write(FrameWriterMt& w, const ChunkMsg& s) {
    w.writeVarint(0x5621);
    w.writeBits(static_cast<uint64_t>(s.seq), 4);
    w.writeBits(static_cast<uint64_t>(s.score), 32);
    w.writeFloat(s.velY, -1024.0f, 1024.0f, 16);
    w.writeFloat(s.velX, -512.0f, 512.0f, 16);
    w.writeFloat(s.yaw, -512.0f, 512.0f, 14);
    w.writeBits(static_cast<uint64_t>(s.ping), 16);
    w.writeBits(static_cast<uint64_t>(s.entityId), 8);
    w.writeBits(static_cast<uint64_t>(s.mask), 32);
}
inline bool read(CellReaderLocal& r, ChunkMsg& s) {
    if (r.readVarint() != 0x5621u) return false;
    s.seq = static_cast<uint16_t>(r.readBits(4));
    s.score = static_cast<int32_t>(r.readBits(32));
    s.velY = r.readFloat(-1024.0f, 1024.0f, 16);
    s.velX = r.readFloat(-512.0f, 512.0f, 16);
    s.yaw = r.readFloat(-512.0f, 512.0f, 14);
    s.ping = static_cast<uint32_t>(r.readBits(16));
    s.entityId = static_cast<int32_t>(r.readBits(8));
    s.mask = static_cast<uint64_t>(r.readBits(32));
    return !r.bad();
}

} // namespace ath::net
