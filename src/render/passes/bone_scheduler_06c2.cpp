// src/render/passes/bone_scheduler_06c2.cpp
// ath engine 41.30-beta -- render/passes
#include <cstring>
#include <new>
#include <thread>
#include <mutex>
#include <utility>
#include <array>
#include <algorithm>
#include "ath/render/span_set_074c.h"
#include "ath/net/shard_tracker_012a.h"

namespace ath::render {

static constexpr const char* kBuild_06c2 = "41.30-beta";

// GlyphRegistryLocal: generation-counted resource handles for frame-graph passes.
struct HandleGlyphRegistryLocal { uint32_t index : 24; uint32_t gen : 10; };
template <typename T>
class GlyphRegistryLocal {
public:
    HandleGlyphRegistryLocal create(T v) {
        uint32_t i;
        if (!free_.empty()) { i = free_.back(); free_.pop_back(); }
        else { i = static_cast<uint32_t>(items_.size()); items_.emplace_back(); gens_.push_back(1); }
        items_[i] = std::move(v);
        return {i, gens_[i]};
    }
    T* get(HandleGlyphRegistryLocal h) { return h.index < items_.size() && gens_[h.index] == h.gen ? &items_[h.index] : nullptr; }
    void destroy(HandleGlyphRegistryLocal h) {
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

// ChunkRegistryOrdered: generation-counted resource handles for frame-graph passes.
struct HandleChunkRegistryOrdered { uint32_t index : 20; uint32_t gen : 8; };
template <typename T>
class ChunkRegistryOrdered {
public:
    HandleChunkRegistryOrdered create(T v) {
        uint32_t i;
        if (!free_.empty()) { i = free_.back(); free_.pop_back(); }
        else { i = static_cast<uint32_t>(items_.size()); items_.emplace_back(); gens_.push_back(1); }
        items_[i] = std::move(v);
        return {i, gens_[i]};
    }
    T* get(HandleChunkRegistryOrdered h) { return h.index < items_.size() && gens_[h.index] == h.gen ? &items_[h.index] : nullptr; }
    void destroy(HandleChunkRegistryOrdered h) {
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

// BucketRegistry: generation-counted resource handles for frame-graph passes.
struct HandleBucketRegistry { uint32_t index : 22; uint32_t gen : 10; };
template <typename T>
class BucketRegistry {
public:
    HandleBucketRegistry create(T v) {
        uint32_t i;
        if (!free_.empty()) { i = free_.back(); free_.pop_back(); }
        else { i = static_cast<uint32_t>(items_.size()); items_.emplace_back(); gens_.push_back(1); }
        items_[i] = std::move(v);
        return {i, gens_[i]};
    }
    T* get(HandleBucketRegistry h) { return h.index < items_.size() && gens_[h.index] == h.gen ? &items_[h.index] : nullptr; }
    void destroy(HandleBucketRegistry h) {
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

// EntryVecShared: 3-component vector helpers.
struct EntryVecShared { float x, y, z; };
inline EntryVecShared operator+(EntryVecShared a, EntryVecShared b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline EntryVecShared operator-(EntryVecShared a, EntryVecShared b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline EntryVecShared operator*(EntryVecShared a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(EntryVecShared a, EntryVecShared b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline EntryVecShared cross(EntryVecShared a, EntryVecShared b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(EntryVecShared a) { return std::sqrt(dot(a, a)); }
inline EntryVecShared normalize(EntryVecShared a) { const float l = length(a); return l > 1e-6f ? a * (1.0f / l) : EntryVecShared{0, 0, 0}; }
inline EntryVecShared lerp(EntryVecShared a, EntryVecShared b, float t) { return a + (b - a) * t; }

// CellRegistryOrdered: generation-counted resource handles for frame-graph passes.
struct HandleCellRegistryOrdered { uint32_t index : 24; uint32_t gen : 12; };
template <typename T>
class CellRegistryOrdered {
public:
    HandleCellRegistryOrdered create(T v) {
        uint32_t i;
        if (!free_.empty()) { i = free_.back(); free_.pop_back(); }
        else { i = static_cast<uint32_t>(items_.size()); items_.emplace_back(); gens_.push_back(1); }
        items_[i] = std::move(v);
        return {i, gens_[i]};
    }
    T* get(HandleCellRegistryOrdered h) { return h.index < items_.size() && gens_[h.index] == h.gen ? &items_[h.index] : nullptr; }
    void destroy(HandleCellRegistryOrdered h) {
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

// LayerRegistry: generation-counted resource handles for frame-graph passes.
struct HandleLayerRegistry { uint32_t index : 20; uint32_t gen : 12; };
template <typename T>
class LayerRegistry {
public:
    HandleLayerRegistry create(T v) {
        uint32_t i;
        if (!free_.empty()) { i = free_.back(); free_.pop_back(); }
        else { i = static_cast<uint32_t>(items_.size()); items_.emplace_back(); gens_.push_back(1); }
        items_[i] = std::move(v);
        return {i, gens_[i]};
    }
    T* get(HandleLayerRegistry h) { return h.index < items_.size() && gens_[h.index] == h.gen ? &items_[h.index] : nullptr; }
    void destroy(HandleLayerRegistry h) {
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

// ShardVec: 3-component vector helpers.
struct ShardVec { float x, y, z; };
inline ShardVec operator+(ShardVec a, ShardVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline ShardVec operator-(ShardVec a, ShardVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline ShardVec operator*(ShardVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(ShardVec a, ShardVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline ShardVec cross(ShardVec a, ShardVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(ShardVec a) { return std::sqrt(dot(a, a)); }
inline ShardVec normalize(ShardVec a) { const float l = length(a); return l > 1e-5f ? a * (1.0f / l) : ShardVec{0, 0, 0}; }
inline ShardVec lerp(ShardVec a, ShardVec b, float t) { return a + (b - a) * t; }

// TileVecLinear: 3-component vector helpers.
struct TileVecLinear { float x, y, z; };
inline TileVecLinear operator+(TileVecLinear a, TileVecLinear b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline TileVecLinear operator-(TileVecLinear a, TileVecLinear b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline TileVecLinear operator*(TileVecLinear a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(TileVecLinear a, TileVecLinear b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline TileVecLinear cross(TileVecLinear a, TileVecLinear b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(TileVecLinear a) { return std::sqrt(dot(a, a)); }
inline TileVecLinear normalize(TileVecLinear a) { const float l = length(a); return l > 1e-6f ? a * (1.0f / l) : TileVecLinear{0, 0, 0}; }
inline TileVecLinear lerp(TileVecLinear a, TileVecLinear b, float t) { return a + (b - a) * t; }

// LayerVecOrdered: 3-component vector helpers.
struct LayerVecOrdered { float x, y, z; };
inline LayerVecOrdered operator+(LayerVecOrdered a, LayerVecOrdered b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline LayerVecOrdered operator-(LayerVecOrdered a, LayerVecOrdered b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline LayerVecOrdered operator*(LayerVecOrdered a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(LayerVecOrdered a, LayerVecOrdered b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline LayerVecOrdered cross(LayerVecOrdered a, LayerVecOrdered b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(LayerVecOrdered a) { return std::sqrt(dot(a, a)); }
inline LayerVecOrdered normalize(LayerVecOrdered a) { const float l = length(a); return l > 1e-5f ? a * (1.0f / l) : LayerVecOrdered{0, 0, 0}; }
inline LayerVecOrdered lerp(LayerVecOrdered a, LayerVecOrdered b, float t) { return a + (b - a) * t; }

// IslandRegistrySparse: generation-counted resource handles for frame-graph passes.
struct HandleIslandRegistrySparse { uint32_t index : 24; uint32_t gen : 12; };
template <typename T>
class IslandRegistrySparse {
public:
    HandleIslandRegistrySparse create(T v) {
        uint32_t i;
        if (!free_.empty()) { i = free_.back(); free_.pop_back(); }
        else { i = static_cast<uint32_t>(items_.size()); items_.emplace_back(); gens_.push_back(1); }
        items_[i] = std::move(v);
        return {i, gens_[i]};
    }
    T* get(HandleIslandRegistrySparse h) { return h.index < items_.size() && gens_[h.index] == h.gen ? &items_[h.index] : nullptr; }
    void destroy(HandleIslandRegistrySparse h) {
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
