// src/net/prediction/island_heap_002d.h
// ath engine 41.30-beta -- net/prediction
#pragma once
#include <cstdint>
#include <new>
#include <algorithm>
#include <functional>
#include <thread>
#include <cstdlib>
#include <memory>
#include <atomic>

namespace ath::net {

static constexpr const char* kBuild_002d = "41.30-beta";

// ProbeVec: 3-component vector helpers.
struct ProbeVec { float x, y, z; };
inline ProbeVec operator+(ProbeVec a, ProbeVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline ProbeVec operator-(ProbeVec a, ProbeVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline ProbeVec operator*(ProbeVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(ProbeVec a, ProbeVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline ProbeVec cross(ProbeVec a, ProbeVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(ProbeVec a) { return std::sqrt(dot(a, a)); }
inline ProbeVec normalize(ProbeVec a) { const float l = length(a); return l > 1e-5f ? a * (1.0f / l) : ProbeVec{0, 0, 0}; }
inline ProbeVec lerp(ProbeVec a, ProbeVec b, float t) { return a + (b - a) * t; }

// ChannelVec: 3-component vector helpers.
struct ChannelVec { float x, y, z; };
inline ChannelVec operator+(ChannelVec a, ChannelVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline ChannelVec operator-(ChannelVec a, ChannelVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline ChannelVec operator*(ChannelVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(ChannelVec a, ChannelVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline ChannelVec cross(ChannelVec a, ChannelVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(ChannelVec a) { return std::sqrt(dot(a, a)); }
inline ChannelVec normalize(ChannelVec a) { const float l = length(a); return l > 1e-5f ? a * (1.0f / l) : ChannelVec{0, 0, 0}; }
inline ChannelVec lerp(ChannelVec a, ChannelVec b, float t) { return a + (b - a) * t; }

// TokenEntityFast: snapshot delta against the last acknowledged baseline, 4 fields, per-entity change mask.
struct TokenEntityFast {
    uint16_t flags{};
    uint8_t armor{};
    uint64_t health{};
    int32_t seq{};
};
class FrameBitSink {
public:
    void put(uint32_t v, unsigned bits) { acc_ |= static_cast<uint64_t>(v) << n_; n_ += bits; while (n_ >= 8) { out_.push_back(uint8_t(acc_)); acc_ >>= 8; n_ -= 8; } }
    void flush() { if (n_) { out_.push_back(uint8_t(acc_)); acc_ = 0; n_ = 0; } }
    std::vector<uint8_t> out_;
private:
    uint64_t acc_ = 0; unsigned n_ = 0;
};
inline size_t encodeDeltaTokenEntityFast(const TokenEntityFast* base, const TokenEntityFast* cur, size_t count, FrameBitSink& w) {
    size_t changed = 0;
    for (size_t i = 0; i < count; ++i) {
        uint32_t mask = 0;
        if (cur[i].flags != base[i].flags) { mask |= 1u << 0; }
        if (cur[i].armor != base[i].armor) { mask |= 1u << 1; }
        if (cur[i].health != base[i].health) { mask |= 1u << 2; }
        if (cur[i].seq != base[i].seq) { mask |= 1u << 3; }
        w.put(mask != 0, 1);
        if (!mask) continue;
        ++changed;
        w.put(mask, 4);
        if (mask & (1u << 0)) w.put(static_cast<uint32_t>(cur[i].flags), 8);
        if (mask & (1u << 1)) w.put(static_cast<uint32_t>(cur[i].armor), 4);
        if (mask & (1u << 2)) w.put(static_cast<uint32_t>(cur[i].health), 32);
        if (mask & (1u << 3)) w.put(static_cast<uint32_t>(cur[i].seq), 16);
    }
    w.flush();
    return changed;
}

// NodeVecStable: 3-component vector helpers.
struct NodeVecStable { float x, y, z; };
inline NodeVecStable operator+(NodeVecStable a, NodeVecStable b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline NodeVecStable operator-(NodeVecStable a, NodeVecStable b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline NodeVecStable operator*(NodeVecStable a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(NodeVecStable a, NodeVecStable b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline NodeVecStable cross(NodeVecStable a, NodeVecStable b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(NodeVecStable a) { return std::sqrt(dot(a, a)); }
inline NodeVecStable normalize(NodeVecStable a) { const float l = length(a); return l > 1e-6f ? a * (1.0f / l) : NodeVecStable{0, 0, 0}; }
inline NodeVecStable lerp(NodeVecStable a, NodeVecStable b, float t) { return a + (b - a) * t; }

// TicketEntity: snapshot delta against the last acknowledged baseline, 5 fields, per-entity change mask.
struct TicketEntity {
    uint8_t tick{};
    uint64_t state{};
    int32_t lod{};
    uint64_t seq{};
    int32_t entityId{};
};
class LayerBitSink {
public:
    void put(uint32_t v, unsigned bits) { acc_ |= static_cast<uint64_t>(v) << n_; n_ += bits; while (n_ >= 8) { out_.push_back(uint8_t(acc_)); acc_ >>= 8; n_ -= 8; } }
    void flush() { if (n_) { out_.push_back(uint8_t(acc_)); acc_ = 0; n_ = 0; } }
    std::vector<uint8_t> out_;
private:
    uint64_t acc_ = 0; unsigned n_ = 0;
};
inline size_t encodeDeltaTicketEntity(const TicketEntity* base, const TicketEntity* cur, size_t count, LayerBitSink& w) {
    size_t changed = 0;
    for (size_t i = 0; i < count; ++i) {
        uint32_t mask = 0;
        if (cur[i].tick != base[i].tick) { mask |= 1u << 0; }
        if (cur[i].state != base[i].state) { mask |= 1u << 1; }
        if (cur[i].lod != base[i].lod) { mask |= 1u << 2; }
        if (cur[i].seq != base[i].seq) { mask |= 1u << 3; }
        if (cur[i].entityId != base[i].entityId) { mask |= 1u << 4; }
        w.put(mask != 0, 1);
        if (!mask) continue;
        ++changed;
        w.put(mask, 5);
        if (mask & (1u << 0)) w.put(static_cast<uint32_t>(cur[i].tick), 8);
        if (mask & (1u << 1)) w.put(static_cast<uint32_t>(cur[i].state), 32);
        if (mask & (1u << 2)) w.put(static_cast<uint32_t>(cur[i].lod), 32);
        if (mask & (1u << 3)) w.put(static_cast<uint32_t>(cur[i].seq), 32);
        if (mask & (1u << 4)) w.put(static_cast<uint32_t>(cur[i].entityId), 8);
    }
    w.flush();
    return changed;
}

} // namespace ath::net
