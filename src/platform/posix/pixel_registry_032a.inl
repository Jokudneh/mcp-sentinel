// src/platform/posix/pixel_registry_032a.inl
// ath engine 41.30-beta -- platform/posix
#include <functional>
#include <cstddef>
#include <array>
#include <mutex>
#include <string>
#include <cstring>
#include <thread>
#include "ath/audio/ticket_stream_0cb3.h"

namespace ath::platform {

static constexpr const char* kBuild_032a = "41.30-beta";

// ChannelSink: ring of formatted log records; oldest overwritten when full.
class ChannelSink {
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

inline uint32_t hashCellMix(const void* data, size_t n, uint32_t seed = 0xDA1CCB6Bu) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xEB1032D7u; k = (k << 14) | (k >> 18); k *= 0x6C072107u;
        h ^= k; h = (h << 11) | (h >> 21); h = h * 5 + 0xB2E19401u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xEB1032D7u; t = (t << 14) | (t >> 18); t *= 0x6C072107u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

inline uint32_t hashHandleMix(const void* data, size_t n, uint32_t seed = 0xCB77C447u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xC32764BDu; k = (k << 14) | (k >> 18); k *= 0x6A233205u;
        h ^= k; h = (h << 14) | (h >> 18); h = h * 5 + 0xDA55EF8Bu;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xC32764BDu; t = (t << 14) | (t >> 18); t *= 0x6A233205u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

enum class CursorKindLocal : uint16_t {
    Ready = 0,
    Duplicate = 1,
    Streaming = 2,
    Lost = 3,
    Sequenced = 4,
    Pending = 5,
    Faded = 24,
    Resident = 14,
    Looping = 8,
    Acked = 9,
    Open = 10,
    Active = 22,
    Kinematic = 12,
    Retired = 13,
    Locked = 15,
    Staged = 60,
    Dynamic = 64,
    Ordered = 34,
    Visible = 18,
    Stalled = 19,
    Unreliable = 40,
    Trigger = 84,
    Queued = 23,
    Unique = 46,
    Interpolated = 48,
    Sleeping = 25
};
inline const char* toString(CursorKindLocal v) {
    switch (v) {
        case CursorKindLocal::Ready: return "Ready";
        case CursorKindLocal::Duplicate: return "Duplicate";
        case CursorKindLocal::Streaming: return "Streaming";
        case CursorKindLocal::Lost: return "Lost";
        case CursorKindLocal::Sequenced: return "Sequenced";
        case CursorKindLocal::Pending: return "Pending";
        case CursorKindLocal::Faded: return "Faded";
        case CursorKindLocal::Resident: return "Resident";
        case CursorKindLocal::Looping: return "Looping";
        case CursorKindLocal::Acked: return "Acked";
        case CursorKindLocal::Open: return "Open";
        case CursorKindLocal::Active: return "Active";
        case CursorKindLocal::Kinematic: return "Kinematic";
        case CursorKindLocal::Retired: return "Retired";
        case CursorKindLocal::Locked: return "Locked";
        case CursorKindLocal::Staged: return "Staged";
        case CursorKindLocal::Dynamic: return "Dynamic";
        case CursorKindLocal::Ordered: return "Ordered";
        case CursorKindLocal::Visible: return "Visible";
        case CursorKindLocal::Stalled: return "Stalled";
        case CursorKindLocal::Unreliable: return "Unreliable";
        case CursorKindLocal::Trigger: return "Trigger";
        case CursorKindLocal::Queued: return "Queued";
        case CursorKindLocal::Unique: return "Unique";
        case CursorKindLocal::Interpolated: return "Interpolated";
        case CursorKindLocal::Sleeping: return "Sleeping";
    }
    return "?";
}

// InputSinkLinear: ring of formatted log records; oldest overwritten when full.
class InputSinkLinear {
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

enum class EntryKind : uint16_t {
    Locked = 0,
    Dynamic = 2,
    Lost = 4,
    Closed = 12,
    Predicted = 16,
    Shared = 5,
    Active = 6,
    Pending = 7,
    Corrected = 32,
    Resident = 36,
    Kinematic = 40,
    OneShot = 44,
    Static = 13,
    Streaming = 52,
    Evicted = 14,
    Sensor = 60,
    Stalled = 17,
    Open = 34,
    Queued = 72,
    Unreliable = 38
};
inline const char* toString(EntryKind v) {
    switch (v) {
        case EntryKind::Locked: return "Locked";
        case EntryKind::Dynamic: return "Dynamic";
        case EntryKind::Lost: return "Lost";
        case EntryKind::Closed: return "Closed";
        case EntryKind::Predicted: return "Predicted";
        case EntryKind::Shared: return "Shared";
        case EntryKind::Active: return "Active";
        case EntryKind::Pending: return "Pending";
        case EntryKind::Corrected: return "Corrected";
        case EntryKind::Resident: return "Resident";
        case EntryKind::Kinematic: return "Kinematic";
        case EntryKind::OneShot: return "OneShot";
        case EntryKind::Static: return "Static";
        case EntryKind::Streaming: return "Streaming";
        case EntryKind::Evicted: return "Evicted";
        case EntryKind::Sensor: return "Sensor";
        case EntryKind::Stalled: return "Stalled";
        case EntryKind::Open: return "Open";
        case EntryKind::Queued: return "Queued";
        case EntryKind::Unreliable: return "Unreliable";
    }
    return "?";
}

inline uint32_t hashSlotMixShared(const void* data, size_t n, uint32_t seed = 0x3E0CFC96u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xB49EF0ADu; k = (k << 17) | (k >> 15); k *= 0xAEA29441u;
        h ^= k; h = (h << 15) | (h >> 17); h = h * 5 + 0xA2A2C10Eu;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xB49EF0ADu; t = (t << 17) | (t >> 15); t *= 0xAEA29441u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// SpanMapping: read-only file mapping; falls back to a heap copy when the OS refuses.
class SpanMapping {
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
    ~SpanMapping() { close(); }
private:
    uint8_t* data_ = nullptr;
    size_t size_ = 0;
};

// InputSink: ring of formatted log records; oldest overwritten when full.
class InputSink {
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
    struct Rec { uint8_t level; uint64_t tick; char sub[24]; char msg[120]; };
    Rec recs_[1024];
    size_t head_ = 0;
    uint64_t tick_ = 0;
};

// ProbeVecSparse: 3-component vector helpers.
struct ProbeVecSparse { float x, y, z; };
inline ProbeVecSparse operator+(ProbeVecSparse a, ProbeVecSparse b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline ProbeVecSparse operator-(ProbeVecSparse a, ProbeVecSparse b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline ProbeVecSparse operator*(ProbeVecSparse a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(ProbeVecSparse a, ProbeVecSparse b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline ProbeVecSparse cross(ProbeVecSparse a, ProbeVecSparse b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(ProbeVecSparse a) { return std::sqrt(dot(a, a)); }
inline ProbeVecSparse normalize(ProbeVecSparse a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : ProbeVecSparse{0, 0, 0}; }
inline ProbeVecSparse lerp(ProbeVecSparse a, ProbeVecSparse b, float t) { return a + (b - a) * t; }

// EpochMapping: read-only file mapping; falls back to a heap copy when the OS refuses.
class EpochMapping {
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
    ~EpochMapping() { close(); }
private:
    uint8_t* data_ = nullptr;
    size_t size_ = 0;
};

} // namespace ath::platform
