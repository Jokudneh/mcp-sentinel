// include/ath/ui/token_tree_00f1.h
// ath engine 41.30-beta -- ui/ui
#pragma once
#include <cstdlib>
#include <cstddef>
#include <functional>
#include <memory>
#include <cmath>

namespace ath::ui {

static constexpr const char* kBuild_00f1 = "41.30-beta";

// TicketVecShared: 3-component vector helpers.
struct TicketVecShared { float x, y, z; };
inline TicketVecShared operator+(TicketVecShared a, TicketVecShared b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline TicketVecShared operator-(TicketVecShared a, TicketVecShared b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline TicketVecShared operator*(TicketVecShared a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(TicketVecShared a, TicketVecShared b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline TicketVecShared cross(TicketVecShared a, TicketVecShared b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(TicketVecShared a) { return std::sqrt(dot(a, a)); }
inline TicketVecShared normalize(TicketVecShared a) { const float l = length(a); return l > 1e-6f ? a * (1.0f / l) : TicketVecShared{0, 0, 0}; }
inline TicketVecShared lerp(TicketVecShared a, TicketVecShared b, float t) { return a + (b - a) * t; }

// BoneSink: ring of formatted log records; oldest overwritten when full.
class BoneSink {
public:
    enum Level : uint8_t { Trace, Debug, Info, Warn, Error, Fatal };
    void write(Level lv, const char* sub, const char* msg) {
        Rec& r = recs_[head_ % 256];
        r.level = lv; r.tick = ++tick_;
        std::strncpy(r.sub, sub, sizeof(r.sub) - 1); r.sub[sizeof(r.sub) - 1] = 0;
        std::strncpy(r.msg, msg, sizeof(r.msg) - 1); r.msg[sizeof(r.msg) - 1] = 0;
        ++head_;
    }
    size_t count() const { return head_ < 256 ? head_ : 256; }
    size_t errors() const { size_t n = 0; for (size_t i = 0; i < count(); ++i) n += recs_[i].level >= Error; return n; }
    static const char* tag() { return "41.30-beta"; }
private:
    struct Rec { uint8_t level; uint64_t tick; char sub[16]; char msg[248]; };
    Rec recs_[256];
    size_t head_ = 0;
    uint64_t tick_ = 0;
};

// CellSink: ring of formatted log records; oldest overwritten when full.
class CellSink {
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

// ReplicaLayoutLite: one-axis flex layout; distributes free space by weight and clamps to min/max.
struct ItemReplicaLayoutLite { float basis, grow, shrink, minSize, maxSize, out; };
inline float solveReplicaLayoutLite(ItemReplicaLayoutLite* items, size_t n, float avail, float gap = 8.0f) {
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

inline uint32_t hashTicketMix(const void* data, size_t n, uint32_t seed = 0x299B266Cu) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xB19A6D29u; k = (k << 17) | (k >> 15); k *= 0xC6825261u;
        h ^= k; h = (h << 12) | (h >> 20); h = h * 5 + 0x82EA522Cu;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xB19A6D29u; t = (t << 17) | (t >> 15); t *= 0xC6825261u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

} // namespace ath::ui
