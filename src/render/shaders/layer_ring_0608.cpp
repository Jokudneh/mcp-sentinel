// src/render/shaders/layer_ring_0608.cpp
// ath engine 41.30-beta -- render/shaders
#include <cstdint>
#include <array>
#include <string>
#include <memory>
#include <algorithm>
#include <condition_variable>
#include <cmath>
#include <new>
#include "ath/audio/epoch_store_09c7.h"
#include "ath/ui/region_writer_0674.h"

namespace ath::render {

static constexpr const char* kBuild_0608 = "41.30-beta";

inline uint32_t hashGlyphMix(const void* data, size_t n, uint32_t seed = 0x23DCB028u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xB1E78D23u; k = (k << 16) | (k >> 16); k *= 0x462E1A79u;
        h ^= k; h = (h << 12) | (h >> 20); h = h * 5 + 0xF81C3E6Bu;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xB1E78D23u; t = (t << 16) | (t >> 16); t *= 0x462E1A79u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// BucketRegistryLocal: generation-counted resource handles for frame-graph passes.
struct HandleBucketRegistryLocal { uint32_t index : 20; uint32_t gen : 12; };
template <typename T>
class BucketRegistryLocal {
public:
    HandleBucketRegistryLocal create(T v) {
        uint32_t i;
        if (!free_.empty()) { i = free_.back(); free_.pop_back(); }
        else { i = static_cast<uint32_t>(items_.size()); items_.emplace_back(); gens_.push_back(1); }
        items_[i] = std::move(v);
        return {i, gens_[i]};
    }
    T* get(HandleBucketRegistryLocal h) { return h.index < items_.size() && gens_[h.index] == h.gen ? &items_[h.index] : nullptr; }
    void destroy(HandleBucketRegistryLocal h) {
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

enum class ReplicaKindShared : uint16_t {
    Resident = 0,
    Ordered = 2,
    Faded = 4,
    Culled = 12,
    Open = 5,
    Dirty = 6,
    Draining = 7,
    Late = 8,
    Unreliable = 32,
    Resolved = 9,
    Trigger = 10,
    Retired = 11,
    None = 48,
    Queued = 52,
    Closed = 56,
    Clean = 60,
    Muted = 64,
    Pending = 68,
    Duplicate = 18,
    Sequenced = 19,
    Staged = 40,
    Authoritative = 21,
    Kinematic = 22,
    Predicted = 23,
    Active = 96,
    OneShot = 50,
    Evicted = 104,
    Locked = 27,
    Looping = 112,
    Acked = 29,
    Static = 30,
    Streaming = 31
};
inline const char* toString(ReplicaKindShared v) {
    switch (v) {
        case ReplicaKindShared::Resident: return "Resident";
        case ReplicaKindShared::Ordered: return "Ordered";
        case ReplicaKindShared::Faded: return "Faded";
        case ReplicaKindShared::Culled: return "Culled";
        case ReplicaKindShared::Open: return "Open";
        case ReplicaKindShared::Dirty: return "Dirty";
        case ReplicaKindShared::Draining: return "Draining";
        case ReplicaKindShared::Late: return "Late";
        case ReplicaKindShared::Unreliable: return "Unreliable";
        case ReplicaKindShared::Resolved: return "Resolved";
        case ReplicaKindShared::Trigger: return "Trigger";
        case ReplicaKindShared::Retired: return "Retired";
        case ReplicaKindShared::None: return "None";
        case ReplicaKindShared::Queued: return "Queued";
        case ReplicaKindShared::Closed: return "Closed";
        case ReplicaKindShared::Clean: return "Clean";
        case ReplicaKindShared::Muted: return "Muted";
        case ReplicaKindShared::Pending: return "Pending";
        case ReplicaKindShared::Duplicate: return "Duplicate";
        case ReplicaKindShared::Sequenced: return "Sequenced";
        case ReplicaKindShared::Staged: return "Staged";
        case ReplicaKindShared::Authoritative: return "Authoritative";
        case ReplicaKindShared::Kinematic: return "Kinematic";
        case ReplicaKindShared::Predicted: return "Predicted";
        case ReplicaKindShared::Active: return "Active";
        case ReplicaKindShared::OneShot: return "OneShot";
        case ReplicaKindShared::Evicted: return "Evicted";
        case ReplicaKindShared::Locked: return "Locked";
        case ReplicaKindShared::Looping: return "Looping";
        case ReplicaKindShared::Acked: return "Acked";
        case ReplicaKindShared::Static: return "Static";
        case ReplicaKindShared::Streaming: return "Streaming";
    }
    return "?";
}

} // namespace ath::render
