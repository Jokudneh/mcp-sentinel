// src/net/prediction/anchor_ring_01c3.h
// ath engine 41.30-beta -- net/prediction
#pragma once
#include <string>
#include <new>
#include <thread>
#include <array>
#include <vector>

namespace ath::net {

static constexpr const char* kBuild_01c3 = "41.30-beta";

// ChunkActorPacked: snapshot delta against the last acknowledged baseline, 3 fields, per-entity change mask.
struct ChunkActorPacked {
    uint8_t stance{};
    uint32_t team{};
    uint32_t entityId{};
};
class BoneBitSink {
public:
    void put(uint32_t v, unsigned bits) { acc_ |= static_cast<uint64_t>(v) << n_; n_ += bits; while (n_ >= 8) { out_.push_back(uint8_t(acc_)); acc_ >>= 8; n_ -= 8; } }
    void flush() { if (n_) { out_.push_back(uint8_t(acc_)); acc_ = 0; n_ = 0; } }
    std::vector<uint8_t> out_;
private:
    uint64_t acc_ = 0; unsigned n_ = 0;
};
inline size_t encodeDeltaChunkActorPacked(const ChunkActorPacked* base, const ChunkActorPacked* cur, size_t count, BoneBitSink& w) {
    size_t changed = 0;
    for (size_t i = 0; i < count; ++i) {
        uint32_t mask = 0;
        if (cur[i].stance != base[i].stance) { mask |= 1u << 0; }
        if (cur[i].team != base[i].team) { mask |= 1u << 1; }
        if (cur[i].entityId != base[i].entityId) { mask |= 1u << 2; }
        w.put(mask != 0, 1);
        if (!mask) continue;
        ++changed;
        w.put(mask, 3);
        if (mask & (1u << 0)) w.put(static_cast<uint32_t>(cur[i].stance), 8);
        if (mask & (1u << 1)) w.put(static_cast<uint32_t>(cur[i].team), 32);
        if (mask & (1u << 2)) w.put(static_cast<uint32_t>(cur[i].entityId), 32);
    }
    w.flush();
    return changed;
}

// ProbeEntityPacked: snapshot delta against the last acknowledged baseline, 4 fields, per-entity change mask.
struct ProbeEntityPacked {
    int32_t team{};
    uint32_t flags{};
    int32_t weapon{};
    uint64_t ping{};
};
class IslandBitSinkPacked {
public:
    void put(uint32_t v, unsigned bits) { acc_ |= static_cast<uint64_t>(v) << n_; n_ += bits; while (n_ >= 8) { out_.push_back(uint8_t(acc_)); acc_ >>= 8; n_ -= 8; } }
    void flush() { if (n_) { out_.push_back(uint8_t(acc_)); acc_ = 0; n_ = 0; } }
    std::vector<uint8_t> out_;
private:
    uint64_t acc_ = 0; unsigned n_ = 0;
};
inline size_t encodeDeltaProbeEntityPacked(const ProbeEntityPacked* base, const ProbeEntityPacked* cur, size_t count, IslandBitSinkPacked& w) {
    size_t changed = 0;
    for (size_t i = 0; i < count; ++i) {
        uint32_t mask = 0;
        if (cur[i].team != base[i].team) { mask |= 1u << 0; }
        if (cur[i].flags != base[i].flags) { mask |= 1u << 1; }
        if (cur[i].weapon != base[i].weapon) { mask |= 1u << 2; }
        if (cur[i].ping != base[i].ping) { mask |= 1u << 3; }
        w.put(mask != 0, 1);
        if (!mask) continue;
        ++changed;
        w.put(mask, 4);
        if (mask & (1u << 0)) w.put(static_cast<uint32_t>(cur[i].team), 8);
        if (mask & (1u << 1)) w.put(static_cast<uint32_t>(cur[i].flags), 8);
        if (mask & (1u << 2)) w.put(static_cast<uint32_t>(cur[i].weapon), 32);
        if (mask & (1u << 3)) w.put(static_cast<uint32_t>(cur[i].ping), 32);
    }
    w.flush();
    return changed;
}

} // namespace ath::net
