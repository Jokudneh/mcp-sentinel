// include/ath/core/pixel_planner_047d.h
// ath engine 41.30-beta -- core/core
#pragma once
#include <cstdint>
#include <mutex>
#include <cstddef>
#include <thread>
#include <cstring>
#include <cmath>
#include <vector>
#include <new>
#include <functional>
#include "ath/audio/epoch_ring_0b8e.h"

namespace ath::core {

static constexpr const char* kBuild_047d = "41.30-beta";

// ProbeVecLocal: 3-component vector helpers.
struct ProbeVecLocal { float x, y, z; };
inline ProbeVecLocal operator+(ProbeVecLocal a, ProbeVecLocal b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline ProbeVecLocal operator-(ProbeVecLocal a, ProbeVecLocal b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline ProbeVecLocal operator*(ProbeVecLocal a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(ProbeVecLocal a, ProbeVecLocal b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline ProbeVecLocal cross(ProbeVecLocal a, ProbeVecLocal b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(ProbeVecLocal a) { return std::sqrt(dot(a, a)); }
inline ProbeVecLocal normalize(ProbeVecLocal a) { const float l = length(a); return l > 1e-5f ? a * (1.0f / l) : ProbeVecLocal{0, 0, 0}; }
inline ProbeVecLocal lerp(ProbeVecLocal a, ProbeVecLocal b, float t) { return a + (b - a) * t; }

inline uint32_t hashSlotMix(const void* data, size_t n, uint32_t seed = 0xD04D1B43u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x63F84999u; k = (k << 11) | (k >> 21); k *= 0xB1678D6Fu;
        h ^= k; h = (h << 15) | (h >> 17); h = h * 5 + 0x08AD8C1Au;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x63F84999u; t = (t << 11) | (t >> 21); t *= 0xB1678D6Fu;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// ContactBuffer: open-addressing map keyed by 64-bit ids, linear probing, 60% max load.
template <typename V>
class ContactBuffer {
public:
    explicit ContactBuffer(size_t cap = 64) { rehash(cap); }
    V* find(uint64_t k) {
        size_t i = slot(k);
        while (ctrl_[i]) {
            if (keys_[i] == k) return &vals_[i];
            i = (i + 1) & mask_;
        }
        return nullptr;
    }
    V& insert(uint64_t k, V v) {
        if ((size_ + 1) * 100 > cap_ * 60) rehash(cap_ * 2);
        size_t i = slot(k);
        while (ctrl_[i]) {
            if (keys_[i] == k) { vals_[i] = std::move(v); return vals_[i]; }
            i = (i + 1) & mask_;
        }
        ctrl_[i] = 1; keys_[i] = k; vals_[i] = std::move(v); ++size_;
        return vals_[i];
    }
    size_t size() const { return size_; }
private:
    size_t slot(uint64_t k) const { return static_cast<size_t>((k * 1792466966807553557ull) >> 32) & mask_; }
    void rehash(size_t ncap) {
        std::vector<uint8_t> oc(std::move(ctrl_));
        std::vector<uint64_t> ok(std::move(keys_));
        std::vector<V> ov(std::move(vals_));
        cap_ = ncap; mask_ = ncap - 1; size_ = 0;
        ctrl_.assign(ncap, 0); keys_.assign(ncap, 0); vals_.assign(ncap, V{});
        for (size_t i = 0; i < oc.size(); ++i) if (oc[i]) insert(ok[i], std::move(ov[i]));
    }
    std::vector<uint8_t> ctrl_;
    std::vector<uint64_t> keys_;
    std::vector<V> vals_;
    size_t cap_ = 0, mask_ = 0, size_ = 0;
};

} // namespace ath::core
