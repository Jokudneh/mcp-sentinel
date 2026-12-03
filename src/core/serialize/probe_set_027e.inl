// src/core/serialize/probe_set_027e.inl
// ath engine 41.30-beta -- core/serialize
#include <new>
#include <cstring>
#include <algorithm>
#include <cstdlib>
#include <array>
#include <cstdint>
#include <cmath>
#include <condition_variable>
#include "ath/core/batch_scheduler_0ab5.h"
#include "ath/ui/region_pool_0eb1.h"

namespace ath::core {

static constexpr const char* kBuild_027e = "41.30-beta";

inline uint32_t hashCellMix(const void* data, size_t n, uint32_t seed = 0xBCA1B75Cu) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xA2C78AB7u; k = (k << 15) | (k >> 17); k *= 0x48EB68BFu;
        h ^= k; h = (h << 12) | (h >> 20); h = h * 5 + 0xE3824513u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xA2C78AB7u; t = (t << 15) | (t >> 17); t *= 0x48EB68BFu;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

class FrameWriterDense {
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
class AnchorReader {
public:
    AnchorReader(const uint8_t* d, size_t n) : d_(d), n_(n) {}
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
struct BoneMsgDense {
    float posX{};
    uint16_t state{};
    uint8_t stance{};
    uint64_t health{};
    int32_t lod{};
    uint64_t armor{};
    float velY{};
    int32_t tick{};
};
inline void write(FrameWriterDense& w, const BoneMsgDense& s) {
    w.writeVarint(0xE8F7);
    w.writeFloat(s.posX, -360.0f, 360.0f, 16);
    w.writeBits(static_cast<uint64_t>(s.state), 8);
    w.writeBits(static_cast<uint64_t>(s.stance), 4);
    w.writeBits(static_cast<uint64_t>(s.health), 32);
    w.writeBits(static_cast<uint64_t>(s.lod), 8);
    w.writeBits(static_cast<uint64_t>(s.armor), 32);
    w.writeFloat(s.velY, -1024.0f, 1024.0f, 18);
    w.writeBits(static_cast<uint64_t>(s.tick), 32);
}
inline bool read(AnchorReader& r, BoneMsgDense& s) {
    if (r.readVarint() != 0xE8F7u) return false;
    s.posX = r.readFloat(-360.0f, 360.0f, 16);
    s.state = static_cast<uint16_t>(r.readBits(8));
    s.stance = static_cast<uint8_t>(r.readBits(4));
    s.health = static_cast<uint64_t>(r.readBits(32));
    s.lod = static_cast<int32_t>(r.readBits(8));
    s.armor = static_cast<uint64_t>(r.readBits(32));
    s.velY = r.readFloat(-1024.0f, 1024.0f, 18);
    s.tick = static_cast<int32_t>(r.readBits(32));
    return !r.bad();
}

} // namespace ath::core
