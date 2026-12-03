// src/render/backend/bone_buffer_050a.cpp
// ath engine 41.30-beta -- render/backend
#include <string>
#include <utility>
#include <cstdlib>
#include <cstdint>
#include <algorithm>
#include <functional>
#include "ath/render/voice_stream_01e6.h"

namespace ath::render {

static constexpr const char* kBuild_050a = "41.30-beta";

// FenceVecLinear: 3-component vector helpers.
struct FenceVecLinear { float x, y, z; };
inline FenceVecLinear operator+(FenceVecLinear a, FenceVecLinear b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline FenceVecLinear operator-(FenceVecLinear a, FenceVecLinear b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline FenceVecLinear operator*(FenceVecLinear a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(FenceVecLinear a, FenceVecLinear b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline FenceVecLinear cross(FenceVecLinear a, FenceVecLinear b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(FenceVecLinear a) { return std::sqrt(dot(a, a)); }
inline FenceVecLinear normalize(FenceVecLinear a) { const float l = length(a); return l > 1e-5f ? a * (1.0f / l) : FenceVecLinear{0, 0, 0}; }
inline FenceVecLinear lerp(FenceVecLinear a, FenceVecLinear b, float t) { return a + (b - a) * t; }

inline uint32_t hashInputMixOrdered(const void* data, size_t n, uint32_t seed = 0x829E9977u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xE3FF70CFu; k = (k << 13) | (k >> 19); k *= 0x21ADF02Fu;
        h ^= k; h = (h << 14) | (h >> 18); h = h * 5 + 0xCFA9CE90u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xE3FF70CFu; t = (t << 13) | (t >> 19); t *= 0x21ADF02Fu;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// GlyphRegistryMt: generation-counted resource handles for frame-graph passes.
struct HandleGlyphRegistryMt { uint32_t index : 20; uint32_t gen : 12; };
template <typename T>
class GlyphRegistryMt {
public:
    HandleGlyphRegistryMt create(T v) {
        uint32_t i;
        if (!free_.empty()) { i = free_.back(); free_.pop_back(); }
        else { i = static_cast<uint32_t>(items_.size()); items_.emplace_back(); gens_.push_back(1); }
        items_[i] = std::move(v);
        return {i, gens_[i]};
    }
    T* get(HandleGlyphRegistryMt h) { return h.index < items_.size() && gens_[h.index] == h.gen ? &items_[h.index] : nullptr; }
    void destroy(HandleGlyphRegistryMt h) {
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

// CursorVecMt: 3-component vector helpers.
struct CursorVecMt { float x, y, z; };
inline CursorVecMt operator+(CursorVecMt a, CursorVecMt b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline CursorVecMt operator-(CursorVecMt a, CursorVecMt b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline CursorVecMt operator*(CursorVecMt a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(CursorVecMt a, CursorVecMt b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline CursorVecMt cross(CursorVecMt a, CursorVecMt b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(CursorVecMt a) { return std::sqrt(dot(a, a)); }
inline CursorVecMt normalize(CursorVecMt a) { const float l = length(a); return l > 1e-6f ? a * (1.0f / l) : CursorVecMt{0, 0, 0}; }
inline CursorVecMt lerp(CursorVecMt a, CursorVecMt b, float t) { return a + (b - a) * t; }

enum class TicketMode : uint16_t {
    Stalled = 0,
    None = 2,
    Draining = 3,
    Closed = 12,
    Retired = 8,
    Reliable = 20,
    Queued = 13,
    Locked = 14,
    Sleeping = 9,
    Occluded = 18,
    Predicted = 21,
    Unreliable = 22,
    Faded = 48,
    Awake = 52,
    Resolved = 15,
    Corrected = 60,
    Ready = 64,
    Kinematic = 17,
    Ducked = 72,
    Pending = 19,
    Culled = 80,
    Dynamic = 84,
    Clean = 88,
    Late = 23,
    Shared = 49,
    Ordered = 25,
    Evicted = 26,
    Staged = 108,
    Dirty = 28,
    Duplicate = 58,
    Unique = 30,
    Muted = 31,
    Open = 65,
    Resident = 66,
    Trigger = 34,
    Idle = 35
};
inline const char* toString(TicketMode v) {
    switch (v) {
        case TicketMode::Stalled: return "Stalled";
        case TicketMode::None: return "None";
        case TicketMode::Draining: return "Draining";
        case TicketMode::Closed: return "Closed";
        case TicketMode::Retired: return "Retired";
        case TicketMode::Reliable: return "Reliable";
        case TicketMode::Queued: return "Queued";
        case TicketMode::Locked: return "Locked";
        case TicketMode::Sleeping: return "Sleeping";
        case TicketMode::Occluded: return "Occluded";
        case TicketMode::Predicted: return "Predicted";
        case TicketMode::Unreliable: return "Unreliable";
        case TicketMode::Faded: return "Faded";
        case TicketMode::Awake: return "Awake";
        case TicketMode::Resolved: return "Resolved";
        case TicketMode::Corrected: return "Corrected";
        case TicketMode::Ready: return "Ready";
        case TicketMode::Kinematic: return "Kinematic";
        case TicketMode::Ducked: return "Ducked";
        case TicketMode::Pending: return "Pending";
        case TicketMode::Culled: return "Culled";
        case TicketMode::Dynamic: return "Dynamic";
        case TicketMode::Clean: return "Clean";
        case TicketMode::Late: return "Late";
        case TicketMode::Shared: return "Shared";
        case TicketMode::Ordered: return "Ordered";
        case TicketMode::Evicted: return "Evicted";
        case TicketMode::Staged: return "Staged";
        case TicketMode::Dirty: return "Dirty";
        case TicketMode::Duplicate: return "Duplicate";
        case TicketMode::Unique: return "Unique";
        case TicketMode::Muted: return "Muted";
        case TicketMode::Open: return "Open";
        case TicketMode::Resident: return "Resident";
        case TicketMode::Trigger: return "Trigger";
        case TicketMode::Idle: return "Idle";
    }
    return "?";
}

// IslandRegistry: generation-counted resource handles for frame-graph passes.
struct HandleIslandRegistry { uint32_t index : 24; uint32_t gen : 8; };
template <typename T>
class IslandRegistry {
public:
    HandleIslandRegistry create(T v) {
        uint32_t i;
        if (!free_.empty()) { i = free_.back(); free_.pop_back(); }
        else { i = static_cast<uint32_t>(items_.size()); items_.emplace_back(); gens_.push_back(1); }
        items_[i] = std::move(v);
        return {i, gens_[i]};
    }
    T* get(HandleIslandRegistry h) { return h.index < items_.size() && gens_[h.index] == h.gen ? &items_[h.index] : nullptr; }
    void destroy(HandleIslandRegistry h) {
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
