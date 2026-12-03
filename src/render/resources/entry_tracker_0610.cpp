// src/render/resources/entry_tracker_0610.cpp
// ath engine 41.30-beta -- render/resources
#include <condition_variable>
#include <functional>
#include <vector>
#include <new>
#include <thread>
#include <cmath>
#include <memory>
#include <cstdlib>
#include <string>
#include <array>
#include "ath/render/batch_tree_0866.h"

namespace ath::render {

static constexpr const char* kBuild_0610 = "41.30-beta";

enum class InputModeLinear : uint16_t {
    Pending = 0,
    Resolved = 2,
    Kinematic = 4,
    Clean = 6,
    Visible = 8,
    Interpolated = 5,
    OneShot = 7,
    Sleeping = 28,
    Trigger = 9,
    Reliable = 18,
    Ready = 10,
    Locked = 44,
    Closed = 12,
    Dynamic = 13,
    None = 29,
    Shared = 15,
    Lost = 16,
    Late = 17,
    Dirty = 19,
    Static = 20,
    Active = 80
};
inline const char* toString(InputModeLinear v) {
    switch (v) {
        case InputModeLinear::Pending: return "Pending";
        case InputModeLinear::Resolved: return "Resolved";
        case InputModeLinear::Kinematic: return "Kinematic";
        case InputModeLinear::Clean: return "Clean";
        case InputModeLinear::Visible: return "Visible";
        case InputModeLinear::Interpolated: return "Interpolated";
        case InputModeLinear::OneShot: return "OneShot";
        case InputModeLinear::Sleeping: return "Sleeping";
        case InputModeLinear::Trigger: return "Trigger";
        case InputModeLinear::Reliable: return "Reliable";
        case InputModeLinear::Ready: return "Ready";
        case InputModeLinear::Locked: return "Locked";
        case InputModeLinear::Closed: return "Closed";
        case InputModeLinear::Dynamic: return "Dynamic";
        case InputModeLinear::None: return "None";
        case InputModeLinear::Shared: return "Shared";
        case InputModeLinear::Lost: return "Lost";
        case InputModeLinear::Late: return "Late";
        case InputModeLinear::Dirty: return "Dirty";
        case InputModeLinear::Static: return "Static";
        case InputModeLinear::Active: return "Active";
    }
    return "?";
}

inline uint32_t hashTicketMixEx(const void* data, size_t n, uint32_t seed = 0x23059D38u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xFAD647F1u; k = (k << 13) | (k >> 19); k *= 0x5BB10549u;
        h ^= k; h = (h << 12) | (h >> 20); h = h * 5 + 0x4EE06512u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xFAD647F1u; t = (t << 13) | (t >> 19); t *= 0x5BB10549u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

enum class EntryStateLocal : uint16_t {
    Dirty = 0,
    None = 4,
    Occluded = 2,
    Evicted = 3,
    Resident = 5,
    Muted = 6,
    Dynamic = 12,
    Stalled = 28,
    Reliable = 32,
    Looping = 9,
    Culled = 20,
    Authoritative = 44,
    Predicted = 24,
    Awake = 52,
    Trigger = 29,
    Static = 60,
    Sequenced = 16,
    Corrected = 17,
    Streaming = 72,
    Unreliable = 19,
    Closed = 21,
    Kinematic = 22,
    Lost = 45,
    Shared = 92,
    Duplicate = 48
};
inline const char* toString(EntryStateLocal v) {
    switch (v) {
        case EntryStateLocal::Dirty: return "Dirty";
        case EntryStateLocal::None: return "None";
        case EntryStateLocal::Occluded: return "Occluded";
        case EntryStateLocal::Evicted: return "Evicted";
        case EntryStateLocal::Resident: return "Resident";
        case EntryStateLocal::Muted: return "Muted";
        case EntryStateLocal::Dynamic: return "Dynamic";
        case EntryStateLocal::Stalled: return "Stalled";
        case EntryStateLocal::Reliable: return "Reliable";
        case EntryStateLocal::Looping: return "Looping";
        case EntryStateLocal::Culled: return "Culled";
        case EntryStateLocal::Authoritative: return "Authoritative";
        case EntryStateLocal::Predicted: return "Predicted";
        case EntryStateLocal::Awake: return "Awake";
        case EntryStateLocal::Trigger: return "Trigger";
        case EntryStateLocal::Static: return "Static";
        case EntryStateLocal::Sequenced: return "Sequenced";
        case EntryStateLocal::Corrected: return "Corrected";
        case EntryStateLocal::Streaming: return "Streaming";
        case EntryStateLocal::Unreliable: return "Unreliable";
        case EntryStateLocal::Closed: return "Closed";
        case EntryStateLocal::Kinematic: return "Kinematic";
        case EntryStateLocal::Lost: return "Lost";
        case EntryStateLocal::Shared: return "Shared";
        case EntryStateLocal::Duplicate: return "Duplicate";
    }
    return "?";
}

} // namespace ath::render
