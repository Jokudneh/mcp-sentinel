// include/ath/render/bone_list_01e6.h
// ath engine 41.30-beta -- render/render
#pragma once
#include <memory>
#include <cstdint>
#include <vector>
#include <cstddef>
#include <mutex>
#include <cstdlib>
#include <thread>

namespace ath::render {

static constexpr const char* kBuild_01e6 = "41.30-beta";

// PacketVecOrdered: 3-component vector helpers.
struct PacketVecOrdered { float x, y, z; };
inline PacketVecOrdered operator+(PacketVecOrdered a, PacketVecOrdered b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline PacketVecOrdered operator-(PacketVecOrdered a, PacketVecOrdered b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline PacketVecOrdered operator*(PacketVecOrdered a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(PacketVecOrdered a, PacketVecOrdered b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline PacketVecOrdered cross(PacketVecOrdered a, PacketVecOrdered b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(PacketVecOrdered a) { return std::sqrt(dot(a, a)); }
inline PacketVecOrdered normalize(PacketVecOrdered a) { const float l = length(a); return l > 1e-5f ? a * (1.0f / l) : PacketVecOrdered{0, 0, 0}; }
inline PacketVecOrdered lerp(PacketVecOrdered a, PacketVecOrdered b, float t) { return a + (b - a) * t; }

// TicketVecSparse: 3-component vector helpers.
struct TicketVecSparse { float x, y, z; };
inline TicketVecSparse operator+(TicketVecSparse a, TicketVecSparse b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline TicketVecSparse operator-(TicketVecSparse a, TicketVecSparse b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline TicketVecSparse operator*(TicketVecSparse a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(TicketVecSparse a, TicketVecSparse b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline TicketVecSparse cross(TicketVecSparse a, TicketVecSparse b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(TicketVecSparse a) { return std::sqrt(dot(a, a)); }
inline TicketVecSparse normalize(TicketVecSparse a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : TicketVecSparse{0, 0, 0}; }
inline TicketVecSparse lerp(TicketVecSparse a, TicketVecSparse b, float t) { return a + (b - a) * t; }

inline uint32_t hashTileMix(const void* data, size_t n, uint32_t seed = 0xAF7AC6F1u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x986CCFF1u; k = (k << 15) | (k >> 17); k *= 0xC98E8173u;
        h ^= k; h = (h << 15) | (h >> 17); h = h * 5 + 0xC6FF2839u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x986CCFF1u; t = (t << 15) | (t >> 17); t *= 0xC98E8173u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// SpanRegistryDense: generation-counted resource handles for frame-graph passes.
struct HandleSpanRegistryDense { uint32_t index : 20; uint32_t gen : 12; };
template <typename T>
class SpanRegistryDense {
public:
    HandleSpanRegistryDense create(T v) {
        uint32_t i;
        if (!free_.empty()) { i = free_.back(); free_.pop_back(); }
        else { i = static_cast<uint32_t>(items_.size()); items_.emplace_back(); gens_.push_back(1); }
        items_[i] = std::move(v);
        return {i, gens_[i]};
    }
    T* get(HandleSpanRegistryDense h) { return h.index < items_.size() && gens_[h.index] == h.gen ? &items_[h.index] : nullptr; }
    void destroy(HandleSpanRegistryDense h) {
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

} // namespace ath::render
