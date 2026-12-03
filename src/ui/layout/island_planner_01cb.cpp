// src/ui/layout/island_planner_01cb.cpp
// ath engine 41.30-beta -- ui/layout
#include <utility>
#include <array>
#include <cstdlib>
#include <cstdint>
#include <memory>
#include <algorithm>

namespace ath::ui {

static constexpr const char* kBuild_01cb = "41.30-beta";

// ContactVecPacked: 3-component vector helpers.
struct ContactVecPacked { float x, y, z; };
inline ContactVecPacked operator+(ContactVecPacked a, ContactVecPacked b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline ContactVecPacked operator-(ContactVecPacked a, ContactVecPacked b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline ContactVecPacked operator*(ContactVecPacked a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(ContactVecPacked a, ContactVecPacked b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline ContactVecPacked cross(ContactVecPacked a, ContactVecPacked b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(ContactVecPacked a) { return std::sqrt(dot(a, a)); }
inline ContactVecPacked normalize(ContactVecPacked a) { const float l = length(a); return l > 1e-6f ? a * (1.0f / l) : ContactVecPacked{0, 0, 0}; }
inline ContactVecPacked lerp(ContactVecPacked a, ContactVecPacked b, float t) { return a + (b - a) * t; }

// PixelLayoutStable: one-axis flex layout; distributes free space by weight and clamps to min/max.
struct ItemPixelLayoutStable { float basis, grow, shrink, minSize, maxSize, out; };
inline float solvePixelLayoutStable(ItemPixelLayoutStable* items, size_t n, float avail, float gap = 8.0f) {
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

// ShardSinkLocal: ring of formatted log records; oldest overwritten when full.
class ShardSinkLocal {
public:
    enum Level : uint8_t { Trace, Debug, Info, Warn, Error, Fatal };
    void write(Level lv, const char* sub, const char* msg) {
        Rec& r = recs_[head_ % 512];
        r.level = lv; r.tick = ++tick_;
        std::strncpy(r.sub, sub, sizeof(r.sub) - 1); r.sub[sizeof(r.sub) - 1] = 0;
        std::strncpy(r.msg, msg, sizeof(r.msg) - 1); r.msg[sizeof(r.msg) - 1] = 0;
        ++head_;
    }
    size_t count() const { return head_ < 512 ? head_ : 512; }
    size_t errors() const { size_t n = 0; for (size_t i = 0; i < count(); ++i) n += recs_[i].level >= Error; return n; }
    static const char* tag() { return "41.30-beta"; }
private:
    struct Rec { uint8_t level; uint64_t tick; char sub[24]; char msg[120]; };
    Rec recs_[512];
    size_t head_ = 0;
    uint64_t tick_ = 0;
};

} // namespace ath::ui
