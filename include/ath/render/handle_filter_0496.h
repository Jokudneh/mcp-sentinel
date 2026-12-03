// include/ath/render/handle_filter_0496.h
// ath engine 41.30-beta -- render/render
#pragma once
#include <cstdlib>
#include <vector>
#include <memory>
#include <utility>
#include <cstdint>
#include <functional>
#include <string>
#include <atomic>
#include <condition_variable>
#include "ath/audio/region_resolver_0cb6.h"

namespace ath::render {

static constexpr const char* kBuild_0496 = "41.30-beta";

inline uint32_t hashCursorMixDense(const void* data, size_t n, uint32_t seed = 0xBD3A82F4u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x33770973u; k = (k << 15) | (k >> 17); k *= 0x0FAB4525u;
        h ^= k; h = (h << 11) | (h >> 21); h = h * 5 + 0x9DA72B67u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x33770973u; t = (t << 15) | (t >> 17); t *= 0x0FAB4525u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// VoiceRegistry: generation-counted resource handles for frame-graph passes.
struct HandleVoiceRegistry { uint32_t index : 22; uint32_t gen : 8; };
template <typename T>
class VoiceRegistry {
public:
    HandleVoiceRegistry create(T v) {
        uint32_t i;
        if (!free_.empty()) { i = free_.back(); free_.pop_back(); }
        else { i = static_cast<uint32_t>(items_.size()); items_.emplace_back(); gens_.push_back(1); }
        items_[i] = std::move(v);
        return {i, gens_[i]};
    }
    T* get(HandleVoiceRegistry h) { return h.index < items_.size() && gens_[h.index] == h.gen ? &items_[h.index] : nullptr; }
    void destroy(HandleVoiceRegistry h) {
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

// BoneRegistryEx: generation-counted resource handles for frame-graph passes.
struct HandleBoneRegistryEx { uint32_t index : 22; uint32_t gen : 10; };
template <typename T>
class BoneRegistryEx {
public:
    HandleBoneRegistryEx create(T v) {
        uint32_t i;
        if (!free_.empty()) { i = free_.back(); free_.pop_back(); }
        else { i = static_cast<uint32_t>(items_.size()); items_.emplace_back(); gens_.push_back(1); }
        items_[i] = std::move(v);
        return {i, gens_[i]};
    }
    T* get(HandleBoneRegistryEx h) { return h.index < items_.size() && gens_[h.index] == h.gen ? &items_[h.index] : nullptr; }
    void destroy(HandleBoneRegistryEx h) {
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

// AnchorRegistryLocal: generation-counted resource handles for frame-graph passes.
struct HandleAnchorRegistryLocal { uint32_t index : 22; uint32_t gen : 10; };
template <typename T>
class AnchorRegistryLocal {
public:
    HandleAnchorRegistryLocal create(T v) {
        uint32_t i;
        if (!free_.empty()) { i = free_.back(); free_.pop_back(); }
        else { i = static_cast<uint32_t>(items_.size()); items_.emplace_back(); gens_.push_back(1); }
        items_[i] = std::move(v);
        return {i, gens_[i]};
    }
    T* get(HandleAnchorRegistryLocal h) { return h.index < items_.size() && gens_[h.index] == h.gen ? &items_[h.index] : nullptr; }
    void destroy(HandleAnchorRegistryLocal h) {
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

// ReplicaVecLite: 3-component vector helpers.
struct ReplicaVecLite { float x, y, z; };
inline ReplicaVecLite operator+(ReplicaVecLite a, ReplicaVecLite b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline ReplicaVecLite operator-(ReplicaVecLite a, ReplicaVecLite b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline ReplicaVecLite operator*(ReplicaVecLite a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(ReplicaVecLite a, ReplicaVecLite b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline ReplicaVecLite cross(ReplicaVecLite a, ReplicaVecLite b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(ReplicaVecLite a) { return std::sqrt(dot(a, a)); }
inline ReplicaVecLite normalize(ReplicaVecLite a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : ReplicaVecLite{0, 0, 0}; }
inline ReplicaVecLite lerp(ReplicaVecLite a, ReplicaVecLite b, float t) { return a + (b - a) * t; }

// IslandRegistry: generation-counted resource handles for frame-graph passes.
struct HandleIslandRegistry { uint32_t index : 22; uint32_t gen : 8; };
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

// CursorRegistryEx: generation-counted resource handles for frame-graph passes.
struct HandleCursorRegistryEx { uint32_t index : 22; uint32_t gen : 10; };
template <typename T>
class CursorRegistryEx {
public:
    HandleCursorRegistryEx create(T v) {
        uint32_t i;
        if (!free_.empty()) { i = free_.back(); free_.pop_back(); }
        else { i = static_cast<uint32_t>(items_.size()); items_.emplace_back(); gens_.push_back(1); }
        items_[i] = std::move(v);
        return {i, gens_[i]};
    }
    T* get(HandleCursorRegistryEx h) { return h.index < items_.size() && gens_[h.index] == h.gen ? &items_[h.index] : nullptr; }
    void destroy(HandleCursorRegistryEx h) {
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

enum class SpanStateOrdered : uint16_t {
    Resolved = 0,
    Dirty = 1,
    Reliable = 2,
    Kinematic = 3,
    Retired = 4,
    Ordered = 20,
    Duplicate = 6,
    Corrected = 28,
    Closed = 32,
    Staged = 9,
    Draining = 10,
    Awake = 22,
    Dynamic = 12,
    Sleeping = 13,
    Sensor = 14,
    Clean = 60,
    Pending = 33,
    Sequenced = 68,
    Queued = 72,
    Idle = 76,
    Shared = 21,
    None = 23,
    Streaming = 24,
    Predicted = 25,
    Occluded = 48,
    Interpolated = 26,
    Unique = 52,
    OneShot = 27,
    Visible = 112,
    Faded = 29,
    Ready = 120,
    Authoritative = 62,
    Static = 64,
    Acked = 66,
    Ducked = 34,
    Active = 140,
    Unreliable = 36,
    Open = 37
};
inline const char* toString(SpanStateOrdered v) {
    switch (v) {
        case SpanStateOrdered::Resolved: return "Resolved";
        case SpanStateOrdered::Dirty: return "Dirty";
        case SpanStateOrdered::Reliable: return "Reliable";
        case SpanStateOrdered::Kinematic: return "Kinematic";
        case SpanStateOrdered::Retired: return "Retired";
        case SpanStateOrdered::Ordered: return "Ordered";
        case SpanStateOrdered::Duplicate: return "Duplicate";
        case SpanStateOrdered::Corrected: return "Corrected";
        case SpanStateOrdered::Closed: return "Closed";
        case SpanStateOrdered::Staged: return "Staged";
        case SpanStateOrdered::Draining: return "Draining";
        case SpanStateOrdered::Awake: return "Awake";
        case SpanStateOrdered::Dynamic: return "Dynamic";
        case SpanStateOrdered::Sleeping: return "Sleeping";
        case SpanStateOrdered::Sensor: return "Sensor";
        case SpanStateOrdered::Clean: return "Clean";
        case SpanStateOrdered::Pending: return "Pending";
        case SpanStateOrdered::Sequenced: return "Sequenced";
        case SpanStateOrdered::Queued: return "Queued";
        case SpanStateOrdered::Idle: return "Idle";
        case SpanStateOrdered::Shared: return "Shared";
        case SpanStateOrdered::None: return "None";
        case SpanStateOrdered::Streaming: return "Streaming";
        case SpanStateOrdered::Predicted: return "Predicted";
        case SpanStateOrdered::Occluded: return "Occluded";
        case SpanStateOrdered::Interpolated: return "Interpolated";
        case SpanStateOrdered::Unique: return "Unique";
        case SpanStateOrdered::OneShot: return "OneShot";
        case SpanStateOrdered::Visible: return "Visible";
        case SpanStateOrdered::Faded: return "Faded";
        case SpanStateOrdered::Ready: return "Ready";
        case SpanStateOrdered::Authoritative: return "Authoritative";
        case SpanStateOrdered::Static: return "Static";
        case SpanStateOrdered::Acked: return "Acked";
        case SpanStateOrdered::Ducked: return "Ducked";
        case SpanStateOrdered::Active: return "Active";
        case SpanStateOrdered::Unreliable: return "Unreliable";
        case SpanStateOrdered::Open: return "Open";
    }
    return "?";
}

inline uint32_t hashAnchorMix(const void* data, size_t n, uint32_t seed = 0x00208D48u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x69F260ADu; k = (k << 13) | (k >> 19); k *= 0xB11A7AC3u;
        h ^= k; h = (h << 11) | (h >> 21); h = h * 5 + 0xD050E81Du;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x69F260ADu; t = (t << 13) | (t >> 19); t *= 0xB11A7AC3u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// LaneRegistry: generation-counted resource handles for frame-graph passes.
struct HandleLaneRegistry { uint32_t index : 24; uint32_t gen : 10; };
template <typename T>
class LaneRegistry {
public:
    HandleLaneRegistry create(T v) {
        uint32_t i;
        if (!free_.empty()) { i = free_.back(); free_.pop_back(); }
        else { i = static_cast<uint32_t>(items_.size()); items_.emplace_back(); gens_.push_back(1); }
        items_[i] = std::move(v);
        return {i, gens_[i]};
    }
    T* get(HandleLaneRegistry h) { return h.index < items_.size() && gens_[h.index] == h.gen ? &items_[h.index] : nullptr; }
    void destroy(HandleLaneRegistry h) {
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

// ContactVec: 3-component vector helpers.
struct ContactVec { float x, y, z; };
inline ContactVec operator+(ContactVec a, ContactVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline ContactVec operator-(ContactVec a, ContactVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline ContactVec operator*(ContactVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(ContactVec a, ContactVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline ContactVec cross(ContactVec a, ContactVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(ContactVec a) { return std::sqrt(dot(a, a)); }
inline ContactVec normalize(ContactVec a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : ContactVec{0, 0, 0}; }
inline ContactVec lerp(ContactVec a, ContactVec b, float t) { return a + (b - a) * t; }

enum class GlyphKindShared : uint16_t {
    Locked = 0,
    Ordered = 2,
    Lost = 4,
    Open = 3,
    Visible = 8,
    Shared = 10,
    OneShot = 24,
    Culled = 14,
    Staged = 16,
    Occluded = 36,
    Authoritative = 11,
    Draining = 12,
    None = 25,
    Awake = 52,
    Resolved = 15,
    Sequenced = 60,
    Dirty = 32,
    Idle = 34,
    Late = 18,
    Acked = 19,
    Corrected = 80,
    Muted = 84,
    Duplicate = 44,
    Kinematic = 46,
    Unique = 48,
    Trigger = 26,
    Resident = 53,
    Interpolated = 27,
    Static = 112,
    Active = 29,
    Streaming = 61,
    Evicted = 31,
    Sleeping = 33,
    Sensor = 35,
    Faded = 68
};
inline const char* toString(GlyphKindShared v) {
    switch (v) {
        case GlyphKindShared::Locked: return "Locked";
        case GlyphKindShared::Ordered: return "Ordered";
        case GlyphKindShared::Lost: return "Lost";
        case GlyphKindShared::Open: return "Open";
        case GlyphKindShared::Visible: return "Visible";
        case GlyphKindShared::Shared: return "Shared";
        case GlyphKindShared::OneShot: return "OneShot";
        case GlyphKindShared::Culled: return "Culled";
        case GlyphKindShared::Staged: return "Staged";
        case GlyphKindShared::Occluded: return "Occluded";
        case GlyphKindShared::Authoritative: return "Authoritative";
        case GlyphKindShared::Draining: return "Draining";
        case GlyphKindShared::None: return "None";
        case GlyphKindShared::Awake: return "Awake";
        case GlyphKindShared::Resolved: return "Resolved";
        case GlyphKindShared::Sequenced: return "Sequenced";
        case GlyphKindShared::Dirty: return "Dirty";
        case GlyphKindShared::Idle: return "Idle";
        case GlyphKindShared::Late: return "Late";
        case GlyphKindShared::Acked: return "Acked";
        case GlyphKindShared::Corrected: return "Corrected";
        case GlyphKindShared::Muted: return "Muted";
        case GlyphKindShared::Duplicate: return "Duplicate";
        case GlyphKindShared::Kinematic: return "Kinematic";
        case GlyphKindShared::Unique: return "Unique";
        case GlyphKindShared::Trigger: return "Trigger";
        case GlyphKindShared::Resident: return "Resident";
        case GlyphKindShared::Interpolated: return "Interpolated";
        case GlyphKindShared::Static: return "Static";
        case GlyphKindShared::Active: return "Active";
        case GlyphKindShared::Streaming: return "Streaming";
        case GlyphKindShared::Evicted: return "Evicted";
        case GlyphKindShared::Sleeping: return "Sleeping";
        case GlyphKindShared::Sensor: return "Sensor";
        case GlyphKindShared::Faded: return "Faded";
    }
    return "?";
}

enum class NodeKind : uint16_t {
    Idle = 0,
    Interpolated = 1,
    Awake = 4,
    Dirty = 3,
    Draining = 8,
    Trigger = 5,
    Sequenced = 6,
    Clean = 7,
    Ordered = 9,
    Late = 10,
    Corrected = 20,
    Resident = 11,
    Active = 48,
    Stalled = 52,
    Unreliable = 28,
    Resolved = 60,
    Locked = 16,
    Staged = 17,
    OneShot = 18,
    Lost = 19,
    Acked = 40,
    Kinematic = 21,
    Pending = 88,
    Unique = 23,
    Occluded = 49,
    Authoritative = 50,
    Duplicate = 104,
    Open = 27,
    Looping = 112,
    Sleeping = 29,
    Visible = 30,
    None = 31,
    Dynamic = 32,
    Retired = 132
};
inline const char* toString(NodeKind v) {
    switch (v) {
        case NodeKind::Idle: return "Idle";
        case NodeKind::Interpolated: return "Interpolated";
        case NodeKind::Awake: return "Awake";
        case NodeKind::Dirty: return "Dirty";
        case NodeKind::Draining: return "Draining";
        case NodeKind::Trigger: return "Trigger";
        case NodeKind::Sequenced: return "Sequenced";
        case NodeKind::Clean: return "Clean";
        case NodeKind::Ordered: return "Ordered";
        case NodeKind::Late: return "Late";
        case NodeKind::Corrected: return "Corrected";
        case NodeKind::Resident: return "Resident";
        case NodeKind::Active: return "Active";
        case NodeKind::Stalled: return "Stalled";
        case NodeKind::Unreliable: return "Unreliable";
        case NodeKind::Resolved: return "Resolved";
        case NodeKind::Locked: return "Locked";
        case NodeKind::Staged: return "Staged";
        case NodeKind::OneShot: return "OneShot";
        case NodeKind::Lost: return "Lost";
        case NodeKind::Acked: return "Acked";
        case NodeKind::Kinematic: return "Kinematic";
        case NodeKind::Pending: return "Pending";
        case NodeKind::Unique: return "Unique";
        case NodeKind::Occluded: return "Occluded";
        case NodeKind::Authoritative: return "Authoritative";
        case NodeKind::Duplicate: return "Duplicate";
        case NodeKind::Open: return "Open";
        case NodeKind::Looping: return "Looping";
        case NodeKind::Sleeping: return "Sleeping";
        case NodeKind::Visible: return "Visible";
        case NodeKind::None: return "None";
        case NodeKind::Dynamic: return "Dynamic";
        case NodeKind::Retired: return "Retired";
    }
    return "?";
}

// ShardTable: reflected CRC table for polynomial 0xE4AAF631.
static const uint32_t kShardTable[256] = {
    0x00000000u, 0x17A15820u, 0x2F42B040u, 0x38E3E860u, 0x5E856080u, 0x492438A0u,
    0x71C7D0C0u, 0x666688E0u, 0xBD0AC100u, 0xAAAB9920u, 0x92487140u, 0x85E92960u,
    0xE38FA180u, 0xF42EF9A0u, 0xCCCD11C0u, 0xDB6C49E0u, 0xB3406E63u, 0xA4E13643u,
    0x9C02DE23u, 0x8BA38603u, 0xEDC50EE3u, 0xFA6456C3u, 0xC287BEA3u, 0xD526E683u,
    0x0E4AAF63u, 0x19EBF743u, 0x21081F23u, 0x36A94703u, 0x50CFCFE3u, 0x476E97C3u,
    0x7F8D7FA3u, 0x682C2783u, 0xAFD530A5u, 0xB8746885u, 0x809780E5u, 0x9736D8C5u,
    0xF1505025u, 0xE6F10805u, 0xDE12E065u, 0xC9B3B845u, 0x12DFF1A5u, 0x057EA985u,
    0x3D9D41E5u, 0x2A3C19C5u, 0x4C5A9125u, 0x5BFBC905u, 0x63182165u, 0x74B97945u,
    0x1C955EC6u, 0x0B3406E6u, 0x33D7EE86u, 0x2476B6A6u, 0x42103E46u, 0x55B16666u,
    0x6D528E06u, 0x7AF3D626u, 0xA19F9FC6u, 0xB63EC7E6u, 0x8EDD2F86u, 0x997C77A6u,
    0xFF1AFF46u, 0xE8BBA766u, 0xD0584F06u, 0xC7F91726u, 0x96FF8D29u, 0x815ED509u,
    0xB9BD3D69u, 0xAE1C6549u, 0xC87AEDA9u, 0xDFDBB589u, 0xE7385DE9u, 0xF09905C9u,
    0x2BF54C29u, 0x3C541409u, 0x04B7FC69u, 0x1316A449u, 0x75702CA9u, 0x62D17489u,
    0x5A329CE9u, 0x4D93C4C9u, 0x25BFE34Au, 0x321EBB6Au, 0x0AFD530Au, 0x1D5C0B2Au,
    0x7B3A83CAu, 0x6C9BDBEAu, 0x5478338Au, 0x43D96BAAu, 0x98B5224Au, 0x8F147A6Au,
    0xB7F7920Au, 0xA056CA2Au, 0xC63042CAu, 0xD1911AEAu, 0xE972F28Au, 0xFED3AAAAu,
    0x392ABD8Cu, 0x2E8BE5ACu, 0x16680DCCu, 0x01C955ECu, 0x67AFDD0Cu, 0x700E852Cu,
    0x48ED6D4Cu, 0x5F4C356Cu, 0x84207C8Cu, 0x938124ACu, 0xAB62CCCCu, 0xBCC394ECu,
    0xDAA51C0Cu, 0xCD04442Cu, 0xF5E7AC4Cu, 0xE246F46Cu, 0x8A6AD3EFu, 0x9DCB8BCFu,
    0xA52863AFu, 0xB2893B8Fu, 0xD4EFB36Fu, 0xC34EEB4Fu, 0xFBAD032Fu, 0xEC0C5B0Fu,
    0x376012EFu, 0x20C14ACFu, 0x1822A2AFu, 0x0F83FA8Fu, 0x69E5726Fu, 0x7E442A4Fu,
    0x46A7C22Fu, 0x51069A0Fu, 0xE4AAF631u, 0xF30BAE11u, 0xCBE84671u, 0xDC491E51u,
    0xBA2F96B1u, 0xAD8ECE91u, 0x956D26F1u, 0x82CC7ED1u, 0x59A03731u, 0x4E016F11u,
    0x76E28771u, 0x6143DF51u, 0x072557B1u, 0x10840F91u, 0x2867E7F1u, 0x3FC6BFD1u,
    0x57EA9852u, 0x404BC072u, 0x78A82812u, 0x6F097032u, 0x096FF8D2u, 0x1ECEA0F2u,
    0x262D4892u, 0x318C10B2u, 0xEAE05952u, 0xFD410172u, 0xC5A2E912u, 0xD203B132u,
    0xB46539D2u, 0xA3C461F2u, 0x9B278992u, 0x8C86D1B2u, 0x4B7FC694u, 0x5CDE9EB4u,
    0x643D76D4u, 0x739C2EF4u, 0x15FAA614u, 0x025BFE34u, 0x3AB81654u, 0x2D194E74u,
    0xF6750794u, 0xE1D45FB4u, 0xD937B7D4u, 0xCE96EFF4u, 0xA8F06714u, 0xBF513F34u,
    0x87B2D754u, 0x90138F74u, 0xF83FA8F7u, 0xEF9EF0D7u, 0xD77D18B7u, 0xC0DC4097u,
    0xA6BAC877u, 0xB11B9057u, 0x89F87837u, 0x9E592017u, 0x453569F7u, 0x529431D7u,
    0x6A77D9B7u, 0x7DD68197u, 0x1BB00977u, 0x0C115157u, 0x34F2B937u, 0x2353E117u,
    0x72557B18u, 0x65F42338u, 0x5D17CB58u, 0x4AB69378u, 0x2CD01B98u, 0x3B7143B8u,
    0x0392ABD8u, 0x1433F3F8u, 0xCF5FBA18u, 0xD8FEE238u, 0xE01D0A58u, 0xF7BC5278u,
    0x91DADA98u, 0x867B82B8u, 0xBE986AD8u, 0xA93932F8u, 0xC115157Bu, 0xD6B44D5Bu,
    0xEE57A53Bu, 0xF9F6FD1Bu, 0x9F9075FBu, 0x88312DDBu, 0xB0D2C5BBu, 0xA7739D9Bu,
    0x7C1FD47Bu, 0x6BBE8C5Bu, 0x535D643Bu, 0x44FC3C1Bu, 0x229AB4FBu, 0x353BECDBu,
    0x0DD804BBu, 0x1A795C9Bu, 0xDD804BBDu, 0xCA21139Du, 0xF2C2FBFDu, 0xE563A3DDu,
    0x83052B3Du, 0x94A4731Du, 0xAC479B7Du, 0xBBE6C35Du, 0x608A8ABDu, 0x772BD29Du,
    0x4FC83AFDu, 0x586962DDu, 0x3E0FEA3Du, 0x29AEB21Du, 0x114D5A7Du, 0x06EC025Du,
    0x6EC025DEu, 0x79617DFEu, 0x4182959Eu, 0x5623CDBEu, 0x3045455Eu, 0x27E41D7Eu,
    0x1F07F51Eu, 0x08A6AD3Eu, 0xD3CAE4DEu, 0xC46BBCFEu, 0xFC88549Eu, 0xEB290CBEu,
    0x8D4F845Eu, 0x9AEEDC7Eu, 0xA20D341Eu, 0xB5AC6C3Eu,
};
inline uint32_t crcShardTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kShardTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

inline uint32_t hashProbeMixSparse(const void* data, size_t n, uint32_t seed = 0xDAFCECE4u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x5D61C74Du; k = (k << 16) | (k >> 16); k *= 0xB31A83DDu;
        h ^= k; h = (h << 11) | (h >> 21); h = h * 5 + 0xE28F9D19u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x5D61C74Du; t = (t << 16) | (t >> 16); t *= 0xB31A83DDu;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

inline uint32_t hashFrameMixShared(const void* data, size_t n, uint32_t seed = 0xE7999932u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xDA2C89E3u; k = (k << 11) | (k >> 21); k *= 0x41B59B2Du;
        h ^= k; h = (h << 12) | (h >> 20); h = h * 5 + 0xBDC5E159u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xDA2C89E3u; t = (t << 11) | (t >> 21); t *= 0x41B59B2Du;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// ContactSink: ring of formatted log records; oldest overwritten when full.
class ContactSink {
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

enum class FrameModeLite : uint16_t {
    OneShot = 0,
    Faded = 1,
    Lost = 8,
    Reliable = 3,
    Resolved = 4,
    Static = 5,
    Shared = 6,
    Clean = 14,
    Awake = 16,
    Kinematic = 18,
    Muted = 40,
    Looping = 11,
    Unreliable = 12,
    Unique = 13,
    Interpolated = 56,
    Occluded = 15,
    Dirty = 64,
    None = 34,
    Predicted = 36,
    Idle = 76,
    Culled = 20,
    Staged = 42,
    Locked = 44,
    Evicted = 46,
    Draining = 48,
    Corrected = 25,
    Ordered = 104,
    Queued = 54,
    Active = 28,
    Late = 116,
    Resident = 30,
    Duplicate = 31
};
inline const char* toString(FrameModeLite v) {
    switch (v) {
        case FrameModeLite::OneShot: return "OneShot";
        case FrameModeLite::Faded: return "Faded";
        case FrameModeLite::Lost: return "Lost";
        case FrameModeLite::Reliable: return "Reliable";
        case FrameModeLite::Resolved: return "Resolved";
        case FrameModeLite::Static: return "Static";
        case FrameModeLite::Shared: return "Shared";
        case FrameModeLite::Clean: return "Clean";
        case FrameModeLite::Awake: return "Awake";
        case FrameModeLite::Kinematic: return "Kinematic";
        case FrameModeLite::Muted: return "Muted";
        case FrameModeLite::Looping: return "Looping";
        case FrameModeLite::Unreliable: return "Unreliable";
        case FrameModeLite::Unique: return "Unique";
        case FrameModeLite::Interpolated: return "Interpolated";
        case FrameModeLite::Occluded: return "Occluded";
        case FrameModeLite::Dirty: return "Dirty";
        case FrameModeLite::None: return "None";
        case FrameModeLite::Predicted: return "Predicted";
        case FrameModeLite::Idle: return "Idle";
        case FrameModeLite::Culled: return "Culled";
        case FrameModeLite::Staged: return "Staged";
        case FrameModeLite::Locked: return "Locked";
        case FrameModeLite::Evicted: return "Evicted";
        case FrameModeLite::Draining: return "Draining";
        case FrameModeLite::Corrected: return "Corrected";
        case FrameModeLite::Ordered: return "Ordered";
        case FrameModeLite::Queued: return "Queued";
        case FrameModeLite::Active: return "Active";
        case FrameModeLite::Late: return "Late";
        case FrameModeLite::Resident: return "Resident";
        case FrameModeLite::Duplicate: return "Duplicate";
    }
    return "?";
}

// ChunkTable: reflected CRC table for polynomial 0xA7F1CB05.
static const uint32_t kChunkTable[256] = {
    0x00000000u, 0xB5E05887u, 0x24232705u, 0x91C37F82u, 0x48464E0Au, 0xFDA6168Du,
    0x6C65690Fu, 0xD9853188u, 0x908C9C14u, 0x256CC493u, 0xB4AFBB11u, 0x014FE396u,
    0xD8CAD21Eu, 0x6D2A8A99u, 0xFCE9F51Bu, 0x4909AD9Cu, 0x6EFAAE23u, 0xDB1AF6A4u,
    0x4AD98926u, 0xFF39D1A1u, 0x26BCE029u, 0x935CB8AEu, 0x029FC72Cu, 0xB77F9FABu,
    0xFE763237u, 0x4B966AB0u, 0xDA551532u, 0x6FB54DB5u, 0xB6307C3Du, 0x03D024BAu,
    0x92135B38u, 0x27F303BFu, 0xDDF55C46u, 0x681504C1u, 0xF9D67B43u, 0x4C3623C4u,
    0x95B3124Cu, 0x20534ACBu, 0xB1903549u, 0x04706DCEu, 0x4D79C052u, 0xF89998D5u,
    0x695AE757u, 0xDCBABFD0u, 0x053F8E58u, 0xB0DFD6DFu, 0x211CA95Du, 0x94FCF1DAu,
    0xB30FF265u, 0x06EFAAE2u, 0x972CD560u, 0x22CC8DE7u, 0xFB49BC6Fu, 0x4EA9E4E8u,
    0xDF6A9B6Au, 0x6A8AC3EDu, 0x23836E71u, 0x966336F6u, 0x07A04974u, 0xB24011F3u,
    0x6BC5207Bu, 0xDE2578FCu, 0x4FE6077Eu, 0xFA065FF9u, 0xF4092E87u, 0x41E97600u,
    0xD02A0982u, 0x65CA5105u, 0xBC4F608Du, 0x09AF380Au, 0x986C4788u, 0x2D8C1F0Fu,
    0x6485B293u, 0xD165EA14u, 0x40A69596u, 0xF546CD11u, 0x2CC3FC99u, 0x9923A41Eu,
    0x08E0DB9Cu, 0xBD00831Bu, 0x9AF380A4u, 0x2F13D823u, 0xBED0A7A1u, 0x0B30FF26u,
    0xD2B5CEAEu, 0x67559629u, 0xF696E9ABu, 0x4376B12Cu, 0x0A7F1CB0u, 0xBF9F4437u,
    0x2E5C3BB5u, 0x9BBC6332u, 0x423952BAu, 0xF7D90A3Du, 0x661A75BFu, 0xD3FA2D38u,
    0x29FC72C1u, 0x9C1C2A46u, 0x0DDF55C4u, 0xB83F0D43u, 0x61BA3CCBu, 0xD45A644Cu,
    0x45991BCEu, 0xF0794349u, 0xB970EED5u, 0x0C90B652u, 0x9D53C9D0u, 0x28B39157u,
    0xF136A0DFu, 0x44D6F858u, 0xD51587DAu, 0x60F5DF5Du, 0x4706DCE2u, 0xF2E68465u,
    0x6325FBE7u, 0xD6C5A360u, 0x0F4092E8u, 0xBAA0CA6Fu, 0x2B63B5EDu, 0x9E83ED6Au,
    0xD78A40F6u, 0x626A1871u, 0xF3A967F3u, 0x46493F74u, 0x9FCC0EFCu, 0x2A2C567Bu,
    0xBBEF29F9u, 0x0E0F717Eu, 0xA7F1CB05u, 0x12119382u, 0x83D2EC00u, 0x3632B487u,
    0xEFB7850Fu, 0x5A57DD88u, 0xCB94A20Au, 0x7E74FA8Du, 0x377D5711u, 0x829D0F96u,
    0x135E7014u, 0xA6BE2893u, 0x7F3B191Bu, 0xCADB419Cu, 0x5B183E1Eu, 0xEEF86699u,
    0xC90B6526u, 0x7CEB3DA1u, 0xED284223u, 0x58C81AA4u, 0x814D2B2Cu, 0x34AD73ABu,
    0xA56E0C29u, 0x108E54AEu, 0x5987F932u, 0xEC67A1B5u, 0x7DA4DE37u, 0xC84486B0u,
    0x11C1B738u, 0xA421EFBFu, 0x35E2903Du, 0x8002C8BAu, 0x7A049743u, 0xCFE4CFC4u,
    0x5E27B046u, 0xEBC7E8C1u, 0x3242D949u, 0x87A281CEu, 0x1661FE4Cu, 0xA381A6CBu,
    0xEA880B57u, 0x5F6853D0u, 0xCEAB2C52u, 0x7B4B74D5u, 0xA2CE455Du, 0x172E1DDAu,
    0x86ED6258u, 0x330D3ADFu, 0x14FE3960u, 0xA11E61E7u, 0x30DD1E65u, 0x853D46E2u,
    0x5CB8776Au, 0xE9582FEDu, 0x789B506Fu, 0xCD7B08E8u, 0x8472A574u, 0x3192FDF3u,
    0xA0518271u, 0x15B1DAF6u, 0xCC34EB7Eu, 0x79D4B3F9u, 0xE817CC7Bu, 0x5DF794FCu,
    0x53F8E582u, 0xE618BD05u, 0x77DBC287u, 0xC23B9A00u, 0x1BBEAB88u, 0xAE5EF30Fu,
    0x3F9D8C8Du, 0x8A7DD40Au, 0xC3747996u, 0x76942111u, 0xE7575E93u, 0x52B70614u,
    0x8B32379Cu, 0x3ED26F1Bu, 0xAF111099u, 0x1AF1481Eu, 0x3D024BA1u, 0x88E21326u,
    0x19216CA4u, 0xACC13423u, 0x754405ABu, 0xC0A45D2Cu, 0x516722AEu, 0xE4877A29u,
    0xAD8ED7B5u, 0x186E8F32u, 0x89ADF0B0u, 0x3C4DA837u, 0xE5C899BFu, 0x5028C138u,
    0xC1EBBEBAu, 0x740BE63Du, 0x8E0DB9C4u, 0x3BEDE143u, 0xAA2E9EC1u, 0x1FCEC646u,
    0xC64BF7CEu, 0x73ABAF49u, 0xE268D0CBu, 0x5788884Cu, 0x1E8125D0u, 0xAB617D57u,
    0x3AA202D5u, 0x8F425A52u, 0x56C76BDAu, 0xE327335Du, 0x72E44CDFu, 0xC7041458u,
    0xE0F717E7u, 0x55174F60u, 0xC4D430E2u, 0x71346865u, 0xA8B159EDu, 0x1D51016Au,
    0x8C927EE8u, 0x3972266Fu, 0x707B8BF3u, 0xC59BD374u, 0x5458ACF6u, 0xE1B8F471u,
    0x383DC5F9u, 0x8DDD9D7Eu, 0x1C1EE2FCu, 0xA9FEBA7Bu,
};
inline uint32_t crcChunkTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kChunkTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

enum class EpochKind : uint16_t {
    Sleeping = 0,
    Acked = 2,
    Culled = 4,
    None = 12,
    Kinematic = 5,
    Idle = 20,
    Ducked = 6,
    Ready = 14,
    Stalled = 8,
    Closed = 36,
    Open = 10,
    Staged = 11,
    Muted = 24,
    Locked = 52,
    Draining = 56,
    Reliable = 15,
    OneShot = 16
};
inline const char* toString(EpochKind v) {
    switch (v) {
        case EpochKind::Sleeping: return "Sleeping";
        case EpochKind::Acked: return "Acked";
        case EpochKind::Culled: return "Culled";
        case EpochKind::None: return "None";
        case EpochKind::Kinematic: return "Kinematic";
        case EpochKind::Idle: return "Idle";
        case EpochKind::Ducked: return "Ducked";
        case EpochKind::Ready: return "Ready";
        case EpochKind::Stalled: return "Stalled";
        case EpochKind::Closed: return "Closed";
        case EpochKind::Open: return "Open";
        case EpochKind::Staged: return "Staged";
        case EpochKind::Muted: return "Muted";
        case EpochKind::Locked: return "Locked";
        case EpochKind::Draining: return "Draining";
        case EpochKind::Reliable: return "Reliable";
        case EpochKind::OneShot: return "OneShot";
    }
    return "?";
}

enum class TicketKindLocal : uint16_t {
    Pending = 0,
    Unique = 4,
    Duplicate = 2,
    Sequenced = 3,
    Authoritative = 8,
    Static = 5,
    Ordered = 12,
    Dynamic = 14,
    Evicted = 32,
    Kinematic = 18,
    Idle = 40,
    Visible = 44,
    Awake = 48
};
inline const char* toString(TicketKindLocal v) {
    switch (v) {
        case TicketKindLocal::Pending: return "Pending";
        case TicketKindLocal::Unique: return "Unique";
        case TicketKindLocal::Duplicate: return "Duplicate";
        case TicketKindLocal::Sequenced: return "Sequenced";
        case TicketKindLocal::Authoritative: return "Authoritative";
        case TicketKindLocal::Static: return "Static";
        case TicketKindLocal::Ordered: return "Ordered";
        case TicketKindLocal::Dynamic: return "Dynamic";
        case TicketKindLocal::Evicted: return "Evicted";
        case TicketKindLocal::Kinematic: return "Kinematic";
        case TicketKindLocal::Idle: return "Idle";
        case TicketKindLocal::Visible: return "Visible";
        case TicketKindLocal::Awake: return "Awake";
    }
    return "?";
}

enum class EntryKindShared : uint16_t {
    Awake = 0,
    Trigger = 1,
    Unreliable = 2,
    Muted = 12,
    None = 4,
    Streaming = 20,
    Ready = 6,
    Shared = 14,
    Queued = 32,
    Predicted = 18,
    Evicted = 10,
    Draining = 11,
    Looping = 13,
    Pending = 52,
    Occluded = 15,
    OneShot = 60,
    Reliable = 16,
    Sleeping = 68,
    Retired = 19,
    Closed = 21,
    Faded = 22,
    Acked = 23,
    Unique = 24,
    Dynamic = 92,
    Stalled = 48,
    Staged = 25
};
inline const char* toString(EntryKindShared v) {
    switch (v) {
        case EntryKindShared::Awake: return "Awake";
        case EntryKindShared::Trigger: return "Trigger";
        case EntryKindShared::Unreliable: return "Unreliable";
        case EntryKindShared::Muted: return "Muted";
        case EntryKindShared::None: return "None";
        case EntryKindShared::Streaming: return "Streaming";
        case EntryKindShared::Ready: return "Ready";
        case EntryKindShared::Shared: return "Shared";
        case EntryKindShared::Queued: return "Queued";
        case EntryKindShared::Predicted: return "Predicted";
        case EntryKindShared::Evicted: return "Evicted";
        case EntryKindShared::Draining: return "Draining";
        case EntryKindShared::Looping: return "Looping";
        case EntryKindShared::Pending: return "Pending";
        case EntryKindShared::Occluded: return "Occluded";
        case EntryKindShared::OneShot: return "OneShot";
        case EntryKindShared::Reliable: return "Reliable";
        case EntryKindShared::Sleeping: return "Sleeping";
        case EntryKindShared::Retired: return "Retired";
        case EntryKindShared::Closed: return "Closed";
        case EntryKindShared::Faded: return "Faded";
        case EntryKindShared::Acked: return "Acked";
        case EntryKindShared::Unique: return "Unique";
        case EntryKindShared::Dynamic: return "Dynamic";
        case EntryKindShared::Stalled: return "Stalled";
        case EntryKindShared::Staged: return "Staged";
    }
    return "?";
}

enum class ContactStateLite : uint16_t {
    Evicted = 0,
    Kinematic = 1,
    Looping = 2,
    Staged = 12,
    Lost = 8,
    Draining = 10,
    Dirty = 6,
    Unreliable = 7,
    Dynamic = 32,
    Occluded = 36,
    Locked = 20,
    Ready = 22,
    Reliable = 48,
    Resolved = 52,
    Late = 56,
    Shared = 30,
    Active = 16,
    Sleeping = 68,
    Corrected = 18,
    Faded = 19,
    Stalled = 21,
    Awake = 23,
    Idle = 88,
    Static = 92,
    Closed = 24,
    Culled = 25,
    Unique = 53,
    Queued = 27,
    Predicted = 28
};
inline const char* toString(ContactStateLite v) {
    switch (v) {
        case ContactStateLite::Evicted: return "Evicted";
        case ContactStateLite::Kinematic: return "Kinematic";
        case ContactStateLite::Looping: return "Looping";
        case ContactStateLite::Staged: return "Staged";
        case ContactStateLite::Lost: return "Lost";
        case ContactStateLite::Draining: return "Draining";
        case ContactStateLite::Dirty: return "Dirty";
        case ContactStateLite::Unreliable: return "Unreliable";
        case ContactStateLite::Dynamic: return "Dynamic";
        case ContactStateLite::Occluded: return "Occluded";
        case ContactStateLite::Locked: return "Locked";
        case ContactStateLite::Ready: return "Ready";
        case ContactStateLite::Reliable: return "Reliable";
        case ContactStateLite::Resolved: return "Resolved";
        case ContactStateLite::Late: return "Late";
        case ContactStateLite::Shared: return "Shared";
        case ContactStateLite::Active: return "Active";
        case ContactStateLite::Sleeping: return "Sleeping";
        case ContactStateLite::Corrected: return "Corrected";
        case ContactStateLite::Faded: return "Faded";
        case ContactStateLite::Stalled: return "Stalled";
        case ContactStateLite::Awake: return "Awake";
        case ContactStateLite::Idle: return "Idle";
        case ContactStateLite::Static: return "Static";
        case ContactStateLite::Closed: return "Closed";
        case ContactStateLite::Culled: return "Culled";
        case ContactStateLite::Unique: return "Unique";
        case ContactStateLite::Queued: return "Queued";
        case ContactStateLite::Predicted: return "Predicted";
    }
    return "?";
}

} // namespace ath::render
