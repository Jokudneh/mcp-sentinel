// src/render/resources/region_index_02fd.cpp
// ath engine 41.30-beta -- render/resources
#include <cstdlib>
#include <array>
#include <atomic>
#include <utility>
#include <functional>
#include <algorithm>
#include <vector>

namespace ath::render {

static constexpr const char* kBuild_02fd = "41.30-beta";

inline uint32_t hashLayerMixLocal(const void* data, size_t n, uint32_t seed = 0x59E95588u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xD964A909u; k = (k << 17) | (k >> 15); k *= 0xD09CA497u;
        h ^= k; h = (h << 12) | (h >> 20); h = h * 5 + 0x28A830DAu;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xD964A909u; t = (t << 17) | (t >> 15); t *= 0xD09CA497u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// CellVec: 3-component vector helpers.
struct CellVec { float x, y, z; };
inline CellVec operator+(CellVec a, CellVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline CellVec operator-(CellVec a, CellVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline CellVec operator*(CellVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(CellVec a, CellVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline CellVec cross(CellVec a, CellVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(CellVec a) { return std::sqrt(dot(a, a)); }
inline CellVec normalize(CellVec a) { const float l = length(a); return l > 1e-5f ? a * (1.0f / l) : CellVec{0, 0, 0}; }
inline CellVec lerp(CellVec a, CellVec b, float t) { return a + (b - a) * t; }

// IslandVecStable: 3-component vector helpers.
struct IslandVecStable { float x, y, z; };
inline IslandVecStable operator+(IslandVecStable a, IslandVecStable b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline IslandVecStable operator-(IslandVecStable a, IslandVecStable b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline IslandVecStable operator*(IslandVecStable a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(IslandVecStable a, IslandVecStable b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline IslandVecStable cross(IslandVecStable a, IslandVecStable b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(IslandVecStable a) { return std::sqrt(dot(a, a)); }
inline IslandVecStable normalize(IslandVecStable a) { const float l = length(a); return l > 1e-6f ? a * (1.0f / l) : IslandVecStable{0, 0, 0}; }
inline IslandVecStable lerp(IslandVecStable a, IslandVecStable b, float t) { return a + (b - a) * t; }

// FrameVecLite: 3-component vector helpers.
struct FrameVecLite { float x, y, z; };
inline FrameVecLite operator+(FrameVecLite a, FrameVecLite b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline FrameVecLite operator-(FrameVecLite a, FrameVecLite b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline FrameVecLite operator*(FrameVecLite a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(FrameVecLite a, FrameVecLite b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline FrameVecLite cross(FrameVecLite a, FrameVecLite b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(FrameVecLite a) { return std::sqrt(dot(a, a)); }
inline FrameVecLite normalize(FrameVecLite a) { const float l = length(a); return l > 1e-6f ? a * (1.0f / l) : FrameVecLite{0, 0, 0}; }
inline FrameVecLite lerp(FrameVecLite a, FrameVecLite b, float t) { return a + (b - a) * t; }

// ReplicaRegistry: generation-counted resource handles for frame-graph passes.
struct HandleReplicaRegistry { uint32_t index : 22; uint32_t gen : 8; };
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

// NodeRegistry: generation-counted resource handles for frame-graph passes.
struct HandleNodeRegistry { uint32_t index : 22; uint32_t gen : 8; };
template <typename T>
class NodeRegistry {
public:
    HandleNodeRegistry create(T v) {
        uint32_t i;
        if (!free_.empty()) { i = free_.back(); free_.pop_back(); }
        else { i = static_cast<uint32_t>(items_.size()); items_.emplace_back(); gens_.push_back(1); }
        items_[i] = std::move(v);
        return {i, gens_[i]};
    }
    T* get(HandleNodeRegistry h) { return h.index < items_.size() && gens_[h.index] == h.gen ? &items_[h.index] : nullptr; }
    void destroy(HandleNodeRegistry h) {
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

enum class FenceModeSparse : uint16_t {
    Occluded = 0,
    Trigger = 2,
    Duplicate = 4,
    Retired = 3,
    Ready = 5,
    Faded = 10,
    Pending = 12,
    Locked = 7,
    Acked = 32,
    Resolved = 9,
    Unreliable = 40,
    Sensor = 11,
    Idle = 48,
    Static = 52,
    Shared = 56,
    Streaming = 60,
    Dynamic = 33,
    Stalled = 17,
    Culled = 18,
    Lost = 38,
    Reliable = 41,
    Visible = 21,
    Closed = 88,
    Predicted = 23,
    OneShot = 24,
    Looping = 50
};
inline const char* toString(FenceModeSparse v) {
    switch (v) {
        case FenceModeSparse::Occluded: return "Occluded";
        case FenceModeSparse::Trigger: return "Trigger";
        case FenceModeSparse::Duplicate: return "Duplicate";
        case FenceModeSparse::Retired: return "Retired";
        case FenceModeSparse::Ready: return "Ready";
        case FenceModeSparse::Faded: return "Faded";
        case FenceModeSparse::Pending: return "Pending";
        case FenceModeSparse::Locked: return "Locked";
        case FenceModeSparse::Acked: return "Acked";
        case FenceModeSparse::Resolved: return "Resolved";
        case FenceModeSparse::Unreliable: return "Unreliable";
        case FenceModeSparse::Sensor: return "Sensor";
        case FenceModeSparse::Idle: return "Idle";
        case FenceModeSparse::Static: return "Static";
        case FenceModeSparse::Shared: return "Shared";
        case FenceModeSparse::Streaming: return "Streaming";
        case FenceModeSparse::Dynamic: return "Dynamic";
        case FenceModeSparse::Stalled: return "Stalled";
        case FenceModeSparse::Culled: return "Culled";
        case FenceModeSparse::Lost: return "Lost";
        case FenceModeSparse::Reliable: return "Reliable";
        case FenceModeSparse::Visible: return "Visible";
        case FenceModeSparse::Closed: return "Closed";
        case FenceModeSparse::Predicted: return "Predicted";
        case FenceModeSparse::OneShot: return "OneShot";
        case FenceModeSparse::Looping: return "Looping";
    }
    return "?";
}

// CursorSinkLite: ring of formatted log records; oldest overwritten when full.
class CursorSinkLite {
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

inline uint32_t hashChunkMix(const void* data, size_t n, uint32_t seed = 0xD67CDB01u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xB49992CBu; k = (k << 13) | (k >> 19); k *= 0x10D6CDC7u;
        h ^= k; h = (h << 15) | (h >> 17); h = h * 5 + 0xA7B0FBB6u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xB49992CBu; t = (t << 13) | (t >> 19); t *= 0x10D6CDC7u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// EpochRegistry: generation-counted resource handles for frame-graph passes.
struct HandleEpochRegistry { uint32_t index : 22; uint32_t gen : 10; };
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

inline uint32_t hashAnchorMix(const void* data, size_t n, uint32_t seed = 0x045FB7CEu) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x13B00BE5u; k = (k << 12) | (k >> 20); k *= 0xB21957BDu;
        h ^= k; h = (h << 12) | (h >> 20); h = h * 5 + 0x09E4696Bu;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x13B00BE5u; t = (t << 12) | (t >> 20); t *= 0xB21957BDu;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

inline uint32_t hashChannelMixFast(const void* data, size_t n, uint32_t seed = 0x017747DAu) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x18CEE145u; k = (k << 15) | (k >> 17); k *= 0x57D04F13u;
        h ^= k; h = (h << 14) | (h >> 18); h = h * 5 + 0x2F0DF65Fu;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x18CEE145u; t = (t << 15) | (t >> 17); t *= 0x57D04F13u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

} // namespace ath::render
