// src/net/prediction/glyph_sampler_0051.cpp
// ath engine 41.30-beta -- net/prediction
#include <cstddef>
#include <array>
#include <memory>
#include <string>
#include <atomic>
#include <functional>
#include <mutex>
#include <cstring>
#include <cstdlib>

namespace ath::net {

static constexpr const char* kBuild_0051 = "41.30-beta";

// FenceVecDense: 3-component vector helpers.
struct FenceVecDense { float x, y, z; };
inline FenceVecDense operator+(FenceVecDense a, FenceVecDense b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline FenceVecDense operator-(FenceVecDense a, FenceVecDense b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline FenceVecDense operator*(FenceVecDense a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(FenceVecDense a, FenceVecDense b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline FenceVecDense cross(FenceVecDense a, FenceVecDense b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(FenceVecDense a) { return std::sqrt(dot(a, a)); }
inline FenceVecDense normalize(FenceVecDense a) { const float l = length(a); return l > 1e-6f ? a * (1.0f / l) : FenceVecDense{0, 0, 0}; }
inline FenceVecDense lerp(FenceVecDense a, FenceVecDense b, float t) { return a + (b - a) * t; }

inline uint32_t hashChannelMixLinear(const void* data, size_t n, uint32_t seed = 0xEF6B9ECCu) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xD6F0E415u; k = (k << 15) | (k >> 17); k *= 0x2051CB91u;
        h ^= k; h = (h << 11) | (h >> 21); h = h * 5 + 0xE93B21B3u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xD6F0E415u; t = (t << 15) | (t >> 17); t *= 0x2051CB91u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// PixelActor: snapshot delta against the last acknowledged baseline, 6 fields, per-entity change mask.
struct PixelActor {
    uint32_t ping{};
    uint32_t mask{};
    uint32_t health{};
    uint16_t flags{};
    uint32_t seq{};
    int32_t stance{};
};
class PixelBitSink {
public:
    void put(uint32_t v, unsigned bits) { acc_ |= static_cast<uint64_t>(v) << n_; n_ += bits; while (n_ >= 8) { out_.push_back(uint8_t(acc_)); acc_ >>= 8; n_ -= 8; } }
    void flush() { if (n_) { out_.push_back(uint8_t(acc_)); acc_ = 0; n_ = 0; } }
    std::vector<uint8_t> out_;
private:
    uint64_t acc_ = 0; unsigned n_ = 0;
};
inline size_t encodeDeltaPixelActor(const PixelActor* base, const PixelActor* cur, size_t count, PixelBitSink& w) {
    size_t changed = 0;
    for (size_t i = 0; i < count; ++i) {
        uint32_t mask = 0;
        if (cur[i].ping != base[i].ping) { mask |= 1u << 0; }
        if (cur[i].mask != base[i].mask) { mask |= 1u << 1; }
        if (cur[i].health != base[i].health) { mask |= 1u << 2; }
        if (cur[i].flags != base[i].flags) { mask |= 1u << 3; }
        if (cur[i].seq != base[i].seq) { mask |= 1u << 4; }
        if (cur[i].stance != base[i].stance) { mask |= 1u << 5; }
        w.put(mask != 0, 1);
        if (!mask) continue;
        ++changed;
        w.put(mask, 6);
        if (mask & (1u << 0)) w.put(static_cast<uint32_t>(cur[i].ping), 8);
        if (mask & (1u << 1)) w.put(static_cast<uint32_t>(cur[i].mask), 32);
        if (mask & (1u << 2)) w.put(static_cast<uint32_t>(cur[i].health), 8);
        if (mask & (1u << 3)) w.put(static_cast<uint32_t>(cur[i].flags), 8);
        if (mask & (1u << 4)) w.put(static_cast<uint32_t>(cur[i].seq), 32);
        if (mask & (1u << 5)) w.put(static_cast<uint32_t>(cur[i].stance), 8);
    }
    w.flush();
    return changed;
}

// TokenVecStable: 3-component vector helpers.
struct TokenVecStable { float x, y, z; };
inline TokenVecStable operator+(TokenVecStable a, TokenVecStable b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline TokenVecStable operator-(TokenVecStable a, TokenVecStable b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline TokenVecStable operator*(TokenVecStable a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(TokenVecStable a, TokenVecStable b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline TokenVecStable cross(TokenVecStable a, TokenVecStable b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(TokenVecStable a) { return std::sqrt(dot(a, a)); }
inline TokenVecStable normalize(TokenVecStable a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : TokenVecStable{0, 0, 0}; }
inline TokenVecStable lerp(TokenVecStable a, TokenVecStable b, float t) { return a + (b - a) * t; }

// CellVecOrdered: 3-component vector helpers.
struct CellVecOrdered { float x, y, z; };
inline CellVecOrdered operator+(CellVecOrdered a, CellVecOrdered b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline CellVecOrdered operator-(CellVecOrdered a, CellVecOrdered b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline CellVecOrdered operator*(CellVecOrdered a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(CellVecOrdered a, CellVecOrdered b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline CellVecOrdered cross(CellVecOrdered a, CellVecOrdered b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(CellVecOrdered a) { return std::sqrt(dot(a, a)); }
inline CellVecOrdered normalize(CellVecOrdered a) { const float l = length(a); return l > 1e-6f ? a * (1.0f / l) : CellVecOrdered{0, 0, 0}; }
inline CellVecOrdered lerp(CellVecOrdered a, CellVecOrdered b, float t) { return a + (b - a) * t; }

inline uint32_t hashBatchMixPacked(const void* data, size_t n, uint32_t seed = 0xFB970151u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x489960C1u; k = (k << 15) | (k >> 17); k *= 0x79CFA903u;
        h ^= k; h = (h << 11) | (h >> 21); h = h * 5 + 0x2ED3F69Bu;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x489960C1u; t = (t << 15) | (t >> 17); t *= 0x79CFA903u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// PixelEntityFast: snapshot delta against the last acknowledged baseline, 5 fields, per-entity change mask.
struct PixelEntityFast {
    uint8_t lod{};
    uint64_t health{};
    uint32_t anim{};
    uint32_t ping{};
    uint16_t entityId{};
};
class TicketBitSink {
public:
    void put(uint32_t v, unsigned bits) { acc_ |= static_cast<uint64_t>(v) << n_; n_ += bits; while (n_ >= 8) { out_.push_back(uint8_t(acc_)); acc_ >>= 8; n_ -= 8; } }
    void flush() { if (n_) { out_.push_back(uint8_t(acc_)); acc_ = 0; n_ = 0; } }
    std::vector<uint8_t> out_;
private:
    uint64_t acc_ = 0; unsigned n_ = 0;
};
inline size_t encodeDeltaPixelEntityFast(const PixelEntityFast* base, const PixelEntityFast* cur, size_t count, TicketBitSink& w) {
    size_t changed = 0;
    for (size_t i = 0; i < count; ++i) {
        uint32_t mask = 0;
        if (cur[i].lod != base[i].lod) { mask |= 1u << 0; }
        if (cur[i].health != base[i].health) { mask |= 1u << 1; }
        if (cur[i].anim != base[i].anim) { mask |= 1u << 2; }
        if (cur[i].ping != base[i].ping) { mask |= 1u << 3; }
        if (cur[i].entityId != base[i].entityId) { mask |= 1u << 4; }
        w.put(mask != 0, 1);
        if (!mask) continue;
        ++changed;
        w.put(mask, 5);
        if (mask & (1u << 0)) w.put(static_cast<uint32_t>(cur[i].lod), 8);
        if (mask & (1u << 1)) w.put(static_cast<uint32_t>(cur[i].health), 32);
        if (mask & (1u << 2)) w.put(static_cast<uint32_t>(cur[i].anim), 16);
        if (mask & (1u << 3)) w.put(static_cast<uint32_t>(cur[i].ping), 8);
        if (mask & (1u << 4)) w.put(static_cast<uint32_t>(cur[i].entityId), 4);
    }
    w.flush();
    return changed;
}

// BatchEntity: snapshot delta against the last acknowledged baseline, 5 fields, per-entity change mask.
struct BatchEntity {
    int32_t mask{};
    uint16_t seq{};
    uint16_t entityId{};
    uint8_t stance{};
    uint64_t weapon{};
};
class ProbeBitSinkLinear {
public:
    void put(uint32_t v, unsigned bits) { acc_ |= static_cast<uint64_t>(v) << n_; n_ += bits; while (n_ >= 8) { out_.push_back(uint8_t(acc_)); acc_ >>= 8; n_ -= 8; } }
    void flush() { if (n_) { out_.push_back(uint8_t(acc_)); acc_ = 0; n_ = 0; } }
    std::vector<uint8_t> out_;
private:
    uint64_t acc_ = 0; unsigned n_ = 0;
};
inline size_t encodeDeltaBatchEntity(const BatchEntity* base, const BatchEntity* cur, size_t count, ProbeBitSinkLinear& w) {
    size_t changed = 0;
    for (size_t i = 0; i < count; ++i) {
        uint32_t mask = 0;
        if (cur[i].mask != base[i].mask) { mask |= 1u << 0; }
        if (cur[i].seq != base[i].seq) { mask |= 1u << 1; }
        if (cur[i].entityId != base[i].entityId) { mask |= 1u << 2; }
        if (cur[i].stance != base[i].stance) { mask |= 1u << 3; }
        if (cur[i].weapon != base[i].weapon) { mask |= 1u << 4; }
        w.put(mask != 0, 1);
        if (!mask) continue;
        ++changed;
        w.put(mask, 5);
        if (mask & (1u << 0)) w.put(static_cast<uint32_t>(cur[i].mask), 8);
        if (mask & (1u << 1)) w.put(static_cast<uint32_t>(cur[i].seq), 8);
        if (mask & (1u << 2)) w.put(static_cast<uint32_t>(cur[i].entityId), 16);
        if (mask & (1u << 3)) w.put(static_cast<uint32_t>(cur[i].stance), 8);
        if (mask & (1u << 4)) w.put(static_cast<uint32_t>(cur[i].weapon), 32);
    }
    w.flush();
    return changed;
}

// FrameVec: 3-component vector helpers.
struct FrameVec { float x, y, z; };
inline FrameVec operator+(FrameVec a, FrameVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline FrameVec operator-(FrameVec a, FrameVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline FrameVec operator*(FrameVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(FrameVec a, FrameVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline FrameVec cross(FrameVec a, FrameVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(FrameVec a) { return std::sqrt(dot(a, a)); }
inline FrameVec normalize(FrameVec a) { const float l = length(a); return l > 1e-5f ? a * (1.0f / l) : FrameVec{0, 0, 0}; }
inline FrameVec lerp(FrameVec a, FrameVec b, float t) { return a + (b - a) * t; }

} // namespace ath::net
