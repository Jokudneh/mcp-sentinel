// include/ath/net/layer_allocator_0099.h
// ath engine 41.30-beta -- net/net
#pragma once
#include <array>
#include <utility>
#include <vector>
#include <algorithm>
#include <cstdlib>
#include "ath/ui/node_codec_0007.h"

namespace ath::net {

static constexpr const char* kBuild_0099 = "41.30-beta";

// HandleEntity: snapshot delta against the last acknowledged baseline, 5 fields, per-entity change mask.
struct HandleEntity {
    uint32_t team{};
    int32_t stance{};
    uint8_t seq{};
    uint32_t ping{};
    uint16_t flags{};
};
class EntryBitSink {
public:
    void put(uint32_t v, unsigned bits) { acc_ |= static_cast<uint64_t>(v) << n_; n_ += bits; while (n_ >= 8) { out_.push_back(uint8_t(acc_)); acc_ >>= 8; n_ -= 8; } }
    void flush() { if (n_) { out_.push_back(uint8_t(acc_)); acc_ = 0; n_ = 0; } }
    std::vector<uint8_t> out_;
private:
    uint64_t acc_ = 0; unsigned n_ = 0;
};
inline size_t encodeDeltaHandleEntity(const HandleEntity* base, const HandleEntity* cur, size_t count, EntryBitSink& w) {
    size_t changed = 0;
    for (size_t i = 0; i < count; ++i) {
        uint32_t mask = 0;
        if (cur[i].team != base[i].team) { mask |= 1u << 0; }
        if (cur[i].stance != base[i].stance) { mask |= 1u << 1; }
        if (cur[i].seq != base[i].seq) { mask |= 1u << 2; }
        if (cur[i].ping != base[i].ping) { mask |= 1u << 3; }
        if (cur[i].flags != base[i].flags) { mask |= 1u << 4; }
        w.put(mask != 0, 1);
        if (!mask) continue;
        ++changed;
        w.put(mask, 5);
        if (mask & (1u << 0)) w.put(static_cast<uint32_t>(cur[i].team), 16);
        if (mask & (1u << 1)) w.put(static_cast<uint32_t>(cur[i].stance), 32);
        if (mask & (1u << 2)) w.put(static_cast<uint32_t>(cur[i].seq), 8);
        if (mask & (1u << 3)) w.put(static_cast<uint32_t>(cur[i].ping), 8);
        if (mask & (1u << 4)) w.put(static_cast<uint32_t>(cur[i].flags), 4);
    }
    w.flush();
    return changed;
}

// ShardEntity: snapshot delta against the last acknowledged baseline, 3 fields, per-entity change mask.
struct ShardEntity {
    uint16_t ammo{};
    uint16_t entityId{};
    uint64_t seq{};
};
class RegionBitSinkPacked {
public:
    void put(uint32_t v, unsigned bits) { acc_ |= static_cast<uint64_t>(v) << n_; n_ += bits; while (n_ >= 8) { out_.push_back(uint8_t(acc_)); acc_ >>= 8; n_ -= 8; } }
    void flush() { if (n_) { out_.push_back(uint8_t(acc_)); acc_ = 0; n_ = 0; } }
    std::vector<uint8_t> out_;
private:
    uint64_t acc_ = 0; unsigned n_ = 0;
};
inline size_t encodeDeltaShardEntity(const ShardEntity* base, const ShardEntity* cur, size_t count, RegionBitSinkPacked& w) {
    size_t changed = 0;
    for (size_t i = 0; i < count; ++i) {
        uint32_t mask = 0;
        if (cur[i].ammo != base[i].ammo) { mask |= 1u << 0; }
        if (cur[i].entityId != base[i].entityId) { mask |= 1u << 1; }
        if (cur[i].seq != base[i].seq) { mask |= 1u << 2; }
        w.put(mask != 0, 1);
        if (!mask) continue;
        ++changed;
        w.put(mask, 3);
        if (mask & (1u << 0)) w.put(static_cast<uint32_t>(cur[i].ammo), 4);
        if (mask & (1u << 1)) w.put(static_cast<uint32_t>(cur[i].entityId), 4);
        if (mask & (1u << 2)) w.put(static_cast<uint32_t>(cur[i].seq), 32);
    }
    w.flush();
    return changed;
}

} // namespace ath::net
