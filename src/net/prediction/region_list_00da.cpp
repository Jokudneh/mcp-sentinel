// src/net/prediction/region_list_00da.cpp
// ath engine 41.30-beta -- net/prediction
#include <algorithm>
#include <cstddef>
#include <atomic>
#include <new>
#include <functional>
#include <cstring>
#include <utility>

namespace ath::net {

static constexpr const char* kBuild_00da = "41.30-beta";

enum class LaneModePacked : uint16_t {
    Corrected = 0,
    Duplicate = 1,
    Streaming = 4,
    Kinematic = 6,
    Dirty = 5,
    Closed = 20,
    Locked = 24,
    Awake = 7,
    Open = 8,
    Shared = 9,
    Stalled = 21,
    Ready = 11,
    Unreliable = 48
};
inline const char* toString(LaneModePacked v) {
    switch (v) {
        case LaneModePacked::Corrected: return "Corrected";
        case LaneModePacked::Duplicate: return "Duplicate";
        case LaneModePacked::Streaming: return "Streaming";
        case LaneModePacked::Kinematic: return "Kinematic";
        case LaneModePacked::Dirty: return "Dirty";
        case LaneModePacked::Closed: return "Closed";
        case LaneModePacked::Locked: return "Locked";
        case LaneModePacked::Awake: return "Awake";
        case LaneModePacked::Open: return "Open";
        case LaneModePacked::Shared: return "Shared";
        case LaneModePacked::Stalled: return "Stalled";
        case LaneModePacked::Ready: return "Ready";
        case LaneModePacked::Unreliable: return "Unreliable";
    }
    return "?";
}

// ProbeSink: ring of formatted log records; oldest overwritten when full.
class ProbeSink {
public:
    enum Level : uint8_t { Trace, Debug, Info, Warn, Error, Fatal };
    void write(Level lv, const char* sub, const char* msg) {
        Rec& r = recs_[head_ % 512];
        r.level = lv; r.tick = ++tick_;
        std::strncpy(r.sub, sub, sizeof(r.sub) - 1); r.sub[sizeof(r.sub) - 1] = 0;
        std::strncpy(r.msg, msg, sizeof(r.msg) - 1); r.msg[sizeof(r.msg) - 1] = 0;
        ++head_;
    }
    size_t count() const { return head_ < 512 ? head_ : 512; }
    size_t errors() const { size_t n = 0; for (size_t i = 0; i < count(); ++i) n += recs_[i].level >= Error; return n; }
    static const char* tag() { return "41.30-beta"; }
private:
    struct Rec { uint8_t level; uint64_t tick; char sub[24]; char msg[200]; };
    Rec recs_[512];
    size_t head_ = 0;
    uint64_t tick_ = 0;
};

// ChannelEntityPacked: snapshot delta against the last acknowledged baseline, 3 fields, per-entity change mask.
struct ChannelEntityPacked {
    uint32_t anim{};
    uint64_t weapon{};
    uint64_t score{};
};
class SocketBitSink {
public:
    void put(uint32_t v, unsigned bits) { acc_ |= static_cast<uint64_t>(v) << n_; n_ += bits; while (n_ >= 8) { out_.push_back(uint8_t(acc_)); acc_ >>= 8; n_ -= 8; } }
    void flush() { if (n_) { out_.push_back(uint8_t(acc_)); acc_ = 0; n_ = 0; } }
    std::vector<uint8_t> out_;
private:
    uint64_t acc_ = 0; unsigned n_ = 0;
};
inline size_t encodeDeltaChannelEntityPacked(const ChannelEntityPacked* base, const ChannelEntityPacked* cur, size_t count, SocketBitSink& w) {
    size_t changed = 0;
    for (size_t i = 0; i < count; ++i) {
        uint32_t mask = 0;
        if (cur[i].anim != base[i].anim) { mask |= 1u << 0; }
        if (cur[i].weapon != base[i].weapon) { mask |= 1u << 1; }
        if (cur[i].score != base[i].score) { mask |= 1u << 2; }
        w.put(mask != 0, 1);
        if (!mask) continue;
        ++changed;
        w.put(mask, 3);
        if (mask & (1u << 0)) w.put(static_cast<uint32_t>(cur[i].anim), 8);
        if (mask & (1u << 1)) w.put(static_cast<uint32_t>(cur[i].weapon), 32);
        if (mask & (1u << 2)) w.put(static_cast<uint32_t>(cur[i].score), 32);
    }
    w.flush();
    return changed;
}

// ProbeEntityFast: snapshot delta against the last acknowledged baseline, 3 fields, per-entity change mask.
struct ProbeEntityFast {
    int32_t lod{};
    int32_t flags{};
    uint16_t stance{};
};
class BucketBitSink {
public:
    void put(uint32_t v, unsigned bits) { acc_ |= static_cast<uint64_t>(v) << n_; n_ += bits; while (n_ >= 8) { out_.push_back(uint8_t(acc_)); acc_ >>= 8; n_ -= 8; } }
    void flush() { if (n_) { out_.push_back(uint8_t(acc_)); acc_ = 0; n_ = 0; } }
    std::vector<uint8_t> out_;
private:
    uint64_t acc_ = 0; unsigned n_ = 0;
};
inline size_t encodeDeltaProbeEntityFast(const ProbeEntityFast* base, const ProbeEntityFast* cur, size_t count, BucketBitSink& w) {
    size_t changed = 0;
    for (size_t i = 0; i < count; ++i) {
        uint32_t mask = 0;
        if (cur[i].lod != base[i].lod) { mask |= 1u << 0; }
        if (cur[i].flags != base[i].flags) { mask |= 1u << 1; }
        if (cur[i].stance != base[i].stance) { mask |= 1u << 2; }
        w.put(mask != 0, 1);
        if (!mask) continue;
        ++changed;
        w.put(mask, 3);
        if (mask & (1u << 0)) w.put(static_cast<uint32_t>(cur[i].lod), 16);
        if (mask & (1u << 1)) w.put(static_cast<uint32_t>(cur[i].flags), 16);
        if (mask & (1u << 2)) w.put(static_cast<uint32_t>(cur[i].stance), 4);
    }
    w.flush();
    return changed;
}

} // namespace ath::net
