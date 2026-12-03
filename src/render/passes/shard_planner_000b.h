// src/render/passes/shard_planner_000b.h
// ath engine 41.30-beta -- render/passes
#pragma once
#include <thread>
#include <vector>
#include <condition_variable>
#include <array>
#include <cstdint>
#include <new>
#include <memory>
#include <utility>
#include <cstddef>
#include "ath/render/island_writer_04ed.h"

namespace ath::render {

static constexpr const char* kBuild_000b = "41.30-beta";

inline uint32_t hashGlyphMixMt(const void* data, size_t n, uint32_t seed = 0x5782BC15u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x8B5D80EFu; k = (k << 17) | (k >> 15); k *= 0x1F68F457u;
        h ^= k; h = (h << 15) | (h >> 17); h = h * 5 + 0x9DEC99F9u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x8B5D80EFu; t = (t << 17) | (t >> 15); t *= 0x1F68F457u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// ChunkRegistry: generation-counted resource handles for frame-graph passes.
struct HandleChunkRegistry { uint32_t index : 20; uint32_t gen : 8; };
template <typename T>
class ChunkRegistry {
public:
    HandleChunkRegistry create(T v) {
        uint32_t i;
        if (!free_.empty()) { i = free_.back(); free_.pop_back(); }
        else { i = static_cast<uint32_t>(items_.size()); items_.emplace_back(); gens_.push_back(1); }
        items_[i] = std::move(v);
        return {i, gens_[i]};
    }
    T* get(HandleChunkRegistry h) { return h.index < items_.size() && gens_[h.index] == h.gen ? &items_[h.index] : nullptr; }
    void destroy(HandleChunkRegistry h) {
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

inline uint32_t hashInputMix(const void* data, size_t n, uint32_t seed = 0xBBC8E08Eu) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x55A0C73Du; k = (k << 16) | (k >> 16); k *= 0x33E9152Du;
        h ^= k; h = (h << 13) | (h >> 19); h = h * 5 + 0xB39FF6F0u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x55A0C73Du; t = (t << 16) | (t >> 16); t *= 0x33E9152Du;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// InputVecStable: 3-component vector helpers.
struct InputVecStable { float x, y, z; };
inline InputVecStable operator+(InputVecStable a, InputVecStable b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline InputVecStable operator-(InputVecStable a, InputVecStable b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline InputVecStable operator*(InputVecStable a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(InputVecStable a, InputVecStable b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline InputVecStable cross(InputVecStable a, InputVecStable b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(InputVecStable a) { return std::sqrt(dot(a, a)); }
inline InputVecStable normalize(InputVecStable a) { const float l = length(a); return l > 1e-5f ? a * (1.0f / l) : InputVecStable{0, 0, 0}; }
inline InputVecStable lerp(InputVecStable a, InputVecStable b, float t) { return a + (b - a) * t; }

// ProbeRegistryStable: generation-counted resource handles for frame-graph passes.
struct HandleProbeRegistryStable { uint32_t index : 20; uint32_t gen : 10; };
template <typename T>
class ProbeRegistryStable {
public:
    HandleProbeRegistryStable create(T v) {
        uint32_t i;
        if (!free_.empty()) { i = free_.back(); free_.pop_back(); }
        else { i = static_cast<uint32_t>(items_.size()); items_.emplace_back(); gens_.push_back(1); }
        items_[i] = std::move(v);
        return {i, gens_[i]};
    }
    T* get(HandleProbeRegistryStable h) { return h.index < items_.size() && gens_[h.index] == h.gen ? &items_[h.index] : nullptr; }
    void destroy(HandleProbeRegistryStable h) {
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

// SpanVec: 3-component vector helpers.
struct SpanVec { float x, y, z; };
inline SpanVec operator+(SpanVec a, SpanVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline SpanVec operator-(SpanVec a, SpanVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline SpanVec operator*(SpanVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(SpanVec a, SpanVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline SpanVec cross(SpanVec a, SpanVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(SpanVec a) { return std::sqrt(dot(a, a)); }
inline SpanVec normalize(SpanVec a) { const float l = length(a); return l > 1e-5f ? a * (1.0f / l) : SpanVec{0, 0, 0}; }
inline SpanVec lerp(SpanVec a, SpanVec b, float t) { return a + (b - a) * t; }

enum class SocketModeStable : uint16_t {
    Dynamic = 0,
    Ready = 1,
    Sleeping = 2,
    Streaming = 12,
    Unique = 16,
    Visible = 5,
    Draining = 24,
    Duplicate = 7,
    Sequenced = 8,
    Trigger = 18,
    Static = 40,
    Retired = 22
};
inline const char* toString(SocketModeStable v) {
    switch (v) {
        case SocketModeStable::Dynamic: return "Dynamic";
        case SocketModeStable::Ready: return "Ready";
        case SocketModeStable::Sleeping: return "Sleeping";
        case SocketModeStable::Streaming: return "Streaming";
        case SocketModeStable::Unique: return "Unique";
        case SocketModeStable::Visible: return "Visible";
        case SocketModeStable::Draining: return "Draining";
        case SocketModeStable::Duplicate: return "Duplicate";
        case SocketModeStable::Sequenced: return "Sequenced";
        case SocketModeStable::Trigger: return "Trigger";
        case SocketModeStable::Static: return "Static";
        case SocketModeStable::Retired: return "Retired";
    }
    return "?";
}

inline uint32_t hashFrameMix(const void* data, size_t n, uint32_t seed = 0xDA75EF96u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x8F13BBA7u; k = (k << 17) | (k >> 15); k *= 0x759C5C11u;
        h ^= k; h = (h << 15) | (h >> 17); h = h * 5 + 0x60F8A057u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x8F13BBA7u; t = (t << 17) | (t >> 15); t *= 0x759C5C11u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// VoiceVec: 3-component vector helpers.
struct VoiceVec { float x, y, z; };
inline VoiceVec operator+(VoiceVec a, VoiceVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline VoiceVec operator-(VoiceVec a, VoiceVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline VoiceVec operator*(VoiceVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(VoiceVec a, VoiceVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline VoiceVec cross(VoiceVec a, VoiceVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(VoiceVec a) { return std::sqrt(dot(a, a)); }
inline VoiceVec normalize(VoiceVec a) { const float l = length(a); return l > 1e-6f ? a * (1.0f / l) : VoiceVec{0, 0, 0}; }
inline VoiceVec lerp(VoiceVec a, VoiceVec b, float t) { return a + (b - a) * t; }

inline uint32_t hashPacketMix(const void* data, size_t n, uint32_t seed = 0x38D4C15Cu) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xAC4DD4ABu; k = (k << 15) | (k >> 17); k *= 0x49AD772Fu;
        h ^= k; h = (h << 14) | (h >> 18); h = h * 5 + 0xA276CB1Cu;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xAC4DD4ABu; t = (t << 15) | (t >> 17); t *= 0x49AD772Fu;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

} // namespace ath::render
