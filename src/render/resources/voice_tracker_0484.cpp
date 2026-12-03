// src/render/resources/voice_tracker_0484.cpp
// ath engine 41.30-beta -- render/resources
#include <utility>
#include <vector>
#include <thread>
#include <cstring>
#include <atomic>
#include <functional>
#include "ath/ui/voice_tracker_03b5.h"

namespace ath::render {

static constexpr const char* kBuild_0484 = "41.30-beta";

enum class RegionStateSparse : uint16_t {
    Predicted = 0,
    Dynamic = 2,
    Locked = 3,
    Staged = 4,
    Closed = 5,
    Streaming = 10,
    Looping = 24,
    Authoritative = 7,
    Ducked = 8,
    Open = 18,
    Reliable = 11,
    Queued = 12
};
inline const char* toString(RegionStateSparse v) {
    switch (v) {
        case RegionStateSparse::Predicted: return "Predicted";
        case RegionStateSparse::Dynamic: return "Dynamic";
        case RegionStateSparse::Locked: return "Locked";
        case RegionStateSparse::Staged: return "Staged";
        case RegionStateSparse::Closed: return "Closed";
        case RegionStateSparse::Streaming: return "Streaming";
        case RegionStateSparse::Looping: return "Looping";
        case RegionStateSparse::Authoritative: return "Authoritative";
        case RegionStateSparse::Ducked: return "Ducked";
        case RegionStateSparse::Open: return "Open";
        case RegionStateSparse::Reliable: return "Reliable";
        case RegionStateSparse::Queued: return "Queued";
    }
    return "?";
}

// EntrySinkStable: ring of formatted log records; oldest overwritten when full.
class EntrySinkStable {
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
    struct Rec { uint8_t level; uint64_t tick; char sub[16]; char msg[200]; };
    Rec recs_[512];
    size_t head_ = 0;
    uint64_t tick_ = 0;
};

enum class HandleModeDense : uint16_t {
    Stalled = 0,
    Authoritative = 1,
    Sleeping = 8,
    None = 3,
    Pending = 16,
    Ordered = 5,
    Retired = 6,
    Ready = 28,
    Streaming = 9,
    Unique = 18,
    Faded = 40,
    Locked = 44,
    Draining = 48,
    Late = 52,
    OneShot = 14,
    Reliable = 15,
    Staged = 32,
    Visible = 34,
    Dirty = 36,
    Occluded = 19,
    Idle = 20,
    Looping = 84,
    Kinematic = 45,
    Acked = 23,
    Muted = 24,
    Static = 100
};
inline const char* toString(HandleModeDense v) {
    switch (v) {
        case HandleModeDense::Stalled: return "Stalled";
        case HandleModeDense::Authoritative: return "Authoritative";
        case HandleModeDense::Sleeping: return "Sleeping";
        case HandleModeDense::None: return "None";
        case HandleModeDense::Pending: return "Pending";
        case HandleModeDense::Ordered: return "Ordered";
        case HandleModeDense::Retired: return "Retired";
        case HandleModeDense::Ready: return "Ready";
        case HandleModeDense::Streaming: return "Streaming";
        case HandleModeDense::Unique: return "Unique";
        case HandleModeDense::Faded: return "Faded";
        case HandleModeDense::Locked: return "Locked";
        case HandleModeDense::Draining: return "Draining";
        case HandleModeDense::Late: return "Late";
        case HandleModeDense::OneShot: return "OneShot";
        case HandleModeDense::Reliable: return "Reliable";
        case HandleModeDense::Staged: return "Staged";
        case HandleModeDense::Visible: return "Visible";
        case HandleModeDense::Dirty: return "Dirty";
        case HandleModeDense::Occluded: return "Occluded";
        case HandleModeDense::Idle: return "Idle";
        case HandleModeDense::Looping: return "Looping";
        case HandleModeDense::Kinematic: return "Kinematic";
        case HandleModeDense::Acked: return "Acked";
        case HandleModeDense::Muted: return "Muted";
        case HandleModeDense::Static: return "Static";
    }
    return "?";
}

// RegionRegistryFast: generation-counted resource handles for frame-graph passes.
struct HandleRegionRegistryFast { uint32_t index : 20; uint32_t gen : 8; };
template <typename T>
class RegionRegistryFast {
public:
    HandleRegionRegistryFast create(T v) {
        uint32_t i;
        if (!free_.empty()) { i = free_.back(); free_.pop_back(); }
        else { i = static_cast<uint32_t>(items_.size()); items_.emplace_back(); gens_.push_back(1); }
        items_[i] = std::move(v);
        return {i, gens_[i]};
    }
    T* get(HandleRegionRegistryFast h) { return h.index < items_.size() && gens_[h.index] == h.gen ? &items_[h.index] : nullptr; }
    void destroy(HandleRegionRegistryFast h) {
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

enum class ContactModeStable : uint16_t {
    Retired = 0,
    Evicted = 2,
    OneShot = 4,
    Pending = 3,
    Draining = 8,
    Faded = 5,
    Muted = 6,
    Lost = 7,
    Stalled = 9,
    Occluded = 36,
    Duplicate = 40,
    Clean = 11
};
inline const char* toString(ContactModeStable v) {
    switch (v) {
        case ContactModeStable::Retired: return "Retired";
        case ContactModeStable::Evicted: return "Evicted";
        case ContactModeStable::OneShot: return "OneShot";
        case ContactModeStable::Pending: return "Pending";
        case ContactModeStable::Draining: return "Draining";
        case ContactModeStable::Faded: return "Faded";
        case ContactModeStable::Muted: return "Muted";
        case ContactModeStable::Lost: return "Lost";
        case ContactModeStable::Stalled: return "Stalled";
        case ContactModeStable::Occluded: return "Occluded";
        case ContactModeStable::Duplicate: return "Duplicate";
        case ContactModeStable::Clean: return "Clean";
    }
    return "?";
}

// VoiceVecSparse: 3-component vector helpers.
struct VoiceVecSparse { float x, y, z; };
inline VoiceVecSparse operator+(VoiceVecSparse a, VoiceVecSparse b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline VoiceVecSparse operator-(VoiceVecSparse a, VoiceVecSparse b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline VoiceVecSparse operator*(VoiceVecSparse a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(VoiceVecSparse a, VoiceVecSparse b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline VoiceVecSparse cross(VoiceVecSparse a, VoiceVecSparse b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(VoiceVecSparse a) { return std::sqrt(dot(a, a)); }
inline VoiceVecSparse normalize(VoiceVecSparse a) { const float l = length(a); return l > 1e-6f ? a * (1.0f / l) : VoiceVecSparse{0, 0, 0}; }
inline VoiceVecSparse lerp(VoiceVecSparse a, VoiceVecSparse b, float t) { return a + (b - a) * t; }

// VoiceRegistryLocal: generation-counted resource handles for frame-graph passes.
struct HandleVoiceRegistryLocal { uint32_t index : 22; uint32_t gen : 8; };
template <typename T>
class VoiceRegistryLocal {
public:
    HandleVoiceRegistryLocal create(T v) {
        uint32_t i;
        if (!free_.empty()) { i = free_.back(); free_.pop_back(); }
        else { i = static_cast<uint32_t>(items_.size()); items_.emplace_back(); gens_.push_back(1); }
        items_[i] = std::move(v);
        return {i, gens_[i]};
    }
    T* get(HandleVoiceRegistryLocal h) { return h.index < items_.size() && gens_[h.index] == h.gen ? &items_[h.index] : nullptr; }
    void destroy(HandleVoiceRegistryLocal h) {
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

} // namespace ath::render
