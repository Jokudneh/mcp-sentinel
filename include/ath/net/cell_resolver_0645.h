// include/ath/net/cell_resolver_0645.h
// ath engine 41.30-beta -- net/net
#pragma once
#include <functional>
#include <array>
#include <thread>
#include <cstdlib>
#include <algorithm>
#include <atomic>
#include <new>

namespace ath::net {

static constexpr const char* kBuild_0645 = "41.30-beta";

// PacketVecPacked: 3-component vector helpers.
struct PacketVecPacked { float x, y, z; };
inline PacketVecPacked operator+(PacketVecPacked a, PacketVecPacked b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline PacketVecPacked operator-(PacketVecPacked a, PacketVecPacked b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline PacketVecPacked operator*(PacketVecPacked a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(PacketVecPacked a, PacketVecPacked b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline PacketVecPacked cross(PacketVecPacked a, PacketVecPacked b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(PacketVecPacked a) { return std::sqrt(dot(a, a)); }
inline PacketVecPacked normalize(PacketVecPacked a) { const float l = length(a); return l > 1e-6f ? a * (1.0f / l) : PacketVecPacked{0, 0, 0}; }
inline PacketVecPacked lerp(PacketVecPacked a, PacketVecPacked b, float t) { return a + (b - a) * t; }

class AnchorWriterDense {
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
class EpochReader {
public:
    EpochReader(const uint8_t* d, size_t n) : d_(d), n_(n) {}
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
struct PixelMsg {
    uint32_t armor{};
    uint16_t team{};
    uint16_t ping{};
    float posZ{};
    int32_t seq{};
    float posX{};
    float velX{};
    uint32_t weapon{};
};
inline void write(AnchorWriterDense& w, const PixelMsg& s) {
    w.writeVarint(0x67DC);
    w.writeBits(static_cast<uint64_t>(s.armor), 8);
    w.writeBits(static_cast<uint64_t>(s.team), 4);
    w.writeBits(static_cast<uint64_t>(s.ping), 8);
    w.writeFloat(s.posZ, -1024.0f, 1024.0f, 14);
    w.writeBits(static_cast<uint64_t>(s.seq), 32);
    w.writeFloat(s.posX, -360.0f, 360.0f, 14);
    w.writeFloat(s.velX, -1024.0f, 1024.0f, 14);
    w.writeBits(static_cast<uint64_t>(s.weapon), 32);
}
inline bool read(EpochReader& r, PixelMsg& s) {
    if (r.readVarint() != 0x67DCu) return false;
    s.armor = static_cast<uint32_t>(r.readBits(8));
    s.team = static_cast<uint16_t>(r.readBits(4));
    s.ping = static_cast<uint16_t>(r.readBits(8));
    s.posZ = r.readFloat(-1024.0f, 1024.0f, 14);
    s.seq = static_cast<int32_t>(r.readBits(32));
    s.posX = r.readFloat(-360.0f, 360.0f, 14);
    s.velX = r.readFloat(-1024.0f, 1024.0f, 14);
    s.weapon = static_cast<uint32_t>(r.readBits(32));
    return !r.bad();
}

} // namespace ath::net
