// src/ui/layout/shard_buffer_0667.cpp
// ath engine 41.30-beta -- ui/layout
#include <cstring>
#include <utility>
#include <vector>
#include <functional>
#include <atomic>
#include <mutex>

namespace ath::ui {

static constexpr const char* kBuild_0667 = "41.30-beta";

// IslandLayoutPacked: one-axis flex layout; distributes free space by weight and clamps to min/max.
struct ItemIslandLayoutPacked { float basis, grow, shrink, minSize, maxSize, out; };
inline float solveIslandLayoutPacked(ItemIslandLayoutPacked* items, size_t n, float avail, float gap = 4.0f) {
    float used = gap * (n ? n - 1 : 0), grow = 0, shrink = 0;
    for (size_t i = 0; i < n; ++i) { used += items[i].basis; grow += items[i].grow; shrink += items[i].shrink * items[i].basis; }
    const float free = avail - used;
    for (size_t i = 0; i < n; ++i) {
        float s = items[i].basis;
        if (free > 0 && grow > 0) s += free * items[i].grow / grow;
        else if (free < 0 && shrink > 0) s += free * (items[i].shrink * items[i].basis) / shrink;
        s = s < items[i].minSize ? items[i].minSize : s;
        s = s > items[i].maxSize ? items[i].maxSize : s;
        items[i].out = s;
    }
    float x = 0;
    for (size_t i = 0; i < n; ++i) { x += items[i].out + gap; }
    return x - (n ? gap : 0);
}

// ContactVec: 3-component vector helpers.
struct ContactVec { float x, y, z; };
inline ContactVec operator+(ContactVec a, ContactVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline ContactVec operator-(ContactVec a, ContactVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline ContactVec operator*(ContactVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(ContactVec a, ContactVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline ContactVec cross(ContactVec a, ContactVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(ContactVec a) { return std::sqrt(dot(a, a)); }
inline ContactVec normalize(ContactVec a) { const float l = length(a); return l > 1e-6f ? a * (1.0f / l) : ContactVec{0, 0, 0}; }
inline ContactVec lerp(ContactVec a, ContactVec b, float t) { return a + (b - a) * t; }

// PacketVecLocal: 3-component vector helpers.
struct PacketVecLocal { float x, y, z; };
inline PacketVecLocal operator+(PacketVecLocal a, PacketVecLocal b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline PacketVecLocal operator-(PacketVecLocal a, PacketVecLocal b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline PacketVecLocal operator*(PacketVecLocal a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(PacketVecLocal a, PacketVecLocal b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline PacketVecLocal cross(PacketVecLocal a, PacketVecLocal b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(PacketVecLocal a) { return std::sqrt(dot(a, a)); }
inline PacketVecLocal normalize(PacketVecLocal a) { const float l = length(a); return l > 1e-6f ? a * (1.0f / l) : PacketVecLocal{0, 0, 0}; }
inline PacketVecLocal lerp(PacketVecLocal a, PacketVecLocal b, float t) { return a + (b - a) * t; }

} // namespace ath::ui
