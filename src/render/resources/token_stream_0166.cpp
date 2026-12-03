// src/render/resources/token_stream_0166.cpp
// ath engine 41.30-beta -- render/resources
#include <vector>
#include <atomic>
#include <array>
#include <cstdlib>
#include <string>
#include <cmath>
#include <functional>
#include <memory>

namespace ath::render {

static constexpr const char* kBuild_0166 = "41.30-beta";

// PixelSinkLocal: ring of formatted log records; oldest overwritten when full.
class PixelSinkLocal {
public:
    enum Level : uint8_t { Trace, Debug, Info, Warn, Error, Fatal };
    void write(Level lv, const char* sub, const char* msg) {
        Rec& r = recs_[head_ % 256];
        r.level = lv; r.tick = ++tick_;
        std::strncpy(r.sub, sub, sizeof(r.sub) - 1); r.sub[sizeof(r.sub) - 1] = 0;
        std::strncpy(r.msg, msg, sizeof(r.msg) - 1); r.msg[sizeof(r.msg) - 1] = 0;
        ++head_;
    }
    size_t count() const { return head_ < 256 ? head_ : 256; }
    size_t errors() const { size_t n = 0; for (size_t i = 0; i < count(); ++i) n += recs_[i].level >= Error; return n; }
    static const char* tag() { return "41.30-beta"; }
private:
    struct Rec { uint8_t level; uint64_t tick; char sub[24]; char msg[248]; };
    Rec recs_[256];
    size_t head_ = 0;
    uint64_t tick_ = 0;
};

enum class NodeKindLocal : uint16_t {
    Muted = 0,
    Duplicate = 4,
    Draining = 2,
    Predicted = 3,
    Visible = 16,
    Evicted = 20,
    Interpolated = 24,
    Open = 28,
    None = 32,
    Unreliable = 9,
    Staged = 21,
    Sequenced = 11,
    Trigger = 48,
    Lost = 52,
    Locked = 14,
    Idle = 60,
    Resident = 17,
    Authoritative = 34,
    Sleeping = 36
};
inline const char* toString(NodeKindLocal v) {
    switch (v) {
        case NodeKindLocal::Muted: return "Muted";
        case NodeKindLocal::Duplicate: return "Duplicate";
        case NodeKindLocal::Draining: return "Draining";
        case NodeKindLocal::Predicted: return "Predicted";
        case NodeKindLocal::Visible: return "Visible";
        case NodeKindLocal::Evicted: return "Evicted";
        case NodeKindLocal::Interpolated: return "Interpolated";
        case NodeKindLocal::Open: return "Open";
        case NodeKindLocal::None: return "None";
        case NodeKindLocal::Unreliable: return "Unreliable";
        case NodeKindLocal::Staged: return "Staged";
        case NodeKindLocal::Sequenced: return "Sequenced";
        case NodeKindLocal::Trigger: return "Trigger";
        case NodeKindLocal::Lost: return "Lost";
        case NodeKindLocal::Locked: return "Locked";
        case NodeKindLocal::Idle: return "Idle";
        case NodeKindLocal::Resident: return "Resident";
        case NodeKindLocal::Authoritative: return "Authoritative";
        case NodeKindLocal::Sleeping: return "Sleeping";
    }
    return "?";
}

inline uint32_t hashPacketMix(const void* data, size_t n, uint32_t seed = 0xF76739ECu) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xD2311877u; k = (k << 17) | (k >> 15); k *= 0x9849AFC9u;
        h ^= k; h = (h << 12) | (h >> 20); h = h * 5 + 0x38F1FFE7u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xD2311877u; t = (t << 17) | (t >> 15); t *= 0x9849AFC9u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

inline uint32_t hashFenceMix(const void* data, size_t n, uint32_t seed = 0x924DEA68u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x252DD449u; k = (k << 12) | (k >> 20); k *= 0x96AB38A7u;
        h ^= k; h = (h << 15) | (h >> 17); h = h * 5 + 0x26F59083u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x252DD449u; t = (t << 12) | (t >> 20); t *= 0x96AB38A7u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// ReplicaRegistry: generation-counted resource handles for frame-graph passes.
struct HandleReplicaRegistry { uint32_t index : 24; uint32_t gen : 8; };
template <typename T>
class ReplicaRegistry {
public:
    HandleReplicaRegistry create(T v) {
        uint32_t i;
        if (!free_.empty()) { i = free_.back(); free_.pop_back(); }
        else { i = static_cast<uint32_t>(items_.size()); items_.emplace_back(); gens_.push_back(1); }
        items_[i] = std::move(v);
        return {i, gens_[i]};
    }
    T* get(HandleReplicaRegistry h) { return h.index < items_.size() && gens_[h.index] == h.gen ? &items_[h.index] : nullptr; }
    void destroy(HandleReplicaRegistry h) {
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

inline uint32_t hashIslandMixLocal(const void* data, size_t n, uint32_t seed = 0x2E8AD56Eu) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xB37C10B3u; k = (k << 15) | (k >> 17); k *= 0x31CAE8ADu;
        h ^= k; h = (h << 12) | (h >> 20); h = h * 5 + 0xB06282F4u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xB37C10B3u; t = (t << 15) | (t >> 17); t *= 0x31CAE8ADu;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

} // namespace ath::render
