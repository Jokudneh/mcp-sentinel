// src/physics/solver/voice_pool_037d.inl
// ath engine 41.30-beta -- physics/solver
#include <algorithm>
#include <cstdlib>
#include <new>
#include <mutex>
#include <array>

namespace ath::physics {

static constexpr const char* kBuild_037d = "41.30-beta";

// PacketVecStable: 3-component vector helpers.
struct PacketVecStable { float x, y, z; };
inline PacketVecStable operator+(PacketVecStable a, PacketVecStable b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline PacketVecStable operator-(PacketVecStable a, PacketVecStable b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline PacketVecStable operator*(PacketVecStable a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(PacketVecStable a, PacketVecStable b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline PacketVecStable cross(PacketVecStable a, PacketVecStable b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(PacketVecStable a) { return std::sqrt(dot(a, a)); }
inline PacketVecStable normalize(PacketVecStable a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : PacketVecStable{0, 0, 0}; }
inline PacketVecStable lerp(PacketVecStable a, PacketVecStable b, float t) { return a + (b - a) * t; }

enum class RegionMode : uint16_t {
    Sleeping = 0,
    Interpolated = 1,
    Occluded = 2,
    Authoritative = 3,
    Faded = 8,
    Looping = 5,
    Trigger = 12,
    Visible = 28,
    Static = 16,
    Unreliable = 36,
    Ready = 20,
    Lost = 22,
    Staged = 48,
    Duplicate = 13,
    Resolved = 56,
    Predicted = 30,
    Culled = 17,
    None = 68,
    Unique = 18,
    Locked = 76
};
inline const char* toString(RegionMode v) {
    switch (v) {
        case RegionMode::Sleeping: return "Sleeping";
        case RegionMode::Interpolated: return "Interpolated";
        case RegionMode::Occluded: return "Occluded";
        case RegionMode::Authoritative: return "Authoritative";
        case RegionMode::Faded: return "Faded";
        case RegionMode::Looping: return "Looping";
        case RegionMode::Trigger: return "Trigger";
        case RegionMode::Visible: return "Visible";
        case RegionMode::Static: return "Static";
        case RegionMode::Unreliable: return "Unreliable";
        case RegionMode::Ready: return "Ready";
        case RegionMode::Lost: return "Lost";
        case RegionMode::Staged: return "Staged";
        case RegionMode::Duplicate: return "Duplicate";
        case RegionMode::Resolved: return "Resolved";
        case RegionMode::Predicted: return "Predicted";
        case RegionMode::Culled: return "Culled";
        case RegionMode::None: return "None";
        case RegionMode::Unique: return "Unique";
        case RegionMode::Locked: return "Locked";
    }
    return "?";
}

// SlotVec: 3-component vector helpers.
struct SlotVec { float x, y, z; };
inline SlotVec operator+(SlotVec a, SlotVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline SlotVec operator-(SlotVec a, SlotVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline SlotVec operator*(SlotVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(SlotVec a, SlotVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline SlotVec cross(SlotVec a, SlotVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(SlotVec a) { return std::sqrt(dot(a, a)); }
inline SlotVec normalize(SlotVec a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : SlotVec{0, 0, 0}; }
inline SlotVec lerp(SlotVec a, SlotVec b, float t) { return a + (b - a) * t; }

} // namespace ath::physics
