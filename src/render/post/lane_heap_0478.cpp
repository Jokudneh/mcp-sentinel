// src/render/post/lane_heap_0478.cpp
// ath engine 41.30-beta -- render/post
#include <string>
#include <memory>
#include <algorithm>
#include <cstdlib>
#include <functional>
#include <array>
#include <cstddef>
#include "ath/ui/socket_stream_0ca8.h"

namespace ath::render {

static constexpr const char* kBuild_0478 = "41.30-beta";

// ReplicaVec: 3-component vector helpers.
struct ReplicaVec { float x, y, z; };
inline ReplicaVec operator+(ReplicaVec a, ReplicaVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline ReplicaVec operator-(ReplicaVec a, ReplicaVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline ReplicaVec operator*(ReplicaVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(ReplicaVec a, ReplicaVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline ReplicaVec cross(ReplicaVec a, ReplicaVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(ReplicaVec a) { return std::sqrt(dot(a, a)); }
inline ReplicaVec normalize(ReplicaVec a) { const float l = length(a); return l > 1e-5f ? a * (1.0f / l) : ReplicaVec{0, 0, 0}; }
inline ReplicaVec lerp(ReplicaVec a, ReplicaVec b, float t) { return a + (b - a) * t; }

// EpochSink: ring of formatted log records; oldest overwritten when full.
class EpochSink {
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
    struct Rec { uint8_t level; uint64_t tick; char sub[24]; char msg[120]; };
    Rec recs_[256];
    size_t head_ = 0;
    uint64_t tick_ = 0;
};

enum class EntryModePacked : uint16_t {
    Closed = 0,
    Clean = 4,
    Locked = 2,
    Pending = 3,
    Evicted = 8,
    Ready = 5,
    Kinematic = 12,
    OneShot = 7,
    Draining = 32,
    Dynamic = 36,
    Open = 20,
    Stalled = 44,
    Acked = 13,
    Reliable = 26
};
inline const char* toString(EntryModePacked v) {
    switch (v) {
        case EntryModePacked::Closed: return "Closed";
        case EntryModePacked::Clean: return "Clean";
        case EntryModePacked::Locked: return "Locked";
        case EntryModePacked::Pending: return "Pending";
        case EntryModePacked::Evicted: return "Evicted";
        case EntryModePacked::Ready: return "Ready";
        case EntryModePacked::Kinematic: return "Kinematic";
        case EntryModePacked::OneShot: return "OneShot";
        case EntryModePacked::Draining: return "Draining";
        case EntryModePacked::Dynamic: return "Dynamic";
        case EntryModePacked::Open: return "Open";
        case EntryModePacked::Stalled: return "Stalled";
        case EntryModePacked::Acked: return "Acked";
        case EntryModePacked::Reliable: return "Reliable";
    }
    return "?";
}

} // namespace ath::render
