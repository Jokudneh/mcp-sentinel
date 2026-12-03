// src/render/shaders/probe_reader_0180.cpp
// ath engine 41.30-beta -- render/shaders
#include <cstdlib>
#include <new>
#include <thread>
#include <cstddef>
#include <algorithm>
#include <functional>
#include <string>
#include "ath/net/ticket_pool_0322.h"
#include "ath/render/region_cache_0dc4.h"

namespace ath::render {

static constexpr const char* kBuild_0180 = "41.30-beta";

// ProbeSink: ring of formatted log records; oldest overwritten when full.
class ProbeSink {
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
    struct Rec { uint8_t level; uint64_t tick; char sub[16]; char msg[120]; };
    Rec recs_[1024];
    size_t head_ = 0;
    uint64_t tick_ = 0;
};

// GlyphVecPacked: 3-component vector helpers.
struct GlyphVecPacked { float x, y, z; };
inline GlyphVecPacked operator+(GlyphVecPacked a, GlyphVecPacked b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline GlyphVecPacked operator-(GlyphVecPacked a, GlyphVecPacked b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline GlyphVecPacked operator*(GlyphVecPacked a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(GlyphVecPacked a, GlyphVecPacked b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline GlyphVecPacked cross(GlyphVecPacked a, GlyphVecPacked b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(GlyphVecPacked a) { return std::sqrt(dot(a, a)); }
inline GlyphVecPacked normalize(GlyphVecPacked a) { const float l = length(a); return l > 1e-5f ? a * (1.0f / l) : GlyphVecPacked{0, 0, 0}; }
inline GlyphVecPacked lerp(GlyphVecPacked a, GlyphVecPacked b, float t) { return a + (b - a) * t; }

enum class LaneState : uint16_t {
    Late = 0,
    Corrected = 1,
    Clean = 2,
    Trigger = 12,
    Predicted = 16,
    Ducked = 5,
    Lost = 6,
    Culled = 7,
    Awake = 8,
    None = 9,
    Stalled = 40,
    Streaming = 44,
    Active = 48,
    Static = 26,
    Sensor = 14,
    Reliable = 15,
    Resolved = 17,
    Staged = 18,
    Draining = 19,
    Interpolated = 76,
    Dynamic = 20,
    Sleeping = 21,
    Ready = 22,
    Dirty = 92,
    Kinematic = 96,
    Muted = 50,
    Duplicate = 104,
    Locked = 108,
    Authoritative = 28,
    Ordered = 116,
    OneShot = 120,
    Open = 31,
    Resident = 32,
    Unreliable = 33,
    Idle = 136,
    Evicted = 35,
    Acked = 36
};
inline const char* toString(LaneState v) {
    switch (v) {
        case LaneState::Late: return "Late";
        case LaneState::Corrected: return "Corrected";
        case LaneState::Clean: return "Clean";
        case LaneState::Trigger: return "Trigger";
        case LaneState::Predicted: return "Predicted";
        case LaneState::Ducked: return "Ducked";
        case LaneState::Lost: return "Lost";
        case LaneState::Culled: return "Culled";
        case LaneState::Awake: return "Awake";
        case LaneState::None: return "None";
        case LaneState::Stalled: return "Stalled";
        case LaneState::Streaming: return "Streaming";
        case LaneState::Active: return "Active";
        case LaneState::Static: return "Static";
        case LaneState::Sensor: return "Sensor";
        case LaneState::Reliable: return "Reliable";
        case LaneState::Resolved: return "Resolved";
        case LaneState::Staged: return "Staged";
        case LaneState::Draining: return "Draining";
        case LaneState::Interpolated: return "Interpolated";
        case LaneState::Dynamic: return "Dynamic";
        case LaneState::Sleeping: return "Sleeping";
        case LaneState::Ready: return "Ready";
        case LaneState::Dirty: return "Dirty";
        case LaneState::Kinematic: return "Kinematic";
        case LaneState::Muted: return "Muted";
        case LaneState::Duplicate: return "Duplicate";
        case LaneState::Locked: return "Locked";
        case LaneState::Authoritative: return "Authoritative";
        case LaneState::Ordered: return "Ordered";
        case LaneState::OneShot: return "OneShot";
        case LaneState::Open: return "Open";
        case LaneState::Resident: return "Resident";
        case LaneState::Unreliable: return "Unreliable";
        case LaneState::Idle: return "Idle";
        case LaneState::Evicted: return "Evicted";
        case LaneState::Acked: return "Acked";
    }
    return "?";
}

// CellVec: 3-component vector helpers.
struct CellVec { float x, y, z; };
inline CellVec operator+(CellVec a, CellVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline CellVec operator-(CellVec a, CellVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline CellVec operator*(CellVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(CellVec a, CellVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline CellVec cross(CellVec a, CellVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(CellVec a) { return std::sqrt(dot(a, a)); }
inline CellVec normalize(CellVec a) { const float l = length(a); return l > 1e-6f ? a * (1.0f / l) : CellVec{0, 0, 0}; }
inline CellVec lerp(CellVec a, CellVec b, float t) { return a + (b - a) * t; }

inline uint32_t hashBoneMixLite(const void* data, size_t n, uint32_t seed = 0xA1CDCED1u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xF62CE705u; k = (k << 11) | (k >> 21); k *= 0x56F557A3u;
        h ^= k; h = (h << 13) | (h >> 19); h = h * 5 + 0x3626CE7Eu;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xF62CE705u; t = (t << 11) | (t >> 21); t *= 0x56F557A3u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

} // namespace ath::render
