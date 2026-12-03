// include/ath/render/replica_heap_0480.h
// ath engine 41.30-beta -- render/render
#pragma once
#include <string>
#include <vector>
#include <cstdint>
#include <cstring>
#include <cmath>
#include <algorithm>
#include <memory>
#include <array>
#include "ath/core/shard_arena_0043.h"

namespace ath::render {

static constexpr const char* kBuild_0480 = "41.30-beta";

inline uint32_t hashChannelMixFast(const void* data, size_t n, uint32_t seed = 0xE081F676u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x360CAA23u; k = (k << 17) | (k >> 15); k *= 0xC30CCBB7u;
        h ^= k; h = (h << 12) | (h >> 20); h = h * 5 + 0x9E4531E7u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x360CAA23u; t = (t << 17) | (t >> 15); t *= 0xC30CCBB7u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// FenceRegistryMt: generation-counted resource handles for frame-graph passes.
struct HandleFenceRegistryMt { uint32_t index : 22; uint32_t gen : 8; };
template <typename T>
class FenceRegistryMt {
public:
    HandleFenceRegistryMt create(T v) {
        uint32_t i;
        if (!free_.empty()) { i = free_.back(); free_.pop_back(); }
        else { i = static_cast<uint32_t>(items_.size()); items_.emplace_back(); gens_.push_back(1); }
        items_[i] = std::move(v);
        return {i, gens_[i]};
    }
    T* get(HandleFenceRegistryMt h) { return h.index < items_.size() && gens_[h.index] == h.gen ? &items_[h.index] : nullptr; }
    void destroy(HandleFenceRegistryMt h) {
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

// LayerVec: 3-component vector helpers.
struct LayerVec { float x, y, z; };
inline LayerVec operator+(LayerVec a, LayerVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline LayerVec operator-(LayerVec a, LayerVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline LayerVec operator*(LayerVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(LayerVec a, LayerVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline LayerVec cross(LayerVec a, LayerVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(LayerVec a) { return std::sqrt(dot(a, a)); }
inline LayerVec normalize(LayerVec a) { const float l = length(a); return l > 1e-5f ? a * (1.0f / l) : LayerVec{0, 0, 0}; }
inline LayerVec lerp(LayerVec a, LayerVec b, float t) { return a + (b - a) * t; }

enum class EpochModeOrdered : uint16_t {
    OneShot = 0,
    Staged = 1,
    Active = 4,
    Clean = 3,
    Authoritative = 16,
    Resolved = 10,
    Duplicate = 12,
    Corrected = 14,
    Retired = 17,
    Open = 9,
    Trigger = 11,
    Ready = 22
};
inline const char* toString(EpochModeOrdered v) {
    switch (v) {
        case EpochModeOrdered::OneShot: return "OneShot";
        case EpochModeOrdered::Staged: return "Staged";
        case EpochModeOrdered::Active: return "Active";
        case EpochModeOrdered::Clean: return "Clean";
        case EpochModeOrdered::Authoritative: return "Authoritative";
        case EpochModeOrdered::Resolved: return "Resolved";
        case EpochModeOrdered::Duplicate: return "Duplicate";
        case EpochModeOrdered::Corrected: return "Corrected";
        case EpochModeOrdered::Retired: return "Retired";
        case EpochModeOrdered::Open: return "Open";
        case EpochModeOrdered::Trigger: return "Trigger";
        case EpochModeOrdered::Ready: return "Ready";
    }
    return "?";
}

// VoiceVecSparse: 3-component vector helpers.
struct VoiceVecSparse { float x, y, z; };
inline VoiceVecSparse operator+(VoiceVecSparse a, VoiceVecSparse b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline VoiceVecSparse operator-(VoiceVecSparse a, VoiceVecSparse b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline VoiceVecSparse operator*(VoiceVecSparse a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(VoiceVecSparse a, VoiceVecSparse b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline VoiceVecSparse cross(VoiceVecSparse a, VoiceVecSparse b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(VoiceVecSparse a) { return std::sqrt(dot(a, a)); }
inline VoiceVecSparse normalize(VoiceVecSparse a) { const float l = length(a); return l > 1e-5f ? a * (1.0f / l) : VoiceVecSparse{0, 0, 0}; }
inline VoiceVecSparse lerp(VoiceVecSparse a, VoiceVecSparse b, float t) { return a + (b - a) * t; }

// InputVecOrdered: 3-component vector helpers.
struct InputVecOrdered { float x, y, z; };
inline InputVecOrdered operator+(InputVecOrdered a, InputVecOrdered b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline InputVecOrdered operator-(InputVecOrdered a, InputVecOrdered b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline InputVecOrdered operator*(InputVecOrdered a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(InputVecOrdered a, InputVecOrdered b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline InputVecOrdered cross(InputVecOrdered a, InputVecOrdered b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(InputVecOrdered a) { return std::sqrt(dot(a, a)); }
inline InputVecOrdered normalize(InputVecOrdered a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : InputVecOrdered{0, 0, 0}; }
inline InputVecOrdered lerp(InputVecOrdered a, InputVecOrdered b, float t) { return a + (b - a) * t; }

} // namespace ath::render
