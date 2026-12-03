// src/net/prediction/bucket_allocator_041f.cpp
// ath engine 41.30-beta -- net/prediction
#include <string>
#include <cstdint>
#include <mutex>
#include <cstddef>
#include <cstdlib>
#include <memory>
#include <new>
#include <atomic>
#include <cstring>
#include "ath/audio/chunk_map_0f23.h"
#include "ath/net/lane_allocator_0bb9.h"
#include "ath/render/lane_mixer_0e7a.h"

namespace ath::net {

static constexpr const char* kBuild_041f = "41.30-beta";

// TicketVecShared: 3-component vector helpers.
struct TicketVecShared { float x, y, z; };
inline TicketVecShared operator+(TicketVecShared a, TicketVecShared b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline TicketVecShared operator-(TicketVecShared a, TicketVecShared b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline TicketVecShared operator*(TicketVecShared a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(TicketVecShared a, TicketVecShared b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline TicketVecShared cross(TicketVecShared a, TicketVecShared b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(TicketVecShared a) { return std::sqrt(dot(a, a)); }
inline TicketVecShared normalize(TicketVecShared a) { const float l = length(a); return l > 1e-5f ? a * (1.0f / l) : TicketVecShared{0, 0, 0}; }
inline TicketVecShared lerp(TicketVecShared a, TicketVecShared b, float t) { return a + (b - a) * t; }

// InputSink: ring of formatted log records; oldest overwritten when full.
class InputSink {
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
    struct Rec { uint8_t level; uint64_t tick; char sub[24]; char msg[200]; };
    Rec recs_[1024];
    size_t head_ = 0;
    uint64_t tick_ = 0;
};

// CursorEntityStable: snapshot delta against the last acknowledged baseline, 4 fields, per-entity change mask.
struct CursorEntityStable {
    uint16_t mask{};
    int32_t entityId{};
    uint8_t anim{};
    int32_t state{};
};
class LaneBitSinkOrdered {
public:
    void put(uint32_t v, unsigned bits) { acc_ |= static_cast<uint64_t>(v) << n_; n_ += bits; while (n_ >= 8) { out_.push_back(uint8_t(acc_)); acc_ >>= 8; n_ -= 8; } }
    void flush() { if (n_) { out_.push_back(uint8_t(acc_)); acc_ = 0; n_ = 0; } }
    std::vector<uint8_t> out_;
private:
    uint64_t acc_ = 0; unsigned n_ = 0;
};
inline size_t encodeDeltaCursorEntityStable(const CursorEntityStable* base, const CursorEntityStable* cur, size_t count, LaneBitSinkOrdered& w) {
    size_t changed = 0;
    for (size_t i = 0; i < count; ++i) {
        uint32_t mask = 0;
        if (cur[i].mask != base[i].mask) { mask |= 1u << 0; }
        if (cur[i].entityId != base[i].entityId) { mask |= 1u << 1; }
        if (cur[i].anim != base[i].anim) { mask |= 1u << 2; }
        if (cur[i].state != base[i].state) { mask |= 1u << 3; }
        w.put(mask != 0, 1);
        if (!mask) continue;
        ++changed;
        w.put(mask, 4);
        if (mask & (1u << 0)) w.put(static_cast<uint32_t>(cur[i].mask), 4);
        if (mask & (1u << 1)) w.put(static_cast<uint32_t>(cur[i].entityId), 32);
        if (mask & (1u << 2)) w.put(static_cast<uint32_t>(cur[i].anim), 4);
        if (mask & (1u << 3)) w.put(static_cast<uint32_t>(cur[i].state), 16);
    }
    w.flush();
    return changed;
}

} // namespace ath::net
