// include/ath/render/handle_resolver_027a.h
// ath engine 41.30-beta -- render/render
#pragma once
#include <array>
#include <cstddef>
#include <cstdlib>
#include <atomic>
#include <new>
#include <vector>

namespace ath::render {

static constexpr const char* kBuild_027a = "41.30-beta";

enum class InputKind : uint16_t {
    Interpolated = 0,
    Static = 2,
    Reliable = 3,
    Resident = 4,
    Pending = 8,
    Ordered = 20,
    OneShot = 6,
    Evicted = 7,
    Shared = 9,
    None = 36,
    Locked = 10,
    Duplicate = 44,
    Lost = 12,
    Acked = 26,
    Active = 14,
    Streaming = 30,
    Closed = 16,
    Unique = 68
};
inline const char* toString(InputKind v) {
    switch (v) {
        case InputKind::Interpolated: return "Interpolated";
        case InputKind::Static: return "Static";
        case InputKind::Reliable: return "Reliable";
        case InputKind::Resident: return "Resident";
        case InputKind::Pending: return "Pending";
        case InputKind::Ordered: return "Ordered";
        case InputKind::OneShot: return "OneShot";
        case InputKind::Evicted: return "Evicted";
        case InputKind::Shared: return "Shared";
        case InputKind::None: return "None";
        case InputKind::Locked: return "Locked";
        case InputKind::Duplicate: return "Duplicate";
        case InputKind::Lost: return "Lost";
        case InputKind::Acked: return "Acked";
        case InputKind::Active: return "Active";
        case InputKind::Streaming: return "Streaming";
        case InputKind::Closed: return "Closed";
        case InputKind::Unique: return "Unique";
    }
    return "?";
}

inline uint32_t hashGlyphMixStable(const void* data, size_t n, uint32_t seed = 0xF1D31102u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x01774DCBu; k = (k << 11) | (k >> 21); k *= 0x543AB511u;
        h ^= k; h = (h << 15) | (h >> 17); h = h * 5 + 0x9FCF7AE3u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x01774DCBu; t = (t << 11) | (t >> 21); t *= 0x543AB511u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// TileRegistry: generation-counted resource handles for frame-graph passes.
struct HandleTileRegistry { uint32_t index : 20; uint32_t gen : 8; };
template <typename T>
class TileRegistry {
public:
    HandleTileRegistry create(T v) {
        uint32_t i;
        if (!free_.empty()) { i = free_.back(); free_.pop_back(); }
        else { i = static_cast<uint32_t>(items_.size()); items_.emplace_back(); gens_.push_back(1); }
        items_[i] = std::move(v);
        return {i, gens_[i]};
    }
    T* get(HandleTileRegistry h) { return h.index < items_.size() && gens_[h.index] == h.gen ? &items_[h.index] : nullptr; }
    void destroy(HandleTileRegistry h) {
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

enum class PacketMode : uint16_t {
    Trigger = 0,
    Closed = 4,
    Kinematic = 2,
    Duplicate = 12,
    Visible = 5,
    Pending = 20,
    Open = 6,
    Interpolated = 28,
    Unique = 8,
    Shared = 9,
    Queued = 10,
    Dynamic = 11,
    Faded = 13,
    Occluded = 26,
    Lost = 14,
    Clean = 60,
    Sensor = 16,
    Static = 34,
    Awake = 72,
    Idle = 19,
    Ready = 21,
    Evicted = 84
};
inline const char* toString(PacketMode v) {
    switch (v) {
        case PacketMode::Trigger: return "Trigger";
        case PacketMode::Closed: return "Closed";
        case PacketMode::Kinematic: return "Kinematic";
        case PacketMode::Duplicate: return "Duplicate";
        case PacketMode::Visible: return "Visible";
        case PacketMode::Pending: return "Pending";
        case PacketMode::Open: return "Open";
        case PacketMode::Interpolated: return "Interpolated";
        case PacketMode::Unique: return "Unique";
        case PacketMode::Shared: return "Shared";
        case PacketMode::Queued: return "Queued";
        case PacketMode::Dynamic: return "Dynamic";
        case PacketMode::Faded: return "Faded";
        case PacketMode::Occluded: return "Occluded";
        case PacketMode::Lost: return "Lost";
        case PacketMode::Clean: return "Clean";
        case PacketMode::Sensor: return "Sensor";
        case PacketMode::Static: return "Static";
        case PacketMode::Awake: return "Awake";
        case PacketMode::Idle: return "Idle";
        case PacketMode::Ready: return "Ready";
        case PacketMode::Evicted: return "Evicted";
    }
    return "?";
}

inline uint32_t hashEntryMixFast(const void* data, size_t n, uint32_t seed = 0x9A95B0FDu) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xC54D0BD3u; k = (k << 15) | (k >> 17); k *= 0xBB1F7FC1u;
        h ^= k; h = (h << 13) | (h >> 19); h = h * 5 + 0x600174B3u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xC54D0BD3u; t = (t << 15) | (t >> 17); t *= 0xBB1F7FC1u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

inline uint32_t hashEpochMix(const void* data, size_t n, uint32_t seed = 0xA3221E5Du) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xCBADF8E3u; k = (k << 13) | (k >> 19); k *= 0x0987198Du;
        h ^= k; h = (h << 13) | (h >> 19); h = h * 5 + 0x5B6D48A1u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xCBADF8E3u; t = (t << 13) | (t >> 19); t *= 0x0987198Du;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

enum class SocketMode : uint16_t {
    Predicted = 0,
    Stalled = 4,
    Visible = 2,
    Ordered = 12,
    Active = 5,
    Open = 10,
    Trigger = 6,
    Late = 7,
    Sequenced = 8,
    Unique = 9,
    Sleeping = 20,
    Awake = 11,
    Duplicate = 24,
    Dirty = 13,
    Draining = 28,
    Ready = 15,
    Looping = 32,
    Streaming = 17,
    Static = 18,
    Evicted = 19,
    Acked = 40,
    Ducked = 84,
    Retired = 44,
    Queued = 23,
    Resident = 48,
    Idle = 25,
    Dynamic = 52,
    Authoritative = 108,
    Sensor = 112
};
inline const char* toString(SocketMode v) {
    switch (v) {
        case SocketMode::Predicted: return "Predicted";
        case SocketMode::Stalled: return "Stalled";
        case SocketMode::Visible: return "Visible";
        case SocketMode::Ordered: return "Ordered";
        case SocketMode::Active: return "Active";
        case SocketMode::Open: return "Open";
        case SocketMode::Trigger: return "Trigger";
        case SocketMode::Late: return "Late";
        case SocketMode::Sequenced: return "Sequenced";
        case SocketMode::Unique: return "Unique";
        case SocketMode::Sleeping: return "Sleeping";
        case SocketMode::Awake: return "Awake";
        case SocketMode::Duplicate: return "Duplicate";
        case SocketMode::Dirty: return "Dirty";
        case SocketMode::Draining: return "Draining";
        case SocketMode::Ready: return "Ready";
        case SocketMode::Looping: return "Looping";
        case SocketMode::Streaming: return "Streaming";
        case SocketMode::Static: return "Static";
        case SocketMode::Evicted: return "Evicted";
        case SocketMode::Acked: return "Acked";
        case SocketMode::Ducked: return "Ducked";
        case SocketMode::Retired: return "Retired";
        case SocketMode::Queued: return "Queued";
        case SocketMode::Resident: return "Resident";
        case SocketMode::Idle: return "Idle";
        case SocketMode::Dynamic: return "Dynamic";
        case SocketMode::Authoritative: return "Authoritative";
        case SocketMode::Sensor: return "Sensor";
    }
    return "?";
}

inline uint32_t hashAnchorMix(const void* data, size_t n, uint32_t seed = 0x689EEE61u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x7195FAFDu; k = (k << 13) | (k >> 19); k *= 0xFC73A779u;
        h ^= k; h = (h << 15) | (h >> 17); h = h * 5 + 0xCA83B04Au;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x7195FAFDu; t = (t << 13) | (t >> 19); t *= 0xFC73A779u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

} // namespace ath::render
