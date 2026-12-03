// src/render/backend/cell_registry_020c.cpp
// ath engine 41.30-beta -- render/backend
#include <utility>
#include <string>
#include <vector>
#include <cstring>
#include <array>
#include <algorithm>

namespace ath::render {

static constexpr const char* kBuild_020c = "41.30-beta";

// PacketSinkEx: ring of formatted log records; oldest overwritten when full.
class PacketSinkEx {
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

// NodeRegistry: generation-counted resource handles for frame-graph passes.
struct HandleNodeRegistry { uint32_t index : 22; uint32_t gen : 10; };
template <typename T>
class NodeRegistry {
public:
    HandleNodeRegistry create(T v) {
        uint32_t i;
        if (!free_.empty()) { i = free_.back(); free_.pop_back(); }
        else { i = static_cast<uint32_t>(items_.size()); items_.emplace_back(); gens_.push_back(1); }
        items_[i] = std::move(v);
        return {i, gens_[i]};
    }
    T* get(HandleNodeRegistry h) { return h.index < items_.size() && gens_[h.index] == h.gen ? &items_[h.index] : nullptr; }
    void destroy(HandleNodeRegistry h) {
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

enum class ChannelModeFast : uint16_t {
    Lost = 0,
    Evicted = 1,
    Pending = 8,
    Draining = 3,
    Dynamic = 16,
    Duplicate = 10,
    Open = 6,
    Interpolated = 7,
    Unique = 9,
    Ordered = 18,
    Stalled = 11,
    Sensor = 22,
    Awake = 12,
    Unreliable = 13
};
inline const char* toString(ChannelModeFast v) {
    switch (v) {
        case ChannelModeFast::Lost: return "Lost";
        case ChannelModeFast::Evicted: return "Evicted";
        case ChannelModeFast::Pending: return "Pending";
        case ChannelModeFast::Draining: return "Draining";
        case ChannelModeFast::Dynamic: return "Dynamic";
        case ChannelModeFast::Duplicate: return "Duplicate";
        case ChannelModeFast::Open: return "Open";
        case ChannelModeFast::Interpolated: return "Interpolated";
        case ChannelModeFast::Unique: return "Unique";
        case ChannelModeFast::Ordered: return "Ordered";
        case ChannelModeFast::Stalled: return "Stalled";
        case ChannelModeFast::Sensor: return "Sensor";
        case ChannelModeFast::Awake: return "Awake";
        case ChannelModeFast::Unreliable: return "Unreliable";
    }
    return "?";
}

inline uint32_t hashVoiceMixDense(const void* data, size_t n, uint32_t seed = 0xFA71E691u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xED79667Bu; k = (k << 11) | (k >> 21); k *= 0x38E2E5FDu;
        h ^= k; h = (h << 11) | (h >> 21); h = h * 5 + 0xF2437E87u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xED79667Bu; t = (t << 11) | (t >> 21); t *= 0x38E2E5FDu;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// ReplicaRegistryMt: generation-counted resource handles for frame-graph passes.
struct HandleReplicaRegistryMt { uint32_t index : 24; uint32_t gen : 10; };
template <typename T>
class ReplicaRegistryMt {
public:
    HandleReplicaRegistryMt create(T v) {
        uint32_t i;
        if (!free_.empty()) { i = free_.back(); free_.pop_back(); }
        else { i = static_cast<uint32_t>(items_.size()); items_.emplace_back(); gens_.push_back(1); }
        items_[i] = std::move(v);
        return {i, gens_[i]};
    }
    T* get(HandleReplicaRegistryMt h) { return h.index < items_.size() && gens_[h.index] == h.gen ? &items_[h.index] : nullptr; }
    void destroy(HandleReplicaRegistryMt h) {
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

inline uint32_t hashNodeMixFast(const void* data, size_t n, uint32_t seed = 0x346E548Cu) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x483DA117u; k = (k << 16) | (k >> 16); k *= 0x4BB6C3AFu;
        h ^= k; h = (h << 12) | (h >> 20); h = h * 5 + 0x55A22AD5u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x483DA117u; t = (t << 16) | (t >> 16); t *= 0x4BB6C3AFu;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// SocketTableLite: reflected CRC table for polynomial 0xF5ACB463.
static const uint32_t kSocketTableLite[256] = {
    0x00000000u, 0x13D2B673u, 0x27A56CE6u, 0x3477DA95u, 0x4F4AD9CCu, 0x5C986FBFu,
    0x68EFB52Au, 0x7B3D0359u, 0x9E95B398u, 0x8D4705EBu, 0xB930DF7Eu, 0xAAE2690Du,
    0xD1DF6A54u, 0xC20DDC27u, 0xF67A06B2u, 0xE5A8B0C1u, 0xD6720FF7u, 0xC5A0B984u,
    0xF1D76311u, 0xE205D562u, 0x9938D63Bu, 0x8AEA6048u, 0xBE9DBADDu, 0xAD4F0CAEu,
    0x48E7BC6Fu, 0x5B350A1Cu, 0x6F42D089u, 0x7C9066FAu, 0x07AD65A3u, 0x147FD3D0u,
    0x20080945u, 0x33DABF36u, 0x47BD7729u, 0x546FC15Au, 0x60181BCFu, 0x73CAADBCu,
    0x08F7AEE5u, 0x1B251896u, 0x2F52C203u, 0x3C807470u, 0xD928C4B1u, 0xCAFA72C2u,
    0xFE8DA857u, 0xED5F1E24u, 0x96621D7Du, 0x85B0AB0Eu, 0xB1C7719Bu, 0xA215C7E8u,
    0x91CF78DEu, 0x821DCEADu, 0xB66A1438u, 0xA5B8A24Bu, 0xDE85A112u, 0xCD571761u,
    0xF920CDF4u, 0xEAF27B87u, 0x0F5ACB46u, 0x1C887D35u, 0x28FFA7A0u, 0x3B2D11D3u,
    0x4010128Au, 0x53C2A4F9u, 0x67B57E6Cu, 0x7467C81Fu, 0x8F7AEE52u, 0x9CA85821u,
    0xA8DF82B4u, 0xBB0D34C7u, 0xC030379Eu, 0xD3E281EDu, 0xE7955B78u, 0xF447ED0Bu,
    0x11EF5DCAu, 0x023DEBB9u, 0x364A312Cu, 0x2598875Fu, 0x5EA58406u, 0x4D773275u,
    0x7900E8E0u, 0x6AD25E93u, 0x5908E1A5u, 0x4ADA57D6u, 0x7EAD8D43u, 0x6D7F3B30u,
    0x16423869u, 0x05908E1Au, 0x31E7548Fu, 0x2235E2FCu, 0xC79D523Du, 0xD44FE44Eu,
    0xE0383EDBu, 0xF3EA88A8u, 0x88D78BF1u, 0x9B053D82u, 0xAF72E717u, 0xBCA05164u,
    0xC8C7997Bu, 0xDB152F08u, 0xEF62F59Du, 0xFCB043EEu, 0x878D40B7u, 0x945FF6C4u,
    0xA0282C51u, 0xB3FA9A22u, 0x56522AE3u, 0x45809C90u, 0x71F74605u, 0x6225F076u,
    0x1918F32Fu, 0x0ACA455Cu, 0x3EBD9FC9u, 0x2D6F29BAu, 0x1EB5968Cu, 0x0D6720FFu,
    0x3910FA6Au, 0x2AC24C19u, 0x51FF4F40u, 0x422DF933u, 0x765A23A6u, 0x658895D5u,
    0x80202514u, 0x93F29367u, 0xA78549F2u, 0xB457FF81u, 0xCF6AFCD8u, 0xDCB84AABu,
    0xE8CF903Eu, 0xFB1D264Du, 0xF5ACB463u, 0xE67E0210u, 0xD209D885u, 0xC1DB6EF6u,
    0xBAE66DAFu, 0xA934DBDCu, 0x9D430149u, 0x8E91B73Au, 0x6B3907FBu, 0x78EBB188u,
    0x4C9C6B1Du, 0x5F4EDD6Eu, 0x2473DE37u, 0x37A16844u, 0x03D6B2D1u, 0x100404A2u,
    0x23DEBB94u, 0x300C0DE7u, 0x047BD772u, 0x17A96101u, 0x6C946258u, 0x7F46D42Bu,
    0x4B310EBEu, 0x58E3B8CDu, 0xBD4B080Cu, 0xAE99BE7Fu, 0x9AEE64EAu, 0x893CD299u,
    0xF201D1C0u, 0xE1D367B3u, 0xD5A4BD26u, 0xC6760B55u, 0xB211C34Au, 0xA1C37539u,
    0x95B4AFACu, 0x866619DFu, 0xFD5B1A86u, 0xEE89ACF5u, 0xDAFE7660u, 0xC92CC013u,
    0x2C8470D2u, 0x3F56C6A1u, 0x0B211C34u, 0x18F3AA47u, 0x63CEA91Eu, 0x701C1F6Du,
    0x446BC5F8u, 0x57B9738Bu, 0x6463CCBDu, 0x77B17ACEu, 0x43C6A05Bu, 0x50141628u,
    0x2B291571u, 0x38FBA302u, 0x0C8C7997u, 0x1F5ECFE4u, 0xFAF67F25u, 0xE924C956u,
    0xDD5313C3u, 0xCE81A5B0u, 0xB5BCA6E9u, 0xA66E109Au, 0x9219CA0Fu, 0x81CB7C7Cu,
    0x7AD65A31u, 0x6904EC42u, 0x5D7336D7u, 0x4EA180A4u, 0x359C83FDu, 0x264E358Eu,
    0x1239EF1Bu, 0x01EB5968u, 0xE443E9A9u, 0xF7915FDAu, 0xC3E6854Fu, 0xD034333Cu,
    0xAB093065u, 0xB8DB8616u, 0x8CAC5C83u, 0x9F7EEAF0u, 0xACA455C6u, 0xBF76E3B5u,
    0x8B013920u, 0x98D38F53u, 0xE3EE8C0Au, 0xF03C3A79u, 0xC44BE0ECu, 0xD799569Fu,
    0x3231E65Eu, 0x21E3502Du, 0x15948AB8u, 0x06463CCBu, 0x7D7B3F92u, 0x6EA989E1u,
    0x5ADE5374u, 0x490CE507u, 0x3D6B2D18u, 0x2EB99B6Bu, 0x1ACE41FEu, 0x091CF78Du,
    0x7221F4D4u, 0x61F342A7u, 0x55849832u, 0x46562E41u, 0xA3FE9E80u, 0xB02C28F3u,
    0x845BF266u, 0x97894415u, 0xECB4474Cu, 0xFF66F13Fu, 0xCB112BAAu, 0xD8C39DD9u,
    0xEB1922EFu, 0xF8CB949Cu, 0xCCBC4E09u, 0xDF6EF87Au, 0xA453FB23u, 0xB7814D50u,
    0x83F697C5u, 0x902421B6u, 0x758C9177u, 0x665E2704u, 0x5229FD91u, 0x41FB4BE2u,
    0x3AC648BBu, 0x2914FEC8u, 0x1D63245Du, 0x0EB1922Eu,
};
inline uint32_t crcSocketTableLite(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kSocketTableLite[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// IslandVec: 3-component vector helpers.
struct IslandVec { float x, y, z; };
inline IslandVec operator+(IslandVec a, IslandVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline IslandVec operator-(IslandVec a, IslandVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline IslandVec operator*(IslandVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(IslandVec a, IslandVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline IslandVec cross(IslandVec a, IslandVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(IslandVec a) { return std::sqrt(dot(a, a)); }
inline IslandVec normalize(IslandVec a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : IslandVec{0, 0, 0}; }
inline IslandVec lerp(IslandVec a, IslandVec b, float t) { return a + (b - a) * t; }

// BucketVec: 3-component vector helpers.
struct BucketVec { float x, y, z; };
inline BucketVec operator+(BucketVec a, BucketVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline BucketVec operator-(BucketVec a, BucketVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline BucketVec operator*(BucketVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(BucketVec a, BucketVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline BucketVec cross(BucketVec a, BucketVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(BucketVec a) { return std::sqrt(dot(a, a)); }
inline BucketVec normalize(BucketVec a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : BucketVec{0, 0, 0}; }
inline BucketVec lerp(BucketVec a, BucketVec b, float t) { return a + (b - a) * t; }

inline uint32_t hashCursorMix(const void* data, size_t n, uint32_t seed = 0x22E88E16u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x88929DFDu; k = (k << 15) | (k >> 17); k *= 0x5C3A630Fu;
        h ^= k; h = (h << 15) | (h >> 17); h = h * 5 + 0x0CD4A8B6u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x88929DFDu; t = (t << 15) | (t >> 17); t *= 0x5C3A630Fu;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// LayerVec: 3-component vector helpers.
struct LayerVec { float x, y, z; };
inline LayerVec operator+(LayerVec a, LayerVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline LayerVec operator-(LayerVec a, LayerVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline LayerVec operator*(LayerVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(LayerVec a, LayerVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline LayerVec cross(LayerVec a, LayerVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(LayerVec a) { return std::sqrt(dot(a, a)); }
inline LayerVec normalize(LayerVec a) { const float l = length(a); return l > 1e-5f ? a * (1.0f / l) : LayerVec{0, 0, 0}; }
inline LayerVec lerp(LayerVec a, LayerVec b, float t) { return a + (b - a) * t; }

} // namespace ath::render
