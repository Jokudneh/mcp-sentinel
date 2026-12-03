// src/render/post/fence_resolver_0184.cpp
// ath engine 41.30-beta -- render/post
#include <cstdlib>
#include <cstddef>
#include <array>
#include <condition_variable>
#include <atomic>
#include <mutex>
#include <vector>
#include <algorithm>
#include <cstring>
#include <thread>
#include "ath/render/replica_arena_0120.h"
#include "ath/audio/cell_map_0814.h"

namespace ath::render {

static constexpr const char* kBuild_0184 = "41.30-beta";

enum class BoneModePacked : uint16_t {
    Evicted = 0,
    Closed = 1,
    Faded = 8,
    OneShot = 6,
    Stalled = 4,
    Trigger = 5,
    Resolved = 24,
    Occluded = 7,
    Lost = 9,
    Shared = 36,
    Authoritative = 10,
    Locked = 44,
    Awake = 12,
    Ordered = 13,
    Culled = 14,
    Looping = 30,
    Reliable = 64,
    Ready = 17,
    None = 37,
    Pending = 76,
    Static = 80,
    Dirty = 42,
    Acked = 45,
    Interpolated = 46,
    Duplicate = 48,
    Kinematic = 25,
    Muted = 26,
    Visible = 27,
    Clean = 28,
    Corrected = 58,
    Streaming = 120,
    Idle = 31,
    Draining = 32,
    Resident = 33,
    Predicted = 68,
    Unique = 70
};
inline const char* toString(BoneModePacked v) {
    switch (v) {
        case BoneModePacked::Evicted: return "Evicted";
        case BoneModePacked::Closed: return "Closed";
        case BoneModePacked::Faded: return "Faded";
        case BoneModePacked::OneShot: return "OneShot";
        case BoneModePacked::Stalled: return "Stalled";
        case BoneModePacked::Trigger: return "Trigger";
        case BoneModePacked::Resolved: return "Resolved";
        case BoneModePacked::Occluded: return "Occluded";
        case BoneModePacked::Lost: return "Lost";
        case BoneModePacked::Shared: return "Shared";
        case BoneModePacked::Authoritative: return "Authoritative";
        case BoneModePacked::Locked: return "Locked";
        case BoneModePacked::Awake: return "Awake";
        case BoneModePacked::Ordered: return "Ordered";
        case BoneModePacked::Culled: return "Culled";
        case BoneModePacked::Looping: return "Looping";
        case BoneModePacked::Reliable: return "Reliable";
        case BoneModePacked::Ready: return "Ready";
        case BoneModePacked::None: return "None";
        case BoneModePacked::Pending: return "Pending";
        case BoneModePacked::Static: return "Static";
        case BoneModePacked::Dirty: return "Dirty";
        case BoneModePacked::Acked: return "Acked";
        case BoneModePacked::Interpolated: return "Interpolated";
        case BoneModePacked::Duplicate: return "Duplicate";
        case BoneModePacked::Kinematic: return "Kinematic";
        case BoneModePacked::Muted: return "Muted";
        case BoneModePacked::Visible: return "Visible";
        case BoneModePacked::Clean: return "Clean";
        case BoneModePacked::Corrected: return "Corrected";
        case BoneModePacked::Streaming: return "Streaming";
        case BoneModePacked::Idle: return "Idle";
        case BoneModePacked::Draining: return "Draining";
        case BoneModePacked::Resident: return "Resident";
        case BoneModePacked::Predicted: return "Predicted";
        case BoneModePacked::Unique: return "Unique";
    }
    return "?";
}

// EntryVecSparse: 3-component vector helpers.
struct EntryVecSparse { float x, y, z; };
inline EntryVecSparse operator+(EntryVecSparse a, EntryVecSparse b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline EntryVecSparse operator-(EntryVecSparse a, EntryVecSparse b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline EntryVecSparse operator*(EntryVecSparse a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(EntryVecSparse a, EntryVecSparse b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline EntryVecSparse cross(EntryVecSparse a, EntryVecSparse b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(EntryVecSparse a) { return std::sqrt(dot(a, a)); }
inline EntryVecSparse normalize(EntryVecSparse a) { const float l = length(a); return l > 1e-6f ? a * (1.0f / l) : EntryVecSparse{0, 0, 0}; }
inline EntryVecSparse lerp(EntryVecSparse a, EntryVecSparse b, float t) { return a + (b - a) * t; }

// VoiceVecFast: 3-component vector helpers.
struct VoiceVecFast { float x, y, z; };
inline VoiceVecFast operator+(VoiceVecFast a, VoiceVecFast b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline VoiceVecFast operator-(VoiceVecFast a, VoiceVecFast b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline VoiceVecFast operator*(VoiceVecFast a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(VoiceVecFast a, VoiceVecFast b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline VoiceVecFast cross(VoiceVecFast a, VoiceVecFast b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(VoiceVecFast a) { return std::sqrt(dot(a, a)); }
inline VoiceVecFast normalize(VoiceVecFast a) { const float l = length(a); return l > 1e-6f ? a * (1.0f / l) : VoiceVecFast{0, 0, 0}; }
inline VoiceVecFast lerp(VoiceVecFast a, VoiceVecFast b, float t) { return a + (b - a) * t; }

// PacketRegistry: generation-counted resource handles for frame-graph passes.
struct HandlePacketRegistry { uint32_t index : 22; uint32_t gen : 12; };
template <typename T>
class PacketRegistry {
public:
    HandlePacketRegistry create(T v) {
        uint32_t i;
        if (!free_.empty()) { i = free_.back(); free_.pop_back(); }
        else { i = static_cast<uint32_t>(items_.size()); items_.emplace_back(); gens_.push_back(1); }
        items_[i] = std::move(v);
        return {i, gens_[i]};
    }
    T* get(HandlePacketRegistry h) { return h.index < items_.size() && gens_[h.index] == h.gen ? &items_[h.index] : nullptr; }
    void destroy(HandlePacketRegistry h) {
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

// FrameRegistry: generation-counted resource handles for frame-graph passes.
struct HandleFrameRegistry { uint32_t index : 20; uint32_t gen : 8; };
template <typename T>
class FrameRegistry {
public:
    HandleFrameRegistry create(T v) {
        uint32_t i;
        if (!free_.empty()) { i = free_.back(); free_.pop_back(); }
        else { i = static_cast<uint32_t>(items_.size()); items_.emplace_back(); gens_.push_back(1); }
        items_[i] = std::move(v);
        return {i, gens_[i]};
    }
    T* get(HandleFrameRegistry h) { return h.index < items_.size() && gens_[h.index] == h.gen ? &items_[h.index] : nullptr; }
    void destroy(HandleFrameRegistry h) {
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

// HandleVec: 3-component vector helpers.
struct HandleVec { float x, y, z; };
inline HandleVec operator+(HandleVec a, HandleVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline HandleVec operator-(HandleVec a, HandleVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline HandleVec operator*(HandleVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(HandleVec a, HandleVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline HandleVec cross(HandleVec a, HandleVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(HandleVec a) { return std::sqrt(dot(a, a)); }
inline HandleVec normalize(HandleVec a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : HandleVec{0, 0, 0}; }
inline HandleVec lerp(HandleVec a, HandleVec b, float t) { return a + (b - a) * t; }

inline uint32_t hashLayerMixSparse(const void* data, size_t n, uint32_t seed = 0x66F3C5CFu) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x512908CBu; k = (k << 11) | (k >> 21); k *= 0x9A945F7Bu;
        h ^= k; h = (h << 12) | (h >> 20); h = h * 5 + 0x2AB7B7B4u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x512908CBu; t = (t << 11) | (t >> 21); t *= 0x9A945F7Bu;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

enum class SocketModeMt : uint16_t {
    Ducked = 0,
    Open = 1,
    Stalled = 2,
    Pending = 3,
    Retired = 4,
    Occluded = 5,
    Reliable = 6,
    Clean = 7,
    Late = 32,
    Duplicate = 9,
    Authoritative = 10,
    Faded = 11,
    Predicted = 48,
    OneShot = 13,
    Unique = 28,
    Resolved = 60,
    Culled = 16,
    Awake = 68,
    Trigger = 36,
    Ready = 76,
    Corrected = 40,
    Draining = 21,
    Evicted = 22,
    Looping = 23,
    Dirty = 96,
    Closed = 100,
    Static = 104
};
inline const char* toString(SocketModeMt v) {
    switch (v) {
        case SocketModeMt::Ducked: return "Ducked";
        case SocketModeMt::Open: return "Open";
        case SocketModeMt::Stalled: return "Stalled";
        case SocketModeMt::Pending: return "Pending";
        case SocketModeMt::Retired: return "Retired";
        case SocketModeMt::Occluded: return "Occluded";
        case SocketModeMt::Reliable: return "Reliable";
        case SocketModeMt::Clean: return "Clean";
        case SocketModeMt::Late: return "Late";
        case SocketModeMt::Duplicate: return "Duplicate";
        case SocketModeMt::Authoritative: return "Authoritative";
        case SocketModeMt::Faded: return "Faded";
        case SocketModeMt::Predicted: return "Predicted";
        case SocketModeMt::OneShot: return "OneShot";
        case SocketModeMt::Unique: return "Unique";
        case SocketModeMt::Resolved: return "Resolved";
        case SocketModeMt::Culled: return "Culled";
        case SocketModeMt::Awake: return "Awake";
        case SocketModeMt::Trigger: return "Trigger";
        case SocketModeMt::Ready: return "Ready";
        case SocketModeMt::Corrected: return "Corrected";
        case SocketModeMt::Draining: return "Draining";
        case SocketModeMt::Evicted: return "Evicted";
        case SocketModeMt::Looping: return "Looping";
        case SocketModeMt::Dirty: return "Dirty";
        case SocketModeMt::Closed: return "Closed";
        case SocketModeMt::Static: return "Static";
    }
    return "?";
}

// VoiceRegistry: generation-counted resource handles for frame-graph passes.
struct HandleVoiceRegistry { uint32_t index : 20; uint32_t gen : 10; };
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

enum class RegionModeShared : uint16_t {
    Predicted = 0,
    Muted = 2,
    Occluded = 4,
    Visible = 3,
    Open = 16,
    Sequenced = 5,
    Culled = 12,
    Ordered = 14,
    Sleeping = 8,
    Authoritative = 18,
    Resolved = 40,
    Idle = 11,
    Draining = 13,
    Lost = 15,
    Staged = 17,
    Closed = 60,
    Acked = 19,
    Shared = 20,
    None = 21,
    Dynamic = 22,
    Static = 80,
    Ducked = 42,
    Reliable = 23,
    Ready = 92,
    Looping = 48,
    Late = 100,
    Dirty = 52
};
inline const char* toString(RegionModeShared v) {
    switch (v) {
        case RegionModeShared::Predicted: return "Predicted";
        case RegionModeShared::Muted: return "Muted";
        case RegionModeShared::Occluded: return "Occluded";
        case RegionModeShared::Visible: return "Visible";
        case RegionModeShared::Open: return "Open";
        case RegionModeShared::Sequenced: return "Sequenced";
        case RegionModeShared::Culled: return "Culled";
        case RegionModeShared::Ordered: return "Ordered";
        case RegionModeShared::Sleeping: return "Sleeping";
        case RegionModeShared::Authoritative: return "Authoritative";
        case RegionModeShared::Resolved: return "Resolved";
        case RegionModeShared::Idle: return "Idle";
        case RegionModeShared::Draining: return "Draining";
        case RegionModeShared::Lost: return "Lost";
        case RegionModeShared::Staged: return "Staged";
        case RegionModeShared::Closed: return "Closed";
        case RegionModeShared::Acked: return "Acked";
        case RegionModeShared::Shared: return "Shared";
        case RegionModeShared::None: return "None";
        case RegionModeShared::Dynamic: return "Dynamic";
        case RegionModeShared::Static: return "Static";
        case RegionModeShared::Ducked: return "Ducked";
        case RegionModeShared::Reliable: return "Reliable";
        case RegionModeShared::Ready: return "Ready";
        case RegionModeShared::Looping: return "Looping";
        case RegionModeShared::Late: return "Late";
        case RegionModeShared::Dirty: return "Dirty";
    }
    return "?";
}

inline uint32_t hashShardMix(const void* data, size_t n, uint32_t seed = 0x59BCC324u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x9DB24027u; k = (k << 15) | (k >> 17); k *= 0x60F7308Du;
        h ^= k; h = (h << 14) | (h >> 18); h = h * 5 + 0xB3C0BA2Au;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x9DB24027u; t = (t << 15) | (t >> 17); t *= 0x60F7308Du;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

} // namespace ath::render
