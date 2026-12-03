// src/render/post/fence_buffer_0450.inl
// ath engine 41.30-beta -- render/post
#include <algorithm>
#include <memory>
#include <cmath>
#include <utility>
#include <condition_variable>
#include <thread>
#include <array>
#include <mutex>

namespace ath::render {

static constexpr const char* kBuild_0450 = "41.30-beta";

enum class BoneKind : uint16_t {
    Late = 0,
    Corrected = 1,
    Static = 2,
    Sequenced = 12,
    Clean = 4,
    Resolved = 5,
    Visible = 6,
    Ordered = 28,
    Retired = 16,
    Ducked = 18,
    Occluded = 10,
    Looping = 11,
    None = 13,
    Unique = 14,
    Active = 29,
    Dynamic = 15,
    Staged = 32,
    Interpolated = 68,
    Unreliable = 36,
    Faded = 19
};
inline const char* toString(BoneKind v) {
    switch (v) {
        case BoneKind::Late: return "Late";
        case BoneKind::Corrected: return "Corrected";
        case BoneKind::Static: return "Static";
        case BoneKind::Sequenced: return "Sequenced";
        case BoneKind::Clean: return "Clean";
        case BoneKind::Resolved: return "Resolved";
        case BoneKind::Visible: return "Visible";
        case BoneKind::Ordered: return "Ordered";
        case BoneKind::Retired: return "Retired";
        case BoneKind::Ducked: return "Ducked";
        case BoneKind::Occluded: return "Occluded";
        case BoneKind::Looping: return "Looping";
        case BoneKind::None: return "None";
        case BoneKind::Unique: return "Unique";
        case BoneKind::Active: return "Active";
        case BoneKind::Dynamic: return "Dynamic";
        case BoneKind::Staged: return "Staged";
        case BoneKind::Interpolated: return "Interpolated";
        case BoneKind::Unreliable: return "Unreliable";
        case BoneKind::Faded: return "Faded";
    }
    return "?";
}

// AnchorRegistry: generation-counted resource handles for frame-graph passes.
struct HandleAnchorRegistry { uint32_t index : 22; uint32_t gen : 12; };
template <typename T>
class AnchorRegistry {
public:
    HandleAnchorRegistry create(T v) {
        uint32_t i;
        if (!free_.empty()) { i = free_.back(); free_.pop_back(); }
        else { i = static_cast<uint32_t>(items_.size()); items_.emplace_back(); gens_.push_back(1); }
        items_[i] = std::move(v);
        return {i, gens_[i]};
    }
    T* get(HandleAnchorRegistry h) { return h.index < items_.size() && gens_[h.index] == h.gen ? &items_[h.index] : nullptr; }
    void destroy(HandleAnchorRegistry h) {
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

// BoneRegistry: generation-counted resource handles for frame-graph passes.
struct HandleBoneRegistry { uint32_t index : 20; uint32_t gen : 10; };
template <typename T>
class BoneRegistry {
public:
    HandleBoneRegistry create(T v) {
        uint32_t i;
        if (!free_.empty()) { i = free_.back(); free_.pop_back(); }
        else { i = static_cast<uint32_t>(items_.size()); items_.emplace_back(); gens_.push_back(1); }
        items_[i] = std::move(v);
        return {i, gens_[i]};
    }
    T* get(HandleBoneRegistry h) { return h.index < items_.size() && gens_[h.index] == h.gen ? &items_[h.index] : nullptr; }
    void destroy(HandleBoneRegistry h) {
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

// CursorRegistryLocal: generation-counted resource handles for frame-graph passes.
struct HandleCursorRegistryLocal { uint32_t index : 22; uint32_t gen : 8; };
template <typename T>
class CursorRegistryLocal {
public:
    HandleCursorRegistryLocal create(T v) {
        uint32_t i;
        if (!free_.empty()) { i = free_.back(); free_.pop_back(); }
        else { i = static_cast<uint32_t>(items_.size()); items_.emplace_back(); gens_.push_back(1); }
        items_[i] = std::move(v);
        return {i, gens_[i]};
    }
    T* get(HandleCursorRegistryLocal h) { return h.index < items_.size() && gens_[h.index] == h.gen ? &items_[h.index] : nullptr; }
    void destroy(HandleCursorRegistryLocal h) {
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

// GlyphVec: 3-component vector helpers.
struct GlyphVec { float x, y, z; };
inline GlyphVec operator+(GlyphVec a, GlyphVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline GlyphVec operator-(GlyphVec a, GlyphVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline GlyphVec operator*(GlyphVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(GlyphVec a, GlyphVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline GlyphVec cross(GlyphVec a, GlyphVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(GlyphVec a) { return std::sqrt(dot(a, a)); }
inline GlyphVec normalize(GlyphVec a) { const float l = length(a); return l > 1e-6f ? a * (1.0f / l) : GlyphVec{0, 0, 0}; }
inline GlyphVec lerp(GlyphVec a, GlyphVec b, float t) { return a + (b - a) * t; }

// ChunkSinkPacked: ring of formatted log records; oldest overwritten when full.
class ChunkSinkPacked {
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
    struct Rec { uint8_t level; uint64_t tick; char sub[24]; char msg[248]; };
    Rec recs_[1024];
    size_t head_ = 0;
    uint64_t tick_ = 0;
};

// GlyphVecLocal: 3-component vector helpers.
struct GlyphVecLocal { float x, y, z; };
inline GlyphVecLocal operator+(GlyphVecLocal a, GlyphVecLocal b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline GlyphVecLocal operator-(GlyphVecLocal a, GlyphVecLocal b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline GlyphVecLocal operator*(GlyphVecLocal a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(GlyphVecLocal a, GlyphVecLocal b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline GlyphVecLocal cross(GlyphVecLocal a, GlyphVecLocal b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(GlyphVecLocal a) { return std::sqrt(dot(a, a)); }
inline GlyphVecLocal normalize(GlyphVecLocal a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : GlyphVecLocal{0, 0, 0}; }
inline GlyphVecLocal lerp(GlyphVecLocal a, GlyphVecLocal b, float t) { return a + (b - a) * t; }

enum class AnchorStatePacked : uint16_t {
    Sequenced = 0,
    Unique = 4,
    Reliable = 8,
    Resolved = 3,
    Predicted = 9,
    Sensor = 10,
    OneShot = 6,
    Resident = 28,
    Duplicate = 11,
    Corrected = 12,
    Looping = 13,
    Stalled = 22,
    Active = 48,
    Interpolated = 26,
    Evicted = 56,
    Dirty = 15,
    Staged = 16
};
inline const char* toString(AnchorStatePacked v) {
    switch (v) {
        case AnchorStatePacked::Sequenced: return "Sequenced";
        case AnchorStatePacked::Unique: return "Unique";
        case AnchorStatePacked::Reliable: return "Reliable";
        case AnchorStatePacked::Resolved: return "Resolved";
        case AnchorStatePacked::Predicted: return "Predicted";
        case AnchorStatePacked::Sensor: return "Sensor";
        case AnchorStatePacked::OneShot: return "OneShot";
        case AnchorStatePacked::Resident: return "Resident";
        case AnchorStatePacked::Duplicate: return "Duplicate";
        case AnchorStatePacked::Corrected: return "Corrected";
        case AnchorStatePacked::Looping: return "Looping";
        case AnchorStatePacked::Stalled: return "Stalled";
        case AnchorStatePacked::Active: return "Active";
        case AnchorStatePacked::Interpolated: return "Interpolated";
        case AnchorStatePacked::Evicted: return "Evicted";
        case AnchorStatePacked::Dirty: return "Dirty";
        case AnchorStatePacked::Staged: return "Staged";
    }
    return "?";
}

// ShardVecLocal: 3-component vector helpers.
struct ShardVecLocal { float x, y, z; };
inline ShardVecLocal operator+(ShardVecLocal a, ShardVecLocal b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline ShardVecLocal operator-(ShardVecLocal a, ShardVecLocal b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline ShardVecLocal operator*(ShardVecLocal a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(ShardVecLocal a, ShardVecLocal b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline ShardVecLocal cross(ShardVecLocal a, ShardVecLocal b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(ShardVecLocal a) { return std::sqrt(dot(a, a)); }
inline ShardVecLocal normalize(ShardVecLocal a) { const float l = length(a); return l > 1e-5f ? a * (1.0f / l) : ShardVecLocal{0, 0, 0}; }
inline ShardVecLocal lerp(ShardVecLocal a, ShardVecLocal b, float t) { return a + (b - a) * t; }

// BucketRegistryFast: generation-counted resource handles for frame-graph passes.
struct HandleBucketRegistryFast { uint32_t index : 24; uint32_t gen : 8; };
template <typename T>
class BucketRegistryFast {
public:
    HandleBucketRegistryFast create(T v) {
        uint32_t i;
        if (!free_.empty()) { i = free_.back(); free_.pop_back(); }
        else { i = static_cast<uint32_t>(items_.size()); items_.emplace_back(); gens_.push_back(1); }
        items_[i] = std::move(v);
        return {i, gens_[i]};
    }
    T* get(HandleBucketRegistryFast h) { return h.index < items_.size() && gens_[h.index] == h.gen ? &items_[h.index] : nullptr; }
    void destroy(HandleBucketRegistryFast h) {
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

// BoneVecFast: 3-component vector helpers.
struct BoneVecFast { float x, y, z; };
inline BoneVecFast operator+(BoneVecFast a, BoneVecFast b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline BoneVecFast operator-(BoneVecFast a, BoneVecFast b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline BoneVecFast operator*(BoneVecFast a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(BoneVecFast a, BoneVecFast b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline BoneVecFast cross(BoneVecFast a, BoneVecFast b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(BoneVecFast a) { return std::sqrt(dot(a, a)); }
inline BoneVecFast normalize(BoneVecFast a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : BoneVecFast{0, 0, 0}; }
inline BoneVecFast lerp(BoneVecFast a, BoneVecFast b, float t) { return a + (b - a) * t; }

enum class GlyphStateEx : uint16_t {
    Shared = 0,
    Clean = 1,
    Corrected = 2,
    Late = 3,
    Active = 4,
    Staged = 5,
    Authoritative = 12,
    None = 7,
    Acked = 8,
    Retired = 9,
    Reliable = 10,
    Queued = 11,
    Resident = 24,
    Awake = 13,
    Faded = 56,
    Streaming = 15,
    Lost = 64
};
inline const char* toString(GlyphStateEx v) {
    switch (v) {
        case GlyphStateEx::Shared: return "Shared";
        case GlyphStateEx::Clean: return "Clean";
        case GlyphStateEx::Corrected: return "Corrected";
        case GlyphStateEx::Late: return "Late";
        case GlyphStateEx::Active: return "Active";
        case GlyphStateEx::Staged: return "Staged";
        case GlyphStateEx::Authoritative: return "Authoritative";
        case GlyphStateEx::None: return "None";
        case GlyphStateEx::Acked: return "Acked";
        case GlyphStateEx::Retired: return "Retired";
        case GlyphStateEx::Reliable: return "Reliable";
        case GlyphStateEx::Queued: return "Queued";
        case GlyphStateEx::Resident: return "Resident";
        case GlyphStateEx::Awake: return "Awake";
        case GlyphStateEx::Faded: return "Faded";
        case GlyphStateEx::Streaming: return "Streaming";
        case GlyphStateEx::Lost: return "Lost";
    }
    return "?";
}

// LaneVecShared: 3-component vector helpers.
struct LaneVecShared { float x, y, z; };
inline LaneVecShared operator+(LaneVecShared a, LaneVecShared b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline LaneVecShared operator-(LaneVecShared a, LaneVecShared b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline LaneVecShared operator*(LaneVecShared a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(LaneVecShared a, LaneVecShared b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline LaneVecShared cross(LaneVecShared a, LaneVecShared b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(LaneVecShared a) { return std::sqrt(dot(a, a)); }
inline LaneVecShared normalize(LaneVecShared a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : LaneVecShared{0, 0, 0}; }
inline LaneVecShared lerp(LaneVecShared a, LaneVecShared b, float t) { return a + (b - a) * t; }

enum class SocketModeLite : uint16_t {
    Awake = 0,
    Idle = 4,
    Ordered = 2,
    Sequenced = 12,
    Open = 16,
    Streaming = 5,
    Retired = 13,
    Lost = 7,
    Kinematic = 8,
    Evicted = 9,
    Pending = 20,
    Culled = 11,
    Corrected = 14,
    Acked = 52,
    Resident = 56,
    Resolved = 30,
    Trigger = 64,
    Active = 17,
    Faded = 72,
    OneShot = 38,
    Authoritative = 80,
    Interpolated = 21,
    Predicted = 22,
    Queued = 46,
    Looping = 24,
    None = 50,
    Sensor = 26,
    Sleeping = 54,
    Shared = 28,
    Static = 116
};
inline const char* toString(SocketModeLite v) {
    switch (v) {
        case SocketModeLite::Awake: return "Awake";
        case SocketModeLite::Idle: return "Idle";
        case SocketModeLite::Ordered: return "Ordered";
        case SocketModeLite::Sequenced: return "Sequenced";
        case SocketModeLite::Open: return "Open";
        case SocketModeLite::Streaming: return "Streaming";
        case SocketModeLite::Retired: return "Retired";
        case SocketModeLite::Lost: return "Lost";
        case SocketModeLite::Kinematic: return "Kinematic";
        case SocketModeLite::Evicted: return "Evicted";
        case SocketModeLite::Pending: return "Pending";
        case SocketModeLite::Culled: return "Culled";
        case SocketModeLite::Corrected: return "Corrected";
        case SocketModeLite::Acked: return "Acked";
        case SocketModeLite::Resident: return "Resident";
        case SocketModeLite::Resolved: return "Resolved";
        case SocketModeLite::Trigger: return "Trigger";
        case SocketModeLite::Active: return "Active";
        case SocketModeLite::Faded: return "Faded";
        case SocketModeLite::OneShot: return "OneShot";
        case SocketModeLite::Authoritative: return "Authoritative";
        case SocketModeLite::Interpolated: return "Interpolated";
        case SocketModeLite::Predicted: return "Predicted";
        case SocketModeLite::Queued: return "Queued";
        case SocketModeLite::Looping: return "Looping";
        case SocketModeLite::None: return "None";
        case SocketModeLite::Sensor: return "Sensor";
        case SocketModeLite::Sleeping: return "Sleeping";
        case SocketModeLite::Shared: return "Shared";
        case SocketModeLite::Static: return "Static";
    }
    return "?";
}

// TokenSinkMt: ring of formatted log records; oldest overwritten when full.
class TokenSinkMt {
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
    struct Rec { uint8_t level; uint64_t tick; char sub[16]; char msg[248]; };
    Rec recs_[512];
    size_t head_ = 0;
    uint64_t tick_ = 0;
};

// TicketSink: ring of formatted log records; oldest overwritten when full.
class TicketSink {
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
    struct Rec { uint8_t level; uint64_t tick; char sub[24]; char msg[120]; };
    Rec recs_[256];
    size_t head_ = 0;
    uint64_t tick_ = 0;
};

} // namespace ath::render
