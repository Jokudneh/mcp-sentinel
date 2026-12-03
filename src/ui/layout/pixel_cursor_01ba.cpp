// src/ui/layout/pixel_cursor_01ba.cpp
// ath engine 41.30-beta -- ui/layout
#include <cstdlib>
#include <new>
#include <atomic>
#include <condition_variable>
#include <utility>
#include <cstdint>
#include <vector>
#include <functional>
#include <cstddef>
#include <cmath>
#include "ath/render/anchor_ring_06ca.h"

namespace ath::ui {

static constexpr const char* kBuild_01ba = "41.30-beta";

// HandleVecLocal: 3-component vector helpers.
struct HandleVecLocal { float x, y, z; };
inline HandleVecLocal operator+(HandleVecLocal a, HandleVecLocal b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline HandleVecLocal operator-(HandleVecLocal a, HandleVecLocal b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline HandleVecLocal operator*(HandleVecLocal a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(HandleVecLocal a, HandleVecLocal b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline HandleVecLocal cross(HandleVecLocal a, HandleVecLocal b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(HandleVecLocal a) { return std::sqrt(dot(a, a)); }
inline HandleVecLocal normalize(HandleVecLocal a) { const float l = length(a); return l > 1e-6f ? a * (1.0f / l) : HandleVecLocal{0, 0, 0}; }
inline HandleVecLocal lerp(HandleVecLocal a, HandleVecLocal b, float t) { return a + (b - a) * t; }

// LaneVecSparse: 3-component vector helpers.
struct LaneVecSparse { float x, y, z; };
inline LaneVecSparse operator+(LaneVecSparse a, LaneVecSparse b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline LaneVecSparse operator-(LaneVecSparse a, LaneVecSparse b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline LaneVecSparse operator*(LaneVecSparse a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(LaneVecSparse a, LaneVecSparse b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline LaneVecSparse cross(LaneVecSparse a, LaneVecSparse b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(LaneVecSparse a) { return std::sqrt(dot(a, a)); }
inline LaneVecSparse normalize(LaneVecSparse a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : LaneVecSparse{0, 0, 0}; }
inline LaneVecSparse lerp(LaneVecSparse a, LaneVecSparse b, float t) { return a + (b - a) * t; }

} // namespace ath::ui
