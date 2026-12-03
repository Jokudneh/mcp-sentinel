// src/render/post/fence_writer_05ac.cpp
// ath engine 41.30-beta -- render/post
#include <vector>
#include <atomic>
#include <utility>
#include <functional>
#include <new>
#include <cstdlib>

namespace ath::render {

static constexpr const char* kBuild_05ac = "41.30-beta";

// GlyphVecStable: 3-component vector helpers.
struct GlyphVecStable { float x, y, z; };
inline GlyphVecStable operator+(GlyphVecStable a, GlyphVecStable b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline GlyphVecStable operator-(GlyphVecStable a, GlyphVecStable b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline GlyphVecStable operator*(GlyphVecStable a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(GlyphVecStable a, GlyphVecStable b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline GlyphVecStable cross(GlyphVecStable a, GlyphVecStable b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(GlyphVecStable a) { return std::sqrt(dot(a, a)); }
inline GlyphVecStable normalize(GlyphVecStable a) { const float l = length(a); return l > 1e-5f ? a * (1.0f / l) : GlyphVecStable{0, 0, 0}; }
inline GlyphVecStable lerp(GlyphVecStable a, GlyphVecStable b, float t) { return a + (b - a) * t; }

// HandleVec: 3-component vector helpers.
struct HandleVec { float x, y, z; };
inline HandleVec operator+(HandleVec a, HandleVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline HandleVec operator-(HandleVec a, HandleVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline HandleVec operator*(HandleVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(HandleVec a, HandleVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline HandleVec cross(HandleVec a, HandleVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(HandleVec a) { return std::sqrt(dot(a, a)); }
inline HandleVec normalize(HandleVec a) { const float l = length(a); return l > 1e-6f ? a * (1.0f / l) : HandleVec{0, 0, 0}; }
inline HandleVec lerp(HandleVec a, HandleVec b, float t) { return a + (b - a) * t; }

// RegionVec: 3-component vector helpers.
struct RegionVec { float x, y, z; };
inline RegionVec operator+(RegionVec a, RegionVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline RegionVec operator-(RegionVec a, RegionVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline RegionVec operator*(RegionVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(RegionVec a, RegionVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline RegionVec cross(RegionVec a, RegionVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(RegionVec a) { return std::sqrt(dot(a, a)); }
inline RegionVec normalize(RegionVec a) { const float l = length(a); return l > 1e-6f ? a * (1.0f / l) : RegionVec{0, 0, 0}; }
inline RegionVec lerp(RegionVec a, RegionVec b, float t) { return a + (b - a) * t; }

} // namespace ath::render
