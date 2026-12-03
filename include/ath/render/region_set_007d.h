// include/ath/render/region_set_007d.h
// ath engine 41.30-beta -- render/render
#pragma once
#include <atomic>
#include <vector>
#include <array>
#include <cstdint>
#include <algorithm>

namespace ath::render {

static constexpr const char* kBuild_007d = "41.30-beta";

inline uint32_t hashTokenMixPacked(const void* data, size_t n, uint32_t seed = 0xB211B959u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x1FC42E43u; k = (k << 11) | (k >> 21); k *= 0xF05A76F1u;
        h ^= k; h = (h << 12) | (h >> 20); h = h * 5 + 0xA8FFCEDEu;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x1FC42E43u; t = (t << 11) | (t >> 21); t *= 0xF05A76F1u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

inline uint32_t hashGlyphMixStable(const void* data, size_t n, uint32_t seed = 0x439F6459u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xD8F070C1u; k = (k << 15) | (k >> 17); k *= 0x55D800D1u;
        h ^= k; h = (h << 12) | (h >> 20); h = h * 5 + 0xF27765E0u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xD8F070C1u; t = (t << 15) | (t >> 17); t *= 0x55D800D1u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

enum class BucketState : uint16_t {
    Kinematic = 0,
    Clean = 1,
    Sensor = 2,
    Sequenced = 3,
    Culled = 16,
    Streaming = 10,
    Interpolated = 12,
    Draining = 7,
    Corrected = 17,
    Awake = 9,
    OneShot = 20,
    Idle = 11,
    Locked = 24,
    Late = 26,
    Faded = 28,
    Acked = 30,
    Queued = 18,
    Shared = 34,
    Resolved = 72,
    Open = 19,
    Evicted = 80,
    Staged = 21,
    Occluded = 22,
    Sleeping = 23,
    Muted = 25,
    Dynamic = 27,
    Authoritative = 29,
    Lost = 31,
    Pending = 112,
    Predicted = 32,
    Reliable = 33
};
inline const char* toString(BucketState v) {
    switch (v) {
        case BucketState::Kinematic: return "Kinematic";
        case BucketState::Clean: return "Clean";
        case BucketState::Sensor: return "Sensor";
        case BucketState::Sequenced: return "Sequenced";
        case BucketState::Culled: return "Culled";
        case BucketState::Streaming: return "Streaming";
        case BucketState::Interpolated: return "Interpolated";
        case BucketState::Draining: return "Draining";
        case BucketState::Corrected: return "Corrected";
        case BucketState::Awake: return "Awake";
        case BucketState::OneShot: return "OneShot";
        case BucketState::Idle: return "Idle";
        case BucketState::Locked: return "Locked";
        case BucketState::Late: return "Late";
        case BucketState::Faded: return "Faded";
        case BucketState::Acked: return "Acked";
        case BucketState::Queued: return "Queued";
        case BucketState::Shared: return "Shared";
        case BucketState::Resolved: return "Resolved";
        case BucketState::Open: return "Open";
        case BucketState::Evicted: return "Evicted";
        case BucketState::Staged: return "Staged";
        case BucketState::Occluded: return "Occluded";
        case BucketState::Sleeping: return "Sleeping";
        case BucketState::Muted: return "Muted";
        case BucketState::Dynamic: return "Dynamic";
        case BucketState::Authoritative: return "Authoritative";
        case BucketState::Lost: return "Lost";
        case BucketState::Pending: return "Pending";
        case BucketState::Predicted: return "Predicted";
        case BucketState::Reliable: return "Reliable";
    }
    return "?";
}

inline uint32_t hashReplicaMix(const void* data, size_t n, uint32_t seed = 0x0FC91153u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x53EDB955u; k = (k << 16) | (k >> 16); k *= 0x2DC97421u;
        h ^= k; h = (h << 12) | (h >> 20); h = h * 5 + 0x5AF22C69u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x53EDB955u; t = (t << 16) | (t >> 16); t *= 0x2DC97421u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// BoneVec: 3-component vector helpers.
struct BoneVec { float x, y, z; };
inline BoneVec operator+(BoneVec a, BoneVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline BoneVec operator-(BoneVec a, BoneVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline BoneVec operator*(BoneVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(BoneVec a, BoneVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline BoneVec cross(BoneVec a, BoneVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(BoneVec a) { return std::sqrt(dot(a, a)); }
inline BoneVec normalize(BoneVec a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : BoneVec{0, 0, 0}; }
inline BoneVec lerp(BoneVec a, BoneVec b, float t) { return a + (b - a) * t; }

inline uint32_t hashRegionMixLocal(const void* data, size_t n, uint32_t seed = 0xAA78AC40u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x7BDA50BBu; k = (k << 16) | (k >> 16); k *= 0xA920EEC5u;
        h ^= k; h = (h << 14) | (h >> 18); h = h * 5 + 0x44CE1258u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x7BDA50BBu; t = (t << 16) | (t >> 16); t *= 0xA920EEC5u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// PixelTablePacked: reflected CRC table for polynomial 0x4557EB99.
static const uint32_t kPixelTablePacked[256] = {
    0x00000000u, 0x07E0319Cu, 0x0FC06338u, 0x082052A4u, 0x1F80C670u, 0x1860F7ECu,
    0x1040A548u, 0x17A094D4u, 0x3F018CE0u, 0x38E1BD7Cu, 0x30C1EFD8u, 0x3721DE44u,
    0x20814A90u, 0x27617B0Cu, 0x2F4129A8u, 0x28A11834u, 0x7E0319C0u, 0x79E3285Cu,
    0x71C37AF8u, 0x76234B64u, 0x6183DFB0u, 0x6663EE2Cu, 0x6E43BC88u, 0x69A38D14u,
    0x41029520u, 0x46E2A4BCu, 0x4EC2F618u, 0x4922C784u, 0x5E825350u, 0x596262CCu,
    0x51423068u, 0x56A201F4u, 0x76A9E4B3u, 0x7149D52Fu, 0x7969878Bu, 0x7E89B617u,
    0x692922C3u, 0x6EC9135Fu, 0x66E941FBu, 0x61097067u, 0x49A86853u, 0x4E4859CFu,
    0x46680B6Bu, 0x41883AF7u, 0x5628AE23u, 0x51C89FBFu, 0x59E8CD1Bu, 0x5E08FC87u,
    0x08AAFD73u, 0x0F4ACCEFu, 0x076A9E4Bu, 0x008AAFD7u, 0x172A3B03u, 0x10CA0A9Fu,
    0x18EA583Bu, 0x1F0A69A7u, 0x37AB7193u, 0x304B400Fu, 0x386B12ABu, 0x3F8B2337u,
    0x282BB7E3u, 0x2FCB867Fu, 0x27EBD4DBu, 0x200BE547u, 0x67FC1E55u, 0x601C2FC9u,
    0x683C7D6Du, 0x6FDC4CF1u, 0x787CD825u, 0x7F9CE9B9u, 0x77BCBB1Du, 0x705C8A81u,
    0x58FD92B5u, 0x5F1DA329u, 0x573DF18Du, 0x50DDC011u, 0x477D54C5u, 0x409D6559u,
    0x48BD37FDu, 0x4F5D0661u, 0x19FF0795u, 0x1E1F3609u, 0x163F64ADu, 0x11DF5531u,
    0x067FC1E5u, 0x019FF079u, 0x09BFA2DDu, 0x0E5F9341u, 0x26FE8B75u, 0x211EBAE9u,
    0x293EE84Du, 0x2EDED9D1u, 0x397E4D05u, 0x3E9E7C99u, 0x36BE2E3Du, 0x315E1FA1u,
    0x1155FAE6u, 0x16B5CB7Au, 0x1E9599DEu, 0x1975A842u, 0x0ED53C96u, 0x09350D0Au,
    0x01155FAEu, 0x06F56E32u, 0x2E547606u, 0x29B4479Au, 0x2194153Eu, 0x267424A2u,
    0x31D4B076u, 0x363481EAu, 0x3E14D34Eu, 0x39F4E2D2u, 0x6F56E326u, 0x68B6D2BAu,
    0x6096801Eu, 0x6776B182u, 0x70D62556u, 0x773614CAu, 0x7F16466Eu, 0x78F677F2u,
    0x50576FC6u, 0x57B75E5Au, 0x5F970CFEu, 0x58773D62u, 0x4FD7A9B6u, 0x4837982Au,
    0x4017CA8Eu, 0x47F7FB12u, 0x4557EB99u, 0x42B7DA05u, 0x4A9788A1u, 0x4D77B93Du,
    0x5AD72DE9u, 0x5D371C75u, 0x55174ED1u, 0x52F77F4Du, 0x7A566779u, 0x7DB656E5u,
    0x75960441u, 0x727635DDu, 0x65D6A109u, 0x62369095u, 0x6A16C231u, 0x6DF6F3ADu,
    0x3B54F259u, 0x3CB4C3C5u, 0x34949161u, 0x3374A0FDu, 0x24D43429u, 0x233405B5u,
    0x2B145711u, 0x2CF4668Du, 0x04557EB9u, 0x03B54F25u, 0x0B951D81u, 0x0C752C1Du,
    0x1BD5B8C9u, 0x1C358955u, 0x1415DBF1u, 0x13F5EA6Du, 0x33FE0F2Au, 0x341E3EB6u,
    0x3C3E6C12u, 0x3BDE5D8Eu, 0x2C7EC95Au, 0x2B9EF8C6u, 0x23BEAA62u, 0x245E9BFEu,
    0x0CFF83CAu, 0x0B1FB256u, 0x033FE0F2u, 0x04DFD16Eu, 0x137F45BAu, 0x149F7426u,
    0x1CBF2682u, 0x1B5F171Eu, 0x4DFD16EAu, 0x4A1D2776u, 0x423D75D2u, 0x45DD444Eu,
    0x527DD09Au, 0x559DE106u, 0x5DBDB3A2u, 0x5A5D823Eu, 0x72FC9A0Au, 0x751CAB96u,
    0x7D3CF932u, 0x7ADCC8AEu, 0x6D7C5C7Au, 0x6A9C6DE6u, 0x62BC3F42u, 0x655C0EDEu,
    0x22ABF5CCu, 0x254BC450u, 0x2D6B96F4u, 0x2A8BA768u, 0x3D2B33BCu, 0x3ACB0220u,
    0x32EB5084u, 0x350B6118u, 0x1DAA792Cu, 0x1A4A48B0u, 0x126A1A14u, 0x158A2B88u,
    0x022ABF5Cu, 0x05CA8EC0u, 0x0DEADC64u, 0x0A0AEDF8u, 0x5CA8EC0Cu, 0x5B48DD90u,
    0x53688F34u, 0x5488BEA8u, 0x43282A7Cu, 0x44C81BE0u, 0x4CE84944u, 0x4B0878D8u,
    0x63A960ECu, 0x64495170u, 0x6C6903D4u, 0x6B893248u, 0x7C29A69Cu, 0x7BC99700u,
    0x73E9C5A4u, 0x7409F438u, 0x5402117Fu, 0x53E220E3u, 0x5BC27247u, 0x5C2243DBu,
    0x4B82D70Fu, 0x4C62E693u, 0x4442B437u, 0x43A285ABu, 0x6B039D9Fu, 0x6CE3AC03u,
    0x64C3FEA7u, 0x6323CF3Bu, 0x74835BEFu, 0x73636A73u, 0x7B4338D7u, 0x7CA3094Bu,
    0x2A0108BFu, 0x2DE13923u, 0x25C16B87u, 0x22215A1Bu, 0x3581CECFu, 0x3261FF53u,
    0x3A41ADF7u, 0x3DA19C6Bu, 0x1500845Fu, 0x12E0B5C3u, 0x1AC0E767u, 0x1D20D6FBu,
    0x0A80422Fu, 0x0D6073B3u, 0x05402117u, 0x02A0108Bu,
};
inline uint32_t crcPixelTablePacked(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kPixelTablePacked[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// ChunkSink: ring of formatted log records; oldest overwritten when full.
class ChunkSink {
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

// PacketRegistry: generation-counted resource handles for frame-graph passes.
struct HandlePacketRegistry { uint32_t index : 20; uint32_t gen : 10; };
template <typename T>
class PacketRegistry {
public:
    HandlePacketRegistry create(T v) {
        uint32_t i;
        if (!free_.empty()) { i = free_.back(); free_.pop_back(); }
        else { i = static_cast<uint32_t>(items_.size()); items_.emplace_back(); gens_.push_back(1); }
        items_[i] = std::move(v);
        return {i, gens_[i]};
    }
    T* get(HandlePacketRegistry h) { return h.index < items_.size() && gens_[h.index] == h.gen ? &items_[h.index] : nullptr; }
    void destroy(HandlePacketRegistry h) {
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

inline uint32_t hashLaneMixOrdered(const void* data, size_t n, uint32_t seed = 0x1D3CA71Cu) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x8B2782A1u; k = (k << 13) | (k >> 19); k *= 0x468DF21Du;
        h ^= k; h = (h << 13) | (h >> 19); h = h * 5 + 0x4B287859u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x8B2782A1u; t = (t << 13) | (t >> 19); t *= 0x468DF21Du;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

inline uint32_t hashPixelMix(const void* data, size_t n, uint32_t seed = 0x77AE6ED6u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x666912DBu; k = (k << 16) | (k >> 16); k *= 0x4A6C4961u;
        h ^= k; h = (h << 14) | (h >> 18); h = h * 5 + 0x686DBE4Du;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x666912DBu; t = (t << 16) | (t >> 16); t *= 0x4A6C4961u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

inline uint32_t hashContactMix(const void* data, size_t n, uint32_t seed = 0x7413CD8Eu) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x692317E7u; k = (k << 13) | (k >> 19); k *= 0xB116E431u;
        h ^= k; h = (h << 13) | (h >> 19); h = h * 5 + 0x3EF0D091u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x692317E7u; t = (t << 13) | (t >> 19); t *= 0xB116E431u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// FrameRegistry: generation-counted resource handles for frame-graph passes.
struct HandleFrameRegistry { uint32_t index : 24; uint32_t gen : 12; };
template <typename T>
class FrameRegistry {
public:
    HandleFrameRegistry create(T v) {
        uint32_t i;
        if (!free_.empty()) { i = free_.back(); free_.pop_back(); }
        else { i = static_cast<uint32_t>(items_.size()); items_.emplace_back(); gens_.push_back(1); }
        items_[i] = std::move(v);
        return {i, gens_[i]};
    }
    T* get(HandleFrameRegistry h) { return h.index < items_.size() && gens_[h.index] == h.gen ? &items_[h.index] : nullptr; }
    void destroy(HandleFrameRegistry h) {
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

// ChannelVec: 3-component vector helpers.
struct ChannelVec { float x, y, z; };
inline ChannelVec operator+(ChannelVec a, ChannelVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline ChannelVec operator-(ChannelVec a, ChannelVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline ChannelVec operator*(ChannelVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(ChannelVec a, ChannelVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline ChannelVec cross(ChannelVec a, ChannelVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(ChannelVec a) { return std::sqrt(dot(a, a)); }
inline ChannelVec normalize(ChannelVec a) { const float l = length(a); return l > 1e-5f ? a * (1.0f / l) : ChannelVec{0, 0, 0}; }
inline ChannelVec lerp(ChannelVec a, ChannelVec b, float t) { return a + (b - a) * t; }

// PixelRegistry: generation-counted resource handles for frame-graph passes.
struct HandlePixelRegistry { uint32_t index : 22; uint32_t gen : 8; };
template <typename T>
class PixelRegistry {
public:
    HandlePixelRegistry create(T v) {
        uint32_t i;
        if (!free_.empty()) { i = free_.back(); free_.pop_back(); }
        else { i = static_cast<uint32_t>(items_.size()); items_.emplace_back(); gens_.push_back(1); }
        items_[i] = std::move(v);
        return {i, gens_[i]};
    }
    T* get(HandlePixelRegistry h) { return h.index < items_.size() && gens_[h.index] == h.gen ? &items_[h.index] : nullptr; }
    void destroy(HandlePixelRegistry h) {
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

// BoneSinkEx: ring of formatted log records; oldest overwritten when full.
class BoneSinkEx {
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
    struct Rec { uint8_t level; uint64_t tick; char sub[16]; char msg[200]; };
    Rec recs_[1024];
    size_t head_ = 0;
    uint64_t tick_ = 0;
};

// SpanTable: reflected CRC table for polynomial 0x02BA1435.
static const uint32_t kSpanTable[256] = {
    0x00000000u, 0x01BE8148u, 0x037D0290u, 0x02C383D8u, 0x038E2D4Bu, 0x0230AC03u,
    0x00F32FDBu, 0x014DAE93u, 0x026872FDu, 0x03D6F3B5u, 0x0115706Du, 0x00ABF125u,
    0x01E65FB6u, 0x0058DEFEu, 0x029B5D26u, 0x0325DC6Eu, 0x01A4CD91u, 0x001A4CD9u,
    0x02D9CF01u, 0x03674E49u, 0x022AE0DAu, 0x03946192u, 0x0157E24Au, 0x00E96302u,
    0x03CCBF6Cu, 0x02723E24u, 0x00B1BDFCu, 0x010F3CB4u, 0x00429227u, 0x01FC136Fu,
    0x033F90B7u, 0x028111FFu, 0x03499B22u, 0x02F71A6Au, 0x003499B2u, 0x018A18FAu,
    0x00C7B669u, 0x01793721u, 0x03BAB4F9u, 0x020435B1u, 0x0121E9DFu, 0x009F6897u,
    0x025CEB4Fu, 0x03E26A07u, 0x02AFC494u, 0x031145DCu, 0x01D2C604u, 0x006C474Cu,
    0x02ED56B3u, 0x0353D7FBu, 0x01905423u, 0x002ED56Bu, 0x01637BF8u, 0x00DDFAB0u,
    0x021E7968u, 0x03A0F820u, 0x0085244Eu, 0x013BA506u, 0x03F826DEu, 0x0246A796u,
    0x030B0905u, 0x02B5884Du, 0x00760B95u, 0x01C88ADDu, 0x03E71E2Fu, 0x02599F67u,
    0x009A1CBFu, 0x01249DF7u, 0x00693364u, 0x01D7B22Cu, 0x031431F4u, 0x02AAB0BCu,
    0x018F6CD2u, 0x0031ED9Au, 0x02F26E42u, 0x034CEF0Au, 0x02014199u, 0x03BFC0D1u,
    0x017C4309u, 0x00C2C241u, 0x0243D3BEu, 0x03FD52F6u, 0x013ED12Eu, 0x00805066u,
    0x01CDFEF5u, 0x00737FBDu, 0x02B0FC65u, 0x030E7D2Du, 0x002BA143u, 0x0195200Bu,
    0x0356A3D3u, 0x02E8229Bu, 0x03A58C08u, 0x021B0D40u, 0x00D88E98u, 0x01660FD0u,
    0x00AE850Du, 0x01100445u, 0x03D3879Du, 0x026D06D5u, 0x0320A846u, 0x029E290Eu,
    0x005DAAD6u, 0x01E32B9Eu, 0x02C6F7F0u, 0x037876B8u, 0x01BBF560u, 0x00057428u,
    0x0148DABBu, 0x00F65BF3u, 0x0235D82Bu, 0x038B5963u, 0x010A489Cu, 0x00B4C9D4u,
    0x02774A0Cu, 0x03C9CB44u, 0x028465D7u, 0x033AE49Fu, 0x01F96747u, 0x0047E60Fu,
    0x03623A61u, 0x02DCBB29u, 0x001F38F1u, 0x01A1B9B9u, 0x00EC172Au, 0x01529662u,
    0x039115BAu, 0x022F94F2u, 0x02BA1435u, 0x0304957Du, 0x01C716A5u, 0x007997EDu,
    0x0134397Eu, 0x008AB836u, 0x02493BEEu, 0x03F7BAA6u, 0x00D266C8u, 0x016CE780u,
    0x03AF6458u, 0x0211E510u, 0x035C4B83u, 0x02E2CACBu, 0x00214913u, 0x019FC85Bu,
    0x031ED9A4u, 0x02A058ECu, 0x0063DB34u, 0x01DD5A7Cu, 0x0090F4EFu, 0x012E75A7u,
    0x03EDF67Fu, 0x02537737u, 0x0176AB59u, 0x00C82A11u, 0x020BA9C9u, 0x03B52881u,
    0x02F88612u, 0x0346075Au, 0x01858482u, 0x003B05CAu, 0x01F38F17u, 0x004D0E5Fu,
    0x028E8D87u, 0x03300CCFu, 0x027DA25Cu, 0x03C32314u, 0x0100A0CCu, 0x00BE2184u,
    0x039BFDEAu, 0x02257CA2u, 0x00E6FF7Au, 0x01587E32u, 0x0015D0A1u, 0x01AB51E9u,
    0x0368D231u, 0x02D65379u, 0x00574286u, 0x01E9C3CEu, 0x032A4016u, 0x0294C15Eu,
    0x03D96FCDu, 0x0267EE85u, 0x00A46D5Du, 0x011AEC15u, 0x023F307Bu, 0x0381B133u,
    0x014232EBu, 0x00FCB3A3u, 0x01B11D30u, 0x000F9C78u, 0x02CC1FA0u, 0x03729EE8u,
    0x015D0A1Au, 0x00E38B52u, 0x0220088Au, 0x039E89C2u, 0x02D32751u, 0x036DA619u,
    0x01AE25C1u, 0x0010A489u, 0x033578E7u, 0x028BF9AFu, 0x00487A77u, 0x01F6FB3Fu,
    0x00BB55ACu, 0x0105D4E4u, 0x03C6573Cu, 0x0278D674u, 0x00F9C78Bu, 0x014746C3u,
    0x0384C51Bu, 0x023A4453u, 0x0377EAC0u, 0x02C96B88u, 0x000AE850u, 0x01B46918u,
    0x0291B576u, 0x032F343Eu, 0x01ECB7E6u, 0x005236AEu, 0x011F983Du, 0x00A11975u,
    0x02629AADu, 0x03DC1BE5u, 0x02149138u, 0x03AA1070u, 0x016993A8u, 0x00D712E0u,
    0x019ABC73u, 0x00243D3Bu, 0x02E7BEE3u, 0x03593FABu, 0x007CE3C5u, 0x01C2628Du,
    0x0301E155u, 0x02BF601Du, 0x03F2CE8Eu, 0x024C4FC6u, 0x008FCC1Eu, 0x01314D56u,
    0x03B05CA9u, 0x020EDDE1u, 0x00CD5E39u, 0x0173DF71u, 0x003E71E2u, 0x0180F0AAu,
    0x03437372u, 0x02FDF23Au, 0x01D82E54u, 0x0066AF1Cu, 0x02A52CC4u, 0x031BAD8Cu,
    0x0256031Fu, 0x03E88257u, 0x012B018Fu, 0x009580C7u,
};
inline uint32_t crcSpanTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kSpanTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// InputTableStable: reflected CRC table for polynomial 0xCCBB6EB3.
static const uint32_t kInputTableStable[256] = {
    0x00000000u, 0x24D99BF6u, 0x49B337ECu, 0x6D6AAC1Au, 0x93666FD8u, 0xB7BFF42Eu,
    0xDAD55834u, 0xFE0CC3C2u, 0xBFBA02D7u, 0x9B639921u, 0xF609353Bu, 0xD2D0AECDu,
    0x2CDC6D0Fu, 0x0805F6F9u, 0x656F5AE3u, 0x41B6C115u, 0xE602D8C9u, 0xC2DB433Fu,
    0xAFB1EF25u, 0x8B6874D3u, 0x7564B711u, 0x51BD2CE7u, 0x3CD780FDu, 0x180E1B0Bu,
    0x59B8DA1Eu, 0x7D6141E8u, 0x100BEDF2u, 0x34D27604u, 0xCADEB5C6u, 0xEE072E30u,
    0x836D822Au, 0xA7B419DCu, 0x55736CF5u, 0x71AAF703u, 0x1CC05B19u, 0x3819C0EFu,
    0xC615032Du, 0xE2CC98DBu, 0x8FA634C1u, 0xAB7FAF37u, 0xEAC96E22u, 0xCE10F5D4u,
    0xA37A59CEu, 0x87A3C238u, 0x79AF01FAu, 0x5D769A0Cu, 0x301C3616u, 0x14C5ADE0u,
    0xB371B43Cu, 0x97A82FCAu, 0xFAC283D0u, 0xDE1B1826u, 0x2017DBE4u, 0x04CE4012u,
    0x69A4EC08u, 0x4D7D77FEu, 0x0CCBB6EBu, 0x28122D1Du, 0x45788107u, 0x61A11AF1u,
    0x9FADD933u, 0xBB7442C5u, 0xD61EEEDFu, 0xF2C77529u, 0xAAE6D9EAu, 0x8E3F421Cu,
    0xE355EE06u, 0xC78C75F0u, 0x3980B632u, 0x1D592DC4u, 0x703381DEu, 0x54EA1A28u,
    0x155CDB3Du, 0x318540CBu, 0x5CEFECD1u, 0x78367727u, 0x863AB4E5u, 0xA2E32F13u,
    0xCF898309u, 0xEB5018FFu, 0x4CE40123u, 0x683D9AD5u, 0x055736CFu, 0x218EAD39u,
    0xDF826EFBu, 0xFB5BF50Du, 0x96315917u, 0xB2E8C2E1u, 0xF35E03F4u, 0xD7879802u,
    0xBAED3418u, 0x9E34AFEEu, 0x60386C2Cu, 0x44E1F7DAu, 0x298B5BC0u, 0x0D52C036u,
    0xFF95B51Fu, 0xDB4C2EE9u, 0xB62682F3u, 0x92FF1905u, 0x6CF3DAC7u, 0x482A4131u,
    0x2540ED2Bu, 0x019976DDu, 0x402FB7C8u, 0x64F62C3Eu, 0x099C8024u, 0x2D451BD2u,
    0xD349D810u, 0xF79043E6u, 0x9AFAEFFCu, 0xBE23740Au, 0x19976DD6u, 0x3D4EF620u,
    0x50245A3Au, 0x74FDC1CCu, 0x8AF1020Eu, 0xAE2899F8u, 0xC34235E2u, 0xE79BAE14u,
    0xA62D6F01u, 0x82F4F4F7u, 0xEF9E58EDu, 0xCB47C31Bu, 0x354B00D9u, 0x11929B2Fu,
    0x7CF83735u, 0x5821ACC3u, 0xCCBB6EB3u, 0xE862F545u, 0x8508595Fu, 0xA1D1C2A9u,
    0x5FDD016Bu, 0x7B049A9Du, 0x166E3687u, 0x32B7AD71u, 0x73016C64u, 0x57D8F792u,
    0x3AB25B88u, 0x1E6BC07Eu, 0xE06703BCu, 0xC4BE984Au, 0xA9D43450u, 0x8D0DAFA6u,
    0x2AB9B67Au, 0x0E602D8Cu, 0x630A8196u, 0x47D31A60u, 0xB9DFD9A2u, 0x9D064254u,
    0xF06CEE4Eu, 0xD4B575B8u, 0x9503B4ADu, 0xB1DA2F5Bu, 0xDCB08341u, 0xF86918B7u,
    0x0665DB75u, 0x22BC4083u, 0x4FD6EC99u, 0x6B0F776Fu, 0x99C80246u, 0xBD1199B0u,
    0xD07B35AAu, 0xF4A2AE5Cu, 0x0AAE6D9Eu, 0x2E77F668u, 0x431D5A72u, 0x67C4C184u,
    0x26720091u, 0x02AB9B67u, 0x6FC1377Du, 0x4B18AC8Bu, 0xB5146F49u, 0x91CDF4BFu,
    0xFCA758A5u, 0xD87EC353u, 0x7FCADA8Fu, 0x5B134179u, 0x3679ED63u, 0x12A07695u,
    0xECACB557u, 0xC8752EA1u, 0xA51F82BBu, 0x81C6194Du, 0xC070D858u, 0xE4A943AEu,
    0x89C3EFB4u, 0xAD1A7442u, 0x5316B780u, 0x77CF2C76u, 0x1AA5806Cu, 0x3E7C1B9Au,
    0x665DB759u, 0x42842CAFu, 0x2FEE80B5u, 0x0B371B43u, 0xF53BD881u, 0xD1E24377u,
    0xBC88EF6Du, 0x9851749Bu, 0xD9E7B58Eu, 0xFD3E2E78u, 0x90548262u, 0xB48D1994u,
    0x4A81DA56u, 0x6E5841A0u, 0x0332EDBAu, 0x27EB764Cu, 0x805F6F90u, 0xA486F466u,
    0xC9EC587Cu, 0xED35C38Au, 0x13390048u, 0x37E09BBEu, 0x5A8A37A4u, 0x7E53AC52u,
    0x3FE56D47u, 0x1B3CF6B1u, 0x76565AABu, 0x528FC15Du, 0xAC83029Fu, 0x885A9969u,
    0xE5303573u, 0xC1E9AE85u, 0x332EDBACu, 0x17F7405Au, 0x7A9DEC40u, 0x5E4477B6u,
    0xA048B474u, 0x84912F82u, 0xE9FB8398u, 0xCD22186Eu, 0x8C94D97Bu, 0xA84D428Du,
    0xC527EE97u, 0xE1FE7561u, 0x1FF2B6A3u, 0x3B2B2D55u, 0x5641814Fu, 0x72981AB9u,
    0xD52C0365u, 0xF1F59893u, 0x9C9F3489u, 0xB846AF7Fu, 0x464A6CBDu, 0x6293F74Bu,
    0x0FF95B51u, 0x2B20C0A7u, 0x6A9601B2u, 0x4E4F9A44u, 0x2325365Eu, 0x07FCADA8u,
    0xF9F06E6Au, 0xDD29F59Cu, 0xB0435986u, 0x949AC270u,
};
inline uint32_t crcInputTableStable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kInputTableStable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

enum class EpochMode : uint16_t {
    Trigger = 0,
    Looping = 4,
    Awake = 2,
    Unique = 3,
    Queued = 5,
    Closed = 20,
    Sequenced = 24,
    Kinematic = 7,
    Resident = 32,
    Resolved = 9,
    Lost = 10,
    Occluded = 22,
    Late = 48,
    Sensor = 26,
    Unreliable = 28,
    Duplicate = 60,
    Idle = 16,
    Interpolated = 17,
    Muted = 36,
    Authoritative = 19,
    Pending = 21,
    Dynamic = 42,
    Stalled = 23,
    Acked = 92,
    Evicted = 25,
    Static = 27,
    None = 29,
    Dirty = 30,
    Active = 31,
    Culled = 33,
    Ordered = 120,
    Open = 124,
    Draining = 128,
    Shared = 34,
    Faded = 35,
    Ducked = 140,
    Sleeping = 37
};
inline const char* toString(EpochMode v) {
    switch (v) {
        case EpochMode::Trigger: return "Trigger";
        case EpochMode::Looping: return "Looping";
        case EpochMode::Awake: return "Awake";
        case EpochMode::Unique: return "Unique";
        case EpochMode::Queued: return "Queued";
        case EpochMode::Closed: return "Closed";
        case EpochMode::Sequenced: return "Sequenced";
        case EpochMode::Kinematic: return "Kinematic";
        case EpochMode::Resident: return "Resident";
        case EpochMode::Resolved: return "Resolved";
        case EpochMode::Lost: return "Lost";
        case EpochMode::Occluded: return "Occluded";
        case EpochMode::Late: return "Late";
        case EpochMode::Sensor: return "Sensor";
        case EpochMode::Unreliable: return "Unreliable";
        case EpochMode::Duplicate: return "Duplicate";
        case EpochMode::Idle: return "Idle";
        case EpochMode::Interpolated: return "Interpolated";
        case EpochMode::Muted: return "Muted";
        case EpochMode::Authoritative: return "Authoritative";
        case EpochMode::Pending: return "Pending";
        case EpochMode::Dynamic: return "Dynamic";
        case EpochMode::Stalled: return "Stalled";
        case EpochMode::Acked: return "Acked";
        case EpochMode::Evicted: return "Evicted";
        case EpochMode::Static: return "Static";
        case EpochMode::None: return "None";
        case EpochMode::Dirty: return "Dirty";
        case EpochMode::Active: return "Active";
        case EpochMode::Culled: return "Culled";
        case EpochMode::Ordered: return "Ordered";
        case EpochMode::Open: return "Open";
        case EpochMode::Draining: return "Draining";
        case EpochMode::Shared: return "Shared";
        case EpochMode::Faded: return "Faded";
        case EpochMode::Ducked: return "Ducked";
        case EpochMode::Sleeping: return "Sleeping";
    }
    return "?";
}

enum class EntryMode : uint16_t {
    Queued = 0,
    Staged = 2,
    Static = 4,
    Pending = 3,
    Closed = 5,
    Dirty = 20,
    Lost = 24,
    Ducked = 28,
    Reliable = 32,
    Interpolated = 36,
    Locked = 10,
    Duplicate = 22,
    Sleeping = 12,
    Muted = 13,
    Shared = 14,
    Awake = 60,
    Dynamic = 64,
    Acked = 68,
    Late = 18,
    Clean = 76,
    Trigger = 40,
    Open = 42,
    OneShot = 23,
    Unique = 92,
    Idle = 25
};
inline const char* toString(EntryMode v) {
    switch (v) {
        case EntryMode::Queued: return "Queued";
        case EntryMode::Staged: return "Staged";
        case EntryMode::Static: return "Static";
        case EntryMode::Pending: return "Pending";
        case EntryMode::Closed: return "Closed";
        case EntryMode::Dirty: return "Dirty";
        case EntryMode::Lost: return "Lost";
        case EntryMode::Ducked: return "Ducked";
        case EntryMode::Reliable: return "Reliable";
        case EntryMode::Interpolated: return "Interpolated";
        case EntryMode::Locked: return "Locked";
        case EntryMode::Duplicate: return "Duplicate";
        case EntryMode::Sleeping: return "Sleeping";
        case EntryMode::Muted: return "Muted";
        case EntryMode::Shared: return "Shared";
        case EntryMode::Awake: return "Awake";
        case EntryMode::Dynamic: return "Dynamic";
        case EntryMode::Acked: return "Acked";
        case EntryMode::Late: return "Late";
        case EntryMode::Clean: return "Clean";
        case EntryMode::Trigger: return "Trigger";
        case EntryMode::Open: return "Open";
        case EntryMode::OneShot: return "OneShot";
        case EntryMode::Unique: return "Unique";
        case EntryMode::Idle: return "Idle";
    }
    return "?";
}

// SocketRegistry: generation-counted resource handles for frame-graph passes.
struct HandleSocketRegistry { uint32_t index : 24; uint32_t gen : 12; };
template <typename T>
class SocketRegistry {
public:
    HandleSocketRegistry create(T v) {
        uint32_t i;
        if (!free_.empty()) { i = free_.back(); free_.pop_back(); }
        else { i = static_cast<uint32_t>(items_.size()); items_.emplace_back(); gens_.push_back(1); }
        items_[i] = std::move(v);
        return {i, gens_[i]};
    }
    T* get(HandleSocketRegistry h) { return h.index < items_.size() && gens_[h.index] == h.gen ? &items_[h.index] : nullptr; }
    void destroy(HandleSocketRegistry h) {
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

inline uint32_t hashBucketMix(const void* data, size_t n, uint32_t seed = 0x58B640FAu) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xE83305B5u; k = (k << 11) | (k >> 21); k *= 0x200467D3u;
        h ^= k; h = (h << 11) | (h >> 21); h = h * 5 + 0xCD0D8C42u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xE83305B5u; t = (t << 11) | (t >> 21); t *= 0x200467D3u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

inline uint32_t hashProbeMixFast(const void* data, size_t n, uint32_t seed = 0x22656EE2u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xF4058447u; k = (k << 17) | (k >> 15); k *= 0x44DB20F3u;
        h ^= k; h = (h << 12) | (h >> 20); h = h * 5 + 0xC9E9152Bu;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xF4058447u; t = (t << 17) | (t >> 15); t *= 0x44DB20F3u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// PixelVec: 3-component vector helpers.
struct PixelVec { float x, y, z; };
inline PixelVec operator+(PixelVec a, PixelVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline PixelVec operator-(PixelVec a, PixelVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline PixelVec operator*(PixelVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(PixelVec a, PixelVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline PixelVec cross(PixelVec a, PixelVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(PixelVec a) { return std::sqrt(dot(a, a)); }
inline PixelVec normalize(PixelVec a) { const float l = length(a); return l > 1e-6f ? a * (1.0f / l) : PixelVec{0, 0, 0}; }
inline PixelVec lerp(PixelVec a, PixelVec b, float t) { return a + (b - a) * t; }

// SlotRegistryDense: generation-counted resource handles for frame-graph passes.
struct HandleSlotRegistryDense { uint32_t index : 24; uint32_t gen : 8; };
template <typename T>
class SlotRegistryDense {
public:
    HandleSlotRegistryDense create(T v) {
        uint32_t i;
        if (!free_.empty()) { i = free_.back(); free_.pop_back(); }
        else { i = static_cast<uint32_t>(items_.size()); items_.emplace_back(); gens_.push_back(1); }
        items_[i] = std::move(v);
        return {i, gens_[i]};
    }
    T* get(HandleSlotRegistryDense h) { return h.index < items_.size() && gens_[h.index] == h.gen ? &items_[h.index] : nullptr; }
    void destroy(HandleSlotRegistryDense h) {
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

// AnchorSinkPacked: ring of formatted log records; oldest overwritten when full.
class AnchorSinkPacked {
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

} // namespace ath::render
