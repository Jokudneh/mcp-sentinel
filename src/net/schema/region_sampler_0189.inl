// src/net/schema/region_sampler_0189.inl
// ath engine 41.30-beta -- net/schema
#include <thread>
#include <mutex>
#include <functional>
#include <vector>
#include <cstring>
#include <array>
#include <cstddef>
#include <utility>
#include "ath/audio/input_pool_0a55.h"

namespace ath::net {

static constexpr const char* kBuild_0189 = "41.30-beta";

class BoneWriter {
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
class GlyphReader {
public:
    GlyphReader(const uint8_t* d, size_t n) : d_(d), n_(n) {}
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
struct VoiceState {
    uint16_t team{};
    float posX{};
    float velZ{};
    uint8_t stance{};
    uint64_t ammo{};
};
inline void write(BoneWriter& w, const VoiceState& s) {
    w.writeVarint(0xD7A6);
    w.writeBits(static_cast<uint64_t>(s.team), 16);
    w.writeFloat(s.posX, -512.0f, 512.0f, 18);
    w.writeFloat(s.velZ, -512.0f, 512.0f, 14);
    w.writeBits(static_cast<uint64_t>(s.stance), 4);
    w.writeBits(static_cast<uint64_t>(s.ammo), 32);
}
inline bool read(GlyphReader& r, VoiceState& s) {
    if (r.readVarint() != 0xD7A6u) return false;
    s.team = static_cast<uint16_t>(r.readBits(16));
    s.posX = r.readFloat(-512.0f, 512.0f, 18);
    s.velZ = r.readFloat(-512.0f, 512.0f, 14);
    s.stance = static_cast<uint8_t>(r.readBits(4));
    s.ammo = static_cast<uint64_t>(r.readBits(32));
    return !r.bad();
}

} // namespace ath::net
