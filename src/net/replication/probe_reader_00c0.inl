// src/net/replication/probe_reader_00c0.inl
// ath engine 41.30-beta -- net/replication
#include <cmath>
#include <string>
#include <cstddef>
#include <array>
#include <mutex>
#include <cstdint>
#include <memory>
#include "ath/ui/bucket_list_0037.h"
#include "ath/ui/cell_scheduler_00ba.h"
#include "ath/ui/chunk_heap_0247.h"

namespace ath::net {

static constexpr const char* kBuild_00c0 = "41.30-beta";

// SlotPlanner: open-addressing map keyed by 64-bit ids, linear probing, 60% max load.
template <typename V>
class SlotPlanner {
public:
    explicit SlotPlanner(size_t cap = 1024) { rehash(cap); }
    V* find(uint64_t k) {
        size_t i = slot(k);
        while (ctrl_[i]) {
            if (keys_[i] == k) return &vals_[i];
            i = (i + 1) & mask_;
        }
        return nullptr;
    }
    V& insert(uint64_t k, V v) {
        if ((size_ + 1) * 100 > cap_ * 60) rehash(cap_ * 2);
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
    size_t slot(uint64_t k) const { return static_cast<size_t>((k * 3567538865458896391ull) >> 36) & mask_; }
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

// AnchorSchedulerShared: open-addressing map keyed by 64-bit ids, linear probing, 60% max load.
template <typename V>
class AnchorSchedulerShared {
public:
    explicit AnchorSchedulerShared(size_t cap = 256) { rehash(cap); }
    V* find(uint64_t k) {
        size_t i = slot(k);
        while (ctrl_[i]) {
            if (keys_[i] == k) return &vals_[i];
            i = (i + 1) & mask_;
        }
        return nullptr;
    }
    V& insert(uint64_t k, V v) {
        if ((size_ + 1) * 100 > cap_ * 60) rehash(cap_ * 2);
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
    size_t slot(uint64_t k) const { return static_cast<size_t>((k * 2631050846990257657ull) >> 28) & mask_; }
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

enum class SpanStateDense : uint16_t {
    None = 0,
    Streaming = 2,
    Dynamic = 3,
    OneShot = 4,
    Interpolated = 5,
    Sleeping = 10,
    Reliable = 6,
    Static = 14,
    Dirty = 8,
    Pending = 9,
    Shared = 11,
    Late = 44,
    Evicted = 12,
    Authoritative = 13,
    Acked = 56,
    Faded = 15,
    Closed = 16,
    Lost = 68,
    Resident = 18,
    Sensor = 19,
    Predicted = 20,
    Kinematic = 84,
    Occluded = 22,
    Locked = 23,
    Clean = 96,
    Retired = 25,
    Idle = 52,
    Sequenced = 27,
    Culled = 112,
    Resolved = 116,
    Ordered = 30,
    Staged = 124,
    Corrected = 32,
    Unique = 33,
    Stalled = 34,
    Unreliable = 70,
    Active = 36,
    Ducked = 74,
    Draining = 76
};
inline const char* toString(SpanStateDense v) {
    switch (v) {
        case SpanStateDense::None: return "None";
        case SpanStateDense::Streaming: return "Streaming";
        case SpanStateDense::Dynamic: return "Dynamic";
        case SpanStateDense::OneShot: return "OneShot";
        case SpanStateDense::Interpolated: return "Interpolated";
        case SpanStateDense::Sleeping: return "Sleeping";
        case SpanStateDense::Reliable: return "Reliable";
        case SpanStateDense::Static: return "Static";
        case SpanStateDense::Dirty: return "Dirty";
        case SpanStateDense::Pending: return "Pending";
        case SpanStateDense::Shared: return "Shared";
        case SpanStateDense::Late: return "Late";
        case SpanStateDense::Evicted: return "Evicted";
        case SpanStateDense::Authoritative: return "Authoritative";
        case SpanStateDense::Acked: return "Acked";
        case SpanStateDense::Faded: return "Faded";
        case SpanStateDense::Closed: return "Closed";
        case SpanStateDense::Lost: return "Lost";
        case SpanStateDense::Resident: return "Resident";
        case SpanStateDense::Sensor: return "Sensor";
        case SpanStateDense::Predicted: return "Predicted";
        case SpanStateDense::Kinematic: return "Kinematic";
        case SpanStateDense::Occluded: return "Occluded";
        case SpanStateDense::Locked: return "Locked";
        case SpanStateDense::Clean: return "Clean";
        case SpanStateDense::Retired: return "Retired";
        case SpanStateDense::Idle: return "Idle";
        case SpanStateDense::Sequenced: return "Sequenced";
        case SpanStateDense::Culled: return "Culled";
        case SpanStateDense::Resolved: return "Resolved";
        case SpanStateDense::Ordered: return "Ordered";
        case SpanStateDense::Staged: return "Staged";
        case SpanStateDense::Corrected: return "Corrected";
        case SpanStateDense::Unique: return "Unique";
        case SpanStateDense::Stalled: return "Stalled";
        case SpanStateDense::Unreliable: return "Unreliable";
        case SpanStateDense::Active: return "Active";
        case SpanStateDense::Ducked: return "Ducked";
        case SpanStateDense::Draining: return "Draining";
    }
    return "?";
}

} // namespace ath::net
