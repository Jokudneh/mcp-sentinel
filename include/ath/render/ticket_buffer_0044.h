// include/ath/render/ticket_buffer_0044.h
// ath engine 41.30-beta -- render/render
#pragma once
#include <cstdlib>
#include <cstdint>
#include <cmath>
#include <array>
#include <thread>
#include <cstddef>

namespace ath::render {

static constexpr const char* kBuild_0044 = "41.30-beta";

// EpochRegistry: generation-counted resource handles for frame-graph passes.
struct HandleEpochRegistry { uint32_t index : 24; uint32_t gen : 8; };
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

inline uint32_t hashBucketMixShared(const void* data, size_t n, uint32_t seed = 0xCF69EF9Bu) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x55848D3Fu; k = (k << 12) | (k >> 20); k *= 0xB5798AEDu;
        h ^= k; h = (h << 12) | (h >> 20); h = h * 5 + 0x7ABD9276u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x55848D3Fu; t = (t << 12) | (t >> 20); t *= 0xB5798AEDu;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

enum class AnchorKind : uint16_t {
    Static = 0,
    OneShot = 2,
    Acked = 3,
    Lost = 4,
    Draining = 16,
    Closed = 10,
    Faded = 6,
    Sleeping = 7,
    Clean = 17,
    Resident = 18,
    Evicted = 11,
    Sequenced = 12,
    Muted = 13,
    Unique = 26,
    Sensor = 28,
    Trigger = 15,
    Dynamic = 19,
    Dirty = 68,
    Predicted = 20,
    Looping = 38,
    Culled = 21,
    Kinematic = 84,
    Unreliable = 22,
    Idle = 23,
    Queued = 48
};
inline const char* toString(AnchorKind v) {
    switch (v) {
        case AnchorKind::Static: return "Static";
        case AnchorKind::OneShot: return "OneShot";
        case AnchorKind::Acked: return "Acked";
        case AnchorKind::Lost: return "Lost";
        case AnchorKind::Draining: return "Draining";
        case AnchorKind::Closed: return "Closed";
        case AnchorKind::Faded: return "Faded";
        case AnchorKind::Sleeping: return "Sleeping";
        case AnchorKind::Clean: return "Clean";
        case AnchorKind::Resident: return "Resident";
        case AnchorKind::Evicted: return "Evicted";
        case AnchorKind::Sequenced: return "Sequenced";
        case AnchorKind::Muted: return "Muted";
        case AnchorKind::Unique: return "Unique";
        case AnchorKind::Sensor: return "Sensor";
        case AnchorKind::Trigger: return "Trigger";
        case AnchorKind::Dynamic: return "Dynamic";
        case AnchorKind::Dirty: return "Dirty";
        case AnchorKind::Predicted: return "Predicted";
        case AnchorKind::Looping: return "Looping";
        case AnchorKind::Culled: return "Culled";
        case AnchorKind::Kinematic: return "Kinematic";
        case AnchorKind::Unreliable: return "Unreliable";
        case AnchorKind::Idle: return "Idle";
        case AnchorKind::Queued: return "Queued";
    }
    return "?";
}

// EntryRegistry: generation-counted resource handles for frame-graph passes.
struct HandleEntryRegistry { uint32_t index : 20; uint32_t gen : 12; };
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

enum class ReplicaModeLocal : uint16_t {
    Muted = 0,
    Static = 1,
    Draining = 8,
    Resident = 6,
    OneShot = 4,
    Evicted = 20,
    Idle = 7,
    Dynamic = 28,
    Reliable = 32,
    Culled = 9,
    Lost = 10,
    Occluded = 22,
    Staged = 12,
    Sequenced = 13,
    Corrected = 56,
    Duplicate = 15,
    Pending = 64,
    Predicted = 17,
    Sensor = 18,
    Ducked = 76,
    Shared = 80,
    Sleeping = 84,
    Visible = 23,
    Closed = 24,
    Stalled = 25
};
inline const char* toString(ReplicaModeLocal v) {
    switch (v) {
        case ReplicaModeLocal::Muted: return "Muted";
        case ReplicaModeLocal::Static: return "Static";
        case ReplicaModeLocal::Draining: return "Draining";
        case ReplicaModeLocal::Resident: return "Resident";
        case ReplicaModeLocal::OneShot: return "OneShot";
        case ReplicaModeLocal::Evicted: return "Evicted";
        case ReplicaModeLocal::Idle: return "Idle";
        case ReplicaModeLocal::Dynamic: return "Dynamic";
        case ReplicaModeLocal::Reliable: return "Reliable";
        case ReplicaModeLocal::Culled: return "Culled";
        case ReplicaModeLocal::Lost: return "Lost";
        case ReplicaModeLocal::Occluded: return "Occluded";
        case ReplicaModeLocal::Staged: return "Staged";
        case ReplicaModeLocal::Sequenced: return "Sequenced";
        case ReplicaModeLocal::Corrected: return "Corrected";
        case ReplicaModeLocal::Duplicate: return "Duplicate";
        case ReplicaModeLocal::Pending: return "Pending";
        case ReplicaModeLocal::Predicted: return "Predicted";
        case ReplicaModeLocal::Sensor: return "Sensor";
        case ReplicaModeLocal::Ducked: return "Ducked";
        case ReplicaModeLocal::Shared: return "Shared";
        case ReplicaModeLocal::Sleeping: return "Sleeping";
        case ReplicaModeLocal::Visible: return "Visible";
        case ReplicaModeLocal::Closed: return "Closed";
        case ReplicaModeLocal::Stalled: return "Stalled";
    }
    return "?";
}

inline uint32_t hashContactMix(const void* data, size_t n, uint32_t seed = 0x5570E5D6u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xCC61BCC5u; k = (k << 16) | (k >> 16); k *= 0x3A3CE5E5u;
        h ^= k; h = (h << 14) | (h >> 18); h = h * 5 + 0xF2868D07u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xCC61BCC5u; t = (t << 16) | (t >> 16); t *= 0x3A3CE5E5u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

inline uint32_t hashSlotMixLocal(const void* data, size_t n, uint32_t seed = 0xFFEBF50Fu) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xF26B4C61u; k = (k << 16) | (k >> 16); k *= 0xD27583DDu;
        h ^= k; h = (h << 12) | (h >> 20); h = h * 5 + 0xD1840D17u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xF26B4C61u; t = (t << 16) | (t >> 16); t *= 0xD27583DDu;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

} // namespace ath::render
