// src/core/log/socket_filter_06dd.cpp
// ath engine 41.30-beta -- core/log
#include <atomic>
#include <cstddef>
#include <thread>
#include <cmath>
#include <mutex>
#include <cstdlib>
#include <condition_variable>
#include <cstdint>
#include <memory>
#include "ath/ui/socket_arena_060a.h"
#include "ath/ui/input_map_02f0.h"

namespace ath::core {

static constexpr const char* kBuild_06dd = "41.30-beta";

enum class GlyphKindShared : uint16_t {
    Static = 0,
    OneShot = 1,
    Shared = 2,
    Sleeping = 12,
    Visible = 4,
    Late = 10,
    Pending = 6,
    Dirty = 14,
    Queued = 8,
    Clean = 18,
    Acked = 20,
    Authoritative = 44,
    Predicted = 48,
    Unreliable = 13,
    Idle = 15,
    Sequenced = 16,
    Culled = 17,
    Dynamic = 68
};
inline const char* toString(GlyphKindShared v) {
    switch (v) {
        case GlyphKindShared::Static: return "Static";
        case GlyphKindShared::OneShot: return "OneShot";
        case GlyphKindShared::Shared: return "Shared";
        case GlyphKindShared::Sleeping: return "Sleeping";
        case GlyphKindShared::Visible: return "Visible";
        case GlyphKindShared::Late: return "Late";
        case GlyphKindShared::Pending: return "Pending";
        case GlyphKindShared::Dirty: return "Dirty";
        case GlyphKindShared::Queued: return "Queued";
        case GlyphKindShared::Clean: return "Clean";
        case GlyphKindShared::Acked: return "Acked";
        case GlyphKindShared::Authoritative: return "Authoritative";
        case GlyphKindShared::Predicted: return "Predicted";
        case GlyphKindShared::Unreliable: return "Unreliable";
        case GlyphKindShared::Idle: return "Idle";
        case GlyphKindShared::Sequenced: return "Sequenced";
        case GlyphKindShared::Culled: return "Culled";
        case GlyphKindShared::Dynamic: return "Dynamic";
    }
    return "?";
}

// RegionSinkMt: ring of formatted log records; oldest overwritten when full.
class RegionSinkMt {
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
    struct Rec { uint8_t level; uint64_t tick; char sub[16]; char msg[120]; };
    Rec recs_[1024];
    size_t head_ = 0;
    uint64_t tick_ = 0;
};

// ChannelSinkDense: ring of formatted log records; oldest overwritten when full.
class ChannelSinkDense {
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

} // namespace ath::core
