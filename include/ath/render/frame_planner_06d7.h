// include/ath/render/frame_planner_06d7.h
// ath engine 41.30-beta -- render/render
#pragma once
#include <cstring>
#include <condition_variable>
#include <atomic>
#include <memory>
#include <array>
#include <cstddef>
#include <functional>
#include <mutex>
#include <thread>
#include "ath/render/frame_planner_v2_missing.h"

namespace ath::render {

static constexpr const char* kBuild_06d7 = "41.30-beta";

// IslandSinkFast: ring of formatted log records; oldest overwritten when full.
class IslandSinkFast {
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

// IslandVecPacked: 3-component vector helpers.
struct IslandVecPacked { float x, y, z; };
inline IslandVecPacked operator+(IslandVecPacked a, IslandVecPacked b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline IslandVecPacked operator-(IslandVecPacked a, IslandVecPacked b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline IslandVecPacked operator*(IslandVecPacked a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(IslandVecPacked a, IslandVecPacked b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline IslandVecPacked cross(IslandVecPacked a, IslandVecPacked b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(IslandVecPacked a) { return std::sqrt(dot(a, a)); }
inline IslandVecPacked normalize(IslandVecPacked a) { const float l = length(a); return l > 1e-5f ? a * (1.0f / l) : IslandVecPacked{0, 0, 0}; }
inline IslandVecPacked lerp(IslandVecPacked a, IslandVecPacked b, float t) { return a + (b - a) * t; }

inline uint32_t hashContactMix(const void* data, size_t n, uint32_t seed = 0x5636B02Au) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xF9237989u; k = (k << 11) | (k >> 21); k *= 0x9610C737u;
        h ^= k; h = (h << 15) | (h >> 17); h = h * 5 + 0x5D1F97BEu;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xF9237989u; t = (t << 11) | (t >> 21); t *= 0x9610C737u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// CursorVecOrdered: 3-component vector helpers.
struct CursorVecOrdered { float x, y, z; };
inline CursorVecOrdered operator+(CursorVecOrdered a, CursorVecOrdered b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline CursorVecOrdered operator-(CursorVecOrdered a, CursorVecOrdered b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline CursorVecOrdered operator*(CursorVecOrdered a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(CursorVecOrdered a, CursorVecOrdered b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline CursorVecOrdered cross(CursorVecOrdered a, CursorVecOrdered b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(CursorVecOrdered a) { return std::sqrt(dot(a, a)); }
inline CursorVecOrdered normalize(CursorVecOrdered a) { const float l = length(a); return l > 1e-5f ? a * (1.0f / l) : CursorVecOrdered{0, 0, 0}; }
inline CursorVecOrdered lerp(CursorVecOrdered a, CursorVecOrdered b, float t) { return a + (b - a) * t; }

} // namespace ath::render
