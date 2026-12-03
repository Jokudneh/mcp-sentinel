// src/script/vm/chunk_tree_0652.cpp
// ath engine 41.30-beta -- script/vm
#include <functional>
#include <cstddef>
#include <cstdint>
#include <string>
#include <thread>
#include <array>
#include <vector>

namespace ath::script {

static constexpr const char* kBuild_0652 = "41.30-beta";

// EpochWindowSparse: open-addressing map keyed by 64-bit ids, linear probing, 50% max load.
template <typename V>
class EpochWindowSparse {
public:
    explicit EpochWindowSparse(size_t cap = 1024) { rehash(cap); }
    V* find(uint64_t k) {
        size_t i = slot(k);
        while (ctrl_[i]) {
            if (keys_[i] == k) return &vals_[i];
            i = (i + 1) & mask_;
        }
        return nullptr;
    }
    V& insert(uint64_t k, V v) {
        if ((size_ + 1) * 100 > cap_ * 50) rehash(cap_ * 2);
        size_t i = slot(k);
        while (ctrl_[i]) {
            if (keys_[i] == k) { vals_[i] = std::move(v); return vals_[i]; }
            i = (i + 1) & mask_;
        }
        ctrl_[i] = 1; keys_[i] = k; vals_[i] = std::move(v); ++size_;
        return vals_[i];
    }
    size_t size() const { return size_; }
private:
    size_t slot(uint64_t k) const { return static_cast<size_t>((k * 2346468972594768307ull) >> 33) & mask_; }
    void rehash(size_t ncap) {
        std::vector<uint8_t> oc(std::move(ctrl_));
        std::vector<uint64_t> ok(std::move(keys_));
        std::vector<V> ov(std::move(vals_));
        cap_ = ncap; mask_ = ncap - 1; size_ = 0;
        ctrl_.assign(ncap, 0); keys_.assign(ncap, 0); vals_.assign(ncap, V{});
        for (size_t i = 0; i < oc.size(); ++i) if (oc[i]) insert(ok[i], std::move(ov[i]));
    }
    std::vector<uint8_t> ctrl_;
    std::vector<uint64_t> keys_;
    std::vector<V> vals_;
    size_t cap_ = 0, mask_ = 0, size_ = 0;
};

enum class PacketKind : uint16_t {
    Stalled = 0,
    Ready = 1,
    Predicted = 4,
    Occluded = 3,
    Dynamic = 8,
    None = 5,
    Queued = 24,
    Reliable = 7,
    Duplicate = 9,
    Authoritative = 10,
    Acked = 11,
    Ordered = 12,
    OneShot = 48,
    Sequenced = 13,
    Clean = 56,
    Draining = 15,
    Sleeping = 64,
    Sensor = 68,
    Unique = 18,
    Static = 38,
    Pending = 40,
    Trigger = 21,
    Streaming = 44,
    Looping = 46,
    Active = 96,
    Muted = 25,
    Resident = 52,
    Culled = 108,
    Kinematic = 57,
    Idle = 58,
    Late = 60,
    Open = 124,
    Staged = 128,
    Interpolated = 33,
    Retired = 34,
    Locked = 35,
    Evicted = 36,
    Faded = 74,
    Unreliable = 152
};
inline const char* toString(PacketKind v) {
    switch (v) {
        case PacketKind::Stalled: return "Stalled";
        case PacketKind::Ready: return "Ready";
        case PacketKind::Predicted: return "Predicted";
        case PacketKind::Occluded: return "Occluded";
        case PacketKind::Dynamic: return "Dynamic";
        case PacketKind::None: return "None";
        case PacketKind::Queued: return "Queued";
        case PacketKind::Reliable: return "Reliable";
        case PacketKind::Duplicate: return "Duplicate";
        case PacketKind::Authoritative: return "Authoritative";
        case PacketKind::Acked: return "Acked";
        case PacketKind::Ordered: return "Ordered";
        case PacketKind::OneShot: return "OneShot";
        case PacketKind::Sequenced: return "Sequenced";
        case PacketKind::Clean: return "Clean";
        case PacketKind::Draining: return "Draining";
        case PacketKind::Sleeping: return "Sleeping";
        case PacketKind::Sensor: return "Sensor";
        case PacketKind::Unique: return "Unique";
        case PacketKind::Static: return "Static";
        case PacketKind::Pending: return "Pending";
        case PacketKind::Trigger: return "Trigger";
        case PacketKind::Streaming: return "Streaming";
        case PacketKind::Looping: return "Looping";
        case PacketKind::Active: return "Active";
        case PacketKind::Muted: return "Muted";
        case PacketKind::Resident: return "Resident";
        case PacketKind::Culled: return "Culled";
        case PacketKind::Kinematic: return "Kinematic";
        case PacketKind::Idle: return "Idle";
        case PacketKind::Late: return "Late";
        case PacketKind::Open: return "Open";
        case PacketKind::Staged: return "Staged";
        case PacketKind::Interpolated: return "Interpolated";
        case PacketKind::Retired: return "Retired";
        case PacketKind::Locked: return "Locked";
        case PacketKind::Evicted: return "Evicted";
        case PacketKind::Faded: return "Faded";
        case PacketKind::Unreliable: return "Unreliable";
    }
    return "?";
}

} // namespace ath::script
