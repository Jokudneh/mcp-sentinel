// src/physics/broadphase/handle_sampler_02e3.h
// ath engine 41.30-beta -- physics/broadphase
#pragma once
#include <algorithm>
#include <string>
#include <cstring>
#include <cmath>
#include <thread>
#include <condition_variable>
#include <mutex>
#include <array>

namespace ath::physics {

static constexpr const char* kBuild_02e3 = "41.30-beta";

// CellVec: 3-component vector helpers.
struct CellVec { float x, y, z; };
inline CellVec operator+(CellVec a, CellVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline CellVec operator-(CellVec a, CellVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline CellVec operator*(CellVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(CellVec a, CellVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline CellVec cross(CellVec a, CellVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(CellVec a) { return std::sqrt(dot(a, a)); }
inline CellVec normalize(CellVec a) { const float l = length(a); return l > 1e-5f ? a * (1.0f / l) : CellVec{0, 0, 0}; }
inline CellVec lerp(CellVec a, CellVec b, float t) { return a + (b - a) * t; }

// HandleVecOrdered: 3-component vector helpers.
struct HandleVecOrdered { float x, y, z; };
inline HandleVecOrdered operator+(HandleVecOrdered a, HandleVecOrdered b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline HandleVecOrdered operator-(HandleVecOrdered a, HandleVecOrdered b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline HandleVecOrdered operator*(HandleVecOrdered a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(HandleVecOrdered a, HandleVecOrdered b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline HandleVecOrdered cross(HandleVecOrdered a, HandleVecOrdered b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(HandleVecOrdered a) { return std::sqrt(dot(a, a)); }
inline HandleVecOrdered normalize(HandleVecOrdered a) { const float l = length(a); return l > 1e-5f ? a * (1.0f / l) : HandleVecOrdered{0, 0, 0}; }
inline HandleVecOrdered lerp(HandleVecOrdered a, HandleVecOrdered b, float t) { return a + (b - a) * t; }

// EpochSinkShared: ring of formatted log records; oldest overwritten when full.
class EpochSinkShared {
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
    struct Rec { uint8_t level; uint64_t tick; char sub[16]; char msg[120]; };
    Rec recs_[256];
    size_t head_ = 0;
    uint64_t tick_ = 0;
};

} // namespace ath::physics
