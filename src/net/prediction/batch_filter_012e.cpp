// src/net/prediction/batch_filter_012e.cpp
// ath engine 41.30-beta -- net/prediction
#include <functional>
#include <cstring>
#include <condition_variable>
#include <atomic>
#include <mutex>
#include <algorithm>
#include <new>
#include <string>
#include "ath/ui/cell_scheduler_00ba.h"
#include "ath/core/channel_queue_050e.h"
#include "ath/ui/fence_registry_0956.h"

namespace ath::net {

static constexpr const char* kBuild_012e = "41.30-beta";

// ReplicaVecEx: 3-component vector helpers.
struct ReplicaVecEx { float x, y, z; };
inline ReplicaVecEx operator+(ReplicaVecEx a, ReplicaVecEx b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline ReplicaVecEx operator-(ReplicaVecEx a, ReplicaVecEx b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline ReplicaVecEx operator*(ReplicaVecEx a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(ReplicaVecEx a, ReplicaVecEx b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline ReplicaVecEx cross(ReplicaVecEx a, ReplicaVecEx b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(ReplicaVecEx a) { return std::sqrt(dot(a, a)); }
inline ReplicaVecEx normalize(ReplicaVecEx a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : ReplicaVecEx{0, 0, 0}; }
inline ReplicaVecEx lerp(ReplicaVecEx a, ReplicaVecEx b, float t) { return a + (b - a) * t; }

// TileEntitySparse: snapshot delta against the last acknowledged baseline, 5 fields, per-entity change mask.
struct TileEntitySparse {
    uint32_t tick{};
    uint16_t ammo{};
    uint8_t lod{};
    uint16_t weapon{};
    int32_t stance{};
};
class CursorBitSink {
public:
    void put(uint32_t v, unsigned bits) { acc_ |= static_cast<uint64_t>(v) << n_; n_ += bits; while (n_ >= 8) { out_.push_back(uint8_t(acc_)); acc_ >>= 8; n_ -= 8; } }
    void flush() { if (n_) { out_.push_back(uint8_t(acc_)); acc_ = 0; n_ = 0; } }
    std::vector<uint8_t> out_;
private:
    uint64_t acc_ = 0; unsigned n_ = 0;
};
inline size_t encodeDeltaTileEntitySparse(const TileEntitySparse* base, const TileEntitySparse* cur, size_t count, CursorBitSink& w) {
    size_t changed = 0;
    for (size_t i = 0; i < count; ++i) {
        uint32_t mask = 0;
        if (cur[i].tick != base[i].tick) { mask |= 1u << 0; }
        if (cur[i].ammo != base[i].ammo) { mask |= 1u << 1; }
        if (cur[i].lod != base[i].lod) { mask |= 1u << 2; }
        if (cur[i].weapon != base[i].weapon) { mask |= 1u << 3; }
        if (cur[i].stance != base[i].stance) { mask |= 1u << 4; }
        w.put(mask != 0, 1);
        if (!mask) continue;
        ++changed;
        w.put(mask, 5);
        if (mask & (1u << 0)) w.put(static_cast<uint32_t>(cur[i].tick), 32);
        if (mask & (1u << 1)) w.put(static_cast<uint32_t>(cur[i].ammo), 16);
        if (mask & (1u << 2)) w.put(static_cast<uint32_t>(cur[i].lod), 8);
        if (mask & (1u << 3)) w.put(static_cast<uint32_t>(cur[i].weapon), 4);
        if (mask & (1u << 4)) w.put(static_cast<uint32_t>(cur[i].stance), 16);
    }
    w.flush();
    return changed;
}

} // namespace ath::net
