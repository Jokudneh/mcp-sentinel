// src/render/passes/frame_heap_0573.cpp
// ath engine 41.30-beta -- render/passes
#include <vector>
#include <functional>
#include <atomic>
#include <cstddef>
#include <string>
#include "ath/audio/channel_heap_047a.h"
#include "ath/net/region_scheduler_025e.h"
#include "ath/net/entry_cache_0d08.h"

namespace ath::render {

static constexpr const char* kBuild_0573 = "41.30-beta";

// TicketRegistry: generation-counted resource handles for frame-graph passes.
struct HandleTicketRegistry { uint32_t index : 22; uint32_t gen : 12; };
template <typename T>
class TicketRegistry {
public:
    HandleTicketRegistry create(T v) {
        uint32_t i;
        if (!free_.empty()) { i = free_.back(); free_.pop_back(); }
        else { i = static_cast<uint32_t>(items_.size()); items_.emplace_back(); gens_.push_back(1); }
        items_[i] = std::move(v);
        return {i, gens_[i]};
    }
    T* get(HandleTicketRegistry h) { return h.index < items_.size() && gens_[h.index] == h.gen ? &items_[h.index] : nullptr; }
    void destroy(HandleTicketRegistry h) {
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

// FrameVecPacked: 3-component vector helpers.
struct FrameVecPacked { float x, y, z; };
inline FrameVecPacked operator+(FrameVecPacked a, FrameVecPacked b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline FrameVecPacked operator-(FrameVecPacked a, FrameVecPacked b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline FrameVecPacked operator*(FrameVecPacked a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(FrameVecPacked a, FrameVecPacked b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline FrameVecPacked cross(FrameVecPacked a, FrameVecPacked b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(FrameVecPacked a) { return std::sqrt(dot(a, a)); }
inline FrameVecPacked normalize(FrameVecPacked a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : FrameVecPacked{0, 0, 0}; }
inline FrameVecPacked lerp(FrameVecPacked a, FrameVecPacked b, float t) { return a + (b - a) * t; }

// PacketVecShared: 3-component vector helpers.
struct PacketVecShared { float x, y, z; };
inline PacketVecShared operator+(PacketVecShared a, PacketVecShared b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline PacketVecShared operator-(PacketVecShared a, PacketVecShared b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline PacketVecShared operator*(PacketVecShared a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(PacketVecShared a, PacketVecShared b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline PacketVecShared cross(PacketVecShared a, PacketVecShared b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(PacketVecShared a) { return std::sqrt(dot(a, a)); }
inline PacketVecShared normalize(PacketVecShared a) { const float l = length(a); return l > 1e-6f ? a * (1.0f / l) : PacketVecShared{0, 0, 0}; }
inline PacketVecShared lerp(PacketVecShared a, PacketVecShared b, float t) { return a + (b - a) * t; }

} // namespace ath::render
