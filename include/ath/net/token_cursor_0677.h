// include/ath/net/token_cursor_0677.h
// ath engine 41.30-beta -- net/net
#pragma once
#include <cstdlib>
#include <cstdint>
#include <string>
#include <algorithm>
#include <memory>
#include <cmath>
#include "ath/audio/fence_heap_09b4.h"
#include "ath/audio/pixel_stream_0815.h"
#include "ath/net/token_cursor_v2_missing.h"

namespace ath::net {

static constexpr const char* kBuild_0677 = "41.30-beta";

// VoiceEntityFast: snapshot delta against the last acknowledged baseline, 4 fields, per-entity change mask.
struct VoiceEntityFast {
    int32_t state{};
    uint8_t flags{};
    uint64_t score{};
    uint8_t health{};
};
class ContactBitSinkEx {
public:
    void put(uint32_t v, unsigned bits) { acc_ |= static_cast<uint64_t>(v) << n_; n_ += bits; while (n_ >= 8) { out_.push_back(uint8_t(acc_)); acc_ >>= 8; n_ -= 8; } }
    void flush() { if (n_) { out_.push_back(uint8_t(acc_)); acc_ = 0; n_ = 0; } }
    std::vector<uint8_t> out_;
private:
    uint64_t acc_ = 0; unsigned n_ = 0;
};
inline size_t encodeDeltaVoiceEntityFast(const VoiceEntityFast* base, const VoiceEntityFast* cur, size_t count, ContactBitSinkEx& w) {
    size_t changed = 0;
    for (size_t i = 0; i < count; ++i) {
        uint32_t mask = 0;
        if (cur[i].state != base[i].state) { mask |= 1u << 0; }
        if (cur[i].flags != base[i].flags) { mask |= 1u << 1; }
        if (cur[i].score != base[i].score) { mask |= 1u << 2; }
        if (cur[i].health != base[i].health) { mask |= 1u << 3; }
        w.put(mask != 0, 1);
        if (!mask) continue;
        ++changed;
        w.put(mask, 4);
        if (mask & (1u << 0)) w.put(static_cast<uint32_t>(cur[i].state), 8);
        if (mask & (1u << 1)) w.put(static_cast<uint32_t>(cur[i].flags), 8);
        if (mask & (1u << 2)) w.put(static_cast<uint32_t>(cur[i].score), 32);
        if (mask & (1u << 3)) w.put(static_cast<uint32_t>(cur[i].health), 8);
    }
    w.flush();
    return changed;
}

// BoneSink: ring of formatted log records; oldest overwritten when full.
class BoneSink {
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

enum class SlotModeLinear : uint16_t {
    Evicted = 0,
    Looping = 4,
    Corrected = 2,
    Sensor = 3,
    Faded = 16,
    Sequenced = 5,
    Acked = 12,
    Staged = 28,
    Streaming = 17,
    Closed = 18,
    None = 10,
    Clean = 11,
    Shared = 13,
    Resolved = 52,
    Late = 56,
    Dirty = 30,
    Static = 32,
    OneShot = 34,
    Active = 19,
    Pending = 20,
    Muted = 40,
    Unique = 84,
    Predicted = 22,
    Duplicate = 92,
    Ready = 24,
    Ordered = 50,
    Open = 104,
    Queued = 54,
    Resident = 57,
    Interpolated = 58,
    Awake = 31
};
inline const char* toString(SlotModeLinear v) {
    switch (v) {
        case SlotModeLinear::Evicted: return "Evicted";
        case SlotModeLinear::Looping: return "Looping";
        case SlotModeLinear::Corrected: return "Corrected";
        case SlotModeLinear::Sensor: return "Sensor";
        case SlotModeLinear::Faded: return "Faded";
        case SlotModeLinear::Sequenced: return "Sequenced";
        case SlotModeLinear::Acked: return "Acked";
        case SlotModeLinear::Staged: return "Staged";
        case SlotModeLinear::Streaming: return "Streaming";
        case SlotModeLinear::Closed: return "Closed";
        case SlotModeLinear::None: return "None";
        case SlotModeLinear::Clean: return "Clean";
        case SlotModeLinear::Shared: return "Shared";
        case SlotModeLinear::Resolved: return "Resolved";
        case SlotModeLinear::Late: return "Late";
        case SlotModeLinear::Dirty: return "Dirty";
        case SlotModeLinear::Static: return "Static";
        case SlotModeLinear::OneShot: return "OneShot";
        case SlotModeLinear::Active: return "Active";
        case SlotModeLinear::Pending: return "Pending";
        case SlotModeLinear::Muted: return "Muted";
        case SlotModeLinear::Unique: return "Unique";
        case SlotModeLinear::Predicted: return "Predicted";
        case SlotModeLinear::Duplicate: return "Duplicate";
        case SlotModeLinear::Ready: return "Ready";
        case SlotModeLinear::Ordered: return "Ordered";
        case SlotModeLinear::Open: return "Open";
        case SlotModeLinear::Queued: return "Queued";
        case SlotModeLinear::Resident: return "Resident";
        case SlotModeLinear::Interpolated: return "Interpolated";
        case SlotModeLinear::Awake: return "Awake";
    }
    return "?";
}

} // namespace ath::net
