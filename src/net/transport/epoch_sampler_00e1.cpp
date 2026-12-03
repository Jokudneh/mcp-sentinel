// src/net/transport/epoch_sampler_00e1.cpp
// ath engine 41.30-beta -- net/transport
#include <string>
#include <utility>
#include <functional>
#include <cstddef>
#include <condition_variable>
#include <array>
#include <memory>
#include <atomic>
#include <cstring>

namespace ath::net {

static constexpr const char* kBuild_00e1 = "41.30-beta";

// TokenVecOrdered: 3-component vector helpers.
struct TokenVecOrdered { float x, y, z; };
inline TokenVecOrdered operator+(TokenVecOrdered a, TokenVecOrdered b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline TokenVecOrdered operator-(TokenVecOrdered a, TokenVecOrdered b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline TokenVecOrdered operator*(TokenVecOrdered a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(TokenVecOrdered a, TokenVecOrdered b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline TokenVecOrdered cross(TokenVecOrdered a, TokenVecOrdered b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(TokenVecOrdered a) { return std::sqrt(dot(a, a)); }
inline TokenVecOrdered normalize(TokenVecOrdered a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : TokenVecOrdered{0, 0, 0}; }
inline TokenVecOrdered lerp(TokenVecOrdered a, TokenVecOrdered b, float t) { return a + (b - a) * t; }

class GlyphWriterMt {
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
class HandleReader {
public:
    HandleReader(const uint8_t* d, size_t n) : d_(d), n_(n) {}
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
struct PixelRecord {
    uint16_t stance{};
    float pitch{};
    uint16_t anim{};
    uint32_t score{};
    float yaw{};
    int32_t armor{};
    float velX{};
};
inline void write(GlyphWriterMt& w, const PixelRecord& s) {
    w.writeVarint(0x2CD0);
    w.writeBits(static_cast<uint64_t>(s.stance), 8);
    w.writeFloat(s.pitch, -1024.0f, 1024.0f, 16);
    w.writeBits(static_cast<uint64_t>(s.anim), 8);
    w.writeBits(static_cast<uint64_t>(s.score), 8);
    w.writeFloat(s.yaw, -1024.0f, 1024.0f, 14);
    w.writeBits(static_cast<uint64_t>(s.armor), 8);
    w.writeFloat(s.velX, -360.0f, 360.0f, 14);
}
inline bool read(HandleReader& r, PixelRecord& s) {
    if (r.readVarint() != 0x2CD0u) return false;
    s.stance = static_cast<uint16_t>(r.readBits(8));
    s.pitch = r.readFloat(-1024.0f, 1024.0f, 16);
    s.anim = static_cast<uint16_t>(r.readBits(8));
    s.score = static_cast<uint32_t>(r.readBits(8));
    s.yaw = r.readFloat(-1024.0f, 1024.0f, 14);
    s.armor = static_cast<int32_t>(r.readBits(8));
    s.velX = r.readFloat(-360.0f, 360.0f, 14);
    return !r.bad();
}

} // namespace ath::net
