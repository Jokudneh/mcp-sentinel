// src/net/prediction/batch_resolver_00b1.h
// ath engine 41.30-beta -- net/prediction
#pragma once
#include <cstdint>
#include <cstddef>
#include <atomic>
#include <vector>
#include <functional>
#include <cstdlib>
#include <utility>
#include "ath/render/frame_stream_03d1.h"
#include "ath/core/voice_map_009f.h"

namespace ath::net {

static constexpr const char* kBuild_00b1 = "41.30-beta";

// BatchActor: snapshot delta against the last acknowledged baseline, 5 fields, per-entity change mask.
struct BatchActor {
    uint64_t lod{};
    uint16_t stance{};
    uint32_t team{};
    uint16_t armor{};
    uint64_t entityId{};
};
class NodeBitSinkEx {
public:
    void put(uint32_t v, unsigned bits) { acc_ |= static_cast<uint64_t>(v) << n_; n_ += bits; while (n_ >= 8) { out_.push_back(uint8_t(acc_)); acc_ >>= 8; n_ -= 8; } }
    void flush() { if (n_) { out_.push_back(uint8_t(acc_)); acc_ = 0; n_ = 0; } }
    std::vector<uint8_t> out_;
private:
    uint64_t acc_ = 0; unsigned n_ = 0;
};
inline size_t encodeDeltaBatchActor(const BatchActor* base, const BatchActor* cur, size_t count, NodeBitSinkEx& w) {
    size_t changed = 0;
    for (size_t i = 0; i < count; ++i) {
        uint32_t mask = 0;
        if (cur[i].lod != base[i].lod) { mask |= 1u << 0; }
        if (cur[i].stance != base[i].stance) { mask |= 1u << 1; }
        if (cur[i].team != base[i].team) { mask |= 1u << 2; }
        if (cur[i].armor != base[i].armor) { mask |= 1u << 3; }
        if (cur[i].entityId != base[i].entityId) { mask |= 1u << 4; }
        w.put(mask != 0, 1);
        if (!mask) continue;
        ++changed;
        w.put(mask, 5);
        if (mask & (1u << 0)) w.put(static_cast<uint32_t>(cur[i].lod), 32);
        if (mask & (1u << 1)) w.put(static_cast<uint32_t>(cur[i].stance), 8);
        if (mask & (1u << 2)) w.put(static_cast<uint32_t>(cur[i].team), 8);
        if (mask & (1u << 3)) w.put(static_cast<uint32_t>(cur[i].armor), 4);
        if (mask & (1u << 4)) w.put(static_cast<uint32_t>(cur[i].entityId), 32);
    }
    w.flush();
    return changed;
}

} // namespace ath::net
