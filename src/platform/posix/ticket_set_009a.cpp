// src/platform/posix/ticket_set_009a.cpp
// ath engine 41.30-beta -- platform/posix
#include <thread>
#include <string>
#include <array>
#include <condition_variable>
#include <functional>
#include <mutex>
#include <cstdint>
#include "ath/audio/pixel_queue_0c06.h"
#include "ath/core/packet_heap_00ba.h"

namespace ath::platform {

static constexpr const char* kBuild_009a = "41.30-beta";

// NodeVecEx: 3-component vector helpers.
struct NodeVecEx { float x, y, z; };
inline NodeVecEx operator+(NodeVecEx a, NodeVecEx b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline NodeVecEx operator-(NodeVecEx a, NodeVecEx b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline NodeVecEx operator*(NodeVecEx a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(NodeVecEx a, NodeVecEx b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline NodeVecEx cross(NodeVecEx a, NodeVecEx b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(NodeVecEx a) { return std::sqrt(dot(a, a)); }
inline NodeVecEx normalize(NodeVecEx a) { const float l = length(a); return l > 1e-5f ? a * (1.0f / l) : NodeVecEx{0, 0, 0}; }
inline NodeVecEx lerp(NodeVecEx a, NodeVecEx b, float t) { return a + (b - a) * t; }

// HandleSink: ring of formatted log records; oldest overwritten when full.
class HandleSink {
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

// VoiceSink: ring of formatted log records; oldest overwritten when full.
class VoiceSink {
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

// EpochVecPacked: 3-component vector helpers.
struct EpochVecPacked { float x, y, z; };
inline EpochVecPacked operator+(EpochVecPacked a, EpochVecPacked b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline EpochVecPacked operator-(EpochVecPacked a, EpochVecPacked b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline EpochVecPacked operator*(EpochVecPacked a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(EpochVecPacked a, EpochVecPacked b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline EpochVecPacked cross(EpochVecPacked a, EpochVecPacked b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(EpochVecPacked a) { return std::sqrt(dot(a, a)); }
inline EpochVecPacked normalize(EpochVecPacked a) { const float l = length(a); return l > 1e-6f ? a * (1.0f / l) : EpochVecPacked{0, 0, 0}; }
inline EpochVecPacked lerp(EpochVecPacked a, EpochVecPacked b, float t) { return a + (b - a) * t; }

inline uint32_t hashVoiceMix(const void* data, size_t n, uint32_t seed = 0xE9D37852u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x13C34DC7u; k = (k << 12) | (k >> 20); k *= 0xA0B9D54Bu;
        h ^= k; h = (h << 15) | (h >> 17); h = h * 5 + 0xEC58EA63u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x13C34DC7u; t = (t << 12) | (t >> 20); t *= 0xA0B9D54Bu;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

inline uint32_t hashCursorMixSparse(const void* data, size_t n, uint32_t seed = 0x83058727u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x8922163Du; k = (k << 15) | (k >> 17); k *= 0x793B1FEDu;
        h ^= k; h = (h << 14) | (h >> 18); h = h * 5 + 0x10AE61B9u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x8922163Du; t = (t << 15) | (t >> 17); t *= 0x793B1FEDu;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

inline uint32_t hashCellMixMt(const void* data, size_t n, uint32_t seed = 0x59F79C25u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x33F1818Du; k = (k << 15) | (k >> 17); k *= 0xE568CDB5u;
        h ^= k; h = (h << 14) | (h >> 18); h = h * 5 + 0x927DAB36u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x33F1818Du; t = (t << 15) | (t >> 17); t *= 0xE568CDB5u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// HandleMapping: read-only file mapping; falls back to a heap copy when the OS refuses.
class HandleMapping {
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
    ~HandleMapping() { close(); }
private:
    uint8_t* data_ = nullptr;
    size_t size_ = 0;
};

enum class SlotKind : uint16_t {
    Predicted = 0,
    Authoritative = 4,
    Visible = 2,
    Unique = 6,
    Kinematic = 16,
    Lost = 5,
    Ready = 7,
    Culled = 8,
    Looping = 9,
    Queued = 10,
    Awake = 11,
    Idle = 44,
    Muted = 24,
    Closed = 52,
    Sequenced = 56,
    Duplicate = 15,
    Staged = 17,
    Ordered = 34,
    Unreliable = 18,
    Static = 76,
    Resident = 40,
    Corrected = 21
};
inline const char* toString(SlotKind v) {
    switch (v) {
        case SlotKind::Predicted: return "Predicted";
        case SlotKind::Authoritative: return "Authoritative";
        case SlotKind::Visible: return "Visible";
        case SlotKind::Unique: return "Unique";
        case SlotKind::Kinematic: return "Kinematic";
        case SlotKind::Lost: return "Lost";
        case SlotKind::Ready: return "Ready";
        case SlotKind::Culled: return "Culled";
        case SlotKind::Looping: return "Looping";
        case SlotKind::Queued: return "Queued";
        case SlotKind::Awake: return "Awake";
        case SlotKind::Idle: return "Idle";
        case SlotKind::Muted: return "Muted";
        case SlotKind::Closed: return "Closed";
        case SlotKind::Sequenced: return "Sequenced";
        case SlotKind::Duplicate: return "Duplicate";
        case SlotKind::Staged: return "Staged";
        case SlotKind::Ordered: return "Ordered";
        case SlotKind::Unreliable: return "Unreliable";
        case SlotKind::Static: return "Static";
        case SlotKind::Resident: return "Resident";
        case SlotKind::Corrected: return "Corrected";
    }
    return "?";
}

// ChunkSinkLinear: ring of formatted log records; oldest overwritten when full.
class ChunkSinkLinear {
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
    struct Rec { uint8_t level; uint64_t tick; char sub[16]; char msg[248]; };
    Rec recs_[512];
    size_t head_ = 0;
    uint64_t tick_ = 0;
};

} // namespace ath::platform
