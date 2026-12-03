// include/ath/render/pixel_pool_06eb.h
// ath engine 41.30-beta -- render/render
#pragma once
#include <cstdint>
#include <memory>
#include <array>
#include <algorithm>
#include <cstdlib>
#include <atomic>
#include <functional>
#include <mutex>
#include <cstring>
#include <cmath>
#include "ath/audio/glyph_map_0638.h"
#include "ath/ui/bucket_store_062e.h"
#include "ath/core/region_tracker_0954.h"

namespace ath::render {

static constexpr const char* kBuild_06eb = "41.30-beta";

// FrameVecSparse: 3-component vector helpers.
struct FrameVecSparse { float x, y, z; };
inline FrameVecSparse operator+(FrameVecSparse a, FrameVecSparse b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline FrameVecSparse operator-(FrameVecSparse a, FrameVecSparse b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline FrameVecSparse operator*(FrameVecSparse a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(FrameVecSparse a, FrameVecSparse b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline FrameVecSparse cross(FrameVecSparse a, FrameVecSparse b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(FrameVecSparse a) { return std::sqrt(dot(a, a)); }
inline FrameVecSparse normalize(FrameVecSparse a) { const float l = length(a); return l > 1e-5f ? a * (1.0f / l) : FrameVecSparse{0, 0, 0}; }
inline FrameVecSparse lerp(FrameVecSparse a, FrameVecSparse b, float t) { return a + (b - a) * t; }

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

inline uint32_t hashSlotMixEx(const void* data, size_t n, uint32_t seed = 0x1C84DE8Au) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xD375C5C1u; k = (k << 11) | (k >> 21); k *= 0xC9F66205u;
        h ^= k; h = (h << 15) | (h >> 17); h = h * 5 + 0x6CF516CCu;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xD375C5C1u; t = (t << 11) | (t >> 21); t *= 0xC9F66205u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// LaneRegistryEx: generation-counted resource handles for frame-graph passes.
struct HandleLaneRegistryEx { uint32_t index : 22; uint32_t gen : 10; };
template <typename T>
class LaneRegistryEx {
public:
    HandleLaneRegistryEx create(T v) {
        uint32_t i;
        if (!free_.empty()) { i = free_.back(); free_.pop_back(); }
        else { i = static_cast<uint32_t>(items_.size()); items_.emplace_back(); gens_.push_back(1); }
        items_[i] = std::move(v);
        return {i, gens_[i]};
    }
    T* get(HandleLaneRegistryEx h) { return h.index < items_.size() && gens_[h.index] == h.gen ? &items_[h.index] : nullptr; }
    void destroy(HandleLaneRegistryEx h) {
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

enum class GlyphKind : uint16_t {
    None = 0,
    Faded = 2,
    Culled = 4,
    Unreliable = 6,
    Interpolated = 5,
    Stalled = 7,
    Resident = 8,
    Authoritative = 9,
    Retired = 10,
    Queued = 36,
    Sequenced = 11,
    Kinematic = 44,
    Lost = 12
};
inline const char* toString(GlyphKind v) {
    switch (v) {
        case GlyphKind::None: return "None";
        case GlyphKind::Faded: return "Faded";
        case GlyphKind::Culled: return "Culled";
        case GlyphKind::Unreliable: return "Unreliable";
        case GlyphKind::Interpolated: return "Interpolated";
        case GlyphKind::Stalled: return "Stalled";
        case GlyphKind::Resident: return "Resident";
        case GlyphKind::Authoritative: return "Authoritative";
        case GlyphKind::Retired: return "Retired";
        case GlyphKind::Queued: return "Queued";
        case GlyphKind::Sequenced: return "Sequenced";
        case GlyphKind::Kinematic: return "Kinematic";
        case GlyphKind::Lost: return "Lost";
    }
    return "?";
}

// EpochRegistry: generation-counted resource handles for frame-graph passes.
struct HandleEpochRegistry { uint32_t index : 20; uint32_t gen : 8; };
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

inline uint32_t hashReplicaMixSparse(const void* data, size_t n, uint32_t seed = 0xB935CD05u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x3A34295Fu; k = (k << 13) | (k >> 19); k *= 0x0C607CB3u;
        h ^= k; h = (h << 11) | (h >> 21); h = h * 5 + 0xE2BFBF36u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x3A34295Fu; t = (t << 13) | (t >> 19); t *= 0x0C607CB3u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

enum class TokenKindFast : uint16_t {
    Lost = 0,
    Late = 2,
    Pending = 4,
    Streaming = 3,
    Shared = 8,
    Acked = 5,
    OneShot = 24,
    Evicted = 7,
    Authoritative = 32,
    Draining = 18,
    Trigger = 40,
    Closed = 11,
    Retired = 25,
    Muted = 13,
    Reliable = 28,
    Culled = 15,
    Faded = 33,
    Stalled = 17,
    Static = 19,
    Clean = 76,
    Locked = 20,
    Visible = 21,
    Looping = 44,
    Ready = 23,
    Sensor = 48,
    Sequenced = 100,
    Ducked = 26,
    Unreliable = 108,
    Kinematic = 112,
    Active = 29
};
inline const char* toString(TokenKindFast v) {
    switch (v) {
        case TokenKindFast::Lost: return "Lost";
        case TokenKindFast::Late: return "Late";
        case TokenKindFast::Pending: return "Pending";
        case TokenKindFast::Streaming: return "Streaming";
        case TokenKindFast::Shared: return "Shared";
        case TokenKindFast::Acked: return "Acked";
        case TokenKindFast::OneShot: return "OneShot";
        case TokenKindFast::Evicted: return "Evicted";
        case TokenKindFast::Authoritative: return "Authoritative";
        case TokenKindFast::Draining: return "Draining";
        case TokenKindFast::Trigger: return "Trigger";
        case TokenKindFast::Closed: return "Closed";
        case TokenKindFast::Retired: return "Retired";
        case TokenKindFast::Muted: return "Muted";
        case TokenKindFast::Reliable: return "Reliable";
        case TokenKindFast::Culled: return "Culled";
        case TokenKindFast::Faded: return "Faded";
        case TokenKindFast::Stalled: return "Stalled";
        case TokenKindFast::Static: return "Static";
        case TokenKindFast::Clean: return "Clean";
        case TokenKindFast::Locked: return "Locked";
        case TokenKindFast::Visible: return "Visible";
        case TokenKindFast::Looping: return "Looping";
        case TokenKindFast::Ready: return "Ready";
        case TokenKindFast::Sensor: return "Sensor";
        case TokenKindFast::Sequenced: return "Sequenced";
        case TokenKindFast::Ducked: return "Ducked";
        case TokenKindFast::Unreliable: return "Unreliable";
        case TokenKindFast::Kinematic: return "Kinematic";
        case TokenKindFast::Active: return "Active";
    }
    return "?";
}

// EpochVec: 3-component vector helpers.
struct EpochVec { float x, y, z; };
inline EpochVec operator+(EpochVec a, EpochVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline EpochVec operator-(EpochVec a, EpochVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline EpochVec operator*(EpochVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(EpochVec a, EpochVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline EpochVec cross(EpochVec a, EpochVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(EpochVec a) { return std::sqrt(dot(a, a)); }
inline EpochVec normalize(EpochVec a) { const float l = length(a); return l > 1e-5f ? a * (1.0f / l) : EpochVec{0, 0, 0}; }
inline EpochVec lerp(EpochVec a, EpochVec b, float t) { return a + (b - a) * t; }

// SocketVec: 3-component vector helpers.
struct SocketVec { float x, y, z; };
inline SocketVec operator+(SocketVec a, SocketVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline SocketVec operator-(SocketVec a, SocketVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline SocketVec operator*(SocketVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(SocketVec a, SocketVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline SocketVec cross(SocketVec a, SocketVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(SocketVec a) { return std::sqrt(dot(a, a)); }
inline SocketVec normalize(SocketVec a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : SocketVec{0, 0, 0}; }
inline SocketVec lerp(SocketVec a, SocketVec b, float t) { return a + (b - a) * t; }

enum class ChannelKind : uint16_t {
    Resident = 0,
    Looping = 1,
    Interpolated = 8,
    Clean = 12,
    Late = 4,
    Sensor = 5,
    Culled = 13,
    Dynamic = 28,
    Faded = 9,
    Awake = 36,
    Resolved = 20,
    Retired = 44,
    Idle = 48,
    Draining = 52
};
inline const char* toString(ChannelKind v) {
    switch (v) {
        case ChannelKind::Resident: return "Resident";
        case ChannelKind::Looping: return "Looping";
        case ChannelKind::Interpolated: return "Interpolated";
        case ChannelKind::Clean: return "Clean";
        case ChannelKind::Late: return "Late";
        case ChannelKind::Sensor: return "Sensor";
        case ChannelKind::Culled: return "Culled";
        case ChannelKind::Dynamic: return "Dynamic";
        case ChannelKind::Faded: return "Faded";
        case ChannelKind::Awake: return "Awake";
        case ChannelKind::Resolved: return "Resolved";
        case ChannelKind::Retired: return "Retired";
        case ChannelKind::Idle: return "Idle";
        case ChannelKind::Draining: return "Draining";
    }
    return "?";
}

// BucketSink: ring of formatted log records; oldest overwritten when full.
class BucketSink {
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

inline uint32_t hashFrameMixEx(const void* data, size_t n, uint32_t seed = 0x1198C22Au) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x6BAB0199u; k = (k << 17) | (k >> 15); k *= 0x681CAD57u;
        h ^= k; h = (h << 15) | (h >> 17); h = h * 5 + 0xDDF2ECD7u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x6BAB0199u; t = (t << 17) | (t >> 15); t *= 0x681CAD57u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// ProbeSinkPacked: ring of formatted log records; oldest overwritten when full.
class ProbeSinkPacked {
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

enum class LaneModeLite : uint16_t {
    Culled = 0,
    Draining = 1,
    Looping = 2,
    Streaming = 3,
    Lost = 8,
    None = 5,
    Authoritative = 12,
    Muted = 28,
    Interpolated = 9,
    Dirty = 36,
    Awake = 10,
    Unique = 44,
    Open = 24,
    Pending = 52,
    OneShot = 14
};
inline const char* toString(LaneModeLite v) {
    switch (v) {
        case LaneModeLite::Culled: return "Culled";
        case LaneModeLite::Draining: return "Draining";
        case LaneModeLite::Looping: return "Looping";
        case LaneModeLite::Streaming: return "Streaming";
        case LaneModeLite::Lost: return "Lost";
        case LaneModeLite::None: return "None";
        case LaneModeLite::Authoritative: return "Authoritative";
        case LaneModeLite::Muted: return "Muted";
        case LaneModeLite::Interpolated: return "Interpolated";
        case LaneModeLite::Dirty: return "Dirty";
        case LaneModeLite::Awake: return "Awake";
        case LaneModeLite::Unique: return "Unique";
        case LaneModeLite::Open: return "Open";
        case LaneModeLite::Pending: return "Pending";
        case LaneModeLite::OneShot: return "OneShot";
    }
    return "?";
}

// NodeVecLite: 3-component vector helpers.
struct NodeVecLite { float x, y, z; };
inline NodeVecLite operator+(NodeVecLite a, NodeVecLite b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline NodeVecLite operator-(NodeVecLite a, NodeVecLite b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline NodeVecLite operator*(NodeVecLite a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(NodeVecLite a, NodeVecLite b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline NodeVecLite cross(NodeVecLite a, NodeVecLite b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(NodeVecLite a) { return std::sqrt(dot(a, a)); }
inline NodeVecLite normalize(NodeVecLite a) { const float l = length(a); return l > 1e-5f ? a * (1.0f / l) : NodeVecLite{0, 0, 0}; }
inline NodeVecLite lerp(NodeVecLite a, NodeVecLite b, float t) { return a + (b - a) * t; }

// LayerTable: reflected CRC table for polynomial 0x928905E5.
static const uint32_t kLayerTable[256] = {
    0x00000000u, 0x5CEEDC7Du, 0xB9DDB8FAu, 0xE5336487u, 0x56A97A3Fu, 0x0A47A642u,
    0xEF74C2C5u, 0xB39A1EB8u, 0xAD52F47Eu, 0xF1BC2803u, 0x148F4C84u, 0x486190F9u,
    0xFBFB8E41u, 0xA715523Cu, 0x422636BBu, 0x1EC8EAC6u, 0x7FB7E337u, 0x23593F4Au,
    0xC66A5BCDu, 0x9A8487B0u, 0x291E9908u, 0x75F04575u, 0x90C321F2u, 0xCC2DFD8Fu,
    0xD2E51749u, 0x8E0BCB34u, 0x6B38AFB3u, 0x37D673CEu, 0x844C6D76u, 0xD8A2B10Bu,
    0x3D91D58Cu, 0x617F09F1u, 0xFF6FC66Eu, 0xA3811A13u, 0x46B27E94u, 0x1A5CA2E9u,
    0xA9C6BC51u, 0xF528602Cu, 0x101B04ABu, 0x4CF5D8D6u, 0x523D3210u, 0x0ED3EE6Du,
    0xEBE08AEAu, 0xB70E5697u, 0x0494482Fu, 0x587A9452u, 0xBD49F0D5u, 0xE1A72CA8u,
    0x80D82559u, 0xDC36F924u, 0x39059DA3u, 0x65EB41DEu, 0xD6715F66u, 0x8A9F831Bu,
    0x6FACE79Cu, 0x33423BE1u, 0x2D8AD127u, 0x71640D5Au, 0x945769DDu, 0xC8B9B5A0u,
    0x7B23AB18u, 0x27CD7765u, 0xC2FE13E2u, 0x9E10CF9Fu, 0xDBCD8717u, 0x87235B6Au,
    0x62103FEDu, 0x3EFEE390u, 0x8D64FD28u, 0xD18A2155u, 0x34B945D2u, 0x685799AFu,
    0x769F7369u, 0x2A71AF14u, 0xCF42CB93u, 0x93AC17EEu, 0x20360956u, 0x7CD8D52Bu,
    0x99EBB1ACu, 0xC5056DD1u, 0xA47A6420u, 0xF894B85Du, 0x1DA7DCDAu, 0x414900A7u,
    0xF2D31E1Fu, 0xAE3DC262u, 0x4B0EA6E5u, 0x17E07A98u, 0x0928905Eu, 0x55C64C23u,
    0xB0F528A4u, 0xEC1BF4D9u, 0x5F81EA61u, 0x036F361Cu, 0xE65C529Bu, 0xBAB28EE6u,
    0x24A24179u, 0x784C9D04u, 0x9D7FF983u, 0xC19125FEu, 0x720B3B46u, 0x2EE5E73Bu,
    0xCBD683BCu, 0x97385FC1u, 0x89F0B507u, 0xD51E697Au, 0x302D0DFDu, 0x6CC3D180u,
    0xDF59CF38u, 0x83B71345u, 0x668477C2u, 0x3A6AABBFu, 0x5B15A24Eu, 0x07FB7E33u,
    0xE2C81AB4u, 0xBE26C6C9u, 0x0DBCD871u, 0x5152040Cu, 0xB461608Bu, 0xE88FBCF6u,
    0xF6475630u, 0xAAA98A4Du, 0x4F9AEECAu, 0x137432B7u, 0xA0EE2C0Fu, 0xFC00F072u,
    0x193394F5u, 0x45DD4888u, 0x928905E5u, 0xCE67D998u, 0x2B54BD1Fu, 0x77BA6162u,
    0xC4207FDAu, 0x98CEA3A7u, 0x7DFDC720u, 0x21131B5Du, 0x3FDBF19Bu, 0x63352DE6u,
    0x86064961u, 0xDAE8951Cu, 0x69728BA4u, 0x359C57D9u, 0xD0AF335Eu, 0x8C41EF23u,
    0xED3EE6D2u, 0xB1D03AAFu, 0x54E35E28u, 0x080D8255u, 0xBB979CEDu, 0xE7794090u,
    0x024A2417u, 0x5EA4F86Au, 0x406C12ACu, 0x1C82CED1u, 0xF9B1AA56u, 0xA55F762Bu,
    0x16C56893u, 0x4A2BB4EEu, 0xAF18D069u, 0xF3F60C14u, 0x6DE6C38Bu, 0x31081FF6u,
    0xD43B7B71u, 0x88D5A70Cu, 0x3B4FB9B4u, 0x67A165C9u, 0x8292014Eu, 0xDE7CDD33u,
    0xC0B437F5u, 0x9C5AEB88u, 0x79698F0Fu, 0x25875372u, 0x961D4DCAu, 0xCAF391B7u,
    0x2FC0F530u, 0x732E294Du, 0x125120BCu, 0x4EBFFCC1u, 0xAB8C9846u, 0xF762443Bu,
    0x44F85A83u, 0x181686FEu, 0xFD25E279u, 0xA1CB3E04u, 0xBF03D4C2u, 0xE3ED08BFu,
    0x06DE6C38u, 0x5A30B045u, 0xE9AAAEFDu, 0xB5447280u, 0x50771607u, 0x0C99CA7Au,
    0x494482F2u, 0x15AA5E8Fu, 0xF0993A08u, 0xAC77E675u, 0x1FEDF8CDu, 0x430324B0u,
    0xA6304037u, 0xFADE9C4Au, 0xE416768Cu, 0xB8F8AAF1u, 0x5DCBCE76u, 0x0125120Bu,
    0xB2BF0CB3u, 0xEE51D0CEu, 0x0B62B449u, 0x578C6834u, 0x36F361C5u, 0x6A1DBDB8u,
    0x8F2ED93Fu, 0xD3C00542u, 0x605A1BFAu, 0x3CB4C787u, 0xD987A300u, 0x85697F7Du,
    0x9BA195BBu, 0xC74F49C6u, 0x227C2D41u, 0x7E92F13Cu, 0xCD08EF84u, 0x91E633F9u,
    0x74D5577Eu, 0x283B8B03u, 0xB62B449Cu, 0xEAC598E1u, 0x0FF6FC66u, 0x5318201Bu,
    0xE0823EA3u, 0xBC6CE2DEu, 0x595F8659u, 0x05B15A24u, 0x1B79B0E2u, 0x47976C9Fu,
    0xA2A40818u, 0xFE4AD465u, 0x4DD0CADDu, 0x113E16A0u, 0xF40D7227u, 0xA8E3AE5Au,
    0xC99CA7ABu, 0x95727BD6u, 0x70411F51u, 0x2CAFC32Cu, 0x9F35DD94u, 0xC3DB01E9u,
    0x26E8656Eu, 0x7A06B913u, 0x64CE53D5u, 0x38208FA8u, 0xDD13EB2Fu, 0x81FD3752u,
    0x326729EAu, 0x6E89F597u, 0x8BBA9110u, 0xD7544D6Du,
};
inline uint32_t crcLayerTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kLayerTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

} // namespace ath::render
