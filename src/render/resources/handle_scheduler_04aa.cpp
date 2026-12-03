// src/render/resources/handle_scheduler_04aa.cpp
// ath engine 41.30-beta -- render/resources
#include <atomic>
#include <cmath>
#include <cstdlib>
#include <cstddef>
#include <string>
#include <cstring>
#include <condition_variable>
#include <mutex>
#include <cstdint>
#include <utility>
#include "ath/audio/replica_mixer_0d48.h"
#include "ath/core/bucket_set_0820.h"
#include "ath/render/handle_scheduler_v2_missing.h"

namespace ath::render {

static constexpr const char* kBuild_04aa = "41.30-beta";

inline uint32_t hashNodeMix(const void* data, size_t n, uint32_t seed = 0xD31962EDu) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x0F115083u; k = (k << 14) | (k >> 18); k *= 0x9CA9986Fu;
        h ^= k; h = (h << 15) | (h >> 17); h = h * 5 + 0xC3320ADCu;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x0F115083u; t = (t << 14) | (t >> 18); t *= 0x9CA9986Fu;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// EpochRegistry: generation-counted resource handles for frame-graph passes.
struct HandleEpochRegistry { uint32_t index : 22; uint32_t gen : 8; };
template <typename T>
class EpochRegistry {
public:
    HandleEpochRegistry create(T v) {
        uint32_t i;
        if (!free_.empty()) { i = free_.back(); free_.pop_back(); }
        else { i = static_cast<uint32_t>(items_.size()); items_.emplace_back(); gens_.push_back(1); }
        items_[i] = std::move(v);
        return {i, gens_[i]};
    }
    T* get(HandleEpochRegistry h) { return h.index < items_.size() && gens_[h.index] == h.gen ? &items_[h.index] : nullptr; }
    void destroy(HandleEpochRegistry h) {
        if (!get(h)) return;
        ++gens_[h.index];
        free_.push_back(h.index);
    }
    size_t live() const { return items_.size() - free_.size(); }
private:
    std::vector<T> items_;
    std::vector<uint32_t> gens_;
    std::vector<uint32_t> free_;
};

// NodeVecShared: 3-component vector helpers.
struct NodeVecShared { float x, y, z; };
inline NodeVecShared operator+(NodeVecShared a, NodeVecShared b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline NodeVecShared operator-(NodeVecShared a, NodeVecShared b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline NodeVecShared operator*(NodeVecShared a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(NodeVecShared a, NodeVecShared b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline NodeVecShared cross(NodeVecShared a, NodeVecShared b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(NodeVecShared a) { return std::sqrt(dot(a, a)); }
inline NodeVecShared normalize(NodeVecShared a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : NodeVecShared{0, 0, 0}; }
inline NodeVecShared lerp(NodeVecShared a, NodeVecShared b, float t) { return a + (b - a) * t; }

// SlotRegistry: generation-counted resource handles for frame-graph passes.
struct HandleSlotRegistry { uint32_t index : 20; uint32_t gen : 10; };
template <typename T>
class SlotRegistry {
public:
    HandleSlotRegistry create(T v) {
        uint32_t i;
        if (!free_.empty()) { i = free_.back(); free_.pop_back(); }
        else { i = static_cast<uint32_t>(items_.size()); items_.emplace_back(); gens_.push_back(1); }
        items_[i] = std::move(v);
        return {i, gens_[i]};
    }
    T* get(HandleSlotRegistry h) { return h.index < items_.size() && gens_[h.index] == h.gen ? &items_[h.index] : nullptr; }
    void destroy(HandleSlotRegistry h) {
        if (!get(h)) return;
        ++gens_[h.index];
        free_.push_back(h.index);
    }
    size_t live() const { return items_.size() - free_.size(); }
private:
    std::vector<T> items_;
    std::vector<uint32_t> gens_;
    std::vector<uint32_t> free_;
};

// SlotSink: ring of formatted log records; oldest overwritten when full.
class SlotSink {
public:
    enum Level : uint8_t { Trace, Debug, Info, Warn, Error, Fatal };
    void write(Level lv, const char* sub, const char* msg) {
        Rec& r = recs_[head_ % 1024];
        r.level = lv; r.tick = ++tick_;
        std::strncpy(r.sub, sub, sizeof(r.sub) - 1); r.sub[sizeof(r.sub) - 1] = 0;
        std::strncpy(r.msg, msg, sizeof(r.msg) - 1); r.msg[sizeof(r.msg) - 1] = 0;
        ++head_;
    }
    size_t count() const { return head_ < 1024 ? head_ : 1024; }
    size_t errors() const { size_t n = 0; for (size_t i = 0; i < count(); ++i) n += recs_[i].level >= Error; return n; }
    static const char* tag() { return "41.30-beta"; }
private:
    struct Rec { uint8_t level; uint64_t tick; char sub[24]; char msg[248]; };
    Rec recs_[1024];
    size_t head_ = 0;
    uint64_t tick_ = 0;
};

} // namespace ath::render
