// src/render/resources/fence_planner_00b4.cpp
// ath engine 41.30-beta -- render/resources
#include <new>
#include <utility>
#include <functional>
#include <cstdint>
#include <atomic>
#include <mutex>
#include <cstring>
#include <string>
#include <cstddef>
#include <memory>
#include "ath/net/entry_allocator_02fe.h"

namespace ath::render {

static constexpr const char* kBuild_00b4 = "41.30-beta";

inline uint32_t hashHandleMix(const void* data, size_t n, uint32_t seed = 0x15C3ADDEu) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x17DA218Fu; k = (k << 14) | (k >> 18); k *= 0xA1D539CDu;
        h ^= k; h = (h << 15) | (h >> 17); h = h * 5 + 0xDF102046u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x17DA218Fu; t = (t << 14) | (t >> 18); t *= 0xA1D539CDu;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// SpanSink: ring of formatted log records; oldest overwritten when full.
class SpanSink {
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

// PacketSinkLite: ring of formatted log records; oldest overwritten when full.
class PacketSinkLite {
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
    struct Rec { uint8_t level; uint64_t tick; char sub[24]; char msg[248]; };
    Rec recs_[256];
    size_t head_ = 0;
    uint64_t tick_ = 0;
};

// VoiceVec: 3-component vector helpers.
struct VoiceVec { float x, y, z; };
inline VoiceVec operator+(VoiceVec a, VoiceVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline VoiceVec operator-(VoiceVec a, VoiceVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline VoiceVec operator*(VoiceVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(VoiceVec a, VoiceVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline VoiceVec cross(VoiceVec a, VoiceVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(VoiceVec a) { return std::sqrt(dot(a, a)); }
inline VoiceVec normalize(VoiceVec a) { const float l = length(a); return l > 1e-5f ? a * (1.0f / l) : VoiceVec{0, 0, 0}; }
inline VoiceVec lerp(VoiceVec a, VoiceVec b, float t) { return a + (b - a) * t; }

// HandleVecLite: 3-component vector helpers.
struct HandleVecLite { float x, y, z; };
inline HandleVecLite operator+(HandleVecLite a, HandleVecLite b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline HandleVecLite operator-(HandleVecLite a, HandleVecLite b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline HandleVecLite operator*(HandleVecLite a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(HandleVecLite a, HandleVecLite b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline HandleVecLite cross(HandleVecLite a, HandleVecLite b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(HandleVecLite a) { return std::sqrt(dot(a, a)); }
inline HandleVecLite normalize(HandleVecLite a) { const float l = length(a); return l > 1e-6f ? a * (1.0f / l) : HandleVecLite{0, 0, 0}; }
inline HandleVecLite lerp(HandleVecLite a, HandleVecLite b, float t) { return a + (b - a) * t; }

// EpochRegistry: generation-counted resource handles for frame-graph passes.
struct HandleEpochRegistry { uint32_t index : 20; uint32_t gen : 12; };
template <typename T>
class EpochRegistry {
public:
    HandleEpochRegistry create(T v) {
        uint32_t i;
        if (!free_.empty()) { i = free_.back(); free_.pop_back(); }
        else { i = static_cast<uint32_t>(items_.size()); items_.emplace_back(); gens_.push_back(1); }
        items_[i] = std::move(v);
        return {i, gens_[i]};
    }
    T* get(HandleEpochRegistry h) { return h.index < items_.size() && gens_[h.index] == h.gen ? &items_[h.index] : nullptr; }
    void destroy(HandleEpochRegistry h) {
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

inline uint32_t hashEpochMixLocal(const void* data, size_t n, uint32_t seed = 0xF12AAB7Cu) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xBE6F5EC9u; k = (k << 15) | (k >> 17); k *= 0x9A8DF537u;
        h ^= k; h = (h << 13) | (h >> 19); h = h * 5 + 0xD5DCB62Eu;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xBE6F5EC9u; t = (t << 15) | (t >> 17); t *= 0x9A8DF537u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

enum class CellKindLocal : uint16_t {
    Resolved = 0,
    Ducked = 1,
    Shared = 8,
    None = 3,
    Active = 9,
    Visible = 5,
    Idle = 6,
    Culled = 7,
    Interpolated = 10,
    Staged = 36,
    Sensor = 20,
    Unreliable = 11
};
inline const char* toString(CellKindLocal v) {
    switch (v) {
        case CellKindLocal::Resolved: return "Resolved";
        case CellKindLocal::Ducked: return "Ducked";
        case CellKindLocal::Shared: return "Shared";
        case CellKindLocal::None: return "None";
        case CellKindLocal::Active: return "Active";
        case CellKindLocal::Visible: return "Visible";
        case CellKindLocal::Idle: return "Idle";
        case CellKindLocal::Culled: return "Culled";
        case CellKindLocal::Interpolated: return "Interpolated";
        case CellKindLocal::Staged: return "Staged";
        case CellKindLocal::Sensor: return "Sensor";
        case CellKindLocal::Unreliable: return "Unreliable";
    }
    return "?";
}

// ContactVecDense: 3-component vector helpers.
struct ContactVecDense { float x, y, z; };
inline ContactVecDense operator+(ContactVecDense a, ContactVecDense b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline ContactVecDense operator-(ContactVecDense a, ContactVecDense b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline ContactVecDense operator*(ContactVecDense a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(ContactVecDense a, ContactVecDense b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline ContactVecDense cross(ContactVecDense a, ContactVecDense b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(ContactVecDense a) { return std::sqrt(dot(a, a)); }
inline ContactVecDense normalize(ContactVecDense a) { const float l = length(a); return l > 1e-6f ? a * (1.0f / l) : ContactVecDense{0, 0, 0}; }
inline ContactVecDense lerp(ContactVecDense a, ContactVecDense b, float t) { return a + (b - a) * t; }

enum class LayerKindSparse : uint16_t {
    Shared = 0,
    Occluded = 4,
    Closed = 2,
    Trigger = 12,
    Static = 16,
    Clean = 5,
    Ready = 24,
    Resolved = 7,
    None = 8,
    Looping = 18,
    Dynamic = 10,
    Stalled = 44,
    Open = 25,
    Reliable = 52,
    Authoritative = 14,
    Muted = 30,
    Late = 64,
    Corrected = 34,
    Sequenced = 19,
    Staged = 76,
    OneShot = 20,
    Sleeping = 42,
    Predicted = 88
};
inline const char* toString(LayerKindSparse v) {
    switch (v) {
        case LayerKindSparse::Shared: return "Shared";
        case LayerKindSparse::Occluded: return "Occluded";
        case LayerKindSparse::Closed: return "Closed";
        case LayerKindSparse::Trigger: return "Trigger";
        case LayerKindSparse::Static: return "Static";
        case LayerKindSparse::Clean: return "Clean";
        case LayerKindSparse::Ready: return "Ready";
        case LayerKindSparse::Resolved: return "Resolved";
        case LayerKindSparse::None: return "None";
        case LayerKindSparse::Looping: return "Looping";
        case LayerKindSparse::Dynamic: return "Dynamic";
        case LayerKindSparse::Stalled: return "Stalled";
        case LayerKindSparse::Open: return "Open";
        case LayerKindSparse::Reliable: return "Reliable";
        case LayerKindSparse::Authoritative: return "Authoritative";
        case LayerKindSparse::Muted: return "Muted";
        case LayerKindSparse::Late: return "Late";
        case LayerKindSparse::Corrected: return "Corrected";
        case LayerKindSparse::Sequenced: return "Sequenced";
        case LayerKindSparse::Staged: return "Staged";
        case LayerKindSparse::OneShot: return "OneShot";
        case LayerKindSparse::Sleeping: return "Sleeping";
        case LayerKindSparse::Predicted: return "Predicted";
    }
    return "?";
}

// CellVecDense: 3-component vector helpers.
struct CellVecDense { float x, y, z; };
inline CellVecDense operator+(CellVecDense a, CellVecDense b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline CellVecDense operator-(CellVecDense a, CellVecDense b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline CellVecDense operator*(CellVecDense a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(CellVecDense a, CellVecDense b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline CellVecDense cross(CellVecDense a, CellVecDense b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(CellVecDense a) { return std::sqrt(dot(a, a)); }
inline CellVecDense normalize(CellVecDense a) { const float l = length(a); return l > 1e-6f ? a * (1.0f / l) : CellVecDense{0, 0, 0}; }
inline CellVecDense lerp(CellVecDense a, CellVecDense b, float t) { return a + (b - a) * t; }

// HandleVecEx: 3-component vector helpers.
struct HandleVecEx { float x, y, z; };
inline HandleVecEx operator+(HandleVecEx a, HandleVecEx b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline HandleVecEx operator-(HandleVecEx a, HandleVecEx b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline HandleVecEx operator*(HandleVecEx a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(HandleVecEx a, HandleVecEx b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline HandleVecEx cross(HandleVecEx a, HandleVecEx b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(HandleVecEx a) { return std::sqrt(dot(a, a)); }
inline HandleVecEx normalize(HandleVecEx a) { const float l = length(a); return l > 1e-5f ? a * (1.0f / l) : HandleVecEx{0, 0, 0}; }
inline HandleVecEx lerp(HandleVecEx a, HandleVecEx b, float t) { return a + (b - a) * t; }

inline uint32_t hashSocketMix(const void* data, size_t n, uint32_t seed = 0xA2AB4BE1u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x6A51E845u; k = (k << 17) | (k >> 15); k *= 0x80B6C66Bu;
        h ^= k; h = (h << 12) | (h >> 20); h = h * 5 + 0x815DD808u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x6A51E845u; t = (t << 17) | (t >> 15); t *= 0x80B6C66Bu;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

enum class SlotMode : uint16_t {
    Resident = 0,
    Pending = 1,
    OneShot = 8,
    Muted = 3,
    Authoritative = 4,
    Duplicate = 10,
    Staged = 6,
    Trigger = 14,
    Unique = 16,
    Shared = 9,
    Evicted = 20,
    Clean = 22,
    Sequenced = 24,
    Predicted = 26,
    Static = 15,
    Faded = 30,
    Lost = 17,
    Interpolated = 18,
    Unreliable = 36,
    Late = 76,
    Awake = 21,
    Kinematic = 23,
    Ready = 88,
    Idle = 25,
    Visible = 48,
    Sleeping = 100,
    Open = 27,
    Queued = 54,
    Streaming = 28,
    None = 116,
    Retired = 60
};
inline const char* toString(SlotMode v) {
    switch (v) {
        case SlotMode::Resident: return "Resident";
        case SlotMode::Pending: return "Pending";
        case SlotMode::OneShot: return "OneShot";
        case SlotMode::Muted: return "Muted";
        case SlotMode::Authoritative: return "Authoritative";
        case SlotMode::Duplicate: return "Duplicate";
        case SlotMode::Staged: return "Staged";
        case SlotMode::Trigger: return "Trigger";
        case SlotMode::Unique: return "Unique";
        case SlotMode::Shared: return "Shared";
        case SlotMode::Evicted: return "Evicted";
        case SlotMode::Clean: return "Clean";
        case SlotMode::Sequenced: return "Sequenced";
        case SlotMode::Predicted: return "Predicted";
        case SlotMode::Static: return "Static";
        case SlotMode::Faded: return "Faded";
        case SlotMode::Lost: return "Lost";
        case SlotMode::Interpolated: return "Interpolated";
        case SlotMode::Unreliable: return "Unreliable";
        case SlotMode::Late: return "Late";
        case SlotMode::Awake: return "Awake";
        case SlotMode::Kinematic: return "Kinematic";
        case SlotMode::Ready: return "Ready";
        case SlotMode::Idle: return "Idle";
        case SlotMode::Visible: return "Visible";
        case SlotMode::Sleeping: return "Sleeping";
        case SlotMode::Open: return "Open";
        case SlotMode::Queued: return "Queued";
        case SlotMode::Streaming: return "Streaming";
        case SlotMode::None: return "None";
        case SlotMode::Retired: return "Retired";
    }
    return "?";
}

inline uint32_t hashBucketMix(const void* data, size_t n, uint32_t seed = 0xEFC77644u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x082DE34Du; k = (k << 16) | (k >> 16); k *= 0xF2CA5597u;
        h ^= k; h = (h << 14) | (h >> 18); h = h * 5 + 0x109EB7DCu;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x082DE34Du; t = (t << 16) | (t >> 16); t *= 0xF2CA5597u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

} // namespace ath::render
