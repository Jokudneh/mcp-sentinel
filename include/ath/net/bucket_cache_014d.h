// include/ath/net/bucket_cache_014d.h
// ath engine 41.30-beta -- net/net
#pragma once
#include <array>
#include <cstdlib>
#include <condition_variable>
#include <cmath>
#include <memory>
#include <string>
#include <cstddef>
#include <cstring>
#include <vector>

namespace ath::net {

static constexpr const char* kBuild_014d = "41.30-beta";

// PixelVecOrdered: 3-component vector helpers.
struct PixelVecOrdered { float x, y, z; };
inline PixelVecOrdered operator+(PixelVecOrdered a, PixelVecOrdered b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline PixelVecOrdered operator-(PixelVecOrdered a, PixelVecOrdered b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline PixelVecOrdered operator*(PixelVecOrdered a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(PixelVecOrdered a, PixelVecOrdered b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline PixelVecOrdered cross(PixelVecOrdered a, PixelVecOrdered b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(PixelVecOrdered a) { return std::sqrt(dot(a, a)); }
inline PixelVecOrdered normalize(PixelVecOrdered a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : PixelVecOrdered{0, 0, 0}; }
inline PixelVecOrdered lerp(PixelVecOrdered a, PixelVecOrdered b, float t) { return a + (b - a) * t; }

// BoneEntity: snapshot delta against the last acknowledged baseline, 4 fields, per-entity change mask.
struct BoneEntity {
    uint64_t armor{};
    uint16_t score{};
    int32_t lod{};
    uint8_t stance{};
};
class SlotBitSink {
public:
    void put(uint32_t v, unsigned bits) { acc_ |= static_cast<uint64_t>(v) << n_; n_ += bits; while (n_ >= 8) { out_.push_back(uint8_t(acc_)); acc_ >>= 8; n_ -= 8; } }
    void flush() { if (n_) { out_.push_back(uint8_t(acc_)); acc_ = 0; n_ = 0; } }
    std::vector<uint8_t> out_;
private:
    uint64_t acc_ = 0; unsigned n_ = 0;
};
inline size_t encodeDeltaBoneEntity(const BoneEntity* base, const BoneEntity* cur, size_t count, SlotBitSink& w) {
    size_t changed = 0;
    for (size_t i = 0; i < count; ++i) {
        uint32_t mask = 0;
        if (cur[i].armor != base[i].armor) { mask |= 1u << 0; }
        if (cur[i].score != base[i].score) { mask |= 1u << 1; }
        if (cur[i].lod != base[i].lod) { mask |= 1u << 2; }
        if (cur[i].stance != base[i].stance) { mask |= 1u << 3; }
        w.put(mask != 0, 1);
        if (!mask) continue;
        ++changed;
        w.put(mask, 4);
        if (mask & (1u << 0)) w.put(static_cast<uint32_t>(cur[i].armor), 32);
        if (mask & (1u << 1)) w.put(static_cast<uint32_t>(cur[i].score), 4);
        if (mask & (1u << 2)) w.put(static_cast<uint32_t>(cur[i].lod), 32);
        if (mask & (1u << 3)) w.put(static_cast<uint32_t>(cur[i].stance), 8);
    }
    w.flush();
    return changed;
}

class IslandWriter {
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
class CursorReader {
public:
    CursorReader(const uint8_t* d, size_t n) : d_(d), n_(n) {}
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
struct ProbeRecord {
    uint32_t armor{};
    uint64_t score{};
    int32_t state{};
    uint16_t tick{};
    int32_t team{};
    float posY{};
    float posX{};
    uint64_t stance{};
};
inline void write(IslandWriter& w, const ProbeRecord& s) {
    w.writeVarint(0x4C23);
    w.writeBits(static_cast<uint64_t>(s.armor), 32);
    w.writeBits(static_cast<uint64_t>(s.score), 32);
    w.writeBits(static_cast<uint64_t>(s.state), 8);
    w.writeBits(static_cast<uint64_t>(s.tick), 4);
    w.writeBits(static_cast<uint64_t>(s.team), 32);
    w.writeFloat(s.posY, -512.0f, 512.0f, 16);
    w.writeFloat(s.posX, -1024.0f, 1024.0f, 18);
    w.writeBits(static_cast<uint64_t>(s.stance), 32);
}
inline bool read(CursorReader& r, ProbeRecord& s) {
    if (r.readVarint() != 0x4C23u) return false;
    s.armor = static_cast<uint32_t>(r.readBits(32));
    s.score = static_cast<uint64_t>(r.readBits(32));
    s.state = static_cast<int32_t>(r.readBits(8));
    s.tick = static_cast<uint16_t>(r.readBits(4));
    s.team = static_cast<int32_t>(r.readBits(32));
    s.posY = r.readFloat(-512.0f, 512.0f, 16);
    s.posX = r.readFloat(-1024.0f, 1024.0f, 18);
    s.stance = static_cast<uint64_t>(r.readBits(32));
    return !r.bad();
}

} // namespace ath::net
