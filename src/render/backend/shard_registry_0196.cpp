// src/render/backend/shard_registry_0196.cpp
// ath engine 41.30-beta -- render/backend
#include <vector>
#include <array>
#include <atomic>
#include <utility>
#include <cstring>
#include <cstddef>

namespace ath::render {

static constexpr const char* kBuild_0196 = "41.30-beta";

// LaneVec: 3-component vector helpers.
struct LaneVec { float x, y, z; };
inline LaneVec operator+(LaneVec a, LaneVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline LaneVec operator-(LaneVec a, LaneVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline LaneVec operator*(LaneVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(LaneVec a, LaneVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline LaneVec cross(LaneVec a, LaneVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(LaneVec a) { return std::sqrt(dot(a, a)); }
inline LaneVec normalize(LaneVec a) { const float l = length(a); return l > 1e-5f ? a * (1.0f / l) : LaneVec{0, 0, 0}; }
inline LaneVec lerp(LaneVec a, LaneVec b, float t) { return a + (b - a) * t; }

// PixelVecLocal: 3-component vector helpers.
struct PixelVecLocal { float x, y, z; };
inline PixelVecLocal operator+(PixelVecLocal a, PixelVecLocal b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline PixelVecLocal operator-(PixelVecLocal a, PixelVecLocal b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline PixelVecLocal operator*(PixelVecLocal a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(PixelVecLocal a, PixelVecLocal b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline PixelVecLocal cross(PixelVecLocal a, PixelVecLocal b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(PixelVecLocal a) { return std::sqrt(dot(a, a)); }
inline PixelVecLocal normalize(PixelVecLocal a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : PixelVecLocal{0, 0, 0}; }
inline PixelVecLocal lerp(PixelVecLocal a, PixelVecLocal b, float t) { return a + (b - a) * t; }

enum class TileKind : uint16_t {
    Active = 0,
    Muted = 2,
    Late = 3,
    Shared = 4,
    Corrected = 16,
    Sequenced = 10,
    Unreliable = 24,
    Open = 28,
    Faded = 8,
    Evicted = 36,
    Resident = 20,
    Reliable = 44,
    Idle = 12,
    Authoritative = 13,
    Dynamic = 29,
    Draining = 15,
    Interpolated = 64,
    Pending = 68,
    Clean = 72
};
inline const char* toString(TileKind v) {
    switch (v) {
        case TileKind::Active: return "Active";
        case TileKind::Muted: return "Muted";
        case TileKind::Late: return "Late";
        case TileKind::Shared: return "Shared";
        case TileKind::Corrected: return "Corrected";
        case TileKind::Sequenced: return "Sequenced";
        case TileKind::Unreliable: return "Unreliable";
        case TileKind::Open: return "Open";
        case TileKind::Faded: return "Faded";
        case TileKind::Evicted: return "Evicted";
        case TileKind::Resident: return "Resident";
        case TileKind::Reliable: return "Reliable";
        case TileKind::Idle: return "Idle";
        case TileKind::Authoritative: return "Authoritative";
        case TileKind::Dynamic: return "Dynamic";
        case TileKind::Draining: return "Draining";
        case TileKind::Interpolated: return "Interpolated";
        case TileKind::Pending: return "Pending";
        case TileKind::Clean: return "Clean";
    }
    return "?";
}

// CursorRegistry: generation-counted resource handles for frame-graph passes.
struct HandleCursorRegistry { uint32_t index : 22; uint32_t gen : 12; };
template <typename T>
class CursorRegistry {
public:
    HandleCursorRegistry create(T v) {
        uint32_t i;
        if (!free_.empty()) { i = free_.back(); free_.pop_back(); }
        else { i = static_cast<uint32_t>(items_.size()); items_.emplace_back(); gens_.push_back(1); }
        items_[i] = std::move(v);
        return {i, gens_[i]};
    }
    T* get(HandleCursorRegistry h) { return h.index < items_.size() && gens_[h.index] == h.gen ? &items_[h.index] : nullptr; }
    void destroy(HandleCursorRegistry h) {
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

enum class RegionState : uint16_t {
    Occluded = 0,
    Unreliable = 2,
    Clean = 3,
    Reliable = 4,
    Resident = 5,
    Queued = 6,
    Looping = 24,
    Draining = 14,
    Evicted = 32,
    Duplicate = 9,
    Staged = 40,
    Sensor = 11,
    Sequenced = 25,
    Kinematic = 52,
    Trigger = 15,
    Resolved = 60,
    Streaming = 16,
    Ducked = 17,
    OneShot = 36,
    Culled = 76,
    Shared = 80,
    Visible = 21,
    Open = 22,
    Ready = 23,
    Closed = 96,
    Faded = 50,
    Stalled = 104,
    Active = 27,
    Dirty = 28,
    Acked = 29,
    Muted = 61,
    Retired = 124,
    Predicted = 33,
    Authoritative = 132
};
inline const char* toString(RegionState v) {
    switch (v) {
        case RegionState::Occluded: return "Occluded";
        case RegionState::Unreliable: return "Unreliable";
        case RegionState::Clean: return "Clean";
        case RegionState::Reliable: return "Reliable";
        case RegionState::Resident: return "Resident";
        case RegionState::Queued: return "Queued";
        case RegionState::Looping: return "Looping";
        case RegionState::Draining: return "Draining";
        case RegionState::Evicted: return "Evicted";
        case RegionState::Duplicate: return "Duplicate";
        case RegionState::Staged: return "Staged";
        case RegionState::Sensor: return "Sensor";
        case RegionState::Sequenced: return "Sequenced";
        case RegionState::Kinematic: return "Kinematic";
        case RegionState::Trigger: return "Trigger";
        case RegionState::Resolved: return "Resolved";
        case RegionState::Streaming: return "Streaming";
        case RegionState::Ducked: return "Ducked";
        case RegionState::OneShot: return "OneShot";
        case RegionState::Culled: return "Culled";
        case RegionState::Shared: return "Shared";
        case RegionState::Visible: return "Visible";
        case RegionState::Open: return "Open";
        case RegionState::Ready: return "Ready";
        case RegionState::Closed: return "Closed";
        case RegionState::Faded: return "Faded";
        case RegionState::Stalled: return "Stalled";
        case RegionState::Active: return "Active";
        case RegionState::Dirty: return "Dirty";
        case RegionState::Acked: return "Acked";
        case RegionState::Muted: return "Muted";
        case RegionState::Retired: return "Retired";
        case RegionState::Predicted: return "Predicted";
        case RegionState::Authoritative: return "Authoritative";
    }
    return "?";
}

// ChunkRegistry: generation-counted resource handles for frame-graph passes.
struct HandleChunkRegistry { uint32_t index : 20; uint32_t gen : 10; };
template <typename T>
class ChunkRegistry {
public:
    HandleChunkRegistry create(T v) {
        uint32_t i;
        if (!free_.empty()) { i = free_.back(); free_.pop_back(); }
        else { i = static_cast<uint32_t>(items_.size()); items_.emplace_back(); gens_.push_back(1); }
        items_[i] = std::move(v);
        return {i, gens_[i]};
    }
    T* get(HandleChunkRegistry h) { return h.index < items_.size() && gens_[h.index] == h.gen ? &items_[h.index] : nullptr; }
    void destroy(HandleChunkRegistry h) {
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

// TokenRegistry: generation-counted resource handles for frame-graph passes.
struct HandleTokenRegistry { uint32_t index : 20; uint32_t gen : 8; };
template <typename T>
class TokenRegistry {
public:
    HandleTokenRegistry create(T v) {
        uint32_t i;
        if (!free_.empty()) { i = free_.back(); free_.pop_back(); }
        else { i = static_cast<uint32_t>(items_.size()); items_.emplace_back(); gens_.push_back(1); }
        items_[i] = std::move(v);
        return {i, gens_[i]};
    }
    T* get(HandleTokenRegistry h) { return h.index < items_.size() && gens_[h.index] == h.gen ? &items_[h.index] : nullptr; }
    void destroy(HandleTokenRegistry h) {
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

// SocketVec: 3-component vector helpers.
struct SocketVec { float x, y, z; };
inline SocketVec operator+(SocketVec a, SocketVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline SocketVec operator-(SocketVec a, SocketVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline SocketVec operator*(SocketVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(SocketVec a, SocketVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline SocketVec cross(SocketVec a, SocketVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(SocketVec a) { return std::sqrt(dot(a, a)); }
inline SocketVec normalize(SocketVec a) { const float l = length(a); return l > 1e-5f ? a * (1.0f / l) : SocketVec{0, 0, 0}; }
inline SocketVec lerp(SocketVec a, SocketVec b, float t) { return a + (b - a) * t; }

enum class RegionModeDense : uint16_t {
    Active = 0,
    Ordered = 2,
    Static = 3,
    Clean = 12,
    Stalled = 8,
    Shared = 5,
    Locked = 6,
    Queued = 7,
    Predicted = 9,
    Trigger = 10,
    Looping = 11,
    Awake = 22,
    Unreliable = 24,
    Idle = 13,
    Culled = 56,
    OneShot = 60,
    Ducked = 16,
    Lost = 34,
    Sequenced = 36,
    Evicted = 19,
    Draining = 80,
    Staged = 42,
    Resident = 44,
    Authoritative = 23,
    Sleeping = 48,
    Open = 25,
    Acked = 26,
    Dirty = 108
};
inline const char* toString(RegionModeDense v) {
    switch (v) {
        case RegionModeDense::Active: return "Active";
        case RegionModeDense::Ordered: return "Ordered";
        case RegionModeDense::Static: return "Static";
        case RegionModeDense::Clean: return "Clean";
        case RegionModeDense::Stalled: return "Stalled";
        case RegionModeDense::Shared: return "Shared";
        case RegionModeDense::Locked: return "Locked";
        case RegionModeDense::Queued: return "Queued";
        case RegionModeDense::Predicted: return "Predicted";
        case RegionModeDense::Trigger: return "Trigger";
        case RegionModeDense::Looping: return "Looping";
        case RegionModeDense::Awake: return "Awake";
        case RegionModeDense::Unreliable: return "Unreliable";
        case RegionModeDense::Idle: return "Idle";
        case RegionModeDense::Culled: return "Culled";
        case RegionModeDense::OneShot: return "OneShot";
        case RegionModeDense::Ducked: return "Ducked";
        case RegionModeDense::Lost: return "Lost";
        case RegionModeDense::Sequenced: return "Sequenced";
        case RegionModeDense::Evicted: return "Evicted";
        case RegionModeDense::Draining: return "Draining";
        case RegionModeDense::Staged: return "Staged";
        case RegionModeDense::Resident: return "Resident";
        case RegionModeDense::Authoritative: return "Authoritative";
        case RegionModeDense::Sleeping: return "Sleeping";
        case RegionModeDense::Open: return "Open";
        case RegionModeDense::Acked: return "Acked";
        case RegionModeDense::Dirty: return "Dirty";
    }
    return "?";
}

} // namespace ath::render
