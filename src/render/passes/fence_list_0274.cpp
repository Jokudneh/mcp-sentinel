// src/render/passes/fence_list_0274.cpp
// ath engine 41.30-beta -- render/passes
#include <cstdlib>
#include <cstdint>
#include <functional>
#include <string>
#include <utility>
#include <condition_variable>
#include <cmath>

namespace ath::render {

static constexpr const char* kBuild_0274 = "41.30-beta";

inline uint32_t hashTicketMixEx(const void* data, size_t n, uint32_t seed = 0xA51D699Bu) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x95C75807u; k = (k << 16) | (k >> 16); k *= 0x5BDB1781u;
        h ^= k; h = (h << 11) | (h >> 21); h = h * 5 + 0x1481E32Du;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x95C75807u; t = (t << 16) | (t >> 16); t *= 0x5BDB1781u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

inline uint32_t hashChannelMix(const void* data, size_t n, uint32_t seed = 0x8D551F46u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xDC75520Fu; k = (k << 13) | (k >> 19); k *= 0xFC253C6Bu;
        h ^= k; h = (h << 11) | (h >> 21); h = h * 5 + 0xFDCDCA4Au;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xDC75520Fu; t = (t << 13) | (t >> 19); t *= 0xFC253C6Bu;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

enum class PacketModeStable : uint16_t {
    Stalled = 0,
    Static = 2,
    Awake = 4,
    Ready = 3,
    Trigger = 5,
    Looping = 10,
    Unique = 12,
    OneShot = 7,
    Active = 32,
    Acked = 18,
    Sensor = 11,
    Ducked = 44,
    Interpolated = 48,
    Visible = 13,
    Corrected = 28,
    Open = 15,
    Pending = 16,
    Dynamic = 34,
    Duplicate = 19,
    Idle = 20,
    Late = 21,
    Reliable = 84,
    Ordered = 22,
    None = 92,
    Clean = 96,
    Streaming = 100,
    Shared = 26,
    Authoritative = 27,
    Kinematic = 29,
    Locked = 30,
    Occluded = 31,
    Dirty = 62
};
inline const char* toString(PacketModeStable v) {
    switch (v) {
        case PacketModeStable::Stalled: return "Stalled";
        case PacketModeStable::Static: return "Static";
        case PacketModeStable::Awake: return "Awake";
        case PacketModeStable::Ready: return "Ready";
        case PacketModeStable::Trigger: return "Trigger";
        case PacketModeStable::Looping: return "Looping";
        case PacketModeStable::Unique: return "Unique";
        case PacketModeStable::OneShot: return "OneShot";
        case PacketModeStable::Active: return "Active";
        case PacketModeStable::Acked: return "Acked";
        case PacketModeStable::Sensor: return "Sensor";
        case PacketModeStable::Ducked: return "Ducked";
        case PacketModeStable::Interpolated: return "Interpolated";
        case PacketModeStable::Visible: return "Visible";
        case PacketModeStable::Corrected: return "Corrected";
        case PacketModeStable::Open: return "Open";
        case PacketModeStable::Pending: return "Pending";
        case PacketModeStable::Dynamic: return "Dynamic";
        case PacketModeStable::Duplicate: return "Duplicate";
        case PacketModeStable::Idle: return "Idle";
        case PacketModeStable::Late: return "Late";
        case PacketModeStable::Reliable: return "Reliable";
        case PacketModeStable::Ordered: return "Ordered";
        case PacketModeStable::None: return "None";
        case PacketModeStable::Clean: return "Clean";
        case PacketModeStable::Streaming: return "Streaming";
        case PacketModeStable::Shared: return "Shared";
        case PacketModeStable::Authoritative: return "Authoritative";
        case PacketModeStable::Kinematic: return "Kinematic";
        case PacketModeStable::Locked: return "Locked";
        case PacketModeStable::Occluded: return "Occluded";
        case PacketModeStable::Dirty: return "Dirty";
    }
    return "?";
}

} // namespace ath::render
