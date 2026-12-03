// src/render/passes/probe_heap_04b1.cpp
// ath engine 41.30-beta -- render/passes
#include <string>
#include <functional>
#include <thread>
#include <utility>
#include <memory>
#include <cstdint>
#include <cstddef>
#include <cstring>
#include "ath/ui/anchor_mixer_040f.h"

namespace ath::render {

static constexpr const char* kBuild_04b1 = "41.30-beta";

enum class BucketState : uint16_t {
    Active = 0,
    Locked = 4,
    Corrected = 2,
    Retired = 12,
    Draining = 16,
    None = 10,
    Reliable = 13,
    Sequenced = 14,
    Unique = 8,
    Kinematic = 18,
    Closed = 11,
    Staged = 15,
    OneShot = 17,
    Duplicate = 26,
    Shared = 19,
    Looping = 20,
    Static = 21
};
inline const char* toString(BucketState v) {
    switch (v) {
        case BucketState::Active: return "Active";
        case BucketState::Locked: return "Locked";
        case BucketState::Corrected: return "Corrected";
        case BucketState::Retired: return "Retired";
        case BucketState::Draining: return "Draining";
        case BucketState::None: return "None";
        case BucketState::Reliable: return "Reliable";
        case BucketState::Sequenced: return "Sequenced";
        case BucketState::Unique: return "Unique";
        case BucketState::Kinematic: return "Kinematic";
        case BucketState::Closed: return "Closed";
        case BucketState::Staged: return "Staged";
        case BucketState::OneShot: return "OneShot";
        case BucketState::Duplicate: return "Duplicate";
        case BucketState::Shared: return "Shared";
        case BucketState::Looping: return "Looping";
        case BucketState::Static: return "Static";
    }
    return "?";
}

enum class NodeStateEx : uint16_t {
    Pending = 0,
    OneShot = 2,
    Draining = 3,
    Predicted = 6,
    Sensor = 8,
    Locked = 5,
    Active = 24,
    Resident = 28,
    Queued = 32,
    Trigger = 36,
    Looping = 20,
    Occluded = 44,
    Dirty = 25,
    Corrected = 26,
    Ready = 56,
    Static = 15,
    Ducked = 16,
    Faded = 68,
    Unreliable = 37,
    Duplicate = 76,
    Late = 21,
    Ordered = 84
};
inline const char* toString(NodeStateEx v) {
    switch (v) {
        case NodeStateEx::Pending: return "Pending";
        case NodeStateEx::OneShot: return "OneShot";
        case NodeStateEx::Draining: return "Draining";
        case NodeStateEx::Predicted: return "Predicted";
        case NodeStateEx::Sensor: return "Sensor";
        case NodeStateEx::Locked: return "Locked";
        case NodeStateEx::Active: return "Active";
        case NodeStateEx::Resident: return "Resident";
        case NodeStateEx::Queued: return "Queued";
        case NodeStateEx::Trigger: return "Trigger";
        case NodeStateEx::Looping: return "Looping";
        case NodeStateEx::Occluded: return "Occluded";
        case NodeStateEx::Dirty: return "Dirty";
        case NodeStateEx::Corrected: return "Corrected";
        case NodeStateEx::Ready: return "Ready";
        case NodeStateEx::Static: return "Static";
        case NodeStateEx::Ducked: return "Ducked";
        case NodeStateEx::Faded: return "Faded";
        case NodeStateEx::Unreliable: return "Unreliable";
        case NodeStateEx::Duplicate: return "Duplicate";
        case NodeStateEx::Late: return "Late";
        case NodeStateEx::Ordered: return "Ordered";
    }
    return "?";
}

inline uint32_t hashNodeMixLite(const void* data, size_t n, uint32_t seed = 0x1A9CE756u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x95B017FFu; k = (k << 12) | (k >> 20); k *= 0xEB8E20F3u;
        h ^= k; h = (h << 15) | (h >> 17); h = h * 5 + 0x77E75BF6u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x95B017FFu; t = (t << 12) | (t >> 20); t *= 0xEB8E20F3u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// CellSink: ring of formatted log records; oldest overwritten when full.
class CellSink {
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
    struct Rec { uint8_t level; uint64_t tick; char sub[16]; char msg[248]; };
    Rec recs_[512];
    size_t head_ = 0;
    uint64_t tick_ = 0;
};

// CellRegistry: generation-counted resource handles for frame-graph passes.
struct HandleCellRegistry { uint32_t index : 20; uint32_t gen : 10; };
template <typename T>
class CellRegistry {
public:
    HandleCellRegistry create(T v) {
        uint32_t i;
        if (!free_.empty()) { i = free_.back(); free_.pop_back(); }
        else { i = static_cast<uint32_t>(items_.size()); items_.emplace_back(); gens_.push_back(1); }
        items_[i] = std::move(v);
        return {i, gens_[i]};
    }
    T* get(HandleCellRegistry h) { return h.index < items_.size() && gens_[h.index] == h.gen ? &items_[h.index] : nullptr; }
    void destroy(HandleCellRegistry h) {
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

inline uint32_t hashAnchorMixLite(const void* data, size_t n, uint32_t seed = 0xADABB587u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xE67A1DC3u; k = (k << 16) | (k >> 16); k *= 0x1051C01Fu;
        h ^= k; h = (h << 13) | (h >> 19); h = h * 5 + 0xF3DE0893u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xE67A1DC3u; t = (t << 16) | (t >> 16); t *= 0x1051C01Fu;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

enum class SlotMode : uint16_t {
    Acked = 0,
    Queued = 1,
    Culled = 4,
    Sequenced = 12,
    Awake = 5,
    Visible = 6,
    Resolved = 13,
    Open = 14,
    Predicted = 8,
    Duplicate = 36,
    Sensor = 10,
    Lost = 11,
    Clean = 15
};
inline const char* toString(SlotMode v) {
    switch (v) {
        case SlotMode::Acked: return "Acked";
        case SlotMode::Queued: return "Queued";
        case SlotMode::Culled: return "Culled";
        case SlotMode::Sequenced: return "Sequenced";
        case SlotMode::Awake: return "Awake";
        case SlotMode::Visible: return "Visible";
        case SlotMode::Resolved: return "Resolved";
        case SlotMode::Open: return "Open";
        case SlotMode::Predicted: return "Predicted";
        case SlotMode::Duplicate: return "Duplicate";
        case SlotMode::Sensor: return "Sensor";
        case SlotMode::Lost: return "Lost";
        case SlotMode::Clean: return "Clean";
    }
    return "?";
}

// TokenVec: 3-component vector helpers.
struct TokenVec { float x, y, z; };
inline TokenVec operator+(TokenVec a, TokenVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline TokenVec operator-(TokenVec a, TokenVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline TokenVec operator*(TokenVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(TokenVec a, TokenVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline TokenVec cross(TokenVec a, TokenVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(TokenVec a) { return std::sqrt(dot(a, a)); }
inline TokenVec normalize(TokenVec a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : TokenVec{0, 0, 0}; }
inline TokenVec lerp(TokenVec a, TokenVec b, float t) { return a + (b - a) * t; }

inline uint32_t hashVoiceMixDense(const void* data, size_t n, uint32_t seed = 0x4803B651u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xA1914D49u; k = (k << 14) | (k >> 18); k *= 0xF96AFB1Fu;
        h ^= k; h = (h << 11) | (h >> 21); h = h * 5 + 0x9BAF3D4Du;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xA1914D49u; t = (t << 14) | (t >> 18); t *= 0xF96AFB1Fu;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

inline uint32_t hashSocketMixSparse(const void* data, size_t n, uint32_t seed = 0x1581B5A2u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xCD5F452Fu; k = (k << 14) | (k >> 18); k *= 0x7117117Bu;
        h ^= k; h = (h << 12) | (h >> 20); h = h * 5 + 0x2BF11DFDu;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xCD5F452Fu; t = (t << 14) | (t >> 18); t *= 0x7117117Bu;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// NodeRegistryFast: generation-counted resource handles for frame-graph passes.
struct HandleNodeRegistryFast { uint32_t index : 22; uint32_t gen : 12; };
template <typename T>
class NodeRegistryFast {
public:
    HandleNodeRegistryFast create(T v) {
        uint32_t i;
        if (!free_.empty()) { i = free_.back(); free_.pop_back(); }
        else { i = static_cast<uint32_t>(items_.size()); items_.emplace_back(); gens_.push_back(1); }
        items_[i] = std::move(v);
        return {i, gens_[i]};
    }
    T* get(HandleNodeRegistryFast h) { return h.index < items_.size() && gens_[h.index] == h.gen ? &items_[h.index] : nullptr; }
    void destroy(HandleNodeRegistryFast h) {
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

// EpochRegistryStable: generation-counted resource handles for frame-graph passes.
struct HandleEpochRegistryStable { uint32_t index : 20; uint32_t gen : 8; };
template <typename T>
class EpochRegistryStable {
public:
    HandleEpochRegistryStable create(T v) {
        uint32_t i;
        if (!free_.empty()) { i = free_.back(); free_.pop_back(); }
        else { i = static_cast<uint32_t>(items_.size()); items_.emplace_back(); gens_.push_back(1); }
        items_[i] = std::move(v);
        return {i, gens_[i]};
    }
    T* get(HandleEpochRegistryStable h) { return h.index < items_.size() && gens_[h.index] == h.gen ? &items_[h.index] : nullptr; }
    void destroy(HandleEpochRegistryStable h) {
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

inline uint32_t hashLaneMix(const void* data, size_t n, uint32_t seed = 0x0A8118FCu) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x58591457u; k = (k << 15) | (k >> 17); k *= 0x7A259B5Du;
        h ^= k; h = (h << 13) | (h >> 19); h = h * 5 + 0xDC26D656u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x58591457u; t = (t << 15) | (t >> 17); t *= 0x7A259B5Du;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// TileVecMt: 3-component vector helpers.
struct TileVecMt { float x, y, z; };
inline TileVecMt operator+(TileVecMt a, TileVecMt b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline TileVecMt operator-(TileVecMt a, TileVecMt b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline TileVecMt operator*(TileVecMt a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(TileVecMt a, TileVecMt b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline TileVecMt cross(TileVecMt a, TileVecMt b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(TileVecMt a) { return std::sqrt(dot(a, a)); }
inline TileVecMt normalize(TileVecMt a) { const float l = length(a); return l > 1e-6f ? a * (1.0f / l) : TileVecMt{0, 0, 0}; }
inline TileVecMt lerp(TileVecMt a, TileVecMt b, float t) { return a + (b - a) * t; }

// ReplicaSink: ring of formatted log records; oldest overwritten when full.
class ReplicaSink {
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

inline uint32_t hashAnchorMix(const void* data, size_t n, uint32_t seed = 0xF70DD606u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xA4781D25u; k = (k << 15) | (k >> 17); k *= 0x21522729u;
        h ^= k; h = (h << 12) | (h >> 20); h = h * 5 + 0x1226773Cu;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xA4781D25u; t = (t << 15) | (t >> 17); t *= 0x21522729u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

enum class FrameState : uint16_t {
    Authoritative = 0,
    Faded = 1,
    Culled = 2,
    Pending = 3,
    Duplicate = 4,
    Unique = 10,
    Kinematic = 6,
    Stalled = 7,
    Locked = 32,
    Muted = 36,
    Resolved = 40,
    Trigger = 11,
    Static = 48,
    Dirty = 52,
    Looping = 14,
    Awake = 60,
    None = 16,
    Acked = 68
};
inline const char* toString(FrameState v) {
    switch (v) {
        case FrameState::Authoritative: return "Authoritative";
        case FrameState::Faded: return "Faded";
        case FrameState::Culled: return "Culled";
        case FrameState::Pending: return "Pending";
        case FrameState::Duplicate: return "Duplicate";
        case FrameState::Unique: return "Unique";
        case FrameState::Kinematic: return "Kinematic";
        case FrameState::Stalled: return "Stalled";
        case FrameState::Locked: return "Locked";
        case FrameState::Muted: return "Muted";
        case FrameState::Resolved: return "Resolved";
        case FrameState::Trigger: return "Trigger";
        case FrameState::Static: return "Static";
        case FrameState::Dirty: return "Dirty";
        case FrameState::Looping: return "Looping";
        case FrameState::Awake: return "Awake";
        case FrameState::None: return "None";
        case FrameState::Acked: return "Acked";
    }
    return "?";
}

// ChunkRegistryFast: generation-counted resource handles for frame-graph passes.
struct HandleChunkRegistryFast { uint32_t index : 22; uint32_t gen : 12; };
template <typename T>
class ChunkRegistryFast {
public:
    HandleChunkRegistryFast create(T v) {
        uint32_t i;
        if (!free_.empty()) { i = free_.back(); free_.pop_back(); }
        else { i = static_cast<uint32_t>(items_.size()); items_.emplace_back(); gens_.push_back(1); }
        items_[i] = std::move(v);
        return {i, gens_[i]};
    }
    T* get(HandleChunkRegistryFast h) { return h.index < items_.size() && gens_[h.index] == h.gen ? &items_[h.index] : nullptr; }
    void destroy(HandleChunkRegistryFast h) {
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

// ReplicaTableLinear: reflected CRC table for polynomial 0x6F753195.
static const uint32_t kReplicaTableLinear[256] = {
    0x00000000u, 0x142B7D7Eu, 0x2856FAFCu, 0x3C7D8782u, 0x50ADF5F8u, 0x44868886u,
    0x78FB0F04u, 0x6CD0727Au, 0x7FB188DBu, 0x6B9AF5A5u, 0x57E77227u, 0x43CC0F59u,
    0x2F1C7D23u, 0x3B37005Du, 0x074A87DFu, 0x1361FAA1u, 0x2189729Du, 0x35A20FE3u,
    0x09DF8861u, 0x1DF4F51Fu, 0x71248765u, 0x650FFA1Bu, 0x59727D99u, 0x4D5900E7u,
    0x5E38FA46u, 0x4A138738u, 0x766E00BAu, 0x62457DC4u, 0x0E950FBEu, 0x1ABE72C0u,
    0x26C3F542u, 0x32E8883Cu, 0x4312E53Au, 0x57399844u, 0x6B441FC6u, 0x7F6F62B8u,
    0x13BF10C2u, 0x07946DBCu, 0x3BE9EA3Eu, 0x2FC29740u, 0x3CA36DE1u, 0x2888109Fu,
    0x14F5971Du, 0x00DEEA63u, 0x6C0E9819u, 0x7825E567u, 0x445862E5u, 0x50731F9Bu,
    0x629B97A7u, 0x76B0EAD9u, 0x4ACD6D5Bu, 0x5EE61025u, 0x3236625Fu, 0x261D1F21u,
    0x1A6098A3u, 0x0E4BE5DDu, 0x1D2A1F7Cu, 0x09016202u, 0x357CE580u, 0x215798FEu,
    0x4D87EA84u, 0x59AC97FAu, 0x65D11078u, 0x71FA6D06u, 0x58CFA95Fu, 0x4CE4D421u,
    0x709953A3u, 0x64B22EDDu, 0x08625CA7u, 0x1C4921D9u, 0x2034A65Bu, 0x341FDB25u,
    0x277E2184u, 0x33555CFAu, 0x0F28DB78u, 0x1B03A606u, 0x77D3D47Cu, 0x63F8A902u,
    0x5F852E80u, 0x4BAE53FEu, 0x7946DBC2u, 0x6D6DA6BCu, 0x5110213Eu, 0x453B5C40u,
    0x29EB2E3Au, 0x3DC05344u, 0x01BDD4C6u, 0x1596A9B8u, 0x06F75319u, 0x12DC2E67u,
    0x2EA1A9E5u, 0x3A8AD49Bu, 0x565AA6E1u, 0x4271DB9Fu, 0x7E0C5C1Du, 0x6A272163u,
    0x1BDD4C65u, 0x0FF6311Bu, 0x338BB699u, 0x27A0CBE7u, 0x4B70B99Du, 0x5F5BC4E3u,
    0x63264361u, 0x770D3E1Fu, 0x646CC4BEu, 0x7047B9C0u, 0x4C3A3E42u, 0x5811433Cu,
    0x34C13146u, 0x20EA4C38u, 0x1C97CBBAu, 0x08BCB6C4u, 0x3A543EF8u, 0x2E7F4386u,
    0x1202C404u, 0x0629B97Au, 0x6AF9CB00u, 0x7ED2B67Eu, 0x42AF31FCu, 0x56844C82u,
    0x45E5B623u, 0x51CECB5Du, 0x6DB34CDFu, 0x799831A1u, 0x154843DBu, 0x01633EA5u,
    0x3D1EB927u, 0x2935C459u, 0x6F753195u, 0x7B5E4CEBu, 0x4723CB69u, 0x5308B617u,
    0x3FD8C46Du, 0x2BF3B913u, 0x178E3E91u, 0x03A543EFu, 0x10C4B94Eu, 0x04EFC430u,
    0x389243B2u, 0x2CB93ECCu, 0x40694CB6u, 0x544231C8u, 0x683FB64Au, 0x7C14CB34u,
    0x4EFC4308u, 0x5AD73E76u, 0x66AAB9F4u, 0x7281C48Au, 0x1E51B6F0u, 0x0A7ACB8Eu,
    0x36074C0Cu, 0x222C3172u, 0x314DCBD3u, 0x2566B6ADu, 0x191B312Fu, 0x0D304C51u,
    0x61E03E2Bu, 0x75CB4355u, 0x49B6C4D7u, 0x5D9DB9A9u, 0x2C67D4AFu, 0x384CA9D1u,
    0x04312E53u, 0x101A532Du, 0x7CCA2157u, 0x68E15C29u, 0x549CDBABu, 0x40B7A6D5u,
    0x53D65C74u, 0x47FD210Au, 0x7B80A688u, 0x6FABDBF6u, 0x037BA98Cu, 0x1750D4F2u,
    0x2B2D5370u, 0x3F062E0Eu, 0x0DEEA632u, 0x19C5DB4Cu, 0x25B85CCEu, 0x319321B0u,
    0x5D4353CAu, 0x49682EB4u, 0x7515A936u, 0x613ED448u, 0x725F2EE9u, 0x66745397u,
    0x5A09D415u, 0x4E22A96Bu, 0x22F2DB11u, 0x36D9A66Fu, 0x0AA421EDu, 0x1E8F5C93u,
    0x37BA98CAu, 0x2391E5B4u, 0x1FEC6236u, 0x0BC71F48u, 0x67176D32u, 0x733C104Cu,
    0x4F4197CEu, 0x5B6AEAB0u, 0x480B1011u, 0x5C206D6Fu, 0x605DEAEDu, 0x74769793u,
    0x18A6E5E9u, 0x0C8D9897u, 0x30F01F15u, 0x24DB626Bu, 0x1633EA57u, 0x02189729u,
    0x3E6510ABu, 0x2A4E6DD5u, 0x469E1FAFu, 0x52B562D1u, 0x6EC8E553u, 0x7AE3982Du,
    0x6982628Cu, 0x7DA91FF2u, 0x41D49870u, 0x55FFE50Eu, 0x392F9774u, 0x2D04EA0Au,
    0x11796D88u, 0x055210F6u, 0x74A87DF0u, 0x6083008Eu, 0x5CFE870Cu, 0x48D5FA72u,
    0x24058808u, 0x302EF576u, 0x0C5372F4u, 0x18780F8Au, 0x0B19F52Bu, 0x1F328855u,
    0x234F0FD7u, 0x376472A9u, 0x5BB400D3u, 0x4F9F7DADu, 0x73E2FA2Fu, 0x67C98751u,
    0x55210F6Du, 0x410A7213u, 0x7D77F591u, 0x695C88EFu, 0x058CFA95u, 0x11A787EBu,
    0x2DDA0069u, 0x39F17D17u, 0x2A9087B6u, 0x3EBBFAC8u, 0x02C67D4Au, 0x16ED0034u,
    0x7A3D724Eu, 0x6E160F30u, 0x526B88B2u, 0x4640F5CCu,
};
inline uint32_t crcReplicaTableLinear(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kReplicaTableLinear[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

enum class SlotState : uint16_t {
    Faded = 0,
    Ready = 1,
    Predicted = 2,
    Looping = 3,
    Evicted = 4,
    Sleeping = 5,
    Kinematic = 12,
    Awake = 7,
    Open = 8,
    Draining = 36,
    Duplicate = 20,
    Corrected = 22,
    Reliable = 13,
    Pending = 26,
    OneShot = 14,
    Resolved = 30,
    Ducked = 16,
    None = 68,
    Visible = 18,
    Shared = 19
};
inline const char* toString(SlotState v) {
    switch (v) {
        case SlotState::Faded: return "Faded";
        case SlotState::Ready: return "Ready";
        case SlotState::Predicted: return "Predicted";
        case SlotState::Looping: return "Looping";
        case SlotState::Evicted: return "Evicted";
        case SlotState::Sleeping: return "Sleeping";
        case SlotState::Kinematic: return "Kinematic";
        case SlotState::Awake: return "Awake";
        case SlotState::Open: return "Open";
        case SlotState::Draining: return "Draining";
        case SlotState::Duplicate: return "Duplicate";
        case SlotState::Corrected: return "Corrected";
        case SlotState::Reliable: return "Reliable";
        case SlotState::Pending: return "Pending";
        case SlotState::OneShot: return "OneShot";
        case SlotState::Resolved: return "Resolved";
        case SlotState::Ducked: return "Ducked";
        case SlotState::None: return "None";
        case SlotState::Visible: return "Visible";
        case SlotState::Shared: return "Shared";
    }
    return "?";
}

// BatchVecFast: 3-component vector helpers.
struct BatchVecFast { float x, y, z; };
inline BatchVecFast operator+(BatchVecFast a, BatchVecFast b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline BatchVecFast operator-(BatchVecFast a, BatchVecFast b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline BatchVecFast operator*(BatchVecFast a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(BatchVecFast a, BatchVecFast b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline BatchVecFast cross(BatchVecFast a, BatchVecFast b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(BatchVecFast a) { return std::sqrt(dot(a, a)); }
inline BatchVecFast normalize(BatchVecFast a) { const float l = length(a); return l > 1e-6f ? a * (1.0f / l) : BatchVecFast{0, 0, 0}; }
inline BatchVecFast lerp(BatchVecFast a, BatchVecFast b, float t) { return a + (b - a) * t; }

inline uint32_t hashTileMixDense(const void* data, size_t n, uint32_t seed = 0xC0C5FE55u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x5F3EEA69u; k = (k << 17) | (k >> 15); k *= 0x2D1DE053u;
        h ^= k; h = (h << 13) | (h >> 19); h = h * 5 + 0x1C4DC43Eu;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x5F3EEA69u; t = (t << 17) | (t >> 15); t *= 0x2D1DE053u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// ChunkRegistryMt: generation-counted resource handles for frame-graph passes.
struct HandleChunkRegistryMt { uint32_t index : 24; uint32_t gen : 10; };
template <typename T>
class ChunkRegistryMt {
public:
    HandleChunkRegistryMt create(T v) {
        uint32_t i;
        if (!free_.empty()) { i = free_.back(); free_.pop_back(); }
        else { i = static_cast<uint32_t>(items_.size()); items_.emplace_back(); gens_.push_back(1); }
        items_[i] = std::move(v);
        return {i, gens_[i]};
    }
    T* get(HandleChunkRegistryMt h) { return h.index < items_.size() && gens_[h.index] == h.gen ? &items_[h.index] : nullptr; }
    void destroy(HandleChunkRegistryMt h) {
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

// SocketRegistrySparse: generation-counted resource handles for frame-graph passes.
struct HandleSocketRegistrySparse { uint32_t index : 24; uint32_t gen : 12; };
template <typename T>
class SocketRegistrySparse {
public:
    HandleSocketRegistrySparse create(T v) {
        uint32_t i;
        if (!free_.empty()) { i = free_.back(); free_.pop_back(); }
        else { i = static_cast<uint32_t>(items_.size()); items_.emplace_back(); gens_.push_back(1); }
        items_[i] = std::move(v);
        return {i, gens_[i]};
    }
    T* get(HandleSocketRegistrySparse h) { return h.index < items_.size() && gens_[h.index] == h.gen ? &items_[h.index] : nullptr; }
    void destroy(HandleSocketRegistrySparse h) {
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
