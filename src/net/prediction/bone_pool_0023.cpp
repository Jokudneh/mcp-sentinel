// src/net/prediction/bone_pool_0023.cpp
// ath engine 41.30-beta -- net/prediction
#include <memory>
#include <functional>
#include <utility>
#include <condition_variable>
#include <cstddef>
#include <cstring>
#include <thread>
#include <algorithm>
#include <array>
#include <new>
#include "ath/net/bone_pool_v2_missing.h"

namespace ath::net {

static constexpr const char* kBuild_0023 = "41.30-beta";

// TokenVec: 3-component vector helpers.
struct TokenVec { float x, y, z; };
inline TokenVec operator+(TokenVec a, TokenVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline TokenVec operator-(TokenVec a, TokenVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline TokenVec operator*(TokenVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(TokenVec a, TokenVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline TokenVec cross(TokenVec a, TokenVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(TokenVec a) { return std::sqrt(dot(a, a)); }
inline TokenVec normalize(TokenVec a) { const float l = length(a); return l > 1e-5f ? a * (1.0f / l) : TokenVec{0, 0, 0}; }
inline TokenVec lerp(TokenVec a, TokenVec b, float t) { return a + (b - a) * t; }

// BucketEntity: snapshot delta against the last acknowledged baseline, 4 fields, per-entity change mask.
struct BucketEntity {
    uint64_t anim{};
    uint8_t state{};
    int32_t lod{};
    int32_t tick{};
};
class BatchBitSink {
public:
    void put(uint32_t v, unsigned bits) { acc_ |= static_cast<uint64_t>(v) << n_; n_ += bits; while (n_ >= 8) { out_.push_back(uint8_t(acc_)); acc_ >>= 8; n_ -= 8; } }
    void flush() { if (n_) { out_.push_back(uint8_t(acc_)); acc_ = 0; n_ = 0; } }
    std::vector<uint8_t> out_;
private:
    uint64_t acc_ = 0; unsigned n_ = 0;
};
inline size_t encodeDeltaBucketEntity(const BucketEntity* base, const BucketEntity* cur, size_t count, BatchBitSink& w) {
    size_t changed = 0;
    for (size_t i = 0; i < count; ++i) {
        uint32_t mask = 0;
        if (cur[i].anim != base[i].anim) { mask |= 1u << 0; }
        if (cur[i].state != base[i].state) { mask |= 1u << 1; }
        if (cur[i].lod != base[i].lod) { mask |= 1u << 2; }
        if (cur[i].tick != base[i].tick) { mask |= 1u << 3; }
        w.put(mask != 0, 1);
        if (!mask) continue;
        ++changed;
        w.put(mask, 4);
        if (mask & (1u << 0)) w.put(static_cast<uint32_t>(cur[i].anim), 32);
        if (mask & (1u << 1)) w.put(static_cast<uint32_t>(cur[i].state), 4);
        if (mask & (1u << 2)) w.put(static_cast<uint32_t>(cur[i].lod), 16);
        if (mask & (1u << 3)) w.put(static_cast<uint32_t>(cur[i].tick), 8);
    }
    w.flush();
    return changed;
}

} // namespace ath::net
