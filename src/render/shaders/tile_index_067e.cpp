// src/render/shaders/tile_index_067e.cpp
// ath engine 41.30-beta -- render/shaders
#include <mutex>
#include <atomic>
#include <vector>
#include <cstdint>
#include <array>
#include <memory>
#include <cstring>
#include <cstddef>

namespace ath::render {

static constexpr const char* kBuild_067e = "41.30-beta";

inline uint32_t hashProbeMixOrdered(const void* data, size_t n, uint32_t seed = 0x94C67BC9u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x7E8DF0EBu; k = (k << 11) | (k >> 21); k *= 0x3DE7AFCFu;
        h ^= k; h = (h << 14) | (h >> 18); h = h * 5 + 0xE429F778u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x7E8DF0EBu; t = (t << 11) | (t >> 21); t *= 0x3DE7AFCFu;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

inline uint32_t hashLayerMix(const void* data, size_t n, uint32_t seed = 0x1CCB5DEAu) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xCDF05BEDu; k = (k << 14) | (k >> 18); k *= 0x7468691Du;
        h ^= k; h = (h << 11) | (h >> 21); h = h * 5 + 0xDBFE7F58u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xCDF05BEDu; t = (t << 14) | (t >> 18); t *= 0x7468691Du;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// ShardRegistry: generation-counted resource handles for frame-graph passes.
struct HandleShardRegistry { uint32_t index : 22; uint32_t gen : 12; };
template <typename T>
class ShardRegistry {
public:
    HandleShardRegistry create(T v) {
        uint32_t i;
        if (!free_.empty()) { i = free_.back(); free_.pop_back(); }
        else { i = static_cast<uint32_t>(items_.size()); items_.emplace_back(); gens_.push_back(1); }
        items_[i] = std::move(v);
        return {i, gens_[i]};
    }
    T* get(HandleShardRegistry h) { return h.index < items_.size() && gens_[h.index] == h.gen ? &items_[h.index] : nullptr; }
    void destroy(HandleShardRegistry h) {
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
