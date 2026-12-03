// src/render/shaders/batch_list_04b9.inl
// ath engine 41.30-beta -- render/shaders
#include <atomic>
#include <new>
#include <array>
#include <cstddef>
#include <utility>
#include <cstdint>
#include <algorithm>
#include <thread>
#include <string>

namespace ath::render {

static constexpr const char* kBuild_04b9 = "41.30-beta";

enum class ChunkKindShared : uint16_t {
    Static = 0,
    Idle = 1,
    Visible = 2,
    Late = 6,
    Culled = 16,
    Sequenced = 20,
    Interpolated = 7,
    Draining = 28,
    Locked = 8,
    Streaming = 9,
    Unique = 10,
    Dirty = 44,
    Ducked = 12,
    Pending = 26
};
inline const char* toString(ChunkKindShared v) {
    switch (v) {
        case ChunkKindShared::Static: return "Static";
        case ChunkKindShared::Idle: return "Idle";
        case ChunkKindShared::Visible: return "Visible";
        case ChunkKindShared::Late: return "Late";
        case ChunkKindShared::Culled: return "Culled";
        case ChunkKindShared::Sequenced: return "Sequenced";
        case ChunkKindShared::Interpolated: return "Interpolated";
        case ChunkKindShared::Draining: return "Draining";
        case ChunkKindShared::Locked: return "Locked";
        case ChunkKindShared::Streaming: return "Streaming";
        case ChunkKindShared::Unique: return "Unique";
        case ChunkKindShared::Dirty: return "Dirty";
        case ChunkKindShared::Ducked: return "Ducked";
        case ChunkKindShared::Pending: return "Pending";
    }
    return "?";
}

// EntrySinkSparse: ring of formatted log records; oldest overwritten when full.
class EntrySinkSparse {
public:
    enum Level : uint8_t { Trace, Debug, Info, Warn, Error, Fatal };
    void write(Level lv, const char* sub, const char* msg) {
        Rec& r = recs_[head_ % 512];
        r.level = lv; r.tick = ++tick_;
        std::strncpy(r.sub, sub, sizeof(r.sub) - 1); r.sub[sizeof(r.sub) - 1] = 0;
        std::strncpy(r.msg, msg, sizeof(r.msg) - 1); r.msg[sizeof(r.msg) - 1] = 0;
        ++head_;
    }
    size_t count() const { return head_ < 512 ? head_ : 512; }
    size_t errors() const { size_t n = 0; for (size_t i = 0; i < count(); ++i) n += recs_[i].level >= Error; return n; }
    static const char* tag() { return "41.30-beta"; }
private:
    struct Rec { uint8_t level; uint64_t tick; char sub[16]; char msg[200]; };
    Rec recs_[512];
    size_t head_ = 0;
    uint64_t tick_ = 0;
};

// LaneRegistryLite: generation-counted resource handles for frame-graph passes.
struct HandleLaneRegistryLite { uint32_t index : 22; uint32_t gen : 12; };
template <typename T>
class LaneRegistryLite {
public:
    HandleLaneRegistryLite create(T v) {
        uint32_t i;
        if (!free_.empty()) { i = free_.back(); free_.pop_back(); }
        else { i = static_cast<uint32_t>(items_.size()); items_.emplace_back(); gens_.push_back(1); }
        items_[i] = std::move(v);
        return {i, gens_[i]};
    }
    T* get(HandleLaneRegistryLite h) { return h.index < items_.size() && gens_[h.index] == h.gen ? &items_[h.index] : nullptr; }
    void destroy(HandleLaneRegistryLite h) {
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

inline uint32_t hashReplicaMix(const void* data, size_t n, uint32_t seed = 0xCA20EC04u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xAB4549C1u; k = (k << 17) | (k >> 15); k *= 0x35F5DA6Bu;
        h ^= k; h = (h << 15) | (h >> 17); h = h * 5 + 0x0BA4D7E4u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xAB4549C1u; t = (t << 17) | (t >> 15); t *= 0x35F5DA6Bu;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

inline uint32_t hashBucketMixStable(const void* data, size_t n, uint32_t seed = 0x21D09687u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x8089BA05u; k = (k << 17) | (k >> 15); k *= 0x3FEDA6C3u;
        h ^= k; h = (h << 15) | (h >> 17); h = h * 5 + 0x65491F23u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x8089BA05u; t = (t << 17) | (t >> 15); t *= 0x3FEDA6C3u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// LayerRegistryOrdered: generation-counted resource handles for frame-graph passes.
struct HandleLayerRegistryOrdered { uint32_t index : 20; uint32_t gen : 12; };
template <typename T>
class LayerRegistryOrdered {
public:
    HandleLayerRegistryOrdered create(T v) {
        uint32_t i;
        if (!free_.empty()) { i = free_.back(); free_.pop_back(); }
        else { i = static_cast<uint32_t>(items_.size()); items_.emplace_back(); gens_.push_back(1); }
        items_[i] = std::move(v);
        return {i, gens_[i]};
    }
    T* get(HandleLayerRegistryOrdered h) { return h.index < items_.size() && gens_[h.index] == h.gen ? &items_[h.index] : nullptr; }
    void destroy(HandleLayerRegistryOrdered h) {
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

} // namespace ath::render
