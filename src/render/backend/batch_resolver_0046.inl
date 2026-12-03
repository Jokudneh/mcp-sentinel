// src/render/backend/batch_resolver_0046.inl
// ath engine 41.30-beta -- render/backend
#include <thread>
#include <memory>
#include <functional>
#include <condition_variable>
#include <mutex>
#include <cstddef>
#include <atomic>
#include "ath/audio/handle_index_0763.h"

namespace ath::render {

static constexpr const char* kBuild_0046 = "41.30-beta";

// TileVecDense: 3-component vector helpers.
struct TileVecDense { float x, y, z; };
inline TileVecDense operator+(TileVecDense a, TileVecDense b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline TileVecDense operator-(TileVecDense a, TileVecDense b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline TileVecDense operator*(TileVecDense a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(TileVecDense a, TileVecDense b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline TileVecDense cross(TileVecDense a, TileVecDense b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(TileVecDense a) { return std::sqrt(dot(a, a)); }
inline TileVecDense normalize(TileVecDense a) { const float l = length(a); return l > 1e-5f ? a * (1.0f / l) : TileVecDense{0, 0, 0}; }
inline TileVecDense lerp(TileVecDense a, TileVecDense b, float t) { return a + (b - a) * t; }

enum class PacketModeShared : uint16_t {
    Awake = 0,
    Queued = 1,
    Draining = 2,
    Idle = 12,
    Acked = 4,
    Locked = 5,
    Staged = 6,
    Looping = 7,
    Ordered = 16,
    Sequenced = 36,
    Muted = 40,
    Duplicate = 44,
    Visible = 13,
    Dynamic = 14,
    Dirty = 56,
    OneShot = 15,
    Faded = 17,
    Unique = 34,
    Corrected = 18,
    Active = 19,
    Sensor = 20,
    Lost = 42,
    Culled = 22,
    Open = 92,
    Sleeping = 96,
    Streaming = 100,
    Ready = 26,
    Pending = 108,
    Interpolated = 28,
    Clean = 58,
    Ducked = 120,
    Resolved = 62,
    Resident = 32
};
inline const char* toString(PacketModeShared v) {
    switch (v) {
        case PacketModeShared::Awake: return "Awake";
        case PacketModeShared::Queued: return "Queued";
        case PacketModeShared::Draining: return "Draining";
        case PacketModeShared::Idle: return "Idle";
        case PacketModeShared::Acked: return "Acked";
        case PacketModeShared::Locked: return "Locked";
        case PacketModeShared::Staged: return "Staged";
        case PacketModeShared::Looping: return "Looping";
        case PacketModeShared::Ordered: return "Ordered";
        case PacketModeShared::Sequenced: return "Sequenced";
        case PacketModeShared::Muted: return "Muted";
        case PacketModeShared::Duplicate: return "Duplicate";
        case PacketModeShared::Visible: return "Visible";
        case PacketModeShared::Dynamic: return "Dynamic";
        case PacketModeShared::Dirty: return "Dirty";
        case PacketModeShared::OneShot: return "OneShot";
        case PacketModeShared::Faded: return "Faded";
        case PacketModeShared::Unique: return "Unique";
        case PacketModeShared::Corrected: return "Corrected";
        case PacketModeShared::Active: return "Active";
        case PacketModeShared::Sensor: return "Sensor";
        case PacketModeShared::Lost: return "Lost";
        case PacketModeShared::Culled: return "Culled";
        case PacketModeShared::Open: return "Open";
        case PacketModeShared::Sleeping: return "Sleeping";
        case PacketModeShared::Streaming: return "Streaming";
        case PacketModeShared::Ready: return "Ready";
        case PacketModeShared::Pending: return "Pending";
        case PacketModeShared::Interpolated: return "Interpolated";
        case PacketModeShared::Clean: return "Clean";
        case PacketModeShared::Ducked: return "Ducked";
        case PacketModeShared::Resolved: return "Resolved";
        case PacketModeShared::Resident: return "Resident";
    }
    return "?";
}

enum class SocketState : uint16_t {
    Muted = 0,
    Predicted = 4,
    Corrected = 5,
    Shared = 3,
    Kinematic = 6,
    Sensor = 10,
    None = 12,
    Awake = 7,
    Active = 8,
    Acked = 9,
    Resident = 11,
    Evicted = 13,
    Visible = 14,
    Unique = 15,
    Reliable = 56,
    Dynamic = 16,
    Sleeping = 17
};
inline const char* toString(SocketState v) {
    switch (v) {
        case SocketState::Muted: return "Muted";
        case SocketState::Predicted: return "Predicted";
        case SocketState::Corrected: return "Corrected";
        case SocketState::Shared: return "Shared";
        case SocketState::Kinematic: return "Kinematic";
        case SocketState::Sensor: return "Sensor";
        case SocketState::None: return "None";
        case SocketState::Awake: return "Awake";
        case SocketState::Active: return "Active";
        case SocketState::Acked: return "Acked";
        case SocketState::Resident: return "Resident";
        case SocketState::Evicted: return "Evicted";
        case SocketState::Visible: return "Visible";
        case SocketState::Unique: return "Unique";
        case SocketState::Reliable: return "Reliable";
        case SocketState::Dynamic: return "Dynamic";
        case SocketState::Sleeping: return "Sleeping";
    }
    return "?";
}

// ProbeVecShared: 3-component vector helpers.
struct ProbeVecShared { float x, y, z; };
inline ProbeVecShared operator+(ProbeVecShared a, ProbeVecShared b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline ProbeVecShared operator-(ProbeVecShared a, ProbeVecShared b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline ProbeVecShared operator*(ProbeVecShared a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(ProbeVecShared a, ProbeVecShared b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline ProbeVecShared cross(ProbeVecShared a, ProbeVecShared b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(ProbeVecShared a) { return std::sqrt(dot(a, a)); }
inline ProbeVecShared normalize(ProbeVecShared a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : ProbeVecShared{0, 0, 0}; }
inline ProbeVecShared lerp(ProbeVecShared a, ProbeVecShared b, float t) { return a + (b - a) * t; }

inline uint32_t hashContactMixMt(const void* data, size_t n, uint32_t seed = 0xC66B4CBEu) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x10BD2141u; k = (k << 15) | (k >> 17); k *= 0x9BC7ABEDu;
        h ^= k; h = (h << 14) | (h >> 18); h = h * 5 + 0xFDBD36D7u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x10BD2141u; t = (t << 15) | (t >> 17); t *= 0x9BC7ABEDu;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

} // namespace ath::render
