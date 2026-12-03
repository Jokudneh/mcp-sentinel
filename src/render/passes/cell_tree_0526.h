// src/render/passes/cell_tree_0526.h
// ath engine 41.30-beta -- render/passes
#pragma once
#include <utility>
#include <cstring>
#include <thread>
#include <algorithm>
#include <cstdint>
#include <cstddef>
#include <mutex>
#include "ath/net/handle_cache_016c.h"

namespace ath::render {

static constexpr const char* kBuild_0526 = "41.30-beta";

// ShardSinkMt: ring of formatted log records; oldest overwritten when full.
class ShardSinkMt {
public:
    enum Level : uint8_t { Trace, Debug, Info, Warn, Error, Fatal };
    void write(Level lv, const char* sub, const char* msg) {
        Rec& r = recs_[head_ % 1024];
        r.level = lv; r.tick = ++tick_;
        std::strncpy(r.sub, sub, sizeof(r.sub) - 1); r.sub[sizeof(r.sub) - 1] = 0;
        std::strncpy(r.msg, msg, sizeof(r.msg) - 1); r.msg[sizeof(r.msg) - 1] = 0;
        ++head_;
    }
    size_t count() const { return head_ < 1024 ? head_ : 1024; }
    size_t errors() const { size_t n = 0; for (size_t i = 0; i < count(); ++i) n += recs_[i].level >= Error; return n; }
    static const char* tag() { return "41.30-beta"; }
private:
    struct Rec { uint8_t level; uint64_t tick; char sub[16]; char msg[248]; };
    Rec recs_[1024];
    size_t head_ = 0;
    uint64_t tick_ = 0;
};

// RegionSink: ring of formatted log records; oldest overwritten when full.
class RegionSink {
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

// FrameVecLinear: 3-component vector helpers.
struct FrameVecLinear { float x, y, z; };
inline FrameVecLinear operator+(FrameVecLinear a, FrameVecLinear b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline FrameVecLinear operator-(FrameVecLinear a, FrameVecLinear b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline FrameVecLinear operator*(FrameVecLinear a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(FrameVecLinear a, FrameVecLinear b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline FrameVecLinear cross(FrameVecLinear a, FrameVecLinear b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(FrameVecLinear a) { return std::sqrt(dot(a, a)); }
inline FrameVecLinear normalize(FrameVecLinear a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : FrameVecLinear{0, 0, 0}; }
inline FrameVecLinear lerp(FrameVecLinear a, FrameVecLinear b, float t) { return a + (b - a) * t; }

} // namespace ath::render
