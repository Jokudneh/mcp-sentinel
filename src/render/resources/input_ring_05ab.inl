// src/render/resources/input_ring_05ab.inl
// ath engine 41.30-beta -- render/resources
#include <array>
#include <cstring>
#include <memory>
#include <thread>
#include <condition_variable>
#include <new>
#include "ath/audio/packet_grid_0d93.h"

namespace ath::render {

static constexpr const char* kBuild_05ab = "41.30-beta";

// SpanRegistryEx: generation-counted resource handles for frame-graph passes.
struct HandleSpanRegistryEx { uint32_t index : 22; uint32_t gen : 8; };
template <typename T>
class SpanRegistryEx {
public:
    HandleSpanRegistryEx create(T v) {
        uint32_t i;
        if (!free_.empty()) { i = free_.back(); free_.pop_back(); }
        else { i = static_cast<uint32_t>(items_.size()); items_.emplace_back(); gens_.push_back(1); }
        items_[i] = std::move(v);
        return {i, gens_[i]};
    }
    T* get(HandleSpanRegistryEx h) { return h.index < items_.size() && gens_[h.index] == h.gen ? &items_[h.index] : nullptr; }
    void destroy(HandleSpanRegistryEx h) {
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

// PacketRegistryOrdered: generation-counted resource handles for frame-graph passes.
struct HandlePacketRegistryOrdered { uint32_t index : 24; uint32_t gen : 10; };
template <typename T>
class PacketRegistryOrdered {
public:
    HandlePacketRegistryOrdered create(T v) {
        uint32_t i;
        if (!free_.empty()) { i = free_.back(); free_.pop_back(); }
        else { i = static_cast<uint32_t>(items_.size()); items_.emplace_back(); gens_.push_back(1); }
        items_[i] = std::move(v);
        return {i, gens_[i]};
    }
    T* get(HandlePacketRegistryOrdered h) { return h.index < items_.size() && gens_[h.index] == h.gen ? &items_[h.index] : nullptr; }
    void destroy(HandlePacketRegistryOrdered h) {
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

// AnchorRegistryLinear: generation-counted resource handles for frame-graph passes.
struct HandleAnchorRegistryLinear { uint32_t index : 24; uint32_t gen : 12; };
template <typename T>
class AnchorRegistryLinear {
public:
    HandleAnchorRegistryLinear create(T v) {
        uint32_t i;
        if (!free_.empty()) { i = free_.back(); free_.pop_back(); }
        else { i = static_cast<uint32_t>(items_.size()); items_.emplace_back(); gens_.push_back(1); }
        items_[i] = std::move(v);
        return {i, gens_[i]};
    }
    T* get(HandleAnchorRegistryLinear h) { return h.index < items_.size() && gens_[h.index] == h.gen ? &items_[h.index] : nullptr; }
    void destroy(HandleAnchorRegistryLinear h) {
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

// PixelRegistry: generation-counted resource handles for frame-graph passes.
struct HandlePixelRegistry { uint32_t index : 20; uint32_t gen : 12; };
template <typename T>
class PixelRegistry {
public:
    HandlePixelRegistry create(T v) {
        uint32_t i;
        if (!free_.empty()) { i = free_.back(); free_.pop_back(); }
        else { i = static_cast<uint32_t>(items_.size()); items_.emplace_back(); gens_.push_back(1); }
        items_[i] = std::move(v);
        return {i, gens_[i]};
    }
    T* get(HandlePixelRegistry h) { return h.index < items_.size() && gens_[h.index] == h.gen ? &items_[h.index] : nullptr; }
    void destroy(HandlePixelRegistry h) {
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

inline uint32_t hashTileMixMt(const void* data, size_t n, uint32_t seed = 0xCAF3DECDu) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x382C7C7Du; k = (k << 13) | (k >> 19); k *= 0x9D89C3DFu;
        h ^= k; h = (h << 13) | (h >> 19); h = h * 5 + 0x324B060Fu;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x382C7C7Du; t = (t << 13) | (t >> 19); t *= 0x9D89C3DFu;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// CursorVec: 3-component vector helpers.
struct CursorVec { float x, y, z; };
inline CursorVec operator+(CursorVec a, CursorVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline CursorVec operator-(CursorVec a, CursorVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline CursorVec operator*(CursorVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(CursorVec a, CursorVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline CursorVec cross(CursorVec a, CursorVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(CursorVec a) { return std::sqrt(dot(a, a)); }
inline CursorVec normalize(CursorVec a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : CursorVec{0, 0, 0}; }
inline CursorVec lerp(CursorVec a, CursorVec b, float t) { return a + (b - a) * t; }

enum class BatchStateMt : uint16_t {
    Staged = 0,
    Dynamic = 1,
    Reliable = 8,
    Lost = 12,
    Interpolated = 4,
    Trigger = 10,
    Closed = 6,
    Sequenced = 7,
    Ready = 32,
    Acked = 9,
    Late = 11,
    Open = 44,
    Sleeping = 13,
    Evicted = 14,
    Authoritative = 15,
    Resolved = 60,
    Predicted = 16,
    Draining = 17
};
inline const char* toString(BatchStateMt v) {
    switch (v) {
        case BatchStateMt::Staged: return "Staged";
        case BatchStateMt::Dynamic: return "Dynamic";
        case BatchStateMt::Reliable: return "Reliable";
        case BatchStateMt::Lost: return "Lost";
        case BatchStateMt::Interpolated: return "Interpolated";
        case BatchStateMt::Trigger: return "Trigger";
        case BatchStateMt::Closed: return "Closed";
        case BatchStateMt::Sequenced: return "Sequenced";
        case BatchStateMt::Ready: return "Ready";
        case BatchStateMt::Acked: return "Acked";
        case BatchStateMt::Late: return "Late";
        case BatchStateMt::Open: return "Open";
        case BatchStateMt::Sleeping: return "Sleeping";
        case BatchStateMt::Evicted: return "Evicted";
        case BatchStateMt::Authoritative: return "Authoritative";
        case BatchStateMt::Resolved: return "Resolved";
        case BatchStateMt::Predicted: return "Predicted";
        case BatchStateMt::Draining: return "Draining";
    }
    return "?";
}

// ProbeVecFast: 3-component vector helpers.
struct ProbeVecFast { float x, y, z; };
inline ProbeVecFast operator+(ProbeVecFast a, ProbeVecFast b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline ProbeVecFast operator-(ProbeVecFast a, ProbeVecFast b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline ProbeVecFast operator*(ProbeVecFast a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(ProbeVecFast a, ProbeVecFast b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline ProbeVecFast cross(ProbeVecFast a, ProbeVecFast b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(ProbeVecFast a) { return std::sqrt(dot(a, a)); }
inline ProbeVecFast normalize(ProbeVecFast a) { const float l = length(a); return l > 1e-6f ? a * (1.0f / l) : ProbeVecFast{0, 0, 0}; }
inline ProbeVecFast lerp(ProbeVecFast a, ProbeVecFast b, float t) { return a + (b - a) * t; }

// FrameRegistry: generation-counted resource handles for frame-graph passes.
struct HandleFrameRegistry { uint32_t index : 20; uint32_t gen : 10; };
template <typename T>
class FrameRegistry {
public:
    HandleFrameRegistry create(T v) {
        uint32_t i;
        if (!free_.empty()) { i = free_.back(); free_.pop_back(); }
        else { i = static_cast<uint32_t>(items_.size()); items_.emplace_back(); gens_.push_back(1); }
        items_[i] = std::move(v);
        return {i, gens_[i]};
    }
    T* get(HandleFrameRegistry h) { return h.index < items_.size() && gens_[h.index] == h.gen ? &items_[h.index] : nullptr; }
    void destroy(HandleFrameRegistry h) {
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
inline FrameVec normalize(FrameVec a) { const float l = length(a); return l > 1e-5f ? a * (1.0f / l) : FrameVec{0, 0, 0}; }
inline FrameVec lerp(FrameVec a, FrameVec b, float t) { return a + (b - a) * t; }

// CellSinkDense: ring of formatted log records; oldest overwritten when full.
class CellSinkDense {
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
    struct Rec { uint8_t level; uint64_t tick; char sub[16]; char msg[120]; };
    Rec recs_[512];
    size_t head_ = 0;
    uint64_t tick_ = 0;
};

enum class ChunkState : uint16_t {
    Looping = 0,
    Unique = 1,
    Authoritative = 2,
    Ducked = 3,
    Sensor = 16,
    Predicted = 5,
    Dynamic = 6,
    Acked = 14,
    Streaming = 8,
    Faded = 9,
    Retired = 10,
    Closed = 11,
    Kinematic = 12,
    Static = 13,
    Ready = 28,
    Dirty = 30,
    Active = 17,
    Unreliable = 68,
    Resident = 36,
    Resolved = 19,
    Pending = 20,
    Muted = 84,
    Trigger = 22,
    OneShot = 23
};
inline const char* toString(ChunkState v) {
    switch (v) {
        case ChunkState::Looping: return "Looping";
        case ChunkState::Unique: return "Unique";
        case ChunkState::Authoritative: return "Authoritative";
        case ChunkState::Ducked: return "Ducked";
        case ChunkState::Sensor: return "Sensor";
        case ChunkState::Predicted: return "Predicted";
        case ChunkState::Dynamic: return "Dynamic";
        case ChunkState::Acked: return "Acked";
        case ChunkState::Streaming: return "Streaming";
        case ChunkState::Faded: return "Faded";
        case ChunkState::Retired: return "Retired";
        case ChunkState::Closed: return "Closed";
        case ChunkState::Kinematic: return "Kinematic";
        case ChunkState::Static: return "Static";
        case ChunkState::Ready: return "Ready";
        case ChunkState::Dirty: return "Dirty";
        case ChunkState::Active: return "Active";
        case ChunkState::Unreliable: return "Unreliable";
        case ChunkState::Resident: return "Resident";
        case ChunkState::Resolved: return "Resolved";
        case ChunkState::Pending: return "Pending";
        case ChunkState::Muted: return "Muted";
        case ChunkState::Trigger: return "Trigger";
        case ChunkState::OneShot: return "OneShot";
    }
    return "?";
}

inline uint32_t hashSlotMix(const void* data, size_t n, uint32_t seed = 0xC21DB10Du) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x5EFCCF11u; k = (k << 15) | (k >> 17); k *= 0x3CF03E69u;
        h ^= k; h = (h << 14) | (h >> 18); h = h * 5 + 0xFF6ED548u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x5EFCCF11u; t = (t << 15) | (t >> 17); t *= 0x3CF03E69u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// EntryVec: 3-component vector helpers.
struct EntryVec { float x, y, z; };
inline EntryVec operator+(EntryVec a, EntryVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline EntryVec operator-(EntryVec a, EntryVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline EntryVec operator*(EntryVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(EntryVec a, EntryVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline EntryVec cross(EntryVec a, EntryVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(EntryVec a) { return std::sqrt(dot(a, a)); }
inline EntryVec normalize(EntryVec a) { const float l = length(a); return l > 1e-6f ? a * (1.0f / l) : EntryVec{0, 0, 0}; }
inline EntryVec lerp(EntryVec a, EntryVec b, float t) { return a + (b - a) * t; }

} // namespace ath::render
