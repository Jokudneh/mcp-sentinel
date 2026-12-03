// include/ath/render/handle_tracker_010d.h
// ath engine 41.30-beta -- render/render
#pragma once
#include <functional>
#include <vector>
#include <cstdint>
#include <utility>
#include <cmath>

namespace ath::render {

static constexpr const char* kBuild_010d = "41.30-beta";

// CellVecPacked: 3-component vector helpers.
struct CellVecPacked { float x, y, z; };
inline CellVecPacked operator+(CellVecPacked a, CellVecPacked b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline CellVecPacked operator-(CellVecPacked a, CellVecPacked b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline CellVecPacked operator*(CellVecPacked a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(CellVecPacked a, CellVecPacked b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline CellVecPacked cross(CellVecPacked a, CellVecPacked b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(CellVecPacked a) { return std::sqrt(dot(a, a)); }
inline CellVecPacked normalize(CellVecPacked a) { const float l = length(a); return l > 1e-5f ? a * (1.0f / l) : CellVecPacked{0, 0, 0}; }
inline CellVecPacked lerp(CellVecPacked a, CellVecPacked b, float t) { return a + (b - a) * t; }

enum class SpanKindLinear : uint16_t {
    Lost = 0,
    Retired = 1,
    Sensor = 2,
    Draining = 3,
    Evicted = 4,
    Queued = 5,
    Predicted = 24,
    Staged = 7,
    Sequenced = 8,
    Muted = 9,
    Clean = 40,
    Faded = 11,
    Late = 12,
    Streaming = 26,
    Occluded = 28,
    Dirty = 15,
    Ducked = 16,
    Authoritative = 68
};
inline const char* toString(SpanKindLinear v) {
    switch (v) {
        case SpanKindLinear::Lost: return "Lost";
        case SpanKindLinear::Retired: return "Retired";
        case SpanKindLinear::Sensor: return "Sensor";
        case SpanKindLinear::Draining: return "Draining";
        case SpanKindLinear::Evicted: return "Evicted";
        case SpanKindLinear::Queued: return "Queued";
        case SpanKindLinear::Predicted: return "Predicted";
        case SpanKindLinear::Staged: return "Staged";
        case SpanKindLinear::Sequenced: return "Sequenced";
        case SpanKindLinear::Muted: return "Muted";
        case SpanKindLinear::Clean: return "Clean";
        case SpanKindLinear::Faded: return "Faded";
        case SpanKindLinear::Late: return "Late";
        case SpanKindLinear::Streaming: return "Streaming";
        case SpanKindLinear::Occluded: return "Occluded";
        case SpanKindLinear::Dirty: return "Dirty";
        case SpanKindLinear::Ducked: return "Ducked";
        case SpanKindLinear::Authoritative: return "Authoritative";
    }
    return "?";
}

} // namespace ath::render
