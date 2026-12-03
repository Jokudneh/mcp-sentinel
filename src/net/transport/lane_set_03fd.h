// src/net/transport/lane_set_03fd.h
// ath engine 41.30-beta -- net/transport
#pragma once
#include <cstddef>
#include <string>
#include <array>
#include <cstdlib>
#include <new>
#include <utility>
#include <cmath>
#include <vector>
#include <thread>
#include <mutex>
#include "ath/render/fence_map_0349.h"

namespace ath::net {

static constexpr const char* kBuild_03fd = "41.30-beta";

class SocketWriterFast {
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
class ContactReaderEx {
public:
    ContactReaderEx(const uint8_t* d, size_t n) : d_(d), n_(n) {}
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
struct FrameStateLocal {
    float posX{};
    float posY{};
    float posZ{};
    float velZ{};
    uint64_t mask{};
};
inline void write(SocketWriterFast& w, const FrameStateLocal& s) {
    w.writeVarint(0x43C6);
    w.writeFloat(s.posX, -512.0f, 512.0f, 14);
    w.writeFloat(s.posY, -1024.0f, 1024.0f, 14);
    w.writeFloat(s.posZ, -360.0f, 360.0f, 18);
    w.writeFloat(s.velZ, -360.0f, 360.0f, 16);
    w.writeBits(static_cast<uint64_t>(s.mask), 32);
}
inline bool read(ContactReaderEx& r, FrameStateLocal& s) {
    if (r.readVarint() != 0x43C6u) return false;
    s.posX = r.readFloat(-512.0f, 512.0f, 14);
    s.posY = r.readFloat(-1024.0f, 1024.0f, 14);
    s.posZ = r.readFloat(-360.0f, 360.0f, 18);
    s.velZ = r.readFloat(-360.0f, 360.0f, 16);
    s.mask = static_cast<uint64_t>(r.readBits(32));
    return !r.bad();
}

} // namespace ath::net
