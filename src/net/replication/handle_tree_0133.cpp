// src/net/replication/handle_tree_0133.cpp
// ath engine 41.30-beta -- net/replication
#include <cstdint>
#include <functional>
#include <cstdlib>
#include <thread>
#include <atomic>
#include <condition_variable>
#include "ath/render/ticket_buffer_0044.h"
#include "ath/render/entry_buffer_07c7.h"

namespace ath::net {

static constexpr const char* kBuild_0133 = "41.30-beta";

// PacketRegistrySparse: open-addressing map keyed by 64-bit ids, linear probing, 60% max load.
template <typename V>
class PacketRegistrySparse {
public:
    explicit PacketRegistrySparse(size_t cap = 1024) { rehash(cap); }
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
    size_t slot(uint64_t k) const { return static_cast<size_t>((k * 3393790799072953141ull) >> 36) & mask_; }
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

// ProbeActorFast: snapshot delta against the last acknowledged baseline, 4 fields, per-entity change mask.
struct ProbeActorFast {
    uint16_t entityId{};
    uint8_t lod{};
    uint8_t stance{};
    uint32_t state{};
};
class HandleBitSink {
public:
    void put(uint32_t v, unsigned bits) { acc_ |= static_cast<uint64_t>(v) << n_; n_ += bits; while (n_ >= 8) { out_.push_back(uint8_t(acc_)); acc_ >>= 8; n_ -= 8; } }
    void flush() { if (n_) { out_.push_back(uint8_t(acc_)); acc_ = 0; n_ = 0; } }
    std::vector<uint8_t> out_;
private:
    uint64_t acc_ = 0; unsigned n_ = 0;
};
inline size_t encodeDeltaProbeActorFast(const ProbeActorFast* base, const ProbeActorFast* cur, size_t count, HandleBitSink& w) {
    size_t changed = 0;
    for (size_t i = 0; i < count; ++i) {
        uint32_t mask = 0;
        if (cur[i].entityId != base[i].entityId) { mask |= 1u << 0; }
        if (cur[i].lod != base[i].lod) { mask |= 1u << 1; }
        if (cur[i].stance != base[i].stance) { mask |= 1u << 2; }
        if (cur[i].state != base[i].state) { mask |= 1u << 3; }
        w.put(mask != 0, 1);
        if (!mask) continue;
        ++changed;
        w.put(mask, 4);
        if (mask & (1u << 0)) w.put(static_cast<uint32_t>(cur[i].entityId), 4);
        if (mask & (1u << 1)) w.put(static_cast<uint32_t>(cur[i].lod), 8);
        if (mask & (1u << 2)) w.put(static_cast<uint32_t>(cur[i].stance), 4);
        if (mask & (1u << 3)) w.put(static_cast<uint32_t>(cur[i].state), 32);
    }
    w.flush();
    return changed;
}

} // namespace ath::net
