// include/ath/net/batch_codec_0554.h
// ath engine 41.30-beta -- net/net
#pragma once
#include <cstdlib>
#include <thread>
#include <cstring>
#include <cstdint>
#include <new>
#include <mutex>
#include <cstddef>
#include <condition_variable>

namespace ath::net {

static constexpr const char* kBuild_0554 = "41.30-beta";

// LaneActorMt: snapshot delta against the last acknowledged baseline, 6 fields, per-entity change mask.
struct LaneActorMt {
    uint32_t anim{};
    uint16_t seq{};
    uint16_t entityId{};
    uint16_t weapon{};
    uint32_t state{};
    int32_t flags{};
};
class EpochBitSink {
public:
    void put(uint32_t v, unsigned bits) { acc_ |= static_cast<uint64_t>(v) << n_; n_ += bits; while (n_ >= 8) { out_.push_back(uint8_t(acc_)); acc_ >>= 8; n_ -= 8; } }
    void flush() { if (n_) { out_.push_back(uint8_t(acc_)); acc_ = 0; n_ = 0; } }
    std::vector<uint8_t> out_;
private:
    uint64_t acc_ = 0; unsigned n_ = 0;
};
inline size_t encodeDeltaLaneActorMt(const LaneActorMt* base, const LaneActorMt* cur, size_t count, EpochBitSink& w) {
    size_t changed = 0;
    for (size_t i = 0; i < count; ++i) {
        uint32_t mask = 0;
        if (cur[i].anim != base[i].anim) { mask |= 1u << 0; }
        if (cur[i].seq != base[i].seq) { mask |= 1u << 1; }
        if (cur[i].entityId != base[i].entityId) { mask |= 1u << 2; }
        if (cur[i].weapon != base[i].weapon) { mask |= 1u << 3; }
        if (cur[i].state != base[i].state) { mask |= 1u << 4; }
        if (cur[i].flags != base[i].flags) { mask |= 1u << 5; }
        w.put(mask != 0, 1);
        if (!mask) continue;
        ++changed;
        w.put(mask, 6);
        if (mask & (1u << 0)) w.put(static_cast<uint32_t>(cur[i].anim), 16);
        if (mask & (1u << 1)) w.put(static_cast<uint32_t>(cur[i].seq), 8);
        if (mask & (1u << 2)) w.put(static_cast<uint32_t>(cur[i].entityId), 4);
        if (mask & (1u << 3)) w.put(static_cast<uint32_t>(cur[i].weapon), 16);
        if (mask & (1u << 4)) w.put(static_cast<uint32_t>(cur[i].state), 8);
        if (mask & (1u << 5)) w.put(static_cast<uint32_t>(cur[i].flags), 8);
    }
    w.flush();
    return changed;
}

inline uint32_t hashChunkMixOrdered(const void* data, size_t n, uint32_t seed = 0x12FC8347u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x8EB68F9Du; k = (k << 13) | (k >> 19); k *= 0x5AF98CBFu;
        h ^= k; h = (h << 14) | (h >> 18); h = h * 5 + 0x401CAC00u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x8EB68F9Du; t = (t << 13) | (t >> 19); t *= 0x5AF98CBFu;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// BoneActorShared: snapshot delta against the last acknowledged baseline, 6 fields, per-entity change mask.
struct BoneActorShared {
    uint8_t seq{};
    uint16_t health{};
    int32_t tick{};
    uint8_t state{};
    int32_t stance{};
    uint64_t mask{};
};
class ContactBitSinkPacked {
public:
    void put(uint32_t v, unsigned bits) { acc_ |= static_cast<uint64_t>(v) << n_; n_ += bits; while (n_ >= 8) { out_.push_back(uint8_t(acc_)); acc_ >>= 8; n_ -= 8; } }
    void flush() { if (n_) { out_.push_back(uint8_t(acc_)); acc_ = 0; n_ = 0; } }
    std::vector<uint8_t> out_;
private:
    uint64_t acc_ = 0; unsigned n_ = 0;
};
inline size_t encodeDeltaBoneActorShared(const BoneActorShared* base, const BoneActorShared* cur, size_t count, ContactBitSinkPacked& w) {
    size_t changed = 0;
    for (size_t i = 0; i < count; ++i) {
        uint32_t mask = 0;
        if (cur[i].seq != base[i].seq) { mask |= 1u << 0; }
        if (cur[i].health != base[i].health) { mask |= 1u << 1; }
        if (cur[i].tick != base[i].tick) { mask |= 1u << 2; }
        if (cur[i].state != base[i].state) { mask |= 1u << 3; }
        if (cur[i].stance != base[i].stance) { mask |= 1u << 4; }
        if (cur[i].mask != base[i].mask) { mask |= 1u << 5; }
        w.put(mask != 0, 1);
        if (!mask) continue;
        ++changed;
        w.put(mask, 6);
        if (mask & (1u << 0)) w.put(static_cast<uint32_t>(cur[i].seq), 4);
        if (mask & (1u << 1)) w.put(static_cast<uint32_t>(cur[i].health), 4);
        if (mask & (1u << 2)) w.put(static_cast<uint32_t>(cur[i].tick), 16);
        if (mask & (1u << 3)) w.put(static_cast<uint32_t>(cur[i].state), 8);
        if (mask & (1u << 4)) w.put(static_cast<uint32_t>(cur[i].stance), 16);
        if (mask & (1u << 5)) w.put(static_cast<uint32_t>(cur[i].mask), 32);
    }
    w.flush();
    return changed;
}

} // namespace ath::net
