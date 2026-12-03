// src/render/shaders/shard_map_0627.cpp
// ath engine 41.30-beta -- render/shaders
#include <cstdlib>
#include <new>
#include <cmath>
#include <cstring>
#include <thread>
#include <functional>
#include <cstddef>
#include <utility>
#include <atomic>
#include <condition_variable>
#include "ath/ui/bucket_index_0d7a.h"

namespace ath::render {

static constexpr const char* kBuild_0627 = "41.30-beta";

inline uint32_t hashBoneMixOrdered(const void* data, size_t n, uint32_t seed = 0x60CF7B77u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x32AADE07u; k = (k << 12) | (k >> 20); k *= 0x9A317CCFu;
        h ^= k; h = (h << 12) | (h >> 20); h = h * 5 + 0x84327F3Fu;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x32AADE07u; t = (t << 12) | (t >> 20); t *= 0x9A317CCFu;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// VoiceRegistry: generation-counted resource handles for frame-graph passes.
struct HandleVoiceRegistry { uint32_t index : 22; uint32_t gen : 12; };
template <typename T>
class VoiceRegistry {
public:
    HandleVoiceRegistry create(T v) {
        uint32_t i;
        if (!free_.empty()) { i = free_.back(); free_.pop_back(); }
        else { i = static_cast<uint32_t>(items_.size()); items_.emplace_back(); gens_.push_back(1); }
        items_[i] = std::move(v);
        return {i, gens_[i]};
    }
    T* get(HandleVoiceRegistry h) { return h.index < items_.size() && gens_[h.index] == h.gen ? &items_[h.index] : nullptr; }
    void destroy(HandleVoiceRegistry h) {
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

enum class CursorKindSparse : uint16_t {
    OneShot = 0,
    Kinematic = 1,
    Resolved = 2,
    Clean = 3,
    Authoritative = 4,
    Occluded = 5,
    Late = 6,
    Reliable = 7,
    Ready = 32,
    Awake = 18,
    Pending = 40,
    Dirty = 11,
    Streaming = 12,
    Sleeping = 13,
    Evicted = 14,
    Unreliable = 60,
    Faded = 33,
    Sensor = 17,
    Predicted = 19,
    Static = 20,
    Retired = 21,
    None = 84,
    Duplicate = 44,
    Visible = 23,
    Dynamic = 48,
    Shared = 25,
    Draining = 52,
    Culled = 27,
    Staged = 28,
    Queued = 29,
    Muted = 61
};
inline const char* toString(CursorKindSparse v) {
    switch (v) {
        case CursorKindSparse::OneShot: return "OneShot";
        case CursorKindSparse::Kinematic: return "Kinematic";
        case CursorKindSparse::Resolved: return "Resolved";
        case CursorKindSparse::Clean: return "Clean";
        case CursorKindSparse::Authoritative: return "Authoritative";
        case CursorKindSparse::Occluded: return "Occluded";
        case CursorKindSparse::Late: return "Late";
        case CursorKindSparse::Reliable: return "Reliable";
        case CursorKindSparse::Ready: return "Ready";
        case CursorKindSparse::Awake: return "Awake";
        case CursorKindSparse::Pending: return "Pending";
        case CursorKindSparse::Dirty: return "Dirty";
        case CursorKindSparse::Streaming: return "Streaming";
        case CursorKindSparse::Sleeping: return "Sleeping";
        case CursorKindSparse::Evicted: return "Evicted";
        case CursorKindSparse::Unreliable: return "Unreliable";
        case CursorKindSparse::Faded: return "Faded";
        case CursorKindSparse::Sensor: return "Sensor";
        case CursorKindSparse::Predicted: return "Predicted";
        case CursorKindSparse::Static: return "Static";
        case CursorKindSparse::Retired: return "Retired";
        case CursorKindSparse::None: return "None";
        case CursorKindSparse::Duplicate: return "Duplicate";
        case CursorKindSparse::Visible: return "Visible";
        case CursorKindSparse::Dynamic: return "Dynamic";
        case CursorKindSparse::Shared: return "Shared";
        case CursorKindSparse::Draining: return "Draining";
        case CursorKindSparse::Culled: return "Culled";
        case CursorKindSparse::Staged: return "Staged";
        case CursorKindSparse::Queued: return "Queued";
        case CursorKindSparse::Muted: return "Muted";
    }
    return "?";
}

// SpanVec: 3-component vector helpers.
struct SpanVec { float x, y, z; };
inline SpanVec operator+(SpanVec a, SpanVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline SpanVec operator-(SpanVec a, SpanVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline SpanVec operator*(SpanVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(SpanVec a, SpanVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline SpanVec cross(SpanVec a, SpanVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(SpanVec a) { return std::sqrt(dot(a, a)); }
inline SpanVec normalize(SpanVec a) { const float l = length(a); return l > 1e-6f ? a * (1.0f / l) : SpanVec{0, 0, 0}; }
inline SpanVec lerp(SpanVec a, SpanVec b, float t) { return a + (b - a) * t; }

enum class ChunkState : uint16_t {
    Clean = 0,
    Visible = 2,
    None = 8,
    Unique = 3,
    Ducked = 9,
    Authoritative = 20,
    Lost = 24,
    Muted = 7,
    Duplicate = 32,
    Open = 10,
    Shared = 21,
    Corrected = 11,
    Occluded = 12,
    Resident = 13,
    Staged = 14,
    Static = 30,
    Dynamic = 33,
    Faded = 34,
    Resolved = 18,
    Late = 19,
    Ready = 80,
    Kinematic = 22,
    Looping = 44,
    Sequenced = 46,
    Streaming = 25,
    Evicted = 50,
    Idle = 104,
    Draining = 54,
    Unreliable = 28,
    Acked = 29,
    Sleeping = 31
};
inline const char* toString(ChunkState v) {
    switch (v) {
        case ChunkState::Clean: return "Clean";
        case ChunkState::Visible: return "Visible";
        case ChunkState::None: return "None";
        case ChunkState::Unique: return "Unique";
        case ChunkState::Ducked: return "Ducked";
        case ChunkState::Authoritative: return "Authoritative";
        case ChunkState::Lost: return "Lost";
        case ChunkState::Muted: return "Muted";
        case ChunkState::Duplicate: return "Duplicate";
        case ChunkState::Open: return "Open";
        case ChunkState::Shared: return "Shared";
        case ChunkState::Corrected: return "Corrected";
        case ChunkState::Occluded: return "Occluded";
        case ChunkState::Resident: return "Resident";
        case ChunkState::Staged: return "Staged";
        case ChunkState::Static: return "Static";
        case ChunkState::Dynamic: return "Dynamic";
        case ChunkState::Faded: return "Faded";
        case ChunkState::Resolved: return "Resolved";
        case ChunkState::Late: return "Late";
        case ChunkState::Ready: return "Ready";
        case ChunkState::Kinematic: return "Kinematic";
        case ChunkState::Looping: return "Looping";
        case ChunkState::Sequenced: return "Sequenced";
        case ChunkState::Streaming: return "Streaming";
        case ChunkState::Evicted: return "Evicted";
        case ChunkState::Idle: return "Idle";
        case ChunkState::Draining: return "Draining";
        case ChunkState::Unreliable: return "Unreliable";
        case ChunkState::Acked: return "Acked";
        case ChunkState::Sleeping: return "Sleeping";
    }
    return "?";
}

} // namespace ath::render
