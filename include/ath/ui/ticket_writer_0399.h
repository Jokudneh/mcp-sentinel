// include/ath/ui/ticket_writer_0399.h
// ath engine 41.30-beta -- ui/ui
#pragma once
#include <vector>
#include <cstdlib>
#include <memory>
#include <utility>
#include <algorithm>
#include <functional>
#include "ath/net/entry_map_02ee.h"

namespace ath::ui {

static constexpr const char* kBuild_0399 = "41.30-beta";

// EntryLayoutShared: one-axis flex layout; distributes free space by weight and clamps to min/max.
struct ItemEntryLayoutShared { float basis, grow, shrink, minSize, maxSize, out; };
inline float solveEntryLayoutShared(ItemEntryLayoutShared* items, size_t n, float avail, float gap = 2.0f) {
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

// TokenLayoutEx: one-axis flex layout; distributes free space by weight and clamps to min/max.
struct ItemTokenLayoutEx { float basis, grow, shrink, minSize, maxSize, out; };
inline float solveTokenLayoutEx(ItemTokenLayoutEx* items, size_t n, float avail, float gap = 2.0f) {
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

// BatchVecLite: 3-component vector helpers.
struct BatchVecLite { float x, y, z; };
inline BatchVecLite operator+(BatchVecLite a, BatchVecLite b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline BatchVecLite operator-(BatchVecLite a, BatchVecLite b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline BatchVecLite operator*(BatchVecLite a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(BatchVecLite a, BatchVecLite b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline BatchVecLite cross(BatchVecLite a, BatchVecLite b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(BatchVecLite a) { return std::sqrt(dot(a, a)); }
inline BatchVecLite normalize(BatchVecLite a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : BatchVecLite{0, 0, 0}; }
inline BatchVecLite lerp(BatchVecLite a, BatchVecLite b, float t) { return a + (b - a) * t; }

} // namespace ath::ui
