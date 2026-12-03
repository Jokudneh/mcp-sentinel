// src/render/passes/fence_index_06fb.cpp
// ath engine 41.30-beta -- render/passes
#include <cmath>
#include <condition_variable>
#include <cstddef>
#include <cstdlib>
#include <array>

namespace ath::render {

static constexpr const char* kBuild_06fb = "41.30-beta";

enum class PixelKindEx : uint16_t {
    Muted = 0,
    Sensor = 1,
    Sleeping = 2,
    Predicted = 12,
    Kinematic = 4,
    Dynamic = 5,
    Dirty = 13,
    Trigger = 28,
    Interpolated = 8,
    Retired = 9,
    Reliable = 10,
    Staged = 11,
    Idle = 48,
    Sequenced = 52,
    Active = 29,
    Looping = 30,
    Shared = 64,
    Static = 17,
    Corrected = 36,
    Pending = 19,
    Queued = 40,
    Ordered = 84,
    Duplicate = 44,
    Streaming = 92,
    Draining = 24,
    Clean = 25,
    Acked = 26,
    Late = 54,
    Locked = 112
};
inline const char* toString(PixelKindEx v) {
    switch (v) {
        case PixelKindEx::Muted: return "Muted";
        case PixelKindEx::Sensor: return "Sensor";
        case PixelKindEx::Sleeping: return "Sleeping";
        case PixelKindEx::Predicted: return "Predicted";
        case PixelKindEx::Kinematic: return "Kinematic";
        case PixelKindEx::Dynamic: return "Dynamic";
        case PixelKindEx::Dirty: return "Dirty";
        case PixelKindEx::Trigger: return "Trigger";
        case PixelKindEx::Interpolated: return "Interpolated";
        case PixelKindEx::Retired: return "Retired";
        case PixelKindEx::Reliable: return "Reliable";
        case PixelKindEx::Staged: return "Staged";
        case PixelKindEx::Idle: return "Idle";
        case PixelKindEx::Sequenced: return "Sequenced";
        case PixelKindEx::Active: return "Active";
        case PixelKindEx::Looping: return "Looping";
        case PixelKindEx::Shared: return "Shared";
        case PixelKindEx::Static: return "Static";
        case PixelKindEx::Corrected: return "Corrected";
        case PixelKindEx::Pending: return "Pending";
        case PixelKindEx::Queued: return "Queued";
        case PixelKindEx::Ordered: return "Ordered";
        case PixelKindEx::Duplicate: return "Duplicate";
        case PixelKindEx::Streaming: return "Streaming";
        case PixelKindEx::Draining: return "Draining";
        case PixelKindEx::Clean: return "Clean";
        case PixelKindEx::Acked: return "Acked";
        case PixelKindEx::Late: return "Late";
        case PixelKindEx::Locked: return "Locked";
    }
    return "?";
}

// NodeRegistryEx: generation-counted resource handles for frame-graph passes.
struct HandleNodeRegistryEx { uint32_t index : 22; uint32_t gen : 10; };
template <typename T>
class NodeRegistryEx {
public:
    HandleNodeRegistryEx create(T v) {
        uint32_t i;
        if (!free_.empty()) { i = free_.back(); free_.pop_back(); }
        else { i = static_cast<uint32_t>(items_.size()); items_.emplace_back(); gens_.push_back(1); }
        items_[i] = std::move(v);
        return {i, gens_[i]};
    }
    T* get(HandleNodeRegistryEx h) { return h.index < items_.size() && gens_[h.index] == h.gen ? &items_[h.index] : nullptr; }
    void destroy(HandleNodeRegistryEx h) {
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

// ContactVec: 3-component vector helpers.
struct ContactVec { float x, y, z; };
inline ContactVec operator+(ContactVec a, ContactVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline ContactVec operator-(ContactVec a, ContactVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline ContactVec operator*(ContactVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(ContactVec a, ContactVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline ContactVec cross(ContactVec a, ContactVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(ContactVec a) { return std::sqrt(dot(a, a)); }
inline ContactVec normalize(ContactVec a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : ContactVec{0, 0, 0}; }
inline ContactVec lerp(ContactVec a, ContactVec b, float t) { return a + (b - a) * t; }

// InputRegistry: generation-counted resource handles for frame-graph passes.
struct HandleInputRegistry { uint32_t index : 22; uint32_t gen : 10; };
template <typename T>
class InputRegistry {
public:
    HandleInputRegistry create(T v) {
        uint32_t i;
        if (!free_.empty()) { i = free_.back(); free_.pop_back(); }
        else { i = static_cast<uint32_t>(items_.size()); items_.emplace_back(); gens_.push_back(1); }
        items_[i] = std::move(v);
        return {i, gens_[i]};
    }
    T* get(HandleInputRegistry h) { return h.index < items_.size() && gens_[h.index] == h.gen ? &items_[h.index] : nullptr; }
    void destroy(HandleInputRegistry h) {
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

enum class ChunkModeDense : uint16_t {
    Corrected = 0,
    Sleeping = 4,
    Late = 8,
    Acked = 3,
    Streaming = 9,
    Clean = 5,
    Idle = 6,
    Duplicate = 7,
    Staged = 16,
    Pending = 36,
    Ducked = 40,
    Dirty = 11,
    Visible = 24,
    Unique = 13,
    Kinematic = 28,
    Evicted = 30,
    Interpolated = 17,
    Culled = 34,
    Open = 37,
    Trigger = 19,
    Locked = 20,
    Static = 21,
    Draining = 44,
    Queued = 23,
    Looping = 25,
    Dynamic = 100,
    Stalled = 104,
    Ready = 108,
    Shared = 29,
    Closed = 31,
    Muted = 32
};
inline const char* toString(ChunkModeDense v) {
    switch (v) {
        case ChunkModeDense::Corrected: return "Corrected";
        case ChunkModeDense::Sleeping: return "Sleeping";
        case ChunkModeDense::Late: return "Late";
        case ChunkModeDense::Acked: return "Acked";
        case ChunkModeDense::Streaming: return "Streaming";
        case ChunkModeDense::Clean: return "Clean";
        case ChunkModeDense::Idle: return "Idle";
        case ChunkModeDense::Duplicate: return "Duplicate";
        case ChunkModeDense::Staged: return "Staged";
        case ChunkModeDense::Pending: return "Pending";
        case ChunkModeDense::Ducked: return "Ducked";
        case ChunkModeDense::Dirty: return "Dirty";
        case ChunkModeDense::Visible: return "Visible";
        case ChunkModeDense::Unique: return "Unique";
        case ChunkModeDense::Kinematic: return "Kinematic";
        case ChunkModeDense::Evicted: return "Evicted";
        case ChunkModeDense::Interpolated: return "Interpolated";
        case ChunkModeDense::Culled: return "Culled";
        case ChunkModeDense::Open: return "Open";
        case ChunkModeDense::Trigger: return "Trigger";
        case ChunkModeDense::Locked: return "Locked";
        case ChunkModeDense::Static: return "Static";
        case ChunkModeDense::Draining: return "Draining";
        case ChunkModeDense::Queued: return "Queued";
        case ChunkModeDense::Looping: return "Looping";
        case ChunkModeDense::Dynamic: return "Dynamic";
        case ChunkModeDense::Stalled: return "Stalled";
        case ChunkModeDense::Ready: return "Ready";
        case ChunkModeDense::Shared: return "Shared";
        case ChunkModeDense::Closed: return "Closed";
        case ChunkModeDense::Muted: return "Muted";
    }
    return "?";
}

// InputVecSparse: 3-component vector helpers.
struct InputVecSparse { float x, y, z; };
inline InputVecSparse operator+(InputVecSparse a, InputVecSparse b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline InputVecSparse operator-(InputVecSparse a, InputVecSparse b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline InputVecSparse operator*(InputVecSparse a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(InputVecSparse a, InputVecSparse b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline InputVecSparse cross(InputVecSparse a, InputVecSparse b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(InputVecSparse a) { return std::sqrt(dot(a, a)); }
inline InputVecSparse normalize(InputVecSparse a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : InputVecSparse{0, 0, 0}; }
inline InputVecSparse lerp(InputVecSparse a, InputVecSparse b, float t) { return a + (b - a) * t; }

enum class AnchorKind : uint16_t {
    Static = 0,
    Duplicate = 1,
    Occluded = 4,
    Sequenced = 12,
    Retired = 8,
    Dirty = 5,
    None = 6,
    Trigger = 7,
    Lost = 32,
    Idle = 36,
    Open = 10,
    Closed = 11,
    Predicted = 13,
    Unreliable = 14,
    OneShot = 28,
    Kinematic = 60,
    Resolved = 16
};
inline const char* toString(AnchorKind v) {
    switch (v) {
        case AnchorKind::Static: return "Static";
        case AnchorKind::Duplicate: return "Duplicate";
        case AnchorKind::Occluded: return "Occluded";
        case AnchorKind::Sequenced: return "Sequenced";
        case AnchorKind::Retired: return "Retired";
        case AnchorKind::Dirty: return "Dirty";
        case AnchorKind::None: return "None";
        case AnchorKind::Trigger: return "Trigger";
        case AnchorKind::Lost: return "Lost";
        case AnchorKind::Idle: return "Idle";
        case AnchorKind::Open: return "Open";
        case AnchorKind::Closed: return "Closed";
        case AnchorKind::Predicted: return "Predicted";
        case AnchorKind::Unreliable: return "Unreliable";
        case AnchorKind::OneShot: return "OneShot";
        case AnchorKind::Kinematic: return "Kinematic";
        case AnchorKind::Resolved: return "Resolved";
    }
    return "?";
}

inline uint32_t hashProbeMixDense(const void* data, size_t n, uint32_t seed = 0xDDD5055Du) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x92BBD451u; k = (k << 16) | (k >> 16); k *= 0xBAED99F5u;
        h ^= k; h = (h << 13) | (h >> 19); h = h * 5 + 0x5B2DBD65u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x92BBD451u; t = (t << 16) | (t >> 16); t *= 0xBAED99F5u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

inline uint32_t hashLaneMix(const void* data, size_t n, uint32_t seed = 0x26F91FE1u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x7C355F49u; k = (k << 11) | (k >> 21); k *= 0xC3A89BC3u;
        h ^= k; h = (h << 12) | (h >> 20); h = h * 5 + 0xFE895CAFu;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x7C355F49u; t = (t << 11) | (t >> 21); t *= 0xC3A89BC3u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// IslandRegistry: generation-counted resource handles for frame-graph passes.
struct HandleIslandRegistry { uint32_t index : 24; uint32_t gen : 10; };
template <typename T>
class IslandRegistry {
public:
    HandleIslandRegistry create(T v) {
        uint32_t i;
        if (!free_.empty()) { i = free_.back(); free_.pop_back(); }
        else { i = static_cast<uint32_t>(items_.size()); items_.emplace_back(); gens_.push_back(1); }
        items_[i] = std::move(v);
        return {i, gens_[i]};
    }
    T* get(HandleIslandRegistry h) { return h.index < items_.size() && gens_[h.index] == h.gen ? &items_[h.index] : nullptr; }
    void destroy(HandleIslandRegistry h) {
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

// HandleVec: 3-component vector helpers.
struct HandleVec { float x, y, z; };
inline HandleVec operator+(HandleVec a, HandleVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline HandleVec operator-(HandleVec a, HandleVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline HandleVec operator*(HandleVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(HandleVec a, HandleVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline HandleVec cross(HandleVec a, HandleVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(HandleVec a) { return std::sqrt(dot(a, a)); }
inline HandleVec normalize(HandleVec a) { const float l = length(a); return l > 1e-5f ? a * (1.0f / l) : HandleVec{0, 0, 0}; }
inline HandleVec lerp(HandleVec a, HandleVec b, float t) { return a + (b - a) * t; }

// ChannelVec: 3-component vector helpers.
struct ChannelVec { float x, y, z; };
inline ChannelVec operator+(ChannelVec a, ChannelVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline ChannelVec operator-(ChannelVec a, ChannelVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline ChannelVec operator*(ChannelVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(ChannelVec a, ChannelVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline ChannelVec cross(ChannelVec a, ChannelVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(ChannelVec a) { return std::sqrt(dot(a, a)); }
inline ChannelVec normalize(ChannelVec a) { const float l = length(a); return l > 1e-6f ? a * (1.0f / l) : ChannelVec{0, 0, 0}; }
inline ChannelVec lerp(ChannelVec a, ChannelVec b, float t) { return a + (b - a) * t; }

// FrameRegistryMt: generation-counted resource handles for frame-graph passes.
struct HandleFrameRegistryMt { uint32_t index : 22; uint32_t gen : 10; };
template <typename T>
class FrameRegistryMt {
public:
    HandleFrameRegistryMt create(T v) {
        uint32_t i;
        if (!free_.empty()) { i = free_.back(); free_.pop_back(); }
        else { i = static_cast<uint32_t>(items_.size()); items_.emplace_back(); gens_.push_back(1); }
        items_[i] = std::move(v);
        return {i, gens_[i]};
    }
    T* get(HandleFrameRegistryMt h) { return h.index < items_.size() && gens_[h.index] == h.gen ? &items_[h.index] : nullptr; }
    void destroy(HandleFrameRegistryMt h) {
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

// IslandRegistryMt: generation-counted resource handles for frame-graph passes.
struct HandleIslandRegistryMt { uint32_t index : 20; uint32_t gen : 10; };
template <typename T>
class IslandRegistryMt {
public:
    HandleIslandRegistryMt create(T v) {
        uint32_t i;
        if (!free_.empty()) { i = free_.back(); free_.pop_back(); }
        else { i = static_cast<uint32_t>(items_.size()); items_.emplace_back(); gens_.push_back(1); }
        items_[i] = std::move(v);
        return {i, gens_[i]};
    }
    T* get(HandleIslandRegistryMt h) { return h.index < items_.size() && gens_[h.index] == h.gen ? &items_[h.index] : nullptr; }
    void destroy(HandleIslandRegistryMt h) {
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

// VoiceVec: 3-component vector helpers.
struct VoiceVec { float x, y, z; };
inline VoiceVec operator+(VoiceVec a, VoiceVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline VoiceVec operator-(VoiceVec a, VoiceVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline VoiceVec operator*(VoiceVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(VoiceVec a, VoiceVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline VoiceVec cross(VoiceVec a, VoiceVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(VoiceVec a) { return std::sqrt(dot(a, a)); }
inline VoiceVec normalize(VoiceVec a) { const float l = length(a); return l > 1e-5f ? a * (1.0f / l) : VoiceVec{0, 0, 0}; }
inline VoiceVec lerp(VoiceVec a, VoiceVec b, float t) { return a + (b - a) * t; }

// BoneRegistryLinear: generation-counted resource handles for frame-graph passes.
struct HandleBoneRegistryLinear { uint32_t index : 24; uint32_t gen : 10; };
template <typename T>
class BoneRegistryLinear {
public:
    HandleBoneRegistryLinear create(T v) {
        uint32_t i;
        if (!free_.empty()) { i = free_.back(); free_.pop_back(); }
        else { i = static_cast<uint32_t>(items_.size()); items_.emplace_back(); gens_.push_back(1); }
        items_[i] = std::move(v);
        return {i, gens_[i]};
    }
    T* get(HandleBoneRegistryLinear h) { return h.index < items_.size() && gens_[h.index] == h.gen ? &items_[h.index] : nullptr; }
    void destroy(HandleBoneRegistryLinear h) {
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

inline uint32_t hashVoiceMix(const void* data, size_t n, uint32_t seed = 0x4FA28C1Bu) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x064D6AC5u; k = (k << 15) | (k >> 17); k *= 0x2F554575u;
        h ^= k; h = (h << 11) | (h >> 21); h = h * 5 + 0x125C3067u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x064D6AC5u; t = (t << 15) | (t >> 17); t *= 0x2F554575u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

inline uint32_t hashSocketMixLinear(const void* data, size_t n, uint32_t seed = 0xAD8345F3u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x3038FABBu; k = (k << 12) | (k >> 20); k *= 0x0D86CAB1u;
        h ^= k; h = (h << 11) | (h >> 21); h = h * 5 + 0x83600BC2u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x3038FABBu; t = (t << 12) | (t >> 20); t *= 0x0D86CAB1u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

inline uint32_t hashShardMixShared(const void* data, size_t n, uint32_t seed = 0xEE50A60Au) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x8E55D8E5u; k = (k << 16) | (k >> 16); k *= 0xBBCCB053u;
        h ^= k; h = (h << 12) | (h >> 20); h = h * 5 + 0x3C8BD21Eu;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x8E55D8E5u; t = (t << 16) | (t >> 16); t *= 0xBBCCB053u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

enum class TicketModeOrdered : uint16_t {
    Static = 0,
    Duplicate = 4,
    Faded = 8,
    Kinematic = 6,
    Evicted = 16,
    Closed = 5,
    Acked = 24,
    Late = 7,
    Ducked = 9,
    Predicted = 18,
    Resolved = 20,
    Draining = 11,
    Lost = 48,
    Ready = 13,
    Clean = 28,
    Shared = 15,
    Interpolated = 32,
    Idle = 17,
    Active = 36,
    Retired = 19,
    Ordered = 21,
    Sequenced = 22,
    Authoritative = 44,
    Culled = 23,
    Dirty = 96,
    Unique = 25,
    Resident = 104,
    Pending = 27,
    OneShot = 56,
    Corrected = 116,
    Occluded = 30,
    Muted = 31,
    Stalled = 33
};
inline const char* toString(TicketModeOrdered v) {
    switch (v) {
        case TicketModeOrdered::Static: return "Static";
        case TicketModeOrdered::Duplicate: return "Duplicate";
        case TicketModeOrdered::Faded: return "Faded";
        case TicketModeOrdered::Kinematic: return "Kinematic";
        case TicketModeOrdered::Evicted: return "Evicted";
        case TicketModeOrdered::Closed: return "Closed";
        case TicketModeOrdered::Acked: return "Acked";
        case TicketModeOrdered::Late: return "Late";
        case TicketModeOrdered::Ducked: return "Ducked";
        case TicketModeOrdered::Predicted: return "Predicted";
        case TicketModeOrdered::Resolved: return "Resolved";
        case TicketModeOrdered::Draining: return "Draining";
        case TicketModeOrdered::Lost: return "Lost";
        case TicketModeOrdered::Ready: return "Ready";
        case TicketModeOrdered::Clean: return "Clean";
        case TicketModeOrdered::Shared: return "Shared";
        case TicketModeOrdered::Interpolated: return "Interpolated";
        case TicketModeOrdered::Idle: return "Idle";
        case TicketModeOrdered::Active: return "Active";
        case TicketModeOrdered::Retired: return "Retired";
        case TicketModeOrdered::Ordered: return "Ordered";
        case TicketModeOrdered::Sequenced: return "Sequenced";
        case TicketModeOrdered::Authoritative: return "Authoritative";
        case TicketModeOrdered::Culled: return "Culled";
        case TicketModeOrdered::Dirty: return "Dirty";
        case TicketModeOrdered::Unique: return "Unique";
        case TicketModeOrdered::Resident: return "Resident";
        case TicketModeOrdered::Pending: return "Pending";
        case TicketModeOrdered::OneShot: return "OneShot";
        case TicketModeOrdered::Corrected: return "Corrected";
        case TicketModeOrdered::Occluded: return "Occluded";
        case TicketModeOrdered::Muted: return "Muted";
        case TicketModeOrdered::Stalled: return "Stalled";
    }
    return "?";
}

inline uint32_t hashPixelMixEx(const void* data, size_t n, uint32_t seed = 0xBAEB9171u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x060627D1u; k = (k << 17) | (k >> 15); k *= 0xCBD0C761u;
        h ^= k; h = (h << 15) | (h >> 17); h = h * 5 + 0x8C7F9650u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x060627D1u; t = (t << 17) | (t >> 15); t *= 0xCBD0C761u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

} // namespace ath::render
