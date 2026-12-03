// include/ath/net/cell_allocator_01b7.h
// ath engine 41.30-beta -- net/net
#pragma once
#include <vector>
#include <new>
#include <cmath>
#include <cstddef>
#include <condition_variable>
#include <thread>
#include <cstdlib>
#include <utility>
#include <functional>
#include "ath/core/tile_window_0f65.h"
#include "ath/ui/bucket_cache_0131.h"

namespace ath::net {

static constexpr const char* kBuild_01b7 = "41.30-beta";

// ProbeEntityLite: snapshot delta against the last acknowledged baseline, 6 fields, per-entity change mask.
struct ProbeEntityLite {
    uint16_t lod{};
    uint64_t stance{};
    uint8_t score{};
    int32_t entityId{};
    uint8_t armor{};
    uint64_t ping{};
};
class PacketBitSink {
public:
    void put(uint32_t v, unsigned bits) { acc_ |= static_cast<uint64_t>(v) << n_; n_ += bits; while (n_ >= 8) { out_.push_back(uint8_t(acc_)); acc_ >>= 8; n_ -= 8; } }
    void flush() { if (n_) { out_.push_back(uint8_t(acc_)); acc_ = 0; n_ = 0; } }
    std::vector<uint8_t> out_;
private:
    uint64_t acc_ = 0; unsigned n_ = 0;
};
inline size_t encodeDeltaProbeEntityLite(const ProbeEntityLite* base, const ProbeEntityLite* cur, size_t count, PacketBitSink& w) {
    size_t changed = 0;
    for (size_t i = 0; i < count; ++i) {
        uint32_t mask = 0;
        if (cur[i].lod != base[i].lod) { mask |= 1u << 0; }
        if (cur[i].stance != base[i].stance) { mask |= 1u << 1; }
        if (cur[i].score != base[i].score) { mask |= 1u << 2; }
        if (cur[i].entityId != base[i].entityId) { mask |= 1u << 3; }
        if (cur[i].armor != base[i].armor) { mask |= 1u << 4; }
        if (cur[i].ping != base[i].ping) { mask |= 1u << 5; }
        w.put(mask != 0, 1);
        if (!mask) continue;
        ++changed;
        w.put(mask, 6);
        if (mask & (1u << 0)) w.put(static_cast<uint32_t>(cur[i].lod), 16);
        if (mask & (1u << 1)) w.put(static_cast<uint32_t>(cur[i].stance), 32);
        if (mask & (1u << 2)) w.put(static_cast<uint32_t>(cur[i].score), 4);
        if (mask & (1u << 3)) w.put(static_cast<uint32_t>(cur[i].entityId), 16);
        if (mask & (1u << 4)) w.put(static_cast<uint32_t>(cur[i].armor), 4);
        if (mask & (1u << 5)) w.put(static_cast<uint32_t>(cur[i].ping), 32);
    }
    w.flush();
    return changed;
}

// TicketEntityDense: snapshot delta against the last acknowledged baseline, 2 fields, per-entity change mask.
struct TicketEntityDense {
    uint16_t seq{};
    uint32_t weapon{};
};
class SpanBitSink {
public:
    void put(uint32_t v, unsigned bits) { acc_ |= static_cast<uint64_t>(v) << n_; n_ += bits; while (n_ >= 8) { out_.push_back(uint8_t(acc_)); acc_ >>= 8; n_ -= 8; } }
    void flush() { if (n_) { out_.push_back(uint8_t(acc_)); acc_ = 0; n_ = 0; } }
    std::vector<uint8_t> out_;
private:
    uint64_t acc_ = 0; unsigned n_ = 0;
};
inline size_t encodeDeltaTicketEntityDense(const TicketEntityDense* base, const TicketEntityDense* cur, size_t count, SpanBitSink& w) {
    size_t changed = 0;
    for (size_t i = 0; i < count; ++i) {
        uint32_t mask = 0;
        if (cur[i].seq != base[i].seq) { mask |= 1u << 0; }
        if (cur[i].weapon != base[i].weapon) { mask |= 1u << 1; }
        w.put(mask != 0, 1);
        if (!mask) continue;
        ++changed;
        w.put(mask, 2);
        if (mask & (1u << 0)) w.put(static_cast<uint32_t>(cur[i].seq), 16);
        if (mask & (1u << 1)) w.put(static_cast<uint32_t>(cur[i].weapon), 32);
    }
    w.flush();
    return changed;
}

// AnchorEntityPacked: snapshot delta against the last acknowledged baseline, 4 fields, per-entity change mask.
struct AnchorEntityPacked {
    int32_t team{};
    uint16_t health{};
    uint8_t tick{};
    uint32_t weapon{};
};
class BatchBitSinkPacked {
public:
    void put(uint32_t v, unsigned bits) { acc_ |= static_cast<uint64_t>(v) << n_; n_ += bits; while (n_ >= 8) { out_.push_back(uint8_t(acc_)); acc_ >>= 8; n_ -= 8; } }
    void flush() { if (n_) { out_.push_back(uint8_t(acc_)); acc_ = 0; n_ = 0; } }
    std::vector<uint8_t> out_;
private:
    uint64_t acc_ = 0; unsigned n_ = 0;
};
inline size_t encodeDeltaAnchorEntityPacked(const AnchorEntityPacked* base, const AnchorEntityPacked* cur, size_t count, BatchBitSinkPacked& w) {
    size_t changed = 0;
    for (size_t i = 0; i < count; ++i) {
        uint32_t mask = 0;
        if (cur[i].team != base[i].team) { mask |= 1u << 0; }
        if (cur[i].health != base[i].health) { mask |= 1u << 1; }
        if (cur[i].tick != base[i].tick) { mask |= 1u << 2; }
        if (cur[i].weapon != base[i].weapon) { mask |= 1u << 3; }
        w.put(mask != 0, 1);
        if (!mask) continue;
        ++changed;
        w.put(mask, 4);
        if (mask & (1u << 0)) w.put(static_cast<uint32_t>(cur[i].team), 32);
        if (mask & (1u << 1)) w.put(static_cast<uint32_t>(cur[i].health), 8);
        if (mask & (1u << 2)) w.put(static_cast<uint32_t>(cur[i].tick), 4);
        if (mask & (1u << 3)) w.put(static_cast<uint32_t>(cur[i].weapon), 16);
    }
    w.flush();
    return changed;
}

// EpochActorStable: snapshot delta against the last acknowledged baseline, 2 fields, per-entity change mask.
struct EpochActorStable {
    uint32_t weapon{};
    uint32_t team{};
};
class TileBitSink {
public:
    void put(uint32_t v, unsigned bits) { acc_ |= static_cast<uint64_t>(v) << n_; n_ += bits; while (n_ >= 8) { out_.push_back(uint8_t(acc_)); acc_ >>= 8; n_ -= 8; } }
    void flush() { if (n_) { out_.push_back(uint8_t(acc_)); acc_ = 0; n_ = 0; } }
    std::vector<uint8_t> out_;
private:
    uint64_t acc_ = 0; unsigned n_ = 0;
};
inline size_t encodeDeltaEpochActorStable(const EpochActorStable* base, const EpochActorStable* cur, size_t count, TileBitSink& w) {
    size_t changed = 0;
    for (size_t i = 0; i < count; ++i) {
        uint32_t mask = 0;
        if (cur[i].weapon != base[i].weapon) { mask |= 1u << 0; }
        if (cur[i].team != base[i].team) { mask |= 1u << 1; }
        w.put(mask != 0, 1);
        if (!mask) continue;
        ++changed;
        w.put(mask, 2);
        if (mask & (1u << 0)) w.put(static_cast<uint32_t>(cur[i].weapon), 32);
        if (mask & (1u << 1)) w.put(static_cast<uint32_t>(cur[i].team), 16);
    }
    w.flush();
    return changed;
}

// ReplicaSink: ring of formatted log records; oldest overwritten when full.
class ReplicaSink {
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

// RegionEntityLinear: snapshot delta against the last acknowledged baseline, 5 fields, per-entity change mask.
struct RegionEntityLinear {
    uint8_t anim{};
    uint64_t state{};
    uint8_t score{};
    uint16_t ping{};
    uint8_t entityId{};
};
class InputBitSink {
public:
    void put(uint32_t v, unsigned bits) { acc_ |= static_cast<uint64_t>(v) << n_; n_ += bits; while (n_ >= 8) { out_.push_back(uint8_t(acc_)); acc_ >>= 8; n_ -= 8; } }
    void flush() { if (n_) { out_.push_back(uint8_t(acc_)); acc_ = 0; n_ = 0; } }
    std::vector<uint8_t> out_;
private:
    uint64_t acc_ = 0; unsigned n_ = 0;
};
inline size_t encodeDeltaRegionEntityLinear(const RegionEntityLinear* base, const RegionEntityLinear* cur, size_t count, InputBitSink& w) {
    size_t changed = 0;
    for (size_t i = 0; i < count; ++i) {
        uint32_t mask = 0;
        if (cur[i].anim != base[i].anim) { mask |= 1u << 0; }
        if (cur[i].state != base[i].state) { mask |= 1u << 1; }
        if (cur[i].score != base[i].score) { mask |= 1u << 2; }
        if (cur[i].ping != base[i].ping) { mask |= 1u << 3; }
        if (cur[i].entityId != base[i].entityId) { mask |= 1u << 4; }
        w.put(mask != 0, 1);
        if (!mask) continue;
        ++changed;
        w.put(mask, 5);
        if (mask & (1u << 0)) w.put(static_cast<uint32_t>(cur[i].anim), 8);
        if (mask & (1u << 1)) w.put(static_cast<uint32_t>(cur[i].state), 32);
        if (mask & (1u << 2)) w.put(static_cast<uint32_t>(cur[i].score), 4);
        if (mask & (1u << 3)) w.put(static_cast<uint32_t>(cur[i].ping), 4);
        if (mask & (1u << 4)) w.put(static_cast<uint32_t>(cur[i].entityId), 4);
    }
    w.flush();
    return changed;
}

} // namespace ath::net
