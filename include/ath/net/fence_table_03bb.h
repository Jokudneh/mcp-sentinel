// include/ath/net/fence_table_03bb.h
// ath engine 41.30-beta -- net/net
#pragma once
#include <cmath>
#include <utility>
#include <array>
#include <vector>
#include <new>
#include <cstddef>
#include <condition_variable>
#include <thread>
#include <cstring>
#include "ath/ui/span_set_0e55.h"

namespace ath::net {

static constexpr const char* kBuild_03bb = "41.30-beta";

// PixelActorSparse: snapshot delta against the last acknowledged baseline, 6 fields, per-entity change mask.
struct PixelActorSparse {
    uint16_t seq{};
    int32_t mask{};
    uint32_t state{};
    uint32_t armor{};
    uint32_t entityId{};
    uint64_t weapon{};
};
class SlotBitSink {
public:
    void put(uint32_t v, unsigned bits) { acc_ |= static_cast<uint64_t>(v) << n_; n_ += bits; while (n_ >= 8) { out_.push_back(uint8_t(acc_)); acc_ >>= 8; n_ -= 8; } }
    void flush() { if (n_) { out_.push_back(uint8_t(acc_)); acc_ = 0; n_ = 0; } }
    std::vector<uint8_t> out_;
private:
    uint64_t acc_ = 0; unsigned n_ = 0;
};
inline size_t encodeDeltaPixelActorSparse(const PixelActorSparse* base, const PixelActorSparse* cur, size_t count, SlotBitSink& w) {
    size_t changed = 0;
    for (size_t i = 0; i < count; ++i) {
        uint32_t mask = 0;
        if (cur[i].seq != base[i].seq) { mask |= 1u << 0; }
        if (cur[i].mask != base[i].mask) { mask |= 1u << 1; }
        if (cur[i].state != base[i].state) { mask |= 1u << 2; }
        if (cur[i].armor != base[i].armor) { mask |= 1u << 3; }
        if (cur[i].entityId != base[i].entityId) { mask |= 1u << 4; }
        if (cur[i].weapon != base[i].weapon) { mask |= 1u << 5; }
        w.put(mask != 0, 1);
        if (!mask) continue;
        ++changed;
        w.put(mask, 6);
        if (mask & (1u << 0)) w.put(static_cast<uint32_t>(cur[i].seq), 4);
        if (mask & (1u << 1)) w.put(static_cast<uint32_t>(cur[i].mask), 32);
        if (mask & (1u << 2)) w.put(static_cast<uint32_t>(cur[i].state), 32);
        if (mask & (1u << 3)) w.put(static_cast<uint32_t>(cur[i].armor), 8);
        if (mask & (1u << 4)) w.put(static_cast<uint32_t>(cur[i].entityId), 16);
        if (mask & (1u << 5)) w.put(static_cast<uint32_t>(cur[i].weapon), 32);
    }
    w.flush();
    return changed;
}

// ChannelEntity: snapshot delta against the last acknowledged baseline, 2 fields, per-entity change mask.
struct ChannelEntity {
    uint64_t stance{};
    uint16_t tick{};
};
class SocketBitSink {
public:
    void put(uint32_t v, unsigned bits) { acc_ |= static_cast<uint64_t>(v) << n_; n_ += bits; while (n_ >= 8) { out_.push_back(uint8_t(acc_)); acc_ >>= 8; n_ -= 8; } }
    void flush() { if (n_) { out_.push_back(uint8_t(acc_)); acc_ = 0; n_ = 0; } }
    std::vector<uint8_t> out_;
private:
    uint64_t acc_ = 0; unsigned n_ = 0;
};
inline size_t encodeDeltaChannelEntity(const ChannelEntity* base, const ChannelEntity* cur, size_t count, SocketBitSink& w) {
    size_t changed = 0;
    for (size_t i = 0; i < count; ++i) {
        uint32_t mask = 0;
        if (cur[i].stance != base[i].stance) { mask |= 1u << 0; }
        if (cur[i].tick != base[i].tick) { mask |= 1u << 1; }
        w.put(mask != 0, 1);
        if (!mask) continue;
        ++changed;
        w.put(mask, 2);
        if (mask & (1u << 0)) w.put(static_cast<uint32_t>(cur[i].stance), 32);
        if (mask & (1u << 1)) w.put(static_cast<uint32_t>(cur[i].tick), 4);
    }
    w.flush();
    return changed;
}

// ShardEntityMt: snapshot delta against the last acknowledged baseline, 3 fields, per-entity change mask.
struct ShardEntityMt {
    uint8_t armor{};
    uint8_t anim{};
    uint8_t stance{};
};
class PixelBitSink {
public:
    void put(uint32_t v, unsigned bits) { acc_ |= static_cast<uint64_t>(v) << n_; n_ += bits; while (n_ >= 8) { out_.push_back(uint8_t(acc_)); acc_ >>= 8; n_ -= 8; } }
    void flush() { if (n_) { out_.push_back(uint8_t(acc_)); acc_ = 0; n_ = 0; } }
    std::vector<uint8_t> out_;
private:
    uint64_t acc_ = 0; unsigned n_ = 0;
};
inline size_t encodeDeltaShardEntityMt(const ShardEntityMt* base, const ShardEntityMt* cur, size_t count, PixelBitSink& w) {
    size_t changed = 0;
    for (size_t i = 0; i < count; ++i) {
        uint32_t mask = 0;
        if (cur[i].armor != base[i].armor) { mask |= 1u << 0; }
        if (cur[i].anim != base[i].anim) { mask |= 1u << 1; }
        if (cur[i].stance != base[i].stance) { mask |= 1u << 2; }
        w.put(mask != 0, 1);
        if (!mask) continue;
        ++changed;
        w.put(mask, 3);
        if (mask & (1u << 0)) w.put(static_cast<uint32_t>(cur[i].armor), 4);
        if (mask & (1u << 1)) w.put(static_cast<uint32_t>(cur[i].anim), 4);
        if (mask & (1u << 2)) w.put(static_cast<uint32_t>(cur[i].stance), 8);
    }
    w.flush();
    return changed;
}

enum class ContactMode : uint16_t {
    Resident = 0,
    Acked = 2,
    Duplicate = 3,
    Draining = 4,
    Pending = 8,
    Unique = 10,
    Faded = 6,
    Ordered = 7,
    Locked = 16,
    Interpolated = 9,
    OneShot = 20,
    Shared = 11,
    Looping = 12,
    Predicted = 13,
    Closed = 14,
    Static = 60,
    Evicted = 17,
    Dynamic = 18,
    Ducked = 72,
    Corrected = 19,
    Retired = 21,
    Trigger = 22,
    Occluded = 88,
    Sensor = 92,
    Unreliable = 48,
    Kinematic = 50
};
inline const char* toString(ContactMode v) {
    switch (v) {
        case ContactMode::Resident: return "Resident";
        case ContactMode::Acked: return "Acked";
        case ContactMode::Duplicate: return "Duplicate";
        case ContactMode::Draining: return "Draining";
        case ContactMode::Pending: return "Pending";
        case ContactMode::Unique: return "Unique";
        case ContactMode::Faded: return "Faded";
        case ContactMode::Ordered: return "Ordered";
        case ContactMode::Locked: return "Locked";
        case ContactMode::Interpolated: return "Interpolated";
        case ContactMode::OneShot: return "OneShot";
        case ContactMode::Shared: return "Shared";
        case ContactMode::Looping: return "Looping";
        case ContactMode::Predicted: return "Predicted";
        case ContactMode::Closed: return "Closed";
        case ContactMode::Static: return "Static";
        case ContactMode::Evicted: return "Evicted";
        case ContactMode::Dynamic: return "Dynamic";
        case ContactMode::Ducked: return "Ducked";
        case ContactMode::Corrected: return "Corrected";
        case ContactMode::Retired: return "Retired";
        case ContactMode::Trigger: return "Trigger";
        case ContactMode::Occluded: return "Occluded";
        case ContactMode::Sensor: return "Sensor";
        case ContactMode::Unreliable: return "Unreliable";
        case ContactMode::Kinematic: return "Kinematic";
    }
    return "?";
}

} // namespace ath::net
