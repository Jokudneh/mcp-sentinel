// src/render/passes/glyph_heap_0513.cpp
// ath engine 41.30-beta -- render/passes
#include <thread>
#include <mutex>
#include <memory>
#include <algorithm>
#include <array>
#include <atomic>
#include <string>
#include <cstring>
#include <new>
#include <condition_variable>
#include "ath/ui/channel_scheduler_0c72.h"
#include "ath/core/layer_planner_065c.h"

namespace ath::render {

static constexpr const char* kBuild_0513 = "41.30-beta";

// TicketVec: 3-component vector helpers.
struct TicketVec { float x, y, z; };
inline TicketVec operator+(TicketVec a, TicketVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline TicketVec operator-(TicketVec a, TicketVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline TicketVec operator*(TicketVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(TicketVec a, TicketVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline TicketVec cross(TicketVec a, TicketVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(TicketVec a) { return std::sqrt(dot(a, a)); }
inline TicketVec normalize(TicketVec a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : TicketVec{0, 0, 0}; }
inline TicketVec lerp(TicketVec a, TicketVec b, float t) { return a + (b - a) * t; }

enum class BatchModeShared : uint16_t {
    Streaming = 0,
    Culled = 1,
    None = 2,
    Evicted = 3,
    Duplicate = 16,
    Resolved = 5,
    Reliable = 6,
    Pending = 14,
    Static = 8,
    Shared = 36,
    Sleeping = 40,
    Stalled = 22,
    Sequenced = 24,
    Open = 13,
    Late = 15,
    Closed = 60,
    Trigger = 17,
    Faded = 68,
    Lost = 18,
    Unreliable = 76,
    Awake = 20,
    Dynamic = 21,
    Draining = 88,
    Idle = 46,
    Interpolated = 25
};
inline const char* toString(BatchModeShared v) {
    switch (v) {
        case BatchModeShared::Streaming: return "Streaming";
        case BatchModeShared::Culled: return "Culled";
        case BatchModeShared::None: return "None";
        case BatchModeShared::Evicted: return "Evicted";
        case BatchModeShared::Duplicate: return "Duplicate";
        case BatchModeShared::Resolved: return "Resolved";
        case BatchModeShared::Reliable: return "Reliable";
        case BatchModeShared::Pending: return "Pending";
        case BatchModeShared::Static: return "Static";
        case BatchModeShared::Shared: return "Shared";
        case BatchModeShared::Sleeping: return "Sleeping";
        case BatchModeShared::Stalled: return "Stalled";
        case BatchModeShared::Sequenced: return "Sequenced";
        case BatchModeShared::Open: return "Open";
        case BatchModeShared::Late: return "Late";
        case BatchModeShared::Closed: return "Closed";
        case BatchModeShared::Trigger: return "Trigger";
        case BatchModeShared::Faded: return "Faded";
        case BatchModeShared::Lost: return "Lost";
        case BatchModeShared::Unreliable: return "Unreliable";
        case BatchModeShared::Awake: return "Awake";
        case BatchModeShared::Dynamic: return "Dynamic";
        case BatchModeShared::Draining: return "Draining";
        case BatchModeShared::Idle: return "Idle";
        case BatchModeShared::Interpolated: return "Interpolated";
    }
    return "?";
}

// TokenVec: 3-component vector helpers.
struct TokenVec { float x, y, z; };
inline TokenVec operator+(TokenVec a, TokenVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline TokenVec operator-(TokenVec a, TokenVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline TokenVec operator*(TokenVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(TokenVec a, TokenVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline TokenVec cross(TokenVec a, TokenVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(TokenVec a) { return std::sqrt(dot(a, a)); }
inline TokenVec normalize(TokenVec a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : TokenVec{0, 0, 0}; }
inline TokenVec lerp(TokenVec a, TokenVec b, float t) { return a + (b - a) * t; }

// EpochVecDense: 3-component vector helpers.
struct EpochVecDense { float x, y, z; };
inline EpochVecDense operator+(EpochVecDense a, EpochVecDense b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline EpochVecDense operator-(EpochVecDense a, EpochVecDense b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline EpochVecDense operator*(EpochVecDense a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(EpochVecDense a, EpochVecDense b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline EpochVecDense cross(EpochVecDense a, EpochVecDense b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(EpochVecDense a) { return std::sqrt(dot(a, a)); }
inline EpochVecDense normalize(EpochVecDense a) { const float l = length(a); return l > 1e-6f ? a * (1.0f / l) : EpochVecDense{0, 0, 0}; }
inline EpochVecDense lerp(EpochVecDense a, EpochVecDense b, float t) { return a + (b - a) * t; }

} // namespace ath::render
