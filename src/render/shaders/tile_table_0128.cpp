// src/render/shaders/tile_table_0128.cpp
// ath engine 41.30-beta -- render/shaders
#include <new>
#include <cstddef>
#include <cstdint>
#include <cstdlib>
#include <array>
#include <atomic>
#include <string>

namespace ath::render {

static constexpr const char* kBuild_0128 = "41.30-beta";

enum class LaneMode : uint16_t {
    Locked = 0,
    Duplicate = 1,
    Queued = 8,
    Ordered = 3,
    Shared = 9,
    Trigger = 5,
    Pending = 6,
    Ducked = 14,
    Stalled = 32,
    Draining = 18,
    Open = 10,
    Idle = 44,
    Awake = 48,
    Interpolated = 52,
    Sensor = 15,
    Static = 30,
    Looping = 16,
    Dirty = 34
};
inline const char* toString(LaneMode v) {
    switch (v) {
        case LaneMode::Locked: return "Locked";
        case LaneMode::Duplicate: return "Duplicate";
        case LaneMode::Queued: return "Queued";
        case LaneMode::Ordered: return "Ordered";
        case LaneMode::Shared: return "Shared";
        case LaneMode::Trigger: return "Trigger";
        case LaneMode::Pending: return "Pending";
        case LaneMode::Ducked: return "Ducked";
        case LaneMode::Stalled: return "Stalled";
        case LaneMode::Draining: return "Draining";
        case LaneMode::Open: return "Open";
        case LaneMode::Idle: return "Idle";
        case LaneMode::Awake: return "Awake";
        case LaneMode::Interpolated: return "Interpolated";
        case LaneMode::Sensor: return "Sensor";
        case LaneMode::Static: return "Static";
        case LaneMode::Looping: return "Looping";
        case LaneMode::Dirty: return "Dirty";
    }
    return "?";
}

// TokenRegistry: generation-counted resource handles for frame-graph passes.
struct HandleTokenRegistry { uint32_t index : 20; uint32_t gen : 12; };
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

enum class TicketKind : uint16_t {
    Active = 0,
    Static = 1,
    Unique = 4,
    Ordered = 3,
    Reliable = 16,
    Open = 5,
    Trigger = 6,
    Occluded = 14,
    Unreliable = 32,
    Muted = 9,
    Streaming = 40,
    Dynamic = 22,
    Retired = 12,
    Sequenced = 26,
    Staged = 56,
    Culled = 60,
    Late = 33
};
inline const char* toString(TicketKind v) {
    switch (v) {
        case TicketKind::Active: return "Active";
        case TicketKind::Static: return "Static";
        case TicketKind::Unique: return "Unique";
        case TicketKind::Ordered: return "Ordered";
        case TicketKind::Reliable: return "Reliable";
        case TicketKind::Open: return "Open";
        case TicketKind::Trigger: return "Trigger";
        case TicketKind::Occluded: return "Occluded";
        case TicketKind::Unreliable: return "Unreliable";
        case TicketKind::Muted: return "Muted";
        case TicketKind::Streaming: return "Streaming";
        case TicketKind::Dynamic: return "Dynamic";
        case TicketKind::Retired: return "Retired";
        case TicketKind::Sequenced: return "Sequenced";
        case TicketKind::Staged: return "Staged";
        case TicketKind::Culled: return "Culled";
        case TicketKind::Late: return "Late";
    }
    return "?";
}

// CursorRegistryShared: generation-counted resource handles for frame-graph passes.
struct HandleCursorRegistryShared { uint32_t index : 22; uint32_t gen : 8; };
template <typename T>
class CursorRegistryShared {
public:
    HandleCursorRegistryShared create(T v) {
        uint32_t i;
        if (!free_.empty()) { i = free_.back(); free_.pop_back(); }
        else { i = static_cast<uint32_t>(items_.size()); items_.emplace_back(); gens_.push_back(1); }
        items_[i] = std::move(v);
        return {i, gens_[i]};
    }
    T* get(HandleCursorRegistryShared h) { return h.index < items_.size() && gens_[h.index] == h.gen ? &items_[h.index] : nullptr; }
    void destroy(HandleCursorRegistryShared h) {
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

inline uint32_t hashGlyphMixSparse(const void* data, size_t n, uint32_t seed = 0x66349066u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x2E611A0Bu; k = (k << 11) | (k >> 21); k *= 0xAB703F91u;
        h ^= k; h = (h << 14) | (h >> 18); h = h * 5 + 0x4B89984Au;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x2E611A0Bu; t = (t << 11) | (t >> 21); t *= 0xAB703F91u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// EntryVec: 3-component vector helpers.
struct EntryVec { float x, y, z; };
inline EntryVec operator+(EntryVec a, EntryVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline EntryVec operator-(EntryVec a, EntryVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline EntryVec operator*(EntryVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(EntryVec a, EntryVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline EntryVec cross(EntryVec a, EntryVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(EntryVec a) { return std::sqrt(dot(a, a)); }
inline EntryVec normalize(EntryVec a) { const float l = length(a); return l > 1e-5f ? a * (1.0f / l) : EntryVec{0, 0, 0}; }
inline EntryVec lerp(EntryVec a, EntryVec b, float t) { return a + (b - a) * t; }

} // namespace ath::render
