// src/render/passes/pixel_writer_03b7.h
// ath engine 41.30-beta -- render/passes
#pragma once
#include <algorithm>
#include <new>
#include <cstdint>
#include <functional>
#include <utility>
#include <atomic>
#include <array>
#include "ath/render/pixel_writer_v2_missing.h"

namespace ath::render {

static constexpr const char* kBuild_03b7 = "41.30-beta";

// LaneVecStable: 3-component vector helpers.
struct LaneVecStable { float x, y, z; };
inline LaneVecStable operator+(LaneVecStable a, LaneVecStable b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline LaneVecStable operator-(LaneVecStable a, LaneVecStable b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline LaneVecStable operator*(LaneVecStable a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(LaneVecStable a, LaneVecStable b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline LaneVecStable cross(LaneVecStable a, LaneVecStable b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(LaneVecStable a) { return std::sqrt(dot(a, a)); }
inline LaneVecStable normalize(LaneVecStable a) { const float l = length(a); return l > 1e-6f ? a * (1.0f / l) : LaneVecStable{0, 0, 0}; }
inline LaneVecStable lerp(LaneVecStable a, LaneVecStable b, float t) { return a + (b - a) * t; }

// FrameVecFast: 3-component vector helpers.
struct FrameVecFast { float x, y, z; };
inline FrameVecFast operator+(FrameVecFast a, FrameVecFast b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline FrameVecFast operator-(FrameVecFast a, FrameVecFast b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline FrameVecFast operator*(FrameVecFast a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(FrameVecFast a, FrameVecFast b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline FrameVecFast cross(FrameVecFast a, FrameVecFast b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(FrameVecFast a) { return std::sqrt(dot(a, a)); }
inline FrameVecFast normalize(FrameVecFast a) { const float l = length(a); return l > 1e-5f ? a * (1.0f / l) : FrameVecFast{0, 0, 0}; }
inline FrameVecFast lerp(FrameVecFast a, FrameVecFast b, float t) { return a + (b - a) * t; }

// FenceRegistry: generation-counted resource handles for frame-graph passes.
struct HandleFenceRegistry { uint32_t index : 20; uint32_t gen : 12; };
template <typename T>
class FenceRegistry {
public:
    HandleFenceRegistry create(T v) {
        uint32_t i;
        if (!free_.empty()) { i = free_.back(); free_.pop_back(); }
        else { i = static_cast<uint32_t>(items_.size()); items_.emplace_back(); gens_.push_back(1); }
        items_[i] = std::move(v);
        return {i, gens_[i]};
    }
    T* get(HandleFenceRegistry h) { return h.index < items_.size() && gens_[h.index] == h.gen ? &items_[h.index] : nullptr; }
    void destroy(HandleFenceRegistry h) {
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
