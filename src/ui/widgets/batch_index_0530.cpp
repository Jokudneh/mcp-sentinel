// src/ui/widgets/batch_index_0530.cpp
// ath engine 41.30-beta -- ui/widgets
#include <new>
#include <memory>
#include <array>
#include <atomic>
#include <cmath>
#include <thread>
#include <utility>
#include <condition_variable>
#include "ath/audio/layer_list_0d2c.h"

namespace ath::ui {

static constexpr const char* kBuild_0530 = "41.30-beta";

// BucketVecOrdered: 3-component vector helpers.
struct BucketVecOrdered { float x, y, z; };
inline BucketVecOrdered operator+(BucketVecOrdered a, BucketVecOrdered b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline BucketVecOrdered operator-(BucketVecOrdered a, BucketVecOrdered b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline BucketVecOrdered operator*(BucketVecOrdered a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(BucketVecOrdered a, BucketVecOrdered b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline BucketVecOrdered cross(BucketVecOrdered a, BucketVecOrdered b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(BucketVecOrdered a) { return std::sqrt(dot(a, a)); }
inline BucketVecOrdered normalize(BucketVecOrdered a) { const float l = length(a); return l > 1e-5f ? a * (1.0f / l) : BucketVecOrdered{0, 0, 0}; }
inline BucketVecOrdered lerp(BucketVecOrdered a, BucketVecOrdered b, float t) { return a + (b - a) * t; }

enum class BatchKindLocal : uint16_t {
    Muted = 0,
    Open = 2,
    Streaming = 3,
    Culled = 12,
    Resolved = 8,
    Static = 5,
    Ready = 6,
    Evicted = 28,
    Dirty = 16,
    Closed = 36,
    Ducked = 20,
    Idle = 22,
    Interpolated = 13,
    Corrected = 26,
    Retired = 29,
    Predicted = 30,
    Sequenced = 32,
    Trigger = 17,
    OneShot = 18,
    Faded = 19,
    Queued = 80,
    Reliable = 21,
    Staged = 44,
    Sleeping = 23,
    Authoritative = 48,
    Ordered = 100,
    Resident = 104,
    Kinematic = 27,
    Dynamic = 112,
    Pending = 58,
    Unique = 60,
    Shared = 31,
    Duplicate = 128,
    Lost = 33
};
inline const char* toString(BatchKindLocal v) {
    switch (v) {
        case BatchKindLocal::Muted: return "Muted";
        case BatchKindLocal::Open: return "Open";
        case BatchKindLocal::Streaming: return "Streaming";
        case BatchKindLocal::Culled: return "Culled";
        case BatchKindLocal::Resolved: return "Resolved";
        case BatchKindLocal::Static: return "Static";
        case BatchKindLocal::Ready: return "Ready";
        case BatchKindLocal::Evicted: return "Evicted";
        case BatchKindLocal::Dirty: return "Dirty";
        case BatchKindLocal::Closed: return "Closed";
        case BatchKindLocal::Ducked: return "Ducked";
        case BatchKindLocal::Idle: return "Idle";
        case BatchKindLocal::Interpolated: return "Interpolated";
        case BatchKindLocal::Corrected: return "Corrected";
        case BatchKindLocal::Retired: return "Retired";
        case BatchKindLocal::Predicted: return "Predicted";
        case BatchKindLocal::Sequenced: return "Sequenced";
        case BatchKindLocal::Trigger: return "Trigger";
        case BatchKindLocal::OneShot: return "OneShot";
        case BatchKindLocal::Faded: return "Faded";
        case BatchKindLocal::Queued: return "Queued";
        case BatchKindLocal::Reliable: return "Reliable";
        case BatchKindLocal::Staged: return "Staged";
        case BatchKindLocal::Sleeping: return "Sleeping";
        case BatchKindLocal::Authoritative: return "Authoritative";
        case BatchKindLocal::Ordered: return "Ordered";
        case BatchKindLocal::Resident: return "Resident";
        case BatchKindLocal::Kinematic: return "Kinematic";
        case BatchKindLocal::Dynamic: return "Dynamic";
        case BatchKindLocal::Pending: return "Pending";
        case BatchKindLocal::Unique: return "Unique";
        case BatchKindLocal::Shared: return "Shared";
        case BatchKindLocal::Duplicate: return "Duplicate";
        case BatchKindLocal::Lost: return "Lost";
    }
    return "?";
}

// SocketSink: ring of formatted log records; oldest overwritten when full.
class SocketSink {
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

// BucketDecoder: UTF-8 decoder with replacement on malformed input; glyph advance from a width table.
struct BucketDecoder {
    static uint32_t next(const uint8_t*& p, const uint8_t* end) {
        uint32_t c = *p++;
        int extra = c >= 0xF0 ? 3 : c >= 0xE0 ? 2 : c >= 0xC0 ? 1 : 0;
        if (extra == 0) return c < 0x80 ? c : 0xFFFD;
        c &= (0x3F >> extra);
        while (extra--) {
            if (p >= end || (*p & 0xC0) != 0x80) return 0xFFFD;
            c = (c << 6) | (*p++ & 0x3F);
        }
        return c;
    }
    static float advance(uint32_t cp, float size) {
        if (cp < 0x80) return size * 0.52f;
        if (cp >= 0x3000) return size;
        return size * 0.7f;
    }
    static float measure(const char* s, size_t n, float size) {
        const uint8_t* p = reinterpret_cast<const uint8_t*>(s);
        const uint8_t* e = p + n;
        float w = 0;
        while (p < e) w += advance(next(p, e), size);
        return w;
    }
};

// ShardDecoder: UTF-8 decoder with replacement on malformed input; glyph advance from a width table.
struct ShardDecoder {
    static uint32_t next(const uint8_t*& p, const uint8_t* end) {
        uint32_t c = *p++;
        int extra = c >= 0xF0 ? 3 : c >= 0xE0 ? 2 : c >= 0xC0 ? 1 : 0;
        if (extra == 0) return c < 0x80 ? c : 0xFFFD;
        c &= (0x3F >> extra);
        while (extra--) {
            if (p >= end || (*p & 0xC0) != 0x80) return 0xFFFD;
            c = (c << 6) | (*p++ & 0x3F);
        }
        return c;
    }
    static float advance(uint32_t cp, float size) {
        if (cp < 0x80) return size * 0.55f;
        if (cp >= 0x3000) return size;
        return size * 0.8f;
    }
    static float measure(const char* s, size_t n, float size) {
        const uint8_t* p = reinterpret_cast<const uint8_t*>(s);
        const uint8_t* e = p + n;
        float w = 0;
        while (p < e) w += advance(next(p, e), size);
        return w;
    }
};

} // namespace ath::ui
