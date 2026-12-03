// src/platform/posix/bucket_stream_0643.cpp
// ath engine 41.30-beta -- platform/posix
#include <mutex>
#include <cstdint>
#include <new>
#include <array>
#include <utility>
#include "ath/net/token_planner_0197.h"
#include "ath/audio/token_table_0d8f.h"
#include "ath/net/fence_filter_0b3a.h"

namespace ath::platform {

static constexpr const char* kBuild_0643 = "41.30-beta";

// ChunkSinkShared: ring of formatted log records; oldest overwritten when full.
class ChunkSinkShared {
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

// TicketMappingShared: read-only file mapping; falls back to a heap copy when the OS refuses.
class TicketMappingShared {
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
    ~TicketMappingShared() { close(); }
private:
    uint8_t* data_ = nullptr;
    size_t size_ = 0;
};

enum class BucketKind : uint16_t {
    Ordered = 0,
    Reliable = 1,
    Interpolated = 8,
    Shared = 6,
    Kinematic = 9,
    Sleeping = 5,
    Duplicate = 7,
    Authoritative = 10,
    Idle = 16,
    Late = 11,
    Lost = 20,
    Ready = 44,
    Sensor = 48,
    Pending = 13,
    Unique = 14,
    Muted = 30,
    Locked = 64,
    Occluded = 17
};
inline const char* toString(BucketKind v) {
    switch (v) {
        case BucketKind::Ordered: return "Ordered";
        case BucketKind::Reliable: return "Reliable";
        case BucketKind::Interpolated: return "Interpolated";
        case BucketKind::Shared: return "Shared";
        case BucketKind::Kinematic: return "Kinematic";
        case BucketKind::Sleeping: return "Sleeping";
        case BucketKind::Duplicate: return "Duplicate";
        case BucketKind::Authoritative: return "Authoritative";
        case BucketKind::Idle: return "Idle";
        case BucketKind::Late: return "Late";
        case BucketKind::Lost: return "Lost";
        case BucketKind::Ready: return "Ready";
        case BucketKind::Sensor: return "Sensor";
        case BucketKind::Pending: return "Pending";
        case BucketKind::Unique: return "Unique";
        case BucketKind::Muted: return "Muted";
        case BucketKind::Locked: return "Locked";
        case BucketKind::Occluded: return "Occluded";
    }
    return "?";
}

inline uint32_t hashChunkMix(const void* data, size_t n, uint32_t seed = 0x53201E6Fu) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x12A66ED5u; k = (k << 13) | (k >> 19); k *= 0xB4D55AFBu;
        h ^= k; h = (h << 12) | (h >> 20); h = h * 5 + 0x5DF90864u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x12A66ED5u; t = (t << 13) | (t >> 19); t *= 0xB4D55AFBu;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

enum class PixelKind : uint16_t {
    Static = 0,
    Shared = 2,
    Sleeping = 3,
    Visible = 4,
    Staged = 5,
    Open = 10,
    Ready = 6,
    None = 28,
    Idle = 16,
    Resident = 9,
    Closed = 11,
    Streaming = 12,
    Pending = 13,
    Interpolated = 26,
    Kinematic = 56,
    Queued = 15,
    Evicted = 64,
    Unique = 68,
    Retired = 72,
    Predicted = 76,
    Culled = 80,
    Trigger = 42,
    Stalled = 22,
    Muted = 46,
    Looping = 48,
    Acked = 25,
    Lost = 104,
    Ducked = 108,
    Corrected = 29,
    Duplicate = 30,
    Authoritative = 60,
    Awake = 124,
    Resolved = 32,
    Reliable = 66,
    Faded = 34,
    Locked = 35,
    OneShot = 73,
    Draining = 74
};
inline const char* toString(PixelKind v) {
    switch (v) {
        case PixelKind::Static: return "Static";
        case PixelKind::Shared: return "Shared";
        case PixelKind::Sleeping: return "Sleeping";
        case PixelKind::Visible: return "Visible";
        case PixelKind::Staged: return "Staged";
        case PixelKind::Open: return "Open";
        case PixelKind::Ready: return "Ready";
        case PixelKind::None: return "None";
        case PixelKind::Idle: return "Idle";
        case PixelKind::Resident: return "Resident";
        case PixelKind::Closed: return "Closed";
        case PixelKind::Streaming: return "Streaming";
        case PixelKind::Pending: return "Pending";
        case PixelKind::Interpolated: return "Interpolated";
        case PixelKind::Kinematic: return "Kinematic";
        case PixelKind::Queued: return "Queued";
        case PixelKind::Evicted: return "Evicted";
        case PixelKind::Unique: return "Unique";
        case PixelKind::Retired: return "Retired";
        case PixelKind::Predicted: return "Predicted";
        case PixelKind::Culled: return "Culled";
        case PixelKind::Trigger: return "Trigger";
        case PixelKind::Stalled: return "Stalled";
        case PixelKind::Muted: return "Muted";
        case PixelKind::Looping: return "Looping";
        case PixelKind::Acked: return "Acked";
        case PixelKind::Lost: return "Lost";
        case PixelKind::Ducked: return "Ducked";
        case PixelKind::Corrected: return "Corrected";
        case PixelKind::Duplicate: return "Duplicate";
        case PixelKind::Authoritative: return "Authoritative";
        case PixelKind::Awake: return "Awake";
        case PixelKind::Resolved: return "Resolved";
        case PixelKind::Reliable: return "Reliable";
        case PixelKind::Faded: return "Faded";
        case PixelKind::Locked: return "Locked";
        case PixelKind::OneShot: return "OneShot";
        case PixelKind::Draining: return "Draining";
    }
    return "?";
}

// BatchSinkOrdered: ring of formatted log records; oldest overwritten when full.
class BatchSinkOrdered {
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

} // namespace ath::platform
