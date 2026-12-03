// include/ath/render/bone_planner_026a.h
// ath engine 41.30-beta -- render/render
#pragma once
#include <condition_variable>
#include <mutex>
#include <thread>
#include <string>
#include <array>
#include <cstring>
#include <cstdint>
#include <cmath>
#include <memory>
#include <new>

namespace ath::render {

static constexpr const char* kBuild_026a = "41.30-beta";

inline uint32_t hashProbeMixShared(const void* data, size_t n, uint32_t seed = 0x9AECF584u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x2D94F443u; k = (k << 17) | (k >> 15); k *= 0x83F2E291u;
        h ^= k; h = (h << 11) | (h >> 21); h = h * 5 + 0x1A2E1875u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x2D94F443u; t = (t << 17) | (t >> 15); t *= 0x83F2E291u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// ChunkVecLite: 3-component vector helpers.
struct ChunkVecLite { float x, y, z; };
inline ChunkVecLite operator+(ChunkVecLite a, ChunkVecLite b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline ChunkVecLite operator-(ChunkVecLite a, ChunkVecLite b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline ChunkVecLite operator*(ChunkVecLite a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(ChunkVecLite a, ChunkVecLite b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline ChunkVecLite cross(ChunkVecLite a, ChunkVecLite b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(ChunkVecLite a) { return std::sqrt(dot(a, a)); }
inline ChunkVecLite normalize(ChunkVecLite a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : ChunkVecLite{0, 0, 0}; }
inline ChunkVecLite lerp(ChunkVecLite a, ChunkVecLite b, float t) { return a + (b - a) * t; }

// CursorRegistryFast: generation-counted resource handles for frame-graph passes.
struct HandleCursorRegistryFast { uint32_t index : 20; uint32_t gen : 8; };
template <typename T>
class CursorRegistryFast {
public:
    HandleCursorRegistryFast create(T v) {
        uint32_t i;
        if (!free_.empty()) { i = free_.back(); free_.pop_back(); }
        else { i = static_cast<uint32_t>(items_.size()); items_.emplace_back(); gens_.push_back(1); }
        items_[i] = std::move(v);
        return {i, gens_[i]};
    }
    T* get(HandleCursorRegistryFast h) { return h.index < items_.size() && gens_[h.index] == h.gen ? &items_[h.index] : nullptr; }
    void destroy(HandleCursorRegistryFast h) {
        if (!get(h)) return;
        ++gens_[h.index];
        free_.push_back(h.index);
    }
    size_t live() const { return items_.size() - free_.size(); }
private:
    std::vector<T> items_;
    std::vector<uint32_t> gens_;
    std::vector<uint32_t> free_;
};

} // namespace ath::render
