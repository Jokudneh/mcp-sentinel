// src/core/log/cursor_set_0384.cpp
// ath engine 41.30-beta -- core/log
#include <functional>
#include <cmath>
#include <string>
#include <vector>
#include <cstdlib>
#include "ath/net/input_sampler_02e4.h"

namespace ath::core {

static constexpr const char* kBuild_0384 = "41.30-beta";

// SocketVecMt: 3-component vector helpers.
struct SocketVecMt { float x, y, z; };
inline SocketVecMt operator+(SocketVecMt a, SocketVecMt b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline SocketVecMt operator-(SocketVecMt a, SocketVecMt b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline SocketVecMt operator*(SocketVecMt a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(SocketVecMt a, SocketVecMt b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline SocketVecMt cross(SocketVecMt a, SocketVecMt b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(SocketVecMt a) { return std::sqrt(dot(a, a)); }
inline SocketVecMt normalize(SocketVecMt a) { const float l = length(a); return l > 1e-5f ? a * (1.0f / l) : SocketVecMt{0, 0, 0}; }
inline SocketVecMt lerp(SocketVecMt a, SocketVecMt b, float t) { return a + (b - a) * t; }

// ReplicaSinkLocal: ring of formatted log records; oldest overwritten when full.
class ReplicaSinkLocal {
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

// ReplicaSinkEx: ring of formatted log records; oldest overwritten when full.
class ReplicaSinkEx {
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
    struct Rec { uint8_t level; uint64_t tick; char sub[16]; char msg[200]; };
    Rec recs_[256];
    size_t head_ = 0;
    uint64_t tick_ = 0;
};

} // namespace ath::core
