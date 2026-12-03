// src/render/backend/island_buffer_0650.h
// ath engine 41.30-beta -- render/backend
#pragma once
#include <array>
#include <cstdint>
#include <cstring>
#include <vector>
#include <cstdlib>

namespace ath::render {

static constexpr const char* kBuild_0650 = "41.30-beta";

// BatchRegistry: generation-counted resource handles for frame-graph passes.
struct HandleBatchRegistry { uint32_t index : 20; uint32_t gen : 8; };
template <typename T>
class BatchRegistry {
public:
    HandleBatchRegistry create(T v) {
        uint32_t i;
        if (!free_.empty()) { i = free_.back(); free_.pop_back(); }
        else { i = static_cast<uint32_t>(items_.size()); items_.emplace_back(); gens_.push_back(1); }
        items_[i] = std::move(v);
        return {i, gens_[i]};
    }
    T* get(HandleBatchRegistry h) { return h.index < items_.size() && gens_[h.index] == h.gen ? &items_[h.index] : nullptr; }
    void destroy(HandleBatchRegistry h) {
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

inline uint32_t hashNodeMix(const void* data, size_t n, uint32_t seed = 0x91EDAAD1u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xFBBE0583u; k = (k << 15) | (k >> 17); k *= 0xDE897353u;
        h ^= k; h = (h << 14) | (h >> 18); h = h * 5 + 0x4DE14AD1u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xFBBE0583u; t = (t << 15) | (t >> 17); t *= 0xDE897353u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// GlyphTable: reflected CRC table for polynomial 0xCFB74BF9.
static const uint32_t kGlyphTable[256] = {
    0x00000000u, 0xA04B935Du, 0xDFF9B149u, 0x7FB22214u, 0x209DF561u, 0x80D6663Cu,
    0xFF644428u, 0x5F2FD775u, 0x413BEAC2u, 0xE170799Fu, 0x9EC25B8Bu, 0x3E89C8D6u,
    0x61A61FA3u, 0xC1ED8CFEu, 0xBE5FAEEAu, 0x1E143DB7u, 0x8277D584u, 0x223C46D9u,
    0x5D8E64CDu, 0xFDC5F790u, 0xA2EA20E5u, 0x02A1B3B8u, 0x7D1391ACu, 0xDD5802F1u,
    0xC34C3F46u, 0x6307AC1Bu, 0x1CB58E0Fu, 0xBCFE1D52u, 0xE3D1CA27u, 0x439A597Au,
    0x3C287B6Eu, 0x9C63E833u, 0x9B813CFBu, 0x3BCAAFA6u, 0x44788DB2u, 0xE4331EEFu,
    0xBB1CC99Au, 0x1B575AC7u, 0x64E578D3u, 0xC4AEEB8Eu, 0xDABAD639u, 0x7AF14564u,
    0x05436770u, 0xA508F42Du, 0xFA272358u, 0x5A6CB005u, 0x25DE9211u, 0x8595014Cu,
    0x19F6E97Fu, 0xB9BD7A22u, 0xC60F5836u, 0x6644CB6Bu, 0x396B1C1Eu, 0x99208F43u,
    0xE692AD57u, 0x46D93E0Au, 0x58CD03BDu, 0xF88690E0u, 0x8734B2F4u, 0x277F21A9u,
    0x7850F6DCu, 0xD81B6581u, 0xA7A94795u, 0x07E2D4C8u, 0xA86CEE05u, 0x08277D58u,
    0x77955F4Cu, 0xD7DECC11u, 0x88F11B64u, 0x28BA8839u, 0x5708AA2Du, 0xF7433970u,
    0xE95704C7u, 0x491C979Au, 0x36AEB58Eu, 0x96E526D3u, 0xC9CAF1A6u, 0x698162FBu,
    0x163340EFu, 0xB678D3B2u, 0x2A1B3B81u, 0x8A50A8DCu, 0xF5E28AC8u, 0x55A91995u,
    0x0A86CEE0u, 0xAACD5DBDu, 0xD57F7FA9u, 0x7534ECF4u, 0x6B20D143u, 0xCB6B421Eu,
    0xB4D9600Au, 0x1492F357u, 0x4BBD2422u, 0xEBF6B77Fu, 0x9444956Bu, 0x340F0636u,
    0x33EDD2FEu, 0x93A641A3u, 0xEC1463B7u, 0x4C5FF0EAu, 0x1370279Fu, 0xB33BB4C2u,
    0xCC8996D6u, 0x6CC2058Bu, 0x72D6383Cu, 0xD29DAB61u, 0xAD2F8975u, 0x0D641A28u,
    0x524BCD5Du, 0xF2005E00u, 0x8DB27C14u, 0x2DF9EF49u, 0xB19A077Au, 0x11D19427u,
    0x6E63B633u, 0xCE28256Eu, 0x9107F21Bu, 0x314C6146u, 0x4EFE4352u, 0xEEB5D00Fu,
    0xF0A1EDB8u, 0x50EA7EE5u, 0x2F585CF1u, 0x8F13CFACu, 0xD03C18D9u, 0x70778B84u,
    0x0FC5A990u, 0xAF8E3ACDu, 0xCFB74BF9u, 0x6FFCD8A4u, 0x104EFAB0u, 0xB00569EDu,
    0xEF2ABE98u, 0x4F612DC5u, 0x30D30FD1u, 0x90989C8Cu, 0x8E8CA13Bu, 0x2EC73266u,
    0x51751072u, 0xF13E832Fu, 0xAE11545Au, 0x0E5AC707u, 0x71E8E513u, 0xD1A3764Eu,
    0x4DC09E7Du, 0xED8B0D20u, 0x92392F34u, 0x3272BC69u, 0x6D5D6B1Cu, 0xCD16F841u,
    0xB2A4DA55u, 0x12EF4908u, 0x0CFB74BFu, 0xACB0E7E2u, 0xD302C5F6u, 0x734956ABu,
    0x2C6681DEu, 0x8C2D1283u, 0xF39F3097u, 0x53D4A3CAu, 0x54367702u, 0xF47DE45Fu,
    0x8BCFC64Bu, 0x2B845516u, 0x74AB8263u, 0xD4E0113Eu, 0xAB52332Au, 0x0B19A077u,
    0x150D9DC0u, 0xB5460E9Du, 0xCAF42C89u, 0x6ABFBFD4u, 0x359068A1u, 0x95DBFBFCu,
    0xEA69D9E8u, 0x4A224AB5u, 0xD641A286u, 0x760A31DBu, 0x09B813CFu, 0xA9F38092u,
    0xF6DC57E7u, 0x5697C4BAu, 0x2925E6AEu, 0x896E75F3u, 0x977A4844u, 0x3731DB19u,
    0x4883F90Du, 0xE8C86A50u, 0xB7E7BD25u, 0x17AC2E78u, 0x681E0C6Cu, 0xC8559F31u,
    0x67DBA5FCu, 0xC79036A1u, 0xB82214B5u, 0x186987E8u, 0x4746509Du, 0xE70DC3C0u,
    0x98BFE1D4u, 0x38F47289u, 0x26E04F3Eu, 0x86ABDC63u, 0xF919FE77u, 0x59526D2Au,
    0x067DBA5Fu, 0xA6362902u, 0xD9840B16u, 0x79CF984Bu, 0xE5AC7078u, 0x45E7E325u,
    0x3A55C131u, 0x9A1E526Cu, 0xC5318519u, 0x657A1644u, 0x1AC83450u, 0xBA83A70Du,
    0xA4979ABAu, 0x04DC09E7u, 0x7B6E2BF3u, 0xDB25B8AEu, 0x840A6FDBu, 0x2441FC86u,
    0x5BF3DE92u, 0xFBB84DCFu, 0xFC5A9907u, 0x5C110A5Au, 0x23A3284Eu, 0x83E8BB13u,
    0xDCC76C66u, 0x7C8CFF3Bu, 0x033EDD2Fu, 0xA3754E72u, 0xBD6173C5u, 0x1D2AE098u,
    0x6298C28Cu, 0xC2D351D1u, 0x9DFC86A4u, 0x3DB715F9u, 0x420537EDu, 0xE24EA4B0u,
    0x7E2D4C83u, 0xDE66DFDEu, 0xA1D4FDCAu, 0x019F6E97u, 0x5EB0B9E2u, 0xFEFB2ABFu,
    0x814908ABu, 0x21029BF6u, 0x3F16A641u, 0x9F5D351Cu, 0xE0EF1708u, 0x40A48455u,
    0x1F8B5320u, 0xBFC0C07Du, 0xC072E269u, 0x60397134u,
};
inline uint32_t crcGlyphTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kGlyphTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// PixelRegistryEx: generation-counted resource handles for frame-graph passes.
struct HandlePixelRegistryEx { uint32_t index : 20; uint32_t gen : 10; };
template <typename T>
class PixelRegistryEx {
public:
    HandlePixelRegistryEx create(T v) {
        uint32_t i;
        if (!free_.empty()) { i = free_.back(); free_.pop_back(); }
        else { i = static_cast<uint32_t>(items_.size()); items_.emplace_back(); gens_.push_back(1); }
        items_[i] = std::move(v);
        return {i, gens_[i]};
    }
    T* get(HandlePixelRegistryEx h) { return h.index < items_.size() && gens_[h.index] == h.gen ? &items_[h.index] : nullptr; }
    void destroy(HandlePixelRegistryEx h) {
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

// NodeVecPacked: 3-component vector helpers.
struct NodeVecPacked { float x, y, z; };
inline NodeVecPacked operator+(NodeVecPacked a, NodeVecPacked b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline NodeVecPacked operator-(NodeVecPacked a, NodeVecPacked b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline NodeVecPacked operator*(NodeVecPacked a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(NodeVecPacked a, NodeVecPacked b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline NodeVecPacked cross(NodeVecPacked a, NodeVecPacked b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(NodeVecPacked a) { return std::sqrt(dot(a, a)); }
inline NodeVecPacked normalize(NodeVecPacked a) { const float l = length(a); return l > 1e-5f ? a * (1.0f / l) : NodeVecPacked{0, 0, 0}; }
inline NodeVecPacked lerp(NodeVecPacked a, NodeVecPacked b, float t) { return a + (b - a) * t; }

// VoiceVec: 3-component vector helpers.
struct VoiceVec { float x, y, z; };
inline VoiceVec operator+(VoiceVec a, VoiceVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline VoiceVec operator-(VoiceVec a, VoiceVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline VoiceVec operator*(VoiceVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(VoiceVec a, VoiceVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline VoiceVec cross(VoiceVec a, VoiceVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(VoiceVec a) { return std::sqrt(dot(a, a)); }
inline VoiceVec normalize(VoiceVec a) { const float l = length(a); return l > 1e-6f ? a * (1.0f / l) : VoiceVec{0, 0, 0}; }
inline VoiceVec lerp(VoiceVec a, VoiceVec b, float t) { return a + (b - a) * t; }

inline uint32_t hashTokenMix(const void* data, size_t n, uint32_t seed = 0x7CA949FFu) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xC9ECCE8Fu; k = (k << 14) | (k >> 18); k *= 0xB34A3289u;
        h ^= k; h = (h << 12) | (h >> 20); h = h * 5 + 0xE190A509u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xC9ECCE8Fu; t = (t << 14) | (t >> 18); t *= 0xB34A3289u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// PacketSinkDense: ring of formatted log records; oldest overwritten when full.
class PacketSinkDense {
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

inline uint32_t hashCursorMixDense(const void* data, size_t n, uint32_t seed = 0xE60B46BCu) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x063FE487u; k = (k << 12) | (k >> 20); k *= 0x458CD009u;
        h ^= k; h = (h << 11) | (h >> 21); h = h * 5 + 0x8EB9C095u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x063FE487u; t = (t << 12) | (t >> 20); t *= 0x458CD009u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// BatchVecFast: 3-component vector helpers.
struct BatchVecFast { float x, y, z; };
inline BatchVecFast operator+(BatchVecFast a, BatchVecFast b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline BatchVecFast operator-(BatchVecFast a, BatchVecFast b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline BatchVecFast operator*(BatchVecFast a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(BatchVecFast a, BatchVecFast b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline BatchVecFast cross(BatchVecFast a, BatchVecFast b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(BatchVecFast a) { return std::sqrt(dot(a, a)); }
inline BatchVecFast normalize(BatchVecFast a) { const float l = length(a); return l > 1e-5f ? a * (1.0f / l) : BatchVecFast{0, 0, 0}; }
inline BatchVecFast lerp(BatchVecFast a, BatchVecFast b, float t) { return a + (b - a) * t; }

inline uint32_t hashSlotMixLite(const void* data, size_t n, uint32_t seed = 0xD2A6AE6Eu) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x9AF3C327u; k = (k << 17) | (k >> 15); k *= 0x77346405u;
        h ^= k; h = (h << 11) | (h >> 21); h = h * 5 + 0xEDD89793u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x9AF3C327u; t = (t << 17) | (t >> 15); t *= 0x77346405u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// PixelSinkSparse: ring of formatted log records; oldest overwritten when full.
class PixelSinkSparse {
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

} // namespace ath::render
