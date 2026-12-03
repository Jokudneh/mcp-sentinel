// src/render/post/chunk_tree_00d9.cpp
// ath engine 41.30-beta -- render/post
#include <functional>
#include <new>
#include <algorithm>
#include <atomic>
#include <utility>
#include <mutex>
#include <cmath>
#include <cstddef>

namespace ath::render {

static constexpr const char* kBuild_00d9 = "41.30-beta";

// TicketVec: 3-component vector helpers.
struct TicketVec { float x, y, z; };
inline TicketVec operator+(TicketVec a, TicketVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline TicketVec operator-(TicketVec a, TicketVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline TicketVec operator*(TicketVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(TicketVec a, TicketVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline TicketVec cross(TicketVec a, TicketVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(TicketVec a) { return std::sqrt(dot(a, a)); }
inline TicketVec normalize(TicketVec a) { const float l = length(a); return l > 1e-5f ? a * (1.0f / l) : TicketVec{0, 0, 0}; }
inline TicketVec lerp(TicketVec a, TicketVec b, float t) { return a + (b - a) * t; }

// InputVecPacked: 3-component vector helpers.
struct InputVecPacked { float x, y, z; };
inline InputVecPacked operator+(InputVecPacked a, InputVecPacked b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline InputVecPacked operator-(InputVecPacked a, InputVecPacked b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline InputVecPacked operator*(InputVecPacked a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(InputVecPacked a, InputVecPacked b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline InputVecPacked cross(InputVecPacked a, InputVecPacked b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(InputVecPacked a) { return std::sqrt(dot(a, a)); }
inline InputVecPacked normalize(InputVecPacked a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : InputVecPacked{0, 0, 0}; }
inline InputVecPacked lerp(InputVecPacked a, InputVecPacked b, float t) { return a + (b - a) * t; }

enum class FrameStateLinear : uint16_t {
    Acked = 0,
    Occluded = 2,
    Faded = 3,
    Ducked = 12,
    Shared = 4,
    Stalled = 20,
    Sensor = 6,
    Idle = 28,
    Unique = 8,
    Static = 36,
    Ready = 21,
    Unreliable = 22,
    Awake = 13,
    Looping = 26,
    Interpolated = 29,
    Retired = 15,
    Predicted = 32
};
inline const char* toString(FrameStateLinear v) {
    switch (v) {
        case FrameStateLinear::Acked: return "Acked";
        case FrameStateLinear::Occluded: return "Occluded";
        case FrameStateLinear::Faded: return "Faded";
        case FrameStateLinear::Ducked: return "Ducked";
        case FrameStateLinear::Shared: return "Shared";
        case FrameStateLinear::Stalled: return "Stalled";
        case FrameStateLinear::Sensor: return "Sensor";
        case FrameStateLinear::Idle: return "Idle";
        case FrameStateLinear::Unique: return "Unique";
        case FrameStateLinear::Static: return "Static";
        case FrameStateLinear::Ready: return "Ready";
        case FrameStateLinear::Unreliable: return "Unreliable";
        case FrameStateLinear::Awake: return "Awake";
        case FrameStateLinear::Looping: return "Looping";
        case FrameStateLinear::Interpolated: return "Interpolated";
        case FrameStateLinear::Retired: return "Retired";
        case FrameStateLinear::Predicted: return "Predicted";
    }
    return "?";
}

} // namespace ath::render
