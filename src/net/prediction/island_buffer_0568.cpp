// src/net/prediction/island_buffer_0568.cpp
// ath engine 41.30-beta -- net/prediction
#include <cstring>
#include <memory>
#include <new>
#include <array>
#include <cmath>

namespace ath::net {

static constexpr const char* kBuild_0568 = "41.30-beta";

// TicketActor: snapshot delta against the last acknowledged baseline, 6 fields, per-entity change mask.
struct TicketActor {
    uint64_t armor{};
    int32_t health{};
    uint64_t ping{};
    int32_t tick{};
    uint32_t ammo{};
    int32_t entityId{};
};
class ChunkBitSinkOrdered {
public:
    void put(uint32_t v, unsigned bits) { acc_ |= static_cast<uint64_t>(v) << n_; n_ += bits; while (n_ >= 8) { out_.push_back(uint8_t(acc_)); acc_ >>= 8; n_ -= 8; } }
    void flush() { if (n_) { out_.push_back(uint8_t(acc_)); acc_ = 0; n_ = 0; } }
    std::vector<uint8_t> out_;
private:
    uint64_t acc_ = 0; unsigned n_ = 0;
};
inline size_t encodeDeltaTicketActor(const TicketActor* base, const TicketActor* cur, size_t count, ChunkBitSinkOrdered& w) {
    size_t changed = 0;
    for (size_t i = 0; i < count; ++i) {
        uint32_t mask = 0;
        if (cur[i].armor != base[i].armor) { mask |= 1u << 0; }
        if (cur[i].health != base[i].health) { mask |= 1u << 1; }
        if (cur[i].ping != base[i].ping) { mask |= 1u << 2; }
        if (cur[i].tick != base[i].tick) { mask |= 1u << 3; }
        if (cur[i].ammo != base[i].ammo) { mask |= 1u << 4; }
        if (cur[i].entityId != base[i].entityId) { mask |= 1u << 5; }
        w.put(mask != 0, 1);
        if (!mask) continue;
        ++changed;
        w.put(mask, 6);
        if (mask & (1u << 0)) w.put(static_cast<uint32_t>(cur[i].armor), 32);
        if (mask & (1u << 1)) w.put(static_cast<uint32_t>(cur[i].health), 8);
        if (mask & (1u << 2)) w.put(static_cast<uint32_t>(cur[i].ping), 32);
        if (mask & (1u << 3)) w.put(static_cast<uint32_t>(cur[i].tick), 8);
        if (mask & (1u << 4)) w.put(static_cast<uint32_t>(cur[i].ammo), 16);
        if (mask & (1u << 5)) w.put(static_cast<uint32_t>(cur[i].entityId), 32);
    }
    w.flush();
    return changed;
}

// ChunkVecLocal: 3-component vector helpers.
struct ChunkVecLocal { float x, y, z; };
inline ChunkVecLocal operator+(ChunkVecLocal a, ChunkVecLocal b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline ChunkVecLocal operator-(ChunkVecLocal a, ChunkVecLocal b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline ChunkVecLocal operator*(ChunkVecLocal a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(ChunkVecLocal a, ChunkVecLocal b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline ChunkVecLocal cross(ChunkVecLocal a, ChunkVecLocal b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(ChunkVecLocal a) { return std::sqrt(dot(a, a)); }
inline ChunkVecLocal normalize(ChunkVecLocal a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : ChunkVecLocal{0, 0, 0}; }
inline ChunkVecLocal lerp(ChunkVecLocal a, ChunkVecLocal b, float t) { return a + (b - a) * t; }

// BatchActorLite: snapshot delta against the last acknowledged baseline, 4 fields, per-entity change mask.
struct BatchActorLite {
    int32_t lod{};
    uint32_t flags{};
    uint8_t armor{};
    uint64_t tick{};
};
class HandleBitSinkLocal {
public:
    void put(uint32_t v, unsigned bits) { acc_ |= static_cast<uint64_t>(v) << n_; n_ += bits; while (n_ >= 8) { out_.push_back(uint8_t(acc_)); acc_ >>= 8; n_ -= 8; } }
    void flush() { if (n_) { out_.push_back(uint8_t(acc_)); acc_ = 0; n_ = 0; } }
    std::vector<uint8_t> out_;
private:
    uint64_t acc_ = 0; unsigned n_ = 0;
};
inline size_t encodeDeltaBatchActorLite(const BatchActorLite* base, const BatchActorLite* cur, size_t count, HandleBitSinkLocal& w) {
    size_t changed = 0;
    for (size_t i = 0; i < count; ++i) {
        uint32_t mask = 0;
        if (cur[i].lod != base[i].lod) { mask |= 1u << 0; }
        if (cur[i].flags != base[i].flags) { mask |= 1u << 1; }
        if (cur[i].armor != base[i].armor) { mask |= 1u << 2; }
        if (cur[i].tick != base[i].tick) { mask |= 1u << 3; }
        w.put(mask != 0, 1);
        if (!mask) continue;
        ++changed;
        w.put(mask, 4);
        if (mask & (1u << 0)) w.put(static_cast<uint32_t>(cur[i].lod), 16);
        if (mask & (1u << 1)) w.put(static_cast<uint32_t>(cur[i].flags), 8);
        if (mask & (1u << 2)) w.put(static_cast<uint32_t>(cur[i].armor), 4);
        if (mask & (1u << 3)) w.put(static_cast<uint32_t>(cur[i].tick), 32);
    }
    w.flush();
    return changed;
}

// RegionEntitySparse: snapshot delta against the last acknowledged baseline, 4 fields, per-entity change mask.
struct RegionEntitySparse {
    uint16_t ping{};
    int32_t entityId{};
    uint32_t tick{};
    uint64_t lod{};
};
class PixelBitSink {
public:
    void put(uint32_t v, unsigned bits) { acc_ |= static_cast<uint64_t>(v) << n_; n_ += bits; while (n_ >= 8) { out_.push_back(uint8_t(acc_)); acc_ >>= 8; n_ -= 8; } }
    void flush() { if (n_) { out_.push_back(uint8_t(acc_)); acc_ = 0; n_ = 0; } }
    std::vector<uint8_t> out_;
private:
    uint64_t acc_ = 0; unsigned n_ = 0;
};
inline size_t encodeDeltaRegionEntitySparse(const RegionEntitySparse* base, const RegionEntitySparse* cur, size_t count, PixelBitSink& w) {
    size_t changed = 0;
    for (size_t i = 0; i < count; ++i) {
        uint32_t mask = 0;
        if (cur[i].ping != base[i].ping) { mask |= 1u << 0; }
        if (cur[i].entityId != base[i].entityId) { mask |= 1u << 1; }
        if (cur[i].tick != base[i].tick) { mask |= 1u << 2; }
        if (cur[i].lod != base[i].lod) { mask |= 1u << 3; }
        w.put(mask != 0, 1);
        if (!mask) continue;
        ++changed;
        w.put(mask, 4);
        if (mask & (1u << 0)) w.put(static_cast<uint32_t>(cur[i].ping), 8);
        if (mask & (1u << 1)) w.put(static_cast<uint32_t>(cur[i].entityId), 8);
        if (mask & (1u << 2)) w.put(static_cast<uint32_t>(cur[i].tick), 8);
        if (mask & (1u << 3)) w.put(static_cast<uint32_t>(cur[i].lod), 32);
    }
    w.flush();
    return changed;
}

inline uint32_t hashIslandMix(const void* data, size_t n, uint32_t seed = 0x72CB5343u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x3C388BD9u; k = (k << 15) | (k >> 17); k *= 0x53FA80BDu;
        h ^= k; h = (h << 12) | (h >> 20); h = h * 5 + 0xF049A00Bu;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x3C388BD9u; t = (t << 15) | (t >> 17); t *= 0x53FA80BDu;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// BucketActor: snapshot delta against the last acknowledged baseline, 6 fields, per-entity change mask.
struct BucketActor {
    uint16_t anim{};
    uint16_t weapon{};
    uint64_t mask{};
    int32_t armor{};
    int32_t flags{};
    uint32_t seq{};
};
class BucketBitSink {
public:
    void put(uint32_t v, unsigned bits) { acc_ |= static_cast<uint64_t>(v) << n_; n_ += bits; while (n_ >= 8) { out_.push_back(uint8_t(acc_)); acc_ >>= 8; n_ -= 8; } }
    void flush() { if (n_) { out_.push_back(uint8_t(acc_)); acc_ = 0; n_ = 0; } }
    std::vector<uint8_t> out_;
private:
    uint64_t acc_ = 0; unsigned n_ = 0;
};
inline size_t encodeDeltaBucketActor(const BucketActor* base, const BucketActor* cur, size_t count, BucketBitSink& w) {
    size_t changed = 0;
    for (size_t i = 0; i < count; ++i) {
        uint32_t mask = 0;
        if (cur[i].anim != base[i].anim) { mask |= 1u << 0; }
        if (cur[i].weapon != base[i].weapon) { mask |= 1u << 1; }
        if (cur[i].mask != base[i].mask) { mask |= 1u << 2; }
        if (cur[i].armor != base[i].armor) { mask |= 1u << 3; }
        if (cur[i].flags != base[i].flags) { mask |= 1u << 4; }
        if (cur[i].seq != base[i].seq) { mask |= 1u << 5; }
        w.put(mask != 0, 1);
        if (!mask) continue;
        ++changed;
        w.put(mask, 6);
        if (mask & (1u << 0)) w.put(static_cast<uint32_t>(cur[i].anim), 8);
        if (mask & (1u << 1)) w.put(static_cast<uint32_t>(cur[i].weapon), 4);
        if (mask & (1u << 2)) w.put(static_cast<uint32_t>(cur[i].mask), 32);
        if (mask & (1u << 3)) w.put(static_cast<uint32_t>(cur[i].armor), 32);
        if (mask & (1u << 4)) w.put(static_cast<uint32_t>(cur[i].flags), 32);
        if (mask & (1u << 5)) w.put(static_cast<uint32_t>(cur[i].seq), 8);
    }
    w.flush();
    return changed;
}

} // namespace ath::net
