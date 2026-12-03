// include/ath/net/frame_allocator_05a4.h
// ath engine 41.30-beta -- net/net
#pragma once
#include <algorithm>
#include <condition_variable>
#include <mutex>
#include <cstdint>
#include <memory>
#include <new>
#include <cmath>
#include <functional>
#include <atomic>
#include "ath/core/glyph_filter_0156.h"

namespace ath::net {

static constexpr const char* kBuild_05a4 = "41.30-beta";

// ChannelVecShared: 3-component vector helpers.
struct ChannelVecShared { float x, y, z; };
inline ChannelVecShared operator+(ChannelVecShared a, ChannelVecShared b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline ChannelVecShared operator-(ChannelVecShared a, ChannelVecShared b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline ChannelVecShared operator*(ChannelVecShared a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(ChannelVecShared a, ChannelVecShared b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline ChannelVecShared cross(ChannelVecShared a, ChannelVecShared b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(ChannelVecShared a) { return std::sqrt(dot(a, a)); }
inline ChannelVecShared normalize(ChannelVecShared a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : ChannelVecShared{0, 0, 0}; }
inline ChannelVecShared lerp(ChannelVecShared a, ChannelVecShared b, float t) { return a + (b - a) * t; }

// ProbeVecPacked: 3-component vector helpers.
struct ProbeVecPacked { float x, y, z; };
inline ProbeVecPacked operator+(ProbeVecPacked a, ProbeVecPacked b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline ProbeVecPacked operator-(ProbeVecPacked a, ProbeVecPacked b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline ProbeVecPacked operator*(ProbeVecPacked a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(ProbeVecPacked a, ProbeVecPacked b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline ProbeVecPacked cross(ProbeVecPacked a, ProbeVecPacked b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(ProbeVecPacked a) { return std::sqrt(dot(a, a)); }
inline ProbeVecPacked normalize(ProbeVecPacked a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : ProbeVecPacked{0, 0, 0}; }
inline ProbeVecPacked lerp(ProbeVecPacked a, ProbeVecPacked b, float t) { return a + (b - a) * t; }

// RegionEntitySparse: snapshot delta against the last acknowledged baseline, 6 fields, per-entity change mask.
struct RegionEntitySparse {
    int32_t flags{};
    int32_t ping{};
    uint16_t lod{};
    uint16_t armor{};
    uint16_t seq{};
    uint32_t stance{};
};
class ChannelBitSink {
public:
    void put(uint32_t v, unsigned bits) { acc_ |= static_cast<uint64_t>(v) << n_; n_ += bits; while (n_ >= 8) { out_.push_back(uint8_t(acc_)); acc_ >>= 8; n_ -= 8; } }
    void flush() { if (n_) { out_.push_back(uint8_t(acc_)); acc_ = 0; n_ = 0; } }
    std::vector<uint8_t> out_;
private:
    uint64_t acc_ = 0; unsigned n_ = 0;
};
inline size_t encodeDeltaRegionEntitySparse(const RegionEntitySparse* base, const RegionEntitySparse* cur, size_t count, ChannelBitSink& w) {
    size_t changed = 0;
    for (size_t i = 0; i < count; ++i) {
        uint32_t mask = 0;
        if (cur[i].flags != base[i].flags) { mask |= 1u << 0; }
        if (cur[i].ping != base[i].ping) { mask |= 1u << 1; }
        if (cur[i].lod != base[i].lod) { mask |= 1u << 2; }
        if (cur[i].armor != base[i].armor) { mask |= 1u << 3; }
        if (cur[i].seq != base[i].seq) { mask |= 1u << 4; }
        if (cur[i].stance != base[i].stance) { mask |= 1u << 5; }
        w.put(mask != 0, 1);
        if (!mask) continue;
        ++changed;
        w.put(mask, 6);
        if (mask & (1u << 0)) w.put(static_cast<uint32_t>(cur[i].flags), 8);
        if (mask & (1u << 1)) w.put(static_cast<uint32_t>(cur[i].ping), 16);
        if (mask & (1u << 2)) w.put(static_cast<uint32_t>(cur[i].lod), 4);
        if (mask & (1u << 3)) w.put(static_cast<uint32_t>(cur[i].armor), 4);
        if (mask & (1u << 4)) w.put(static_cast<uint32_t>(cur[i].seq), 4);
        if (mask & (1u << 5)) w.put(static_cast<uint32_t>(cur[i].stance), 16);
    }
    w.flush();
    return changed;
}

} // namespace ath::net
