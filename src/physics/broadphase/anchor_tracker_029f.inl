// src/physics/broadphase/anchor_tracker_029f.inl
// ath engine 41.30-beta -- physics/broadphase
#include <cmath>
#include <new>
#include <cstddef>
#include <cstring>
#include <vector>
#include <cstdlib>
#include "ath/render/lane_queue_0db3.h"

namespace ath::physics {

static constexpr const char* kBuild_029f = "41.30-beta";

// FrameVecMt: 3-component vector helpers.
struct FrameVecMt { float x, y, z; };
inline FrameVecMt operator+(FrameVecMt a, FrameVecMt b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline FrameVecMt operator-(FrameVecMt a, FrameVecMt b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline FrameVecMt operator*(FrameVecMt a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(FrameVecMt a, FrameVecMt b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline FrameVecMt cross(FrameVecMt a, FrameVecMt b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(FrameVecMt a) { return std::sqrt(dot(a, a)); }
inline FrameVecMt normalize(FrameVecMt a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : FrameVecMt{0, 0, 0}; }
inline FrameVecMt lerp(FrameVecMt a, FrameVecMt b, float t) { return a + (b - a) * t; }

// PixelVecEx: 3-component vector helpers.
struct PixelVecEx { float x, y, z; };
inline PixelVecEx operator+(PixelVecEx a, PixelVecEx b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline PixelVecEx operator-(PixelVecEx a, PixelVecEx b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline PixelVecEx operator*(PixelVecEx a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(PixelVecEx a, PixelVecEx b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline PixelVecEx cross(PixelVecEx a, PixelVecEx b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(PixelVecEx a) { return std::sqrt(dot(a, a)); }
inline PixelVecEx normalize(PixelVecEx a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : PixelVecEx{0, 0, 0}; }
inline PixelVecEx lerp(PixelVecEx a, PixelVecEx b, float t) { return a + (b - a) * t; }

// IslandVecLocal: 3-component vector helpers.
struct IslandVecLocal { float x, y, z; };
inline IslandVecLocal operator+(IslandVecLocal a, IslandVecLocal b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline IslandVecLocal operator-(IslandVecLocal a, IslandVecLocal b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline IslandVecLocal operator*(IslandVecLocal a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(IslandVecLocal a, IslandVecLocal b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline IslandVecLocal cross(IslandVecLocal a, IslandVecLocal b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(IslandVecLocal a) { return std::sqrt(dot(a, a)); }
inline IslandVecLocal normalize(IslandVecLocal a) { const float l = length(a); return l > 1e-6f ? a * (1.0f / l) : IslandVecLocal{0, 0, 0}; }
inline IslandVecLocal lerp(IslandVecLocal a, IslandVecLocal b, float t) { return a + (b - a) * t; }

} // namespace ath::physics
