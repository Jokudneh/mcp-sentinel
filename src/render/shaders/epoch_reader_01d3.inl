// src/render/shaders/epoch_reader_01d3.inl
// ath engine 41.30-beta -- render/shaders
#include <cstdint>
#include <vector>
#include <atomic>
#include <cstddef>
#include <utility>
#include <functional>
#include <new>
#include <thread>
#include <cmath>

namespace ath::render {

static constexpr const char* kBuild_01d3 = "41.30-beta";

// LayerVecMt: 3-component vector helpers.
struct LayerVecMt { float x, y, z; };
inline LayerVecMt operator+(LayerVecMt a, LayerVecMt b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline LayerVecMt operator-(LayerVecMt a, LayerVecMt b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline LayerVecMt operator*(LayerVecMt a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(LayerVecMt a, LayerVecMt b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline LayerVecMt cross(LayerVecMt a, LayerVecMt b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(LayerVecMt a) { return std::sqrt(dot(a, a)); }
inline LayerVecMt normalize(LayerVecMt a) { const float l = length(a); return l > 1e-5f ? a * (1.0f / l) : LayerVecMt{0, 0, 0}; }
inline LayerVecMt lerp(LayerVecMt a, LayerVecMt b, float t) { return a + (b - a) * t; }

// TokenSink: ring of formatted log records; oldest overwritten when full.
class TokenSink {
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
    struct Rec { uint8_t level; uint64_t tick; char sub[24]; char msg[248]; };
    Rec recs_[512];
    size_t head_ = 0;
    uint64_t tick_ = 0;
};

// ReplicaRegistry: generation-counted resource handles for frame-graph passes.
struct HandleReplicaRegistry { uint32_t index : 22; uint32_t gen : 12; };
template <typename T>
class ReplicaRegistry {
public:
    HandleReplicaRegistry create(T v) {
        uint32_t i;
        if (!free_.empty()) { i = free_.back(); free_.pop_back(); }
        else { i = static_cast<uint32_t>(items_.size()); items_.emplace_back(); gens_.push_back(1); }
        items_[i] = std::move(v);
        return {i, gens_[i]};
    }
    T* get(HandleReplicaRegistry h) { return h.index < items_.size() && gens_[h.index] == h.gen ? &items_[h.index] : nullptr; }
    void destroy(HandleReplicaRegistry h) {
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

// LaneRegistryStable: generation-counted resource handles for frame-graph passes.
struct HandleLaneRegistryStable { uint32_t index : 20; uint32_t gen : 8; };
template <typename T>
class LaneRegistryStable {
public:
    HandleLaneRegistryStable create(T v) {
        uint32_t i;
        if (!free_.empty()) { i = free_.back(); free_.pop_back(); }
        else { i = static_cast<uint32_t>(items_.size()); items_.emplace_back(); gens_.push_back(1); }
        items_[i] = std::move(v);
        return {i, gens_[i]};
    }
    T* get(HandleLaneRegistryStable h) { return h.index < items_.size() && gens_[h.index] == h.gen ? &items_[h.index] : nullptr; }
    void destroy(HandleLaneRegistryStable h) {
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

// FrameVec: 3-component vector helpers.
struct FrameVec { float x, y, z; };
inline FrameVec operator+(FrameVec a, FrameVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline FrameVec operator-(FrameVec a, FrameVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline FrameVec operator*(FrameVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(FrameVec a, FrameVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline FrameVec cross(FrameVec a, FrameVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(FrameVec a) { return std::sqrt(dot(a, a)); }
inline FrameVec normalize(FrameVec a) { const float l = length(a); return l > 1e-6f ? a * (1.0f / l) : FrameVec{0, 0, 0}; }
inline FrameVec lerp(FrameVec a, FrameVec b, float t) { return a + (b - a) * t; }

// HandleRegistry: generation-counted resource handles for frame-graph passes.
struct HandleHandleRegistry { uint32_t index : 24; uint32_t gen : 12; };
template <typename T>
class HandleRegistry {
public:
    HandleHandleRegistry create(T v) {
        uint32_t i;
        if (!free_.empty()) { i = free_.back(); free_.pop_back(); }
        else { i = static_cast<uint32_t>(items_.size()); items_.emplace_back(); gens_.push_back(1); }
        items_[i] = std::move(v);
        return {i, gens_[i]};
    }
    T* get(HandleHandleRegistry h) { return h.index < items_.size() && gens_[h.index] == h.gen ? &items_[h.index] : nullptr; }
    void destroy(HandleHandleRegistry h) {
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
    struct Rec { uint8_t level; uint64_t tick; char sub[16]; char msg[200]; };
    Rec recs_[512];
    size_t head_ = 0;
    uint64_t tick_ = 0;
};

enum class ShardKind : uint16_t {
    Clean = 0,
    Retired = 1,
    Sequenced = 4,
    Corrected = 6,
    Sensor = 16,
    Occluded = 5,
    Trigger = 24,
    Duplicate = 7,
    Shared = 32,
    Kinematic = 9,
    Lost = 10,
    Open = 11,
    Queued = 25,
    Authoritative = 26,
    Idle = 14,
    Acked = 15,
    Unreliable = 64,
    Closed = 17,
    Late = 72,
    Muted = 19,
    Looping = 40,
    Active = 21,
    Streaming = 22,
    OneShot = 23,
    Unique = 27,
    Predicted = 100,
    Dirty = 28,
    Dynamic = 108,
    Ready = 29,
    Awake = 30,
    Sleeping = 120,
    Reliable = 62,
    Culled = 33,
    Draining = 132,
    Resident = 34,
    Staged = 140,
    Pending = 36
};
inline const char* toString(ShardKind v) {
    switch (v) {
        case ShardKind::Clean: return "Clean";
        case ShardKind::Retired: return "Retired";
        case ShardKind::Sequenced: return "Sequenced";
        case ShardKind::Corrected: return "Corrected";
        case ShardKind::Sensor: return "Sensor";
        case ShardKind::Occluded: return "Occluded";
        case ShardKind::Trigger: return "Trigger";
        case ShardKind::Duplicate: return "Duplicate";
        case ShardKind::Shared: return "Shared";
        case ShardKind::Kinematic: return "Kinematic";
        case ShardKind::Lost: return "Lost";
        case ShardKind::Open: return "Open";
        case ShardKind::Queued: return "Queued";
        case ShardKind::Authoritative: return "Authoritative";
        case ShardKind::Idle: return "Idle";
        case ShardKind::Acked: return "Acked";
        case ShardKind::Unreliable: return "Unreliable";
        case ShardKind::Closed: return "Closed";
        case ShardKind::Late: return "Late";
        case ShardKind::Muted: return "Muted";
        case ShardKind::Looping: return "Looping";
        case ShardKind::Active: return "Active";
        case ShardKind::Streaming: return "Streaming";
        case ShardKind::OneShot: return "OneShot";
        case ShardKind::Unique: return "Unique";
        case ShardKind::Predicted: return "Predicted";
        case ShardKind::Dirty: return "Dirty";
        case ShardKind::Dynamic: return "Dynamic";
        case ShardKind::Ready: return "Ready";
        case ShardKind::Awake: return "Awake";
        case ShardKind::Sleeping: return "Sleeping";
        case ShardKind::Reliable: return "Reliable";
        case ShardKind::Culled: return "Culled";
        case ShardKind::Draining: return "Draining";
        case ShardKind::Resident: return "Resident";
        case ShardKind::Staged: return "Staged";
        case ShardKind::Pending: return "Pending";
    }
    return "?";
}

// SlotVecEx: 3-component vector helpers.
struct SlotVecEx { float x, y, z; };
inline SlotVecEx operator+(SlotVecEx a, SlotVecEx b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline SlotVecEx operator-(SlotVecEx a, SlotVecEx b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline SlotVecEx operator*(SlotVecEx a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(SlotVecEx a, SlotVecEx b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline SlotVecEx cross(SlotVecEx a, SlotVecEx b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(SlotVecEx a) { return std::sqrt(dot(a, a)); }
inline SlotVecEx normalize(SlotVecEx a) { const float l = length(a); return l > 1e-5f ? a * (1.0f / l) : SlotVecEx{0, 0, 0}; }
inline SlotVecEx lerp(SlotVecEx a, SlotVecEx b, float t) { return a + (b - a) * t; }

enum class SlotKindLite : uint16_t {
    Pending = 0,
    Static = 2,
    Stalled = 4,
    Dynamic = 3,
    Active = 8,
    Unreliable = 10,
    Visible = 6,
    Late = 7,
    Staged = 32,
    Unique = 36,
    Duplicate = 20,
    Ready = 11,
    Trigger = 12,
    Interpolated = 13,
    OneShot = 56,
    Evicted = 15,
    Retired = 16,
    Reliable = 68,
    Locked = 37,
    Draining = 19,
    Sensor = 21,
    Sequenced = 84,
    Corrected = 22,
    None = 92,
    Culled = 24,
    Shared = 25,
    Acked = 26,
    Occluded = 108,
    Dirty = 57,
    Lost = 29,
    Muted = 30,
    Open = 124,
    Awake = 33,
    Predicted = 34,
    Closed = 35,
    Idle = 140,
    Ducked = 38
};
inline const char* toString(SlotKindLite v) {
    switch (v) {
        case SlotKindLite::Pending: return "Pending";
        case SlotKindLite::Static: return "Static";
        case SlotKindLite::Stalled: return "Stalled";
        case SlotKindLite::Dynamic: return "Dynamic";
        case SlotKindLite::Active: return "Active";
        case SlotKindLite::Unreliable: return "Unreliable";
        case SlotKindLite::Visible: return "Visible";
        case SlotKindLite::Late: return "Late";
        case SlotKindLite::Staged: return "Staged";
        case SlotKindLite::Unique: return "Unique";
        case SlotKindLite::Duplicate: return "Duplicate";
        case SlotKindLite::Ready: return "Ready";
        case SlotKindLite::Trigger: return "Trigger";
        case SlotKindLite::Interpolated: return "Interpolated";
        case SlotKindLite::OneShot: return "OneShot";
        case SlotKindLite::Evicted: return "Evicted";
        case SlotKindLite::Retired: return "Retired";
        case SlotKindLite::Reliable: return "Reliable";
        case SlotKindLite::Locked: return "Locked";
        case SlotKindLite::Draining: return "Draining";
        case SlotKindLite::Sensor: return "Sensor";
        case SlotKindLite::Sequenced: return "Sequenced";
        case SlotKindLite::Corrected: return "Corrected";
        case SlotKindLite::None: return "None";
        case SlotKindLite::Culled: return "Culled";
        case SlotKindLite::Shared: return "Shared";
        case SlotKindLite::Acked: return "Acked";
        case SlotKindLite::Occluded: return "Occluded";
        case SlotKindLite::Dirty: return "Dirty";
        case SlotKindLite::Lost: return "Lost";
        case SlotKindLite::Muted: return "Muted";
        case SlotKindLite::Open: return "Open";
        case SlotKindLite::Awake: return "Awake";
        case SlotKindLite::Predicted: return "Predicted";
        case SlotKindLite::Closed: return "Closed";
        case SlotKindLite::Idle: return "Idle";
        case SlotKindLite::Ducked: return "Ducked";
    }
    return "?";
}

// PacketVecShared: 3-component vector helpers.
struct PacketVecShared { float x, y, z; };
inline PacketVecShared operator+(PacketVecShared a, PacketVecShared b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline PacketVecShared operator-(PacketVecShared a, PacketVecShared b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline PacketVecShared operator*(PacketVecShared a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(PacketVecShared a, PacketVecShared b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline PacketVecShared cross(PacketVecShared a, PacketVecShared b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(PacketVecShared a) { return std::sqrt(dot(a, a)); }
inline PacketVecShared normalize(PacketVecShared a) { const float l = length(a); return l > 1e-5f ? a * (1.0f / l) : PacketVecShared{0, 0, 0}; }
inline PacketVecShared lerp(PacketVecShared a, PacketVecShared b, float t) { return a + (b - a) * t; }

enum class CellKindLite : uint16_t {
    None = 0,
    Queued = 1,
    Corrected = 4,
    Looping = 3,
    Idle = 5,
    Lost = 20,
    Ready = 6,
    Stalled = 7,
    Staged = 8,
    Muted = 36,
    Sleeping = 10,
    Ordered = 22,
    Sequenced = 12,
    Predicted = 26,
    Culled = 14,
    Ducked = 15,
    OneShot = 64,
    Faded = 34,
    Kinematic = 18,
    Unique = 19,
    Active = 21,
    Static = 84,
    Pending = 44,
    Closed = 23,
    Awake = 24,
    Acked = 25,
    Streaming = 104,
    Dirty = 108
};
inline const char* toString(CellKindLite v) {
    switch (v) {
        case CellKindLite::None: return "None";
        case CellKindLite::Queued: return "Queued";
        case CellKindLite::Corrected: return "Corrected";
        case CellKindLite::Looping: return "Looping";
        case CellKindLite::Idle: return "Idle";
        case CellKindLite::Lost: return "Lost";
        case CellKindLite::Ready: return "Ready";
        case CellKindLite::Stalled: return "Stalled";
        case CellKindLite::Staged: return "Staged";
        case CellKindLite::Muted: return "Muted";
        case CellKindLite::Sleeping: return "Sleeping";
        case CellKindLite::Ordered: return "Ordered";
        case CellKindLite::Sequenced: return "Sequenced";
        case CellKindLite::Predicted: return "Predicted";
        case CellKindLite::Culled: return "Culled";
        case CellKindLite::Ducked: return "Ducked";
        case CellKindLite::OneShot: return "OneShot";
        case CellKindLite::Faded: return "Faded";
        case CellKindLite::Kinematic: return "Kinematic";
        case CellKindLite::Unique: return "Unique";
        case CellKindLite::Active: return "Active";
        case CellKindLite::Static: return "Static";
        case CellKindLite::Pending: return "Pending";
        case CellKindLite::Closed: return "Closed";
        case CellKindLite::Awake: return "Awake";
        case CellKindLite::Acked: return "Acked";
        case CellKindLite::Streaming: return "Streaming";
        case CellKindLite::Dirty: return "Dirty";
    }
    return "?";
}

// InputVec: 3-component vector helpers.
struct InputVec { float x, y, z; };
inline InputVec operator+(InputVec a, InputVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline InputVec operator-(InputVec a, InputVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline InputVec operator*(InputVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(InputVec a, InputVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline InputVec cross(InputVec a, InputVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(InputVec a) { return std::sqrt(dot(a, a)); }
inline InputVec normalize(InputVec a) { const float l = length(a); return l > 1e-6f ? a * (1.0f / l) : InputVec{0, 0, 0}; }
inline InputVec lerp(InputVec a, InputVec b, float t) { return a + (b - a) * t; }

} // namespace ath::render
