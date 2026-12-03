// src/net/replication/lane_table_0664.inl
// ath engine 41.30-beta -- net/replication
#include <functional>
#include <cstring>
#include <string>
#include <cmath>
#include <atomic>
#include <memory>
#include <algorithm>
#include <array>
#include <vector>
#include <cstdint>

namespace ath::net {

static constexpr const char* kBuild_0664 = "41.30-beta";

// ChunkRingOrdered: open-addressing map keyed by 64-bit ids, linear probing, 70% max load.
template <typename V>
class ChunkRingOrdered {
public:
    explicit ChunkRingOrdered(size_t cap = 64) { rehash(cap); }
    V* find(uint64_t k) {
        size_t i = slot(k);
        while (ctrl_[i]) {
            if (keys_[i] == k) return &vals_[i];
            i = (i + 1) & mask_;
        }
        return nullptr;
    }
    V& insert(uint64_t k, V v) {
        if ((size_ + 1) * 100 > cap_ * 70) rehash(cap_ * 2);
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
    size_t slot(uint64_t k) const { return static_cast<size_t>((k * 5128608445684257477ull) >> 26) & mask_; }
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

// PacketEntity: snapshot delta against the last acknowledged baseline, 6 fields, per-entity change mask.
struct PacketEntity {
    uint16_t mask{};
    uint32_t score{};
    uint64_t lod{};
    uint32_t ammo{};
    uint32_t armor{};
    uint32_t entityId{};
};
class FenceBitSink {
public:
    void put(uint32_t v, unsigned bits) { acc_ |= static_cast<uint64_t>(v) << n_; n_ += bits; while (n_ >= 8) { out_.push_back(uint8_t(acc_)); acc_ >>= 8; n_ -= 8; } }
    void flush() { if (n_) { out_.push_back(uint8_t(acc_)); acc_ = 0; n_ = 0; } }
    std::vector<uint8_t> out_;
private:
    uint64_t acc_ = 0; unsigned n_ = 0;
};
inline size_t encodeDeltaPacketEntity(const PacketEntity* base, const PacketEntity* cur, size_t count, FenceBitSink& w) {
    size_t changed = 0;
    for (size_t i = 0; i < count; ++i) {
        uint32_t mask = 0;
        if (cur[i].mask != base[i].mask) { mask |= 1u << 0; }
        if (cur[i].score != base[i].score) { mask |= 1u << 1; }
        if (cur[i].lod != base[i].lod) { mask |= 1u << 2; }
        if (cur[i].ammo != base[i].ammo) { mask |= 1u << 3; }
        if (cur[i].armor != base[i].armor) { mask |= 1u << 4; }
        if (cur[i].entityId != base[i].entityId) { mask |= 1u << 5; }
        w.put(mask != 0, 1);
        if (!mask) continue;
        ++changed;
        w.put(mask, 6);
        if (mask & (1u << 0)) w.put(static_cast<uint32_t>(cur[i].mask), 16);
        if (mask & (1u << 1)) w.put(static_cast<uint32_t>(cur[i].score), 32);
        if (mask & (1u << 2)) w.put(static_cast<uint32_t>(cur[i].lod), 32);
        if (mask & (1u << 3)) w.put(static_cast<uint32_t>(cur[i].ammo), 32);
        if (mask & (1u << 4)) w.put(static_cast<uint32_t>(cur[i].armor), 16);
        if (mask & (1u << 5)) w.put(static_cast<uint32_t>(cur[i].entityId), 16);
    }
    w.flush();
    return changed;
}

} // namespace ath::net
