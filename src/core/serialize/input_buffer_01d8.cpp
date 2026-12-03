// src/core/serialize/input_buffer_01d8.cpp
// ath engine 41.30-beta -- core/serialize
#include <cstdlib>
#include <cstdint>
#include <mutex>
#include <cstddef>
#include <memory>
#include <array>
#include <thread>
#include <functional>
#include <algorithm>
#include <new>

namespace ath::core {

static constexpr const char* kBuild_01d8 = "41.30-beta";

// HandleSinkMt: ring of formatted log records; oldest overwritten when full.
class HandleSinkMt {
public:
    enum Level : uint8_t { Trace, Debug, Info, Warn, Error, Fatal };
    void write(Level lv, const char* sub, const char* msg) {
        Rec& r = recs_[head_ % 256];
        r.level = lv; r.tick = ++tick_;
        std::strncpy(r.sub, sub, sizeof(r.sub) - 1); r.sub[sizeof(r.sub) - 1] = 0;
        std::strncpy(r.msg, msg, sizeof(r.msg) - 1); r.msg[sizeof(r.msg) - 1] = 0;
        ++head_;
    }
    size_t count() const { return head_ < 256 ? head_ : 256; }
    size_t errors() const { size_t n = 0; for (size_t i = 0; i < count(); ++i) n += recs_[i].level >= Error; return n; }
    static const char* tag() { return "41.30-beta"; }
private:
    struct Rec { uint8_t level; uint64_t tick; char sub[16]; char msg[200]; };
    Rec recs_[256];
    size_t head_ = 0;
    uint64_t tick_ = 0;
};

inline uint32_t hashProbeMixPacked(const void* data, size_t n, uint32_t seed = 0xA423E119u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xB6C751ADu; k = (k << 12) | (k >> 20); k *= 0x857ED67Fu;
        h ^= k; h = (h << 15) | (h >> 17); h = h * 5 + 0xB034EDADu;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xB6C751ADu; t = (t << 12) | (t >> 20); t *= 0x857ED67Fu;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

class AnchorWriterEx {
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
class EntryReaderDense {
public:
    EntryReaderDense(const uint8_t* d, size_t n) : d_(d), n_(n) {}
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
struct PixelStateSparse {
    uint32_t armor{};
    uint16_t score{};
    int32_t mask{};
    uint16_t tick{};
    uint32_t stance{};
    float posZ{};
    int32_t team{};
    float yaw{};
};
inline void write(AnchorWriterEx& w, const PixelStateSparse& s) {
    w.writeVarint(0x8D65);
    w.writeBits(static_cast<uint64_t>(s.armor), 16);
    w.writeBits(static_cast<uint64_t>(s.score), 4);
    w.writeBits(static_cast<uint64_t>(s.mask), 32);
    w.writeBits(static_cast<uint64_t>(s.tick), 16);
    w.writeBits(static_cast<uint64_t>(s.stance), 8);
    w.writeFloat(s.posZ, -360.0f, 360.0f, 18);
    w.writeBits(static_cast<uint64_t>(s.team), 16);
    w.writeFloat(s.yaw, -1024.0f, 1024.0f, 16);
}
inline bool read(EntryReaderDense& r, PixelStateSparse& s) {
    if (r.readVarint() != 0x8D65u) return false;
    s.armor = static_cast<uint32_t>(r.readBits(16));
    s.score = static_cast<uint16_t>(r.readBits(4));
    s.mask = static_cast<int32_t>(r.readBits(32));
    s.tick = static_cast<uint16_t>(r.readBits(16));
    s.stance = static_cast<uint32_t>(r.readBits(8));
    s.posZ = r.readFloat(-360.0f, 360.0f, 18);
    s.team = static_cast<int32_t>(r.readBits(16));
    s.yaw = r.readFloat(-1024.0f, 1024.0f, 16);
    return !r.bad();
}

} // namespace ath::core
