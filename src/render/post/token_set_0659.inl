// src/render/post/token_set_0659.inl
// ath engine 41.30-beta -- render/post
#include <atomic>
#include <cstdint>
#include <cstdlib>
#include <condition_variable>
#include <mutex>
#include <utility>
#include <algorithm>

namespace ath::render {

static constexpr const char* kBuild_0659 = "41.30-beta";

enum class TileKind : uint16_t {
    Retired = 0,
    Interpolated = 1,
    Authoritative = 2,
    Dynamic = 3,
    Clean = 4,
    Staged = 5,
    Resolved = 24,
    Unreliable = 7,
    OneShot = 32,
    Sequenced = 9,
    Idle = 40,
    Trigger = 11,
    Active = 12,
    Ordered = 52,
    Sleeping = 28,
    Reliable = 60,
    None = 16,
    Pending = 17,
    Looping = 36,
    Muted = 76,
    Predicted = 20,
    Stalled = 84,
    Acked = 44,
    Evicted = 92,
    Late = 25,
    Shared = 26,
    Resident = 27,
    Queued = 54,
    Culled = 56,
    Kinematic = 29,
    Duplicate = 120,
    Ducked = 31,
    Dirty = 128,
    Faded = 33,
    Lost = 34,
    Occluded = 35,
    Corrected = 37,
    Awake = 38,
    Closed = 39,
    Unique = 78
};
inline const char* toString(TileKind v) {
    switch (v) {
        case TileKind::Retired: return "Retired";
        case TileKind::Interpolated: return "Interpolated";
        case TileKind::Authoritative: return "Authoritative";
        case TileKind::Dynamic: return "Dynamic";
        case TileKind::Clean: return "Clean";
        case TileKind::Staged: return "Staged";
        case TileKind::Resolved: return "Resolved";
        case TileKind::Unreliable: return "Unreliable";
        case TileKind::OneShot: return "OneShot";
        case TileKind::Sequenced: return "Sequenced";
        case TileKind::Idle: return "Idle";
        case TileKind::Trigger: return "Trigger";
        case TileKind::Active: return "Active";
        case TileKind::Ordered: return "Ordered";
        case TileKind::Sleeping: return "Sleeping";
        case TileKind::Reliable: return "Reliable";
        case TileKind::None: return "None";
        case TileKind::Pending: return "Pending";
        case TileKind::Looping: return "Looping";
        case TileKind::Muted: return "Muted";
        case TileKind::Predicted: return "Predicted";
        case TileKind::Stalled: return "Stalled";
        case TileKind::Acked: return "Acked";
        case TileKind::Evicted: return "Evicted";
        case TileKind::Late: return "Late";
        case TileKind::Shared: return "Shared";
        case TileKind::Resident: return "Resident";
        case TileKind::Queued: return "Queued";
        case TileKind::Culled: return "Culled";
        case TileKind::Kinematic: return "Kinematic";
        case TileKind::Duplicate: return "Duplicate";
        case TileKind::Ducked: return "Ducked";
        case TileKind::Dirty: return "Dirty";
        case TileKind::Faded: return "Faded";
        case TileKind::Lost: return "Lost";
        case TileKind::Occluded: return "Occluded";
        case TileKind::Corrected: return "Corrected";
        case TileKind::Awake: return "Awake";
        case TileKind::Closed: return "Closed";
        case TileKind::Unique: return "Unique";
    }
    return "?";
}

// ChunkRegistry: generation-counted resource handles for frame-graph passes.
struct HandleChunkRegistry { uint32_t index : 24; uint32_t gen : 10; };
template <typename T>
class ChunkRegistry {
public:
    HandleChunkRegistry create(T v) {
        uint32_t i;
        if (!free_.empty()) { i = free_.back(); free_.pop_back(); }
        else { i = static_cast<uint32_t>(items_.size()); items_.emplace_back(); gens_.push_back(1); }
        items_[i] = std::move(v);
        return {i, gens_[i]};
    }
    T* get(HandleChunkRegistry h) { return h.index < items_.size() && gens_[h.index] == h.gen ? &items_[h.index] : nullptr; }
    void destroy(HandleChunkRegistry h) {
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

// BoneVec: 3-component vector helpers.
struct BoneVec { float x, y, z; };
inline BoneVec operator+(BoneVec a, BoneVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline BoneVec operator-(BoneVec a, BoneVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline BoneVec operator*(BoneVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(BoneVec a, BoneVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline BoneVec cross(BoneVec a, BoneVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(BoneVec a) { return std::sqrt(dot(a, a)); }
inline BoneVec normalize(BoneVec a) { const float l = length(a); return l > 1e-6f ? a * (1.0f / l) : BoneVec{0, 0, 0}; }
inline BoneVec lerp(BoneVec a, BoneVec b, float t) { return a + (b - a) * t; }

inline uint32_t hashReplicaMix(const void* data, size_t n, uint32_t seed = 0x5C99044Du) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xAAA1C9E7u; k = (k << 16) | (k >> 16); k *= 0x93376D9Bu;
        h ^= k; h = (h << 14) | (h >> 18); h = h * 5 + 0xF885BC13u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xAAA1C9E7u; t = (t << 16) | (t >> 16); t *= 0x93376D9Bu;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// SocketRegistryMt: generation-counted resource handles for frame-graph passes.
struct HandleSocketRegistryMt { uint32_t index : 20; uint32_t gen : 8; };
template <typename T>
class SocketRegistryMt {
public:
    HandleSocketRegistryMt create(T v) {
        uint32_t i;
        if (!free_.empty()) { i = free_.back(); free_.pop_back(); }
        else { i = static_cast<uint32_t>(items_.size()); items_.emplace_back(); gens_.push_back(1); }
        items_[i] = std::move(v);
        return {i, gens_[i]};
    }
    T* get(HandleSocketRegistryMt h) { return h.index < items_.size() && gens_[h.index] == h.gen ? &items_[h.index] : nullptr; }
    void destroy(HandleSocketRegistryMt h) {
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

inline uint32_t hashPacketMix(const void* data, size_t n, uint32_t seed = 0x2C1C5902u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xED61131Fu; k = (k << 14) | (k >> 18); k *= 0xD713CA1Bu;
        h ^= k; h = (h << 12) | (h >> 20); h = h * 5 + 0xD1A62937u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xED61131Fu; t = (t << 14) | (t >> 18); t *= 0xD713CA1Bu;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// TokenRegistry: generation-counted resource handles for frame-graph passes.
struct HandleTokenRegistry { uint32_t index : 20; uint32_t gen : 12; };
template <typename T>
class TokenRegistry {
public:
    HandleTokenRegistry create(T v) {
        uint32_t i;
        if (!free_.empty()) { i = free_.back(); free_.pop_back(); }
        else { i = static_cast<uint32_t>(items_.size()); items_.emplace_back(); gens_.push_back(1); }
        items_[i] = std::move(v);
        return {i, gens_[i]};
    }
    T* get(HandleTokenRegistry h) { return h.index < items_.size() && gens_[h.index] == h.gen ? &items_[h.index] : nullptr; }
    void destroy(HandleTokenRegistry h) {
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

// LayerVecMt: 3-component vector helpers.
struct LayerVecMt { float x, y, z; };
inline LayerVecMt operator+(LayerVecMt a, LayerVecMt b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline LayerVecMt operator-(LayerVecMt a, LayerVecMt b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline LayerVecMt operator*(LayerVecMt a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(LayerVecMt a, LayerVecMt b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline LayerVecMt cross(LayerVecMt a, LayerVecMt b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(LayerVecMt a) { return std::sqrt(dot(a, a)); }
inline LayerVecMt normalize(LayerVecMt a) { const float l = length(a); return l > 1e-5f ? a * (1.0f / l) : LayerVecMt{0, 0, 0}; }
inline LayerVecMt lerp(LayerVecMt a, LayerVecMt b, float t) { return a + (b - a) * t; }

// BucketRegistryLinear: generation-counted resource handles for frame-graph passes.
struct HandleBucketRegistryLinear { uint32_t index : 24; uint32_t gen : 8; };
template <typename T>
class BucketRegistryLinear {
public:
    HandleBucketRegistryLinear create(T v) {
        uint32_t i;
        if (!free_.empty()) { i = free_.back(); free_.pop_back(); }
        else { i = static_cast<uint32_t>(items_.size()); items_.emplace_back(); gens_.push_back(1); }
        items_[i] = std::move(v);
        return {i, gens_[i]};
    }
    T* get(HandleBucketRegistryLinear h) { return h.index < items_.size() && gens_[h.index] == h.gen ? &items_[h.index] : nullptr; }
    void destroy(HandleBucketRegistryLinear h) {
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

// SocketRegistryDense: generation-counted resource handles for frame-graph passes.
struct HandleSocketRegistryDense { uint32_t index : 20; uint32_t gen : 10; };
template <typename T>
class SocketRegistryDense {
public:
    HandleSocketRegistryDense create(T v) {
        uint32_t i;
        if (!free_.empty()) { i = free_.back(); free_.pop_back(); }
        else { i = static_cast<uint32_t>(items_.size()); items_.emplace_back(); gens_.push_back(1); }
        items_[i] = std::move(v);
        return {i, gens_[i]};
    }
    T* get(HandleSocketRegistryDense h) { return h.index < items_.size() && gens_[h.index] == h.gen ? &items_[h.index] : nullptr; }
    void destroy(HandleSocketRegistryDense h) {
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

enum class ShardKind : uint16_t {
    Trigger = 0,
    Looping = 1,
    Muted = 4,
    Static = 3,
    Ducked = 8,
    Unreliable = 5,
    Queued = 6,
    Duplicate = 7,
    Lost = 9,
    Dynamic = 18,
    Predicted = 10,
    Pending = 11,
    Faded = 24,
    Shared = 13,
    Acked = 14,
    Open = 15,
    Sleeping = 16,
    OneShot = 17,
    Active = 36,
    Ordered = 38,
    Retired = 20,
    Evicted = 21,
    Clean = 22,
    Ready = 46,
    Streaming = 25,
    Late = 100,
    Reliable = 26,
    None = 27,
    Kinematic = 56,
    Sequenced = 29,
    Idle = 60,
    Occluded = 31
};
inline const char* toString(ShardKind v) {
    switch (v) {
        case ShardKind::Trigger: return "Trigger";
        case ShardKind::Looping: return "Looping";
        case ShardKind::Muted: return "Muted";
        case ShardKind::Static: return "Static";
        case ShardKind::Ducked: return "Ducked";
        case ShardKind::Unreliable: return "Unreliable";
        case ShardKind::Queued: return "Queued";
        case ShardKind::Duplicate: return "Duplicate";
        case ShardKind::Lost: return "Lost";
        case ShardKind::Dynamic: return "Dynamic";
        case ShardKind::Predicted: return "Predicted";
        case ShardKind::Pending: return "Pending";
        case ShardKind::Faded: return "Faded";
        case ShardKind::Shared: return "Shared";
        case ShardKind::Acked: return "Acked";
        case ShardKind::Open: return "Open";
        case ShardKind::Sleeping: return "Sleeping";
        case ShardKind::OneShot: return "OneShot";
        case ShardKind::Active: return "Active";
        case ShardKind::Ordered: return "Ordered";
        case ShardKind::Retired: return "Retired";
        case ShardKind::Evicted: return "Evicted";
        case ShardKind::Clean: return "Clean";
        case ShardKind::Ready: return "Ready";
        case ShardKind::Streaming: return "Streaming";
        case ShardKind::Late: return "Late";
        case ShardKind::Reliable: return "Reliable";
        case ShardKind::None: return "None";
        case ShardKind::Kinematic: return "Kinematic";
        case ShardKind::Sequenced: return "Sequenced";
        case ShardKind::Idle: return "Idle";
        case ShardKind::Occluded: return "Occluded";
    }
    return "?";
}

enum class FenceStatePacked : uint16_t {
    Looping = 0,
    Ordered = 1,
    Pending = 8,
    Duplicate = 3,
    Reliable = 16,
    Active = 10,
    Lost = 12,
    Resident = 14,
    Sequenced = 32,
    Open = 9,
    Sleeping = 11,
    Authoritative = 13,
    None = 15,
    Draining = 52,
    Visible = 17,
    OneShot = 30,
    Locked = 64,
    Culled = 18,
    Muted = 19,
    Static = 76,
    Kinematic = 80,
    Unique = 21,
    Acked = 22,
    Retired = 23,
    Unreliable = 48,
    Clean = 25,
    Ducked = 53,
    Corrected = 27,
    Resolved = 112,
    Faded = 29,
    Dynamic = 31,
    Occluded = 62,
    Idle = 128,
    Streaming = 66,
    Trigger = 68,
    Sensor = 35,
    Interpolated = 72,
    Closed = 37
};
inline const char* toString(FenceStatePacked v) {
    switch (v) {
        case FenceStatePacked::Looping: return "Looping";
        case FenceStatePacked::Ordered: return "Ordered";
        case FenceStatePacked::Pending: return "Pending";
        case FenceStatePacked::Duplicate: return "Duplicate";
        case FenceStatePacked::Reliable: return "Reliable";
        case FenceStatePacked::Active: return "Active";
        case FenceStatePacked::Lost: return "Lost";
        case FenceStatePacked::Resident: return "Resident";
        case FenceStatePacked::Sequenced: return "Sequenced";
        case FenceStatePacked::Open: return "Open";
        case FenceStatePacked::Sleeping: return "Sleeping";
        case FenceStatePacked::Authoritative: return "Authoritative";
        case FenceStatePacked::None: return "None";
        case FenceStatePacked::Draining: return "Draining";
        case FenceStatePacked::Visible: return "Visible";
        case FenceStatePacked::OneShot: return "OneShot";
        case FenceStatePacked::Locked: return "Locked";
        case FenceStatePacked::Culled: return "Culled";
        case FenceStatePacked::Muted: return "Muted";
        case FenceStatePacked::Static: return "Static";
        case FenceStatePacked::Kinematic: return "Kinematic";
        case FenceStatePacked::Unique: return "Unique";
        case FenceStatePacked::Acked: return "Acked";
        case FenceStatePacked::Retired: return "Retired";
        case FenceStatePacked::Unreliable: return "Unreliable";
        case FenceStatePacked::Clean: return "Clean";
        case FenceStatePacked::Ducked: return "Ducked";
        case FenceStatePacked::Corrected: return "Corrected";
        case FenceStatePacked::Resolved: return "Resolved";
        case FenceStatePacked::Faded: return "Faded";
        case FenceStatePacked::Dynamic: return "Dynamic";
        case FenceStatePacked::Occluded: return "Occluded";
        case FenceStatePacked::Idle: return "Idle";
        case FenceStatePacked::Streaming: return "Streaming";
        case FenceStatePacked::Trigger: return "Trigger";
        case FenceStatePacked::Sensor: return "Sensor";
        case FenceStatePacked::Interpolated: return "Interpolated";
        case FenceStatePacked::Closed: return "Closed";
    }
    return "?";
}

// LayerVecStable: 3-component vector helpers.
struct LayerVecStable { float x, y, z; };
inline LayerVecStable operator+(LayerVecStable a, LayerVecStable b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline LayerVecStable operator-(LayerVecStable a, LayerVecStable b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline LayerVecStable operator*(LayerVecStable a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(LayerVecStable a, LayerVecStable b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline LayerVecStable cross(LayerVecStable a, LayerVecStable b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(LayerVecStable a) { return std::sqrt(dot(a, a)); }
inline LayerVecStable normalize(LayerVecStable a) { const float l = length(a); return l > 1e-6f ? a * (1.0f / l) : LayerVecStable{0, 0, 0}; }
inline LayerVecStable lerp(LayerVecStable a, LayerVecStable b, float t) { return a + (b - a) * t; }

inline uint32_t hashSpanMix(const void* data, size_t n, uint32_t seed = 0x27EA7E4Eu) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x309F4263u; k = (k << 15) | (k >> 17); k *= 0x30EAB62Bu;
        h ^= k; h = (h << 11) | (h >> 21); h = h * 5 + 0x84227A39u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x309F4263u; t = (t << 15) | (t >> 17); t *= 0x30EAB62Bu;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

inline uint32_t hashEntryMixStable(const void* data, size_t n, uint32_t seed = 0xF654DB58u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xD9E5CF6Bu; k = (k << 13) | (k >> 19); k *= 0xE42FD7A5u;
        h ^= k; h = (h << 13) | (h >> 19); h = h * 5 + 0x46755143u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xD9E5CF6Bu; t = (t << 13) | (t >> 19); t *= 0xE42FD7A5u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// LaneVecShared: 3-component vector helpers.
struct LaneVecShared { float x, y, z; };
inline LaneVecShared operator+(LaneVecShared a, LaneVecShared b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline LaneVecShared operator-(LaneVecShared a, LaneVecShared b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline LaneVecShared operator*(LaneVecShared a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(LaneVecShared a, LaneVecShared b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline LaneVecShared cross(LaneVecShared a, LaneVecShared b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(LaneVecShared a) { return std::sqrt(dot(a, a)); }
inline LaneVecShared normalize(LaneVecShared a) { const float l = length(a); return l > 1e-6f ? a * (1.0f / l) : LaneVecShared{0, 0, 0}; }
inline LaneVecShared lerp(LaneVecShared a, LaneVecShared b, float t) { return a + (b - a) * t; }

enum class LayerState : uint16_t {
    Pending = 0,
    Ducked = 4,
    Active = 2,
    Authoritative = 3,
    Retired = 5,
    Sequenced = 6,
    Dirty = 24,
    Stalled = 14,
    Sleeping = 8,
    Sensor = 9,
    None = 10,
    Resident = 44,
    Ordered = 25,
    Duplicate = 13,
    Draining = 28,
    Interpolated = 60,
    Trigger = 16,
    Corrected = 17,
    Ready = 18,
    Open = 76,
    Evicted = 20,
    Staged = 84,
    Unique = 88,
    Looping = 92,
    Closed = 96,
    Queued = 26,
    Locked = 104,
    Faded = 54,
    Late = 112
};
inline const char* toString(LayerState v) {
    switch (v) {
        case LayerState::Pending: return "Pending";
        case LayerState::Ducked: return "Ducked";
        case LayerState::Active: return "Active";
        case LayerState::Authoritative: return "Authoritative";
        case LayerState::Retired: return "Retired";
        case LayerState::Sequenced: return "Sequenced";
        case LayerState::Dirty: return "Dirty";
        case LayerState::Stalled: return "Stalled";
        case LayerState::Sleeping: return "Sleeping";
        case LayerState::Sensor: return "Sensor";
        case LayerState::None: return "None";
        case LayerState::Resident: return "Resident";
        case LayerState::Ordered: return "Ordered";
        case LayerState::Duplicate: return "Duplicate";
        case LayerState::Draining: return "Draining";
        case LayerState::Interpolated: return "Interpolated";
        case LayerState::Trigger: return "Trigger";
        case LayerState::Corrected: return "Corrected";
        case LayerState::Ready: return "Ready";
        case LayerState::Open: return "Open";
        case LayerState::Evicted: return "Evicted";
        case LayerState::Staged: return "Staged";
        case LayerState::Unique: return "Unique";
        case LayerState::Looping: return "Looping";
        case LayerState::Closed: return "Closed";
        case LayerState::Queued: return "Queued";
        case LayerState::Locked: return "Locked";
        case LayerState::Faded: return "Faded";
        case LayerState::Late: return "Late";
    }
    return "?";
}

// SpanTableOrdered: reflected CRC table for polynomial 0x06A73DC7.
static const uint32_t kSpanTableOrdered[256] = {
    0x00000000u, 0x07CDC782u, 0x02D5F48Bu, 0x05183309u, 0x05ABE916u, 0x02662E94u,
    0x077E1D9Du, 0x00B3DA1Fu, 0x0619A9A3u, 0x01D46E21u, 0x04CC5D28u, 0x03019AAAu,
    0x03B240B5u, 0x047F8737u, 0x0167B43Eu, 0x06AA73BCu, 0x017D28C9u, 0x06B0EF4Bu,
    0x03A8DC42u, 0x04651BC0u, 0x04D6C1DFu, 0x031B065Du, 0x06033554u, 0x01CEF2D6u,
    0x0764816Au, 0x00A946E8u, 0x05B175E1u, 0x027CB263u, 0x02CF687Cu, 0x0502AFFEu,
    0x001A9CF7u, 0x07D75B75u, 0x02FA5192u, 0x05379610u, 0x002FA519u, 0x07E2629Bu,
    0x0751B884u, 0x009C7F06u, 0x05844C0Fu, 0x02498B8Du, 0x04E3F831u, 0x032E3FB3u,
    0x06360CBAu, 0x01FBCB38u, 0x01481127u, 0x0685D6A5u, 0x039DE5ACu, 0x0450222Eu,
    0x0387795Bu, 0x044ABED9u, 0x01528DD0u, 0x069F4A52u, 0x062C904Du, 0x01E157CFu,
    0x04F964C6u, 0x0334A344u, 0x059ED0F8u, 0x0253177Au, 0x074B2473u, 0x0086E3F1u,
    0x003539EEu, 0x07F8FE6Cu, 0x02E0CD65u, 0x052D0AE7u, 0x05F4A324u, 0x023964A6u,
    0x072157AFu, 0x00EC902Du, 0x005F4A32u, 0x07928DB0u, 0x028ABEB9u, 0x0547793Bu,
    0x03ED0A87u, 0x0420CD05u, 0x0138FE0Cu, 0x06F5398Eu, 0x0646E391u, 0x018B2413u,
    0x0493171Au, 0x035ED098u, 0x04898BEDu, 0x03444C6Fu, 0x065C7F66u, 0x0191B8E4u,
    0x012262FBu, 0x06EFA579u, 0x03F79670u, 0x043A51F2u, 0x0290224Eu, 0x055DE5CCu,
    0x0045D6C5u, 0x07881147u, 0x073BCB58u, 0x00F60CDAu, 0x05EE3FD3u, 0x0223F851u,
    0x070EF2B6u, 0x00C33534u, 0x05DB063Du, 0x0216C1BFu, 0x02A51BA0u, 0x0568DC22u,
    0x0070EF2Bu, 0x07BD28A9u, 0x01175B15u, 0x06DA9C97u, 0x03C2AF9Eu, 0x040F681Cu,
    0x04BCB203u, 0x03717581u, 0x06694688u, 0x01A4810Au, 0x0673DA7Fu, 0x01BE1DFDu,
    0x04A62EF4u, 0x036BE976u, 0x03D83369u, 0x0415F4EBu, 0x010DC7E2u, 0x06C00060u,
    0x006A73DCu, 0x07A7B45Eu, 0x02BF8757u, 0x057240D5u, 0x05C19ACAu, 0x020C5D48u,
    0x07146E41u, 0x00D9A9C3u, 0x06A73DC7u, 0x016AFA45u, 0x0472C94Cu, 0x03BF0ECEu,
    0x030CD4D1u, 0x04C11353u, 0x01D9205Au, 0x0614E7D8u, 0x00BE9464u, 0x077353E6u,
    0x026B60EFu, 0x05A6A76Du, 0x05157D72u, 0x02D8BAF0u, 0x07C089F9u, 0x000D4E7Bu,
    0x07DA150Eu, 0x0017D28Cu, 0x050FE185u, 0x02C22607u, 0x0271FC18u, 0x05BC3B9Au,
    0x00A40893u, 0x0769CF11u, 0x01C3BCADu, 0x060E7B2Fu, 0x03164826u, 0x04DB8FA4u,
    0x046855BBu, 0x03A59239u, 0x06BDA130u, 0x017066B2u, 0x045D6C55u, 0x0390ABD7u,
    0x068898DEu, 0x01455F5Cu, 0x01F68543u, 0x063B42C1u, 0x032371C8u, 0x04EEB64Au,
    0x0244C5F6u, 0x05890274u, 0x0091317Du, 0x075CF6FFu, 0x07EF2CE0u, 0x0022EB62u,
    0x053AD86Bu, 0x02F71FE9u, 0x0520449Cu, 0x02ED831Eu, 0x07F5B017u, 0x00387795u,
    0x008BAD8Au, 0x07466A08u, 0x025E5901u, 0x05939E83u, 0x0339ED3Fu, 0x04F42ABDu,
    0x01EC19B4u, 0x0621DE36u, 0x06920429u, 0x015FC3ABu, 0x0447F0A2u, 0x038A3720u,
    0x03539EE3u, 0x049E5961u, 0x01866A68u, 0x064BADEAu, 0x06F877F5u, 0x0135B077u,
    0x042D837Eu, 0x03E044FCu, 0x054A3740u, 0x0287F0C2u, 0x079FC3CBu, 0x00520449u,
    0x00E1DE56u, 0x072C19D4u, 0x02342ADDu, 0x05F9ED5Fu, 0x022EB62Au, 0x05E371A8u,
    0x00FB42A1u, 0x07368523u, 0x07855F3Cu, 0x004898BEu, 0x0550ABB7u, 0x029D6C35u,
    0x04371F89u, 0x03FAD80Bu, 0x06E2EB02u, 0x012F2C80u, 0x019CF69Fu, 0x0651311Du,
    0x03490214u, 0x0484C596u, 0x01A9CF71u, 0x066408F3u, 0x037C3BFAu, 0x04B1FC78u,
    0x04022667u, 0x03CFE1E5u, 0x06D7D2ECu, 0x011A156Eu, 0x07B066D2u, 0x007DA150u,
    0x05659259u, 0x02A855DBu, 0x021B8FC4u, 0x05D64846u, 0x00CE7B4Fu, 0x0703BCCDu,
    0x00D4E7B8u, 0x0719203Au, 0x02011333u, 0x05CCD4B1u, 0x057F0EAEu, 0x02B2C92Cu,
    0x07AAFA25u, 0x00673DA7u, 0x06CD4E1Bu, 0x01008999u, 0x0418BA90u, 0x03D57D12u,
    0x0366A70Du, 0x04AB608Fu, 0x01B35386u, 0x067E9404u,
};
inline uint32_t crcSpanTableOrdered(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kSpanTableOrdered[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// LaneRegistry: generation-counted resource handles for frame-graph passes.
struct HandleLaneRegistry { uint32_t index : 24; uint32_t gen : 10; };
template <typename T>
class LaneRegistry {
public:
    HandleLaneRegistry create(T v) {
        uint32_t i;
        if (!free_.empty()) { i = free_.back(); free_.pop_back(); }
        else { i = static_cast<uint32_t>(items_.size()); items_.emplace_back(); gens_.push_back(1); }
        items_[i] = std::move(v);
        return {i, gens_[i]};
    }
    T* get(HandleLaneRegistry h) { return h.index < items_.size() && gens_[h.index] == h.gen ? &items_[h.index] : nullptr; }
    void destroy(HandleLaneRegistry h) {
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

// BoneSinkMt: ring of formatted log records; oldest overwritten when full.
class BoneSinkMt {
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

// ReplicaRegistry: generation-counted resource handles for frame-graph passes.
struct HandleReplicaRegistry { uint32_t index : 24; uint32_t gen : 10; };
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

// BoneSink: ring of formatted log records; oldest overwritten when full.
class BoneSink {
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
    struct Rec { uint8_t level; uint64_t tick; char sub[16]; char msg[120]; };
    Rec recs_[1024];
    size_t head_ = 0;
    uint64_t tick_ = 0;
};

// SocketVec: 3-component vector helpers.
struct SocketVec { float x, y, z; };
inline SocketVec operator+(SocketVec a, SocketVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline SocketVec operator-(SocketVec a, SocketVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline SocketVec operator*(SocketVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(SocketVec a, SocketVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline SocketVec cross(SocketVec a, SocketVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(SocketVec a) { return std::sqrt(dot(a, a)); }
inline SocketVec normalize(SocketVec a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : SocketVec{0, 0, 0}; }
inline SocketVec lerp(SocketVec a, SocketVec b, float t) { return a + (b - a) * t; }

// ChunkVecPacked: 3-component vector helpers.
struct ChunkVecPacked { float x, y, z; };
inline ChunkVecPacked operator+(ChunkVecPacked a, ChunkVecPacked b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline ChunkVecPacked operator-(ChunkVecPacked a, ChunkVecPacked b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline ChunkVecPacked operator*(ChunkVecPacked a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(ChunkVecPacked a, ChunkVecPacked b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline ChunkVecPacked cross(ChunkVecPacked a, ChunkVecPacked b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(ChunkVecPacked a) { return std::sqrt(dot(a, a)); }
inline ChunkVecPacked normalize(ChunkVecPacked a) { const float l = length(a); return l > 1e-6f ? a * (1.0f / l) : ChunkVecPacked{0, 0, 0}; }
inline ChunkVecPacked lerp(ChunkVecPacked a, ChunkVecPacked b, float t) { return a + (b - a) * t; }

} // namespace ath::render
