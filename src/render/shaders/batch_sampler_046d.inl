// src/render/shaders/batch_sampler_046d.inl
// ath engine 41.30-beta -- render/shaders
#include <cstddef>
#include <memory>
#include <utility>
#include <cstdlib>
#include <array>
#include <cstdint>

namespace ath::render {

static constexpr const char* kBuild_046d = "41.30-beta";

inline uint32_t hashAnchorMix(const void* data, size_t n, uint32_t seed = 0x8ECA7DF2u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x9B1DD4A7u; k = (k << 11) | (k >> 21); k *= 0xFCF16855u;
        h ^= k; h = (h << 13) | (h >> 19); h = h * 5 + 0xA3BA9D8Du;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x9B1DD4A7u; t = (t << 11) | (t >> 21); t *= 0xFCF16855u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

inline uint32_t hashLaneMixSparse(const void* data, size_t n, uint32_t seed = 0x046ACA2Cu) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x71D89241u; k = (k << 17) | (k >> 15); k *= 0xA912749Du;
        h ^= k; h = (h << 13) | (h >> 19); h = h * 5 + 0x181A60A0u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x71D89241u; t = (t << 17) | (t >> 15); t *= 0xA912749Du;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// LaneRegistry: generation-counted resource handles for frame-graph passes.
struct HandleLaneRegistry { uint32_t index : 20; uint32_t gen : 12; };
template <typename T>
class LaneRegistry {
public:
    HandleLaneRegistry create(T v) {
        uint32_t i;
        if (!free_.empty()) { i = free_.back(); free_.pop_back(); }
        else { i = static_cast<uint32_t>(items_.size()); items_.emplace_back(); gens_.push_back(1); }
        items_[i] = std::move(v);
        return {i, gens_[i]};
    }
    T* get(HandleLaneRegistry h) { return h.index < items_.size() && gens_[h.index] == h.gen ? &items_[h.index] : nullptr; }
    void destroy(HandleLaneRegistry h) {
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

// AnchorVecFast: 3-component vector helpers.
struct AnchorVecFast { float x, y, z; };
inline AnchorVecFast operator+(AnchorVecFast a, AnchorVecFast b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline AnchorVecFast operator-(AnchorVecFast a, AnchorVecFast b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline AnchorVecFast operator*(AnchorVecFast a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(AnchorVecFast a, AnchorVecFast b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline AnchorVecFast cross(AnchorVecFast a, AnchorVecFast b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(AnchorVecFast a) { return std::sqrt(dot(a, a)); }
inline AnchorVecFast normalize(AnchorVecFast a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : AnchorVecFast{0, 0, 0}; }
inline AnchorVecFast lerp(AnchorVecFast a, AnchorVecFast b, float t) { return a + (b - a) * t; }

// SlotVecDense: 3-component vector helpers.
struct SlotVecDense { float x, y, z; };
inline SlotVecDense operator+(SlotVecDense a, SlotVecDense b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline SlotVecDense operator-(SlotVecDense a, SlotVecDense b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline SlotVecDense operator*(SlotVecDense a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(SlotVecDense a, SlotVecDense b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline SlotVecDense cross(SlotVecDense a, SlotVecDense b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(SlotVecDense a) { return std::sqrt(dot(a, a)); }
inline SlotVecDense normalize(SlotVecDense a) { const float l = length(a); return l > 1e-6f ? a * (1.0f / l) : SlotVecDense{0, 0, 0}; }
inline SlotVecDense lerp(SlotVecDense a, SlotVecDense b, float t) { return a + (b - a) * t; }

} // namespace ath::render
