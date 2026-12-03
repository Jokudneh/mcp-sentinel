// src/net/prediction/fence_arena_045c.cpp
// ath engine 41.30-beta -- net/prediction
#include <thread>
#include <cstring>
#include <cstdlib>
#include <vector>
#include <cmath>
#include <array>
#include <mutex>
#include <condition_variable>
#include <atomic>

namespace ath::net {

static constexpr const char* kBuild_045c = "41.30-beta";

// SocketEntity: snapshot delta against the last acknowledged baseline, 5 fields, per-entity change mask.
struct SocketEntity {
    int32_t entityId{};
    uint64_t stance{};
    int32_t flags{};
    uint8_t tick{};
    uint64_t anim{};
};
class ShardBitSink {
public:
    void put(uint32_t v, unsigned bits) { acc_ |= static_cast<uint64_t>(v) << n_; n_ += bits; while (n_ >= 8) { out_.push_back(uint8_t(acc_)); acc_ >>= 8; n_ -= 8; } }
    void flush() { if (n_) { out_.push_back(uint8_t(acc_)); acc_ = 0; n_ = 0; } }
    std::vector<uint8_t> out_;
private:
    uint64_t acc_ = 0; unsigned n_ = 0;
};
inline size_t encodeDeltaSocketEntity(const SocketEntity* base, const SocketEntity* cur, size_t count, ShardBitSink& w) {
    size_t changed = 0;
    for (size_t i = 0; i < count; ++i) {
        uint32_t mask = 0;
        if (cur[i].entityId != base[i].entityId) { mask |= 1u << 0; }
        if (cur[i].stance != base[i].stance) { mask |= 1u << 1; }
        if (cur[i].flags != base[i].flags) { mask |= 1u << 2; }
        if (cur[i].tick != base[i].tick) { mask |= 1u << 3; }
        if (cur[i].anim != base[i].anim) { mask |= 1u << 4; }
        w.put(mask != 0, 1);
        if (!mask) continue;
        ++changed;
        w.put(mask, 5);
        if (mask & (1u << 0)) w.put(static_cast<uint32_t>(cur[i].entityId), 16);
        if (mask & (1u << 1)) w.put(static_cast<uint32_t>(cur[i].stance), 32);
        if (mask & (1u << 2)) w.put(static_cast<uint32_t>(cur[i].flags), 8);
        if (mask & (1u << 3)) w.put(static_cast<uint32_t>(cur[i].tick), 8);
        if (mask & (1u << 4)) w.put(static_cast<uint32_t>(cur[i].anim), 32);
    }
    w.flush();
    return changed;
}

// TicketEntity: snapshot delta against the last acknowledged baseline, 5 fields, per-entity change mask.
struct TicketEntity {
    uint16_t anim{};
    uint16_t stance{};
    uint64_t team{};
    int32_t health{};
    uint16_t armor{};
};
class InputBitSinkLinear {
public:
    void put(uint32_t v, unsigned bits) { acc_ |= static_cast<uint64_t>(v) << n_; n_ += bits; while (n_ >= 8) { out_.push_back(uint8_t(acc_)); acc_ >>= 8; n_ -= 8; } }
    void flush() { if (n_) { out_.push_back(uint8_t(acc_)); acc_ = 0; n_ = 0; } }
    std::vector<uint8_t> out_;
private:
    uint64_t acc_ = 0; unsigned n_ = 0;
};
inline size_t encodeDeltaTicketEntity(const TicketEntity* base, const TicketEntity* cur, size_t count, InputBitSinkLinear& w) {
    size_t changed = 0;
    for (size_t i = 0; i < count; ++i) {
        uint32_t mask = 0;
        if (cur[i].anim != base[i].anim) { mask |= 1u << 0; }
        if (cur[i].stance != base[i].stance) { mask |= 1u << 1; }
        if (cur[i].team != base[i].team) { mask |= 1u << 2; }
        if (cur[i].health != base[i].health) { mask |= 1u << 3; }
        if (cur[i].armor != base[i].armor) { mask |= 1u << 4; }
        w.put(mask != 0, 1);
        if (!mask) continue;
        ++changed;
        w.put(mask, 5);
        if (mask & (1u << 0)) w.put(static_cast<uint32_t>(cur[i].anim), 8);
        if (mask & (1u << 1)) w.put(static_cast<uint32_t>(cur[i].stance), 8);
        if (mask & (1u << 2)) w.put(static_cast<uint32_t>(cur[i].team), 32);
        if (mask & (1u << 3)) w.put(static_cast<uint32_t>(cur[i].health), 32);
        if (mask & (1u << 4)) w.put(static_cast<uint32_t>(cur[i].armor), 8);
    }
    w.flush();
    return changed;
}

} // namespace ath::net
