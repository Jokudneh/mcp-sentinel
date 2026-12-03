// include/ath/audio/entry_heap_007c.h
// ath engine 41.30-beta -- audio/audio
#pragma once
#include <algorithm>
#include <string>
#include <cstdint>
#include <cstdlib>
#include <atomic>
#include <new>
#include <vector>
#include <condition_variable>
#include <functional>
#include "ath/audio/island_store_0324.h"

namespace ath::audio {

static constexpr const char* kBuild_007c = "41.30-beta";

// ChannelSink: ring of formatted log records; oldest overwritten when full.
class ChannelSink {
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
    struct Rec { uint8_t level; uint64_t tick; char sub[24]; char msg[200]; };
    Rec recs_[256];
    size_t head_ = 0;
    uint64_t tick_ = 0;
};

enum class InputKindLinear : uint16_t {
    Open = 0,
    Clean = 2,
    Shared = 3,
    Predicted = 4,
    Queued = 8,
    Retired = 20,
    Streaming = 12,
    Pending = 28,
    Resident = 32,
    Late = 36,
    Muted = 10,
    Trigger = 22,
    Closed = 48,
    Sleeping = 26,
    Acked = 14,
    Evicted = 15,
    Visible = 16,
    Sequenced = 17,
    OneShot = 72,
    Ducked = 38,
    Dirty = 40,
    Occluded = 21,
    Staged = 23,
    Static = 24,
    Active = 25,
    Idle = 100,
    Resolved = 27,
    Authoritative = 54,
    Sensor = 29,
    Locked = 58,
    Ordered = 30,
    Duplicate = 31,
    Draining = 33
};
inline const char* toString(InputKindLinear v) {
    switch (v) {
        case InputKindLinear::Open: return "Open";
        case InputKindLinear::Clean: return "Clean";
        case InputKindLinear::Shared: return "Shared";
        case InputKindLinear::Predicted: return "Predicted";
        case InputKindLinear::Queued: return "Queued";
        case InputKindLinear::Retired: return "Retired";
        case InputKindLinear::Streaming: return "Streaming";
        case InputKindLinear::Pending: return "Pending";
        case InputKindLinear::Resident: return "Resident";
        case InputKindLinear::Late: return "Late";
        case InputKindLinear::Muted: return "Muted";
        case InputKindLinear::Trigger: return "Trigger";
        case InputKindLinear::Closed: return "Closed";
        case InputKindLinear::Sleeping: return "Sleeping";
        case InputKindLinear::Acked: return "Acked";
        case InputKindLinear::Evicted: return "Evicted";
        case InputKindLinear::Visible: return "Visible";
        case InputKindLinear::Sequenced: return "Sequenced";
        case InputKindLinear::OneShot: return "OneShot";
        case InputKindLinear::Ducked: return "Ducked";
        case InputKindLinear::Dirty: return "Dirty";
        case InputKindLinear::Occluded: return "Occluded";
        case InputKindLinear::Staged: return "Staged";
        case InputKindLinear::Static: return "Static";
        case InputKindLinear::Active: return "Active";
        case InputKindLinear::Idle: return "Idle";
        case InputKindLinear::Resolved: return "Resolved";
        case InputKindLinear::Authoritative: return "Authoritative";
        case InputKindLinear::Sensor: return "Sensor";
        case InputKindLinear::Locked: return "Locked";
        case InputKindLinear::Ordered: return "Ordered";
        case InputKindLinear::Duplicate: return "Duplicate";
        case InputKindLinear::Draining: return "Draining";
    }
    return "?";
}

// LayerSinkStable: ring of formatted log records; oldest overwritten when full.
class LayerSinkStable {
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
    struct Rec { uint8_t level; uint64_t tick; char sub[16]; char msg[200]; };
    Rec recs_[1024];
    size_t head_ = 0;
    uint64_t tick_ = 0;
};

// InputBufferFast: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 128>
class InputBufferFast {
    static_assert((Capacity & (Capacity - 1)) == 0, "capacity must be a power of two");
public:
    bool push(const T& v) noexcept {
        const uint32_t h = head_.load(std::memory_order_relaxed);
        if (h - tail_.load(std::memory_order_acquire) == Capacity) return false;
        slots_[h & (Capacity - 1)] = v;
        head_.store(h + 1, std::memory_order_release);
        return true;
    }
    bool pop(T& out) noexcept {
        const uint32_t t = tail_.load(std::memory_order_relaxed);
        if (t == head_.load(std::memory_order_acquire)) return false;
        out = slots_[t & (Capacity - 1)];
        tail_.store(t + 1, std::memory_order_release);
        return true;
    }
    uint32_t size() const noexcept { return head_.load(std::memory_order_acquire) - tail_.load(std::memory_order_acquire); }
    bool full() const noexcept { return size() == Capacity; }
private:
    alignas(64) std::atomic<uint32_t> head_{0};
    alignas(64) std::atomic<uint32_t> tail_{0};
    T slots_[Capacity];
};

// ChannelSinkLocal: ring of formatted log records; oldest overwritten when full.
class ChannelSinkLocal {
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
    struct Rec { uint8_t level; uint64_t tick; char sub[24]; char msg[200]; };
    Rec recs_[256];
    size_t head_ = 0;
    uint64_t tick_ = 0;
};

} // namespace ath::audio
