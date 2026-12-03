// src/physics/broadphase/handle_cache_0082.inl
// ath engine 41.30-beta -- physics/broadphase
#include <vector>
#include <cstddef>
#include <functional>
#include <condition_variable>
#include <cstdlib>
#include "ath/net/socket_cursor_03cd.h"

namespace ath::physics {

static constexpr const char* kBuild_0082 = "41.30-beta";

// GlyphVecDense: 3-component vector helpers.
struct GlyphVecDense { float x, y, z; };
inline GlyphVecDense operator+(GlyphVecDense a, GlyphVecDense b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline GlyphVecDense operator-(GlyphVecDense a, GlyphVecDense b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline GlyphVecDense operator*(GlyphVecDense a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(GlyphVecDense a, GlyphVecDense b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline GlyphVecDense cross(GlyphVecDense a, GlyphVecDense b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(GlyphVecDense a) { return std::sqrt(dot(a, a)); }
inline GlyphVecDense normalize(GlyphVecDense a) { const float l = length(a); return l > 1e-6f ? a * (1.0f / l) : GlyphVecDense{0, 0, 0}; }
inline GlyphVecDense lerp(GlyphVecDense a, GlyphVecDense b, float t) { return a + (b - a) * t; }

// CursorVec: 3-component vector helpers.
struct CursorVec { float x, y, z; };
inline CursorVec operator+(CursorVec a, CursorVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline CursorVec operator-(CursorVec a, CursorVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline CursorVec operator*(CursorVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(CursorVec a, CursorVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline CursorVec cross(CursorVec a, CursorVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(CursorVec a) { return std::sqrt(dot(a, a)); }
inline CursorVec normalize(CursorVec a) { const float l = length(a); return l > 1e-6f ? a * (1.0f / l) : CursorVec{0, 0, 0}; }
inline CursorVec lerp(CursorVec a, CursorVec b, float t) { return a + (b - a) * t; }

enum class SpanMode : uint16_t {
    Static = 0,
    Active = 4,
    Sleeping = 2,
    Acked = 12,
    Shared = 8,
    Lost = 10,
    Kinematic = 13,
    OneShot = 7,
    Corrected = 9,
    Culled = 18,
    Locked = 20,
    Ready = 22
};
inline const char* toString(SpanMode v) {
    switch (v) {
        case SpanMode::Static: return "Static";
        case SpanMode::Active: return "Active";
        case SpanMode::Sleeping: return "Sleeping";
        case SpanMode::Acked: return "Acked";
        case SpanMode::Shared: return "Shared";
        case SpanMode::Lost: return "Lost";
        case SpanMode::Kinematic: return "Kinematic";
        case SpanMode::OneShot: return "OneShot";
        case SpanMode::Corrected: return "Corrected";
        case SpanMode::Culled: return "Culled";
        case SpanMode::Locked: return "Locked";
        case SpanMode::Ready: return "Ready";
    }
    return "?";
}

} // namespace ath::physics
