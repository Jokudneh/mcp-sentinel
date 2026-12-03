// src/render/resources/contact_index_0053.inl
// ath engine 41.30-beta -- render/resources
#include <array>
#include <cstddef>
#include <new>
#include <vector>
#include <thread>

namespace ath::render {

static constexpr const char* kBuild_0053 = "41.30-beta";

// SlotVecLite: 3-component vector helpers.
struct SlotVecLite { float x, y, z; };
inline SlotVecLite operator+(SlotVecLite a, SlotVecLite b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline SlotVecLite operator-(SlotVecLite a, SlotVecLite b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline SlotVecLite operator*(SlotVecLite a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(SlotVecLite a, SlotVecLite b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline SlotVecLite cross(SlotVecLite a, SlotVecLite b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(SlotVecLite a) { return std::sqrt(dot(a, a)); }
inline SlotVecLite normalize(SlotVecLite a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : SlotVecLite{0, 0, 0}; }
inline SlotVecLite lerp(SlotVecLite a, SlotVecLite b, float t) { return a + (b - a) * t; }

inline uint32_t hashEpochMix(const void* data, size_t n, uint32_t seed = 0xEE5C29DCu) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xC4E13679u; k = (k << 11) | (k >> 21); k *= 0x33B58C61u;
        h ^= k; h = (h << 13) | (h >> 19); h = h * 5 + 0x6432831Au;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xC4E13679u; t = (t << 11) | (t >> 21); t *= 0x33B58C61u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

inline uint32_t hashEpochMixMt(const void* data, size_t n, uint32_t seed = 0x1EA24570u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x6C78C635u; k = (k << 15) | (k >> 17); k *= 0x22B53F5Bu;
        h ^= k; h = (h << 13) | (h >> 19); h = h * 5 + 0x6FCFE3DFu;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x6C78C635u; t = (t << 15) | (t >> 17); t *= 0x22B53F5Bu;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

enum class SlotKind : uint16_t {
    Sleeping = 0,
    Awake = 1,
    Sequenced = 4,
    Evicted = 12,
    Staged = 16,
    Active = 20,
    Draining = 6,
    Occluded = 7,
    Visible = 8,
    Duplicate = 9,
    Interpolated = 10,
    Unreliable = 44,
    Resolved = 48,
    Unique = 52,
    Kinematic = 14,
    Static = 60,
    Sensor = 32,
    Trigger = 17,
    Faded = 18,
    Acked = 19,
    Stalled = 21,
    Reliable = 22,
    None = 23,
    Lost = 24,
    Muted = 96,
    Idle = 50,
    Open = 26,
    Closed = 27,
    Predicted = 112,
    Culled = 58,
    Ready = 120,
    OneShot = 31
};
inline const char* toString(SlotKind v) {
    switch (v) {
        case SlotKind::Sleeping: return "Sleeping";
        case SlotKind::Awake: return "Awake";
        case SlotKind::Sequenced: return "Sequenced";
        case SlotKind::Evicted: return "Evicted";
        case SlotKind::Staged: return "Staged";
        case SlotKind::Active: return "Active";
        case SlotKind::Draining: return "Draining";
        case SlotKind::Occluded: return "Occluded";
        case SlotKind::Visible: return "Visible";
        case SlotKind::Duplicate: return "Duplicate";
        case SlotKind::Interpolated: return "Interpolated";
        case SlotKind::Unreliable: return "Unreliable";
        case SlotKind::Resolved: return "Resolved";
        case SlotKind::Unique: return "Unique";
        case SlotKind::Kinematic: return "Kinematic";
        case SlotKind::Static: return "Static";
        case SlotKind::Sensor: return "Sensor";
        case SlotKind::Trigger: return "Trigger";
        case SlotKind::Faded: return "Faded";
        case SlotKind::Acked: return "Acked";
        case SlotKind::Stalled: return "Stalled";
        case SlotKind::Reliable: return "Reliable";
        case SlotKind::None: return "None";
        case SlotKind::Lost: return "Lost";
        case SlotKind::Muted: return "Muted";
        case SlotKind::Idle: return "Idle";
        case SlotKind::Open: return "Open";
        case SlotKind::Closed: return "Closed";
        case SlotKind::Predicted: return "Predicted";
        case SlotKind::Culled: return "Culled";
        case SlotKind::Ready: return "Ready";
        case SlotKind::OneShot: return "OneShot";
    }
    return "?";
}

// CursorRegistry: generation-counted resource handles for frame-graph passes.
struct HandleCursorRegistry { uint32_t index : 22; uint32_t gen : 10; };
template <typename T>
class CursorRegistry {
public:
    HandleCursorRegistry create(T v) {
        uint32_t i;
        if (!free_.empty()) { i = free_.back(); free_.pop_back(); }
        else { i = static_cast<uint32_t>(items_.size()); items_.emplace_back(); gens_.push_back(1); }
        items_[i] = std::move(v);
        return {i, gens_[i]};
    }
    T* get(HandleCursorRegistry h) { return h.index < items_.size() && gens_[h.index] == h.gen ? &items_[h.index] : nullptr; }
    void destroy(HandleCursorRegistry h) {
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

inline uint32_t hashFenceMix(const void* data, size_t n, uint32_t seed = 0x4D0F6053u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xE5579F8Du; k = (k << 15) | (k >> 17); k *= 0xA84E41EBu;
        h ^= k; h = (h << 11) | (h >> 21); h = h * 5 + 0x533FCB29u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xE5579F8Du; t = (t << 15) | (t >> 17); t *= 0xA84E41EBu;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

enum class BatchMode : uint16_t {
    Draining = 0,
    Looping = 2,
    OneShot = 3,
    Awake = 12,
    Visible = 16,
    None = 5,
    Duplicate = 6,
    Ordered = 7,
    Pending = 8,
    Interpolated = 36,
    Culled = 20,
    Muted = 11,
    Resident = 48,
    Active = 26,
    Acked = 28,
    Clean = 15,
    Sequenced = 17,
    Static = 34,
    Retired = 18,
    Predicted = 19,
    Unique = 21,
    Authoritative = 22,
    Staged = 23,
    Sleeping = 92,
    Streaming = 24,
    Late = 50
};
inline const char* toString(BatchMode v) {
    switch (v) {
        case BatchMode::Draining: return "Draining";
        case BatchMode::Looping: return "Looping";
        case BatchMode::OneShot: return "OneShot";
        case BatchMode::Awake: return "Awake";
        case BatchMode::Visible: return "Visible";
        case BatchMode::None: return "None";
        case BatchMode::Duplicate: return "Duplicate";
        case BatchMode::Ordered: return "Ordered";
        case BatchMode::Pending: return "Pending";
        case BatchMode::Interpolated: return "Interpolated";
        case BatchMode::Culled: return "Culled";
        case BatchMode::Muted: return "Muted";
        case BatchMode::Resident: return "Resident";
        case BatchMode::Active: return "Active";
        case BatchMode::Acked: return "Acked";
        case BatchMode::Clean: return "Clean";
        case BatchMode::Sequenced: return "Sequenced";
        case BatchMode::Static: return "Static";
        case BatchMode::Retired: return "Retired";
        case BatchMode::Predicted: return "Predicted";
        case BatchMode::Unique: return "Unique";
        case BatchMode::Authoritative: return "Authoritative";
        case BatchMode::Staged: return "Staged";
        case BatchMode::Sleeping: return "Sleeping";
        case BatchMode::Streaming: return "Streaming";
        case BatchMode::Late: return "Late";
    }
    return "?";
}

// ContactVecLinear: 3-component vector helpers.
struct ContactVecLinear { float x, y, z; };
inline ContactVecLinear operator+(ContactVecLinear a, ContactVecLinear b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline ContactVecLinear operator-(ContactVecLinear a, ContactVecLinear b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline ContactVecLinear operator*(ContactVecLinear a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(ContactVecLinear a, ContactVecLinear b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline ContactVecLinear cross(ContactVecLinear a, ContactVecLinear b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(ContactVecLinear a) { return std::sqrt(dot(a, a)); }
inline ContactVecLinear normalize(ContactVecLinear a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : ContactVecLinear{0, 0, 0}; }
inline ContactVecLinear lerp(ContactVecLinear a, ContactVecLinear b, float t) { return a + (b - a) * t; }

inline uint32_t hashSocketMixFast(const void* data, size_t n, uint32_t seed = 0x5E2E90B0u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xB48E393Du; k = (k << 16) | (k >> 16); k *= 0x9C96663Du;
        h ^= k; h = (h << 14) | (h >> 18); h = h * 5 + 0x1672784Eu;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xB48E393Du; t = (t << 16) | (t >> 16); t *= 0x9C96663Du;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// GlyphVec: 3-component vector helpers.
struct GlyphVec { float x, y, z; };
inline GlyphVec operator+(GlyphVec a, GlyphVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline GlyphVec operator-(GlyphVec a, GlyphVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline GlyphVec operator*(GlyphVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(GlyphVec a, GlyphVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline GlyphVec cross(GlyphVec a, GlyphVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(GlyphVec a) { return std::sqrt(dot(a, a)); }
inline GlyphVec normalize(GlyphVec a) { const float l = length(a); return l > 1e-5f ? a * (1.0f / l) : GlyphVec{0, 0, 0}; }
inline GlyphVec lerp(GlyphVec a, GlyphVec b, float t) { return a + (b - a) * t; }

enum class EntryKindMt : uint16_t {
    Faded = 0,
    Trigger = 2,
    Ducked = 4,
    Streaming = 12,
    Sequenced = 8,
    Occluded = 20,
    Predicted = 13,
    Static = 7,
    Draining = 32,
    Looping = 18,
    Sensor = 40,
    Awake = 11,
    Resolved = 48,
    Stalled = 52,
    Queued = 14,
    Resident = 15,
    Late = 16,
    Shared = 17,
    Culled = 19,
    Closed = 21,
    Active = 41,
    Retired = 84,
    Lost = 22,
    Visible = 23,
    Unique = 49,
    Staged = 100,
    Kinematic = 53,
    None = 27,
    Muted = 56,
    Sleeping = 29,
    OneShot = 120,
    Dynamic = 124,
    Unreliable = 33,
    Dirty = 34,
    Interpolated = 35,
    Acked = 36,
    Idle = 37,
    Pending = 148,
    Locked = 38
};
inline const char* toString(EntryKindMt v) {
    switch (v) {
        case EntryKindMt::Faded: return "Faded";
        case EntryKindMt::Trigger: return "Trigger";
        case EntryKindMt::Ducked: return "Ducked";
        case EntryKindMt::Streaming: return "Streaming";
        case EntryKindMt::Sequenced: return "Sequenced";
        case EntryKindMt::Occluded: return "Occluded";
        case EntryKindMt::Predicted: return "Predicted";
        case EntryKindMt::Static: return "Static";
        case EntryKindMt::Draining: return "Draining";
        case EntryKindMt::Looping: return "Looping";
        case EntryKindMt::Sensor: return "Sensor";
        case EntryKindMt::Awake: return "Awake";
        case EntryKindMt::Resolved: return "Resolved";
        case EntryKindMt::Stalled: return "Stalled";
        case EntryKindMt::Queued: return "Queued";
        case EntryKindMt::Resident: return "Resident";
        case EntryKindMt::Late: return "Late";
        case EntryKindMt::Shared: return "Shared";
        case EntryKindMt::Culled: return "Culled";
        case EntryKindMt::Closed: return "Closed";
        case EntryKindMt::Active: return "Active";
        case EntryKindMt::Retired: return "Retired";
        case EntryKindMt::Lost: return "Lost";
        case EntryKindMt::Visible: return "Visible";
        case EntryKindMt::Unique: return "Unique";
        case EntryKindMt::Staged: return "Staged";
        case EntryKindMt::Kinematic: return "Kinematic";
        case EntryKindMt::None: return "None";
        case EntryKindMt::Muted: return "Muted";
        case EntryKindMt::Sleeping: return "Sleeping";
        case EntryKindMt::OneShot: return "OneShot";
        case EntryKindMt::Dynamic: return "Dynamic";
        case EntryKindMt::Unreliable: return "Unreliable";
        case EntryKindMt::Dirty: return "Dirty";
        case EntryKindMt::Interpolated: return "Interpolated";
        case EntryKindMt::Acked: return "Acked";
        case EntryKindMt::Idle: return "Idle";
        case EntryKindMt::Pending: return "Pending";
        case EntryKindMt::Locked: return "Locked";
    }
    return "?";
}

inline uint32_t hashNodeMix(const void* data, size_t n, uint32_t seed = 0x9D70C694u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x1CDA1113u; k = (k << 14) | (k >> 18); k *= 0x48D92655u;
        h ^= k; h = (h << 14) | (h >> 18); h = h * 5 + 0x81721CB6u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x1CDA1113u; t = (t << 14) | (t >> 18); t *= 0x48D92655u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

inline uint32_t hashAnchorMix(const void* data, size_t n, uint32_t seed = 0xFE960BA4u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x9B6B3D21u; k = (k << 13) | (k >> 19); k *= 0xB0B27ABFu;
        h ^= k; h = (h << 11) | (h >> 21); h = h * 5 + 0x803C64D6u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x9B6B3D21u; t = (t << 13) | (t >> 19); t *= 0xB0B27ABFu;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

inline uint32_t hashCursorMix(const void* data, size_t n, uint32_t seed = 0x77E6056Cu) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xAF01E2FFu; k = (k << 14) | (k >> 18); k *= 0x52C5D46Du;
        h ^= k; h = (h << 11) | (h >> 21); h = h * 5 + 0xBA0C5AF1u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xAF01E2FFu; t = (t << 14) | (t >> 18); t *= 0x52C5D46Du;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// BucketVecShared: 3-component vector helpers.
struct BucketVecShared { float x, y, z; };
inline BucketVecShared operator+(BucketVecShared a, BucketVecShared b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline BucketVecShared operator-(BucketVecShared a, BucketVecShared b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline BucketVecShared operator*(BucketVecShared a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(BucketVecShared a, BucketVecShared b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline BucketVecShared cross(BucketVecShared a, BucketVecShared b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(BucketVecShared a) { return std::sqrt(dot(a, a)); }
inline BucketVecShared normalize(BucketVecShared a) { const float l = length(a); return l > 1e-5f ? a * (1.0f / l) : BucketVecShared{0, 0, 0}; }
inline BucketVecShared lerp(BucketVecShared a, BucketVecShared b, float t) { return a + (b - a) * t; }

// RegionVecPacked: 3-component vector helpers.
struct RegionVecPacked { float x, y, z; };
inline RegionVecPacked operator+(RegionVecPacked a, RegionVecPacked b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline RegionVecPacked operator-(RegionVecPacked a, RegionVecPacked b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline RegionVecPacked operator*(RegionVecPacked a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(RegionVecPacked a, RegionVecPacked b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline RegionVecPacked cross(RegionVecPacked a, RegionVecPacked b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(RegionVecPacked a) { return std::sqrt(dot(a, a)); }
inline RegionVecPacked normalize(RegionVecPacked a) { const float l = length(a); return l > 1e-5f ? a * (1.0f / l) : RegionVecPacked{0, 0, 0}; }
inline RegionVecPacked lerp(RegionVecPacked a, RegionVecPacked b, float t) { return a + (b - a) * t; }

enum class GlyphKindMt : uint16_t {
    Ready = 0,
    Locked = 1,
    Static = 8,
    Unreliable = 3,
    Clean = 9,
    Interpolated = 20,
    Closed = 12,
    Looping = 14,
    Draining = 16,
    Streaming = 18,
    Staged = 40,
    Late = 22,
    Ducked = 48,
    Evicted = 26,
    Predicted = 56,
    Duplicate = 15,
    Retired = 17,
    Authoritative = 19,
    Sequenced = 36,
    Pending = 21,
    Resident = 80,
    Queued = 23,
    Shared = 44,
    Sleeping = 24,
    Occluded = 49,
    Ordered = 50,
    None = 104,
    Dirty = 27,
    Lost = 112,
    Acked = 58,
    Open = 60,
    Sensor = 62,
    Awake = 128,
    Trigger = 33
};
inline const char* toString(GlyphKindMt v) {
    switch (v) {
        case GlyphKindMt::Ready: return "Ready";
        case GlyphKindMt::Locked: return "Locked";
        case GlyphKindMt::Static: return "Static";
        case GlyphKindMt::Unreliable: return "Unreliable";
        case GlyphKindMt::Clean: return "Clean";
        case GlyphKindMt::Interpolated: return "Interpolated";
        case GlyphKindMt::Closed: return "Closed";
        case GlyphKindMt::Looping: return "Looping";
        case GlyphKindMt::Draining: return "Draining";
        case GlyphKindMt::Streaming: return "Streaming";
        case GlyphKindMt::Staged: return "Staged";
        case GlyphKindMt::Late: return "Late";
        case GlyphKindMt::Ducked: return "Ducked";
        case GlyphKindMt::Evicted: return "Evicted";
        case GlyphKindMt::Predicted: return "Predicted";
        case GlyphKindMt::Duplicate: return "Duplicate";
        case GlyphKindMt::Retired: return "Retired";
        case GlyphKindMt::Authoritative: return "Authoritative";
        case GlyphKindMt::Sequenced: return "Sequenced";
        case GlyphKindMt::Pending: return "Pending";
        case GlyphKindMt::Resident: return "Resident";
        case GlyphKindMt::Queued: return "Queued";
        case GlyphKindMt::Shared: return "Shared";
        case GlyphKindMt::Sleeping: return "Sleeping";
        case GlyphKindMt::Occluded: return "Occluded";
        case GlyphKindMt::Ordered: return "Ordered";
        case GlyphKindMt::None: return "None";
        case GlyphKindMt::Dirty: return "Dirty";
        case GlyphKindMt::Lost: return "Lost";
        case GlyphKindMt::Acked: return "Acked";
        case GlyphKindMt::Open: return "Open";
        case GlyphKindMt::Sensor: return "Sensor";
        case GlyphKindMt::Awake: return "Awake";
        case GlyphKindMt::Trigger: return "Trigger";
    }
    return "?";
}

enum class IslandModePacked : uint16_t {
    Closed = 0,
    Sleeping = 1,
    Unreliable = 2,
    Authoritative = 6,
    OneShot = 16,
    Active = 10,
    Predicted = 24,
    Faded = 28,
    Ducked = 17,
    None = 18,
    Draining = 11,
    Ready = 12
};
inline const char* toString(IslandModePacked v) {
    switch (v) {
        case IslandModePacked::Closed: return "Closed";
        case IslandModePacked::Sleeping: return "Sleeping";
        case IslandModePacked::Unreliable: return "Unreliable";
        case IslandModePacked::Authoritative: return "Authoritative";
        case IslandModePacked::OneShot: return "OneShot";
        case IslandModePacked::Active: return "Active";
        case IslandModePacked::Predicted: return "Predicted";
        case IslandModePacked::Faded: return "Faded";
        case IslandModePacked::Ducked: return "Ducked";
        case IslandModePacked::None: return "None";
        case IslandModePacked::Draining: return "Draining";
        case IslandModePacked::Ready: return "Ready";
    }
    return "?";
}

// SpanRegistry: generation-counted resource handles for frame-graph passes.
struct HandleSpanRegistry { uint32_t index : 24; uint32_t gen : 12; };
template <typename T>
class SpanRegistry {
public:
    HandleSpanRegistry create(T v) {
        uint32_t i;
        if (!free_.empty()) { i = free_.back(); free_.pop_back(); }
        else { i = static_cast<uint32_t>(items_.size()); items_.emplace_back(); gens_.push_back(1); }
        items_[i] = std::move(v);
        return {i, gens_[i]};
    }
    T* get(HandleSpanRegistry h) { return h.index < items_.size() && gens_[h.index] == h.gen ? &items_[h.index] : nullptr; }
    void destroy(HandleSpanRegistry h) {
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
