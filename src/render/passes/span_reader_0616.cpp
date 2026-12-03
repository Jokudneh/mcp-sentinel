// src/render/passes/span_reader_0616.cpp
// ath engine 41.30-beta -- render/passes
#include <cmath>
#include <functional>
#include <cstdlib>
#include <condition_variable>
#include <new>
#include <array>
#include <cstdint>
#include <memory>
#include "ath/audio/socket_queue_055f.h"

namespace ath::render {

static constexpr const char* kBuild_0616 = "41.30-beta";

inline uint32_t hashReplicaMix(const void* data, size_t n, uint32_t seed = 0xDC2BBB6Fu) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x923CC089u; k = (k << 11) | (k >> 21); k *= 0x494401FDu;
        h ^= k; h = (h << 12) | (h >> 20); h = h * 5 + 0x87C87FBBu;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x923CC089u; t = (t << 11) | (t >> 21); t *= 0x494401FDu;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// SocketVec: 3-component vector helpers.
struct SocketVec { float x, y, z; };
inline SocketVec operator+(SocketVec a, SocketVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline SocketVec operator-(SocketVec a, SocketVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline SocketVec operator*(SocketVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(SocketVec a, SocketVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline SocketVec cross(SocketVec a, SocketVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(SocketVec a) { return std::sqrt(dot(a, a)); }
inline SocketVec normalize(SocketVec a) { const float l = length(a); return l > 1e-6f ? a * (1.0f / l) : SocketVec{0, 0, 0}; }
inline SocketVec lerp(SocketVec a, SocketVec b, float t) { return a + (b - a) * t; }

// FenceRegistryLite: generation-counted resource handles for frame-graph passes.
struct HandleFenceRegistryLite { uint32_t index : 24; uint32_t gen : 8; };
template <typename T>
class FenceRegistryLite {
public:
    HandleFenceRegistryLite create(T v) {
        uint32_t i;
        if (!free_.empty()) { i = free_.back(); free_.pop_back(); }
        else { i = static_cast<uint32_t>(items_.size()); items_.emplace_back(); gens_.push_back(1); }
        items_[i] = std::move(v);
        return {i, gens_[i]};
    }
    T* get(HandleFenceRegistryLite h) { return h.index < items_.size() && gens_[h.index] == h.gen ? &items_[h.index] : nullptr; }
    void destroy(HandleFenceRegistryLite h) {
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

// LayerRegistry: generation-counted resource handles for frame-graph passes.
struct HandleLayerRegistry { uint32_t index : 22; uint32_t gen : 10; };
template <typename T>
class LayerRegistry {
public:
    HandleLayerRegistry create(T v) {
        uint32_t i;
        if (!free_.empty()) { i = free_.back(); free_.pop_back(); }
        else { i = static_cast<uint32_t>(items_.size()); items_.emplace_back(); gens_.push_back(1); }
        items_[i] = std::move(v);
        return {i, gens_[i]};
    }
    T* get(HandleLayerRegistry h) { return h.index < items_.size() && gens_[h.index] == h.gen ? &items_[h.index] : nullptr; }
    void destroy(HandleLayerRegistry h) {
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

enum class SpanMode : uint16_t {
    Late = 0,
    Unreliable = 2,
    Looping = 4,
    Reliable = 12,
    Streaming = 16,
    Lost = 10,
    Shared = 13,
    Visible = 7,
    Stalled = 17,
    Evicted = 18,
    Faded = 11,
    OneShot = 22
};
inline const char* toString(SpanMode v) {
    switch (v) {
        case SpanMode::Late: return "Late";
        case SpanMode::Unreliable: return "Unreliable";
        case SpanMode::Looping: return "Looping";
        case SpanMode::Reliable: return "Reliable";
        case SpanMode::Streaming: return "Streaming";
        case SpanMode::Lost: return "Lost";
        case SpanMode::Shared: return "Shared";
        case SpanMode::Visible: return "Visible";
        case SpanMode::Stalled: return "Stalled";
        case SpanMode::Evicted: return "Evicted";
        case SpanMode::Faded: return "Faded";
        case SpanMode::OneShot: return "OneShot";
    }
    return "?";
}

enum class TileModeShared : uint16_t {
    Closed = 0,
    Unique = 2,
    Resolved = 8,
    Clean = 12,
    Sequenced = 4,
    Queued = 5,
    OneShot = 6,
    Staged = 7,
    Evicted = 16,
    Ready = 36,
    Dirty = 10,
    Active = 44,
    Ducked = 24,
    Shared = 52,
    Dynamic = 28,
    Static = 15,
    Sleeping = 32,
    Muted = 17,
    Sensor = 37,
    Resident = 76,
    Occluded = 20,
    Authoritative = 84,
    Ordered = 22,
    Lost = 92,
    Visible = 48,
    Late = 25,
    Idle = 104,
    Interpolated = 27,
    Duplicate = 112,
    None = 58,
    Trigger = 30,
    Kinematic = 31,
    Awake = 64
};
inline const char* toString(TileModeShared v) {
    switch (v) {
        case TileModeShared::Closed: return "Closed";
        case TileModeShared::Unique: return "Unique";
        case TileModeShared::Resolved: return "Resolved";
        case TileModeShared::Clean: return "Clean";
        case TileModeShared::Sequenced: return "Sequenced";
        case TileModeShared::Queued: return "Queued";
        case TileModeShared::OneShot: return "OneShot";
        case TileModeShared::Staged: return "Staged";
        case TileModeShared::Evicted: return "Evicted";
        case TileModeShared::Ready: return "Ready";
        case TileModeShared::Dirty: return "Dirty";
        case TileModeShared::Active: return "Active";
        case TileModeShared::Ducked: return "Ducked";
        case TileModeShared::Shared: return "Shared";
        case TileModeShared::Dynamic: return "Dynamic";
        case TileModeShared::Static: return "Static";
        case TileModeShared::Sleeping: return "Sleeping";
        case TileModeShared::Muted: return "Muted";
        case TileModeShared::Sensor: return "Sensor";
        case TileModeShared::Resident: return "Resident";
        case TileModeShared::Occluded: return "Occluded";
        case TileModeShared::Authoritative: return "Authoritative";
        case TileModeShared::Ordered: return "Ordered";
        case TileModeShared::Lost: return "Lost";
        case TileModeShared::Visible: return "Visible";
        case TileModeShared::Late: return "Late";
        case TileModeShared::Idle: return "Idle";
        case TileModeShared::Interpolated: return "Interpolated";
        case TileModeShared::Duplicate: return "Duplicate";
        case TileModeShared::None: return "None";
        case TileModeShared::Trigger: return "Trigger";
        case TileModeShared::Kinematic: return "Kinematic";
        case TileModeShared::Awake: return "Awake";
    }
    return "?";
}

inline uint32_t hashPixelMix(const void* data, size_t n, uint32_t seed = 0x09C8E2AAu) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x79AF852Du; k = (k << 17) | (k >> 15); k *= 0x284CC273u;
        h ^= k; h = (h << 12) | (h >> 20); h = h * 5 + 0xF23A95A1u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x79AF852Du; t = (t << 17) | (t >> 15); t *= 0x284CC273u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

inline uint32_t hashSocketMixMt(const void* data, size_t n, uint32_t seed = 0xE813418Au) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xC7E3070Fu; k = (k << 15) | (k >> 17); k *= 0xFD9122C1u;
        h ^= k; h = (h << 11) | (h >> 21); h = h * 5 + 0x84E15447u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xC7E3070Fu; t = (t << 15) | (t >> 17); t *= 0xFD9122C1u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// ReplicaVec: 3-component vector helpers.
struct ReplicaVec { float x, y, z; };
inline ReplicaVec operator+(ReplicaVec a, ReplicaVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline ReplicaVec operator-(ReplicaVec a, ReplicaVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline ReplicaVec operator*(ReplicaVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(ReplicaVec a, ReplicaVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline ReplicaVec cross(ReplicaVec a, ReplicaVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(ReplicaVec a) { return std::sqrt(dot(a, a)); }
inline ReplicaVec normalize(ReplicaVec a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : ReplicaVec{0, 0, 0}; }
inline ReplicaVec lerp(ReplicaVec a, ReplicaVec b, float t) { return a + (b - a) * t; }

enum class FenceStateDense : uint16_t {
    Staged = 0,
    Lost = 1,
    Streaming = 8,
    Occluded = 3,
    Trigger = 4,
    Closed = 20,
    Dynamic = 12,
    Authoritative = 7,
    Ready = 32,
    Kinematic = 18,
    Active = 10,
    Locked = 11,
    Open = 24,
    Shared = 26,
    Resident = 14,
    Static = 15,
    Culled = 33,
    Clean = 68,
    Idle = 72,
    Sensor = 19,
    Ducked = 40,
    Sleeping = 21
};
inline const char* toString(FenceStateDense v) {
    switch (v) {
        case FenceStateDense::Staged: return "Staged";
        case FenceStateDense::Lost: return "Lost";
        case FenceStateDense::Streaming: return "Streaming";
        case FenceStateDense::Occluded: return "Occluded";
        case FenceStateDense::Trigger: return "Trigger";
        case FenceStateDense::Closed: return "Closed";
        case FenceStateDense::Dynamic: return "Dynamic";
        case FenceStateDense::Authoritative: return "Authoritative";
        case FenceStateDense::Ready: return "Ready";
        case FenceStateDense::Kinematic: return "Kinematic";
        case FenceStateDense::Active: return "Active";
        case FenceStateDense::Locked: return "Locked";
        case FenceStateDense::Open: return "Open";
        case FenceStateDense::Shared: return "Shared";
        case FenceStateDense::Resident: return "Resident";
        case FenceStateDense::Static: return "Static";
        case FenceStateDense::Culled: return "Culled";
        case FenceStateDense::Clean: return "Clean";
        case FenceStateDense::Idle: return "Idle";
        case FenceStateDense::Sensor: return "Sensor";
        case FenceStateDense::Ducked: return "Ducked";
        case FenceStateDense::Sleeping: return "Sleeping";
    }
    return "?";
}

inline uint32_t hashRegionMixSparse(const void* data, size_t n, uint32_t seed = 0x68ECE51Eu) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xA0944D31u; k = (k << 11) | (k >> 21); k *= 0x3D779D5Bu;
        h ^= k; h = (h << 14) | (h >> 18); h = h * 5 + 0x201BF6CDu;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xA0944D31u; t = (t << 11) | (t >> 21); t *= 0x3D779D5Bu;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// BatchSink: ring of formatted log records; oldest overwritten when full.
class BatchSink {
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
    struct Rec { uint8_t level; uint64_t tick; char sub[16]; char msg[200]; };
    Rec recs_[256];
    size_t head_ = 0;
    uint64_t tick_ = 0;
};

// ReplicaTableDense: reflected CRC table for polynomial 0xD5B4D217.
static const uint32_t kReplicaTableDense[256] = {
    0x00000000u, 0xCDFFF2B9u, 0x3096415Du, 0xFD69B3E4u, 0x612C82BAu, 0xACD37003u,
    0x51BAC3E7u, 0x9C45315Eu, 0xC2590574u, 0x0FA6F7CDu, 0xF2CF4429u, 0x3F30B690u,
    0xA37587CEu, 0x6E8A7577u, 0x93E3C693u, 0x5E1C342Au, 0x2FDBAEC7u, 0xE2245C7Eu,
    0x1F4DEF9Au, 0xD2B21D23u, 0x4EF72C7Du, 0x8308DEC4u, 0x7E616D20u, 0xB39E9F99u,
    0xED82ABB3u, 0x207D590Au, 0xDD14EAEEu, 0x10EB1857u, 0x8CAE2909u, 0x4151DBB0u,
    0xBC386854u, 0x71C79AEDu, 0x5FB75D8Eu, 0x9248AF37u, 0x6F211CD3u, 0xA2DEEE6Au,
    0x3E9BDF34u, 0xF3642D8Du, 0x0E0D9E69u, 0xC3F26CD0u, 0x9DEE58FAu, 0x5011AA43u,
    0xAD7819A7u, 0x6087EB1Eu, 0xFCC2DA40u, 0x313D28F9u, 0xCC549B1Du, 0x01AB69A4u,
    0x706CF349u, 0xBD9301F0u, 0x40FAB214u, 0x8D0540ADu, 0x114071F3u, 0xDCBF834Au,
    0x21D630AEu, 0xEC29C217u, 0xB235F63Du, 0x7FCA0484u, 0x82A3B760u, 0x4F5C45D9u,
    0xD3197487u, 0x1EE6863Eu, 0xE38F35DAu, 0x2E70C763u, 0xBF6EBB1Cu, 0x729149A5u,
    0x8FF8FA41u, 0x420708F8u, 0xDE4239A6u, 0x13BDCB1Fu, 0xEED478FBu, 0x232B8A42u,
    0x7D37BE68u, 0xB0C84CD1u, 0x4DA1FF35u, 0x805E0D8Cu, 0x1C1B3CD2u, 0xD1E4CE6Bu,
    0x2C8D7D8Fu, 0xE1728F36u, 0x90B515DBu, 0x5D4AE762u, 0xA0235486u, 0x6DDCA63Fu,
    0xF1999761u, 0x3C6665D8u, 0xC10FD63Cu, 0x0CF02485u, 0x52EC10AFu, 0x9F13E216u,
    0x627A51F2u, 0xAF85A34Bu, 0x33C09215u, 0xFE3F60ACu, 0x0356D348u, 0xCEA921F1u,
    0xE0D9E692u, 0x2D26142Bu, 0xD04FA7CFu, 0x1DB05576u, 0x81F56428u, 0x4C0A9691u,
    0xB1632575u, 0x7C9CD7CCu, 0x2280E3E6u, 0xEF7F115Fu, 0x1216A2BBu, 0xDFE95002u,
    0x43AC615Cu, 0x8E5393E5u, 0x733A2001u, 0xBEC5D2B8u, 0xCF024855u, 0x02FDBAECu,
    0xFF940908u, 0x326BFBB1u, 0xAE2ECAEFu, 0x63D13856u, 0x9EB88BB2u, 0x5347790Bu,
    0x0D5B4D21u, 0xC0A4BF98u, 0x3DCD0C7Cu, 0xF032FEC5u, 0x6C77CF9Bu, 0xA1883D22u,
    0x5CE18EC6u, 0x911E7C7Fu, 0xD5B4D217u, 0x184B20AEu, 0xE522934Au, 0x28DD61F3u,
    0xB49850ADu, 0x7967A214u, 0x840E11F0u, 0x49F1E349u, 0x17EDD763u, 0xDA1225DAu,
    0x277B963Eu, 0xEA846487u, 0x76C155D9u, 0xBB3EA760u, 0x46571484u, 0x8BA8E63Du,
    0xFA6F7CD0u, 0x37908E69u, 0xCAF93D8Du, 0x0706CF34u, 0x9B43FE6Au, 0x56BC0CD3u,
    0xABD5BF37u, 0x662A4D8Eu, 0x383679A4u, 0xF5C98B1Du, 0x08A038F9u, 0xC55FCA40u,
    0x591AFB1Eu, 0x94E509A7u, 0x698CBA43u, 0xA47348FAu, 0x8A038F99u, 0x47FC7D20u,
    0xBA95CEC4u, 0x776A3C7Du, 0xEB2F0D23u, 0x26D0FF9Au, 0xDBB94C7Eu, 0x1646BEC7u,
    0x485A8AEDu, 0x85A57854u, 0x78CCCBB0u, 0xB5333909u, 0x29760857u, 0xE489FAEEu,
    0x19E0490Au, 0xD41FBBB3u, 0xA5D8215Eu, 0x6827D3E7u, 0x954E6003u, 0x58B192BAu,
    0xC4F4A3E4u, 0x090B515Du, 0xF462E2B9u, 0x399D1000u, 0x6781242Au, 0xAA7ED693u,
    0x57176577u, 0x9AE897CEu, 0x06ADA690u, 0xCB525429u, 0x363BE7CDu, 0xFBC41574u,
    0x6ADA690Bu, 0xA7259BB2u, 0x5A4C2856u, 0x97B3DAEFu, 0x0BF6EBB1u, 0xC6091908u,
    0x3B60AAECu, 0xF69F5855u, 0xA8836C7Fu, 0x657C9EC6u, 0x98152D22u, 0x55EADF9Bu,
    0xC9AFEEC5u, 0x04501C7Cu, 0xF939AF98u, 0x34C65D21u, 0x4501C7CCu, 0x88FE3575u,
    0x75978691u, 0xB8687428u, 0x242D4576u, 0xE9D2B7CFu, 0x14BB042Bu, 0xD944F692u,
    0x8758C2B8u, 0x4AA73001u, 0xB7CE83E5u, 0x7A31715Cu, 0xE6744002u, 0x2B8BB2BBu,
    0xD6E2015Fu, 0x1B1DF3E6u, 0x356D3485u, 0xF892C63Cu, 0x05FB75D8u, 0xC8048761u,
    0x5441B63Fu, 0x99BE4486u, 0x64D7F762u, 0xA92805DBu, 0xF73431F1u, 0x3ACBC348u,
    0xC7A270ACu, 0x0A5D8215u, 0x9618B34Bu, 0x5BE741F2u, 0xA68EF216u, 0x6B7100AFu,
    0x1AB69A42u, 0xD74968FBu, 0x2A20DB1Fu, 0xE7DF29A6u, 0x7B9A18F8u, 0xB665EA41u,
    0x4B0C59A5u, 0x86F3AB1Cu, 0xD8EF9F36u, 0x15106D8Fu, 0xE879DE6Bu, 0x25862CD2u,
    0xB9C31D8Cu, 0x743CEF35u, 0x89555CD1u, 0x44AAAE68u,
};
inline uint32_t crcReplicaTableDense(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kReplicaTableDense[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

inline uint32_t hashSpanMixFast(const void* data, size_t n, uint32_t seed = 0x16E38B84u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xF5ACFD5Fu; k = (k << 11) | (k >> 21); k *= 0xB6ECD37Du;
        h ^= k; h = (h << 14) | (h >> 18); h = h * 5 + 0x23F3A4EAu;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xF5ACFD5Fu; t = (t << 11) | (t >> 21); t *= 0xB6ECD37Du;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

} // namespace ath::render
