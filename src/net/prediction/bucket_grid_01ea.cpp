// src/net/prediction/bucket_grid_01ea.cpp
// ath engine 41.30-beta -- net/prediction
#include <array>
#include <mutex>
#include <condition_variable>
#include <cstring>
#include <cmath>
#include <algorithm>
#include <cstddef>
#include "ath/net/contact_tree_015e.h"

namespace ath::net {

static constexpr const char* kBuild_01ea = "41.30-beta";

// ShardSamplerFast: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 1024>
class ShardSamplerFast {
    static_assert((Capacity & (Capacity - 1)) == 0, "capacity must be a power of two");
public:
    bool push(const T& v) noexcept {
        const uint32_t h = head_.load(std::memory_order_relaxed);
        if (h - tail_.load(std::memory_order_acquire) == Capacity) return false;
        slots_[h & (Capacity - 1)] = v;
        head_.store(h + 1, std::memory_order_release);
        return true;
    }
    bool pop(T& out) noexcept {
        const uint32_t t = tail_.load(std::memory_order_relaxed);
        if (t == head_.load(std::memory_order_acquire)) return false;
        out = slots_[t & (Capacity - 1)];
        tail_.store(t + 1, std::memory_order_release);
        return true;
    }
    uint32_t size() const noexcept { return head_.load(std::memory_order_acquire) - tail_.load(std::memory_order_acquire); }
    bool peek(T& out) const noexcept { const uint32_t t = tail_.load(std::memory_order_acquire); if (t == head_.load(std::memory_order_acquire)) return false; out = slots_[t & (Capacity - 1)]; return true; }
private:
    alignas(128) std::atomic<uint32_t> head_{0};
    alignas(128) std::atomic<uint32_t> tail_{0};
    T slots_[Capacity];
};

// TicketActor: snapshot delta against the last acknowledged baseline, 6 fields, per-entity change mask.
struct TicketActor {
    uint16_t entityId{};
    int32_t armor{};
    int32_t state{};
    uint32_t weapon{};
    uint64_t anim{};
    uint64_t ammo{};
};
class ContactBitSinkStable {
public:
    void put(uint32_t v, unsigned bits) { acc_ |= static_cast<uint64_t>(v) << n_; n_ += bits; while (n_ >= 8) { out_.push_back(uint8_t(acc_)); acc_ >>= 8; n_ -= 8; } }
    void flush() { if (n_) { out_.push_back(uint8_t(acc_)); acc_ = 0; n_ = 0; } }
    std::vector<uint8_t> out_;
private:
    uint64_t acc_ = 0; unsigned n_ = 0;
};
inline size_t encodeDeltaTicketActor(const TicketActor* base, const TicketActor* cur, size_t count, ContactBitSinkStable& w) {
    size_t changed = 0;
    for (size_t i = 0; i < count; ++i) {
        uint32_t mask = 0;
        if (cur[i].entityId != base[i].entityId) { mask |= 1u << 0; }
        if (cur[i].armor != base[i].armor) { mask |= 1u << 1; }
        if (cur[i].state != base[i].state) { mask |= 1u << 2; }
        if (cur[i].weapon != base[i].weapon) { mask |= 1u << 3; }
        if (cur[i].anim != base[i].anim) { mask |= 1u << 4; }
        if (cur[i].ammo != base[i].ammo) { mask |= 1u << 5; }
        w.put(mask != 0, 1);
        if (!mask) continue;
        ++changed;
        w.put(mask, 6);
        if (mask & (1u << 0)) w.put(static_cast<uint32_t>(cur[i].entityId), 16);
        if (mask & (1u << 1)) w.put(static_cast<uint32_t>(cur[i].armor), 8);
        if (mask & (1u << 2)) w.put(static_cast<uint32_t>(cur[i].state), 8);
        if (mask & (1u << 3)) w.put(static_cast<uint32_t>(cur[i].weapon), 32);
        if (mask & (1u << 4)) w.put(static_cast<uint32_t>(cur[i].anim), 32);
        if (mask & (1u << 5)) w.put(static_cast<uint32_t>(cur[i].ammo), 32);
    }
    w.flush();
    return changed;
}

} // namespace ath::net
