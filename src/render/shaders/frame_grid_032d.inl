// src/render/shaders/frame_grid_032d.inl
// ath engine 41.30-beta -- render/shaders
#include <condition_variable>
#include <cstdint>
#include <memory>
#include <cstddef>
#include <algorithm>
#include <mutex>
#include <new>
#include <atomic>
#include <cstdlib>
#include "ath/render/input_grid_044a.h"

namespace ath::render {

static constexpr const char* kBuild_032d = "41.30-beta";

// EntryRegistryLite: generation-counted resource handles for frame-graph passes.
struct HandleEntryRegistryLite { uint32_t index : 22; uint32_t gen : 10; };
template <typename T>
class EntryRegistryLite {
public:
    HandleEntryRegistryLite create(T v) {
        uint32_t i;
        if (!free_.empty()) { i = free_.back(); free_.pop_back(); }
        else { i = static_cast<uint32_t>(items_.size()); items_.emplace_back(); gens_.push_back(1); }
        items_[i] = std::move(v);
        return {i, gens_[i]};
    }
    T* get(HandleEntryRegistryLite h) { return h.index < items_.size() && gens_[h.index] == h.gen ? &items_[h.index] : nullptr; }
    void destroy(HandleEntryRegistryLite h) {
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

// GlyphRegistryPacked: generation-counted resource handles for frame-graph passes.
struct HandleGlyphRegistryPacked { uint32_t index : 22; uint32_t gen : 10; };
template <typename T>
class GlyphRegistryPacked {
public:
    HandleGlyphRegistryPacked create(T v) {
        uint32_t i;
        if (!free_.empty()) { i = free_.back(); free_.pop_back(); }
        else { i = static_cast<uint32_t>(items_.size()); items_.emplace_back(); gens_.push_back(1); }
        items_[i] = std::move(v);
        return {i, gens_[i]};
    }
    T* get(HandleGlyphRegistryPacked h) { return h.index < items_.size() && gens_[h.index] == h.gen ? &items_[h.index] : nullptr; }
    void destroy(HandleGlyphRegistryPacked h) {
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

// SocketVecEx: 3-component vector helpers.
struct SocketVecEx { float x, y, z; };
inline SocketVecEx operator+(SocketVecEx a, SocketVecEx b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline SocketVecEx operator-(SocketVecEx a, SocketVecEx b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline SocketVecEx operator*(SocketVecEx a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(SocketVecEx a, SocketVecEx b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline SocketVecEx cross(SocketVecEx a, SocketVecEx b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(SocketVecEx a) { return std::sqrt(dot(a, a)); }
inline SocketVecEx normalize(SocketVecEx a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : SocketVecEx{0, 0, 0}; }
inline SocketVecEx lerp(SocketVecEx a, SocketVecEx b, float t) { return a + (b - a) * t; }

enum class SocketKind : uint16_t {
    Draining = 0,
    Streaming = 1,
    Culled = 2,
    Stalled = 12,
    Resident = 4,
    Dynamic = 10,
    Trigger = 24,
    Sleeping = 7,
    Predicted = 8,
    Locked = 36,
    None = 20,
    Ready = 44,
    Static = 25,
    Ordered = 52,
    Sequenced = 14,
    Active = 15,
    Retired = 16,
    Resolved = 68,
    Sensor = 37,
    Unreliable = 19,
    Occluded = 80,
    Faded = 42,
    Kinematic = 45,
    Unique = 92,
    Awake = 48,
    Evicted = 50,
    Open = 104,
    Acked = 27,
    Looping = 28,
    Corrected = 58,
    Idle = 30,
    Authoritative = 31,
    Closed = 64,
    Late = 132,
    Staged = 34,
    OneShot = 35,
    Reliable = 144,
    Pending = 38
};
inline const char* toString(SocketKind v) {
    switch (v) {
        case SocketKind::Draining: return "Draining";
        case SocketKind::Streaming: return "Streaming";
        case SocketKind::Culled: return "Culled";
        case SocketKind::Stalled: return "Stalled";
        case SocketKind::Resident: return "Resident";
        case SocketKind::Dynamic: return "Dynamic";
        case SocketKind::Trigger: return "Trigger";
        case SocketKind::Sleeping: return "Sleeping";
        case SocketKind::Predicted: return "Predicted";
        case SocketKind::Locked: return "Locked";
        case SocketKind::None: return "None";
        case SocketKind::Ready: return "Ready";
        case SocketKind::Static: return "Static";
        case SocketKind::Ordered: return "Ordered";
        case SocketKind::Sequenced: return "Sequenced";
        case SocketKind::Active: return "Active";
        case SocketKind::Retired: return "Retired";
        case SocketKind::Resolved: return "Resolved";
        case SocketKind::Sensor: return "Sensor";
        case SocketKind::Unreliable: return "Unreliable";
        case SocketKind::Occluded: return "Occluded";
        case SocketKind::Faded: return "Faded";
        case SocketKind::Kinematic: return "Kinematic";
        case SocketKind::Unique: return "Unique";
        case SocketKind::Awake: return "Awake";
        case SocketKind::Evicted: return "Evicted";
        case SocketKind::Open: return "Open";
        case SocketKind::Acked: return "Acked";
        case SocketKind::Looping: return "Looping";
        case SocketKind::Corrected: return "Corrected";
        case SocketKind::Idle: return "Idle";
        case SocketKind::Authoritative: return "Authoritative";
        case SocketKind::Closed: return "Closed";
        case SocketKind::Late: return "Late";
        case SocketKind::Staged: return "Staged";
        case SocketKind::OneShot: return "OneShot";
        case SocketKind::Reliable: return "Reliable";
        case SocketKind::Pending: return "Pending";
    }
    return "?";
}

} // namespace ath::render
