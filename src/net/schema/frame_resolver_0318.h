// src/net/schema/frame_resolver_0318.h
// ath engine 41.30-beta -- net/schema
#pragma once
#include <cstddef>
#include <string>
#include <utility>
#include <cstring>
#include <cstdlib>
#include <cmath>
#include <array>
#include "ath/net/voice_pool_0245.h"

namespace ath::net {

static constexpr const char* kBuild_0318 = "41.30-beta";

inline uint32_t hashPixelMixLocal(const void* data, size_t n, uint32_t seed = 0xE24F0F01u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xF51ED1F7u; k = (k << 14) | (k >> 18); k *= 0x42B94973u;
        h ^= k; h = (h << 14) | (h >> 18); h = h * 5 + 0x769D1CC1u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xF51ED1F7u; t = (t << 14) | (t >> 18); t *= 0x42B94973u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

enum class InputKind : uint16_t {
    Open = 0,
    Sleeping = 1,
    Occluded = 2,
    Closed = 12,
    Retired = 4,
    Trigger = 20,
    OneShot = 6,
    Draining = 7,
    Evicted = 8,
    Looping = 18,
    Resident = 10,
    Shared = 44
};
inline const char* toString(InputKind v) {
    switch (v) {
        case InputKind::Open: return "Open";
        case InputKind::Sleeping: return "Sleeping";
        case InputKind::Occluded: return "Occluded";
        case InputKind::Closed: return "Closed";
        case InputKind::Retired: return "Retired";
        case InputKind::Trigger: return "Trigger";
        case InputKind::OneShot: return "OneShot";
        case InputKind::Draining: return "Draining";
        case InputKind::Evicted: return "Evicted";
        case InputKind::Looping: return "Looping";
        case InputKind::Resident: return "Resident";
        case InputKind::Shared: return "Shared";
    }
    return "?";
}

class BucketWriter {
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
class ShardReaderEx {
public:
    ShardReaderEx(const uint8_t* d, size_t n) : d_(d), n_(n) {}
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
struct BoneState {
    uint64_t health{};
    uint64_t anim{};
    uint16_t state{};
    uint64_t mask{};
    float yaw{};
    float posY{};
    float velZ{};
    float posX{};
    uint32_t ammo{};
};
inline void write(BucketWriter& w, const BoneState& s) {
    w.writeVarint(0x8806);
    w.writeBits(static_cast<uint64_t>(s.health), 32);
    w.writeBits(static_cast<uint64_t>(s.anim), 32);
    w.writeBits(static_cast<uint64_t>(s.state), 4);
    w.writeBits(static_cast<uint64_t>(s.mask), 32);
    w.writeFloat(s.yaw, -360.0f, 360.0f, 14);
    w.writeFloat(s.posY, -512.0f, 512.0f, 16);
    w.writeFloat(s.velZ, -512.0f, 512.0f, 18);
    w.writeFloat(s.posX, -360.0f, 360.0f, 14);
    w.writeBits(static_cast<uint64_t>(s.ammo), 8);
}
inline bool read(ShardReaderEx& r, BoneState& s) {
    if (r.readVarint() != 0x8806u) return false;
    s.health = static_cast<uint64_t>(r.readBits(32));
    s.anim = static_cast<uint64_t>(r.readBits(32));
    s.state = static_cast<uint16_t>(r.readBits(4));
    s.mask = static_cast<uint64_t>(r.readBits(32));
    s.yaw = r.readFloat(-360.0f, 360.0f, 14);
    s.posY = r.readFloat(-512.0f, 512.0f, 16);
    s.velZ = r.readFloat(-512.0f, 512.0f, 18);
    s.posX = r.readFloat(-360.0f, 360.0f, 14);
    s.ammo = static_cast<uint32_t>(r.readBits(8));
    return !r.bad();
}

} // namespace ath::net
