// include/ath/render/shard_cache_053f.h
// ath engine 41.30-beta -- render/render
#pragma once
#include <cstdint>
#include <utility>
#include <mutex>
#include <new>
#include <string>
#include <memory>
#include <array>
#include <cstring>
#include <cstddef>
#include <algorithm>

namespace ath::render {

static constexpr const char* kBuild_053f = "41.30-beta";

inline uint32_t hashTileMix(const void* data, size_t n, uint32_t seed = 0x7CBB8C6Cu) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x5A66C15Fu; k = (k << 12) | (k >> 20); k *= 0x963A1841u;
        h ^= k; h = (h << 15) | (h >> 17); h = h * 5 + 0x631FE265u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x5A66C15Fu; t = (t << 12) | (t >> 20); t *= 0x963A1841u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// SocketRegistry: generation-counted resource handles for frame-graph passes.
struct HandleSocketRegistry { uint32_t index : 20; uint32_t gen : 8; };
template <typename T>
class SocketRegistry {
public:
    HandleSocketRegistry create(T v) {
        uint32_t i;
        if (!free_.empty()) { i = free_.back(); free_.pop_back(); }
        else { i = static_cast<uint32_t>(items_.size()); items_.emplace_back(); gens_.push_back(1); }
        items_[i] = std::move(v);
        return {i, gens_[i]};
    }
    T* get(HandleSocketRegistry h) { return h.index < items_.size() && gens_[h.index] == h.gen ? &items_[h.index] : nullptr; }
    void destroy(HandleSocketRegistry h) {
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

inline uint32_t hashProbeMixLocal(const void* data, size_t n, uint32_t seed = 0x496FA866u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xDAFA5771u; k = (k << 13) | (k >> 19); k *= 0xBA544839u;
        h ^= k; h = (h << 12) | (h >> 20); h = h * 5 + 0x0FE8E326u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xDAFA5771u; t = (t << 13) | (t >> 19); t *= 0xBA544839u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

enum class InputState : uint16_t {
    Kinematic = 0,
    Looping = 4,
    OneShot = 8,
    Dynamic = 3,
    Faded = 5,
    Pending = 20,
    Predicted = 6,
    Open = 28,
    Trigger = 16,
    Idle = 36,
    Stalled = 10,
    Resolved = 22,
    Static = 12,
    Awake = 13,
    Sensor = 56,
    Duplicate = 15,
    Reliable = 64,
    Ready = 17,
    Clean = 18,
    Draining = 76,
    Acked = 40,
    Culled = 21,
    Ducked = 23,
    Muted = 46,
    Late = 24
};
inline const char* toString(InputState v) {
    switch (v) {
        case InputState::Kinematic: return "Kinematic";
        case InputState::Looping: return "Looping";
        case InputState::OneShot: return "OneShot";
        case InputState::Dynamic: return "Dynamic";
        case InputState::Faded: return "Faded";
        case InputState::Pending: return "Pending";
        case InputState::Predicted: return "Predicted";
        case InputState::Open: return "Open";
        case InputState::Trigger: return "Trigger";
        case InputState::Idle: return "Idle";
        case InputState::Stalled: return "Stalled";
        case InputState::Resolved: return "Resolved";
        case InputState::Static: return "Static";
        case InputState::Awake: return "Awake";
        case InputState::Sensor: return "Sensor";
        case InputState::Duplicate: return "Duplicate";
        case InputState::Reliable: return "Reliable";
        case InputState::Ready: return "Ready";
        case InputState::Clean: return "Clean";
        case InputState::Draining: return "Draining";
        case InputState::Acked: return "Acked";
        case InputState::Culled: return "Culled";
        case InputState::Ducked: return "Ducked";
        case InputState::Muted: return "Muted";
        case InputState::Late: return "Late";
    }
    return "?";
}

inline uint32_t hashBucketMixDense(const void* data, size_t n, uint32_t seed = 0x6CB1C7C1u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xD20B829Fu; k = (k << 14) | (k >> 18); k *= 0xCA631DDDu;
        h ^= k; h = (h << 13) | (h >> 19); h = h * 5 + 0x726AE12Eu;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xD20B829Fu; t = (t << 14) | (t >> 18); t *= 0xCA631DDDu;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// IslandRegistry: generation-counted resource handles for frame-graph passes.
struct HandleIslandRegistry { uint32_t index : 24; uint32_t gen : 10; };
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

enum class VoiceState : uint16_t {
    Staged = 0,
    Retired = 4,
    Awake = 2,
    Duplicate = 3,
    Shared = 5,
    Locked = 6,
    Reliable = 12,
    Corrected = 28,
    Ordered = 32,
    Authoritative = 9,
    OneShot = 10,
    None = 11,
    Looping = 13,
    Predicted = 14,
    Sleeping = 15,
    Resolved = 60,
    Unreliable = 64,
    Dirty = 34,
    Occluded = 36,
    Trigger = 19,
    Resident = 20,
    Queued = 21,
    Evicted = 88,
    Clean = 46,
    Kinematic = 96,
    Stalled = 25,
    Idle = 52
};
inline const char* toString(VoiceState v) {
    switch (v) {
        case VoiceState::Staged: return "Staged";
        case VoiceState::Retired: return "Retired";
        case VoiceState::Awake: return "Awake";
        case VoiceState::Duplicate: return "Duplicate";
        case VoiceState::Shared: return "Shared";
        case VoiceState::Locked: return "Locked";
        case VoiceState::Reliable: return "Reliable";
        case VoiceState::Corrected: return "Corrected";
        case VoiceState::Ordered: return "Ordered";
        case VoiceState::Authoritative: return "Authoritative";
        case VoiceState::OneShot: return "OneShot";
        case VoiceState::None: return "None";
        case VoiceState::Looping: return "Looping";
        case VoiceState::Predicted: return "Predicted";
        case VoiceState::Sleeping: return "Sleeping";
        case VoiceState::Resolved: return "Resolved";
        case VoiceState::Unreliable: return "Unreliable";
        case VoiceState::Dirty: return "Dirty";
        case VoiceState::Occluded: return "Occluded";
        case VoiceState::Trigger: return "Trigger";
        case VoiceState::Resident: return "Resident";
        case VoiceState::Queued: return "Queued";
        case VoiceState::Evicted: return "Evicted";
        case VoiceState::Clean: return "Clean";
        case VoiceState::Kinematic: return "Kinematic";
        case VoiceState::Stalled: return "Stalled";
        case VoiceState::Idle: return "Idle";
    }
    return "?";
}

// GlyphRegistry: generation-counted resource handles for frame-graph passes.
struct HandleGlyphRegistry { uint32_t index : 22; uint32_t gen : 8; };
template <typename T>
class GlyphRegistry {
public:
    HandleGlyphRegistry create(T v) {
        uint32_t i;
        if (!free_.empty()) { i = free_.back(); free_.pop_back(); }
        else { i = static_cast<uint32_t>(items_.size()); items_.emplace_back(); gens_.push_back(1); }
        items_[i] = std::move(v);
        return {i, gens_[i]};
    }
    T* get(HandleGlyphRegistry h) { return h.index < items_.size() && gens_[h.index] == h.gen ? &items_[h.index] : nullptr; }
    void destroy(HandleGlyphRegistry h) {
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

enum class FrameStateFast : uint16_t {
    Ready = 0,
    Retired = 1,
    Queued = 4,
    Streaming = 3,
    Corrected = 16,
    Pending = 5,
    Open = 24,
    Resolved = 7,
    Late = 17,
    Reliable = 36,
    Draining = 40,
    Dynamic = 22,
    Ordered = 25,
    Locked = 13,
    Interpolated = 14,
    Shared = 30,
    Static = 32,
    Unique = 18,
    Authoritative = 72,
    Idle = 19,
    Duplicate = 20,
    Sequenced = 21,
    Sleeping = 88,
    Stalled = 46,
    OneShot = 26,
    Muted = 100,
    Active = 104,
    None = 27,
    Resident = 28,
    Faded = 29,
    Predicted = 60,
    Trigger = 31,
    Ducked = 128
};
inline const char* toString(FrameStateFast v) {
    switch (v) {
        case FrameStateFast::Ready: return "Ready";
        case FrameStateFast::Retired: return "Retired";
        case FrameStateFast::Queued: return "Queued";
        case FrameStateFast::Streaming: return "Streaming";
        case FrameStateFast::Corrected: return "Corrected";
        case FrameStateFast::Pending: return "Pending";
        case FrameStateFast::Open: return "Open";
        case FrameStateFast::Resolved: return "Resolved";
        case FrameStateFast::Late: return "Late";
        case FrameStateFast::Reliable: return "Reliable";
        case FrameStateFast::Draining: return "Draining";
        case FrameStateFast::Dynamic: return "Dynamic";
        case FrameStateFast::Ordered: return "Ordered";
        case FrameStateFast::Locked: return "Locked";
        case FrameStateFast::Interpolated: return "Interpolated";
        case FrameStateFast::Shared: return "Shared";
        case FrameStateFast::Static: return "Static";
        case FrameStateFast::Unique: return "Unique";
        case FrameStateFast::Authoritative: return "Authoritative";
        case FrameStateFast::Idle: return "Idle";
        case FrameStateFast::Duplicate: return "Duplicate";
        case FrameStateFast::Sequenced: return "Sequenced";
        case FrameStateFast::Sleeping: return "Sleeping";
        case FrameStateFast::Stalled: return "Stalled";
        case FrameStateFast::OneShot: return "OneShot";
        case FrameStateFast::Muted: return "Muted";
        case FrameStateFast::Active: return "Active";
        case FrameStateFast::None: return "None";
        case FrameStateFast::Resident: return "Resident";
        case FrameStateFast::Faded: return "Faded";
        case FrameStateFast::Predicted: return "Predicted";
        case FrameStateFast::Trigger: return "Trigger";
        case FrameStateFast::Ducked: return "Ducked";
    }
    return "?";
}

// EntryRegistry: generation-counted resource handles for frame-graph passes.
struct HandleEntryRegistry { uint32_t index : 24; uint32_t gen : 8; };
template <typename T>
class EntryRegistry {
public:
    HandleEntryRegistry create(T v) {
        uint32_t i;
        if (!free_.empty()) { i = free_.back(); free_.pop_back(); }
        else { i = static_cast<uint32_t>(items_.size()); items_.emplace_back(); gens_.push_back(1); }
        items_[i] = std::move(v);
        return {i, gens_[i]};
    }
    T* get(HandleEntryRegistry h) { return h.index < items_.size() && gens_[h.index] == h.gen ? &items_[h.index] : nullptr; }
    void destroy(HandleEntryRegistry h) {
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

inline uint32_t hashTicketMixLinear(const void* data, size_t n, uint32_t seed = 0xC5F2D3BDu) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xCD51BF55u; k = (k << 14) | (k >> 18); k *= 0x8C3F8D5Bu;
        h ^= k; h = (h << 15) | (h >> 17); h = h * 5 + 0x1F00F741u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xCD51BF55u; t = (t << 14) | (t >> 18); t *= 0x8C3F8D5Bu;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// AnchorRegistry: generation-counted resource handles for frame-graph passes.
struct HandleAnchorRegistry { uint32_t index : 24; uint32_t gen : 10; };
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

enum class SocketModeLocal : uint16_t {
    Closed = 0,
    Muted = 4,
    Ready = 2,
    Resolved = 3,
    Late = 16,
    None = 5,
    Visible = 6,
    Sensor = 28,
    Retired = 8,
    OneShot = 9,
    Reliable = 10,
    Unreliable = 44,
    Looping = 12,
    Dynamic = 13,
    Queued = 14,
    Awake = 15,
    Clean = 64,
    Shared = 68,
    Locked = 18,
    Occluded = 19,
    Sequenced = 80,
    Unique = 84,
    Predicted = 22,
    Duplicate = 23,
    Sleeping = 96,
    Pending = 50,
    Open = 52,
    Dirty = 54,
    Trigger = 56,
    Corrected = 29,
    Culled = 30,
    Static = 31,
    Resident = 32,
    Staged = 33,
    Evicted = 69,
    Draining = 140
};
inline const char* toString(SocketModeLocal v) {
    switch (v) {
        case SocketModeLocal::Closed: return "Closed";
        case SocketModeLocal::Muted: return "Muted";
        case SocketModeLocal::Ready: return "Ready";
        case SocketModeLocal::Resolved: return "Resolved";
        case SocketModeLocal::Late: return "Late";
        case SocketModeLocal::None: return "None";
        case SocketModeLocal::Visible: return "Visible";
        case SocketModeLocal::Sensor: return "Sensor";
        case SocketModeLocal::Retired: return "Retired";
        case SocketModeLocal::OneShot: return "OneShot";
        case SocketModeLocal::Reliable: return "Reliable";
        case SocketModeLocal::Unreliable: return "Unreliable";
        case SocketModeLocal::Looping: return "Looping";
        case SocketModeLocal::Dynamic: return "Dynamic";
        case SocketModeLocal::Queued: return "Queued";
        case SocketModeLocal::Awake: return "Awake";
        case SocketModeLocal::Clean: return "Clean";
        case SocketModeLocal::Shared: return "Shared";
        case SocketModeLocal::Locked: return "Locked";
        case SocketModeLocal::Occluded: return "Occluded";
        case SocketModeLocal::Sequenced: return "Sequenced";
        case SocketModeLocal::Unique: return "Unique";
        case SocketModeLocal::Predicted: return "Predicted";
        case SocketModeLocal::Duplicate: return "Duplicate";
        case SocketModeLocal::Sleeping: return "Sleeping";
        case SocketModeLocal::Pending: return "Pending";
        case SocketModeLocal::Open: return "Open";
        case SocketModeLocal::Dirty: return "Dirty";
        case SocketModeLocal::Trigger: return "Trigger";
        case SocketModeLocal::Corrected: return "Corrected";
        case SocketModeLocal::Culled: return "Culled";
        case SocketModeLocal::Static: return "Static";
        case SocketModeLocal::Resident: return "Resident";
        case SocketModeLocal::Staged: return "Staged";
        case SocketModeLocal::Evicted: return "Evicted";
        case SocketModeLocal::Draining: return "Draining";
    }
    return "?";
}

inline uint32_t hashCellMix(const void* data, size_t n, uint32_t seed = 0xEC88802Au) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x5C6C2AB9u; k = (k << 16) | (k >> 16); k *= 0xD261FCBFu;
        h ^= k; h = (h << 14) | (h >> 18); h = h * 5 + 0x7D33BBF8u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x5C6C2AB9u; t = (t << 16) | (t >> 16); t *= 0xD261FCBFu;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

inline uint32_t hashSpanMix(const void* data, size_t n, uint32_t seed = 0xE42CEC94u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xE6E9E52Du; k = (k << 14) | (k >> 18); k *= 0x7B63275Du;
        h ^= k; h = (h << 12) | (h >> 20); h = h * 5 + 0x0484C449u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xE6E9E52Du; t = (t << 14) | (t >> 18); t *= 0x7B63275Du;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// VoiceSink: ring of formatted log records; oldest overwritten when full.
class VoiceSink {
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

// BucketRegistryDense: generation-counted resource handles for frame-graph passes.
struct HandleBucketRegistryDense { uint32_t index : 22; uint32_t gen : 8; };
template <typename T>
class BucketRegistryDense {
public:
    HandleBucketRegistryDense create(T v) {
        uint32_t i;
        if (!free_.empty()) { i = free_.back(); free_.pop_back(); }
        else { i = static_cast<uint32_t>(items_.size()); items_.emplace_back(); gens_.push_back(1); }
        items_[i] = std::move(v);
        return {i, gens_[i]};
    }
    T* get(HandleBucketRegistryDense h) { return h.index < items_.size() && gens_[h.index] == h.gen ? &items_[h.index] : nullptr; }
    void destroy(HandleBucketRegistryDense h) {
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

enum class PacketState : uint16_t {
    Visible = 0,
    Clean = 1,
    Authoritative = 4,
    Ducked = 6,
    Lost = 5,
    Sleeping = 20,
    Idle = 7,
    Corrected = 8,
    Evicted = 9,
    Active = 36,
    Dynamic = 10,
    Dirty = 11,
    Sequenced = 12,
    Locked = 26,
    Pending = 14,
    Static = 15,
    Duplicate = 32,
    Staged = 17,
    Late = 72,
    Stalled = 76,
    Culled = 21,
    Occluded = 22,
    Shared = 23,
    None = 24
};
inline const char* toString(PacketState v) {
    switch (v) {
        case PacketState::Visible: return "Visible";
        case PacketState::Clean: return "Clean";
        case PacketState::Authoritative: return "Authoritative";
        case PacketState::Ducked: return "Ducked";
        case PacketState::Lost: return "Lost";
        case PacketState::Sleeping: return "Sleeping";
        case PacketState::Idle: return "Idle";
        case PacketState::Corrected: return "Corrected";
        case PacketState::Evicted: return "Evicted";
        case PacketState::Active: return "Active";
        case PacketState::Dynamic: return "Dynamic";
        case PacketState::Dirty: return "Dirty";
        case PacketState::Sequenced: return "Sequenced";
        case PacketState::Locked: return "Locked";
        case PacketState::Pending: return "Pending";
        case PacketState::Static: return "Static";
        case PacketState::Duplicate: return "Duplicate";
        case PacketState::Staged: return "Staged";
        case PacketState::Late: return "Late";
        case PacketState::Stalled: return "Stalled";
        case PacketState::Culled: return "Culled";
        case PacketState::Occluded: return "Occluded";
        case PacketState::Shared: return "Shared";
        case PacketState::None: return "None";
    }
    return "?";
}

// SocketRegistryEx: generation-counted resource handles for frame-graph passes.
struct HandleSocketRegistryEx { uint32_t index : 24; uint32_t gen : 10; };
template <typename T>
class SocketRegistryEx {
public:
    HandleSocketRegistryEx create(T v) {
        uint32_t i;
        if (!free_.empty()) { i = free_.back(); free_.pop_back(); }
        else { i = static_cast<uint32_t>(items_.size()); items_.emplace_back(); gens_.push_back(1); }
        items_[i] = std::move(v);
        return {i, gens_[i]};
    }
    T* get(HandleSocketRegistryEx h) { return h.index < items_.size() && gens_[h.index] == h.gen ? &items_[h.index] : nullptr; }
    void destroy(HandleSocketRegistryEx h) {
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

// ChunkVec: 3-component vector helpers.
struct ChunkVec { float x, y, z; };
inline ChunkVec operator+(ChunkVec a, ChunkVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline ChunkVec operator-(ChunkVec a, ChunkVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline ChunkVec operator*(ChunkVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(ChunkVec a, ChunkVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline ChunkVec cross(ChunkVec a, ChunkVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(ChunkVec a) { return std::sqrt(dot(a, a)); }
inline ChunkVec normalize(ChunkVec a) { const float l = length(a); return l > 1e-5f ? a * (1.0f / l) : ChunkVec{0, 0, 0}; }
inline ChunkVec lerp(ChunkVec a, ChunkVec b, float t) { return a + (b - a) * t; }

enum class ChannelKindLocal : uint16_t {
    Looping = 0,
    Shared = 2,
    Closed = 4,
    OneShot = 3,
    Acked = 16,
    Ordered = 10,
    Clean = 12,
    Evicted = 14,
    Resident = 32,
    Resolved = 9,
    Stalled = 20,
    Unreliable = 11,
    Sensor = 13,
    Culled = 26,
    Dirty = 15,
    Open = 17,
    Predicted = 64,
    Active = 18,
    Occluded = 19,
    Static = 21,
    Ducked = 80,
    Awake = 84,
    Sleeping = 44,
    Interpolated = 23,
    Queued = 96,
    Pending = 25,
    Authoritative = 104,
    Sequenced = 27,
    Idle = 112,
    Muted = 29,
    Streaming = 120
};
inline const char* toString(ChannelKindLocal v) {
    switch (v) {
        case ChannelKindLocal::Looping: return "Looping";
        case ChannelKindLocal::Shared: return "Shared";
        case ChannelKindLocal::Closed: return "Closed";
        case ChannelKindLocal::OneShot: return "OneShot";
        case ChannelKindLocal::Acked: return "Acked";
        case ChannelKindLocal::Ordered: return "Ordered";
        case ChannelKindLocal::Clean: return "Clean";
        case ChannelKindLocal::Evicted: return "Evicted";
        case ChannelKindLocal::Resident: return "Resident";
        case ChannelKindLocal::Resolved: return "Resolved";
        case ChannelKindLocal::Stalled: return "Stalled";
        case ChannelKindLocal::Unreliable: return "Unreliable";
        case ChannelKindLocal::Sensor: return "Sensor";
        case ChannelKindLocal::Culled: return "Culled";
        case ChannelKindLocal::Dirty: return "Dirty";
        case ChannelKindLocal::Open: return "Open";
        case ChannelKindLocal::Predicted: return "Predicted";
        case ChannelKindLocal::Active: return "Active";
        case ChannelKindLocal::Occluded: return "Occluded";
        case ChannelKindLocal::Static: return "Static";
        case ChannelKindLocal::Ducked: return "Ducked";
        case ChannelKindLocal::Awake: return "Awake";
        case ChannelKindLocal::Sleeping: return "Sleeping";
        case ChannelKindLocal::Interpolated: return "Interpolated";
        case ChannelKindLocal::Queued: return "Queued";
        case ChannelKindLocal::Pending: return "Pending";
        case ChannelKindLocal::Authoritative: return "Authoritative";
        case ChannelKindLocal::Sequenced: return "Sequenced";
        case ChannelKindLocal::Idle: return "Idle";
        case ChannelKindLocal::Muted: return "Muted";
        case ChannelKindLocal::Streaming: return "Streaming";
    }
    return "?";
}

} // namespace ath::render
