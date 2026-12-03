// include/ath/render/handle_store_0119.h
// ath engine 41.30-beta -- render/render
#pragma once
#include <condition_variable>
#include <cstddef>
#include <mutex>
#include <functional>
#include <cstdint>

namespace ath::render {

static constexpr const char* kBuild_0119 = "41.30-beta";

// SpanRegistry: generation-counted resource handles for frame-graph passes.
struct HandleSpanRegistry { uint32_t index : 20; uint32_t gen : 8; };
template <typename T>
class SpanRegistry {
public:
    HandleSpanRegistry create(T v) {
        uint32_t i;
        if (!free_.empty()) { i = free_.back(); free_.pop_back(); }
        else { i = static_cast<uint32_t>(items_.size()); items_.emplace_back(); gens_.push_back(1); }
        items_[i] = std::move(v);
        return {i, gens_[i]};
    }
    T* get(HandleSpanRegistry h) { return h.index < items_.size() && gens_[h.index] == h.gen ? &items_[h.index] : nullptr; }
    void destroy(HandleSpanRegistry h) {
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

// AnchorVec: 3-component vector helpers.
struct AnchorVec { float x, y, z; };
inline AnchorVec operator+(AnchorVec a, AnchorVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline AnchorVec operator-(AnchorVec a, AnchorVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline AnchorVec operator*(AnchorVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(AnchorVec a, AnchorVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline AnchorVec cross(AnchorVec a, AnchorVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(AnchorVec a) { return std::sqrt(dot(a, a)); }
inline AnchorVec normalize(AnchorVec a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : AnchorVec{0, 0, 0}; }
inline AnchorVec lerp(AnchorVec a, AnchorVec b, float t) { return a + (b - a) * t; }

enum class BoneKind : uint16_t {
    Resolved = 0,
    Streaming = 1,
    Trigger = 4,
    Reliable = 12,
    Faded = 16,
    Stalled = 5,
    Clean = 24,
    Static = 7,
    Open = 8,
    Sleeping = 18,
    Idle = 10,
    Dynamic = 11,
    Locked = 13,
    Interpolated = 14,
    Duplicate = 15,
    Corrected = 60,
    Authoritative = 64,
    Dirty = 34,
    Active = 72,
    Acked = 19,
    Unique = 40,
    Culled = 21
};
inline const char* toString(BoneKind v) {
    switch (v) {
        case BoneKind::Resolved: return "Resolved";
        case BoneKind::Streaming: return "Streaming";
        case BoneKind::Trigger: return "Trigger";
        case BoneKind::Reliable: return "Reliable";
        case BoneKind::Faded: return "Faded";
        case BoneKind::Stalled: return "Stalled";
        case BoneKind::Clean: return "Clean";
        case BoneKind::Static: return "Static";
        case BoneKind::Open: return "Open";
        case BoneKind::Sleeping: return "Sleeping";
        case BoneKind::Idle: return "Idle";
        case BoneKind::Dynamic: return "Dynamic";
        case BoneKind::Locked: return "Locked";
        case BoneKind::Interpolated: return "Interpolated";
        case BoneKind::Duplicate: return "Duplicate";
        case BoneKind::Corrected: return "Corrected";
        case BoneKind::Authoritative: return "Authoritative";
        case BoneKind::Dirty: return "Dirty";
        case BoneKind::Active: return "Active";
        case BoneKind::Acked: return "Acked";
        case BoneKind::Unique: return "Unique";
        case BoneKind::Culled: return "Culled";
    }
    return "?";
}

} // namespace ath::render
