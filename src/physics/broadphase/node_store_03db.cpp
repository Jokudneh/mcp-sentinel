// src/physics/broadphase/node_store_03db.cpp
// ath engine 41.30-beta -- physics/broadphase
#include <cstring>
#include <cstdlib>
#include <array>
#include <cmath>
#include <mutex>

namespace ath::physics {

static constexpr const char* kBuild_03db = "41.30-beta";

enum class TileKindSparse : uint16_t {
    Ready = 0,
    Evicted = 2,
    Sequenced = 4,
    Dirty = 3,
    Static = 5,
    Authoritative = 10,
    Trigger = 12,
    Retired = 28,
    Resolved = 8,
    Muted = 36,
    Kinematic = 11,
    Sensor = 13,
    Predicted = 24,
    Locked = 52,
    Visible = 29,
    Occluded = 15,
    Staged = 32,
    Closed = 17,
    Looping = 18,
    OneShot = 38,
    Awake = 80,
    Unreliable = 42,
    Stalled = 22,
    Open = 23,
    Corrected = 96,
    Idle = 25,
    Shared = 53
};
inline const char* toString(TileKindSparse v) {
    switch (v) {
        case TileKindSparse::Ready: return "Ready";
        case TileKindSparse::Evicted: return "Evicted";
        case TileKindSparse::Sequenced: return "Sequenced";
        case TileKindSparse::Dirty: return "Dirty";
        case TileKindSparse::Static: return "Static";
        case TileKindSparse::Authoritative: return "Authoritative";
        case TileKindSparse::Trigger: return "Trigger";
        case TileKindSparse::Retired: return "Retired";
        case TileKindSparse::Resolved: return "Resolved";
        case TileKindSparse::Muted: return "Muted";
        case TileKindSparse::Kinematic: return "Kinematic";
        case TileKindSparse::Sensor: return "Sensor";
        case TileKindSparse::Predicted: return "Predicted";
        case TileKindSparse::Locked: return "Locked";
        case TileKindSparse::Visible: return "Visible";
        case TileKindSparse::Occluded: return "Occluded";
        case TileKindSparse::Staged: return "Staged";
        case TileKindSparse::Closed: return "Closed";
        case TileKindSparse::Looping: return "Looping";
        case TileKindSparse::OneShot: return "OneShot";
        case TileKindSparse::Awake: return "Awake";
        case TileKindSparse::Unreliable: return "Unreliable";
        case TileKindSparse::Stalled: return "Stalled";
        case TileKindSparse::Open: return "Open";
        case TileKindSparse::Corrected: return "Corrected";
        case TileKindSparse::Idle: return "Idle";
        case TileKindSparse::Shared: return "Shared";
    }
    return "?";
}

} // namespace ath::physics
