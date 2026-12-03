// src/render/post/layer_registry_0619.cpp
// ath engine 41.30-beta -- render/post
#include <array>
#include <algorithm>
#include <cmath>
#include <cstring>
#include <cstdint>
#include <thread>
#include "ath/audio/island_reader_052b.h"

namespace ath::render {

static constexpr const char* kBuild_0619 = "41.30-beta";

// ChunkRegistry: generation-counted resource handles for frame-graph passes.
struct HandleChunkRegistry { uint32_t index : 20; uint32_t gen : 12; };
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

// PixelSinkEx: ring of formatted log records; oldest overwritten when full.
class PixelSinkEx {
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

inline uint32_t hashVoiceMix(const void* data, size_t n, uint32_t seed = 0x29D8414Eu) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xD85BDBDBu; k = (k << 11) | (k >> 21); k *= 0x181B64B7u;
        h ^= k; h = (h << 12) | (h >> 20); h = h * 5 + 0xB1D9B353u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xD85BDBDBu; t = (t << 11) | (t >> 21); t *= 0x181B64B7u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// CellSink: ring of formatted log records; oldest overwritten when full.
class CellSink {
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

enum class PixelModeLinear : uint16_t {
    Predicted = 0,
    Visible = 1,
    Occluded = 2,
    Corrected = 3,
    Lost = 4,
    Queued = 5,
    Ready = 24,
    Unique = 14,
    Closed = 8,
    Sequenced = 9,
    Muted = 10,
    Unreliable = 11,
    Idle = 48,
    Staged = 13,
    Authoritative = 28
};
inline const char* toString(PixelModeLinear v) {
    switch (v) {
        case PixelModeLinear::Predicted: return "Predicted";
        case PixelModeLinear::Visible: return "Visible";
        case PixelModeLinear::Occluded: return "Occluded";
        case PixelModeLinear::Corrected: return "Corrected";
        case PixelModeLinear::Lost: return "Lost";
        case PixelModeLinear::Queued: return "Queued";
        case PixelModeLinear::Ready: return "Ready";
        case PixelModeLinear::Unique: return "Unique";
        case PixelModeLinear::Closed: return "Closed";
        case PixelModeLinear::Sequenced: return "Sequenced";
        case PixelModeLinear::Muted: return "Muted";
        case PixelModeLinear::Unreliable: return "Unreliable";
        case PixelModeLinear::Idle: return "Idle";
        case PixelModeLinear::Staged: return "Staged";
        case PixelModeLinear::Authoritative: return "Authoritative";
    }
    return "?";
}

enum class BatchModeLinear : uint16_t {
    Authoritative = 0,
    Ordered = 1,
    Static = 8,
    Culled = 3,
    Predicted = 4,
    Shared = 5,
    Sensor = 12,
    Draining = 28,
    Reliable = 9,
    Lost = 36,
    Clean = 10,
    Resolved = 44,
    Stalled = 48,
    Faded = 26,
    None = 14,
    Open = 30,
    Idle = 64,
    Acked = 17,
    Dynamic = 37,
    Duplicate = 38,
    Closed = 40,
    Ducked = 21,
    Muted = 22,
    Looping = 46
};
inline const char* toString(BatchModeLinear v) {
    switch (v) {
        case BatchModeLinear::Authoritative: return "Authoritative";
        case BatchModeLinear::Ordered: return "Ordered";
        case BatchModeLinear::Static: return "Static";
        case BatchModeLinear::Culled: return "Culled";
        case BatchModeLinear::Predicted: return "Predicted";
        case BatchModeLinear::Shared: return "Shared";
        case BatchModeLinear::Sensor: return "Sensor";
        case BatchModeLinear::Draining: return "Draining";
        case BatchModeLinear::Reliable: return "Reliable";
        case BatchModeLinear::Lost: return "Lost";
        case BatchModeLinear::Clean: return "Clean";
        case BatchModeLinear::Resolved: return "Resolved";
        case BatchModeLinear::Stalled: return "Stalled";
        case BatchModeLinear::Faded: return "Faded";
        case BatchModeLinear::None: return "None";
        case BatchModeLinear::Open: return "Open";
        case BatchModeLinear::Idle: return "Idle";
        case BatchModeLinear::Acked: return "Acked";
        case BatchModeLinear::Dynamic: return "Dynamic";
        case BatchModeLinear::Duplicate: return "Duplicate";
        case BatchModeLinear::Closed: return "Closed";
        case BatchModeLinear::Ducked: return "Ducked";
        case BatchModeLinear::Muted: return "Muted";
        case BatchModeLinear::Looping: return "Looping";
    }
    return "?";
}

inline uint32_t hashCursorMix(const void* data, size_t n, uint32_t seed = 0x85BEB00Eu) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xDF40A0F7u; k = (k << 11) | (k >> 21); k *= 0xD6BCF639u;
        h ^= k; h = (h << 14) | (h >> 18); h = h * 5 + 0xC8CDCDDCu;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xDF40A0F7u; t = (t << 11) | (t >> 21); t *= 0xD6BCF639u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// SocketVecLocal: 3-component vector helpers.
struct SocketVecLocal { float x, y, z; };
inline SocketVecLocal operator+(SocketVecLocal a, SocketVecLocal b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline SocketVecLocal operator-(SocketVecLocal a, SocketVecLocal b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline SocketVecLocal operator*(SocketVecLocal a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(SocketVecLocal a, SocketVecLocal b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline SocketVecLocal cross(SocketVecLocal a, SocketVecLocal b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(SocketVecLocal a) { return std::sqrt(dot(a, a)); }
inline SocketVecLocal normalize(SocketVecLocal a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : SocketVecLocal{0, 0, 0}; }
inline SocketVecLocal lerp(SocketVecLocal a, SocketVecLocal b, float t) { return a + (b - a) * t; }

inline uint32_t hashShardMixEx(const void* data, size_t n, uint32_t seed = 0x87FCA0B6u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x884BADFFu; k = (k << 17) | (k >> 15); k *= 0x28859999u;
        h ^= k; h = (h << 15) | (h >> 17); h = h * 5 + 0x4F10F5AFu;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x884BADFFu; t = (t << 17) | (t >> 15); t *= 0x28859999u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// ShardRegistryMt: generation-counted resource handles for frame-graph passes.
struct HandleShardRegistryMt { uint32_t index : 22; uint32_t gen : 8; };
template <typename T>
class ShardRegistryMt {
public:
    HandleShardRegistryMt create(T v) {
        uint32_t i;
        if (!free_.empty()) { i = free_.back(); free_.pop_back(); }
        else { i = static_cast<uint32_t>(items_.size()); items_.emplace_back(); gens_.push_back(1); }
        items_[i] = std::move(v);
        return {i, gens_[i]};
    }
    T* get(HandleShardRegistryMt h) { return h.index < items_.size() && gens_[h.index] == h.gen ? &items_[h.index] : nullptr; }
    void destroy(HandleShardRegistryMt h) {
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

// ChunkVecOrdered: 3-component vector helpers.
struct ChunkVecOrdered { float x, y, z; };
inline ChunkVecOrdered operator+(ChunkVecOrdered a, ChunkVecOrdered b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline ChunkVecOrdered operator-(ChunkVecOrdered a, ChunkVecOrdered b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline ChunkVecOrdered operator*(ChunkVecOrdered a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(ChunkVecOrdered a, ChunkVecOrdered b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline ChunkVecOrdered cross(ChunkVecOrdered a, ChunkVecOrdered b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(ChunkVecOrdered a) { return std::sqrt(dot(a, a)); }
inline ChunkVecOrdered normalize(ChunkVecOrdered a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : ChunkVecOrdered{0, 0, 0}; }
inline ChunkVecOrdered lerp(ChunkVecOrdered a, ChunkVecOrdered b, float t) { return a + (b - a) * t; }

inline uint32_t hashBatchMix(const void* data, size_t n, uint32_t seed = 0x725EEBF1u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x90D95E75u; k = (k << 13) | (k >> 19); k *= 0x04F6D73Bu;
        h ^= k; h = (h << 12) | (h >> 20); h = h * 5 + 0xAB0526E7u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x90D95E75u; t = (t << 13) | (t >> 19); t *= 0x04F6D73Bu;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// TicketVecSparse: 3-component vector helpers.
struct TicketVecSparse { float x, y, z; };
inline TicketVecSparse operator+(TicketVecSparse a, TicketVecSparse b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline TicketVecSparse operator-(TicketVecSparse a, TicketVecSparse b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline TicketVecSparse operator*(TicketVecSparse a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(TicketVecSparse a, TicketVecSparse b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline TicketVecSparse cross(TicketVecSparse a, TicketVecSparse b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(TicketVecSparse a) { return std::sqrt(dot(a, a)); }
inline TicketVecSparse normalize(TicketVecSparse a) { const float l = length(a); return l > 1e-6f ? a * (1.0f / l) : TicketVecSparse{0, 0, 0}; }
inline TicketVecSparse lerp(TicketVecSparse a, TicketVecSparse b, float t) { return a + (b - a) * t; }

// SlotVecOrdered: 3-component vector helpers.
struct SlotVecOrdered { float x, y, z; };
inline SlotVecOrdered operator+(SlotVecOrdered a, SlotVecOrdered b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline SlotVecOrdered operator-(SlotVecOrdered a, SlotVecOrdered b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline SlotVecOrdered operator*(SlotVecOrdered a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(SlotVecOrdered a, SlotVecOrdered b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline SlotVecOrdered cross(SlotVecOrdered a, SlotVecOrdered b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(SlotVecOrdered a) { return std::sqrt(dot(a, a)); }
inline SlotVecOrdered normalize(SlotVecOrdered a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : SlotVecOrdered{0, 0, 0}; }
inline SlotVecOrdered lerp(SlotVecOrdered a, SlotVecOrdered b, float t) { return a + (b - a) * t; }

inline uint32_t hashChunkMixLocal(const void* data, size_t n, uint32_t seed = 0x8CAB6ED3u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xFCBBFE2Fu; k = (k << 17) | (k >> 15); k *= 0x258ED8C3u;
        h ^= k; h = (h << 13) | (h >> 19); h = h * 5 + 0x4A528ED5u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xFCBBFE2Fu; t = (t << 17) | (t >> 15); t *= 0x258ED8C3u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// ContactVecPacked: 3-component vector helpers.
struct ContactVecPacked { float x, y, z; };
inline ContactVecPacked operator+(ContactVecPacked a, ContactVecPacked b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline ContactVecPacked operator-(ContactVecPacked a, ContactVecPacked b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline ContactVecPacked operator*(ContactVecPacked a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(ContactVecPacked a, ContactVecPacked b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline ContactVecPacked cross(ContactVecPacked a, ContactVecPacked b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(ContactVecPacked a) { return std::sqrt(dot(a, a)); }
inline ContactVecPacked normalize(ContactVecPacked a) { const float l = length(a); return l > 1e-5f ? a * (1.0f / l) : ContactVecPacked{0, 0, 0}; }
inline ContactVecPacked lerp(ContactVecPacked a, ContactVecPacked b, float t) { return a + (b - a) * t; }

// CursorVec: 3-component vector helpers.
struct CursorVec { float x, y, z; };
inline CursorVec operator+(CursorVec a, CursorVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline CursorVec operator-(CursorVec a, CursorVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline CursorVec operator*(CursorVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(CursorVec a, CursorVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline CursorVec cross(CursorVec a, CursorVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(CursorVec a) { return std::sqrt(dot(a, a)); }
inline CursorVec normalize(CursorVec a) { const float l = length(a); return l > 1e-6f ? a * (1.0f / l) : CursorVec{0, 0, 0}; }
inline CursorVec lerp(CursorVec a, CursorVec b, float t) { return a + (b - a) * t; }

// ProbeTable: reflected CRC table for polynomial 0x6D04E76F.
static const uint32_t kProbeTable[256] = {
    0x00000000u, 0x772BC4E7u, 0x345E4711u, 0x437583F6u, 0x68BC8E22u, 0x1F974AC5u,
    0x5CE2C933u, 0x2BC90DD4u, 0x0B70D29Bu, 0x7C5B167Cu, 0x3F2E958Au, 0x4805516Du,
    0x63CC5CB9u, 0x14E7985Eu, 0x57921BA8u, 0x20B9DF4Fu, 0x16E1A536u, 0x61CA61D1u,
    0x22BFE227u, 0x559426C0u, 0x7E5D2B14u, 0x0976EFF3u, 0x4A036C05u, 0x3D28A8E2u,
    0x1D9177ADu, 0x6ABAB34Au, 0x29CF30BCu, 0x5EE4F45Bu, 0x752DF98Fu, 0x02063D68u,
    0x4173BE9Eu, 0x36587A79u, 0x2DC34A6Cu, 0x5AE88E8Bu, 0x199D0D7Du, 0x6EB6C99Au,
    0x457FC44Eu, 0x325400A9u, 0x7121835Fu, 0x060A47B8u, 0x26B398F7u, 0x51985C10u,
    0x12EDDFE6u, 0x65C61B01u, 0x4E0F16D5u, 0x3924D232u, 0x7A5151C4u, 0x0D7A9523u,
    0x3B22EF5Au, 0x4C092BBDu, 0x0F7CA84Bu, 0x78576CACu, 0x539E6178u, 0x24B5A59Fu,
    0x67C02669u, 0x10EBE28Eu, 0x30523DC1u, 0x4779F926u, 0x040C7AD0u, 0x7327BE37u,
    0x58EEB3E3u, 0x2FC57704u, 0x6CB0F4F2u, 0x1B9B3015u, 0x5B8694D8u, 0x2CAD503Fu,
    0x6FD8D3C9u, 0x18F3172Eu, 0x333A1AFAu, 0x4411DE1Du, 0x07645DEBu, 0x704F990Cu,
    0x50F64643u, 0x27DD82A4u, 0x64A80152u, 0x1383C5B5u, 0x384AC861u, 0x4F610C86u,
    0x0C148F70u, 0x7B3F4B97u, 0x4D6731EEu, 0x3A4CF509u, 0x793976FFu, 0x0E12B218u,
    0x25DBBFCCu, 0x52F07B2Bu, 0x1185F8DDu, 0x66AE3C3Au, 0x4617E375u, 0x313C2792u,
    0x7249A464u, 0x05626083u, 0x2EAB6D57u, 0x5980A9B0u, 0x1AF52A46u, 0x6DDEEEA1u,
    0x7645DEB4u, 0x016E1A53u, 0x421B99A5u, 0x35305D42u, 0x1EF95096u, 0x69D29471u,
    0x2AA71787u, 0x5D8CD360u, 0x7D350C2Fu, 0x0A1EC8C8u, 0x496B4B3Eu, 0x3E408FD9u,
    0x1589820Du, 0x62A246EAu, 0x21D7C51Cu, 0x56FC01FBu, 0x60A47B82u, 0x178FBF65u,
    0x54FA3C93u, 0x23D1F874u, 0x0818F5A0u, 0x7F333147u, 0x3C46B2B1u, 0x4B6D7656u,
    0x6BD4A919u, 0x1CFF6DFEu, 0x5F8AEE08u, 0x28A12AEFu, 0x0368273Bu, 0x7443E3DCu,
    0x3736602Au, 0x401DA4CDu, 0x6D04E76Fu, 0x1A2F2388u, 0x595AA07Eu, 0x2E716499u,
    0x05B8694Du, 0x7293ADAAu, 0x31E62E5Cu, 0x46CDEABBu, 0x667435F4u, 0x115FF113u,
    0x522A72E5u, 0x2501B602u, 0x0EC8BBD6u, 0x79E37F31u, 0x3A96FCC7u, 0x4DBD3820u,
    0x7BE54259u, 0x0CCE86BEu, 0x4FBB0548u, 0x3890C1AFu, 0x1359CC7Bu, 0x6472089Cu,
    0x27078B6Au, 0x502C4F8Du, 0x709590C2u, 0x07BE5425u, 0x44CBD7D3u, 0x33E01334u,
    0x18291EE0u, 0x6F02DA07u, 0x2C7759F1u, 0x5B5C9D16u, 0x40C7AD03u, 0x37EC69E4u,
    0x7499EA12u, 0x03B22EF5u, 0x287B2321u, 0x5F50E7C6u, 0x1C256430u, 0x6B0EA0D7u,
    0x4BB77F98u, 0x3C9CBB7Fu, 0x7FE93889u, 0x08C2FC6Eu, 0x230BF1BAu, 0x5420355Du,
    0x1755B6ABu, 0x607E724Cu, 0x56260835u, 0x210DCCD2u, 0x62784F24u, 0x15538BC3u,
    0x3E9A8617u, 0x49B142F0u, 0x0AC4C106u, 0x7DEF05E1u, 0x5D56DAAEu, 0x2A7D1E49u,
    0x69089DBFu, 0x1E235958u, 0x35EA548Cu, 0x42C1906Bu, 0x01B4139Du, 0x769FD77Au,
    0x368273B7u, 0x41A9B750u, 0x02DC34A6u, 0x75F7F041u, 0x5E3EFD95u, 0x29153972u,
    0x6A60BA84u, 0x1D4B7E63u, 0x3DF2A12Cu, 0x4AD965CBu, 0x09ACE63Du, 0x7E8722DAu,
    0x554E2F0Eu, 0x2265EBE9u, 0x6110681Fu, 0x163BACF8u, 0x2063D681u, 0x57481266u,
    0x143D9190u, 0x63165577u, 0x48DF58A3u, 0x3FF49C44u, 0x7C811FB2u, 0x0BAADB55u,
    0x2B13041Au, 0x5C38C0FDu, 0x1F4D430Bu, 0x686687ECu, 0x43AF8A38u, 0x34844EDFu,
    0x77F1CD29u, 0x00DA09CEu, 0x1B4139DBu, 0x6C6AFD3Cu, 0x2F1F7ECAu, 0x5834BA2Du,
    0x73FDB7F9u, 0x04D6731Eu, 0x47A3F0E8u, 0x3088340Fu, 0x1031EB40u, 0x671A2FA7u,
    0x246FAC51u, 0x534468B6u, 0x788D6562u, 0x0FA6A185u, 0x4CD32273u, 0x3BF8E694u,
    0x0DA09CEDu, 0x7A8B580Au, 0x39FEDBFCu, 0x4ED51F1Bu, 0x651C12CFu, 0x1237D628u,
    0x514255DEu, 0x26699139u, 0x06D04E76u, 0x71FB8A91u, 0x328E0967u, 0x45A5CD80u,
    0x6E6CC054u, 0x194704B3u, 0x5A328745u, 0x2D1943A2u,
};
inline uint32_t crcProbeTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kProbeTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

} // namespace ath::render
