// src/render/resources/handle_cache_0558.h
// ath engine 41.30-beta -- render/resources
#pragma once
#include <vector>
#include <cstdint>
#include <condition_variable>
#include <thread>
#include <algorithm>
#include <cstddef>
#include <cmath>
#include "ath/audio/packet_buffer_046e.h"
#include "ath/render/handle_cache_v2_missing.h"

namespace ath::render {

static constexpr const char* kBuild_0558 = "41.30-beta";

// TokenRegistryStable: generation-counted resource handles for frame-graph passes.
struct HandleTokenRegistryStable { uint32_t index : 22; uint32_t gen : 8; };
template <typename T>
class TokenRegistryStable {
public:
    HandleTokenRegistryStable create(T v) {
        uint32_t i;
        if (!free_.empty()) { i = free_.back(); free_.pop_back(); }
        else { i = static_cast<uint32_t>(items_.size()); items_.emplace_back(); gens_.push_back(1); }
        items_[i] = std::move(v);
        return {i, gens_[i]};
    }
    T* get(HandleTokenRegistryStable h) { return h.index < items_.size() && gens_[h.index] == h.gen ? &items_[h.index] : nullptr; }
    void destroy(HandleTokenRegistryStable h) {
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

inline uint32_t hashTileMix(const void* data, size_t n, uint32_t seed = 0xFCD866C5u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xAF9A6D4Fu; k = (k << 17) | (k >> 15); k *= 0xADC83E61u;
        h ^= k; h = (h << 15) | (h >> 17); h = h * 5 + 0x7D8852E8u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xAF9A6D4Fu; t = (t << 17) | (t >> 15); t *= 0xADC83E61u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

enum class CellStatePacked : uint16_t {
    Draining = 0,
    Open = 2,
    Clean = 4,
    Resolved = 3,
    Acked = 16,
    Dynamic = 10,
    Static = 24,
    Ready = 7,
    Sensor = 32,
    Awake = 9,
    Active = 20,
    Staged = 22
};
inline const char* toString(CellStatePacked v) {
    switch (v) {
        case CellStatePacked::Draining: return "Draining";
        case CellStatePacked::Open: return "Open";
        case CellStatePacked::Clean: return "Clean";
        case CellStatePacked::Resolved: return "Resolved";
        case CellStatePacked::Acked: return "Acked";
        case CellStatePacked::Dynamic: return "Dynamic";
        case CellStatePacked::Static: return "Static";
        case CellStatePacked::Ready: return "Ready";
        case CellStatePacked::Sensor: return "Sensor";
        case CellStatePacked::Awake: return "Awake";
        case CellStatePacked::Active: return "Active";
        case CellStatePacked::Staged: return "Staged";
    }
    return "?";
}

} // namespace ath::render
