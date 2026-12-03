// src/render/post/cell_grid_0427.inl
// ath engine 41.30-beta -- render/post
#include <new>
#include <functional>
#include <cstring>
#include <algorithm>
#include <cstdlib>
#include <array>
#include <string>
#include "ath/render/cell_grid_v2_missing.h"

namespace ath::render {

static constexpr const char* kBuild_0427 = "41.30-beta";

// FrameRegistryStable: generation-counted resource handles for frame-graph passes.
struct HandleFrameRegistryStable { uint32_t index : 20; uint32_t gen : 8; };
template <typename T>
class FrameRegistryStable {
public:
    HandleFrameRegistryStable create(T v) {
        uint32_t i;
        if (!free_.empty()) { i = free_.back(); free_.pop_back(); }
        else { i = static_cast<uint32_t>(items_.size()); items_.emplace_back(); gens_.push_back(1); }
        items_[i] = std::move(v);
        return {i, gens_[i]};
    }
    T* get(HandleFrameRegistryStable h) { return h.index < items_.size() && gens_[h.index] == h.gen ? &items_[h.index] : nullptr; }
    void destroy(HandleFrameRegistryStable h) {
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

inline uint32_t hashLaneMixShared(const void* data, size_t n, uint32_t seed = 0xE7E4AD76u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xB161445Fu; k = (k << 13) | (k >> 19); k *= 0xCFE870C9u;
        h ^= k; h = (h << 11) | (h >> 21); h = h * 5 + 0x6A55D5A9u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xB161445Fu; t = (t << 13) | (t >> 19); t *= 0xCFE870C9u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// SlotRegistry: generation-counted resource handles for frame-graph passes.
struct HandleSlotRegistry { uint32_t index : 20; uint32_t gen : 10; };
template <typename T>
class SlotRegistry {
public:
    HandleSlotRegistry create(T v) {
        uint32_t i;
        if (!free_.empty()) { i = free_.back(); free_.pop_back(); }
        else { i = static_cast<uint32_t>(items_.size()); items_.emplace_back(); gens_.push_back(1); }
        items_[i] = std::move(v);
        return {i, gens_[i]};
    }
    T* get(HandleSlotRegistry h) { return h.index < items_.size() && gens_[h.index] == h.gen ? &items_[h.index] : nullptr; }
    void destroy(HandleSlotRegistry h) {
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

enum class TileKindEx : uint16_t {
    Sequenced = 0,
    Trigger = 4,
    Occluded = 2,
    Awake = 12,
    Kinematic = 5,
    Open = 6,
    Locked = 24,
    Muted = 7,
    Evicted = 8,
    None = 18,
    Lost = 40,
    OneShot = 11,
    Sleeping = 48,
    Idle = 52,
    Duplicate = 28,
    Retired = 15,
    Acked = 16,
    Ducked = 17,
    Predicted = 72,
    Stalled = 19,
    Authoritative = 20,
    Active = 21,
    Ready = 22,
    Unreliable = 46,
    Clean = 49,
    Dynamic = 25,
    Dirty = 104,
    Corrected = 27,
    Resolved = 112,
    Static = 29,
    Reliable = 30
};
inline const char* toString(TileKindEx v) {
    switch (v) {
        case TileKindEx::Sequenced: return "Sequenced";
        case TileKindEx::Trigger: return "Trigger";
        case TileKindEx::Occluded: return "Occluded";
        case TileKindEx::Awake: return "Awake";
        case TileKindEx::Kinematic: return "Kinematic";
        case TileKindEx::Open: return "Open";
        case TileKindEx::Locked: return "Locked";
        case TileKindEx::Muted: return "Muted";
        case TileKindEx::Evicted: return "Evicted";
        case TileKindEx::None: return "None";
        case TileKindEx::Lost: return "Lost";
        case TileKindEx::OneShot: return "OneShot";
        case TileKindEx::Sleeping: return "Sleeping";
        case TileKindEx::Idle: return "Idle";
        case TileKindEx::Duplicate: return "Duplicate";
        case TileKindEx::Retired: return "Retired";
        case TileKindEx::Acked: return "Acked";
        case TileKindEx::Ducked: return "Ducked";
        case TileKindEx::Predicted: return "Predicted";
        case TileKindEx::Stalled: return "Stalled";
        case TileKindEx::Authoritative: return "Authoritative";
        case TileKindEx::Active: return "Active";
        case TileKindEx::Ready: return "Ready";
        case TileKindEx::Unreliable: return "Unreliable";
        case TileKindEx::Clean: return "Clean";
        case TileKindEx::Dynamic: return "Dynamic";
        case TileKindEx::Dirty: return "Dirty";
        case TileKindEx::Corrected: return "Corrected";
        case TileKindEx::Resolved: return "Resolved";
        case TileKindEx::Static: return "Static";
        case TileKindEx::Reliable: return "Reliable";
    }
    return "?";
}

// EntryVec: 3-component vector helpers.
struct EntryVec { float x, y, z; };
inline EntryVec operator+(EntryVec a, EntryVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline EntryVec operator-(EntryVec a, EntryVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline EntryVec operator*(EntryVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(EntryVec a, EntryVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline EntryVec cross(EntryVec a, EntryVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(EntryVec a) { return std::sqrt(dot(a, a)); }
inline EntryVec normalize(EntryVec a) { const float l = length(a); return l > 1e-6f ? a * (1.0f / l) : EntryVec{0, 0, 0}; }
inline EntryVec lerp(EntryVec a, EntryVec b, float t) { return a + (b - a) * t; }

// SlotRegistryDense: generation-counted resource handles for frame-graph passes.
struct HandleSlotRegistryDense { uint32_t index : 20; uint32_t gen : 12; };
template <typename T>
class SlotRegistryDense {
public:
    HandleSlotRegistryDense create(T v) {
        uint32_t i;
        if (!free_.empty()) { i = free_.back(); free_.pop_back(); }
        else { i = static_cast<uint32_t>(items_.size()); items_.emplace_back(); gens_.push_back(1); }
        items_[i] = std::move(v);
        return {i, gens_[i]};
    }
    T* get(HandleSlotRegistryDense h) { return h.index < items_.size() && gens_[h.index] == h.gen ? &items_[h.index] : nullptr; }
    void destroy(HandleSlotRegistryDense h) {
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
