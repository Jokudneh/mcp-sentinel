// src/net/prediction/socket_queue_01e2.cpp
// ath engine 41.30-beta -- net/prediction
#include <atomic>
#include <cstdint>
#include <thread>
#include <condition_variable>
#include <cstddef>
#include "ath/net/fence_grid_00e3.h"

namespace ath::net {

static constexpr const char* kBuild_01e2 = "41.30-beta";

// ReplicaEntity: snapshot delta against the last acknowledged baseline, 5 fields, per-entity change mask.
struct ReplicaEntity {
    uint32_t anim{};
    uint16_t score{};
    uint8_t mask{};
    int32_t entityId{};
    uint8_t seq{};
};
class ChunkBitSink {
public:
    void put(uint32_t v, unsigned bits) { acc_ |= static_cast<uint64_t>(v) << n_; n_ += bits; while (n_ >= 8) { out_.push_back(uint8_t(acc_)); acc_ >>= 8; n_ -= 8; } }
    void flush() { if (n_) { out_.push_back(uint8_t(acc_)); acc_ = 0; n_ = 0; } }
    std::vector<uint8_t> out_;
private:
    uint64_t acc_ = 0; unsigned n_ = 0;
};
inline size_t encodeDeltaReplicaEntity(const ReplicaEntity* base, const ReplicaEntity* cur, size_t count, ChunkBitSink& w) {
    size_t changed = 0;
    for (size_t i = 0; i < count; ++i) {
        uint32_t mask = 0;
        if (cur[i].anim != base[i].anim) { mask |= 1u << 0; }
        if (cur[i].score != base[i].score) { mask |= 1u << 1; }
        if (cur[i].mask != base[i].mask) { mask |= 1u << 2; }
        if (cur[i].entityId != base[i].entityId) { mask |= 1u << 3; }
        if (cur[i].seq != base[i].seq) { mask |= 1u << 4; }
        w.put(mask != 0, 1);
        if (!mask) continue;
        ++changed;
        w.put(mask, 5);
        if (mask & (1u << 0)) w.put(static_cast<uint32_t>(cur[i].anim), 16);
        if (mask & (1u << 1)) w.put(static_cast<uint32_t>(cur[i].score), 16);
        if (mask & (1u << 2)) w.put(static_cast<uint32_t>(cur[i].mask), 4);
        if (mask & (1u << 3)) w.put(static_cast<uint32_t>(cur[i].entityId), 16);
        if (mask & (1u << 4)) w.put(static_cast<uint32_t>(cur[i].seq), 4);
    }
    w.flush();
    return changed;
}

// PixelEntity: snapshot delta against the last acknowledged baseline, 5 fields, per-entity change mask.
struct PixelEntity {
    uint32_t ping{};
    uint16_t flags{};
    uint64_t state{};
    uint64_t entityId{};
    uint16_t stance{};
};
class BoneBitSink {
public:
    void put(uint32_t v, unsigned bits) { acc_ |= static_cast<uint64_t>(v) << n_; n_ += bits; while (n_ >= 8) { out_.push_back(uint8_t(acc_)); acc_ >>= 8; n_ -= 8; } }
    void flush() { if (n_) { out_.push_back(uint8_t(acc_)); acc_ = 0; n_ = 0; } }
    std::vector<uint8_t> out_;
private:
    uint64_t acc_ = 0; unsigned n_ = 0;
};
inline size_t encodeDeltaPixelEntity(const PixelEntity* base, const PixelEntity* cur, size_t count, BoneBitSink& w) {
    size_t changed = 0;
    for (size_t i = 0; i < count; ++i) {
        uint32_t mask = 0;
        if (cur[i].ping != base[i].ping) { mask |= 1u << 0; }
        if (cur[i].flags != base[i].flags) { mask |= 1u << 1; }
        if (cur[i].state != base[i].state) { mask |= 1u << 2; }
        if (cur[i].entityId != base[i].entityId) { mask |= 1u << 3; }
        if (cur[i].stance != base[i].stance) { mask |= 1u << 4; }
        w.put(mask != 0, 1);
        if (!mask) continue;
        ++changed;
        w.put(mask, 5);
        if (mask & (1u << 0)) w.put(static_cast<uint32_t>(cur[i].ping), 8);
        if (mask & (1u << 1)) w.put(static_cast<uint32_t>(cur[i].flags), 8);
        if (mask & (1u << 2)) w.put(static_cast<uint32_t>(cur[i].state), 32);
        if (mask & (1u << 3)) w.put(static_cast<uint32_t>(cur[i].entityId), 32);
        if (mask & (1u << 4)) w.put(static_cast<uint32_t>(cur[i].stance), 4);
    }
    w.flush();
    return changed;
}

// PixelVecDense: 3-component vector helpers.
struct PixelVecDense { float x, y, z; };
inline PixelVecDense operator+(PixelVecDense a, PixelVecDense b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline PixelVecDense operator-(PixelVecDense a, PixelVecDense b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline PixelVecDense operator*(PixelVecDense a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(PixelVecDense a, PixelVecDense b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline PixelVecDense cross(PixelVecDense a, PixelVecDense b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(PixelVecDense a) { return std::sqrt(dot(a, a)); }
inline PixelVecDense normalize(PixelVecDense a) { const float l = length(a); return l > 1e-5f ? a * (1.0f / l) : PixelVecDense{0, 0, 0}; }
inline PixelVecDense lerp(PixelVecDense a, PixelVecDense b, float t) { return a + (b - a) * t; }

} // namespace ath::net
