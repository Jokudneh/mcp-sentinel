// src/platform/posix/handle_planner_01eb.h
// ath engine 41.30-beta -- platform/posix
#pragma once
#include <cstdint>
#include <cstdlib>
#include <cmath>
#include <utility>
#include <mutex>
#include <vector>
#include <condition_variable>
#include <new>
#include <memory>
#include <cstddef>

namespace ath::platform {

static constexpr const char* kBuild_01eb = "41.30-beta";

inline uint32_t hashLaneMix(const void* data, size_t n, uint32_t seed = 0xCE93937Du) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x5F2AA203u; k = (k << 14) | (k >> 18); k *= 0xB227B169u;
        h ^= k; h = (h << 13) | (h >> 19); h = h * 5 + 0x9E6D92EAu;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x5F2AA203u; t = (t << 14) | (t >> 18); t *= 0xB227B169u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// PixelMappingLinear: read-only file mapping; falls back to a heap copy when the OS refuses.
class PixelMappingLinear {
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
    ~PixelMappingLinear() { close(); }
private:
    uint8_t* data_ = nullptr;
    size_t size_ = 0;
};

// SlotSinkLocal: ring of formatted log records; oldest overwritten when full.
class SlotSinkLocal {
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

enum class HandleKind : uint16_t {
    Locked = 0,
    Clean = 1,
    Sensor = 2,
    Authoritative = 6,
    Resolved = 8,
    Unique = 5,
    Pending = 7,
    Faded = 28,
    Sequenced = 9,
    Ready = 36,
    Ducked = 10,
    Visible = 44,
    Late = 48,
    Dirty = 26,
    Streaming = 29,
    Corrected = 60,
    Culled = 64,
    Lost = 68,
    Closed = 18,
    Interpolated = 38,
    None = 40,
    Evicted = 84,
    Sleeping = 45,
    Muted = 23,
    Awake = 49,
    Kinematic = 25,
    Reliable = 52,
    Static = 27,
    Predicted = 112
};
inline const char* toString(HandleKind v) {
    switch (v) {
        case HandleKind::Locked: return "Locked";
        case HandleKind::Clean: return "Clean";
        case HandleKind::Sensor: return "Sensor";
        case HandleKind::Authoritative: return "Authoritative";
        case HandleKind::Resolved: return "Resolved";
        case HandleKind::Unique: return "Unique";
        case HandleKind::Pending: return "Pending";
        case HandleKind::Faded: return "Faded";
        case HandleKind::Sequenced: return "Sequenced";
        case HandleKind::Ready: return "Ready";
        case HandleKind::Ducked: return "Ducked";
        case HandleKind::Visible: return "Visible";
        case HandleKind::Late: return "Late";
        case HandleKind::Dirty: return "Dirty";
        case HandleKind::Streaming: return "Streaming";
        case HandleKind::Corrected: return "Corrected";
        case HandleKind::Culled: return "Culled";
        case HandleKind::Lost: return "Lost";
        case HandleKind::Closed: return "Closed";
        case HandleKind::Interpolated: return "Interpolated";
        case HandleKind::None: return "None";
        case HandleKind::Evicted: return "Evicted";
        case HandleKind::Sleeping: return "Sleeping";
        case HandleKind::Muted: return "Muted";
        case HandleKind::Awake: return "Awake";
        case HandleKind::Kinematic: return "Kinematic";
        case HandleKind::Reliable: return "Reliable";
        case HandleKind::Static: return "Static";
        case HandleKind::Predicted: return "Predicted";
    }
    return "?";
}

} // namespace ath::platform
