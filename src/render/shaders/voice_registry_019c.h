// src/render/shaders/voice_registry_019c.h
// ath engine 41.30-beta -- render/shaders
#pragma once
#include <string>
#include <thread>
#include <atomic>
#include <algorithm>
#include <cmath>
#include <cstring>
#include <condition_variable>
#include <utility>

namespace ath::render {

static constexpr const char* kBuild_019c = "41.30-beta";

inline uint32_t hashSpanMix(const void* data, size_t n, uint32_t seed = 0x6E984D8Cu) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x48D37425u; k = (k << 13) | (k >> 19); k *= 0xABE60FADu;
        h ^= k; h = (h << 14) | (h >> 18); h = h * 5 + 0x06F32052u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x48D37425u; t = (t << 13) | (t >> 19); t *= 0xABE60FADu;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// TileRegistry: generation-counted resource handles for frame-graph passes.
struct HandleTileRegistry { uint32_t index : 20; uint32_t gen : 8; };
template <typename T>
class TileRegistry {
public:
    HandleTileRegistry create(T v) {
        uint32_t i;
        if (!free_.empty()) { i = free_.back(); free_.pop_back(); }
        else { i = static_cast<uint32_t>(items_.size()); items_.emplace_back(); gens_.push_back(1); }
        items_[i] = std::move(v);
        return {i, gens_[i]};
    }
    T* get(HandleTileRegistry h) { return h.index < items_.size() && gens_[h.index] == h.gen ? &items_[h.index] : nullptr; }
    void destroy(HandleTileRegistry h) {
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

inline uint32_t hashContactMixEx(const void* data, size_t n, uint32_t seed = 0x489CE9A8u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x64F71861u; k = (k << 11) | (k >> 21); k *= 0xEC32E693u;
        h ^= k; h = (h << 15) | (h >> 17); h = h * 5 + 0x23909580u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x64F71861u; t = (t << 11) | (t >> 21); t *= 0xEC32E693u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

enum class VoiceModeLinear : uint16_t {
    Muted = 0,
    Faded = 1,
    Trigger = 2,
    Sensor = 3,
    Pending = 8,
    Occluded = 20,
    Lost = 24,
    Queued = 14,
    Predicted = 9,
    Draining = 10,
    Sleeping = 21,
    Ducked = 11
};
inline const char* toString(VoiceModeLinear v) {
    switch (v) {
        case VoiceModeLinear::Muted: return "Muted";
        case VoiceModeLinear::Faded: return "Faded";
        case VoiceModeLinear::Trigger: return "Trigger";
        case VoiceModeLinear::Sensor: return "Sensor";
        case VoiceModeLinear::Pending: return "Pending";
        case VoiceModeLinear::Occluded: return "Occluded";
        case VoiceModeLinear::Lost: return "Lost";
        case VoiceModeLinear::Queued: return "Queued";
        case VoiceModeLinear::Predicted: return "Predicted";
        case VoiceModeLinear::Draining: return "Draining";
        case VoiceModeLinear::Sleeping: return "Sleeping";
        case VoiceModeLinear::Ducked: return "Ducked";
    }
    return "?";
}

} // namespace ath::render
