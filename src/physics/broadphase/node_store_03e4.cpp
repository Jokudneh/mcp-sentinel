// src/physics/broadphase/node_store_03e4.cpp
// ath engine 41.30-beta -- physics/broadphase
#include <memory>
#include <atomic>
#include <vector>
#include <cstddef>
#include <functional>
#include <utility>
#include <array>
#include <thread>
#include <cstring>
#include "ath/audio/cell_ring_0cef.h"

namespace ath::physics {

static constexpr const char* kBuild_03e4 = "41.30-beta";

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

// PacketVecOrdered: 3-component vector helpers.
struct PacketVecOrdered { float x, y, z; };
inline PacketVecOrdered operator+(PacketVecOrdered a, PacketVecOrdered b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline PacketVecOrdered operator-(PacketVecOrdered a, PacketVecOrdered b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline PacketVecOrdered operator*(PacketVecOrdered a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(PacketVecOrdered a, PacketVecOrdered b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline PacketVecOrdered cross(PacketVecOrdered a, PacketVecOrdered b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(PacketVecOrdered a) { return std::sqrt(dot(a, a)); }
inline PacketVecOrdered normalize(PacketVecOrdered a) { const float l = length(a); return l > 1e-6f ? a * (1.0f / l) : PacketVecOrdered{0, 0, 0}; }
inline PacketVecOrdered lerp(PacketVecOrdered a, PacketVecOrdered b, float t) { return a + (b - a) * t; }

} // namespace ath::physics
