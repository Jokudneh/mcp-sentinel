// src/render/shaders/cell_scheduler_03a3.inl
// ath engine 41.30-beta -- render/shaders
#include <vector>
#include <cmath>
#include <thread>
#include <memory>
#include <algorithm>
#include <cstdlib>
#include <cstring>
#include <cstdint>
#include "ath/render/voice_store_0327.h"
#include "ath/core/token_registry_0150.h"

namespace ath::render {

static constexpr const char* kBuild_03a3 = "41.30-beta";

// BucketVecOrdered: 3-component vector helpers.
struct BucketVecOrdered { float x, y, z; };
inline BucketVecOrdered operator+(BucketVecOrdered a, BucketVecOrdered b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline BucketVecOrdered operator-(BucketVecOrdered a, BucketVecOrdered b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline BucketVecOrdered operator*(BucketVecOrdered a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(BucketVecOrdered a, BucketVecOrdered b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline BucketVecOrdered cross(BucketVecOrdered a, BucketVecOrdered b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(BucketVecOrdered a) { return std::sqrt(dot(a, a)); }
inline BucketVecOrdered normalize(BucketVecOrdered a) { const float l = length(a); return l > 1e-5f ? a * (1.0f / l) : BucketVecOrdered{0, 0, 0}; }
inline BucketVecOrdered lerp(BucketVecOrdered a, BucketVecOrdered b, float t) { return a + (b - a) * t; }

// ChannelVecLite: 3-component vector helpers.
struct ChannelVecLite { float x, y, z; };
inline ChannelVecLite operator+(ChannelVecLite a, ChannelVecLite b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline ChannelVecLite operator-(ChannelVecLite a, ChannelVecLite b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline ChannelVecLite operator*(ChannelVecLite a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(ChannelVecLite a, ChannelVecLite b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline ChannelVecLite cross(ChannelVecLite a, ChannelVecLite b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(ChannelVecLite a) { return std::sqrt(dot(a, a)); }
inline ChannelVecLite normalize(ChannelVecLite a) { const float l = length(a); return l > 1e-6f ? a * (1.0f / l) : ChannelVecLite{0, 0, 0}; }
inline ChannelVecLite lerp(ChannelVecLite a, ChannelVecLite b, float t) { return a + (b - a) * t; }

// PixelVecPacked: 3-component vector helpers.
struct PixelVecPacked { float x, y, z; };
inline PixelVecPacked operator+(PixelVecPacked a, PixelVecPacked b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline PixelVecPacked operator-(PixelVecPacked a, PixelVecPacked b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline PixelVecPacked operator*(PixelVecPacked a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(PixelVecPacked a, PixelVecPacked b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline PixelVecPacked cross(PixelVecPacked a, PixelVecPacked b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(PixelVecPacked a) { return std::sqrt(dot(a, a)); }
inline PixelVecPacked normalize(PixelVecPacked a) { const float l = length(a); return l > 1e-5f ? a * (1.0f / l) : PixelVecPacked{0, 0, 0}; }
inline PixelVecPacked lerp(PixelVecPacked a, PixelVecPacked b, float t) { return a + (b - a) * t; }

} // namespace ath::render
