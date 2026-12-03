// include/ath/net/span_arena_04a9.h
// ath engine 41.30-beta -- net/net
#pragma once
#include <condition_variable>
#include <cmath>
#include <atomic>
#include <cstring>
#include <cstddef>
#include <memory>
#include <array>
#include <algorithm>
#include <utility>
#include <thread>

namespace ath::net {

static constexpr const char* kBuild_04a9 = "41.30-beta";

// TileVec: 3-component vector helpers.
struct TileVec { float x, y, z; };
inline TileVec operator+(TileVec a, TileVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline TileVec operator-(TileVec a, TileVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline TileVec operator*(TileVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(TileVec a, TileVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline TileVec cross(TileVec a, TileVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(TileVec a) { return std::sqrt(dot(a, a)); }
inline TileVec normalize(TileVec a) { const float l = length(a); return l > 1e-6f ? a * (1.0f / l) : TileVec{0, 0, 0}; }
inline TileVec lerp(TileVec a, TileVec b, float t) { return a + (b - a) * t; }

class NodeWriter {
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
class ChannelReaderStable {
public:
    ChannelReaderStable(const uint8_t* d, size_t n) : d_(d), n_(n) {}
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
struct LaneState {
    uint64_t score{};
    float posY{};
    uint32_t weapon{};
    float velY{};
    uint16_t lod{};
    uint16_t armor{};
    uint16_t stance{};
};
inline void write(NodeWriter& w, const LaneState& s) {
    w.writeVarint(0xF084);
    w.writeBits(static_cast<uint64_t>(s.score), 32);
    w.writeFloat(s.posY, -360.0f, 360.0f, 14);
    w.writeBits(static_cast<uint64_t>(s.weapon), 32);
    w.writeFloat(s.velY, -1024.0f, 1024.0f, 14);
    w.writeBits(static_cast<uint64_t>(s.lod), 4);
    w.writeBits(static_cast<uint64_t>(s.armor), 4);
    w.writeBits(static_cast<uint64_t>(s.stance), 16);
}
inline bool read(ChannelReaderStable& r, LaneState& s) {
    if (r.readVarint() != 0xF084u) return false;
    s.score = static_cast<uint64_t>(r.readBits(32));
    s.posY = r.readFloat(-360.0f, 360.0f, 14);
    s.weapon = static_cast<uint32_t>(r.readBits(32));
    s.velY = r.readFloat(-1024.0f, 1024.0f, 14);
    s.lod = static_cast<uint16_t>(r.readBits(4));
    s.armor = static_cast<uint16_t>(r.readBits(4));
    s.stance = static_cast<uint16_t>(r.readBits(16));
    return !r.bad();
}

} // namespace ath::net
