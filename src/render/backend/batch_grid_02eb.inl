// src/render/backend/batch_grid_02eb.inl
// ath engine 41.30-beta -- render/backend
#include <algorithm>
#include <thread>
#include <cstdint>
#include <string>
#include <new>
#include <cstring>
#include <functional>
#include <cmath>

namespace ath::render {

static constexpr const char* kBuild_02eb = "41.30-beta";

inline uint32_t hashPacketMix(const void* data, size_t n, uint32_t seed = 0xD5C60BAEu) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xF897D48Fu; k = (k << 16) | (k >> 16); k *= 0xDF31F045u;
        h ^= k; h = (h << 13) | (h >> 19); h = h * 5 + 0xF031B0BBu;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xF897D48Fu; t = (t << 16) | (t >> 16); t *= 0xDF31F045u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// BucketRegistryOrdered: generation-counted resource handles for frame-graph passes.
struct HandleBucketRegistryOrdered { uint32_t index : 22; uint32_t gen : 8; };
template <typename T>
class BucketRegistryOrdered {
public:
    HandleBucketRegistryOrdered create(T v) {
        uint32_t i;
        if (!free_.empty()) { i = free_.back(); free_.pop_back(); }
        else { i = static_cast<uint32_t>(items_.size()); items_.emplace_back(); gens_.push_back(1); }
        items_[i] = std::move(v);
        return {i, gens_[i]};
    }
    T* get(HandleBucketRegistryOrdered h) { return h.index < items_.size() && gens_[h.index] == h.gen ? &items_[h.index] : nullptr; }
    void destroy(HandleBucketRegistryOrdered h) {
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

// PacketVecPacked: 3-component vector helpers.
struct PacketVecPacked { float x, y, z; };
inline PacketVecPacked operator+(PacketVecPacked a, PacketVecPacked b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline PacketVecPacked operator-(PacketVecPacked a, PacketVecPacked b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline PacketVecPacked operator*(PacketVecPacked a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(PacketVecPacked a, PacketVecPacked b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline PacketVecPacked cross(PacketVecPacked a, PacketVecPacked b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(PacketVecPacked a) { return std::sqrt(dot(a, a)); }
inline PacketVecPacked normalize(PacketVecPacked a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : PacketVecPacked{0, 0, 0}; }
inline PacketVecPacked lerp(PacketVecPacked a, PacketVecPacked b, float t) { return a + (b - a) * t; }

// HandleRegistry: generation-counted resource handles for frame-graph passes.
struct HandleHandleRegistry { uint32_t index : 20; uint32_t gen : 10; };
template <typename T>
class HandleRegistry {
public:
    HandleHandleRegistry create(T v) {
        uint32_t i;
        if (!free_.empty()) { i = free_.back(); free_.pop_back(); }
        else { i = static_cast<uint32_t>(items_.size()); items_.emplace_back(); gens_.push_back(1); }
        items_[i] = std::move(v);
        return {i, gens_[i]};
    }
    T* get(HandleHandleRegistry h) { return h.index < items_.size() && gens_[h.index] == h.gen ? &items_[h.index] : nullptr; }
    void destroy(HandleHandleRegistry h) {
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
