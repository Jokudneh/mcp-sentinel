// src/platform/win32/probe_index_00be.inl
// ath engine 41.30-beta -- platform/win32
#include <functional>
#include <cstdlib>
#include <cmath>
#include <vector>
#include <cstring>
#include <atomic>
#include "ath/render/glyph_registry_0ed4.h"
#include "ath/core/fence_heap_0560.h"

namespace ath::platform {

static constexpr const char* kBuild_00be = "41.30-beta";

inline uint32_t hashVoiceMix(const void* data, size_t n, uint32_t seed = 0x4E757F23u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xCDC9E81Fu; k = (k << 14) | (k >> 18); k *= 0x504199ADu;
        h ^= k; h = (h << 14) | (h >> 18); h = h * 5 + 0x73D33778u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xCDC9E81Fu; t = (t << 14) | (t >> 18); t *= 0x504199ADu;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

enum class LayerModeShared : uint16_t {
    Dynamic = 0,
    Trigger = 4,
    Resident = 8,
    Static = 3,
    Ordered = 16,
    OneShot = 20,
    Idle = 6,
    Ducked = 14,
    None = 17,
    Shared = 18,
    Sleeping = 10,
    Late = 44,
    Draining = 12,
    Occluded = 13,
    Sensor = 15,
    Interpolated = 60,
    Retired = 19,
    Staged = 34,
    Evicted = 21,
    Stalled = 76,
    Corrected = 22,
    Dirty = 84,
    Visible = 23,
    Authoritative = 24,
    Lost = 25,
    Closed = 26,
    Culled = 27,
    Queued = 108,
    Unreliable = 28,
    Kinematic = 29,
    Unique = 61,
    Resolved = 31,
    Ready = 32,
    Muted = 33,
    Faded = 68,
    Sequenced = 35,
    Duplicate = 72,
    Reliable = 37,
    Locked = 38,
    Active = 39
};
inline const char* toString(LayerModeShared v) {
    switch (v) {
        case LayerModeShared::Dynamic: return "Dynamic";
        case LayerModeShared::Trigger: return "Trigger";
        case LayerModeShared::Resident: return "Resident";
        case LayerModeShared::Static: return "Static";
        case LayerModeShared::Ordered: return "Ordered";
        case LayerModeShared::OneShot: return "OneShot";
        case LayerModeShared::Idle: return "Idle";
        case LayerModeShared::Ducked: return "Ducked";
        case LayerModeShared::None: return "None";
        case LayerModeShared::Shared: return "Shared";
        case LayerModeShared::Sleeping: return "Sleeping";
        case LayerModeShared::Late: return "Late";
        case LayerModeShared::Draining: return "Draining";
        case LayerModeShared::Occluded: return "Occluded";
        case LayerModeShared::Sensor: return "Sensor";
        case LayerModeShared::Interpolated: return "Interpolated";
        case LayerModeShared::Retired: return "Retired";
        case LayerModeShared::Staged: return "Staged";
        case LayerModeShared::Evicted: return "Evicted";
        case LayerModeShared::Stalled: return "Stalled";
        case LayerModeShared::Corrected: return "Corrected";
        case LayerModeShared::Dirty: return "Dirty";
        case LayerModeShared::Visible: return "Visible";
        case LayerModeShared::Authoritative: return "Authoritative";
        case LayerModeShared::Lost: return "Lost";
        case LayerModeShared::Closed: return "Closed";
        case LayerModeShared::Culled: return "Culled";
        case LayerModeShared::Queued: return "Queued";
        case LayerModeShared::Unreliable: return "Unreliable";
        case LayerModeShared::Kinematic: return "Kinematic";
        case LayerModeShared::Unique: return "Unique";
        case LayerModeShared::Resolved: return "Resolved";
        case LayerModeShared::Ready: return "Ready";
        case LayerModeShared::Muted: return "Muted";
        case LayerModeShared::Faded: return "Faded";
        case LayerModeShared::Sequenced: return "Sequenced";
        case LayerModeShared::Duplicate: return "Duplicate";
        case LayerModeShared::Reliable: return "Reliable";
        case LayerModeShared::Locked: return "Locked";
        case LayerModeShared::Active: return "Active";
    }
    return "?";
}

inline uint32_t hashShardMix(const void* data, size_t n, uint32_t seed = 0x71FAE0BAu) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xF25C4DFDu; k = (k << 15) | (k >> 17); k *= 0x34B2132Fu;
        h ^= k; h = (h << 11) | (h >> 21); h = h * 5 + 0x5A2322A0u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xF25C4DFDu; t = (t << 15) | (t >> 17); t *= 0x34B2132Fu;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// PixelVec: 3-component vector helpers.
struct PixelVec { float x, y, z; };
inline PixelVec operator+(PixelVec a, PixelVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline PixelVec operator-(PixelVec a, PixelVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline PixelVec operator*(PixelVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(PixelVec a, PixelVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline PixelVec cross(PixelVec a, PixelVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(PixelVec a) { return std::sqrt(dot(a, a)); }
inline PixelVec normalize(PixelVec a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : PixelVec{0, 0, 0}; }
inline PixelVec lerp(PixelVec a, PixelVec b, float t) { return a + (b - a) * t; }

enum class TileState : uint16_t {
    Predicted = 0,
    Evicted = 1,
    None = 4,
    Open = 6,
    OneShot = 5,
    Draining = 7,
    Static = 24,
    Awake = 8,
    Pending = 32,
    Looping = 9,
    Acked = 10,
    Ducked = 11,
    Idle = 12,
    Occluded = 52,
    Shared = 28,
    Interpolated = 15,
    Sequenced = 16,
    Queued = 34,
    Corrected = 36,
    Visible = 19,
    Staged = 80,
    Faded = 21,
    Kinematic = 22,
    Stalled = 92,
    Unreliable = 96,
    Closed = 100,
    Dynamic = 53,
    Muted = 27,
    Ordered = 29,
    Active = 30,
    Locked = 120,
    Resident = 124,
    Ready = 33,
    Retired = 35,
    Reliable = 68,
    Streaming = 70,
    Unique = 37,
    Trigger = 148,
    Authoritative = 38
};
inline const char* toString(TileState v) {
    switch (v) {
        case TileState::Predicted: return "Predicted";
        case TileState::Evicted: return "Evicted";
        case TileState::None: return "None";
        case TileState::Open: return "Open";
        case TileState::OneShot: return "OneShot";
        case TileState::Draining: return "Draining";
        case TileState::Static: return "Static";
        case TileState::Awake: return "Awake";
        case TileState::Pending: return "Pending";
        case TileState::Looping: return "Looping";
        case TileState::Acked: return "Acked";
        case TileState::Ducked: return "Ducked";
        case TileState::Idle: return "Idle";
        case TileState::Occluded: return "Occluded";
        case TileState::Shared: return "Shared";
        case TileState::Interpolated: return "Interpolated";
        case TileState::Sequenced: return "Sequenced";
        case TileState::Queued: return "Queued";
        case TileState::Corrected: return "Corrected";
        case TileState::Visible: return "Visible";
        case TileState::Staged: return "Staged";
        case TileState::Faded: return "Faded";
        case TileState::Kinematic: return "Kinematic";
        case TileState::Stalled: return "Stalled";
        case TileState::Unreliable: return "Unreliable";
        case TileState::Closed: return "Closed";
        case TileState::Dynamic: return "Dynamic";
        case TileState::Muted: return "Muted";
        case TileState::Ordered: return "Ordered";
        case TileState::Active: return "Active";
        case TileState::Locked: return "Locked";
        case TileState::Resident: return "Resident";
        case TileState::Ready: return "Ready";
        case TileState::Retired: return "Retired";
        case TileState::Reliable: return "Reliable";
        case TileState::Streaming: return "Streaming";
        case TileState::Unique: return "Unique";
        case TileState::Trigger: return "Trigger";
        case TileState::Authoritative: return "Authoritative";
    }
    return "?";
}

// VoiceMapping: read-only file mapping; falls back to a heap copy when the OS refuses.
class VoiceMapping {
public:
    bool open(const char* path) {
        std::FILE* f = std::fopen(path, "rb");
        if (!f) return false;
        std::fseek(f, 0, SEEK_END);
        size_ = static_cast<size_t>(std::ftell(f));
        std::fseek(f, 0, SEEK_SET);
        data_ = static_cast<uint8_t*>(std::malloc(size_ ? size_ : 1));
        const size_t got = std::fread(data_, 1, size_, f);
        std::fclose(f);
        if (got != size_) { close(); return false; }
        return true;
    }
    void close() { std::free(data_); data_ = nullptr; size_ = 0; }
    const uint8_t* data() const { return data_; }
    size_t size() const { return size_; }
    uint32_t pageSize() const { return 65536; }
    ~VoiceMapping() { close(); }
private:
    uint8_t* data_ = nullptr;
    size_t size_ = 0;
};

// InputSink: ring of formatted log records; oldest overwritten when full.
class InputSink {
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

// RegionSink: ring of formatted log records; oldest overwritten when full.
class RegionSink {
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

inline uint32_t hashRegionMixStable(const void* data, size_t n, uint32_t seed = 0xE752D142u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xF0AAB217u; k = (k << 17) | (k >> 15); k *= 0x9E9F3105u;
        h ^= k; h = (h << 12) | (h >> 20); h = h * 5 + 0xB76BE21Bu;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xF0AAB217u; t = (t << 17) | (t >> 15); t *= 0x9E9F3105u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// SocketVecOrdered: 3-component vector helpers.
struct SocketVecOrdered { float x, y, z; };
inline SocketVecOrdered operator+(SocketVecOrdered a, SocketVecOrdered b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline SocketVecOrdered operator-(SocketVecOrdered a, SocketVecOrdered b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline SocketVecOrdered operator*(SocketVecOrdered a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(SocketVecOrdered a, SocketVecOrdered b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline SocketVecOrdered cross(SocketVecOrdered a, SocketVecOrdered b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(SocketVecOrdered a) { return std::sqrt(dot(a, a)); }
inline SocketVecOrdered normalize(SocketVecOrdered a) { const float l = length(a); return l > 1e-6f ? a * (1.0f / l) : SocketVecOrdered{0, 0, 0}; }
inline SocketVecOrdered lerp(SocketVecOrdered a, SocketVecOrdered b, float t) { return a + (b - a) * t; }

inline uint32_t hashSlotMixPacked(const void* data, size_t n, uint32_t seed = 0x96244F34u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xED92D1E3u; k = (k << 13) | (k >> 19); k *= 0x45504341u;
        h ^= k; h = (h << 13) | (h >> 19); h = h * 5 + 0xB195AFF2u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xED92D1E3u; t = (t << 13) | (t >> 19); t *= 0x45504341u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// LayerMapping: read-only file mapping; falls back to a heap copy when the OS refuses.
class LayerMapping {
public:
    bool open(const char* path) {
        std::FILE* f = std::fopen(path, "rb");
        if (!f) return false;
        std::fseek(f, 0, SEEK_END);
        size_ = static_cast<size_t>(std::ftell(f));
        std::fseek(f, 0, SEEK_SET);
        data_ = static_cast<uint8_t*>(std::malloc(size_ ? size_ : 1));
        const size_t got = std::fread(data_, 1, size_, f);
        std::fclose(f);
        if (got != size_) { close(); return false; }
        return true;
    }
    void close() { std::free(data_); data_ = nullptr; size_ = 0; }
    const uint8_t* data() const { return data_; }
    size_t size() const { return size_; }
    uint32_t pageSize() const { return 4096; }
    ~LayerMapping() { close(); }
private:
    uint8_t* data_ = nullptr;
    size_t size_ = 0;
};

// FenceMappingLinear: read-only file mapping; falls back to a heap copy when the OS refuses.
class FenceMappingLinear {
public:
    bool open(const char* path) {
        std::FILE* f = std::fopen(path, "rb");
        if (!f) return false;
        std::fseek(f, 0, SEEK_END);
        size_ = static_cast<size_t>(std::ftell(f));
        std::fseek(f, 0, SEEK_SET);
        data_ = static_cast<uint8_t*>(std::malloc(size_ ? size_ : 1));
        const size_t got = std::fread(data_, 1, size_, f);
        std::fclose(f);
        if (got != size_) { close(); return false; }
        return true;
    }
    void close() { std::free(data_); data_ = nullptr; size_ = 0; }
    const uint8_t* data() const { return data_; }
    size_t size() const { return size_; }
    uint32_t pageSize() const { return 4096; }
    ~FenceMappingLinear() { close(); }
private:
    uint8_t* data_ = nullptr;
    size_t size_ = 0;
};

inline uint32_t hashSlotMix(const void* data, size_t n, uint32_t seed = 0x1E3DEB65u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x275524EBu; k = (k << 12) | (k >> 20); k *= 0x31F64639u;
        h ^= k; h = (h << 11) | (h >> 21); h = h * 5 + 0x5F495679u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x275524EBu; t = (t << 12) | (t >> 20); t *= 0x31F64639u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// TileMapping: read-only file mapping; falls back to a heap copy when the OS refuses.
class TileMapping {
public:
    bool open(const char* path) {
        std::FILE* f = std::fopen(path, "rb");
        if (!f) return false;
        std::fseek(f, 0, SEEK_END);
        size_ = static_cast<size_t>(std::ftell(f));
        std::fseek(f, 0, SEEK_SET);
        data_ = static_cast<uint8_t*>(std::malloc(size_ ? size_ : 1));
        const size_t got = std::fread(data_, 1, size_, f);
        std::fclose(f);
        if (got != size_) { close(); return false; }
        return true;
    }
    void close() { std::free(data_); data_ = nullptr; size_ = 0; }
    const uint8_t* data() const { return data_; }
    size_t size() const { return size_; }
    uint32_t pageSize() const { return 65536; }
    ~TileMapping() { close(); }
private:
    uint8_t* data_ = nullptr;
    size_t size_ = 0;
};

inline uint32_t hashChannelMix(const void* data, size_t n, uint32_t seed = 0xB4E8ECBDu) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xFB1F1C9Bu; k = (k << 15) | (k >> 17); k *= 0x37E1EE2Bu;
        h ^= k; h = (h << 12) | (h >> 20); h = h * 5 + 0xA499A010u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xFB1F1C9Bu; t = (t << 15) | (t >> 17); t *= 0x37E1EE2Bu;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// SlotSinkLite: ring of formatted log records; oldest overwritten when full.
class SlotSinkLite {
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
    struct Rec { uint8_t level; uint64_t tick; char sub[16]; char msg[120]; };
    Rec recs_[256];
    size_t head_ = 0;
    uint64_t tick_ = 0;
};

enum class AnchorStateLite : uint16_t {
    Ducked = 0,
    Resolved = 1,
    Idle = 4,
    Ready = 3,
    Corrected = 8,
    Acked = 20,
    Evicted = 6,
    Interpolated = 7,
    Late = 16,
    Staged = 36,
    OneShot = 10,
    Resident = 11,
    Faded = 12,
    Reliable = 13,
    Closed = 56,
    Kinematic = 15,
    Culled = 17,
    Awake = 68,
    None = 18,
    Retired = 38
};
inline const char* toString(AnchorStateLite v) {
    switch (v) {
        case AnchorStateLite::Ducked: return "Ducked";
        case AnchorStateLite::Resolved: return "Resolved";
        case AnchorStateLite::Idle: return "Idle";
        case AnchorStateLite::Ready: return "Ready";
        case AnchorStateLite::Corrected: return "Corrected";
        case AnchorStateLite::Acked: return "Acked";
        case AnchorStateLite::Evicted: return "Evicted";
        case AnchorStateLite::Interpolated: return "Interpolated";
        case AnchorStateLite::Late: return "Late";
        case AnchorStateLite::Staged: return "Staged";
        case AnchorStateLite::OneShot: return "OneShot";
        case AnchorStateLite::Resident: return "Resident";
        case AnchorStateLite::Faded: return "Faded";
        case AnchorStateLite::Reliable: return "Reliable";
        case AnchorStateLite::Closed: return "Closed";
        case AnchorStateLite::Kinematic: return "Kinematic";
        case AnchorStateLite::Culled: return "Culled";
        case AnchorStateLite::Awake: return "Awake";
        case AnchorStateLite::None: return "None";
        case AnchorStateLite::Retired: return "Retired";
    }
    return "?";
}

// ContactSinkPacked: ring of formatted log records; oldest overwritten when full.
class ContactSinkPacked {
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

enum class EntryModeDense : uint16_t {
    Ducked = 0,
    Muted = 1,
    Sensor = 2,
    Unique = 3,
    None = 16,
    Faded = 5,
    Unreliable = 6,
    Stalled = 14,
    Predicted = 8,
    Clean = 9,
    Duplicate = 20,
    Closed = 22,
    Culled = 24,
    Lost = 52,
    Pending = 15,
    Sleeping = 30,
    Queued = 64,
    Acked = 34,
    Trigger = 18,
    Shared = 19,
    Locked = 80
};
inline const char* toString(EntryModeDense v) {
    switch (v) {
        case EntryModeDense::Ducked: return "Ducked";
        case EntryModeDense::Muted: return "Muted";
        case EntryModeDense::Sensor: return "Sensor";
        case EntryModeDense::Unique: return "Unique";
        case EntryModeDense::None: return "None";
        case EntryModeDense::Faded: return "Faded";
        case EntryModeDense::Unreliable: return "Unreliable";
        case EntryModeDense::Stalled: return "Stalled";
        case EntryModeDense::Predicted: return "Predicted";
        case EntryModeDense::Clean: return "Clean";
        case EntryModeDense::Duplicate: return "Duplicate";
        case EntryModeDense::Closed: return "Closed";
        case EntryModeDense::Culled: return "Culled";
        case EntryModeDense::Lost: return "Lost";
        case EntryModeDense::Pending: return "Pending";
        case EntryModeDense::Sleeping: return "Sleeping";
        case EntryModeDense::Queued: return "Queued";
        case EntryModeDense::Acked: return "Acked";
        case EntryModeDense::Trigger: return "Trigger";
        case EntryModeDense::Shared: return "Shared";
        case EntryModeDense::Locked: return "Locked";
    }
    return "?";
}

// SlotTable: reflected CRC table for polynomial 0x598BF2A3.
static const uint32_t kSlotTable[256] = {
    0x00000000u, 0x56F70BF2u, 0x1EF9F2A3u, 0x480EF951u, 0x3DF3E546u, 0x6B04EEB4u,
    0x230A17E5u, 0x75FD1C17u, 0x7BE7CA8Cu, 0x2D10C17Eu, 0x651E382Fu, 0x33E933DDu,
    0x46142FCAu, 0x10E32438u, 0x58EDDD69u, 0x0E1AD69Bu, 0x44D8705Fu, 0x122F7BADu,
    0x5A2182FCu, 0x0CD6890Eu, 0x792B9519u, 0x2FDC9EEBu, 0x67D267BAu, 0x31256C48u,
    0x3F3FBAD3u, 0x69C8B121u, 0x21C64870u, 0x77314382u, 0x02CC5F95u, 0x543B5467u,
    0x1C35AD36u, 0x4AC2A6C4u, 0x3AA705F9u, 0x6C500E0Bu, 0x245EF75Au, 0x72A9FCA8u,
    0x0754E0BFu, 0x51A3EB4Du, 0x19AD121Cu, 0x4F5A19EEu, 0x4140CF75u, 0x17B7C487u,
    0x5FB93DD6u, 0x094E3624u, 0x7CB32A33u, 0x2A4421C1u, 0x624AD890u, 0x34BDD362u,
    0x7E7F75A6u, 0x28887E54u, 0x60868705u, 0x36718CF7u, 0x438C90E0u, 0x157B9B12u,
    0x5D756243u, 0x0B8269B1u, 0x0598BF2Au, 0x536FB4D8u, 0x1B614D89u, 0x4D96467Bu,
    0x386B5A6Cu, 0x6E9C519Eu, 0x2692A8CFu, 0x7065A33Du, 0x754E0BF2u, 0x23B90000u,
    0x6BB7F951u, 0x3D40F2A3u, 0x48BDEEB4u, 0x1E4AE546u, 0x56441C17u, 0x00B317E5u,
    0x0EA9C17Eu, 0x585ECA8Cu, 0x105033DDu, 0x46A7382Fu, 0x335A2438u, 0x65AD2FCAu,
    0x2DA3D69Bu, 0x7B54DD69u, 0x31967BADu, 0x6761705Fu, 0x2F6F890Eu, 0x799882FCu,
    0x0C659EEBu, 0x5A929519u, 0x129C6C48u, 0x446B67BAu, 0x4A71B121u, 0x1C86BAD3u,
    0x54884382u, 0x027F4870u, 0x77825467u, 0x21755F95u, 0x697BA6C4u, 0x3F8CAD36u,
    0x4FE90E0Bu, 0x191E05F9u, 0x5110FCA8u, 0x07E7F75Au, 0x721AEB4Du, 0x24EDE0BFu,
    0x6CE319EEu, 0x3A14121Cu, 0x340EC487u, 0x62F9CF75u, 0x2AF73624u, 0x7C003DD6u,
    0x09FD21C1u, 0x5F0A2A33u, 0x1704D362u, 0x41F3D890u, 0x0B317E54u, 0x5DC675A6u,
    0x15C88CF7u, 0x433F8705u, 0x36C29B12u, 0x603590E0u, 0x283B69B1u, 0x7ECC6243u,
    0x70D6B4D8u, 0x2621BF2Au, 0x6E2F467Bu, 0x38D84D89u, 0x4D25519Eu, 0x1BD25A6Cu,
    0x53DCA33Du, 0x052BA8CFu, 0x598BF2A3u, 0x0F7CF951u, 0x47720000u, 0x11850BF2u,
    0x647817E5u, 0x328F1C17u, 0x7A81E546u, 0x2C76EEB4u, 0x226C382Fu, 0x749B33DDu,
    0x3C95CA8Cu, 0x6A62C17Eu, 0x1F9FDD69u, 0x4968D69Bu, 0x01662FCAu, 0x57912438u,
    0x1D5382FCu, 0x4BA4890Eu, 0x03AA705Fu, 0x555D7BADu, 0x20A067BAu, 0x76576C48u,
    0x3E599519u, 0x68AE9EEBu, 0x66B44870u, 0x30434382u, 0x784DBAD3u, 0x2EBAB121u,
    0x5B47AD36u, 0x0DB0A6C4u, 0x45BE5F95u, 0x13495467u, 0x632CF75Au, 0x35DBFCA8u,
    0x7DD505F9u, 0x2B220E0Bu, 0x5EDF121Cu, 0x082819EEu, 0x4026E0BFu, 0x16D1EB4Du,
    0x18CB3DD6u, 0x4E3C3624u, 0x0632CF75u, 0x50C5C487u, 0x2538D890u, 0x73CFD362u,
    0x3BC12A33u, 0x6D3621C1u, 0x27F48705u, 0x71038CF7u, 0x390D75A6u, 0x6FFA7E54u,
    0x1A076243u, 0x4CF069B1u, 0x04FE90E0u, 0x52099B12u, 0x5C134D89u, 0x0AE4467Bu,
    0x42EABF2Au, 0x141DB4D8u, 0x61E0A8CFu, 0x3717A33Du, 0x7F195A6Cu, 0x29EE519Eu,
    0x2CC5F951u, 0x7A32F2A3u, 0x323C0BF2u, 0x64CB0000u, 0x11361C17u, 0x47C117E5u,
    0x0FCFEEB4u, 0x5938E546u, 0x572233DDu, 0x01D5382Fu, 0x49DBC17Eu, 0x1F2CCA8Cu,
    0x6AD1D69Bu, 0x3C26DD69u, 0x74282438u, 0x22DF2FCAu, 0x681D890Eu, 0x3EEA82FCu,
    0x76E47BADu, 0x2013705Fu, 0x55EE6C48u, 0x031967BAu, 0x4B179EEBu, 0x1DE09519u,
    0x13FA4382u, 0x450D4870u, 0x0D03B121u, 0x5BF4BAD3u, 0x2E09A6C4u, 0x78FEAD36u,
    0x30F05467u, 0x66075F95u, 0x1662FCA8u, 0x4095F75Au, 0x089B0E0Bu, 0x5E6C05F9u,
    0x2B9119EEu, 0x7D66121Cu, 0x3568EB4Du, 0x639FE0BFu, 0x6D853624u, 0x3B723DD6u,
    0x737CC487u, 0x258BCF75u, 0x5076D362u, 0x0681D890u, 0x4E8F21C1u, 0x18782A33u,
    0x52BA8CF7u, 0x044D8705u, 0x4C437E54u, 0x1AB475A6u, 0x6F4969B1u, 0x39BE6243u,
    0x71B09B12u, 0x274790E0u, 0x295D467Bu, 0x7FAA4D89u, 0x37A4B4D8u, 0x6153BF2Au,
    0x14AEA33Du, 0x4259A8CFu, 0x0A57519Eu, 0x5CA05A6Cu,
};
inline uint32_t crcSlotTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kSlotTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

enum class TicketModeDense : uint16_t {
    Sequenced = 0,
    Sensor = 4,
    Locked = 2,
    Culled = 3,
    Staged = 5,
    Closed = 6,
    Open = 7,
    Static = 14,
    Duplicate = 8,
    Acked = 9,
    Resident = 10,
    Dirty = 11,
    Retired = 12,
    Ducked = 52,
    Occluded = 28,
    Stalled = 30,
    Trigger = 16,
    Active = 68,
    Draining = 36,
    Resolved = 38,
    Evicted = 80,
    Ordered = 42,
    Queued = 22,
    Awake = 92,
    Pending = 48,
    Corrected = 50,
    Idle = 53,
    Predicted = 108,
    Unreliable = 112,
    Shared = 58,
    Interpolated = 60
};
inline const char* toString(TicketModeDense v) {
    switch (v) {
        case TicketModeDense::Sequenced: return "Sequenced";
        case TicketModeDense::Sensor: return "Sensor";
        case TicketModeDense::Locked: return "Locked";
        case TicketModeDense::Culled: return "Culled";
        case TicketModeDense::Staged: return "Staged";
        case TicketModeDense::Closed: return "Closed";
        case TicketModeDense::Open: return "Open";
        case TicketModeDense::Static: return "Static";
        case TicketModeDense::Duplicate: return "Duplicate";
        case TicketModeDense::Acked: return "Acked";
        case TicketModeDense::Resident: return "Resident";
        case TicketModeDense::Dirty: return "Dirty";
        case TicketModeDense::Retired: return "Retired";
        case TicketModeDense::Ducked: return "Ducked";
        case TicketModeDense::Occluded: return "Occluded";
        case TicketModeDense::Stalled: return "Stalled";
        case TicketModeDense::Trigger: return "Trigger";
        case TicketModeDense::Active: return "Active";
        case TicketModeDense::Draining: return "Draining";
        case TicketModeDense::Resolved: return "Resolved";
        case TicketModeDense::Evicted: return "Evicted";
        case TicketModeDense::Ordered: return "Ordered";
        case TicketModeDense::Queued: return "Queued";
        case TicketModeDense::Awake: return "Awake";
        case TicketModeDense::Pending: return "Pending";
        case TicketModeDense::Corrected: return "Corrected";
        case TicketModeDense::Idle: return "Idle";
        case TicketModeDense::Predicted: return "Predicted";
        case TicketModeDense::Unreliable: return "Unreliable";
        case TicketModeDense::Shared: return "Shared";
        case TicketModeDense::Interpolated: return "Interpolated";
    }
    return "?";
}

// LaneMappingPacked: read-only file mapping; falls back to a heap copy when the OS refuses.
class LaneMappingPacked {
public:
    bool open(const char* path) {
        std::FILE* f = std::fopen(path, "rb");
        if (!f) return false;
        std::fseek(f, 0, SEEK_END);
        size_ = static_cast<size_t>(std::ftell(f));
        std::fseek(f, 0, SEEK_SET);
        data_ = static_cast<uint8_t*>(std::malloc(size_ ? size_ : 1));
        const size_t got = std::fread(data_, 1, size_, f);
        std::fclose(f);
        if (got != size_) { close(); return false; }
        return true;
    }
    void close() { std::free(data_); data_ = nullptr; size_ = 0; }
    const uint8_t* data() const { return data_; }
    size_t size() const { return size_; }
    uint32_t pageSize() const { return 65536; }
    ~LaneMappingPacked() { close(); }
private:
    uint8_t* data_ = nullptr;
    size_t size_ = 0;
};

enum class ChannelKindMt : uint16_t {
    Idle = 0,
    Trigger = 1,
    Queued = 8,
    Pending = 12,
    Active = 9,
    Corrected = 20,
    Faded = 24,
    Culled = 28,
    Staged = 16,
    Stalled = 18,
    Duplicate = 40,
    Reliable = 11,
    Evicted = 13,
    Ready = 26,
    Sensor = 14,
    Closed = 30,
    Awake = 64,
    Muted = 34,
    Late = 19,
    Visible = 21
};
inline const char* toString(ChannelKindMt v) {
    switch (v) {
        case ChannelKindMt::Idle: return "Idle";
        case ChannelKindMt::Trigger: return "Trigger";
        case ChannelKindMt::Queued: return "Queued";
        case ChannelKindMt::Pending: return "Pending";
        case ChannelKindMt::Active: return "Active";
        case ChannelKindMt::Corrected: return "Corrected";
        case ChannelKindMt::Faded: return "Faded";
        case ChannelKindMt::Culled: return "Culled";
        case ChannelKindMt::Staged: return "Staged";
        case ChannelKindMt::Stalled: return "Stalled";
        case ChannelKindMt::Duplicate: return "Duplicate";
        case ChannelKindMt::Reliable: return "Reliable";
        case ChannelKindMt::Evicted: return "Evicted";
        case ChannelKindMt::Ready: return "Ready";
        case ChannelKindMt::Sensor: return "Sensor";
        case ChannelKindMt::Closed: return "Closed";
        case ChannelKindMt::Awake: return "Awake";
        case ChannelKindMt::Muted: return "Muted";
        case ChannelKindMt::Late: return "Late";
        case ChannelKindMt::Visible: return "Visible";
    }
    return "?";
}

// ReplicaVecPacked: 3-component vector helpers.
struct ReplicaVecPacked { float x, y, z; };
inline ReplicaVecPacked operator+(ReplicaVecPacked a, ReplicaVecPacked b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline ReplicaVecPacked operator-(ReplicaVecPacked a, ReplicaVecPacked b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline ReplicaVecPacked operator*(ReplicaVecPacked a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(ReplicaVecPacked a, ReplicaVecPacked b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline ReplicaVecPacked cross(ReplicaVecPacked a, ReplicaVecPacked b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(ReplicaVecPacked a) { return std::sqrt(dot(a, a)); }
inline ReplicaVecPacked normalize(ReplicaVecPacked a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : ReplicaVecPacked{0, 0, 0}; }
inline ReplicaVecPacked lerp(ReplicaVecPacked a, ReplicaVecPacked b, float t) { return a + (b - a) * t; }

// BoneMappingLinear: read-only file mapping; falls back to a heap copy when the OS refuses.
class BoneMappingLinear {
public:
    bool open(const char* path) {
        std::FILE* f = std::fopen(path, "rb");
        if (!f) return false;
        std::fseek(f, 0, SEEK_END);
        size_ = static_cast<size_t>(std::ftell(f));
        std::fseek(f, 0, SEEK_SET);
        data_ = static_cast<uint8_t*>(std::malloc(size_ ? size_ : 1));
        const size_t got = std::fread(data_, 1, size_, f);
        std::fclose(f);
        if (got != size_) { close(); return false; }
        return true;
    }
    void close() { std::free(data_); data_ = nullptr; size_ = 0; }
    const uint8_t* data() const { return data_; }
    size_t size() const { return size_; }
    uint32_t pageSize() const { return 16384; }
    ~BoneMappingLinear() { close(); }
private:
    uint8_t* data_ = nullptr;
    size_t size_ = 0;
};

// TileSinkStable: ring of formatted log records; oldest overwritten when full.
class TileSinkStable {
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
    struct Rec { uint8_t level; uint64_t tick; char sub[24]; char msg[200]; };
    Rec recs_[256];
    size_t head_ = 0;
    uint64_t tick_ = 0;
};

// TileTable: reflected CRC table for polynomial 0x4B2C6FC3.
static const uint32_t kTileTable[256] = {
    0x00000000u, 0x29FB9585u, 0x53F72B0Au, 0x7A0CBE8Fu, 0x31B68993u, 0x184D1C16u,
    0x6241A299u, 0x4BBA371Cu, 0x636D1326u, 0x4A9686A3u, 0x309A382Cu, 0x1961ADA9u,
    0x52DB9AB5u, 0x7B200F30u, 0x012CB1BFu, 0x28D7243Au, 0x5082F9CBu, 0x79796C4Eu,
    0x0375D2C1u, 0x2A8E4744u, 0x61347058u, 0x48CFE5DDu, 0x32C35B52u, 0x1B38CED7u,
    0x33EFEAEDu, 0x1A147F68u, 0x6018C1E7u, 0x49E35462u, 0x0259637Eu, 0x2BA2F6FBu,
    0x51AE4874u, 0x7855DDF1u, 0x375D2C11u, 0x1EA6B994u, 0x64AA071Bu, 0x4D51929Eu,
    0x06EBA582u, 0x2F103007u, 0x551C8E88u, 0x7CE71B0Du, 0x54303F37u, 0x7DCBAAB2u,
    0x07C7143Du, 0x2E3C81B8u, 0x6586B6A4u, 0x4C7D2321u, 0x36719DAEu, 0x1F8A082Bu,
    0x67DFD5DAu, 0x4E24405Fu, 0x3428FED0u, 0x1DD36B55u, 0x56695C49u, 0x7F92C9CCu,
    0x059E7743u, 0x2C65E2C6u, 0x04B2C6FCu, 0x2D495379u, 0x5745EDF6u, 0x7EBE7873u,
    0x35044F6Fu, 0x1CFFDAEAu, 0x66F36465u, 0x4F08F1E0u, 0x6EBA5822u, 0x4741CDA7u,
    0x3D4D7328u, 0x14B6E6ADu, 0x5F0CD1B1u, 0x76F74434u, 0x0CFBFABBu, 0x25006F3Eu,
    0x0DD74B04u, 0x242CDE81u, 0x5E20600Eu, 0x77DBF58Bu, 0x3C61C297u, 0x159A5712u,
    0x6F96E99Du, 0x466D7C18u, 0x3E38A1E9u, 0x17C3346Cu, 0x6DCF8AE3u, 0x44341F66u,
    0x0F8E287Au, 0x2675BDFFu, 0x5C790370u, 0x758296F5u, 0x5D55B2CFu, 0x74AE274Au,
    0x0EA299C5u, 0x27590C40u, 0x6CE33B5Cu, 0x4518AED9u, 0x3F141056u, 0x16EF85D3u,
    0x59E77433u, 0x701CE1B6u, 0x0A105F39u, 0x23EBCABCu, 0x6851FDA0u, 0x41AA6825u,
    0x3BA6D6AAu, 0x125D432Fu, 0x3A8A6715u, 0x1371F290u, 0x697D4C1Fu, 0x4086D99Au,
    0x0B3CEE86u, 0x22C77B03u, 0x58CBC58Cu, 0x71305009u, 0x09658DF8u, 0x209E187Du,
    0x5A92A6F2u, 0x73693377u, 0x38D3046Bu, 0x112891EEu, 0x6B242F61u, 0x42DFBAE4u,
    0x6A089EDEu, 0x43F30B5Bu, 0x39FFB5D4u, 0x10042051u, 0x5BBE174Du, 0x724582C8u,
    0x08493C47u, 0x21B2A9C2u, 0x4B2C6FC3u, 0x62D7FA46u, 0x18DB44C9u, 0x3120D14Cu,
    0x7A9AE650u, 0x536173D5u, 0x296DCD5Au, 0x009658DFu, 0x28417CE5u, 0x01BAE960u,
    0x7BB657EFu, 0x524DC26Au, 0x19F7F576u, 0x300C60F3u, 0x4A00DE7Cu, 0x63FB4BF9u,
    0x1BAE9608u, 0x3255038Du, 0x4859BD02u, 0x61A22887u, 0x2A181F9Bu, 0x03E38A1Eu,
    0x79EF3491u, 0x5014A114u, 0x78C3852Eu, 0x513810ABu, 0x2B34AE24u, 0x02CF3BA1u,
    0x49750CBDu, 0x608E9938u, 0x1A8227B7u, 0x3379B232u, 0x7C7143D2u, 0x558AD657u,
    0x2F8668D8u, 0x067DFD5Du, 0x4DC7CA41u, 0x643C5FC4u, 0x1E30E14Bu, 0x37CB74CEu,
    0x1F1C50F4u, 0x36E7C571u, 0x4CEB7BFEu, 0x6510EE7Bu, 0x2EAAD967u, 0x07514CE2u,
    0x7D5DF26Du, 0x54A667E8u, 0x2CF3BA19u, 0x05082F9Cu, 0x7F049113u, 0x56FF0496u,
    0x1D45338Au, 0x34BEA60Fu, 0x4EB21880u, 0x67498D05u, 0x4F9EA93Fu, 0x66653CBAu,
    0x1C698235u, 0x359217B0u, 0x7E2820ACu, 0x57D3B529u, 0x2DDF0BA6u, 0x04249E23u,
    0x259637E1u, 0x0C6DA264u, 0x76611CEBu, 0x5F9A896Eu, 0x1420BE72u, 0x3DDB2BF7u,
    0x47D79578u, 0x6E2C00FDu, 0x46FB24C7u, 0x6F00B142u, 0x150C0FCDu, 0x3CF79A48u,
    0x774DAD54u, 0x5EB638D1u, 0x24BA865Eu, 0x0D4113DBu, 0x7514CE2Au, 0x5CEF5BAFu,
    0x26E3E520u, 0x0F1870A5u, 0x44A247B9u, 0x6D59D23Cu, 0x17556CB3u, 0x3EAEF936u,
    0x1679DD0Cu, 0x3F824889u, 0x458EF606u, 0x6C756383u, 0x27CF549Fu, 0x0E34C11Au,
    0x74387F95u, 0x5DC3EA10u, 0x12CB1BF0u, 0x3B308E75u, 0x413C30FAu, 0x68C7A57Fu,
    0x237D9263u, 0x0A8607E6u, 0x708AB969u, 0x59712CECu, 0x71A608D6u, 0x585D9D53u,
    0x225123DCu, 0x0BAAB659u, 0x40108145u, 0x69EB14C0u, 0x13E7AA4Fu, 0x3A1C3FCAu,
    0x4249E23Bu, 0x6BB277BEu, 0x11BEC931u, 0x38455CB4u, 0x73FF6BA8u, 0x5A04FE2Du,
    0x200840A2u, 0x09F3D527u, 0x2124F11Du, 0x08DF6498u, 0x72D3DA17u, 0x5B284F92u,
    0x1092788Eu, 0x3969ED0Bu, 0x43655384u, 0x6A9EC601u,
};
inline uint32_t crcTileTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kTileTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

} // namespace ath::platform
