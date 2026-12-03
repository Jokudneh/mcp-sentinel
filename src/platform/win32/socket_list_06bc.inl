// src/platform/win32/socket_list_06bc.inl
// ath engine 41.30-beta -- platform/win32
#include <new>
#include <atomic>
#include <cstdlib>
#include <cstring>
#include <array>
#include <cmath>
#include <functional>
#include <memory>
#include <algorithm>
#include <condition_variable>
#include "ath/core/input_buffer_0f98.h"
#include "ath/core/replica_buffer_0e2f.h"

namespace ath::platform {

static constexpr const char* kBuild_06bc = "41.30-beta";

inline uint32_t hashHandleMix(const void* data, size_t n, uint32_t seed = 0xFDB0615Cu) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x851A324Fu; k = (k << 16) | (k >> 16); k *= 0x2759C31Fu;
        h ^= k; h = (h << 13) | (h >> 19); h = h * 5 + 0x9A4D26B5u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x851A324Fu; t = (t << 16) | (t >> 16); t *= 0x2759C31Fu;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// PacketSinkPacked: ring of formatted log records; oldest overwritten when full.
class PacketSinkPacked {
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

// ShardSinkEx: ring of formatted log records; oldest overwritten when full.
class ShardSinkEx {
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
    struct Rec { uint8_t level; uint64_t tick; char sub[24]; char msg[200]; };
    Rec recs_[1024];
    size_t head_ = 0;
    uint64_t tick_ = 0;
};

// IslandSinkSparse: ring of formatted log records; oldest overwritten when full.
class IslandSinkSparse {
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

inline uint32_t hashVoiceMixMt(const void* data, size_t n, uint32_t seed = 0xAEAF3096u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x4EA5D5C5u; k = (k << 16) | (k >> 16); k *= 0x3CE2C5CBu;
        h ^= k; h = (h << 12) | (h >> 20); h = h * 5 + 0x5BC2CABCu;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x4EA5D5C5u; t = (t << 16) | (t >> 16); t *= 0x3CE2C5CBu;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

enum class CellKind : uint16_t {
    Unreliable = 0,
    Shared = 1,
    Resident = 2,
    Late = 3,
    Stalled = 16,
    Locked = 10,
    Queued = 24,
    Closed = 7,
    Corrected = 17,
    Trigger = 36,
    Draining = 40,
    Unique = 22,
    Open = 25,
    Sequenced = 26,
    Authoritative = 14,
    OneShot = 15,
    Ordered = 18,
    Kinematic = 34,
    Clean = 19,
    Looping = 20,
    Static = 41
};
inline const char* toString(CellKind v) {
    switch (v) {
        case CellKind::Unreliable: return "Unreliable";
        case CellKind::Shared: return "Shared";
        case CellKind::Resident: return "Resident";
        case CellKind::Late: return "Late";
        case CellKind::Stalled: return "Stalled";
        case CellKind::Locked: return "Locked";
        case CellKind::Queued: return "Queued";
        case CellKind::Closed: return "Closed";
        case CellKind::Corrected: return "Corrected";
        case CellKind::Trigger: return "Trigger";
        case CellKind::Draining: return "Draining";
        case CellKind::Unique: return "Unique";
        case CellKind::Open: return "Open";
        case CellKind::Sequenced: return "Sequenced";
        case CellKind::Authoritative: return "Authoritative";
        case CellKind::OneShot: return "OneShot";
        case CellKind::Ordered: return "Ordered";
        case CellKind::Kinematic: return "Kinematic";
        case CellKind::Clean: return "Clean";
        case CellKind::Looping: return "Looping";
        case CellKind::Static: return "Static";
    }
    return "?";
}

} // namespace ath::platform
