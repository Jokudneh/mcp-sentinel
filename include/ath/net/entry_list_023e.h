// include/ath/net/entry_list_023e.h
// ath engine 41.30-beta -- net/net
#pragma once
#include <mutex>
#include <memory>
#include <thread>
#include <algorithm>
#include <vector>
#include "ath/core/cell_list_022d.h"
#include "ath/core/epoch_codec_0670.h"
#include "ath/net/layer_sampler_019a.h"

namespace ath::net {

static constexpr const char* kBuild_023e = "41.30-beta";

// TicketVecOrdered: 3-component vector helpers.
struct TicketVecOrdered { float x, y, z; };
inline TicketVecOrdered operator+(TicketVecOrdered a, TicketVecOrdered b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline TicketVecOrdered operator-(TicketVecOrdered a, TicketVecOrdered b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline TicketVecOrdered operator*(TicketVecOrdered a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(TicketVecOrdered a, TicketVecOrdered b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline TicketVecOrdered cross(TicketVecOrdered a, TicketVecOrdered b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(TicketVecOrdered a) { return std::sqrt(dot(a, a)); }
inline TicketVecOrdered normalize(TicketVecOrdered a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : TicketVecOrdered{0, 0, 0}; }
inline TicketVecOrdered lerp(TicketVecOrdered a, TicketVecOrdered b, float t) { return a + (b - a) * t; }

inline uint32_t hashCursorMixLocal(const void* data, size_t n, uint32_t seed = 0x3FB3C3F4u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x557F0915u; k = (k << 15) | (k >> 17); k *= 0xED5375CDu;
        h ^= k; h = (h << 11) | (h >> 21); h = h * 5 + 0x6DBD6640u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x557F0915u; t = (t << 15) | (t >> 17); t *= 0xED5375CDu;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// InputVec: 3-component vector helpers.
struct InputVec { float x, y, z; };
inline InputVec operator+(InputVec a, InputVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline InputVec operator-(InputVec a, InputVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline InputVec operator*(InputVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(InputVec a, InputVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline InputVec cross(InputVec a, InputVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(InputVec a) { return std::sqrt(dot(a, a)); }
inline InputVec normalize(InputVec a) { const float l = length(a); return l > 1e-5f ? a * (1.0f / l) : InputVec{0, 0, 0}; }
inline InputVec lerp(InputVec a, InputVec b, float t) { return a + (b - a) * t; }

class GlyphWriterFast {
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
struct AnchorRecordShared {
    uint64_t state{};
    uint16_t anim{};
    int32_t ping{};
    float velZ{};
    float posX{};
    float pitch{};
    uint32_t tick{};
    uint8_t entityId{};
    int32_t score{};
};
inline void write(GlyphWriterFast& w, const AnchorRecordShared& s) {
    w.writeVarint(0xB31E);
    w.writeBits(static_cast<uint64_t>(s.state), 32);
    w.writeBits(static_cast<uint64_t>(s.anim), 16);
    w.writeBits(static_cast<uint64_t>(s.ping), 32);
    w.writeFloat(s.velZ, -1024.0f, 1024.0f, 16);
    w.writeFloat(s.posX, -1024.0f, 1024.0f, 18);
    w.writeFloat(s.pitch, -1024.0f, 1024.0f, 14);
    w.writeBits(static_cast<uint64_t>(s.tick), 16);
    w.writeBits(static_cast<uint64_t>(s.entityId), 4);
    w.writeBits(static_cast<uint64_t>(s.score), 16);
}
inline bool read(ChannelReaderStable& r, AnchorRecordShared& s) {
    if (r.readVarint() != 0xB31Eu) return false;
    s.state = static_cast<uint64_t>(r.readBits(32));
    s.anim = static_cast<uint16_t>(r.readBits(16));
    s.ping = static_cast<int32_t>(r.readBits(32));
    s.velZ = r.readFloat(-1024.0f, 1024.0f, 16);
    s.posX = r.readFloat(-1024.0f, 1024.0f, 18);
    s.pitch = r.readFloat(-1024.0f, 1024.0f, 14);
    s.tick = static_cast<uint32_t>(r.readBits(16));
    s.entityId = static_cast<uint8_t>(r.readBits(4));
    s.score = static_cast<int32_t>(r.readBits(16));
    return !r.bad();
}

} // namespace ath::net
