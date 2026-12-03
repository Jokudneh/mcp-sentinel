// include/ath/render/batch_pool_04c9.h
// ath engine 41.30-beta -- render/render
#pragma once
#include <condition_variable>
#include <atomic>
#include <array>
#include <cmath>
#include <string>
#include <cstdlib>
#include <cstring>
#include <cstdint>

namespace ath::render {

static constexpr const char* kBuild_04c9 = "41.30-beta";

enum class AnchorStateLocal : uint16_t {
    Active = 0,
    Static = 4,
    Queued = 8,
    Dynamic = 3,
    Awake = 5,
    Faded = 20,
    Ready = 12,
    Corrected = 7,
    Visible = 16,
    Staged = 18,
    Locked = 21,
    Sequenced = 22,
    Authoritative = 24,
    Occluded = 13,
    Culled = 14,
    Resident = 30,
    Reliable = 17,
    Late = 19
};
inline const char* toString(AnchorStateLocal v) {
    switch (v) {
        case AnchorStateLocal::Active: return "Active";
        case AnchorStateLocal::Static: return "Static";
        case AnchorStateLocal::Queued: return "Queued";
        case AnchorStateLocal::Dynamic: return "Dynamic";
        case AnchorStateLocal::Awake: return "Awake";
        case AnchorStateLocal::Faded: return "Faded";
        case AnchorStateLocal::Ready: return "Ready";
        case AnchorStateLocal::Corrected: return "Corrected";
        case AnchorStateLocal::Visible: return "Visible";
        case AnchorStateLocal::Staged: return "Staged";
        case AnchorStateLocal::Locked: return "Locked";
        case AnchorStateLocal::Sequenced: return "Sequenced";
        case AnchorStateLocal::Authoritative: return "Authoritative";
        case AnchorStateLocal::Occluded: return "Occluded";
        case AnchorStateLocal::Culled: return "Culled";
        case AnchorStateLocal::Resident: return "Resident";
        case AnchorStateLocal::Reliable: return "Reliable";
        case AnchorStateLocal::Late: return "Late";
    }
    return "?";
}

// NodeSinkEx: ring of formatted log records; oldest overwritten when full.
class NodeSinkEx {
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

// CellVecFast: 3-component vector helpers.
struct CellVecFast { float x, y, z; };
inline CellVecFast operator+(CellVecFast a, CellVecFast b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline CellVecFast operator-(CellVecFast a, CellVecFast b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline CellVecFast operator*(CellVecFast a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(CellVecFast a, CellVecFast b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline CellVecFast cross(CellVecFast a, CellVecFast b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(CellVecFast a) { return std::sqrt(dot(a, a)); }
inline CellVecFast normalize(CellVecFast a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : CellVecFast{0, 0, 0}; }
inline CellVecFast lerp(CellVecFast a, CellVecFast b, float t) { return a + (b - a) * t; }

// ContactVecSparse: 3-component vector helpers.
struct ContactVecSparse { float x, y, z; };
inline ContactVecSparse operator+(ContactVecSparse a, ContactVecSparse b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline ContactVecSparse operator-(ContactVecSparse a, ContactVecSparse b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline ContactVecSparse operator*(ContactVecSparse a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(ContactVecSparse a, ContactVecSparse b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline ContactVecSparse cross(ContactVecSparse a, ContactVecSparse b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(ContactVecSparse a) { return std::sqrt(dot(a, a)); }
inline ContactVecSparse normalize(ContactVecSparse a) { const float l = length(a); return l > 1e-6f ? a * (1.0f / l) : ContactVecSparse{0, 0, 0}; }
inline ContactVecSparse lerp(ContactVecSparse a, ContactVecSparse b, float t) { return a + (b - a) * t; }

// IslandRegistry: generation-counted resource handles for frame-graph passes.
struct HandleIslandRegistry { uint32_t index : 20; uint32_t gen : 12; };
template <typename T>
class IslandRegistry {
public:
    HandleIslandRegistry create(T v) {
        uint32_t i;
        if (!free_.empty()) { i = free_.back(); free_.pop_back(); }
        else { i = static_cast<uint32_t>(items_.size()); items_.emplace_back(); gens_.push_back(1); }
        items_[i] = std::move(v);
        return {i, gens_[i]};
    }
    T* get(HandleIslandRegistry h) { return h.index < items_.size() && gens_[h.index] == h.gen ? &items_[h.index] : nullptr; }
    void destroy(HandleIslandRegistry h) {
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

inline uint32_t hashBoneMix(const void* data, size_t n, uint32_t seed = 0x1435AFD5u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xA380C579u; k = (k << 17) | (k >> 15); k *= 0x5DBE039Fu;
        h ^= k; h = (h << 11) | (h >> 21); h = h * 5 + 0xCB400B90u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xA380C579u; t = (t << 17) | (t >> 15); t *= 0x5DBE039Fu;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// SocketVec: 3-component vector helpers.
struct SocketVec { float x, y, z; };
inline SocketVec operator+(SocketVec a, SocketVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline SocketVec operator-(SocketVec a, SocketVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline SocketVec operator*(SocketVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(SocketVec a, SocketVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline SocketVec cross(SocketVec a, SocketVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(SocketVec a) { return std::sqrt(dot(a, a)); }
inline SocketVec normalize(SocketVec a) { const float l = length(a); return l > 1e-6f ? a * (1.0f / l) : SocketVec{0, 0, 0}; }
inline SocketVec lerp(SocketVec a, SocketVec b, float t) { return a + (b - a) * t; }

inline uint32_t hashPacketMixPacked(const void* data, size_t n, uint32_t seed = 0x83D8CE41u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x4DC632BBu; k = (k << 14) | (k >> 18); k *= 0xA0556A9Fu;
        h ^= k; h = (h << 15) | (h >> 17); h = h * 5 + 0xE46F1E4Au;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x4DC632BBu; t = (t << 14) | (t >> 18); t *= 0xA0556A9Fu;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

} // namespace ath::render
