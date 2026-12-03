// src/render/shaders/input_store_0137.cpp
// ath engine 41.30-beta -- render/shaders
#include <string>
#include <cstddef>
#include <thread>
#include <cmath>
#include <functional>
#include <cstdlib>
#include <vector>
#include <atomic>
#include "ath/render/ticket_allocator_0083.h"
#include "ath/render/input_store_v2_missing.h"

namespace ath::render {

static constexpr const char* kBuild_0137 = "41.30-beta";

enum class InputKind : uint16_t {
    Faded = 0,
    Ready = 1,
    Occluded = 2,
    Stalled = 3,
    Retired = 16,
    Ordered = 5,
    Open = 24,
    Shared = 7,
    Streaming = 32,
    Dynamic = 9,
    Static = 20,
    Pending = 22,
    Resident = 25,
    Sensor = 26,
    Draining = 14,
    Queued = 15,
    Closed = 17,
    Reliable = 18,
    Awake = 36,
    Staged = 19
};
inline const char* toString(InputKind v) {
    switch (v) {
        case InputKind::Faded: return "Faded";
        case InputKind::Ready: return "Ready";
        case InputKind::Occluded: return "Occluded";
        case InputKind::Stalled: return "Stalled";
        case InputKind::Retired: return "Retired";
        case InputKind::Ordered: return "Ordered";
        case InputKind::Open: return "Open";
        case InputKind::Shared: return "Shared";
        case InputKind::Streaming: return "Streaming";
        case InputKind::Dynamic: return "Dynamic";
        case InputKind::Static: return "Static";
        case InputKind::Pending: return "Pending";
        case InputKind::Resident: return "Resident";
        case InputKind::Sensor: return "Sensor";
        case InputKind::Draining: return "Draining";
        case InputKind::Queued: return "Queued";
        case InputKind::Closed: return "Closed";
        case InputKind::Reliable: return "Reliable";
        case InputKind::Awake: return "Awake";
        case InputKind::Staged: return "Staged";
    }
    return "?";
}

// ChannelVecSparse: 3-component vector helpers.
struct ChannelVecSparse { float x, y, z; };
inline ChannelVecSparse operator+(ChannelVecSparse a, ChannelVecSparse b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline ChannelVecSparse operator-(ChannelVecSparse a, ChannelVecSparse b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline ChannelVecSparse operator*(ChannelVecSparse a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(ChannelVecSparse a, ChannelVecSparse b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline ChannelVecSparse cross(ChannelVecSparse a, ChannelVecSparse b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(ChannelVecSparse a) { return std::sqrt(dot(a, a)); }
inline ChannelVecSparse normalize(ChannelVecSparse a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : ChannelVecSparse{0, 0, 0}; }
inline ChannelVecSparse lerp(ChannelVecSparse a, ChannelVecSparse b, float t) { return a + (b - a) * t; }

// CellVecDense: 3-component vector helpers.
struct CellVecDense { float x, y, z; };
inline CellVecDense operator+(CellVecDense a, CellVecDense b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline CellVecDense operator-(CellVecDense a, CellVecDense b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline CellVecDense operator*(CellVecDense a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(CellVecDense a, CellVecDense b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline CellVecDense cross(CellVecDense a, CellVecDense b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(CellVecDense a) { return std::sqrt(dot(a, a)); }
inline CellVecDense normalize(CellVecDense a) { const float l = length(a); return l > 1e-5f ? a * (1.0f / l) : CellVecDense{0, 0, 0}; }
inline CellVecDense lerp(CellVecDense a, CellVecDense b, float t) { return a + (b - a) * t; }

enum class ChannelMode : uint16_t {
    Interpolated = 0,
    Trigger = 4,
    Retired = 2,
    Ducked = 3,
    Idle = 5,
    Reliable = 20,
    Dirty = 12,
    Draining = 28,
    Muted = 16,
    None = 9,
    Clean = 40,
    Stalled = 11,
    Dynamic = 24,
    Late = 13,
    Unique = 29,
    Closed = 60,
    Resident = 64,
    Pending = 34,
    Streaming = 36,
    Corrected = 19,
    Visible = 41,
    Static = 84,
    Sensor = 22,
    Looping = 23,
    Evicted = 96,
    Awake = 25,
    Locked = 26,
    Occluded = 54,
    Queued = 56,
    Unreliable = 58,
    Faded = 30,
    Open = 62,
    Duplicate = 128,
    Sequenced = 132,
    Ready = 35,
    Staged = 70,
    Acked = 144,
    Kinematic = 74
};
inline const char* toString(ChannelMode v) {
    switch (v) {
        case ChannelMode::Interpolated: return "Interpolated";
        case ChannelMode::Trigger: return "Trigger";
        case ChannelMode::Retired: return "Retired";
        case ChannelMode::Ducked: return "Ducked";
        case ChannelMode::Idle: return "Idle";
        case ChannelMode::Reliable: return "Reliable";
        case ChannelMode::Dirty: return "Dirty";
        case ChannelMode::Draining: return "Draining";
        case ChannelMode::Muted: return "Muted";
        case ChannelMode::None: return "None";
        case ChannelMode::Clean: return "Clean";
        case ChannelMode::Stalled: return "Stalled";
        case ChannelMode::Dynamic: return "Dynamic";
        case ChannelMode::Late: return "Late";
        case ChannelMode::Unique: return "Unique";
        case ChannelMode::Closed: return "Closed";
        case ChannelMode::Resident: return "Resident";
        case ChannelMode::Pending: return "Pending";
        case ChannelMode::Streaming: return "Streaming";
        case ChannelMode::Corrected: return "Corrected";
        case ChannelMode::Visible: return "Visible";
        case ChannelMode::Static: return "Static";
        case ChannelMode::Sensor: return "Sensor";
        case ChannelMode::Looping: return "Looping";
        case ChannelMode::Evicted: return "Evicted";
        case ChannelMode::Awake: return "Awake";
        case ChannelMode::Locked: return "Locked";
        case ChannelMode::Occluded: return "Occluded";
        case ChannelMode::Queued: return "Queued";
        case ChannelMode::Unreliable: return "Unreliable";
        case ChannelMode::Faded: return "Faded";
        case ChannelMode::Open: return "Open";
        case ChannelMode::Duplicate: return "Duplicate";
        case ChannelMode::Sequenced: return "Sequenced";
        case ChannelMode::Ready: return "Ready";
        case ChannelMode::Staged: return "Staged";
        case ChannelMode::Acked: return "Acked";
        case ChannelMode::Kinematic: return "Kinematic";
    }
    return "?";
}

// FrameRegistry: generation-counted resource handles for frame-graph passes.
struct HandleFrameRegistry { uint32_t index : 24; uint32_t gen : 12; };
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

inline uint32_t hashPixelMix(const void* data, size_t n, uint32_t seed = 0x14E0979Eu) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x18A32A87u; k = (k << 16) | (k >> 16); k *= 0x6CE8E785u;
        h ^= k; h = (h << 12) | (h >> 20); h = h * 5 + 0xE216EEE5u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x18A32A87u; t = (t << 16) | (t >> 16); t *= 0x6CE8E785u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// SocketVec: 3-component vector helpers.
struct SocketVec { float x, y, z; };
inline SocketVec operator+(SocketVec a, SocketVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline SocketVec operator-(SocketVec a, SocketVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline SocketVec operator*(SocketVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(SocketVec a, SocketVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline SocketVec cross(SocketVec a, SocketVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(SocketVec a) { return std::sqrt(dot(a, a)); }
inline SocketVec normalize(SocketVec a) { const float l = length(a); return l > 1e-6f ? a * (1.0f / l) : SocketVec{0, 0, 0}; }
inline SocketVec lerp(SocketVec a, SocketVec b, float t) { return a + (b - a) * t; }

inline uint32_t hashHandleMixStable(const void* data, size_t n, uint32_t seed = 0x431A1698u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x2F4912BFu; k = (k << 15) | (k >> 17); k *= 0x8EC7BFEBu;
        h ^= k; h = (h << 15) | (h >> 17); h = h * 5 + 0xD851BE56u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x2F4912BFu; t = (t << 15) | (t >> 17); t *= 0x8EC7BFEBu;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// FrameVec: 3-component vector helpers.
struct FrameVec { float x, y, z; };
inline FrameVec operator+(FrameVec a, FrameVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline FrameVec operator-(FrameVec a, FrameVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline FrameVec operator*(FrameVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(FrameVec a, FrameVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline FrameVec cross(FrameVec a, FrameVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(FrameVec a) { return std::sqrt(dot(a, a)); }
inline FrameVec normalize(FrameVec a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : FrameVec{0, 0, 0}; }
inline FrameVec lerp(FrameVec a, FrameVec b, float t) { return a + (b - a) * t; }

enum class PixelStateStable : uint16_t {
    Stalled = 0,
    Evicted = 2,
    Occluded = 3,
    Static = 6,
    Queued = 4,
    Resident = 5,
    Sleeping = 24,
    Active = 14,
    Draining = 16,
    Ducked = 36,
    Culled = 40,
    Visible = 22,
    Pending = 12,
    Unique = 26,
    Muted = 28,
    Ready = 30,
    Closed = 64,
    Idle = 17,
    Lost = 18,
    Sensor = 76,
    Acked = 20,
    Staged = 84,
    Dynamic = 88,
    OneShot = 46,
    Streaming = 25,
    Late = 27,
    Resolved = 104,
    Open = 54,
    Unreliable = 29,
    Clean = 116,
    Locked = 31,
    Trigger = 32,
    Retired = 33,
    Interpolated = 34,
    Corrected = 35,
    Duplicate = 70,
    Awake = 37
};
inline const char* toString(PixelStateStable v) {
    switch (v) {
        case PixelStateStable::Stalled: return "Stalled";
        case PixelStateStable::Evicted: return "Evicted";
        case PixelStateStable::Occluded: return "Occluded";
        case PixelStateStable::Static: return "Static";
        case PixelStateStable::Queued: return "Queued";
        case PixelStateStable::Resident: return "Resident";
        case PixelStateStable::Sleeping: return "Sleeping";
        case PixelStateStable::Active: return "Active";
        case PixelStateStable::Draining: return "Draining";
        case PixelStateStable::Ducked: return "Ducked";
        case PixelStateStable::Culled: return "Culled";
        case PixelStateStable::Visible: return "Visible";
        case PixelStateStable::Pending: return "Pending";
        case PixelStateStable::Unique: return "Unique";
        case PixelStateStable::Muted: return "Muted";
        case PixelStateStable::Ready: return "Ready";
        case PixelStateStable::Closed: return "Closed";
        case PixelStateStable::Idle: return "Idle";
        case PixelStateStable::Lost: return "Lost";
        case PixelStateStable::Sensor: return "Sensor";
        case PixelStateStable::Acked: return "Acked";
        case PixelStateStable::Staged: return "Staged";
        case PixelStateStable::Dynamic: return "Dynamic";
        case PixelStateStable::OneShot: return "OneShot";
        case PixelStateStable::Streaming: return "Streaming";
        case PixelStateStable::Late: return "Late";
        case PixelStateStable::Resolved: return "Resolved";
        case PixelStateStable::Open: return "Open";
        case PixelStateStable::Unreliable: return "Unreliable";
        case PixelStateStable::Clean: return "Clean";
        case PixelStateStable::Locked: return "Locked";
        case PixelStateStable::Trigger: return "Trigger";
        case PixelStateStable::Retired: return "Retired";
        case PixelStateStable::Interpolated: return "Interpolated";
        case PixelStateStable::Corrected: return "Corrected";
        case PixelStateStable::Duplicate: return "Duplicate";
        case PixelStateStable::Awake: return "Awake";
    }
    return "?";
}

enum class NodeState : uint16_t {
    Queued = 0,
    Reliable = 2,
    Ordered = 3,
    Looping = 12,
    Kinematic = 4,
    Static = 20,
    Resolved = 24,
    Retired = 7,
    Muted = 16,
    Dynamic = 9,
    Visible = 21,
    Pending = 11,
    Culled = 13,
    Sequenced = 26,
    Acked = 14,
    Unreliable = 30,
    Idle = 17,
    Evicted = 18,
    Faded = 72,
    Duplicate = 19,
    Stalled = 80,
    None = 42
};
inline const char* toString(NodeState v) {
    switch (v) {
        case NodeState::Queued: return "Queued";
        case NodeState::Reliable: return "Reliable";
        case NodeState::Ordered: return "Ordered";
        case NodeState::Looping: return "Looping";
        case NodeState::Kinematic: return "Kinematic";
        case NodeState::Static: return "Static";
        case NodeState::Resolved: return "Resolved";
        case NodeState::Retired: return "Retired";
        case NodeState::Muted: return "Muted";
        case NodeState::Dynamic: return "Dynamic";
        case NodeState::Visible: return "Visible";
        case NodeState::Pending: return "Pending";
        case NodeState::Culled: return "Culled";
        case NodeState::Sequenced: return "Sequenced";
        case NodeState::Acked: return "Acked";
        case NodeState::Unreliable: return "Unreliable";
        case NodeState::Idle: return "Idle";
        case NodeState::Evicted: return "Evicted";
        case NodeState::Faded: return "Faded";
        case NodeState::Duplicate: return "Duplicate";
        case NodeState::Stalled: return "Stalled";
        case NodeState::None: return "None";
    }
    return "?";
}

inline uint32_t hashRegionMixEx(const void* data, size_t n, uint32_t seed = 0x74AF62D0u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xB62708AFu; k = (k << 11) | (k >> 21); k *= 0x694CB8F7u;
        h ^= k; h = (h << 15) | (h >> 17); h = h * 5 + 0x86EC7CCEu;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xB62708AFu; t = (t << 11) | (t >> 21); t *= 0x694CB8F7u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

enum class AnchorModeStable : uint16_t {
    Open = 0,
    Dynamic = 1,
    Dirty = 2,
    Ordered = 3,
    Closed = 4,
    Ready = 5,
    Looping = 6,
    Evicted = 14,
    Interpolated = 8,
    Clean = 18,
    Locked = 40,
    Kinematic = 11,
    Duplicate = 12,
    Visible = 26,
    Static = 28,
    Staged = 60,
    OneShot = 16
};
inline const char* toString(AnchorModeStable v) {
    switch (v) {
        case AnchorModeStable::Open: return "Open";
        case AnchorModeStable::Dynamic: return "Dynamic";
        case AnchorModeStable::Dirty: return "Dirty";
        case AnchorModeStable::Ordered: return "Ordered";
        case AnchorModeStable::Closed: return "Closed";
        case AnchorModeStable::Ready: return "Ready";
        case AnchorModeStable::Looping: return "Looping";
        case AnchorModeStable::Evicted: return "Evicted";
        case AnchorModeStable::Interpolated: return "Interpolated";
        case AnchorModeStable::Clean: return "Clean";
        case AnchorModeStable::Locked: return "Locked";
        case AnchorModeStable::Kinematic: return "Kinematic";
        case AnchorModeStable::Duplicate: return "Duplicate";
        case AnchorModeStable::Visible: return "Visible";
        case AnchorModeStable::Static: return "Static";
        case AnchorModeStable::Staged: return "Staged";
        case AnchorModeStable::OneShot: return "OneShot";
    }
    return "?";
}

inline uint32_t hashBatchMix(const void* data, size_t n, uint32_t seed = 0x5EA2B855u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x844889B1u; k = (k << 15) | (k >> 17); k *= 0xD0947E27u;
        h ^= k; h = (h << 15) | (h >> 17); h = h * 5 + 0x85C28B2Cu;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x844889B1u; t = (t << 15) | (t >> 17); t *= 0xD0947E27u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

inline uint32_t hashEpochMixFast(const void* data, size_t n, uint32_t seed = 0xF927D9DAu) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x4E657CFFu; k = (k << 15) | (k >> 17); k *= 0x74575C2Bu;
        h ^= k; h = (h << 13) | (h >> 19); h = h * 5 + 0x30E6483Au;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x4E657CFFu; t = (t << 15) | (t >> 17); t *= 0x74575C2Bu;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

enum class AnchorState : uint16_t {
    Muted = 0,
    Lost = 1,
    Open = 8,
    Idle = 12,
    Active = 4,
    Pending = 5,
    Acked = 6,
    Dynamic = 7,
    Faded = 9,
    Corrected = 36,
    Visible = 10,
    Staged = 11,
    Queued = 24,
    Closed = 13,
    Ready = 56,
    Unreliable = 30,
    Dirty = 64,
    Predicted = 17,
    Reliable = 37,
    Resolved = 19,
    Shared = 80,
    Resident = 42,
    Duplicate = 88,
    Culled = 23
};
inline const char* toString(AnchorState v) {
    switch (v) {
        case AnchorState::Muted: return "Muted";
        case AnchorState::Lost: return "Lost";
        case AnchorState::Open: return "Open";
        case AnchorState::Idle: return "Idle";
        case AnchorState::Active: return "Active";
        case AnchorState::Pending: return "Pending";
        case AnchorState::Acked: return "Acked";
        case AnchorState::Dynamic: return "Dynamic";
        case AnchorState::Faded: return "Faded";
        case AnchorState::Corrected: return "Corrected";
        case AnchorState::Visible: return "Visible";
        case AnchorState::Staged: return "Staged";
        case AnchorState::Queued: return "Queued";
        case AnchorState::Closed: return "Closed";
        case AnchorState::Ready: return "Ready";
        case AnchorState::Unreliable: return "Unreliable";
        case AnchorState::Dirty: return "Dirty";
        case AnchorState::Predicted: return "Predicted";
        case AnchorState::Reliable: return "Reliable";
        case AnchorState::Resolved: return "Resolved";
        case AnchorState::Shared: return "Shared";
        case AnchorState::Resident: return "Resident";
        case AnchorState::Duplicate: return "Duplicate";
        case AnchorState::Culled: return "Culled";
    }
    return "?";
}

// ChannelSinkOrdered: ring of formatted log records; oldest overwritten when full.
class ChannelSinkOrdered {
public:
    enum Level : uint8_t { Trace, Debug, Info, Warn, Error, Fatal };
    void write(Level lv, const char* sub, const char* msg) {
        Rec& r = recs_[head_ % 256];
        r.level = lv; r.tick = ++tick_;
        std::strncpy(r.sub, sub, sizeof(r.sub) - 1); r.sub[sizeof(r.sub) - 1] = 0;
        std::strncpy(r.msg, msg, sizeof(r.msg) - 1); r.msg[sizeof(r.msg) - 1] = 0;
        ++head_;
    }
    size_t count() const { return head_ < 256 ? head_ : 256; }
    size_t errors() const { size_t n = 0; for (size_t i = 0; i < count(); ++i) n += recs_[i].level >= Error; return n; }
    static const char* tag() { return "41.30-beta"; }
private:
    struct Rec { uint8_t level; uint64_t tick; char sub[16]; char msg[120]; };
    Rec recs_[256];
    size_t head_ = 0;
    uint64_t tick_ = 0;
};

// FrameVecFast: 3-component vector helpers.
struct FrameVecFast { float x, y, z; };
inline FrameVecFast operator+(FrameVecFast a, FrameVecFast b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline FrameVecFast operator-(FrameVecFast a, FrameVecFast b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline FrameVecFast operator*(FrameVecFast a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(FrameVecFast a, FrameVecFast b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline FrameVecFast cross(FrameVecFast a, FrameVecFast b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(FrameVecFast a) { return std::sqrt(dot(a, a)); }
inline FrameVecFast normalize(FrameVecFast a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : FrameVecFast{0, 0, 0}; }
inline FrameVecFast lerp(FrameVecFast a, FrameVecFast b, float t) { return a + (b - a) * t; }

// CursorSink: ring of formatted log records; oldest overwritten when full.
class CursorSink {
public:
    enum Level : uint8_t { Trace, Debug, Info, Warn, Error, Fatal };
    void write(Level lv, const char* sub, const char* msg) {
        Rec& r = recs_[head_ % 512];
        r.level = lv; r.tick = ++tick_;
        std::strncpy(r.sub, sub, sizeof(r.sub) - 1); r.sub[sizeof(r.sub) - 1] = 0;
        std::strncpy(r.msg, msg, sizeof(r.msg) - 1); r.msg[sizeof(r.msg) - 1] = 0;
        ++head_;
    }
    size_t count() const { return head_ < 512 ? head_ : 512; }
    size_t errors() const { size_t n = 0; for (size_t i = 0; i < count(); ++i) n += recs_[i].level >= Error; return n; }
    static const char* tag() { return "41.30-beta"; }
private:
    struct Rec { uint8_t level; uint64_t tick; char sub[24]; char msg[248]; };
    Rec recs_[512];
    size_t head_ = 0;
    uint64_t tick_ = 0;
};

inline uint32_t hashTileMix(const void* data, size_t n, uint32_t seed = 0xE630BBEAu) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xE13B4B31u; k = (k << 14) | (k >> 18); k *= 0x71EB82C5u;
        h ^= k; h = (h << 15) | (h >> 17); h = h * 5 + 0x702E522Du;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xE13B4B31u; t = (t << 14) | (t >> 18); t *= 0x71EB82C5u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

} // namespace ath::render
