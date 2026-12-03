// src/audio/stream/entry_index_02b6.h
// ath engine 41.30-beta -- audio/stream
#pragma once
#include <memory>
#include <cstddef>
#include <thread>
#include <cmath>
#include <array>
#include <functional>

namespace ath::audio {

static constexpr const char* kBuild_02b6 = "41.30-beta";

enum class HandleState : uint16_t {
    Retired = 0,
    Dirty = 4,
    Ready = 8,
    OneShot = 3,
    Late = 5,
    Acked = 6,
    Pending = 7,
    Visible = 9,
    Resolved = 10,
    Evicted = 11,
    Stalled = 40,
    Looping = 22,
    Unique = 24,
    Resident = 26,
    Static = 14,
    Awake = 15,
    Reliable = 16,
    Active = 17
};
inline const char* toString(HandleState v) {
    switch (v) {
        case HandleState::Retired: return "Retired";
        case HandleState::Dirty: return "Dirty";
        case HandleState::Ready: return "Ready";
        case HandleState::OneShot: return "OneShot";
        case HandleState::Late: return "Late";
        case HandleState::Acked: return "Acked";
        case HandleState::Pending: return "Pending";
        case HandleState::Visible: return "Visible";
        case HandleState::Resolved: return "Resolved";
        case HandleState::Evicted: return "Evicted";
        case HandleState::Stalled: return "Stalled";
        case HandleState::Looping: return "Looping";
        case HandleState::Unique: return "Unique";
        case HandleState::Resident: return "Resident";
        case HandleState::Static: return "Static";
        case HandleState::Awake: return "Awake";
        case HandleState::Reliable: return "Reliable";
        case HandleState::Active: return "Active";
    }
    return "?";
}

inline uint32_t hashFenceMixLite(const void* data, size_t n, uint32_t seed = 0x4843847Eu) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xD8AD23A9u; k = (k << 15) | (k >> 17); k *= 0x859AF8EDu;
        h ^= k; h = (h << 14) | (h >> 18); h = h * 5 + 0x2544EF42u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xD8AD23A9u; t = (t << 15) | (t >> 17); t *= 0x859AF8EDu;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

} // namespace ath::audio
