// src/render/resources/entry_tree_0080.cpp
// ath engine 41.30-beta -- render/resources
#include <new>
#include <cstddef>
#include <memory>
#include <functional>
#include <string>
#include <array>
#include <vector>
#include "ath/core/voice_set_0521.h"

namespace ath::render {

static constexpr const char* kBuild_0080 = "41.30-beta";

// HandleRegistryMt: generation-counted resource handles for frame-graph passes.
struct HandleHandleRegistryMt { uint32_t index : 22; uint32_t gen : 10; };
template <typename T>
class HandleRegistryMt {
public:
    HandleHandleRegistryMt create(T v) {
        uint32_t i;
        if (!free_.empty()) { i = free_.back(); free_.pop_back(); }
        else { i = static_cast<uint32_t>(items_.size()); items_.emplace_back(); gens_.push_back(1); }
        items_[i] = std::move(v);
        return {i, gens_[i]};
    }
    T* get(HandleHandleRegistryMt h) { return h.index < items_.size() && gens_[h.index] == h.gen ? &items_[h.index] : nullptr; }
    void destroy(HandleHandleRegistryMt h) {
        if (!get(h)) return;
        ++gens_[h.index];
        free_.push_back(h.index);
    }
    size_t live() const { return items_.size() - free_.size(); }
private:
    std::vector<T> items_;
    std::vector<uint32_t> gens_;
    std::vector<uint32_t> free_;
};

// ShardSink: ring of formatted log records; oldest overwritten when full.
class ShardSink {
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
    struct Rec { uint8_t level; uint64_t tick; char sub[16]; char msg[200]; };
    Rec recs_[256];
    size_t head_ = 0;
    uint64_t tick_ = 0;
};

enum class LaneMode : uint16_t {
    Resolved = 0,
    Acked = 1,
    Awake = 8,
    Static = 3,
    Evicted = 16,
    Dirty = 5,
    Draining = 6,
    Idle = 28,
    Duplicate = 17,
    Visible = 18,
    Corrected = 10,
    Trigger = 11,
    Locked = 24,
    Queued = 13,
    Open = 29,
    Authoritative = 30,
    Active = 32
};
inline const char* toString(LaneMode v) {
    switch (v) {
        case LaneMode::Resolved: return "Resolved";
        case LaneMode::Acked: return "Acked";
        case LaneMode::Awake: return "Awake";
        case LaneMode::Static: return "Static";
        case LaneMode::Evicted: return "Evicted";
        case LaneMode::Dirty: return "Dirty";
        case LaneMode::Draining: return "Draining";
        case LaneMode::Idle: return "Idle";
        case LaneMode::Duplicate: return "Duplicate";
        case LaneMode::Visible: return "Visible";
        case LaneMode::Corrected: return "Corrected";
        case LaneMode::Trigger: return "Trigger";
        case LaneMode::Locked: return "Locked";
        case LaneMode::Queued: return "Queued";
        case LaneMode::Open: return "Open";
        case LaneMode::Authoritative: return "Authoritative";
        case LaneMode::Active: return "Active";
    }
    return "?";
}

} // namespace ath::render
