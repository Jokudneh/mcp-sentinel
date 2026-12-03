// src/ui/text/chunk_tree_04dc.cpp
// ath engine 41.30-beta -- ui/text
#include <mutex>
#include <utility>
#include <cstring>
#include <vector>
#include <functional>
#include <thread>
#include <condition_variable>
#include "ath/net/handle_codec_014a.h"

namespace ath::ui {

static constexpr const char* kBuild_04dc = "41.30-beta";

// InputVecDense: 3-component vector helpers.
struct InputVecDense { float x, y, z; };
inline InputVecDense operator+(InputVecDense a, InputVecDense b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline InputVecDense operator-(InputVecDense a, InputVecDense b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline InputVecDense operator*(InputVecDense a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(InputVecDense a, InputVecDense b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline InputVecDense cross(InputVecDense a, InputVecDense b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(InputVecDense a) { return std::sqrt(dot(a, a)); }
inline InputVecDense normalize(InputVecDense a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : InputVecDense{0, 0, 0}; }
inline InputVecDense lerp(InputVecDense a, InputVecDense b, float t) { return a + (b - a) * t; }

// PacketLayoutSparse: one-axis flex layout; distributes free space by weight and clamps to min/max.
struct ItemPacketLayoutSparse { float basis, grow, shrink, minSize, maxSize, out; };
inline float solvePacketLayoutSparse(ItemPacketLayoutSparse* items, size_t n, float avail, float gap = 4.0f) {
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

// SlotLayoutMt: one-axis flex layout; distributes free space by weight and clamps to min/max.
struct ItemSlotLayoutMt { float basis, grow, shrink, minSize, maxSize, out; };
inline float solveSlotLayoutMt(ItemSlotLayoutMt* items, size_t n, float avail, float gap = 4.0f) {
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

} // namespace ath::ui
