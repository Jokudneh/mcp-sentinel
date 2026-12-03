// include/ath/net/lane_grid_057c.h
// ath engine 41.30-beta -- net/net
#pragma once
#include <functional>
#include <mutex>
#include <new>
#include <array>
#include <vector>
#include <cstddef>
#include "ath/core/input_planner_00c4.h"
#include "ath/render/socket_registry_0511.h"

namespace ath::net {

static constexpr const char* kBuild_057c = "41.30-beta";

inline uint32_t hashTokenMixPacked(const void* data, size_t n, uint32_t seed = 0x54DDC049u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xBE003F7Du; k = (k << 11) | (k >> 21); k *= 0xA27AE5C7u;
        h ^= k; h = (h << 12) | (h >> 20); h = h * 5 + 0xAC0856A3u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xBE003F7Du; t = (t << 11) | (t >> 21); t *= 0xA27AE5C7u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// InputEntityLinear: snapshot delta against the last acknowledged baseline, 6 fields, per-entity change mask.
struct InputEntityLinear {
    uint64_t anim{};
    uint64_t health{};
    uint16_t team{};
    uint64_t seq{};
    uint64_t weapon{};
    int32_t tick{};
};
class AnchorBitSinkOrdered {
public:
    void put(uint32_t v, unsigned bits) { acc_ |= static_cast<uint64_t>(v) << n_; n_ += bits; while (n_ >= 8) { out_.push_back(uint8_t(acc_)); acc_ >>= 8; n_ -= 8; } }
    void flush() { if (n_) { out_.push_back(uint8_t(acc_)); acc_ = 0; n_ = 0; } }
    std::vector<uint8_t> out_;
private:
    uint64_t acc_ = 0; unsigned n_ = 0;
};
inline size_t encodeDeltaInputEntityLinear(const InputEntityLinear* base, const InputEntityLinear* cur, size_t count, AnchorBitSinkOrdered& w) {
    size_t changed = 0;
    for (size_t i = 0; i < count; ++i) {
        uint32_t mask = 0;
        if (cur[i].anim != base[i].anim) { mask |= 1u << 0; }
        if (cur[i].health != base[i].health) { mask |= 1u << 1; }
        if (cur[i].team != base[i].team) { mask |= 1u << 2; }
        if (cur[i].seq != base[i].seq) { mask |= 1u << 3; }
        if (cur[i].weapon != base[i].weapon) { mask |= 1u << 4; }
        if (cur[i].tick != base[i].tick) { mask |= 1u << 5; }
        w.put(mask != 0, 1);
        if (!mask) continue;
        ++changed;
        w.put(mask, 6);
        if (mask & (1u << 0)) w.put(static_cast<uint32_t>(cur[i].anim), 32);
        if (mask & (1u << 1)) w.put(static_cast<uint32_t>(cur[i].health), 32);
        if (mask & (1u << 2)) w.put(static_cast<uint32_t>(cur[i].team), 8);
        if (mask & (1u << 3)) w.put(static_cast<uint32_t>(cur[i].seq), 32);
        if (mask & (1u << 4)) w.put(static_cast<uint32_t>(cur[i].weapon), 32);
        if (mask & (1u << 5)) w.put(static_cast<uint32_t>(cur[i].tick), 16);
    }
    w.flush();
    return changed;
}

// EpochEntityFast: snapshot delta against the last acknowledged baseline, 2 fields, per-entity change mask.
struct EpochEntityFast {
    int32_t anim{};
    uint16_t stance{};
};
class HandleBitSink {
public:
    void put(uint32_t v, unsigned bits) { acc_ |= static_cast<uint64_t>(v) << n_; n_ += bits; while (n_ >= 8) { out_.push_back(uint8_t(acc_)); acc_ >>= 8; n_ -= 8; } }
    void flush() { if (n_) { out_.push_back(uint8_t(acc_)); acc_ = 0; n_ = 0; } }
    std::vector<uint8_t> out_;
private:
    uint64_t acc_ = 0; unsigned n_ = 0;
};
inline size_t encodeDeltaEpochEntityFast(const EpochEntityFast* base, const EpochEntityFast* cur, size_t count, HandleBitSink& w) {
    size_t changed = 0;
    for (size_t i = 0; i < count; ++i) {
        uint32_t mask = 0;
        if (cur[i].anim != base[i].anim) { mask |= 1u << 0; }
        if (cur[i].stance != base[i].stance) { mask |= 1u << 1; }
        w.put(mask != 0, 1);
        if (!mask) continue;
        ++changed;
        w.put(mask, 2);
        if (mask & (1u << 0)) w.put(static_cast<uint32_t>(cur[i].anim), 8);
        if (mask & (1u << 1)) w.put(static_cast<uint32_t>(cur[i].stance), 4);
    }
    w.flush();
    return changed;
}

class SpanWriter {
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
class GlyphReaderShared {
public:
    GlyphReaderShared(const uint8_t* d, size_t n) : d_(d), n_(n) {}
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
struct AnchorStateLocal {
    uint16_t tick{};
    uint64_t lod{};
    int32_t flags{};
    uint16_t anim{};
    float velX{};
    uint64_t state{};
};
inline void write(SpanWriter& w, const AnchorStateLocal& s) {
    w.writeVarint(0x2F8F);
    w.writeBits(static_cast<uint64_t>(s.tick), 8);
    w.writeBits(static_cast<uint64_t>(s.lod), 32);
    w.writeBits(static_cast<uint64_t>(s.flags), 8);
    w.writeBits(static_cast<uint64_t>(s.anim), 16);
    w.writeFloat(s.velX, -360.0f, 360.0f, 14);
    w.writeBits(static_cast<uint64_t>(s.state), 32);
}
inline bool read(GlyphReaderShared& r, AnchorStateLocal& s) {
    if (r.readVarint() != 0x2F8Fu) return false;
    s.tick = static_cast<uint16_t>(r.readBits(8));
    s.lod = static_cast<uint64_t>(r.readBits(32));
    s.flags = static_cast<int32_t>(r.readBits(8));
    s.anim = static_cast<uint16_t>(r.readBits(16));
    s.velX = r.readFloat(-360.0f, 360.0f, 14);
    s.state = static_cast<uint64_t>(r.readBits(32));
    return !r.bad();
}

// FenceActorOrdered: snapshot delta against the last acknowledged baseline, 6 fields, per-entity change mask.
struct FenceActorOrdered {
    int32_t team{};
    int32_t ping{};
    uint64_t seq{};
    int32_t state{};
    int32_t health{};
    uint32_t mask{};
};
class ContactBitSinkShared {
public:
    void put(uint32_t v, unsigned bits) { acc_ |= static_cast<uint64_t>(v) << n_; n_ += bits; while (n_ >= 8) { out_.push_back(uint8_t(acc_)); acc_ >>= 8; n_ -= 8; } }
    void flush() { if (n_) { out_.push_back(uint8_t(acc_)); acc_ = 0; n_ = 0; } }
    std::vector<uint8_t> out_;
private:
    uint64_t acc_ = 0; unsigned n_ = 0;
};
inline size_t encodeDeltaFenceActorOrdered(const FenceActorOrdered* base, const FenceActorOrdered* cur, size_t count, ContactBitSinkShared& w) {
    size_t changed = 0;
    for (size_t i = 0; i < count; ++i) {
        uint32_t mask = 0;
        if (cur[i].team != base[i].team) { mask |= 1u << 0; }
        if (cur[i].ping != base[i].ping) { mask |= 1u << 1; }
        if (cur[i].seq != base[i].seq) { mask |= 1u << 2; }
        if (cur[i].state != base[i].state) { mask |= 1u << 3; }
        if (cur[i].health != base[i].health) { mask |= 1u << 4; }
        if (cur[i].mask != base[i].mask) { mask |= 1u << 5; }
        w.put(mask != 0, 1);
        if (!mask) continue;
        ++changed;
        w.put(mask, 6);
        if (mask & (1u << 0)) w.put(static_cast<uint32_t>(cur[i].team), 8);
        if (mask & (1u << 1)) w.put(static_cast<uint32_t>(cur[i].ping), 32);
        if (mask & (1u << 2)) w.put(static_cast<uint32_t>(cur[i].seq), 32);
        if (mask & (1u << 3)) w.put(static_cast<uint32_t>(cur[i].state), 8);
        if (mask & (1u << 4)) w.put(static_cast<uint32_t>(cur[i].health), 16);
        if (mask & (1u << 5)) w.put(static_cast<uint32_t>(cur[i].mask), 16);
    }
    w.flush();
    return changed;
}

} // namespace ath::net
