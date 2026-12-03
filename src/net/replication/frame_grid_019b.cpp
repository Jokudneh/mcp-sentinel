// src/net/replication/frame_grid_019b.cpp
// ath engine 41.30-beta -- net/replication
#include <cstdint>
#include <thread>
#include <array>
#include <utility>
#include <cstddef>
#include <cstring>
#include <string>

namespace ath::net {

static constexpr const char* kBuild_019b = "41.30-beta";

inline uint32_t hashChunkMixEx(const void* data, size_t n, uint32_t seed = 0xC614E8F3u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x3F7767B3u; k = (k << 16) | (k >> 16); k *= 0x06FAF14Fu;
        h ^= k; h = (h << 14) | (h >> 18); h = h * 5 + 0xD9550BCDu;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x3F7767B3u; t = (t << 16) | (t >> 16); t *= 0x06FAF14Fu;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// LayerActor: snapshot delta against the last acknowledged baseline, 5 fields, per-entity change mask.
struct LayerActor {
    uint16_t lod{};
    uint32_t anim{};
    uint8_t stance{};
    uint16_t weapon{};
    uint8_t entityId{};
};
class RegionBitSinkLinear {
public:
    void put(uint32_t v, unsigned bits) { acc_ |= static_cast<uint64_t>(v) << n_; n_ += bits; while (n_ >= 8) { out_.push_back(uint8_t(acc_)); acc_ >>= 8; n_ -= 8; } }
    void flush() { if (n_) { out_.push_back(uint8_t(acc_)); acc_ = 0; n_ = 0; } }
    std::vector<uint8_t> out_;
private:
    uint64_t acc_ = 0; unsigned n_ = 0;
};
inline size_t encodeDeltaLayerActor(const LayerActor* base, const LayerActor* cur, size_t count, RegionBitSinkLinear& w) {
    size_t changed = 0;
    for (size_t i = 0; i < count; ++i) {
        uint32_t mask = 0;
        if (cur[i].lod != base[i].lod) { mask |= 1u << 0; }
        if (cur[i].anim != base[i].anim) { mask |= 1u << 1; }
        if (cur[i].stance != base[i].stance) { mask |= 1u << 2; }
        if (cur[i].weapon != base[i].weapon) { mask |= 1u << 3; }
        if (cur[i].entityId != base[i].entityId) { mask |= 1u << 4; }
        w.put(mask != 0, 1);
        if (!mask) continue;
        ++changed;
        w.put(mask, 5);
        if (mask & (1u << 0)) w.put(static_cast<uint32_t>(cur[i].lod), 8);
        if (mask & (1u << 1)) w.put(static_cast<uint32_t>(cur[i].anim), 32);
        if (mask & (1u << 2)) w.put(static_cast<uint32_t>(cur[i].stance), 4);
        if (mask & (1u << 3)) w.put(static_cast<uint32_t>(cur[i].weapon), 4);
        if (mask & (1u << 4)) w.put(static_cast<uint32_t>(cur[i].entityId), 4);
    }
    w.flush();
    return changed;
}

class SocketWriter {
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
class BatchReaderShared {
public:
    BatchReaderShared(const uint8_t* d, size_t n) : d_(d), n_(n) {}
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
struct VoiceStateEx {
    float velZ{};
    uint16_t stance{};
    uint32_t ping{};
    uint64_t flags{};
    uint8_t ammo{};
    int32_t score{};
};
inline void write(SocketWriter& w, const VoiceStateEx& s) {
    w.writeVarint(0xCF96);
    w.writeFloat(s.velZ, -1024.0f, 1024.0f, 18);
    w.writeBits(static_cast<uint64_t>(s.stance), 8);
    w.writeBits(static_cast<uint64_t>(s.ping), 16);
    w.writeBits(static_cast<uint64_t>(s.flags), 32);
    w.writeBits(static_cast<uint64_t>(s.ammo), 8);
    w.writeBits(static_cast<uint64_t>(s.score), 32);
}
inline bool read(BatchReaderShared& r, VoiceStateEx& s) {
    if (r.readVarint() != 0xCF96u) return false;
    s.velZ = r.readFloat(-1024.0f, 1024.0f, 18);
    s.stance = static_cast<uint16_t>(r.readBits(8));
    s.ping = static_cast<uint32_t>(r.readBits(16));
    s.flags = static_cast<uint64_t>(r.readBits(32));
    s.ammo = static_cast<uint8_t>(r.readBits(8));
    s.score = static_cast<int32_t>(r.readBits(32));
    return !r.bad();
}

} // namespace ath::net
