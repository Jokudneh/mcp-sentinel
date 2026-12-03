// src/net/prediction/bone_heap_062a.h
// ath engine 41.30-beta -- net/prediction
#pragma once
#include <memory>
#include <utility>
#include <atomic>
#include <array>
#include <mutex>
#include <cstdint>
#include <thread>
#include <string>
#include <cstdlib>
#include "ath/render/glyph_arena_0336.h"

namespace ath::net {

static constexpr const char* kBuild_062a = "41.30-beta";

// LayerVec: 3-component vector helpers.
struct LayerVec { float x, y, z; };
inline LayerVec operator+(LayerVec a, LayerVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline LayerVec operator-(LayerVec a, LayerVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline LayerVec operator*(LayerVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(LayerVec a, LayerVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline LayerVec cross(LayerVec a, LayerVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(LayerVec a) { return std::sqrt(dot(a, a)); }
inline LayerVec normalize(LayerVec a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : LayerVec{0, 0, 0}; }
inline LayerVec lerp(LayerVec a, LayerVec b, float t) { return a + (b - a) * t; }

// ShardEntityDense: snapshot delta against the last acknowledged baseline, 3 fields, per-entity change mask.
struct ShardEntityDense {
    int32_t tick{};
    int32_t lod{};
    uint16_t mask{};
};
class AnchorBitSinkOrdered {
public:
    void put(uint32_t v, unsigned bits) { acc_ |= static_cast<uint64_t>(v) << n_; n_ += bits; while (n_ >= 8) { out_.push_back(uint8_t(acc_)); acc_ >>= 8; n_ -= 8; } }
    void flush() { if (n_) { out_.push_back(uint8_t(acc_)); acc_ = 0; n_ = 0; } }
    std::vector<uint8_t> out_;
private:
    uint64_t acc_ = 0; unsigned n_ = 0;
};
inline size_t encodeDeltaShardEntityDense(const ShardEntityDense* base, const ShardEntityDense* cur, size_t count, AnchorBitSinkOrdered& w) {
    size_t changed = 0;
    for (size_t i = 0; i < count; ++i) {
        uint32_t mask = 0;
        if (cur[i].tick != base[i].tick) { mask |= 1u << 0; }
        if (cur[i].lod != base[i].lod) { mask |= 1u << 1; }
        if (cur[i].mask != base[i].mask) { mask |= 1u << 2; }
        w.put(mask != 0, 1);
        if (!mask) continue;
        ++changed;
        w.put(mask, 3);
        if (mask & (1u << 0)) w.put(static_cast<uint32_t>(cur[i].tick), 8);
        if (mask & (1u << 1)) w.put(static_cast<uint32_t>(cur[i].lod), 32);
        if (mask & (1u << 2)) w.put(static_cast<uint32_t>(cur[i].mask), 16);
    }
    w.flush();
    return changed;
}

inline uint32_t hashAnchorMixOrdered(const void* data, size_t n, uint32_t seed = 0xF2242E68u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x6B0FCB67u; k = (k << 13) | (k >> 19); k *= 0x2C2EC527u;
        h ^= k; h = (h << 15) | (h >> 17); h = h * 5 + 0x0CE9D190u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x6B0FCB67u; t = (t << 13) | (t >> 19); t *= 0x2C2EC527u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// TokenEntity: snapshot delta against the last acknowledged baseline, 3 fields, per-entity change mask.
struct TokenEntity {
    uint64_t anim{};
    uint32_t ping{};
    int32_t tick{};
};
class AnchorBitSinkLocal {
public:
    void put(uint32_t v, unsigned bits) { acc_ |= static_cast<uint64_t>(v) << n_; n_ += bits; while (n_ >= 8) { out_.push_back(uint8_t(acc_)); acc_ >>= 8; n_ -= 8; } }
    void flush() { if (n_) { out_.push_back(uint8_t(acc_)); acc_ = 0; n_ = 0; } }
    std::vector<uint8_t> out_;
private:
    uint64_t acc_ = 0; unsigned n_ = 0;
};
inline size_t encodeDeltaTokenEntity(const TokenEntity* base, const TokenEntity* cur, size_t count, AnchorBitSinkLocal& w) {
    size_t changed = 0;
    for (size_t i = 0; i < count; ++i) {
        uint32_t mask = 0;
        if (cur[i].anim != base[i].anim) { mask |= 1u << 0; }
        if (cur[i].ping != base[i].ping) { mask |= 1u << 1; }
        if (cur[i].tick != base[i].tick) { mask |= 1u << 2; }
        w.put(mask != 0, 1);
        if (!mask) continue;
        ++changed;
        w.put(mask, 3);
        if (mask & (1u << 0)) w.put(static_cast<uint32_t>(cur[i].anim), 32);
        if (mask & (1u << 1)) w.put(static_cast<uint32_t>(cur[i].ping), 32);
        if (mask & (1u << 2)) w.put(static_cast<uint32_t>(cur[i].tick), 8);
    }
    w.flush();
    return changed;
}

// LayerActor: snapshot delta against the last acknowledged baseline, 6 fields, per-entity change mask.
struct LayerActor {
    uint64_t score{};
    uint16_t ping{};
    int32_t lod{};
    uint8_t anim{};
    int32_t mask{};
    uint64_t health{};
};
class AnchorBitSink {
public:
    void put(uint32_t v, unsigned bits) { acc_ |= static_cast<uint64_t>(v) << n_; n_ += bits; while (n_ >= 8) { out_.push_back(uint8_t(acc_)); acc_ >>= 8; n_ -= 8; } }
    void flush() { if (n_) { out_.push_back(uint8_t(acc_)); acc_ = 0; n_ = 0; } }
    std::vector<uint8_t> out_;
private:
    uint64_t acc_ = 0; unsigned n_ = 0;
};
inline size_t encodeDeltaLayerActor(const LayerActor* base, const LayerActor* cur, size_t count, AnchorBitSink& w) {
    size_t changed = 0;
    for (size_t i = 0; i < count; ++i) {
        uint32_t mask = 0;
        if (cur[i].score != base[i].score) { mask |= 1u << 0; }
        if (cur[i].ping != base[i].ping) { mask |= 1u << 1; }
        if (cur[i].lod != base[i].lod) { mask |= 1u << 2; }
        if (cur[i].anim != base[i].anim) { mask |= 1u << 3; }
        if (cur[i].mask != base[i].mask) { mask |= 1u << 4; }
        if (cur[i].health != base[i].health) { mask |= 1u << 5; }
        w.put(mask != 0, 1);
        if (!mask) continue;
        ++changed;
        w.put(mask, 6);
        if (mask & (1u << 0)) w.put(static_cast<uint32_t>(cur[i].score), 32);
        if (mask & (1u << 1)) w.put(static_cast<uint32_t>(cur[i].ping), 4);
        if (mask & (1u << 2)) w.put(static_cast<uint32_t>(cur[i].lod), 32);
        if (mask & (1u << 3)) w.put(static_cast<uint32_t>(cur[i].anim), 8);
        if (mask & (1u << 4)) w.put(static_cast<uint32_t>(cur[i].mask), 16);
        if (mask & (1u << 5)) w.put(static_cast<uint32_t>(cur[i].health), 32);
    }
    w.flush();
    return changed;
}

inline uint32_t hashBatchMixOrdered(const void* data, size_t n, uint32_t seed = 0xD0B683B7u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x52500573u; k = (k << 15) | (k >> 17); k *= 0x3A9FC3A9u;
        h ^= k; h = (h << 12) | (h >> 20); h = h * 5 + 0x0CC25CCCu;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x52500573u; t = (t << 15) | (t >> 17); t *= 0x3A9FC3A9u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

enum class SpanKind : uint16_t {
    Predicted = 0,
    Ready = 4,
    Static = 5,
    Staged = 6,
    Closed = 16,
    Awake = 10,
    Culled = 24,
    Visible = 7,
    Sensor = 8,
    Dynamic = 9,
    Queued = 11,
    Evicted = 12,
    Draining = 13,
    Dirty = 14,
    Occluded = 15,
    None = 17,
    Open = 64,
    Streaming = 68,
    Kinematic = 36,
    Shared = 76,
    Locked = 40,
    Reliable = 21,
    OneShot = 22,
    Authoritative = 46,
    Ordered = 25,
    Resident = 26,
    Interpolated = 27,
    Stalled = 54,
    Pending = 112,
    Sequenced = 29,
    Resolved = 30,
    Clean = 62
};
inline const char* toString(SpanKind v) {
    switch (v) {
        case SpanKind::Predicted: return "Predicted";
        case SpanKind::Ready: return "Ready";
        case SpanKind::Static: return "Static";
        case SpanKind::Staged: return "Staged";
        case SpanKind::Closed: return "Closed";
        case SpanKind::Awake: return "Awake";
        case SpanKind::Culled: return "Culled";
        case SpanKind::Visible: return "Visible";
        case SpanKind::Sensor: return "Sensor";
        case SpanKind::Dynamic: return "Dynamic";
        case SpanKind::Queued: return "Queued";
        case SpanKind::Evicted: return "Evicted";
        case SpanKind::Draining: return "Draining";
        case SpanKind::Dirty: return "Dirty";
        case SpanKind::Occluded: return "Occluded";
        case SpanKind::None: return "None";
        case SpanKind::Open: return "Open";
        case SpanKind::Streaming: return "Streaming";
        case SpanKind::Kinematic: return "Kinematic";
        case SpanKind::Shared: return "Shared";
        case SpanKind::Locked: return "Locked";
        case SpanKind::Reliable: return "Reliable";
        case SpanKind::OneShot: return "OneShot";
        case SpanKind::Authoritative: return "Authoritative";
        case SpanKind::Ordered: return "Ordered";
        case SpanKind::Resident: return "Resident";
        case SpanKind::Interpolated: return "Interpolated";
        case SpanKind::Stalled: return "Stalled";
        case SpanKind::Pending: return "Pending";
        case SpanKind::Sequenced: return "Sequenced";
        case SpanKind::Resolved: return "Resolved";
        case SpanKind::Clean: return "Clean";
    }
    return "?";
}

} // namespace ath::net
