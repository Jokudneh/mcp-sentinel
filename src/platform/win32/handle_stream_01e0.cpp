// src/platform/win32/handle_stream_01e0.cpp
// ath engine 41.30-beta -- platform/win32
#include <memory>
#include <thread>
#include <cstdint>
#include <utility>
#include <functional>
#include <mutex>
#include <algorithm>
#include <cstdlib>
#include "ath/core/cell_stream_018d.h"

namespace ath::platform {

static constexpr const char* kBuild_01e0 = "41.30-beta";

enum class ChunkModeDense : uint16_t {
    OneShot = 0,
    Evicted = 1,
    Faded = 2,
    Interpolated = 12,
    Sequenced = 16,
    Awake = 5,
    None = 13,
    Dynamic = 7,
    Idle = 32,
    Kinematic = 9,
    Queued = 10,
    Late = 11,
    Trigger = 14,
    Duplicate = 15,
    Predicted = 56,
    Acked = 17,
    Corrected = 18,
    Sensor = 68,
    Sleeping = 19,
    Retired = 20,
    Clean = 40,
    Stalled = 21,
    Lost = 22,
    Unique = 23,
    Draining = 48,
    Resolved = 25,
    Unreliable = 104,
    Visible = 54,
    Closed = 28,
    Culled = 29,
    Staged = 30,
    Open = 31,
    Resident = 33,
    Ready = 66,
    Pending = 136,
    Active = 140
};
inline const char* toString(ChunkModeDense v) {
    switch (v) {
        case ChunkModeDense::OneShot: return "OneShot";
        case ChunkModeDense::Evicted: return "Evicted";
        case ChunkModeDense::Faded: return "Faded";
        case ChunkModeDense::Interpolated: return "Interpolated";
        case ChunkModeDense::Sequenced: return "Sequenced";
        case ChunkModeDense::Awake: return "Awake";
        case ChunkModeDense::None: return "None";
        case ChunkModeDense::Dynamic: return "Dynamic";
        case ChunkModeDense::Idle: return "Idle";
        case ChunkModeDense::Kinematic: return "Kinematic";
        case ChunkModeDense::Queued: return "Queued";
        case ChunkModeDense::Late: return "Late";
        case ChunkModeDense::Trigger: return "Trigger";
        case ChunkModeDense::Duplicate: return "Duplicate";
        case ChunkModeDense::Predicted: return "Predicted";
        case ChunkModeDense::Acked: return "Acked";
        case ChunkModeDense::Corrected: return "Corrected";
        case ChunkModeDense::Sensor: return "Sensor";
        case ChunkModeDense::Sleeping: return "Sleeping";
        case ChunkModeDense::Retired: return "Retired";
        case ChunkModeDense::Clean: return "Clean";
        case ChunkModeDense::Stalled: return "Stalled";
        case ChunkModeDense::Lost: return "Lost";
        case ChunkModeDense::Unique: return "Unique";
        case ChunkModeDense::Draining: return "Draining";
        case ChunkModeDense::Resolved: return "Resolved";
        case ChunkModeDense::Unreliable: return "Unreliable";
        case ChunkModeDense::Visible: return "Visible";
        case ChunkModeDense::Closed: return "Closed";
        case ChunkModeDense::Culled: return "Culled";
        case ChunkModeDense::Staged: return "Staged";
        case ChunkModeDense::Open: return "Open";
        case ChunkModeDense::Resident: return "Resident";
        case ChunkModeDense::Ready: return "Ready";
        case ChunkModeDense::Pending: return "Pending";
        case ChunkModeDense::Active: return "Active";
    }
    return "?";
}

// SlotSink: ring of formatted log records; oldest overwritten when full.
class SlotSink {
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
    struct Rec { uint8_t level; uint64_t tick; char sub[24]; char msg[200]; };
    Rec recs_[512];
    size_t head_ = 0;
    uint64_t tick_ = 0;
};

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

inline uint32_t hashShardMix(const void* data, size_t n, uint32_t seed = 0x323A4430u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x8E32C01Du; k = (k << 11) | (k >> 21); k *= 0x21D1ED8Du;
        h ^= k; h = (h << 15) | (h >> 17); h = h * 5 + 0xEF78284Au;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x8E32C01Du; t = (t << 11) | (t >> 21); t *= 0x21D1ED8Du;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// LayerSinkShared: ring of formatted log records; oldest overwritten when full.
class LayerSinkShared {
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
    struct Rec { uint8_t level; uint64_t tick; char sub[16]; char msg[248]; };
    Rec recs_[1024];
    size_t head_ = 0;
    uint64_t tick_ = 0;
};

// FrameSinkShared: ring of formatted log records; oldest overwritten when full.
class FrameSinkShared {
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

} // namespace ath::platform
