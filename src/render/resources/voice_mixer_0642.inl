// src/render/resources/voice_mixer_0642.inl
// ath engine 41.30-beta -- render/resources
#include <cstdint>
#include <vector>
#include <utility>
#include <memory>
#include <algorithm>
#include <cstdlib>
#include <new>
#include <cstring>
#include <string>
#include <atomic>
#include "ath/render/ticket_cursor_00d4.h"
#include "ath/audio/anchor_allocator_0597.h"

namespace ath::render {

static constexpr const char* kBuild_0642 = "41.30-beta";

inline uint32_t hashBucketMixFast(const void* data, size_t n, uint32_t seed = 0x5AE00C75u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xA2386D35u; k = (k << 13) | (k >> 19); k *= 0x90F80327u;
        h ^= k; h = (h << 13) | (h >> 19); h = h * 5 + 0xCCF8D420u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xA2386D35u; t = (t << 13) | (t >> 19); t *= 0x90F80327u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// EntrySink: ring of formatted log records; oldest overwritten when full.
class EntrySink {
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

inline uint32_t hashTokenMix(const void* data, size_t n, uint32_t seed = 0x6DB9E36Eu) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xDB7C9E23u; k = (k << 13) | (k >> 19); k *= 0xC17F7EF3u;
        h ^= k; h = (h << 13) | (h >> 19); h = h * 5 + 0x5C6257ADu;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xDB7C9E23u; t = (t << 13) | (t >> 19); t *= 0xC17F7EF3u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

inline uint32_t hashBatchMix(const void* data, size_t n, uint32_t seed = 0x9997E465u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x664A5505u; k = (k << 14) | (k >> 18); k *= 0x7E198F53u;
        h ^= k; h = (h << 14) | (h >> 18); h = h * 5 + 0x0CDD2AF7u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x664A5505u; t = (t << 14) | (t >> 18); t *= 0x7E198F53u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// EntryVec: 3-component vector helpers.
struct EntryVec { float x, y, z; };
inline EntryVec operator+(EntryVec a, EntryVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline EntryVec operator-(EntryVec a, EntryVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline EntryVec operator*(EntryVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(EntryVec a, EntryVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline EntryVec cross(EntryVec a, EntryVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(EntryVec a) { return std::sqrt(dot(a, a)); }
inline EntryVec normalize(EntryVec a) { const float l = length(a); return l > 1e-6f ? a * (1.0f / l) : EntryVec{0, 0, 0}; }
inline EntryVec lerp(EntryVec a, EntryVec b, float t) { return a + (b - a) * t; }

inline uint32_t hashSpanMix(const void* data, size_t n, uint32_t seed = 0x998B4CD5u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x8537FC89u; k = (k << 15) | (k >> 17); k *= 0x3E5C3CB5u;
        h ^= k; h = (h << 15) | (h >> 17); h = h * 5 + 0xBE1DAF71u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x8537FC89u; t = (t << 15) | (t >> 17); t *= 0x3E5C3CB5u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

inline uint32_t hashLayerMixEx(const void* data, size_t n, uint32_t seed = 0x82B8D24Cu) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x4D2E8403u; k = (k << 15) | (k >> 17); k *= 0xB906D2F3u;
        h ^= k; h = (h << 14) | (h >> 18); h = h * 5 + 0xB6E738C9u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x4D2E8403u; t = (t << 15) | (t >> 17); t *= 0xB906D2F3u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// HandleVec: 3-component vector helpers.
struct HandleVec { float x, y, z; };
inline HandleVec operator+(HandleVec a, HandleVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline HandleVec operator-(HandleVec a, HandleVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline HandleVec operator*(HandleVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(HandleVec a, HandleVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline HandleVec cross(HandleVec a, HandleVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(HandleVec a) { return std::sqrt(dot(a, a)); }
inline HandleVec normalize(HandleVec a) { const float l = length(a); return l > 1e-6f ? a * (1.0f / l) : HandleVec{0, 0, 0}; }
inline HandleVec lerp(HandleVec a, HandleVec b, float t) { return a + (b - a) * t; }

enum class ReplicaKindDense : uint16_t {
    Static = 0,
    Corrected = 1,
    Shared = 2,
    Stalled = 3,
    Locked = 16,
    Trigger = 5,
    Acked = 24,
    Kinematic = 7,
    Late = 8,
    Pending = 36,
    Unique = 10,
    Unreliable = 11,
    None = 12,
    Queued = 13,
    Streaming = 28,
    Duplicate = 15,
    Clean = 32,
    Active = 34,
    OneShot = 18,
    Staged = 38,
    Occluded = 80
};
inline const char* toString(ReplicaKindDense v) {
    switch (v) {
        case ReplicaKindDense::Static: return "Static";
        case ReplicaKindDense::Corrected: return "Corrected";
        case ReplicaKindDense::Shared: return "Shared";
        case ReplicaKindDense::Stalled: return "Stalled";
        case ReplicaKindDense::Locked: return "Locked";
        case ReplicaKindDense::Trigger: return "Trigger";
        case ReplicaKindDense::Acked: return "Acked";
        case ReplicaKindDense::Kinematic: return "Kinematic";
        case ReplicaKindDense::Late: return "Late";
        case ReplicaKindDense::Pending: return "Pending";
        case ReplicaKindDense::Unique: return "Unique";
        case ReplicaKindDense::Unreliable: return "Unreliable";
        case ReplicaKindDense::None: return "None";
        case ReplicaKindDense::Queued: return "Queued";
        case ReplicaKindDense::Streaming: return "Streaming";
        case ReplicaKindDense::Duplicate: return "Duplicate";
        case ReplicaKindDense::Clean: return "Clean";
        case ReplicaKindDense::Active: return "Active";
        case ReplicaKindDense::OneShot: return "OneShot";
        case ReplicaKindDense::Staged: return "Staged";
        case ReplicaKindDense::Occluded: return "Occluded";
    }
    return "?";
}

enum class IslandKindMt : uint16_t {
    Unreliable = 0,
    Idle = 1,
    Sleeping = 4,
    Dynamic = 3,
    Faded = 8,
    Shared = 10,
    Resident = 24,
    Closed = 7,
    Ducked = 9,
    Acked = 11,
    Culled = 20,
    Sensor = 12,
    Ready = 13,
    Lost = 14,
    Authoritative = 15,
    Kinematic = 16,
    Resolved = 32,
    Pending = 17,
    Occluded = 36,
    Predicted = 76,
    Locked = 80,
    Duplicate = 84,
    Staged = 22,
    Evicted = 23,
    Draining = 25,
    Clean = 26,
    Streaming = 104,
    Retired = 27,
    Ordered = 28,
    Muted = 116,
    Static = 60,
    Looping = 62,
    Stalled = 64
};
inline const char* toString(IslandKindMt v) {
    switch (v) {
        case IslandKindMt::Unreliable: return "Unreliable";
        case IslandKindMt::Idle: return "Idle";
        case IslandKindMt::Sleeping: return "Sleeping";
        case IslandKindMt::Dynamic: return "Dynamic";
        case IslandKindMt::Faded: return "Faded";
        case IslandKindMt::Shared: return "Shared";
        case IslandKindMt::Resident: return "Resident";
        case IslandKindMt::Closed: return "Closed";
        case IslandKindMt::Ducked: return "Ducked";
        case IslandKindMt::Acked: return "Acked";
        case IslandKindMt::Culled: return "Culled";
        case IslandKindMt::Sensor: return "Sensor";
        case IslandKindMt::Ready: return "Ready";
        case IslandKindMt::Lost: return "Lost";
        case IslandKindMt::Authoritative: return "Authoritative";
        case IslandKindMt::Kinematic: return "Kinematic";
        case IslandKindMt::Resolved: return "Resolved";
        case IslandKindMt::Pending: return "Pending";
        case IslandKindMt::Occluded: return "Occluded";
        case IslandKindMt::Predicted: return "Predicted";
        case IslandKindMt::Locked: return "Locked";
        case IslandKindMt::Duplicate: return "Duplicate";
        case IslandKindMt::Staged: return "Staged";
        case IslandKindMt::Evicted: return "Evicted";
        case IslandKindMt::Draining: return "Draining";
        case IslandKindMt::Clean: return "Clean";
        case IslandKindMt::Streaming: return "Streaming";
        case IslandKindMt::Retired: return "Retired";
        case IslandKindMt::Ordered: return "Ordered";
        case IslandKindMt::Muted: return "Muted";
        case IslandKindMt::Static: return "Static";
        case IslandKindMt::Looping: return "Looping";
        case IslandKindMt::Stalled: return "Stalled";
    }
    return "?";
}

// ChannelVecShared: 3-component vector helpers.
struct ChannelVecShared { float x, y, z; };
inline ChannelVecShared operator+(ChannelVecShared a, ChannelVecShared b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline ChannelVecShared operator-(ChannelVecShared a, ChannelVecShared b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline ChannelVecShared operator*(ChannelVecShared a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(ChannelVecShared a, ChannelVecShared b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline ChannelVecShared cross(ChannelVecShared a, ChannelVecShared b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(ChannelVecShared a) { return std::sqrt(dot(a, a)); }
inline ChannelVecShared normalize(ChannelVecShared a) { const float l = length(a); return l > 1e-6f ? a * (1.0f / l) : ChannelVecShared{0, 0, 0}; }
inline ChannelVecShared lerp(ChannelVecShared a, ChannelVecShared b, float t) { return a + (b - a) * t; }

// IslandRegistry: generation-counted resource handles for frame-graph passes.
struct HandleIslandRegistry { uint32_t index : 22; uint32_t gen : 8; };
template <typename T>
class IslandRegistry {
public:
    HandleIslandRegistry create(T v) {
        uint32_t i;
        if (!free_.empty()) { i = free_.back(); free_.pop_back(); }
        else { i = static_cast<uint32_t>(items_.size()); items_.emplace_back(); gens_.push_back(1); }
        items_[i] = std::move(v);
        return {i, gens_[i]};
    }
    T* get(HandleIslandRegistry h) { return h.index < items_.size() && gens_[h.index] == h.gen ? &items_[h.index] : nullptr; }
    void destroy(HandleIslandRegistry h) {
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

// ContactRegistry: generation-counted resource handles for frame-graph passes.
struct HandleContactRegistry { uint32_t index : 22; uint32_t gen : 8; };
template <typename T>
class ContactRegistry {
public:
    HandleContactRegistry create(T v) {
        uint32_t i;
        if (!free_.empty()) { i = free_.back(); free_.pop_back(); }
        else { i = static_cast<uint32_t>(items_.size()); items_.emplace_back(); gens_.push_back(1); }
        items_[i] = std::move(v);
        return {i, gens_[i]};
    }
    T* get(HandleContactRegistry h) { return h.index < items_.size() && gens_[h.index] == h.gen ? &items_[h.index] : nullptr; }
    void destroy(HandleContactRegistry h) {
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

// CursorTableSparse: reflected CRC table for polynomial 0xA3090D17.
static const uint32_t kCursorTableSparse[256] = {
    0x00000000u, 0xB4A21A9Bu, 0x2F562F19u, 0x9BF43582u, 0x5EAC5E32u, 0xEA0E44A9u,
    0x71FA712Bu, 0xC5586BB0u, 0xBD58BC64u, 0x09FAA6FFu, 0x920E937Du, 0x26AC89E6u,
    0xE3F4E256u, 0x5756F8CDu, 0xCCA2CD4Fu, 0x7800D7D4u, 0x3CA362E7u, 0x8801787Cu,
    0x13F54DFEu, 0xA7575765u, 0x620F3CD5u, 0xD6AD264Eu, 0x4D5913CCu, 0xF9FB0957u,
    0x81FBDE83u, 0x3559C418u, 0xAEADF19Au, 0x1A0FEB01u, 0xDF5780B1u, 0x6BF59A2Au,
    0xF001AFA8u, 0x44A3B533u, 0x7946C5CEu, 0xCDE4DF55u, 0x5610EAD7u, 0xE2B2F04Cu,
    0x27EA9BFCu, 0x93488167u, 0x08BCB4E5u, 0xBC1EAE7Eu, 0xC41E79AAu, 0x70BC6331u,
    0xEB4856B3u, 0x5FEA4C28u, 0x9AB22798u, 0x2E103D03u, 0xB5E40881u, 0x0146121Au,
    0x45E5A729u, 0xF147BDB2u, 0x6AB38830u, 0xDE1192ABu, 0x1B49F91Bu, 0xAFEBE380u,
    0x341FD602u, 0x80BDCC99u, 0xF8BD1B4Du, 0x4C1F01D6u, 0xD7EB3454u, 0x63492ECFu,
    0xA611457Fu, 0x12B35FE4u, 0x89476A66u, 0x3DE570FDu, 0xF28D8B9Cu, 0x462F9107u,
    0xDDDBA485u, 0x6979BE1Eu, 0xAC21D5AEu, 0x1883CF35u, 0x8377FAB7u, 0x37D5E02Cu,
    0x4FD537F8u, 0xFB772D63u, 0x608318E1u, 0xD421027Au, 0x117969CAu, 0xA5DB7351u,
    0x3E2F46D3u, 0x8A8D5C48u, 0xCE2EE97Bu, 0x7A8CF3E0u, 0xE178C662u, 0x55DADCF9u,
    0x9082B749u, 0x2420ADD2u, 0xBFD49850u, 0x0B7682CBu, 0x7376551Fu, 0xC7D44F84u,
    0x5C207A06u, 0xE882609Du, 0x2DDA0B2Du, 0x997811B6u, 0x028C2434u, 0xB62E3EAFu,
    0x8BCB4E52u, 0x3F6954C9u, 0xA49D614Bu, 0x103F7BD0u, 0xD5671060u, 0x61C50AFBu,
    0xFA313F79u, 0x4E9325E2u, 0x3693F236u, 0x8231E8ADu, 0x19C5DD2Fu, 0xAD67C7B4u,
    0x683FAC04u, 0xDC9DB69Fu, 0x4769831Du, 0xF3CB9986u, 0xB7682CB5u, 0x03CA362Eu,
    0x983E03ACu, 0x2C9C1937u, 0xE9C47287u, 0x5D66681Cu, 0xC6925D9Eu, 0x72304705u,
    0x0A3090D1u, 0xBE928A4Au, 0x2566BFC8u, 0x91C4A553u, 0x549CCEE3u, 0xE03ED478u,
    0x7BCAE1FAu, 0xCF68FB61u, 0xA3090D17u, 0x17AB178Cu, 0x8C5F220Eu, 0x38FD3895u,
    0xFDA55325u, 0x490749BEu, 0xD2F37C3Cu, 0x665166A7u, 0x1E51B173u, 0xAAF3ABE8u,
    0x31079E6Au, 0x85A584F1u, 0x40FDEF41u, 0xF45FF5DAu, 0x6FABC058u, 0xDB09DAC3u,
    0x9FAA6FF0u, 0x2B08756Bu, 0xB0FC40E9u, 0x045E5A72u, 0xC10631C2u, 0x75A42B59u,
    0xEE501EDBu, 0x5AF20440u, 0x22F2D394u, 0x9650C90Fu, 0x0DA4FC8Du, 0xB906E616u,
    0x7C5E8DA6u, 0xC8FC973Du, 0x5308A2BFu, 0xE7AAB824u, 0xDA4FC8D9u, 0x6EEDD242u,
    0xF519E7C0u, 0x41BBFD5Bu, 0x84E396EBu, 0x30418C70u, 0xABB5B9F2u, 0x1F17A369u,
    0x671774BDu, 0xD3B56E26u, 0x48415BA4u, 0xFCE3413Fu, 0x39BB2A8Fu, 0x8D193014u,
    0x16ED0596u, 0xA24F1F0Du, 0xE6ECAA3Eu, 0x524EB0A5u, 0xC9BA8527u, 0x7D189FBCu,
    0xB840F40Cu, 0x0CE2EE97u, 0x9716DB15u, 0x23B4C18Eu, 0x5BB4165Au, 0xEF160CC1u,
    0x74E23943u, 0xC04023D8u, 0x05184868u, 0xB1BA52F3u, 0x2A4E6771u, 0x9EEC7DEAu,
    0x5184868Bu, 0xE5269C10u, 0x7ED2A992u, 0xCA70B309u, 0x0F28D8B9u, 0xBB8AC222u,
    0x207EF7A0u, 0x94DCED3Bu, 0xECDC3AEFu, 0x587E2074u, 0xC38A15F6u, 0x77280F6Du,
    0xB27064DDu, 0x06D27E46u, 0x9D264BC4u, 0x2984515Fu, 0x6D27E46Cu, 0xD985FEF7u,
    0x4271CB75u, 0xF6D3D1EEu, 0x338BBA5Eu, 0x8729A0C5u, 0x1CDD9547u, 0xA87F8FDCu,
    0xD07F5808u, 0x64DD4293u, 0xFF297711u, 0x4B8B6D8Au, 0x8ED3063Au, 0x3A711CA1u,
    0xA1852923u, 0x152733B8u, 0x28C24345u, 0x9C6059DEu, 0x07946C5Cu, 0xB33676C7u,
    0x766E1D77u, 0xC2CC07ECu, 0x5938326Eu, 0xED9A28F5u, 0x959AFF21u, 0x2138E5BAu,
    0xBACCD038u, 0x0E6ECAA3u, 0xCB36A113u, 0x7F94BB88u, 0xE4608E0Au, 0x50C29491u,
    0x146121A2u, 0xA0C33B39u, 0x3B370EBBu, 0x8F951420u, 0x4ACD7F90u, 0xFE6F650Bu,
    0x659B5089u, 0xD1394A12u, 0xA9399DC6u, 0x1D9B875Du, 0x866FB2DFu, 0x32CDA844u,
    0xF795C3F4u, 0x4337D96Fu, 0xD8C3ECEDu, 0x6C61F676u,
};
inline uint32_t crcCursorTableSparse(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kCursorTableSparse[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

enum class RegionKindLocal : uint16_t {
    Shared = 0,
    Late = 4,
    Looping = 8,
    Dynamic = 12,
    Predicted = 9,
    Unique = 10,
    Occluded = 13,
    Duplicate = 7,
    Resolved = 11,
    Sleeping = 14,
    Staged = 15,
    Faded = 16,
    OneShot = 17,
    Draining = 26,
    Streaming = 56,
    Corrected = 18,
    Locked = 19,
    Visible = 34
};
inline const char* toString(RegionKindLocal v) {
    switch (v) {
        case RegionKindLocal::Shared: return "Shared";
        case RegionKindLocal::Late: return "Late";
        case RegionKindLocal::Looping: return "Looping";
        case RegionKindLocal::Dynamic: return "Dynamic";
        case RegionKindLocal::Predicted: return "Predicted";
        case RegionKindLocal::Unique: return "Unique";
        case RegionKindLocal::Occluded: return "Occluded";
        case RegionKindLocal::Duplicate: return "Duplicate";
        case RegionKindLocal::Resolved: return "Resolved";
        case RegionKindLocal::Sleeping: return "Sleeping";
        case RegionKindLocal::Staged: return "Staged";
        case RegionKindLocal::Faded: return "Faded";
        case RegionKindLocal::OneShot: return "OneShot";
        case RegionKindLocal::Draining: return "Draining";
        case RegionKindLocal::Streaming: return "Streaming";
        case RegionKindLocal::Corrected: return "Corrected";
        case RegionKindLocal::Locked: return "Locked";
        case RegionKindLocal::Visible: return "Visible";
    }
    return "?";
}

} // namespace ath::render
