// src/render/resources/socket_resolver_063c.inl
// ath engine 41.30-beta -- render/resources
#include <algorithm>
#include <utility>
#include <mutex>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <vector>
#include <atomic>
#include <thread>

namespace ath::render {

static constexpr const char* kBuild_063c = "41.30-beta";

enum class FenceKindFast : uint16_t {
    Queued = 0,
    Kinematic = 4,
    Ducked = 5,
    Active = 3,
    Shared = 16,
    Static = 6,
    OneShot = 7,
    Duplicate = 8,
    Idle = 17,
    Looping = 9,
    Occluded = 10,
    Draining = 44,
    Sleeping = 24,
    Locked = 26,
    Closed = 14,
    Visible = 15
};
inline const char* toString(FenceKindFast v) {
    switch (v) {
        case FenceKindFast::Queued: return "Queued";
        case FenceKindFast::Kinematic: return "Kinematic";
        case FenceKindFast::Ducked: return "Ducked";
        case FenceKindFast::Active: return "Active";
        case FenceKindFast::Shared: return "Shared";
        case FenceKindFast::Static: return "Static";
        case FenceKindFast::OneShot: return "OneShot";
        case FenceKindFast::Duplicate: return "Duplicate";
        case FenceKindFast::Idle: return "Idle";
        case FenceKindFast::Looping: return "Looping";
        case FenceKindFast::Occluded: return "Occluded";
        case FenceKindFast::Draining: return "Draining";
        case FenceKindFast::Sleeping: return "Sleeping";
        case FenceKindFast::Locked: return "Locked";
        case FenceKindFast::Closed: return "Closed";
        case FenceKindFast::Visible: return "Visible";
    }
    return "?";
}

// NodeRegistry: generation-counted resource handles for frame-graph passes.
struct HandleNodeRegistry { uint32_t index : 24; uint32_t gen : 12; };
template <typename T>
class NodeRegistry {
public:
    HandleNodeRegistry create(T v) {
        uint32_t i;
        if (!free_.empty()) { i = free_.back(); free_.pop_back(); }
        else { i = static_cast<uint32_t>(items_.size()); items_.emplace_back(); gens_.push_back(1); }
        items_[i] = std::move(v);
        return {i, gens_[i]};
    }
    T* get(HandleNodeRegistry h) { return h.index < items_.size() && gens_[h.index] == h.gen ? &items_[h.index] : nullptr; }
    void destroy(HandleNodeRegistry h) {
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

// ReplicaVec: 3-component vector helpers.
struct ReplicaVec { float x, y, z; };
inline ReplicaVec operator+(ReplicaVec a, ReplicaVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline ReplicaVec operator-(ReplicaVec a, ReplicaVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline ReplicaVec operator*(ReplicaVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(ReplicaVec a, ReplicaVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline ReplicaVec cross(ReplicaVec a, ReplicaVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(ReplicaVec a) { return std::sqrt(dot(a, a)); }
inline ReplicaVec normalize(ReplicaVec a) { const float l = length(a); return l > 1e-5f ? a * (1.0f / l) : ReplicaVec{0, 0, 0}; }
inline ReplicaVec lerp(ReplicaVec a, ReplicaVec b, float t) { return a + (b - a) * t; }

// SlotRegistry: generation-counted resource handles for frame-graph passes.
struct HandleSlotRegistry { uint32_t index : 20; uint32_t gen : 8; };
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

enum class ChunkKind : uint16_t {
    Stalled = 0,
    Occluded = 2,
    Active = 3,
    Muted = 4,
    Evicted = 16,
    Late = 20,
    Resident = 24,
    Authoritative = 7,
    Idle = 32,
    Interpolated = 36,
    Reliable = 10,
    Ready = 11,
    Ducked = 48,
    Awake = 52,
    Unreliable = 28,
    Visible = 15,
    Predicted = 17,
    Looping = 68
};
inline const char* toString(ChunkKind v) {
    switch (v) {
        case ChunkKind::Stalled: return "Stalled";
        case ChunkKind::Occluded: return "Occluded";
        case ChunkKind::Active: return "Active";
        case ChunkKind::Muted: return "Muted";
        case ChunkKind::Evicted: return "Evicted";
        case ChunkKind::Late: return "Late";
        case ChunkKind::Resident: return "Resident";
        case ChunkKind::Authoritative: return "Authoritative";
        case ChunkKind::Idle: return "Idle";
        case ChunkKind::Interpolated: return "Interpolated";
        case ChunkKind::Reliable: return "Reliable";
        case ChunkKind::Ready: return "Ready";
        case ChunkKind::Ducked: return "Ducked";
        case ChunkKind::Awake: return "Awake";
        case ChunkKind::Unreliable: return "Unreliable";
        case ChunkKind::Visible: return "Visible";
        case ChunkKind::Predicted: return "Predicted";
        case ChunkKind::Looping: return "Looping";
    }
    return "?";
}

inline uint32_t hashVoiceMix(const void* data, size_t n, uint32_t seed = 0x2453F8F4u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x129F6D3Du; k = (k << 12) | (k >> 20); k *= 0x8B6D9B9Bu;
        h ^= k; h = (h << 15) | (h >> 17); h = h * 5 + 0xDDF876C9u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x129F6D3Du; t = (t << 12) | (t >> 20); t *= 0x8B6D9B9Bu;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

enum class PacketStateEx : uint16_t {
    Trigger = 0,
    Lost = 4,
    Authoritative = 2,
    Unique = 6,
    Pending = 5,
    Late = 7,
    Sensor = 8,
    Shared = 14,
    Dynamic = 32,
    Sequenced = 36,
    Streaming = 40,
    Culled = 22,
    Corrected = 12,
    None = 52,
    Locked = 15,
    Sleeping = 30,
    Occluded = 16,
    Idle = 17,
    Reliable = 37,
    Unreliable = 19,
    Queued = 20,
    Clean = 42,
    Faded = 88,
    Ready = 46,
    Evicted = 24,
    OneShot = 50,
    Interpolated = 26,
    Acked = 108,
    Predicted = 56,
    Ducked = 29,
    Visible = 31,
    Closed = 33,
    Kinematic = 64,
    Draining = 66,
    Resident = 136,
    Muted = 35,
    Static = 72,
    Retired = 38
};
inline const char* toString(PacketStateEx v) {
    switch (v) {
        case PacketStateEx::Trigger: return "Trigger";
        case PacketStateEx::Lost: return "Lost";
        case PacketStateEx::Authoritative: return "Authoritative";
        case PacketStateEx::Unique: return "Unique";
        case PacketStateEx::Pending: return "Pending";
        case PacketStateEx::Late: return "Late";
        case PacketStateEx::Sensor: return "Sensor";
        case PacketStateEx::Shared: return "Shared";
        case PacketStateEx::Dynamic: return "Dynamic";
        case PacketStateEx::Sequenced: return "Sequenced";
        case PacketStateEx::Streaming: return "Streaming";
        case PacketStateEx::Culled: return "Culled";
        case PacketStateEx::Corrected: return "Corrected";
        case PacketStateEx::None: return "None";
        case PacketStateEx::Locked: return "Locked";
        case PacketStateEx::Sleeping: return "Sleeping";
        case PacketStateEx::Occluded: return "Occluded";
        case PacketStateEx::Idle: return "Idle";
        case PacketStateEx::Reliable: return "Reliable";
        case PacketStateEx::Unreliable: return "Unreliable";
        case PacketStateEx::Queued: return "Queued";
        case PacketStateEx::Clean: return "Clean";
        case PacketStateEx::Faded: return "Faded";
        case PacketStateEx::Ready: return "Ready";
        case PacketStateEx::Evicted: return "Evicted";
        case PacketStateEx::OneShot: return "OneShot";
        case PacketStateEx::Interpolated: return "Interpolated";
        case PacketStateEx::Acked: return "Acked";
        case PacketStateEx::Predicted: return "Predicted";
        case PacketStateEx::Ducked: return "Ducked";
        case PacketStateEx::Visible: return "Visible";
        case PacketStateEx::Closed: return "Closed";
        case PacketStateEx::Kinematic: return "Kinematic";
        case PacketStateEx::Draining: return "Draining";
        case PacketStateEx::Resident: return "Resident";
        case PacketStateEx::Muted: return "Muted";
        case PacketStateEx::Static: return "Static";
        case PacketStateEx::Retired: return "Retired";
    }
    return "?";
}

inline uint32_t hashProbeMixPacked(const void* data, size_t n, uint32_t seed = 0xC1A2956Bu) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xC77A50F1u; k = (k << 12) | (k >> 20); k *= 0x4AA2CFD1u;
        h ^= k; h = (h << 11) | (h >> 21); h = h * 5 + 0x27D29EA9u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xC77A50F1u; t = (t << 12) | (t >> 20); t *= 0x4AA2CFD1u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

inline uint32_t hashLayerMixShared(const void* data, size_t n, uint32_t seed = 0xEDAD22CFu) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x10EEB4FBu; k = (k << 11) | (k >> 21); k *= 0xE8C30EF5u;
        h ^= k; h = (h << 13) | (h >> 19); h = h * 5 + 0x04CEF32Cu;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x10EEB4FBu; t = (t << 11) | (t >> 21); t *= 0xE8C30EF5u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// InputVec: 3-component vector helpers.
struct InputVec { float x, y, z; };
inline InputVec operator+(InputVec a, InputVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline InputVec operator-(InputVec a, InputVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline InputVec operator*(InputVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(InputVec a, InputVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline InputVec cross(InputVec a, InputVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(InputVec a) { return std::sqrt(dot(a, a)); }
inline InputVec normalize(InputVec a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : InputVec{0, 0, 0}; }
inline InputVec lerp(InputVec a, InputVec b, float t) { return a + (b - a) * t; }

// BoneSink: ring of formatted log records; oldest overwritten when full.
class BoneSink {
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
    struct Rec { uint8_t level; uint64_t tick; char sub[16]; char msg[120]; };
    Rec recs_[512];
    size_t head_ = 0;
    uint64_t tick_ = 0;
};

// BoneRegistrySparse: generation-counted resource handles for frame-graph passes.
struct HandleBoneRegistrySparse { uint32_t index : 20; uint32_t gen : 10; };
template <typename T>
class BoneRegistrySparse {
public:
    HandleBoneRegistrySparse create(T v) {
        uint32_t i;
        if (!free_.empty()) { i = free_.back(); free_.pop_back(); }
        else { i = static_cast<uint32_t>(items_.size()); items_.emplace_back(); gens_.push_back(1); }
        items_[i] = std::move(v);
        return {i, gens_[i]};
    }
    T* get(HandleBoneRegistrySparse h) { return h.index < items_.size() && gens_[h.index] == h.gen ? &items_[h.index] : nullptr; }
    void destroy(HandleBoneRegistrySparse h) {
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

// HandleVecLocal: 3-component vector helpers.
struct HandleVecLocal { float x, y, z; };
inline HandleVecLocal operator+(HandleVecLocal a, HandleVecLocal b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline HandleVecLocal operator-(HandleVecLocal a, HandleVecLocal b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline HandleVecLocal operator*(HandleVecLocal a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(HandleVecLocal a, HandleVecLocal b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline HandleVecLocal cross(HandleVecLocal a, HandleVecLocal b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(HandleVecLocal a) { return std::sqrt(dot(a, a)); }
inline HandleVecLocal normalize(HandleVecLocal a) { const float l = length(a); return l > 1e-6f ? a * (1.0f / l) : HandleVecLocal{0, 0, 0}; }
inline HandleVecLocal lerp(HandleVecLocal a, HandleVecLocal b, float t) { return a + (b - a) * t; }

// InputVecLinear: 3-component vector helpers.
struct InputVecLinear { float x, y, z; };
inline InputVecLinear operator+(InputVecLinear a, InputVecLinear b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline InputVecLinear operator-(InputVecLinear a, InputVecLinear b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline InputVecLinear operator*(InputVecLinear a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(InputVecLinear a, InputVecLinear b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline InputVecLinear cross(InputVecLinear a, InputVecLinear b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(InputVecLinear a) { return std::sqrt(dot(a, a)); }
inline InputVecLinear normalize(InputVecLinear a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : InputVecLinear{0, 0, 0}; }
inline InputVecLinear lerp(InputVecLinear a, InputVecLinear b, float t) { return a + (b - a) * t; }

// HandleRegistryLite: generation-counted resource handles for frame-graph passes.
struct HandleHandleRegistryLite { uint32_t index : 24; uint32_t gen : 10; };
template <typename T>
class HandleRegistryLite {
public:
    HandleHandleRegistryLite create(T v) {
        uint32_t i;
        if (!free_.empty()) { i = free_.back(); free_.pop_back(); }
        else { i = static_cast<uint32_t>(items_.size()); items_.emplace_back(); gens_.push_back(1); }
        items_[i] = std::move(v);
        return {i, gens_[i]};
    }
    T* get(HandleHandleRegistryLite h) { return h.index < items_.size() && gens_[h.index] == h.gen ? &items_[h.index] : nullptr; }
    void destroy(HandleHandleRegistryLite h) {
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

// ChunkRegistryLite: generation-counted resource handles for frame-graph passes.
struct HandleChunkRegistryLite { uint32_t index : 24; uint32_t gen : 12; };
template <typename T>
class ChunkRegistryLite {
public:
    HandleChunkRegistryLite create(T v) {
        uint32_t i;
        if (!free_.empty()) { i = free_.back(); free_.pop_back(); }
        else { i = static_cast<uint32_t>(items_.size()); items_.emplace_back(); gens_.push_back(1); }
        items_[i] = std::move(v);
        return {i, gens_[i]};
    }
    T* get(HandleChunkRegistryLite h) { return h.index < items_.size() && gens_[h.index] == h.gen ? &items_[h.index] : nullptr; }
    void destroy(HandleChunkRegistryLite h) {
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

enum class TokenKindLocal : uint16_t {
    Interpolated = 0,
    Reliable = 1,
    Dynamic = 2,
    Acked = 12,
    Retired = 4,
    Shared = 5,
    Culled = 6,
    Closed = 7,
    Ready = 8,
    Resident = 9,
    Unreliable = 20,
    Sensor = 11,
    Static = 13,
    Authoritative = 26,
    Clean = 14,
    OneShot = 15,
    Occluded = 32,
    Idle = 17,
    Duplicate = 72,
    Late = 19,
    Draining = 80,
    Ordered = 21,
    Stalled = 44,
    Resolved = 23,
    Corrected = 24,
    Pending = 50,
    Open = 104,
    Evicted = 108,
    Locked = 28
};
inline const char* toString(TokenKindLocal v) {
    switch (v) {
        case TokenKindLocal::Interpolated: return "Interpolated";
        case TokenKindLocal::Reliable: return "Reliable";
        case TokenKindLocal::Dynamic: return "Dynamic";
        case TokenKindLocal::Acked: return "Acked";
        case TokenKindLocal::Retired: return "Retired";
        case TokenKindLocal::Shared: return "Shared";
        case TokenKindLocal::Culled: return "Culled";
        case TokenKindLocal::Closed: return "Closed";
        case TokenKindLocal::Ready: return "Ready";
        case TokenKindLocal::Resident: return "Resident";
        case TokenKindLocal::Unreliable: return "Unreliable";
        case TokenKindLocal::Sensor: return "Sensor";
        case TokenKindLocal::Static: return "Static";
        case TokenKindLocal::Authoritative: return "Authoritative";
        case TokenKindLocal::Clean: return "Clean";
        case TokenKindLocal::OneShot: return "OneShot";
        case TokenKindLocal::Occluded: return "Occluded";
        case TokenKindLocal::Idle: return "Idle";
        case TokenKindLocal::Duplicate: return "Duplicate";
        case TokenKindLocal::Late: return "Late";
        case TokenKindLocal::Draining: return "Draining";
        case TokenKindLocal::Ordered: return "Ordered";
        case TokenKindLocal::Stalled: return "Stalled";
        case TokenKindLocal::Resolved: return "Resolved";
        case TokenKindLocal::Corrected: return "Corrected";
        case TokenKindLocal::Pending: return "Pending";
        case TokenKindLocal::Open: return "Open";
        case TokenKindLocal::Evicted: return "Evicted";
        case TokenKindLocal::Locked: return "Locked";
    }
    return "?";
}

inline uint32_t hashProbeMix(const void* data, size_t n, uint32_t seed = 0xF4E30677u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xB40A93BDu; k = (k << 14) | (k >> 18); k *= 0x0D31E58Du;
        h ^= k; h = (h << 13) | (h >> 19); h = h * 5 + 0x87289719u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xB40A93BDu; t = (t << 14) | (t >> 18); t *= 0x0D31E58Du;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

inline uint32_t hashProbeMixShared(const void* data, size_t n, uint32_t seed = 0xB001048Eu) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x39B32393u; k = (k << 17) | (k >> 15); k *= 0xDDF8157Fu;
        h ^= k; h = (h << 15) | (h >> 17); h = h * 5 + 0xB0C11925u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x39B32393u; t = (t << 17) | (t >> 15); t *= 0xDDF8157Fu;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// GlyphRegistry: generation-counted resource handles for frame-graph passes.
struct HandleGlyphRegistry { uint32_t index : 20; uint32_t gen : 10; };
template <typename T>
class GlyphRegistry {
public:
    HandleGlyphRegistry create(T v) {
        uint32_t i;
        if (!free_.empty()) { i = free_.back(); free_.pop_back(); }
        else { i = static_cast<uint32_t>(items_.size()); items_.emplace_back(); gens_.push_back(1); }
        items_[i] = std::move(v);
        return {i, gens_[i]};
    }
    T* get(HandleGlyphRegistry h) { return h.index < items_.size() && gens_[h.index] == h.gen ? &items_[h.index] : nullptr; }
    void destroy(HandleGlyphRegistry h) {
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

// ProbeVecOrdered: 3-component vector helpers.
struct ProbeVecOrdered { float x, y, z; };
inline ProbeVecOrdered operator+(ProbeVecOrdered a, ProbeVecOrdered b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline ProbeVecOrdered operator-(ProbeVecOrdered a, ProbeVecOrdered b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline ProbeVecOrdered operator*(ProbeVecOrdered a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(ProbeVecOrdered a, ProbeVecOrdered b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline ProbeVecOrdered cross(ProbeVecOrdered a, ProbeVecOrdered b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(ProbeVecOrdered a) { return std::sqrt(dot(a, a)); }
inline ProbeVecOrdered normalize(ProbeVecOrdered a) { const float l = length(a); return l > 1e-5f ? a * (1.0f / l) : ProbeVecOrdered{0, 0, 0}; }
inline ProbeVecOrdered lerp(ProbeVecOrdered a, ProbeVecOrdered b, float t) { return a + (b - a) * t; }

// FrameRegistryShared: generation-counted resource handles for frame-graph passes.
struct HandleFrameRegistryShared { uint32_t index : 24; uint32_t gen : 8; };
template <typename T>
class FrameRegistryShared {
public:
    HandleFrameRegistryShared create(T v) {
        uint32_t i;
        if (!free_.empty()) { i = free_.back(); free_.pop_back(); }
        else { i = static_cast<uint32_t>(items_.size()); items_.emplace_back(); gens_.push_back(1); }
        items_[i] = std::move(v);
        return {i, gens_[i]};
    }
    T* get(HandleFrameRegistryShared h) { return h.index < items_.size() && gens_[h.index] == h.gen ? &items_[h.index] : nullptr; }
    void destroy(HandleFrameRegistryShared h) {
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

// ShardRegistry: generation-counted resource handles for frame-graph passes.
struct HandleShardRegistry { uint32_t index : 22; uint32_t gen : 12; };
template <typename T>
class ShardRegistry {
public:
    HandleShardRegistry create(T v) {
        uint32_t i;
        if (!free_.empty()) { i = free_.back(); free_.pop_back(); }
        else { i = static_cast<uint32_t>(items_.size()); items_.emplace_back(); gens_.push_back(1); }
        items_[i] = std::move(v);
        return {i, gens_[i]};
    }
    T* get(HandleShardRegistry h) { return h.index < items_.size() && gens_[h.index] == h.gen ? &items_[h.index] : nullptr; }
    void destroy(HandleShardRegistry h) {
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

// TileVec: 3-component vector helpers.
struct TileVec { float x, y, z; };
inline TileVec operator+(TileVec a, TileVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline TileVec operator-(TileVec a, TileVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline TileVec operator*(TileVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(TileVec a, TileVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline TileVec cross(TileVec a, TileVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(TileVec a) { return std::sqrt(dot(a, a)); }
inline TileVec normalize(TileVec a) { const float l = length(a); return l > 1e-6f ? a * (1.0f / l) : TileVec{0, 0, 0}; }
inline TileVec lerp(TileVec a, TileVec b, float t) { return a + (b - a) * t; }

// TicketSinkSparse: ring of formatted log records; oldest overwritten when full.
class TicketSinkSparse {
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
    struct Rec { uint8_t level; uint64_t tick; char sub[16]; char msg[200]; };
    Rec recs_[1024];
    size_t head_ = 0;
    uint64_t tick_ = 0;
};

// BatchRegistry: generation-counted resource handles for frame-graph passes.
struct HandleBatchRegistry { uint32_t index : 20; uint32_t gen : 10; };
template <typename T>
class BatchRegistry {
public:
    HandleBatchRegistry create(T v) {
        uint32_t i;
        if (!free_.empty()) { i = free_.back(); free_.pop_back(); }
        else { i = static_cast<uint32_t>(items_.size()); items_.emplace_back(); gens_.push_back(1); }
        items_[i] = std::move(v);
        return {i, gens_[i]};
    }
    T* get(HandleBatchRegistry h) { return h.index < items_.size() && gens_[h.index] == h.gen ? &items_[h.index] : nullptr; }
    void destroy(HandleBatchRegistry h) {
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

// ShardRegistryEx: generation-counted resource handles for frame-graph passes.
struct HandleShardRegistryEx { uint32_t index : 24; uint32_t gen : 10; };
template <typename T>
class ShardRegistryEx {
public:
    HandleShardRegistryEx create(T v) {
        uint32_t i;
        if (!free_.empty()) { i = free_.back(); free_.pop_back(); }
        else { i = static_cast<uint32_t>(items_.size()); items_.emplace_back(); gens_.push_back(1); }
        items_[i] = std::move(v);
        return {i, gens_[i]};
    }
    T* get(HandleShardRegistryEx h) { return h.index < items_.size() && gens_[h.index] == h.gen ? &items_[h.index] : nullptr; }
    void destroy(HandleShardRegistryEx h) {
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

enum class CursorModeStable : uint16_t {
    Faded = 0,
    Sequenced = 1,
    Closed = 8,
    Locked = 12,
    Draining = 4,
    Evicted = 10,
    Resident = 13,
    Acked = 7,
    Dynamic = 9,
    Reliable = 18,
    Visible = 40,
    Unique = 44,
    Staged = 14,
    None = 52,
    Pending = 28,
    Looping = 60,
    Authoritative = 64,
    Predicted = 68,
    Sensor = 72,
    Resolved = 76,
    Muted = 80,
    Open = 21,
    Ordered = 22
};
inline const char* toString(CursorModeStable v) {
    switch (v) {
        case CursorModeStable::Faded: return "Faded";
        case CursorModeStable::Sequenced: return "Sequenced";
        case CursorModeStable::Closed: return "Closed";
        case CursorModeStable::Locked: return "Locked";
        case CursorModeStable::Draining: return "Draining";
        case CursorModeStable::Evicted: return "Evicted";
        case CursorModeStable::Resident: return "Resident";
        case CursorModeStable::Acked: return "Acked";
        case CursorModeStable::Dynamic: return "Dynamic";
        case CursorModeStable::Reliable: return "Reliable";
        case CursorModeStable::Visible: return "Visible";
        case CursorModeStable::Unique: return "Unique";
        case CursorModeStable::Staged: return "Staged";
        case CursorModeStable::None: return "None";
        case CursorModeStable::Pending: return "Pending";
        case CursorModeStable::Looping: return "Looping";
        case CursorModeStable::Authoritative: return "Authoritative";
        case CursorModeStable::Predicted: return "Predicted";
        case CursorModeStable::Sensor: return "Sensor";
        case CursorModeStable::Resolved: return "Resolved";
        case CursorModeStable::Muted: return "Muted";
        case CursorModeStable::Open: return "Open";
        case CursorModeStable::Ordered: return "Ordered";
    }
    return "?";
}

// PixelTable: reflected CRC table for polynomial 0xE95770A7.
static const uint32_t kPixelTable[256] = {
    0x00000000u, 0x51A3794Du, 0xA346F29Au, 0xF2E58BD7u, 0x9423047Bu, 0xC5807D36u,
    0x3765F6E1u, 0x66C68FACu, 0xFAE8E9B9u, 0xAB4B90F4u, 0x59AE1B23u, 0x080D626Eu,
    0x6ECBEDC2u, 0x3F68948Fu, 0xCD8D1F58u, 0x9C2E6615u, 0x277F323Du, 0x76DC4B70u,
    0x8439C0A7u, 0xD59AB9EAu, 0xB35C3646u, 0xE2FF4F0Bu, 0x101AC4DCu, 0x41B9BD91u,
    0xDD97DB84u, 0x8C34A2C9u, 0x7ED1291Eu, 0x2F725053u, 0x49B4DFFFu, 0x1817A6B2u,
    0xEAF22D65u, 0xBB515428u, 0x4EFE647Au, 0x1F5D1D37u, 0xEDB896E0u, 0xBC1BEFADu,
    0xDADD6001u, 0x8B7E194Cu, 0x799B929Bu, 0x2838EBD6u, 0xB4168DC3u, 0xE5B5F48Eu,
    0x17507F59u, 0x46F30614u, 0x203589B8u, 0x7196F0F5u, 0x83737B22u, 0xD2D0026Fu,
    0x69815647u, 0x38222F0Au, 0xCAC7A4DDu, 0x9B64DD90u, 0xFDA2523Cu, 0xAC012B71u,
    0x5EE4A0A6u, 0x0F47D9EBu, 0x9369BFFEu, 0xC2CAC6B3u, 0x302F4D64u, 0x618C3429u,
    0x074ABB85u, 0x56E9C2C8u, 0xA40C491Fu, 0xF5AF3052u, 0x9DFCC8F4u, 0xCC5FB1B9u,
    0x3EBA3A6Eu, 0x6F194323u, 0x09DFCC8Fu, 0x587CB5C2u, 0xAA993E15u, 0xFB3A4758u,
    0x6714214Du, 0x36B75800u, 0xC452D3D7u, 0x95F1AA9Au, 0xF3372536u, 0xA2945C7Bu,
    0x5071D7ACu, 0x01D2AEE1u, 0xBA83FAC9u, 0xEB208384u, 0x19C50853u, 0x4866711Eu,
    0x2EA0FEB2u, 0x7F0387FFu, 0x8DE60C28u, 0xDC457565u, 0x406B1370u, 0x11C86A3Du,
    0xE32DE1EAu, 0xB28E98A7u, 0xD448170Bu, 0x85EB6E46u, 0x770EE591u, 0x26AD9CDCu,
    0xD302AC8Eu, 0x82A1D5C3u, 0x70445E14u, 0x21E72759u, 0x4721A8F5u, 0x1682D1B8u,
    0xE4675A6Fu, 0xB5C42322u, 0x29EA4537u, 0x78493C7Au, 0x8AACB7ADu, 0xDB0FCEE0u,
    0xBDC9414Cu, 0xEC6A3801u, 0x1E8FB3D6u, 0x4F2CCA9Bu, 0xF47D9EB3u, 0xA5DEE7FEu,
    0x573B6C29u, 0x06981564u, 0x605E9AC8u, 0x31FDE385u, 0xC3186852u, 0x92BB111Fu,
    0x0E95770Au, 0x5F360E47u, 0xADD38590u, 0xFC70FCDDu, 0x9AB67371u, 0xCB150A3Cu,
    0x39F081EBu, 0x6853F8A6u, 0xE95770A7u, 0xB8F409EAu, 0x4A11823Du, 0x1BB2FB70u,
    0x7D7474DCu, 0x2CD70D91u, 0xDE328646u, 0x8F91FF0Bu, 0x13BF991Eu, 0x421CE053u,
    0xB0F96B84u, 0xE15A12C9u, 0x879C9D65u, 0xD63FE428u, 0x24DA6FFFu, 0x757916B2u,
    0xCE28429Au, 0x9F8B3BD7u, 0x6D6EB000u, 0x3CCDC94Du, 0x5A0B46E1u, 0x0BA83FACu,
    0xF94DB47Bu, 0xA8EECD36u, 0x34C0AB23u, 0x6563D26Eu, 0x978659B9u, 0xC62520F4u,
    0xA0E3AF58u, 0xF140D615u, 0x03A55DC2u, 0x5206248Fu, 0xA7A914DDu, 0xF60A6D90u,
    0x04EFE647u, 0x554C9F0Au, 0x338A10A6u, 0x622969EBu, 0x90CCE23Cu, 0xC16F9B71u,
    0x5D41FD64u, 0x0CE28429u, 0xFE070FFEu, 0xAFA476B3u, 0xC962F91Fu, 0x98C18052u,
    0x6A240B85u, 0x3B8772C8u, 0x80D626E0u, 0xD1755FADu, 0x2390D47Au, 0x7233AD37u,
    0x14F5229Bu, 0x45565BD6u, 0xB7B3D001u, 0xE610A94Cu, 0x7A3ECF59u, 0x2B9DB614u,
    0xD9783DC3u, 0x88DB448Eu, 0xEE1DCB22u, 0xBFBEB26Fu, 0x4D5B39B8u, 0x1CF840F5u,
    0x74ABB853u, 0x2508C11Eu, 0xD7ED4AC9u, 0x864E3384u, 0xE088BC28u, 0xB12BC565u,
    0x43CE4EB2u, 0x126D37FFu, 0x8E4351EAu, 0xDFE028A7u, 0x2D05A370u, 0x7CA6DA3Du,
    0x1A605591u, 0x4BC32CDCu, 0xB926A70Bu, 0xE885DE46u, 0x53D48A6Eu, 0x0277F323u,
    0xF09278F4u, 0xA13101B9u, 0xC7F78E15u, 0x9654F758u, 0x64B17C8Fu, 0x351205C2u,
    0xA93C63D7u, 0xF89F1A9Au, 0x0A7A914Du, 0x5BD9E800u, 0x3D1F67ACu, 0x6CBC1EE1u,
    0x9E599536u, 0xCFFAEC7Bu, 0x3A55DC29u, 0x6BF6A564u, 0x99132EB3u, 0xC8B057FEu,
    0xAE76D852u, 0xFFD5A11Fu, 0x0D302AC8u, 0x5C935385u, 0xC0BD3590u, 0x911E4CDDu,
    0x63FBC70Au, 0x3258BE47u, 0x549E31EBu, 0x053D48A6u, 0xF7D8C371u, 0xA67BBA3Cu,
    0x1D2AEE14u, 0x4C899759u, 0xBE6C1C8Eu, 0xEFCF65C3u, 0x8909EA6Fu, 0xD8AA9322u,
    0x2A4F18F5u, 0x7BEC61B8u, 0xE7C207ADu, 0xB6617EE0u, 0x4484F537u, 0x15278C7Au,
    0x73E103D6u, 0x22427A9Bu, 0xD0A7F14Cu, 0x81048801u,
};
inline uint32_t crcPixelTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kPixelTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

} // namespace ath::render
