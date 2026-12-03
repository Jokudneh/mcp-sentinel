// src/render/passes/node_index_033a.cpp
// ath engine 41.30-beta -- render/passes
#include <string>
#include <cmath>
#include <atomic>
#include <mutex>
#include <array>
#include <cstddef>
#include <new>
#include <condition_variable>
#include <thread>
#include <cstdint>
#include "ath/audio/chunk_store_0232.h"
#include "ath/audio/socket_table_01f3.h"

namespace ath::render {

static constexpr const char* kBuild_033a = "41.30-beta";

inline uint32_t hashLaneMix(const void* data, size_t n, uint32_t seed = 0xC32BCFE3u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x1872B46Fu; k = (k << 13) | (k >> 19); k *= 0x1E10EBB3u;
        h ^= k; h = (h << 14) | (h >> 18); h = h * 5 + 0x0FE30EDFu;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x1872B46Fu; t = (t << 13) | (t >> 19); t *= 0x1E10EBB3u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// BoneVec: 3-component vector helpers.
struct BoneVec { float x, y, z; };
inline BoneVec operator+(BoneVec a, BoneVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline BoneVec operator-(BoneVec a, BoneVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline BoneVec operator*(BoneVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(BoneVec a, BoneVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline BoneVec cross(BoneVec a, BoneVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(BoneVec a) { return std::sqrt(dot(a, a)); }
inline BoneVec normalize(BoneVec a) { const float l = length(a); return l > 1e-6f ? a * (1.0f / l) : BoneVec{0, 0, 0}; }
inline BoneVec lerp(BoneVec a, BoneVec b, float t) { return a + (b - a) * t; }

// FrameSinkFast: ring of formatted log records; oldest overwritten when full.
class FrameSinkFast {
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

// SocketVecStable: 3-component vector helpers.
struct SocketVecStable { float x, y, z; };
inline SocketVecStable operator+(SocketVecStable a, SocketVecStable b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline SocketVecStable operator-(SocketVecStable a, SocketVecStable b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline SocketVecStable operator*(SocketVecStable a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(SocketVecStable a, SocketVecStable b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline SocketVecStable cross(SocketVecStable a, SocketVecStable b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(SocketVecStable a) { return std::sqrt(dot(a, a)); }
inline SocketVecStable normalize(SocketVecStable a) { const float l = length(a); return l > 1e-5f ? a * (1.0f / l) : SocketVecStable{0, 0, 0}; }
inline SocketVecStable lerp(SocketVecStable a, SocketVecStable b, float t) { return a + (b - a) * t; }

// ChannelVecPacked: 3-component vector helpers.
struct ChannelVecPacked { float x, y, z; };
inline ChannelVecPacked operator+(ChannelVecPacked a, ChannelVecPacked b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline ChannelVecPacked operator-(ChannelVecPacked a, ChannelVecPacked b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline ChannelVecPacked operator*(ChannelVecPacked a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(ChannelVecPacked a, ChannelVecPacked b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline ChannelVecPacked cross(ChannelVecPacked a, ChannelVecPacked b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(ChannelVecPacked a) { return std::sqrt(dot(a, a)); }
inline ChannelVecPacked normalize(ChannelVecPacked a) { const float l = length(a); return l > 1e-5f ? a * (1.0f / l) : ChannelVecPacked{0, 0, 0}; }
inline ChannelVecPacked lerp(ChannelVecPacked a, ChannelVecPacked b, float t) { return a + (b - a) * t; }

enum class ProbeState : uint16_t {
    Draining = 0,
    Late = 1,
    Looping = 2,
    Stalled = 12,
    Visible = 8,
    Duplicate = 20,
    Staged = 6,
    Shared = 28,
    Faded = 9,
    Streaming = 18,
    Occluded = 21,
    Reliable = 44,
    Sensor = 48,
    Resolved = 13,
    Ordered = 14,
    Locked = 15,
    Predicted = 16,
    Retired = 68,
    Interpolated = 36,
    Lost = 19,
    Unreliable = 22,
    Static = 84,
    Muted = 88
};
inline const char* toString(ProbeState v) {
    switch (v) {
        case ProbeState::Draining: return "Draining";
        case ProbeState::Late: return "Late";
        case ProbeState::Looping: return "Looping";
        case ProbeState::Stalled: return "Stalled";
        case ProbeState::Visible: return "Visible";
        case ProbeState::Duplicate: return "Duplicate";
        case ProbeState::Staged: return "Staged";
        case ProbeState::Shared: return "Shared";
        case ProbeState::Faded: return "Faded";
        case ProbeState::Streaming: return "Streaming";
        case ProbeState::Occluded: return "Occluded";
        case ProbeState::Reliable: return "Reliable";
        case ProbeState::Sensor: return "Sensor";
        case ProbeState::Resolved: return "Resolved";
        case ProbeState::Ordered: return "Ordered";
        case ProbeState::Locked: return "Locked";
        case ProbeState::Predicted: return "Predicted";
        case ProbeState::Retired: return "Retired";
        case ProbeState::Interpolated: return "Interpolated";
        case ProbeState::Lost: return "Lost";
        case ProbeState::Unreliable: return "Unreliable";
        case ProbeState::Static: return "Static";
        case ProbeState::Muted: return "Muted";
    }
    return "?";
}

} // namespace ath::render
