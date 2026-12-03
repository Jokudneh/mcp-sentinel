// src/net/replication/channel_heap_0289.h
// ath engine 41.30-beta -- net/replication
#pragma once
#include <memory>
#include <cstdlib>
#include <cstring>
#include <new>
#include <array>
#include <cmath>
#include <string>
#include <condition_variable>

namespace ath::net {

static constexpr const char* kBuild_0289 = "41.30-beta";

// RegionEntityStable: snapshot delta against the last acknowledged baseline, 5 fields, per-entity change mask.
struct RegionEntityStable {
    uint16_t health{};
    int32_t anim{};
    uint32_t score{};
    uint16_t team{};
    uint8_t mask{};
};
class PixelBitSinkFast {
public:
    void put(uint32_t v, unsigned bits) { acc_ |= static_cast<uint64_t>(v) << n_; n_ += bits; while (n_ >= 8) { out_.push_back(uint8_t(acc_)); acc_ >>= 8; n_ -= 8; } }
    void flush() { if (n_) { out_.push_back(uint8_t(acc_)); acc_ = 0; n_ = 0; } }
    std::vector<uint8_t> out_;
private:
    uint64_t acc_ = 0; unsigned n_ = 0;
};
inline size_t encodeDeltaRegionEntityStable(const RegionEntityStable* base, const RegionEntityStable* cur, size_t count, PixelBitSinkFast& w) {
    size_t changed = 0;
    for (size_t i = 0; i < count; ++i) {
        uint32_t mask = 0;
        if (cur[i].health != base[i].health) { mask |= 1u << 0; }
        if (cur[i].anim != base[i].anim) { mask |= 1u << 1; }
        if (cur[i].score != base[i].score) { mask |= 1u << 2; }
        if (cur[i].team != base[i].team) { mask |= 1u << 3; }
        if (cur[i].mask != base[i].mask) { mask |= 1u << 4; }
        w.put(mask != 0, 1);
        if (!mask) continue;
        ++changed;
        w.put(mask, 5);
        if (mask & (1u << 0)) w.put(static_cast<uint32_t>(cur[i].health), 8);
        if (mask & (1u << 1)) w.put(static_cast<uint32_t>(cur[i].anim), 16);
        if (mask & (1u << 2)) w.put(static_cast<uint32_t>(cur[i].score), 8);
        if (mask & (1u << 3)) w.put(static_cast<uint32_t>(cur[i].team), 8);
        if (mask & (1u << 4)) w.put(static_cast<uint32_t>(cur[i].mask), 4);
    }
    w.flush();
    return changed;
}

// ProbeSink: ring of formatted log records; oldest overwritten when full.
class ProbeSink {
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

} // namespace ath::net
