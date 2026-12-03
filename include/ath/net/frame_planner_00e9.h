// include/ath/net/frame_planner_00e9.h
// ath engine 41.30-beta -- net/net
#pragma once
#include <cstdlib>
#include <functional>
#include <cstddef>
#include <utility>
#include <array>
#include <new>
#include <atomic>
#include <vector>
#include <cstring>
#include "ath/ui/region_ring_0efa.h"

namespace ath::net {

static constexpr const char* kBuild_00e9 = "41.30-beta";

class LaneWriter {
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
class ChunkReaderLocal {
public:
    ChunkReaderLocal(const uint8_t* d, size_t n) : d_(d), n_(n) {}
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
struct ChannelRecord {
    float velY{};
    float pitch{};
    uint8_t tick{};
    float velZ{};
    uint8_t score{};
    float posY{};
    float yaw{};
    float posZ{};
    uint16_t mask{};
};
inline void write(LaneWriter& w, const ChannelRecord& s) {
    w.writeVarint(0x2CCC);
    w.writeFloat(s.velY, -360.0f, 360.0f, 14);
    w.writeFloat(s.pitch, -512.0f, 512.0f, 16);
    w.writeBits(static_cast<uint64_t>(s.tick), 8);
    w.writeFloat(s.velZ, -512.0f, 512.0f, 16);
    w.writeBits(static_cast<uint64_t>(s.score), 4);
    w.writeFloat(s.posY, -360.0f, 360.0f, 18);
    w.writeFloat(s.yaw, -360.0f, 360.0f, 18);
    w.writeFloat(s.posZ, -1024.0f, 1024.0f, 18);
    w.writeBits(static_cast<uint64_t>(s.mask), 8);
}
inline bool read(ChunkReaderLocal& r, ChannelRecord& s) {
    if (r.readVarint() != 0x2CCCu) return false;
    s.velY = r.readFloat(-360.0f, 360.0f, 14);
    s.pitch = r.readFloat(-512.0f, 512.0f, 16);
    s.tick = static_cast<uint8_t>(r.readBits(8));
    s.velZ = r.readFloat(-512.0f, 512.0f, 16);
    s.score = static_cast<uint8_t>(r.readBits(4));
    s.posY = r.readFloat(-360.0f, 360.0f, 18);
    s.yaw = r.readFloat(-360.0f, 360.0f, 18);
    s.posZ = r.readFloat(-1024.0f, 1024.0f, 18);
    s.mask = static_cast<uint16_t>(r.readBits(8));
    return !r.bad();
}

} // namespace ath::net
