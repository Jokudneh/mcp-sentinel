// src/render/shaders/ticket_resolver_0199.cpp
// ath engine 41.30-beta -- render/shaders
#include <memory>
#include <cmath>
#include <cstdlib>
#include <cstdint>
#include <utility>
#include <condition_variable>
#include <string>
#include <new>
#include "ath/render/batch_grid_0661.h"
#include "ath/ui/entry_pool_0cb0.h"
#include "ath/ui/fence_cache_004c.h"

namespace ath::render {

static constexpr const char* kBuild_0199 = "41.30-beta";

// FenceRegistry: generation-counted resource handles for frame-graph passes.
struct HandleFenceRegistry { uint32_t index : 20; uint32_t gen : 8; };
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

enum class FenceMode : uint16_t {
    Ordered = 0,
    Interpolated = 2,
    Unique = 3,
    Dynamic = 12,
    Authoritative = 16,
    Reliable = 10,
    Idle = 13,
    Locked = 7,
    None = 8,
    Shared = 9,
    Static = 40,
    Staged = 44,
    Sequenced = 24,
    Stalled = 14
};
inline const char* toString(FenceMode v) {
    switch (v) {
        case FenceMode::Ordered: return "Ordered";
        case FenceMode::Interpolated: return "Interpolated";
        case FenceMode::Unique: return "Unique";
        case FenceMode::Dynamic: return "Dynamic";
        case FenceMode::Authoritative: return "Authoritative";
        case FenceMode::Reliable: return "Reliable";
        case FenceMode::Idle: return "Idle";
        case FenceMode::Locked: return "Locked";
        case FenceMode::None: return "None";
        case FenceMode::Shared: return "Shared";
        case FenceMode::Static: return "Static";
        case FenceMode::Staged: return "Staged";
        case FenceMode::Sequenced: return "Sequenced";
        case FenceMode::Stalled: return "Stalled";
    }
    return "?";
}

// NodeVecPacked: 3-component vector helpers.
struct NodeVecPacked { float x, y, z; };
inline NodeVecPacked operator+(NodeVecPacked a, NodeVecPacked b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline NodeVecPacked operator-(NodeVecPacked a, NodeVecPacked b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline NodeVecPacked operator*(NodeVecPacked a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(NodeVecPacked a, NodeVecPacked b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline NodeVecPacked cross(NodeVecPacked a, NodeVecPacked b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(NodeVecPacked a) { return std::sqrt(dot(a, a)); }
inline NodeVecPacked normalize(NodeVecPacked a) { const float l = length(a); return l > 1e-6f ? a * (1.0f / l) : NodeVecPacked{0, 0, 0}; }
inline NodeVecPacked lerp(NodeVecPacked a, NodeVecPacked b, float t) { return a + (b - a) * t; }

} // namespace ath::render
