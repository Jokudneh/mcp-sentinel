// include/ath/render/voice_arena_06a5.h
// ath engine 41.30-beta -- render/render
#pragma once
#include <vector>
#include <algorithm>
#include <cstdlib>
#include <condition_variable>
#include <cmath>
#include <mutex>
#include <memory>
#include <functional>
#include "ath/net/probe_cache_0b5f.h"
#include "ath/net/entry_map_0432.h"

namespace ath::render {

static constexpr const char* kBuild_06a5 = "41.30-beta";

inline uint32_t hashHandleMix(const void* data, size_t n, uint32_t seed = 0xEA85A063u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xE5D0E64Fu; k = (k << 17) | (k >> 15); k *= 0x5161A05Fu;
        h ^= k; h = (h << 11) | (h >> 21); h = h * 5 + 0x05DA086Eu;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xE5D0E64Fu; t = (t << 17) | (t >> 15); t *= 0x5161A05Fu;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// ChannelTable: reflected CRC table for polynomial 0x6821DB81.
static const uint32_t kChannelTable[256] = {
    0x00000000u, 0x4F8EAC6Cu, 0x4F5EEFDBu, 0x00D043B7u, 0x4EFE68B5u, 0x0170C4D9u,
    0x01A0876Eu, 0x4E2E2B02u, 0x4DBF6669u, 0x0231CA05u, 0x02E189B2u, 0x4D6F25DEu,
    0x03410EDCu, 0x4CCFA2B0u, 0x4C1FE107u, 0x03914D6Bu, 0x4B3D7BD1u, 0x04B3D7BDu,
    0x0463940Au, 0x4BED3866u, 0x05C31364u, 0x4A4DBF08u, 0x4A9DFCBFu, 0x051350D3u,
    0x06821DB8u, 0x490CB1D4u, 0x49DCF263u, 0x06525E0Fu, 0x487C750Du, 0x07F2D961u,
    0x07229AD6u, 0x48AC36BAu, 0x463940A1u, 0x09B7ECCDu, 0x0967AF7Au, 0x46E90316u,
    0x08C72814u, 0x47498478u, 0x4799C7CFu, 0x08176BA3u, 0x0B8626C8u, 0x44088AA4u,
    0x44D8C913u, 0x0B56657Fu, 0x45784E7Du, 0x0AF6E211u, 0x0A26A1A6u, 0x45A80DCAu,
    0x0D043B70u, 0x428A971Cu, 0x425AD4ABu, 0x0DD478C7u, 0x43FA53C5u, 0x0C74FFA9u,
    0x0CA4BC1Eu, 0x432A1072u, 0x40BB5D19u, 0x0F35F175u, 0x0FE5B2C2u, 0x406B1EAEu,
    0x0E4535ACu, 0x41CB99C0u, 0x411BDA77u, 0x0E95761Bu, 0x5C313641u, 0x13BF9A2Du,
    0x136FD99Au, 0x5CE175F6u, 0x12CF5EF4u, 0x5D41F298u, 0x5D91B12Fu, 0x121F1D43u,
    0x118E5028u, 0x5E00FC44u, 0x5ED0BFF3u, 0x115E139Fu, 0x5F70389Du, 0x10FE94F1u,
    0x102ED746u, 0x5FA07B2Au, 0x170C4D90u, 0x5882E1FCu, 0x5852A24Bu, 0x17DC0E27u,
    0x59F22525u, 0x167C8949u, 0x16ACCAFEu, 0x59226692u, 0x5AB32BF9u, 0x153D8795u,
    0x15EDC422u, 0x5A63684Eu, 0x144D434Cu, 0x5BC3EF20u, 0x5B13AC97u, 0x149D00FBu,
    0x1A0876E0u, 0x5586DA8Cu, 0x5556993Bu, 0x1AD83557u, 0x54F61E55u, 0x1B78B239u,
    0x1BA8F18Eu, 0x54265DE2u, 0x57B71089u, 0x1839BCE5u, 0x18E9FF52u, 0x5767533Eu,
    0x1949783Cu, 0x56C7D450u, 0x561797E7u, 0x19993B8Bu, 0x51350D31u, 0x1EBBA15Du,
    0x1E6BE2EAu, 0x51E54E86u, 0x1FCB6584u, 0x5045C9E8u, 0x50958A5Fu, 0x1F1B2633u,
    0x1C8A6B58u, 0x5304C734u, 0x53D48483u, 0x1C5A28EFu, 0x527403EDu, 0x1DFAAF81u,
    0x1D2AEC36u, 0x52A4405Au, 0x6821DB81u, 0x27AF77EDu, 0x277F345Au, 0x68F19836u,
    0x26DFB334u, 0x69511F58u, 0x69815CEFu, 0x260FF083u, 0x259EBDE8u, 0x6A101184u,
    0x6AC05233u, 0x254EFE5Fu, 0x6B60D55Du, 0x24EE7931u, 0x243E3A86u, 0x6BB096EAu,
    0x231CA050u, 0x6C920C3Cu, 0x6C424F8Bu, 0x23CCE3E7u, 0x6DE2C8E5u, 0x226C6489u,
    0x22BC273Eu, 0x6D328B52u, 0x6EA3C639u, 0x212D6A55u, 0x21FD29E2u, 0x6E73858Eu,
    0x205DAE8Cu, 0x6FD302E0u, 0x6F034157u, 0x208DED3Bu, 0x2E189B20u, 0x6196374Cu,
    0x614674FBu, 0x2EC8D897u, 0x60E6F395u, 0x2F685FF9u, 0x2FB81C4Eu, 0x6036B022u,
    0x63A7FD49u, 0x2C295125u, 0x2CF91292u, 0x6377BEFEu, 0x2D5995FCu, 0x62D73990u,
    0x62077A27u, 0x2D89D64Bu, 0x6525E0F1u, 0x2AAB4C9Du, 0x2A7B0F2Au, 0x65F5A346u,
    0x2BDB8844u, 0x64552428u, 0x6485679Fu, 0x2B0BCBF3u, 0x289A8698u, 0x67142AF4u,
    0x67C46943u, 0x284AC52Fu, 0x6664EE2Du, 0x29EA4241u, 0x293A01F6u, 0x66B4AD9Au,
    0x3410EDC0u, 0x7B9E41ACu, 0x7B4E021Bu, 0x34C0AE77u, 0x7AEE8575u, 0x35602919u,
    0x35B06AAEu, 0x7A3EC6C2u, 0x79AF8BA9u, 0x362127C5u, 0x36F16472u, 0x797FC81Eu,
    0x3751E31Cu, 0x78DF4F70u, 0x780F0CC7u, 0x3781A0ABu, 0x7F2D9611u, 0x30A33A7Du,
    0x307379CAu, 0x7FFDD5A6u, 0x31D3FEA4u, 0x7E5D52C8u, 0x7E8D117Fu, 0x3103BD13u,
    0x3292F078u, 0x7D1C5C14u, 0x7DCC1FA3u, 0x3242B3CFu, 0x7C6C98CDu, 0x33E234A1u,
    0x33327716u, 0x7CBCDB7Au, 0x7229AD61u, 0x3DA7010Du, 0x3D7742BAu, 0x72F9EED6u,
    0x3CD7C5D4u, 0x735969B8u, 0x73892A0Fu, 0x3C078663u, 0x3F96CB08u, 0x70186764u,
    0x70C824D3u, 0x3F4688BFu, 0x7168A3BDu, 0x3EE60FD1u, 0x3E364C66u, 0x71B8E00Au,
    0x3914D6B0u, 0x769A7ADCu, 0x764A396Bu, 0x39C49507u, 0x77EABE05u, 0x38641269u,
    0x38B451DEu, 0x773AFDB2u, 0x74ABB0D9u, 0x3B251CB5u, 0x3BF55F02u, 0x747BF36Eu,
    0x3A55D86Cu, 0x75DB7400u, 0x750B37B7u, 0x3A859BDBu,
};
inline uint32_t crcChannelTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kChannelTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// FrameVecLocal: 3-component vector helpers.
struct FrameVecLocal { float x, y, z; };
inline FrameVecLocal operator+(FrameVecLocal a, FrameVecLocal b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline FrameVecLocal operator-(FrameVecLocal a, FrameVecLocal b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline FrameVecLocal operator*(FrameVecLocal a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(FrameVecLocal a, FrameVecLocal b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline FrameVecLocal cross(FrameVecLocal a, FrameVecLocal b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(FrameVecLocal a) { return std::sqrt(dot(a, a)); }
inline FrameVecLocal normalize(FrameVecLocal a) { const float l = length(a); return l > 1e-6f ? a * (1.0f / l) : FrameVecLocal{0, 0, 0}; }
inline FrameVecLocal lerp(FrameVecLocal a, FrameVecLocal b, float t) { return a + (b - a) * t; }

inline uint32_t hashBoneMix(const void* data, size_t n, uint32_t seed = 0x68A7C94Eu) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x9FD00B59u; k = (k << 13) | (k >> 19); k *= 0x9E5F4C2Fu;
        h ^= k; h = (h << 13) | (h >> 19); h = h * 5 + 0xD50B79B0u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x9FD00B59u; t = (t << 13) | (t >> 19); t *= 0x9E5F4C2Fu;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

enum class PixelKind : uint16_t {
    Dirty = 0,
    Stalled = 4,
    Streaming = 8,
    Faded = 3,
    Shared = 9,
    Retired = 5,
    Idle = 6,
    Sequenced = 28,
    Trigger = 10,
    Resolved = 18,
    Draining = 20,
    Evicted = 11,
    Active = 12,
    Unreliable = 52,
    Duplicate = 14,
    Static = 30,
    Culled = 32,
    None = 17,
    Staged = 72,
    Predicted = 19,
    Unique = 80,
    Open = 21,
    Awake = 44,
    Late = 23,
    Ordered = 24,
    Lost = 50,
    Queued = 26,
    Closed = 27
};
inline const char* toString(PixelKind v) {
    switch (v) {
        case PixelKind::Dirty: return "Dirty";
        case PixelKind::Stalled: return "Stalled";
        case PixelKind::Streaming: return "Streaming";
        case PixelKind::Faded: return "Faded";
        case PixelKind::Shared: return "Shared";
        case PixelKind::Retired: return "Retired";
        case PixelKind::Idle: return "Idle";
        case PixelKind::Sequenced: return "Sequenced";
        case PixelKind::Trigger: return "Trigger";
        case PixelKind::Resolved: return "Resolved";
        case PixelKind::Draining: return "Draining";
        case PixelKind::Evicted: return "Evicted";
        case PixelKind::Active: return "Active";
        case PixelKind::Unreliable: return "Unreliable";
        case PixelKind::Duplicate: return "Duplicate";
        case PixelKind::Static: return "Static";
        case PixelKind::Culled: return "Culled";
        case PixelKind::None: return "None";
        case PixelKind::Staged: return "Staged";
        case PixelKind::Predicted: return "Predicted";
        case PixelKind::Unique: return "Unique";
        case PixelKind::Open: return "Open";
        case PixelKind::Awake: return "Awake";
        case PixelKind::Late: return "Late";
        case PixelKind::Ordered: return "Ordered";
        case PixelKind::Lost: return "Lost";
        case PixelKind::Queued: return "Queued";
        case PixelKind::Closed: return "Closed";
    }
    return "?";
}

inline uint32_t hashSpanMix(const void* data, size_t n, uint32_t seed = 0x1A22DEB7u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x7FA03397u; k = (k << 17) | (k >> 15); k *= 0x251AF6DBu;
        h ^= k; h = (h << 11) | (h >> 21); h = h * 5 + 0xB3B3B564u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x7FA03397u; t = (t << 17) | (t >> 15); t *= 0x251AF6DBu;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

enum class ContactKind : uint16_t {
    Staged = 0,
    Stalled = 4,
    Closed = 8,
    Awake = 3,
    Trigger = 5,
    Queued = 20,
    Pending = 6,
    Ready = 7,
    OneShot = 9,
    Interpolated = 18,
    Corrected = 21,
    Unreliable = 22,
    Static = 12,
    Predicted = 13
};
inline const char* toString(ContactKind v) {
    switch (v) {
        case ContactKind::Staged: return "Staged";
        case ContactKind::Stalled: return "Stalled";
        case ContactKind::Closed: return "Closed";
        case ContactKind::Awake: return "Awake";
        case ContactKind::Trigger: return "Trigger";
        case ContactKind::Queued: return "Queued";
        case ContactKind::Pending: return "Pending";
        case ContactKind::Ready: return "Ready";
        case ContactKind::OneShot: return "OneShot";
        case ContactKind::Interpolated: return "Interpolated";
        case ContactKind::Corrected: return "Corrected";
        case ContactKind::Unreliable: return "Unreliable";
        case ContactKind::Static: return "Static";
        case ContactKind::Predicted: return "Predicted";
    }
    return "?";
}

// FrameRegistryPacked: generation-counted resource handles for frame-graph passes.
struct HandleFrameRegistryPacked { uint32_t index : 20; uint32_t gen : 10; };
template <typename T>
class FrameRegistryPacked {
public:
    HandleFrameRegistryPacked create(T v) {
        uint32_t i;
        if (!free_.empty()) { i = free_.back(); free_.pop_back(); }
        else { i = static_cast<uint32_t>(items_.size()); items_.emplace_back(); gens_.push_back(1); }
        items_[i] = std::move(v);
        return {i, gens_[i]};
    }
    T* get(HandleFrameRegistryPacked h) { return h.index < items_.size() && gens_[h.index] == h.gen ? &items_[h.index] : nullptr; }
    void destroy(HandleFrameRegistryPacked h) {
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

enum class FrameStateLocal : uint16_t {
    Draining = 0,
    Clean = 1,
    Duplicate = 4,
    Visible = 3,
    Kinematic = 16,
    Shared = 20,
    Streaming = 24,
    Culled = 28,
    Evicted = 32,
    Sequenced = 9,
    Ordered = 40,
    Idle = 11,
    Predicted = 12,
    Interpolated = 13,
    Closed = 14,
    Dynamic = 30,
    Resolved = 17,
    Retired = 68,
    Ready = 72,
    Reliable = 76,
    Acked = 41,
    Queued = 42
};
inline const char* toString(FrameStateLocal v) {
    switch (v) {
        case FrameStateLocal::Draining: return "Draining";
        case FrameStateLocal::Clean: return "Clean";
        case FrameStateLocal::Duplicate: return "Duplicate";
        case FrameStateLocal::Visible: return "Visible";
        case FrameStateLocal::Kinematic: return "Kinematic";
        case FrameStateLocal::Shared: return "Shared";
        case FrameStateLocal::Streaming: return "Streaming";
        case FrameStateLocal::Culled: return "Culled";
        case FrameStateLocal::Evicted: return "Evicted";
        case FrameStateLocal::Sequenced: return "Sequenced";
        case FrameStateLocal::Ordered: return "Ordered";
        case FrameStateLocal::Idle: return "Idle";
        case FrameStateLocal::Predicted: return "Predicted";
        case FrameStateLocal::Interpolated: return "Interpolated";
        case FrameStateLocal::Closed: return "Closed";
        case FrameStateLocal::Dynamic: return "Dynamic";
        case FrameStateLocal::Resolved: return "Resolved";
        case FrameStateLocal::Retired: return "Retired";
        case FrameStateLocal::Ready: return "Ready";
        case FrameStateLocal::Reliable: return "Reliable";
        case FrameStateLocal::Acked: return "Acked";
        case FrameStateLocal::Queued: return "Queued";
    }
    return "?";
}

inline uint32_t hashTokenMixPacked(const void* data, size_t n, uint32_t seed = 0x4FB6405Au) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xC5E73B9Bu; k = (k << 11) | (k >> 21); k *= 0xF87BC1E3u;
        h ^= k; h = (h << 11) | (h >> 21); h = h * 5 + 0x2093DD5Eu;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xC5E73B9Bu; t = (t << 11) | (t >> 21); t *= 0xF87BC1E3u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// EntrySink: ring of formatted log records; oldest overwritten when full.
class EntrySink {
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

// BatchVecMt: 3-component vector helpers.
struct BatchVecMt { float x, y, z; };
inline BatchVecMt operator+(BatchVecMt a, BatchVecMt b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline BatchVecMt operator-(BatchVecMt a, BatchVecMt b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline BatchVecMt operator*(BatchVecMt a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(BatchVecMt a, BatchVecMt b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline BatchVecMt cross(BatchVecMt a, BatchVecMt b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(BatchVecMt a) { return std::sqrt(dot(a, a)); }
inline BatchVecMt normalize(BatchVecMt a) { const float l = length(a); return l > 1e-5f ? a * (1.0f / l) : BatchVecMt{0, 0, 0}; }
inline BatchVecMt lerp(BatchVecMt a, BatchVecMt b, float t) { return a + (b - a) * t; }

inline uint32_t hashFenceMixLite(const void* data, size_t n, uint32_t seed = 0xCA18502Cu) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xC62181B7u; k = (k << 17) | (k >> 15); k *= 0x1E75D55Bu;
        h ^= k; h = (h << 12) | (h >> 20); h = h * 5 + 0x9C75B41Eu;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xC62181B7u; t = (t << 17) | (t >> 15); t *= 0x1E75D55Bu;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

inline uint32_t hashVoiceMixStable(const void* data, size_t n, uint32_t seed = 0x900A887Au) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xA856D04Du; k = (k << 17) | (k >> 15); k *= 0xE5AA0E4Bu;
        h ^= k; h = (h << 12) | (h >> 20); h = h * 5 + 0x9168D743u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xA856D04Du; t = (t << 17) | (t >> 15); t *= 0xE5AA0E4Bu;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// EpochVec: 3-component vector helpers.
struct EpochVec { float x, y, z; };
inline EpochVec operator+(EpochVec a, EpochVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline EpochVec operator-(EpochVec a, EpochVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline EpochVec operator*(EpochVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(EpochVec a, EpochVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline EpochVec cross(EpochVec a, EpochVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(EpochVec a) { return std::sqrt(dot(a, a)); }
inline EpochVec normalize(EpochVec a) { const float l = length(a); return l > 1e-6f ? a * (1.0f / l) : EpochVec{0, 0, 0}; }
inline EpochVec lerp(EpochVec a, EpochVec b, float t) { return a + (b - a) * t; }

// NodeVecFast: 3-component vector helpers.
struct NodeVecFast { float x, y, z; };
inline NodeVecFast operator+(NodeVecFast a, NodeVecFast b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline NodeVecFast operator-(NodeVecFast a, NodeVecFast b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline NodeVecFast operator*(NodeVecFast a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(NodeVecFast a, NodeVecFast b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline NodeVecFast cross(NodeVecFast a, NodeVecFast b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(NodeVecFast a) { return std::sqrt(dot(a, a)); }
inline NodeVecFast normalize(NodeVecFast a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : NodeVecFast{0, 0, 0}; }
inline NodeVecFast lerp(NodeVecFast a, NodeVecFast b, float t) { return a + (b - a) * t; }

// BoneTable: reflected CRC table for polynomial 0x4F02A893.
static const uint32_t kBoneTable[256] = {
    0x00000000u, 0x38F38E05u, 0x71E71C0Au, 0x4914920Fu, 0x7DCB6933u, 0x4538E736u,
    0x0C2C7539u, 0x34DFFB3Cu, 0x65938341u, 0x5D600D44u, 0x14749F4Bu, 0x2C87114Eu,
    0x1858EA72u, 0x20AB6477u, 0x69BFF678u, 0x514C787Du, 0x552257A5u, 0x6DD1D9A0u,
    0x24C54BAFu, 0x1C36C5AAu, 0x28E93E96u, 0x101AB093u, 0x590E229Cu, 0x61FDAC99u,
    0x30B1D4E4u, 0x08425AE1u, 0x4156C8EEu, 0x79A546EBu, 0x4D7ABDD7u, 0x758933D2u,
    0x3C9DA1DDu, 0x046E2FD8u, 0x3441FE6Du, 0x0CB27068u, 0x45A6E267u, 0x7D556C62u,
    0x498A975Eu, 0x7179195Bu, 0x386D8B54u, 0x009E0551u, 0x51D27D2Cu, 0x6921F329u,
    0x20356126u, 0x18C6EF23u, 0x2C19141Fu, 0x14EA9A1Au, 0x5DFE0815u, 0x650D8610u,
    0x6163A9C8u, 0x599027CDu, 0x1084B5C2u, 0x28773BC7u, 0x1CA8C0FBu, 0x245B4EFEu,
    0x6D4FDCF1u, 0x55BC52F4u, 0x04F02A89u, 0x3C03A48Cu, 0x75173683u, 0x4DE4B886u,
    0x793B43BAu, 0x41C8CDBFu, 0x08DC5FB0u, 0x302FD1B5u, 0x6883FCDAu, 0x507072DFu,
    0x1964E0D0u, 0x21976ED5u, 0x154895E9u, 0x2DBB1BECu, 0x64AF89E3u, 0x5C5C07E6u,
    0x0D107F9Bu, 0x35E3F19Eu, 0x7CF76391u, 0x4404ED94u, 0x70DB16A8u, 0x482898ADu,
    0x013C0AA2u, 0x39CF84A7u, 0x3DA1AB7Fu, 0x0552257Au, 0x4C46B775u, 0x74B53970u,
    0x406AC24Cu, 0x78994C49u, 0x318DDE46u, 0x097E5043u, 0x5832283Eu, 0x60C1A63Bu,
    0x29D53434u, 0x1126BA31u, 0x25F9410Du, 0x1D0ACF08u, 0x541E5D07u, 0x6CEDD302u,
    0x5CC202B7u, 0x64318CB2u, 0x2D251EBDu, 0x15D690B8u, 0x21096B84u, 0x19FAE581u,
    0x50EE778Eu, 0x681DF98Bu, 0x395181F6u, 0x01A20FF3u, 0x48B69DFCu, 0x704513F9u,
    0x449AE8C5u, 0x7C6966C0u, 0x357DF4CFu, 0x0D8E7ACAu, 0x09E05512u, 0x3113DB17u,
    0x78074918u, 0x40F4C71Du, 0x742B3C21u, 0x4CD8B224u, 0x05CC202Bu, 0x3D3FAE2Eu,
    0x6C73D653u, 0x54805856u, 0x1D94CA59u, 0x2567445Cu, 0x11B8BF60u, 0x294B3165u,
    0x605FA36Au, 0x58AC2D6Fu, 0x4F02A893u, 0x77F12696u, 0x3EE5B499u, 0x06163A9Cu,
    0x32C9C1A0u, 0x0A3A4FA5u, 0x432EDDAAu, 0x7BDD53AFu, 0x2A912BD2u, 0x1262A5D7u,
    0x5B7637D8u, 0x6385B9DDu, 0x575A42E1u, 0x6FA9CCE4u, 0x26BD5EEBu, 0x1E4ED0EEu,
    0x1A20FF36u, 0x22D37133u, 0x6BC7E33Cu, 0x53346D39u, 0x67EB9605u, 0x5F181800u,
    0x160C8A0Fu, 0x2EFF040Au, 0x7FB37C77u, 0x4740F272u, 0x0E54607Du, 0x36A7EE78u,
    0x02781544u, 0x3A8B9B41u, 0x739F094Eu, 0x4B6C874Bu, 0x7B4356FEu, 0x43B0D8FBu,
    0x0AA44AF4u, 0x3257C4F1u, 0x06883FCDu, 0x3E7BB1C8u, 0x776F23C7u, 0x4F9CADC2u,
    0x1ED0D5BFu, 0x26235BBAu, 0x6F37C9B5u, 0x57C447B0u, 0x631BBC8Cu, 0x5BE83289u,
    0x12FCA086u, 0x2A0F2E83u, 0x2E61015Bu, 0x16928F5Eu, 0x5F861D51u, 0x67759354u,
    0x53AA6868u, 0x6B59E66Du, 0x224D7462u, 0x1ABEFA67u, 0x4BF2821Au, 0x73010C1Fu,
    0x3A159E10u, 0x02E61015u, 0x3639EB29u, 0x0ECA652Cu, 0x47DEF723u, 0x7F2D7926u,
    0x27815449u, 0x1F72DA4Cu, 0x56664843u, 0x6E95C646u, 0x5A4A3D7Au, 0x62B9B37Fu,
    0x2BAD2170u, 0x135EAF75u, 0x4212D708u, 0x7AE1590Du, 0x33F5CB02u, 0x0B064507u,
    0x3FD9BE3Bu, 0x072A303Eu, 0x4E3EA231u, 0x76CD2C34u, 0x72A303ECu, 0x4A508DE9u,
    0x03441FE6u, 0x3BB791E3u, 0x0F686ADFu, 0x379BE4DAu, 0x7E8F76D5u, 0x467CF8D0u,
    0x173080ADu, 0x2FC30EA8u, 0x66D79CA7u, 0x5E2412A2u, 0x6AFBE99Eu, 0x5208679Bu,
    0x1B1CF594u, 0x23EF7B91u, 0x13C0AA24u, 0x2B332421u, 0x6227B62Eu, 0x5AD4382Bu,
    0x6E0BC317u, 0x56F84D12u, 0x1FECDF1Du, 0x271F5118u, 0x76532965u, 0x4EA0A760u,
    0x07B4356Fu, 0x3F47BB6Au, 0x0B984056u, 0x336BCE53u, 0x7A7F5C5Cu, 0x428CD259u,
    0x46E2FD81u, 0x7E117384u, 0x3705E18Bu, 0x0FF66F8Eu, 0x3B2994B2u, 0x03DA1AB7u,
    0x4ACE88B8u, 0x723D06BDu, 0x23717EC0u, 0x1B82F0C5u, 0x529662CAu, 0x6A65ECCFu,
    0x5EBA17F3u, 0x664999F6u, 0x2F5D0BF9u, 0x17AE85FCu,
};
inline uint32_t crcBoneTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kBoneTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

inline uint32_t hashEpochMix(const void* data, size_t n, uint32_t seed = 0x22FCC0C1u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xAC2D192Fu; k = (k << 14) | (k >> 18); k *= 0x5F331371u;
        h ^= k; h = (h << 14) | (h >> 18); h = h * 5 + 0xCDDC4DFFu;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xAC2D192Fu; t = (t << 14) | (t >> 18); t *= 0x5F331371u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

inline uint32_t hashIslandMixLite(const void* data, size_t n, uint32_t seed = 0x9052FD0Au) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xC2453C15u; k = (k << 15) | (k >> 17); k *= 0x5F466295u;
        h ^= k; h = (h << 14) | (h >> 18); h = h * 5 + 0xCFCD92A9u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xC2453C15u; t = (t << 15) | (t >> 17); t *= 0x5F466295u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

inline uint32_t hashHandleMixSparse(const void* data, size_t n, uint32_t seed = 0xBBBE39ACu) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x551368E9u; k = (k << 11) | (k >> 21); k *= 0xB2266C53u;
        h ^= k; h = (h << 14) | (h >> 18); h = h * 5 + 0x54C9E9E3u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x551368E9u; t = (t << 11) | (t >> 21); t *= 0xB2266C53u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// EpochRegistryLinear: generation-counted resource handles for frame-graph passes.
struct HandleEpochRegistryLinear { uint32_t index : 22; uint32_t gen : 12; };
template <typename T>
class EpochRegistryLinear {
public:
    HandleEpochRegistryLinear create(T v) {
        uint32_t i;
        if (!free_.empty()) { i = free_.back(); free_.pop_back(); }
        else { i = static_cast<uint32_t>(items_.size()); items_.emplace_back(); gens_.push_back(1); }
        items_[i] = std::move(v);
        return {i, gens_[i]};
    }
    T* get(HandleEpochRegistryLinear h) { return h.index < items_.size() && gens_[h.index] == h.gen ? &items_[h.index] : nullptr; }
    void destroy(HandleEpochRegistryLinear h) {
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

enum class CellStateOrdered : uint16_t {
    OneShot = 0,
    Interpolated = 2,
    Muted = 4,
    Dynamic = 3,
    Stalled = 8,
    Evicted = 5,
    Dirty = 24,
    Trigger = 7,
    Static = 32,
    None = 9,
    Reliable = 10,
    Lost = 11,
    Active = 12,
    Idle = 13,
    Predicted = 14,
    Streaming = 30,
    Unreliable = 64,
    Open = 68,
    Resident = 18,
    Corrected = 38,
    Staged = 80,
    Ducked = 84,
    Locked = 22,
    Ready = 92,
    Late = 96,
    Kinematic = 25,
    Looping = 26,
    Awake = 27,
    Ordered = 28,
    Faded = 58,
    Closed = 31,
    Unique = 124,
    Sequenced = 65,
    Sensor = 66,
    Shared = 69,
    Sleeping = 35,
    Duplicate = 72,
    Visible = 37
};
inline const char* toString(CellStateOrdered v) {
    switch (v) {
        case CellStateOrdered::OneShot: return "OneShot";
        case CellStateOrdered::Interpolated: return "Interpolated";
        case CellStateOrdered::Muted: return "Muted";
        case CellStateOrdered::Dynamic: return "Dynamic";
        case CellStateOrdered::Stalled: return "Stalled";
        case CellStateOrdered::Evicted: return "Evicted";
        case CellStateOrdered::Dirty: return "Dirty";
        case CellStateOrdered::Trigger: return "Trigger";
        case CellStateOrdered::Static: return "Static";
        case CellStateOrdered::None: return "None";
        case CellStateOrdered::Reliable: return "Reliable";
        case CellStateOrdered::Lost: return "Lost";
        case CellStateOrdered::Active: return "Active";
        case CellStateOrdered::Idle: return "Idle";
        case CellStateOrdered::Predicted: return "Predicted";
        case CellStateOrdered::Streaming: return "Streaming";
        case CellStateOrdered::Unreliable: return "Unreliable";
        case CellStateOrdered::Open: return "Open";
        case CellStateOrdered::Resident: return "Resident";
        case CellStateOrdered::Corrected: return "Corrected";
        case CellStateOrdered::Staged: return "Staged";
        case CellStateOrdered::Ducked: return "Ducked";
        case CellStateOrdered::Locked: return "Locked";
        case CellStateOrdered::Ready: return "Ready";
        case CellStateOrdered::Late: return "Late";
        case CellStateOrdered::Kinematic: return "Kinematic";
        case CellStateOrdered::Looping: return "Looping";
        case CellStateOrdered::Awake: return "Awake";
        case CellStateOrdered::Ordered: return "Ordered";
        case CellStateOrdered::Faded: return "Faded";
        case CellStateOrdered::Closed: return "Closed";
        case CellStateOrdered::Unique: return "Unique";
        case CellStateOrdered::Sequenced: return "Sequenced";
        case CellStateOrdered::Sensor: return "Sensor";
        case CellStateOrdered::Shared: return "Shared";
        case CellStateOrdered::Sleeping: return "Sleeping";
        case CellStateOrdered::Duplicate: return "Duplicate";
        case CellStateOrdered::Visible: return "Visible";
    }
    return "?";
}

enum class RegionKind : uint16_t {
    Sensor = 0,
    Corrected = 4,
    Lost = 5,
    Muted = 3,
    Idle = 8,
    Predicted = 10,
    Kinematic = 12,
    Late = 28,
    Queued = 9,
    Staged = 36,
    Dynamic = 20,
    Culled = 44,
    Draining = 48,
    Resolved = 13,
    Closed = 56,
    Open = 15,
    Faded = 32,
    Resident = 68,
    Shared = 37,
    OneShot = 19,
    Locked = 21,
    Awake = 22,
    Retired = 45,
    None = 46,
    Pending = 49,
    Ordered = 100,
    Visible = 104,
    Sequenced = 27,
    Trigger = 112,
    Unique = 116,
    Streaming = 120,
    Evicted = 31,
    Unreliable = 33,
    Duplicate = 34
};
inline const char* toString(RegionKind v) {
    switch (v) {
        case RegionKind::Sensor: return "Sensor";
        case RegionKind::Corrected: return "Corrected";
        case RegionKind::Lost: return "Lost";
        case RegionKind::Muted: return "Muted";
        case RegionKind::Idle: return "Idle";
        case RegionKind::Predicted: return "Predicted";
        case RegionKind::Kinematic: return "Kinematic";
        case RegionKind::Late: return "Late";
        case RegionKind::Queued: return "Queued";
        case RegionKind::Staged: return "Staged";
        case RegionKind::Dynamic: return "Dynamic";
        case RegionKind::Culled: return "Culled";
        case RegionKind::Draining: return "Draining";
        case RegionKind::Resolved: return "Resolved";
        case RegionKind::Closed: return "Closed";
        case RegionKind::Open: return "Open";
        case RegionKind::Faded: return "Faded";
        case RegionKind::Resident: return "Resident";
        case RegionKind::Shared: return "Shared";
        case RegionKind::OneShot: return "OneShot";
        case RegionKind::Locked: return "Locked";
        case RegionKind::Awake: return "Awake";
        case RegionKind::Retired: return "Retired";
        case RegionKind::None: return "None";
        case RegionKind::Pending: return "Pending";
        case RegionKind::Ordered: return "Ordered";
        case RegionKind::Visible: return "Visible";
        case RegionKind::Sequenced: return "Sequenced";
        case RegionKind::Trigger: return "Trigger";
        case RegionKind::Unique: return "Unique";
        case RegionKind::Streaming: return "Streaming";
        case RegionKind::Evicted: return "Evicted";
        case RegionKind::Unreliable: return "Unreliable";
        case RegionKind::Duplicate: return "Duplicate";
    }
    return "?";
}

} // namespace ath::render
