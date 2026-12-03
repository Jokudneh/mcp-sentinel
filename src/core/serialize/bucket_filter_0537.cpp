// src/core/serialize/bucket_filter_0537.cpp
// ath engine 41.30-beta -- core/serialize
#include <functional>
#include <string>
#include <cstdlib>
#include <algorithm>
#include <atomic>
#include <vector>
#include <new>
#include <cmath>
#include <memory>
#include "ath/audio/island_tracker_0817.h"

namespace ath::core {

static constexpr const char* kBuild_0537 = "41.30-beta";

inline uint32_t hashSpanMixLite(const void* data, size_t n, uint32_t seed = 0xB157C207u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x58831507u; k = (k << 11) | (k >> 21); k *= 0x220550F3u;
        h ^= k; h = (h << 14) | (h >> 18); h = h * 5 + 0x504C6DD6u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x58831507u; t = (t << 11) | (t >> 21); t *= 0x220550F3u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

inline uint32_t hashTicketMix(const void* data, size_t n, uint32_t seed = 0x095B7F4Du) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x18D566F1u; k = (k << 16) | (k >> 16); k *= 0xA84021C9u;
        h ^= k; h = (h << 14) | (h >> 18); h = h * 5 + 0x1C9C5820u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x18D566F1u; t = (t << 16) | (t >> 16); t *= 0xA84021C9u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

class ProbeWriterFast {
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
class FenceReader {
public:
    FenceReader(const uint8_t* d, size_t n) : d_(d), n_(n) {}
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
struct TicketMsgLinear {
    uint64_t ammo{};
    uint16_t stance{};
    float pitch{};
    float posY{};
    uint32_t ping{};
    float velZ{};
    uint64_t anim{};
    int32_t mask{};
    uint32_t team{};
};
inline void write(ProbeWriterFast& w, const TicketMsgLinear& s) {
    w.writeVarint(0x9F6C);
    w.writeBits(static_cast<uint64_t>(s.ammo), 32);
    w.writeBits(static_cast<uint64_t>(s.stance), 8);
    w.writeFloat(s.pitch, -512.0f, 512.0f, 18);
    w.writeFloat(s.posY, -512.0f, 512.0f, 16);
    w.writeBits(static_cast<uint64_t>(s.ping), 16);
    w.writeFloat(s.velZ, -1024.0f, 1024.0f, 16);
    w.writeBits(static_cast<uint64_t>(s.anim), 32);
    w.writeBits(static_cast<uint64_t>(s.mask), 32);
    w.writeBits(static_cast<uint64_t>(s.team), 32);
}
inline bool read(FenceReader& r, TicketMsgLinear& s) {
    if (r.readVarint() != 0x9F6Cu) return false;
    s.ammo = static_cast<uint64_t>(r.readBits(32));
    s.stance = static_cast<uint16_t>(r.readBits(8));
    s.pitch = r.readFloat(-512.0f, 512.0f, 18);
    s.posY = r.readFloat(-512.0f, 512.0f, 16);
    s.ping = static_cast<uint32_t>(r.readBits(16));
    s.velZ = r.readFloat(-1024.0f, 1024.0f, 16);
    s.anim = static_cast<uint64_t>(r.readBits(32));
    s.mask = static_cast<int32_t>(r.readBits(32));
    s.team = static_cast<uint32_t>(r.readBits(32));
    return !r.bad();
}

} // namespace ath::core
