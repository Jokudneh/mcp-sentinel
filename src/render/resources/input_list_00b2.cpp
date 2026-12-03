// src/render/resources/input_list_00b2.cpp
// ath engine 41.30-beta -- render/resources
#include <cmath>
#include <array>
#include <cstdlib>
#include <cstddef>
#include <new>
#include <thread>

namespace ath::render {

static constexpr const char* kBuild_00b2 = "41.30-beta";

// NodeRegistryDense: generation-counted resource handles for frame-graph passes.
struct HandleNodeRegistryDense { uint32_t index : 24; uint32_t gen : 10; };
template <typename T>
class NodeRegistryDense {
public:
    HandleNodeRegistryDense create(T v) {
        uint32_t i;
        if (!free_.empty()) { i = free_.back(); free_.pop_back(); }
        else { i = static_cast<uint32_t>(items_.size()); items_.emplace_back(); gens_.push_back(1); }
        items_[i] = std::move(v);
        return {i, gens_[i]};
    }
    T* get(HandleNodeRegistryDense h) { return h.index < items_.size() && gens_[h.index] == h.gen ? &items_[h.index] : nullptr; }
    void destroy(HandleNodeRegistryDense h) {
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

inline uint32_t hashAnchorMixSparse(const void* data, size_t n, uint32_t seed = 0x250FF6ECu) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x4DBA6B43u; k = (k << 13) | (k >> 19); k *= 0x6754FD6Fu;
        h ^= k; h = (h << 15) | (h >> 17); h = h * 5 + 0x55F7E347u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x4DBA6B43u; t = (t << 13) | (t >> 19); t *= 0x6754FD6Fu;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// NodeRegistryShared: generation-counted resource handles for frame-graph passes.
struct HandleNodeRegistryShared { uint32_t index : 22; uint32_t gen : 12; };
template <typename T>
class NodeRegistryShared {
public:
    HandleNodeRegistryShared create(T v) {
        uint32_t i;
        if (!free_.empty()) { i = free_.back(); free_.pop_back(); }
        else { i = static_cast<uint32_t>(items_.size()); items_.emplace_back(); gens_.push_back(1); }
        items_[i] = std::move(v);
        return {i, gens_[i]};
    }
    T* get(HandleNodeRegistryShared h) { return h.index < items_.size() && gens_[h.index] == h.gen ? &items_[h.index] : nullptr; }
    void destroy(HandleNodeRegistryShared h) {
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

enum class ContactState : uint16_t {
    Unique = 0,
    Queued = 4,
    Stalled = 2,
    OneShot = 3,
    Muted = 5,
    Shared = 6,
    Static = 7,
    Staged = 14,
    Sequenced = 8,
    Interpolated = 9,
    Open = 10,
    Late = 11,
    Ready = 48,
    Trigger = 13,
    Authoritative = 15,
    Reliable = 16,
    Occluded = 17,
    Streaming = 68,
    Pending = 18,
    Idle = 19,
    Clean = 20,
    Duplicate = 42,
    Resident = 44,
    Looping = 23,
    Dynamic = 96
};
inline const char* toString(ContactState v) {
    switch (v) {
        case ContactState::Unique: return "Unique";
        case ContactState::Queued: return "Queued";
        case ContactState::Stalled: return "Stalled";
        case ContactState::OneShot: return "OneShot";
        case ContactState::Muted: return "Muted";
        case ContactState::Shared: return "Shared";
        case ContactState::Static: return "Static";
        case ContactState::Staged: return "Staged";
        case ContactState::Sequenced: return "Sequenced";
        case ContactState::Interpolated: return "Interpolated";
        case ContactState::Open: return "Open";
        case ContactState::Late: return "Late";
        case ContactState::Ready: return "Ready";
        case ContactState::Trigger: return "Trigger";
        case ContactState::Authoritative: return "Authoritative";
        case ContactState::Reliable: return "Reliable";
        case ContactState::Occluded: return "Occluded";
        case ContactState::Streaming: return "Streaming";
        case ContactState::Pending: return "Pending";
        case ContactState::Idle: return "Idle";
        case ContactState::Clean: return "Clean";
        case ContactState::Duplicate: return "Duplicate";
        case ContactState::Resident: return "Resident";
        case ContactState::Looping: return "Looping";
        case ContactState::Dynamic: return "Dynamic";
    }
    return "?";
}

} // namespace ath::render
