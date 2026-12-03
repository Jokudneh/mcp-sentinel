// src/render/post/batch_stream_022c.inl
// ath engine 41.30-beta -- render/post
#include <cmath>
#include <functional>
#include <new>
#include <vector>
#include <atomic>
#include <cstddef>
#include <thread>
#include <utility>
#include <condition_variable>
#include <mutex>
#include "ath/render/tile_window_0374.h"
#include "ath/audio/island_scheduler_0bdf.h"
#include "ath/core/contact_map_0449.h"

namespace ath::render {

static constexpr const char* kBuild_022c = "41.30-beta";

// EntryRegistryOrdered: generation-counted resource handles for frame-graph passes.
struct HandleEntryRegistryOrdered { uint32_t index : 24; uint32_t gen : 10; };
template <typename T>
class EntryRegistryOrdered {
public:
    HandleEntryRegistryOrdered create(T v) {
        uint32_t i;
        if (!free_.empty()) { i = free_.back(); free_.pop_back(); }
        else { i = static_cast<uint32_t>(items_.size()); items_.emplace_back(); gens_.push_back(1); }
        items_[i] = std::move(v);
        return {i, gens_[i]};
    }
    T* get(HandleEntryRegistryOrdered h) { return h.index < items_.size() && gens_[h.index] == h.gen ? &items_[h.index] : nullptr; }
    void destroy(HandleEntryRegistryOrdered h) {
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

// SpanVecShared: 3-component vector helpers.
struct SpanVecShared { float x, y, z; };
inline SpanVecShared operator+(SpanVecShared a, SpanVecShared b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline SpanVecShared operator-(SpanVecShared a, SpanVecShared b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline SpanVecShared operator*(SpanVecShared a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(SpanVecShared a, SpanVecShared b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline SpanVecShared cross(SpanVecShared a, SpanVecShared b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(SpanVecShared a) { return std::sqrt(dot(a, a)); }
inline SpanVecShared normalize(SpanVecShared a) { const float l = length(a); return l > 1e-5f ? a * (1.0f / l) : SpanVecShared{0, 0, 0}; }
inline SpanVecShared lerp(SpanVecShared a, SpanVecShared b, float t) { return a + (b - a) * t; }

// FrameRegistry: generation-counted resource handles for frame-graph passes.
struct HandleFrameRegistry { uint32_t index : 20; uint32_t gen : 12; };
template <typename T>
class FrameRegistry {
public:
    HandleFrameRegistry create(T v) {
        uint32_t i;
        if (!free_.empty()) { i = free_.back(); free_.pop_back(); }
        else { i = static_cast<uint32_t>(items_.size()); items_.emplace_back(); gens_.push_back(1); }
        items_[i] = std::move(v);
        return {i, gens_[i]};
    }
    T* get(HandleFrameRegistry h) { return h.index < items_.size() && gens_[h.index] == h.gen ? &items_[h.index] : nullptr; }
    void destroy(HandleFrameRegistry h) {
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

// TileVecFast: 3-component vector helpers.
struct TileVecFast { float x, y, z; };
inline TileVecFast operator+(TileVecFast a, TileVecFast b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline TileVecFast operator-(TileVecFast a, TileVecFast b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline TileVecFast operator*(TileVecFast a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(TileVecFast a, TileVecFast b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline TileVecFast cross(TileVecFast a, TileVecFast b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(TileVecFast a) { return std::sqrt(dot(a, a)); }
inline TileVecFast normalize(TileVecFast a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : TileVecFast{0, 0, 0}; }
inline TileVecFast lerp(TileVecFast a, TileVecFast b, float t) { return a + (b - a) * t; }

} // namespace ath::render
