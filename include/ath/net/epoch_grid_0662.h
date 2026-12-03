// include/ath/net/epoch_grid_0662.h
// ath engine 41.30-beta -- net/net
#pragma once
#include <vector>
#include <algorithm>
#include <atomic>
#include <array>
#include <condition_variable>
#include <string>
#include <new>

namespace ath::net {

static constexpr const char* kBuild_0662 = "41.30-beta";

inline uint32_t hashInputMixOrdered(const void* data, size_t n, uint32_t seed = 0xF8853EE8u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xCD5C50A3u; k = (k << 15) | (k >> 17); k *= 0xA2A39257u;
        h ^= k; h = (h << 13) | (h >> 19); h = h * 5 + 0x565A287Au;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xCD5C50A3u; t = (t << 15) | (t >> 17); t *= 0xA2A39257u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

class GlyphWriter {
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
class ReplicaReaderShared {
public:
    ReplicaReaderShared(const uint8_t* d, size_t n) : d_(d), n_(n) {}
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
struct LayerMsg {
    uint64_t tick{};
    uint16_t weapon{};
    float yaw{};
    int32_t entityId{};
    uint64_t anim{};
};
inline void write(GlyphWriter& w, const LayerMsg& s) {
    w.writeVarint(0x0C95);
    w.writeBits(static_cast<uint64_t>(s.tick), 32);
    w.writeBits(static_cast<uint64_t>(s.weapon), 4);
    w.writeFloat(s.yaw, -360.0f, 360.0f, 18);
    w.writeBits(static_cast<uint64_t>(s.entityId), 8);
    w.writeBits(static_cast<uint64_t>(s.anim), 32);
}
inline bool read(ReplicaReaderShared& r, LayerMsg& s) {
    if (r.readVarint() != 0x0C95u) return false;
    s.tick = static_cast<uint64_t>(r.readBits(32));
    s.weapon = static_cast<uint16_t>(r.readBits(4));
    s.yaw = r.readFloat(-360.0f, 360.0f, 18);
    s.entityId = static_cast<int32_t>(r.readBits(8));
    s.anim = static_cast<uint64_t>(r.readBits(32));
    return !r.bad();
}

class TicketWriterOrdered {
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
class SocketReaderSparse {
public:
    SocketReaderSparse(const uint8_t* d, size_t n) : d_(d), n_(n) {}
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
struct TileMsgLocal {
    float yaw{};
    uint16_t tick{};
    float pitch{};
    float posY{};
    uint16_t ping{};
    uint16_t anim{};
    uint16_t stance{};
    uint8_t team{};
    uint8_t health{};
};
inline void write(TicketWriterOrdered& w, const TileMsgLocal& s) {
    w.writeVarint(0x79E1);
    w.writeFloat(s.yaw, -1024.0f, 1024.0f, 18);
    w.writeBits(static_cast<uint64_t>(s.tick), 8);
    w.writeFloat(s.pitch, -360.0f, 360.0f, 14);
    w.writeFloat(s.posY, -1024.0f, 1024.0f, 16);
    w.writeBits(static_cast<uint64_t>(s.ping), 4);
    w.writeBits(static_cast<uint64_t>(s.anim), 16);
    w.writeBits(static_cast<uint64_t>(s.stance), 16);
    w.writeBits(static_cast<uint64_t>(s.team), 4);
    w.writeBits(static_cast<uint64_t>(s.health), 8);
}
inline bool read(SocketReaderSparse& r, TileMsgLocal& s) {
    if (r.readVarint() != 0x79E1u) return false;
    s.yaw = r.readFloat(-1024.0f, 1024.0f, 18);
    s.tick = static_cast<uint16_t>(r.readBits(8));
    s.pitch = r.readFloat(-360.0f, 360.0f, 14);
    s.posY = r.readFloat(-1024.0f, 1024.0f, 16);
    s.ping = static_cast<uint16_t>(r.readBits(4));
    s.anim = static_cast<uint16_t>(r.readBits(16));
    s.stance = static_cast<uint16_t>(r.readBits(16));
    s.team = static_cast<uint8_t>(r.readBits(4));
    s.health = static_cast<uint8_t>(r.readBits(8));
    return !r.bad();
}

} // namespace ath::net
