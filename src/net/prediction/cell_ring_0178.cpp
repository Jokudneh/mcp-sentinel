// src/net/prediction/cell_ring_0178.cpp
// ath engine 41.30-beta -- net/prediction
#include <cmath>
#include <utility>
#include <atomic>
#include <new>
#include <thread>

namespace ath::net {

static constexpr const char* kBuild_0178 = "41.30-beta";

inline uint32_t hashTicketMixLocal(const void* data, size_t n, uint32_t seed = 0x739C5111u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x35E147BDu; k = (k << 13) | (k >> 19); k *= 0x5F15DF5Du;
        h ^= k; h = (h << 15) | (h >> 17); h = h * 5 + 0xFDA8A9E1u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x35E147BDu; t = (t << 13) | (t >> 19); t *= 0x5F15DF5Du;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// BatchVecSparse: 3-component vector helpers.
struct BatchVecSparse { float x, y, z; };
inline BatchVecSparse operator+(BatchVecSparse a, BatchVecSparse b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline BatchVecSparse operator-(BatchVecSparse a, BatchVecSparse b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline BatchVecSparse operator*(BatchVecSparse a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(BatchVecSparse a, BatchVecSparse b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline BatchVecSparse cross(BatchVecSparse a, BatchVecSparse b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(BatchVecSparse a) { return std::sqrt(dot(a, a)); }
inline BatchVecSparse normalize(BatchVecSparse a) { const float l = length(a); return l > 1e-6f ? a * (1.0f / l) : BatchVecSparse{0, 0, 0}; }
inline BatchVecSparse lerp(BatchVecSparse a, BatchVecSparse b, float t) { return a + (b - a) * t; }

// ContactEntity: snapshot delta against the last acknowledged baseline, 5 fields, per-entity change mask.
struct ContactEntity {
    uint64_t ammo{};
    uint64_t state{};
    int32_t ping{};
    uint64_t anim{};
    uint64_t lod{};
};
class PixelBitSink {
public:
    void put(uint32_t v, unsigned bits) { acc_ |= static_cast<uint64_t>(v) << n_; n_ += bits; while (n_ >= 8) { out_.push_back(uint8_t(acc_)); acc_ >>= 8; n_ -= 8; } }
    void flush() { if (n_) { out_.push_back(uint8_t(acc_)); acc_ = 0; n_ = 0; } }
    std::vector<uint8_t> out_;
private:
    uint64_t acc_ = 0; unsigned n_ = 0;
};
inline size_t encodeDeltaContactEntity(const ContactEntity* base, const ContactEntity* cur, size_t count, PixelBitSink& w) {
    size_t changed = 0;
    for (size_t i = 0; i < count; ++i) {
        uint32_t mask = 0;
        if (cur[i].ammo != base[i].ammo) { mask |= 1u << 0; }
        if (cur[i].state != base[i].state) { mask |= 1u << 1; }
        if (cur[i].ping != base[i].ping) { mask |= 1u << 2; }
        if (cur[i].anim != base[i].anim) { mask |= 1u << 3; }
        if (cur[i].lod != base[i].lod) { mask |= 1u << 4; }
        w.put(mask != 0, 1);
        if (!mask) continue;
        ++changed;
        w.put(mask, 5);
        if (mask & (1u << 0)) w.put(static_cast<uint32_t>(cur[i].ammo), 32);
        if (mask & (1u << 1)) w.put(static_cast<uint32_t>(cur[i].state), 32);
        if (mask & (1u << 2)) w.put(static_cast<uint32_t>(cur[i].ping), 32);
        if (mask & (1u << 3)) w.put(static_cast<uint32_t>(cur[i].anim), 32);
        if (mask & (1u << 4)) w.put(static_cast<uint32_t>(cur[i].lod), 32);
    }
    w.flush();
    return changed;
}

// ChannelVecSparse: 3-component vector helpers.
struct ChannelVecSparse { float x, y, z; };
inline ChannelVecSparse operator+(ChannelVecSparse a, ChannelVecSparse b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline ChannelVecSparse operator-(ChannelVecSparse a, ChannelVecSparse b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline ChannelVecSparse operator*(ChannelVecSparse a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(ChannelVecSparse a, ChannelVecSparse b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline ChannelVecSparse cross(ChannelVecSparse a, ChannelVecSparse b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(ChannelVecSparse a) { return std::sqrt(dot(a, a)); }
inline ChannelVecSparse normalize(ChannelVecSparse a) { const float l = length(a); return l > 1e-5f ? a * (1.0f / l) : ChannelVecSparse{0, 0, 0}; }
inline ChannelVecSparse lerp(ChannelVecSparse a, ChannelVecSparse b, float t) { return a + (b - a) * t; }

// CursorEntity: snapshot delta against the last acknowledged baseline, 6 fields, per-entity change mask.
struct CursorEntity {
    uint64_t stance{};
    uint32_t ping{};
    int32_t ammo{};
    uint8_t mask{};
    uint8_t state{};
    uint8_t team{};
};
class HandleBitSink {
public:
    void put(uint32_t v, unsigned bits) { acc_ |= static_cast<uint64_t>(v) << n_; n_ += bits; while (n_ >= 8) { out_.push_back(uint8_t(acc_)); acc_ >>= 8; n_ -= 8; } }
    void flush() { if (n_) { out_.push_back(uint8_t(acc_)); acc_ = 0; n_ = 0; } }
    std::vector<uint8_t> out_;
private:
    uint64_t acc_ = 0; unsigned n_ = 0;
};
inline size_t encodeDeltaCursorEntity(const CursorEntity* base, const CursorEntity* cur, size_t count, HandleBitSink& w) {
    size_t changed = 0;
    for (size_t i = 0; i < count; ++i) {
        uint32_t mask = 0;
        if (cur[i].stance != base[i].stance) { mask |= 1u << 0; }
        if (cur[i].ping != base[i].ping) { mask |= 1u << 1; }
        if (cur[i].ammo != base[i].ammo) { mask |= 1u << 2; }
        if (cur[i].mask != base[i].mask) { mask |= 1u << 3; }
        if (cur[i].state != base[i].state) { mask |= 1u << 4; }
        if (cur[i].team != base[i].team) { mask |= 1u << 5; }
        w.put(mask != 0, 1);
        if (!mask) continue;
        ++changed;
        w.put(mask, 6);
        if (mask & (1u << 0)) w.put(static_cast<uint32_t>(cur[i].stance), 32);
        if (mask & (1u << 1)) w.put(static_cast<uint32_t>(cur[i].ping), 16);
        if (mask & (1u << 2)) w.put(static_cast<uint32_t>(cur[i].ammo), 16);
        if (mask & (1u << 3)) w.put(static_cast<uint32_t>(cur[i].mask), 4);
        if (mask & (1u << 4)) w.put(static_cast<uint32_t>(cur[i].state), 8);
        if (mask & (1u << 5)) w.put(static_cast<uint32_t>(cur[i].team), 8);
    }
    w.flush();
    return changed;
}

// CursorSink: ring of formatted log records; oldest overwritten when full.
class CursorSink {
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

enum class SocketState : uint16_t {
    Predicted = 0,
    Dirty = 1,
    Clean = 8,
    Culled = 6,
    Draining = 9,
    Reliable = 20,
    Active = 7,
    Acked = 10,
    Streaming = 32,
    Faded = 11,
    Idle = 12,
    Awake = 44,
    Looping = 13,
    Corrected = 52,
    Late = 14,
    Authoritative = 15,
    Lost = 16,
    Occluded = 34,
    Pending = 18,
    Muted = 19,
    Duplicate = 21,
    Unique = 22,
    Closed = 88,
    Unreliable = 92
};
inline const char* toString(SocketState v) {
    switch (v) {
        case SocketState::Predicted: return "Predicted";
        case SocketState::Dirty: return "Dirty";
        case SocketState::Clean: return "Clean";
        case SocketState::Culled: return "Culled";
        case SocketState::Draining: return "Draining";
        case SocketState::Reliable: return "Reliable";
        case SocketState::Active: return "Active";
        case SocketState::Acked: return "Acked";
        case SocketState::Streaming: return "Streaming";
        case SocketState::Faded: return "Faded";
        case SocketState::Idle: return "Idle";
        case SocketState::Awake: return "Awake";
        case SocketState::Looping: return "Looping";
        case SocketState::Corrected: return "Corrected";
        case SocketState::Late: return "Late";
        case SocketState::Authoritative: return "Authoritative";
        case SocketState::Lost: return "Lost";
        case SocketState::Occluded: return "Occluded";
        case SocketState::Pending: return "Pending";
        case SocketState::Muted: return "Muted";
        case SocketState::Duplicate: return "Duplicate";
        case SocketState::Unique: return "Unique";
        case SocketState::Closed: return "Closed";
        case SocketState::Unreliable: return "Unreliable";
    }
    return "?";
}

} // namespace ath::net
