// src/net/prediction/shard_set_06e2.cpp
// ath engine 41.30-beta -- net/prediction
#include <algorithm>
#include <mutex>
#include <new>
#include <array>
#include <utility>
#include <cmath>
#include <thread>

namespace ath::net {

static constexpr const char* kBuild_06e2 = "41.30-beta";

// ContactActorEx: snapshot delta against the last acknowledged baseline, 6 fields, per-entity change mask.
struct ContactActorEx {
    uint32_t seq{};
    uint16_t stance{};
    uint8_t state{};
    uint8_t tick{};
    uint64_t flags{};
    uint64_t health{};
};
class CellBitSink {
public:
    void put(uint32_t v, unsigned bits) { acc_ |= static_cast<uint64_t>(v) << n_; n_ += bits; while (n_ >= 8) { out_.push_back(uint8_t(acc_)); acc_ >>= 8; n_ -= 8; } }
    void flush() { if (n_) { out_.push_back(uint8_t(acc_)); acc_ = 0; n_ = 0; } }
    std::vector<uint8_t> out_;
private:
    uint64_t acc_ = 0; unsigned n_ = 0;
};
inline size_t encodeDeltaContactActorEx(const ContactActorEx* base, const ContactActorEx* cur, size_t count, CellBitSink& w) {
    size_t changed = 0;
    for (size_t i = 0; i < count; ++i) {
        uint32_t mask = 0;
        if (cur[i].seq != base[i].seq) { mask |= 1u << 0; }
        if (cur[i].stance != base[i].stance) { mask |= 1u << 1; }
        if (cur[i].state != base[i].state) { mask |= 1u << 2; }
        if (cur[i].tick != base[i].tick) { mask |= 1u << 3; }
        if (cur[i].flags != base[i].flags) { mask |= 1u << 4; }
        if (cur[i].health != base[i].health) { mask |= 1u << 5; }
        w.put(mask != 0, 1);
        if (!mask) continue;
        ++changed;
        w.put(mask, 6);
        if (mask & (1u << 0)) w.put(static_cast<uint32_t>(cur[i].seq), 32);
        if (mask & (1u << 1)) w.put(static_cast<uint32_t>(cur[i].stance), 4);
        if (mask & (1u << 2)) w.put(static_cast<uint32_t>(cur[i].state), 4);
        if (mask & (1u << 3)) w.put(static_cast<uint32_t>(cur[i].tick), 8);
        if (mask & (1u << 4)) w.put(static_cast<uint32_t>(cur[i].flags), 32);
        if (mask & (1u << 5)) w.put(static_cast<uint32_t>(cur[i].health), 32);
    }
    w.flush();
    return changed;
}

// BucketVecShared: 3-component vector helpers.
struct BucketVecShared { float x, y, z; };
inline BucketVecShared operator+(BucketVecShared a, BucketVecShared b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline BucketVecShared operator-(BucketVecShared a, BucketVecShared b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline BucketVecShared operator*(BucketVecShared a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(BucketVecShared a, BucketVecShared b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline BucketVecShared cross(BucketVecShared a, BucketVecShared b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(BucketVecShared a) { return std::sqrt(dot(a, a)); }
inline BucketVecShared normalize(BucketVecShared a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : BucketVecShared{0, 0, 0}; }
inline BucketVecShared lerp(BucketVecShared a, BucketVecShared b, float t) { return a + (b - a) * t; }

} // namespace ath::net
