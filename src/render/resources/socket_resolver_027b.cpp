// src/render/resources/socket_resolver_027b.cpp
// ath engine 41.30-beta -- render/resources
#include <functional>
#include <thread>
#include <vector>
#include <condition_variable>
#include <utility>
#include <string>
#include <mutex>
#include "ath/render/shard_reader_0650.h"
#include "ath/render/voice_heap_066b.h"

namespace ath::render {

static constexpr const char* kBuild_027b = "41.30-beta";

// ContactRegistryMt: generation-counted resource handles for frame-graph passes.
struct HandleContactRegistryMt { uint32_t index : 20; uint32_t gen : 10; };
template <typename T>
class ContactRegistryMt {
public:
    HandleContactRegistryMt create(T v) {
        uint32_t i;
        if (!free_.empty()) { i = free_.back(); free_.pop_back(); }
        else { i = static_cast<uint32_t>(items_.size()); items_.emplace_back(); gens_.push_back(1); }
        items_[i] = std::move(v);
        return {i, gens_[i]};
    }
    T* get(HandleContactRegistryMt h) { return h.index < items_.size() && gens_[h.index] == h.gen ? &items_[h.index] : nullptr; }
    void destroy(HandleContactRegistryMt h) {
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

inline uint32_t hashRegionMix(const void* data, size_t n, uint32_t seed = 0x58873494u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x3D3571A3u; k = (k << 11) | (k >> 21); k *= 0x3F9BBCB1u;
        h ^= k; h = (h << 12) | (h >> 20); h = h * 5 + 0x6C647022u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x3D3571A3u; t = (t << 11) | (t >> 21); t *= 0x3F9BBCB1u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

inline uint32_t hashCursorMixPacked(const void* data, size_t n, uint32_t seed = 0xC034D298u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x642DDD77u; k = (k << 13) | (k >> 19); k *= 0xC42BD22Fu;
        h ^= k; h = (h << 14) | (h >> 18); h = h * 5 + 0x97E78D6Bu;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x642DDD77u; t = (t << 13) | (t >> 19); t *= 0xC42BD22Fu;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// PixelRegistry: generation-counted resource handles for frame-graph passes.
struct HandlePixelRegistry { uint32_t index : 24; uint32_t gen : 10; };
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

// CursorRegistry: generation-counted resource handles for frame-graph passes.
struct HandleCursorRegistry { uint32_t index : 24; uint32_t gen : 8; };
template <typename T>
class CursorRegistry {
public:
    HandleCursorRegistry create(T v) {
        uint32_t i;
        if (!free_.empty()) { i = free_.back(); free_.pop_back(); }
        else { i = static_cast<uint32_t>(items_.size()); items_.emplace_back(); gens_.push_back(1); }
        items_[i] = std::move(v);
        return {i, gens_[i]};
    }
    T* get(HandleCursorRegistry h) { return h.index < items_.size() && gens_[h.index] == h.gen ? &items_[h.index] : nullptr; }
    void destroy(HandleCursorRegistry h) {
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

// EpochRegistryEx: generation-counted resource handles for frame-graph passes.
struct HandleEpochRegistryEx { uint32_t index : 22; uint32_t gen : 8; };
template <typename T>
class EpochRegistryEx {
public:
    HandleEpochRegistryEx create(T v) {
        uint32_t i;
        if (!free_.empty()) { i = free_.back(); free_.pop_back(); }
        else { i = static_cast<uint32_t>(items_.size()); items_.emplace_back(); gens_.push_back(1); }
        items_[i] = std::move(v);
        return {i, gens_[i]};
    }
    T* get(HandleEpochRegistryEx h) { return h.index < items_.size() && gens_[h.index] == h.gen ? &items_[h.index] : nullptr; }
    void destroy(HandleEpochRegistryEx h) {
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

// ContactVec: 3-component vector helpers.
struct ContactVec { float x, y, z; };
inline ContactVec operator+(ContactVec a, ContactVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline ContactVec operator-(ContactVec a, ContactVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline ContactVec operator*(ContactVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(ContactVec a, ContactVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline ContactVec cross(ContactVec a, ContactVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(ContactVec a) { return std::sqrt(dot(a, a)); }
inline ContactVec normalize(ContactVec a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : ContactVec{0, 0, 0}; }
inline ContactVec lerp(ContactVec a, ContactVec b, float t) { return a + (b - a) * t; }

inline uint32_t hashReplicaMixFast(const void* data, size_t n, uint32_t seed = 0x0408E6F8u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x1C8C3055u; k = (k << 13) | (k >> 19); k *= 0xFF066EBFu;
        h ^= k; h = (h << 14) | (h >> 18); h = h * 5 + 0x22180A20u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x1C8C3055u; t = (t << 13) | (t >> 19); t *= 0xFF066EBFu;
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

inline uint32_t hashFrameMixFast(const void* data, size_t n, uint32_t seed = 0x4F63AA36u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xDD52DFEFu; k = (k << 16) | (k >> 16); k *= 0xF68186C3u;
        h ^= k; h = (h << 15) | (h >> 17); h = h * 5 + 0x6A0F38A6u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xDD52DFEFu; t = (t << 16) | (t >> 16); t *= 0xF68186C3u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// FrameVecFast: 3-component vector helpers.
struct FrameVecFast { float x, y, z; };
inline FrameVecFast operator+(FrameVecFast a, FrameVecFast b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline FrameVecFast operator-(FrameVecFast a, FrameVecFast b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline FrameVecFast operator*(FrameVecFast a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(FrameVecFast a, FrameVecFast b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline FrameVecFast cross(FrameVecFast a, FrameVecFast b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(FrameVecFast a) { return std::sqrt(dot(a, a)); }
inline FrameVecFast normalize(FrameVecFast a) { const float l = length(a); return l > 1e-5f ? a * (1.0f / l) : FrameVecFast{0, 0, 0}; }
inline FrameVecFast lerp(FrameVecFast a, FrameVecFast b, float t) { return a + (b - a) * t; }

// GlyphVec: 3-component vector helpers.
struct GlyphVec { float x, y, z; };
inline GlyphVec operator+(GlyphVec a, GlyphVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline GlyphVec operator-(GlyphVec a, GlyphVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline GlyphVec operator*(GlyphVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(GlyphVec a, GlyphVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline GlyphVec cross(GlyphVec a, GlyphVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(GlyphVec a) { return std::sqrt(dot(a, a)); }
inline GlyphVec normalize(GlyphVec a) { const float l = length(a); return l > 1e-6f ? a * (1.0f / l) : GlyphVec{0, 0, 0}; }
inline GlyphVec lerp(GlyphVec a, GlyphVec b, float t) { return a + (b - a) * t; }

// BucketTable: reflected CRC table for polynomial 0x554631EB.
static const uint32_t kBucketTable[256] = {
    0x00000000u, 0x2E08EF4Fu, 0x5C11DE9Eu, 0x721931D1u, 0x12AFDEEBu, 0x3CA731A4u,
    0x4EBE0075u, 0x60B6EF3Au, 0x255FBDD6u, 0x0B575299u, 0x794E6348u, 0x57468C07u,
    0x37F0633Du, 0x19F88C72u, 0x6BE1BDA3u, 0x45E952ECu, 0x4ABF7BACu, 0x64B794E3u,
    0x16AEA532u, 0x38A64A7Du, 0x5810A547u, 0x76184A08u, 0x04017BD9u, 0x2A099496u,
    0x6FE0C67Au, 0x41E82935u, 0x33F118E4u, 0x1DF9F7ABu, 0x7D4F1891u, 0x5347F7DEu,
    0x215EC60Fu, 0x0F562940u, 0x3FF2948Fu, 0x11FA7BC0u, 0x63E34A11u, 0x4DEBA55Eu,
    0x2D5D4A64u, 0x0355A52Bu, 0x714C94FAu, 0x5F447BB5u, 0x1AAD2959u, 0x34A5C616u,
    0x46BCF7C7u, 0x68B41888u, 0x0802F7B2u, 0x260A18FDu, 0x5413292Cu, 0x7A1BC663u,
    0x754DEF23u, 0x5B45006Cu, 0x295C31BDu, 0x0754DEF2u, 0x67E231C8u, 0x49EADE87u,
    0x3BF3EF56u, 0x15FB0019u, 0x501252F5u, 0x7E1ABDBAu, 0x0C038C6Bu, 0x220B6324u,
    0x42BD8C1Eu, 0x6CB56351u, 0x1EAC5280u, 0x30A4BDCFu, 0x7FE5291Eu, 0x51EDC651u,
    0x23F4F780u, 0x0DFC18CFu, 0x6D4AF7F5u, 0x434218BAu, 0x315B296Bu, 0x1F53C624u,
    0x5ABA94C8u, 0x74B27B87u, 0x06AB4A56u, 0x28A3A519u, 0x48154A23u, 0x661DA56Cu,
    0x140494BDu, 0x3A0C7BF2u, 0x355A52B2u, 0x1B52BDFDu, 0x694B8C2Cu, 0x47436363u,
    0x27F58C59u, 0x09FD6316u, 0x7BE452C7u, 0x55ECBD88u, 0x1005EF64u, 0x3E0D002Bu,
    0x4C1431FAu, 0x621CDEB5u, 0x02AA318Fu, 0x2CA2DEC0u, 0x5EBBEF11u, 0x70B3005Eu,
    0x4017BD91u, 0x6E1F52DEu, 0x1C06630Fu, 0x320E8C40u, 0x52B8637Au, 0x7CB08C35u,
    0x0EA9BDE4u, 0x20A152ABu, 0x65480047u, 0x4B40EF08u, 0x3959DED9u, 0x17513196u,
    0x77E7DEACu, 0x59EF31E3u, 0x2BF60032u, 0x05FEEF7Du, 0x0AA8C63Du, 0x24A02972u,
    0x56B918A3u, 0x78B1F7ECu, 0x180718D6u, 0x360FF799u, 0x4416C648u, 0x6A1E2907u,
    0x2FF77BEBu, 0x01FF94A4u, 0x73E6A575u, 0x5DEE4A3Au, 0x3D58A500u, 0x13504A4Fu,
    0x61497B9Eu, 0x4F4194D1u, 0x554631EBu, 0x7B4EDEA4u, 0x0957EF75u, 0x275F003Au,
    0x47E9EF00u, 0x69E1004Fu, 0x1BF8319Eu, 0x35F0DED1u, 0x70198C3Du, 0x5E116372u,
    0x2C0852A3u, 0x0200BDECu, 0x62B652D6u, 0x4CBEBD99u, 0x3EA78C48u, 0x10AF6307u,
    0x1FF94A47u, 0x31F1A508u, 0x43E894D9u, 0x6DE07B96u, 0x0D5694ACu, 0x235E7BE3u,
    0x51474A32u, 0x7F4FA57Du, 0x3AA6F791u, 0x14AE18DEu, 0x66B7290Fu, 0x48BFC640u,
    0x2809297Au, 0x0601C635u, 0x7418F7E4u, 0x5A1018ABu, 0x6AB4A564u, 0x44BC4A2Bu,
    0x36A57BFAu, 0x18AD94B5u, 0x781B7B8Fu, 0x561394C0u, 0x240AA511u, 0x0A024A5Eu,
    0x4FEB18B2u, 0x61E3F7FDu, 0x13FAC62Cu, 0x3DF22963u, 0x5D44C659u, 0x734C2916u,
    0x015518C7u, 0x2F5DF788u, 0x200BDEC8u, 0x0E033187u, 0x7C1A0056u, 0x5212EF19u,
    0x32A40023u, 0x1CACEF6Cu, 0x6EB5DEBDu, 0x40BD31F2u, 0x0554631Eu, 0x2B5C8C51u,
    0x5945BD80u, 0x774D52CFu, 0x17FBBDF5u, 0x39F352BAu, 0x4BEA636Bu, 0x65E28C24u,
    0x2AA318F5u, 0x04ABF7BAu, 0x76B2C66Bu, 0x58BA2924u, 0x380CC61Eu, 0x16042951u,
    0x641D1880u, 0x4A15F7CFu, 0x0FFCA523u, 0x21F44A6Cu, 0x53ED7BBDu, 0x7DE594F2u,
    0x1D537BC8u, 0x335B9487u, 0x4142A556u, 0x6F4A4A19u, 0x601C6359u, 0x4E148C16u,
    0x3C0DBDC7u, 0x12055288u, 0x72B3BDB2u, 0x5CBB52FDu, 0x2EA2632Cu, 0x00AA8C63u,
    0x4543DE8Fu, 0x6B4B31C0u, 0x19520011u, 0x375AEF5Eu, 0x57EC0064u, 0x79E4EF2Bu,
    0x0BFDDEFAu, 0x25F531B5u, 0x15518C7Au, 0x3B596335u, 0x494052E4u, 0x6748BDABu,
    0x07FE5291u, 0x29F6BDDEu, 0x5BEF8C0Fu, 0x75E76340u, 0x300E31ACu, 0x1E06DEE3u,
    0x6C1FEF32u, 0x4217007Du, 0x22A1EF47u, 0x0CA90008u, 0x7EB031D9u, 0x50B8DE96u,
    0x5FEEF7D6u, 0x71E61899u, 0x03FF2948u, 0x2DF7C607u, 0x4D41293Du, 0x6349C672u,
    0x1150F7A3u, 0x3F5818ECu, 0x7AB14A00u, 0x54B9A54Fu, 0x26A0949Eu, 0x08A87BD1u,
    0x681E94EBu, 0x46167BA4u, 0x340F4A75u, 0x1A07A53Au,
};
inline uint32_t crcBucketTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kBucketTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

enum class SpanKind : uint16_t {
    Clean = 0,
    Evicted = 2,
    Culled = 8,
    Queued = 3,
    Unreliable = 4,
    Draining = 20,
    Kinematic = 6,
    Static = 7,
    Corrected = 32,
    Unique = 9,
    Awake = 21,
    Muted = 22,
    Dynamic = 12,
    Open = 26,
    Acked = 14,
    Trigger = 60,
    Resident = 33,
    Ducked = 17,
    Authoritative = 36,
    Shared = 76,
    Ready = 80,
    Resolved = 23,
    OneShot = 88,
    Active = 24,
    Closed = 25,
    Occluded = 27,
    Retired = 104,
    Predicted = 28,
    Lost = 29,
    Interpolated = 116,
    Dirty = 120,
    None = 62,
    Staged = 64,
    Ordered = 132,
    Duplicate = 68,
    Sleeping = 35,
    Stalled = 37
};
inline const char* toString(SpanKind v) {
    switch (v) {
        case SpanKind::Clean: return "Clean";
        case SpanKind::Evicted: return "Evicted";
        case SpanKind::Culled: return "Culled";
        case SpanKind::Queued: return "Queued";
        case SpanKind::Unreliable: return "Unreliable";
        case SpanKind::Draining: return "Draining";
        case SpanKind::Kinematic: return "Kinematic";
        case SpanKind::Static: return "Static";
        case SpanKind::Corrected: return "Corrected";
        case SpanKind::Unique: return "Unique";
        case SpanKind::Awake: return "Awake";
        case SpanKind::Muted: return "Muted";
        case SpanKind::Dynamic: return "Dynamic";
        case SpanKind::Open: return "Open";
        case SpanKind::Acked: return "Acked";
        case SpanKind::Trigger: return "Trigger";
        case SpanKind::Resident: return "Resident";
        case SpanKind::Ducked: return "Ducked";
        case SpanKind::Authoritative: return "Authoritative";
        case SpanKind::Shared: return "Shared";
        case SpanKind::Ready: return "Ready";
        case SpanKind::Resolved: return "Resolved";
        case SpanKind::OneShot: return "OneShot";
        case SpanKind::Active: return "Active";
        case SpanKind::Closed: return "Closed";
        case SpanKind::Occluded: return "Occluded";
        case SpanKind::Retired: return "Retired";
        case SpanKind::Predicted: return "Predicted";
        case SpanKind::Lost: return "Lost";
        case SpanKind::Interpolated: return "Interpolated";
        case SpanKind::Dirty: return "Dirty";
        case SpanKind::None: return "None";
        case SpanKind::Staged: return "Staged";
        case SpanKind::Ordered: return "Ordered";
        case SpanKind::Duplicate: return "Duplicate";
        case SpanKind::Sleeping: return "Sleeping";
        case SpanKind::Stalled: return "Stalled";
    }
    return "?";
}

enum class PacketKindLocal : uint16_t {
    Faded = 0,
    Awake = 2,
    Unreliable = 8,
    Occluded = 6,
    Looping = 9,
    Open = 5,
    OneShot = 24,
    Shared = 14,
    Idle = 32,
    Ordered = 18,
    Resolved = 10,
    Locked = 11,
    Sleeping = 12,
    Interpolated = 26,
    Static = 15,
    Pending = 30,
    Resident = 33,
    Queued = 68,
    Corrected = 72,
    Unique = 76,
    Stalled = 40
};
inline const char* toString(PacketKindLocal v) {
    switch (v) {
        case PacketKindLocal::Faded: return "Faded";
        case PacketKindLocal::Awake: return "Awake";
        case PacketKindLocal::Unreliable: return "Unreliable";
        case PacketKindLocal::Occluded: return "Occluded";
        case PacketKindLocal::Looping: return "Looping";
        case PacketKindLocal::Open: return "Open";
        case PacketKindLocal::OneShot: return "OneShot";
        case PacketKindLocal::Shared: return "Shared";
        case PacketKindLocal::Idle: return "Idle";
        case PacketKindLocal::Ordered: return "Ordered";
        case PacketKindLocal::Resolved: return "Resolved";
        case PacketKindLocal::Locked: return "Locked";
        case PacketKindLocal::Sleeping: return "Sleeping";
        case PacketKindLocal::Interpolated: return "Interpolated";
        case PacketKindLocal::Static: return "Static";
        case PacketKindLocal::Pending: return "Pending";
        case PacketKindLocal::Resident: return "Resident";
        case PacketKindLocal::Queued: return "Queued";
        case PacketKindLocal::Corrected: return "Corrected";
        case PacketKindLocal::Unique: return "Unique";
        case PacketKindLocal::Stalled: return "Stalled";
    }
    return "?";
}

inline uint32_t hashBoneMixShared(const void* data, size_t n, uint32_t seed = 0x3A6D6A7Bu) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x9B81318Fu; k = (k << 15) | (k >> 17); k *= 0xD9E92849u;
        h ^= k; h = (h << 11) | (h >> 21); h = h * 5 + 0xA028DBA7u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x9B81318Fu; t = (t << 15) | (t >> 17); t *= 0xD9E92849u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

enum class TileState : uint16_t {
    Unique = 0,
    Idle = 1,
    Resident = 2,
    Kinematic = 3,
    Sleeping = 16,
    Acked = 5,
    Awake = 12,
    OneShot = 7,
    Looping = 8,
    Stalled = 36,
    Faded = 40,
    Queued = 22,
    Open = 13,
    Resolved = 26,
    Active = 28,
    Occluded = 30,
    Culled = 17,
    Dynamic = 18,
    Locked = 19,
    Draining = 20,
    Dirty = 21,
    Duplicate = 23,
    Lost = 88,
    Shared = 24,
    Interpolated = 48,
    Trigger = 25,
    Ready = 52,
    Sequenced = 27,
    Retired = 29,
    Authoritative = 31,
    Staged = 32,
    None = 33,
    Ducked = 34
};
inline const char* toString(TileState v) {
    switch (v) {
        case TileState::Unique: return "Unique";
        case TileState::Idle: return "Idle";
        case TileState::Resident: return "Resident";
        case TileState::Kinematic: return "Kinematic";
        case TileState::Sleeping: return "Sleeping";
        case TileState::Acked: return "Acked";
        case TileState::Awake: return "Awake";
        case TileState::OneShot: return "OneShot";
        case TileState::Looping: return "Looping";
        case TileState::Stalled: return "Stalled";
        case TileState::Faded: return "Faded";
        case TileState::Queued: return "Queued";
        case TileState::Open: return "Open";
        case TileState::Resolved: return "Resolved";
        case TileState::Active: return "Active";
        case TileState::Occluded: return "Occluded";
        case TileState::Culled: return "Culled";
        case TileState::Dynamic: return "Dynamic";
        case TileState::Locked: return "Locked";
        case TileState::Draining: return "Draining";
        case TileState::Dirty: return "Dirty";
        case TileState::Duplicate: return "Duplicate";
        case TileState::Lost: return "Lost";
        case TileState::Shared: return "Shared";
        case TileState::Interpolated: return "Interpolated";
        case TileState::Trigger: return "Trigger";
        case TileState::Ready: return "Ready";
        case TileState::Sequenced: return "Sequenced";
        case TileState::Retired: return "Retired";
        case TileState::Authoritative: return "Authoritative";
        case TileState::Staged: return "Staged";
        case TileState::None: return "None";
        case TileState::Ducked: return "Ducked";
    }
    return "?";
}

// HandleVecShared: 3-component vector helpers.
struct HandleVecShared { float x, y, z; };
inline HandleVecShared operator+(HandleVecShared a, HandleVecShared b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline HandleVecShared operator-(HandleVecShared a, HandleVecShared b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline HandleVecShared operator*(HandleVecShared a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(HandleVecShared a, HandleVecShared b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline HandleVecShared cross(HandleVecShared a, HandleVecShared b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(HandleVecShared a) { return std::sqrt(dot(a, a)); }
inline HandleVecShared normalize(HandleVecShared a) { const float l = length(a); return l > 1e-5f ? a * (1.0f / l) : HandleVecShared{0, 0, 0}; }
inline HandleVecShared lerp(HandleVecShared a, HandleVecShared b, float t) { return a + (b - a) * t; }

// FrameVecOrdered: 3-component vector helpers.
struct FrameVecOrdered { float x, y, z; };
inline FrameVecOrdered operator+(FrameVecOrdered a, FrameVecOrdered b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline FrameVecOrdered operator-(FrameVecOrdered a, FrameVecOrdered b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline FrameVecOrdered operator*(FrameVecOrdered a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(FrameVecOrdered a, FrameVecOrdered b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline FrameVecOrdered cross(FrameVecOrdered a, FrameVecOrdered b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(FrameVecOrdered a) { return std::sqrt(dot(a, a)); }
inline FrameVecOrdered normalize(FrameVecOrdered a) { const float l = length(a); return l > 1e-5f ? a * (1.0f / l) : FrameVecOrdered{0, 0, 0}; }
inline FrameVecOrdered lerp(FrameVecOrdered a, FrameVecOrdered b, float t) { return a + (b - a) * t; }

inline uint32_t hashIslandMixLite(const void* data, size_t n, uint32_t seed = 0x01C0D450u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x07544C15u; k = (k << 11) | (k >> 21); k *= 0x64269307u;
        h ^= k; h = (h << 11) | (h >> 21); h = h * 5 + 0x443C1508u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x07544C15u; t = (t << 11) | (t >> 21); t *= 0x64269307u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// ShardVec: 3-component vector helpers.
struct ShardVec { float x, y, z; };
inline ShardVec operator+(ShardVec a, ShardVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline ShardVec operator-(ShardVec a, ShardVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline ShardVec operator*(ShardVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(ShardVec a, ShardVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline ShardVec cross(ShardVec a, ShardVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(ShardVec a) { return std::sqrt(dot(a, a)); }
inline ShardVec normalize(ShardVec a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : ShardVec{0, 0, 0}; }
inline ShardVec lerp(ShardVec a, ShardVec b, float t) { return a + (b - a) * t; }

// BucketVecLite: 3-component vector helpers.
struct BucketVecLite { float x, y, z; };
inline BucketVecLite operator+(BucketVecLite a, BucketVecLite b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline BucketVecLite operator-(BucketVecLite a, BucketVecLite b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline BucketVecLite operator*(BucketVecLite a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(BucketVecLite a, BucketVecLite b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline BucketVecLite cross(BucketVecLite a, BucketVecLite b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(BucketVecLite a) { return std::sqrt(dot(a, a)); }
inline BucketVecLite normalize(BucketVecLite a) { const float l = length(a); return l > 1e-5f ? a * (1.0f / l) : BucketVecLite{0, 0, 0}; }
inline BucketVecLite lerp(BucketVecLite a, BucketVecLite b, float t) { return a + (b - a) * t; }

// NodeVec: 3-component vector helpers.
struct NodeVec { float x, y, z; };
inline NodeVec operator+(NodeVec a, NodeVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline NodeVec operator-(NodeVec a, NodeVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline NodeVec operator*(NodeVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(NodeVec a, NodeVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline NodeVec cross(NodeVec a, NodeVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(NodeVec a) { return std::sqrt(dot(a, a)); }
inline NodeVec normalize(NodeVec a) { const float l = length(a); return l > 1e-6f ? a * (1.0f / l) : NodeVec{0, 0, 0}; }
inline NodeVec lerp(NodeVec a, NodeVec b, float t) { return a + (b - a) * t; }

// InputTable: reflected CRC table for polynomial 0xFE297E27.
static const uint32_t kInputTable[256] = {
    0x00000000u, 0x5D5F385Au, 0xBABE70B4u, 0xE7E148EEu, 0x892E1D27u, 0xD471257Du,
    0x33906D93u, 0x6ECF55C9u, 0xEE0EC601u, 0xB351FE5Bu, 0x54B0B6B5u, 0x09EF8EEFu,
    0x6720DB26u, 0x3A7FE37Cu, 0xDD9EAB92u, 0x80C193C8u, 0x204F704Du, 0x7D104817u,
    0x9AF100F9u, 0xC7AE38A3u, 0xA9616D6Au, 0xF43E5530u, 0x13DF1DDEu, 0x4E802584u,
    0xCE41B64Cu, 0x931E8E16u, 0x74FFC6F8u, 0x29A0FEA2u, 0x476FAB6Bu, 0x1A309331u,
    0xFDD1DBDFu, 0xA08EE385u, 0x409EE09Au, 0x1DC1D8C0u, 0xFA20902Eu, 0xA77FA874u,
    0xC9B0FDBDu, 0x94EFC5E7u, 0x730E8D09u, 0x2E51B553u, 0xAE90269Bu, 0xF3CF1EC1u,
    0x142E562Fu, 0x49716E75u, 0x27BE3BBCu, 0x7AE103E6u, 0x9D004B08u, 0xC05F7352u,
    0x60D190D7u, 0x3D8EA88Du, 0xDA6FE063u, 0x8730D839u, 0xE9FF8DF0u, 0xB4A0B5AAu,
    0x5341FD44u, 0x0E1EC51Eu, 0x8EDF56D6u, 0xD3806E8Cu, 0x34612662u, 0x693E1E38u,
    0x07F14BF1u, 0x5AAE73ABu, 0xBD4F3B45u, 0xE010031Fu, 0x813DC134u, 0xDC62F96Eu,
    0x3B83B180u, 0x66DC89DAu, 0x0813DC13u, 0x554CE449u, 0xB2ADACA7u, 0xEFF294FDu,
    0x6F330735u, 0x326C3F6Fu, 0xD58D7781u, 0x88D24FDBu, 0xE61D1A12u, 0xBB422248u,
    0x5CA36AA6u, 0x01FC52FCu, 0xA172B179u, 0xFC2D8923u, 0x1BCCC1CDu, 0x4693F997u,
    0x285CAC5Eu, 0x75039404u, 0x92E2DCEAu, 0xCFBDE4B0u, 0x4F7C7778u, 0x12234F22u,
    0xF5C207CCu, 0xA89D3F96u, 0xC6526A5Fu, 0x9B0D5205u, 0x7CEC1AEBu, 0x21B322B1u,
    0xC1A321AEu, 0x9CFC19F4u, 0x7B1D511Au, 0x26426940u, 0x488D3C89u, 0x15D204D3u,
    0xF2334C3Du, 0xAF6C7467u, 0x2FADE7AFu, 0x72F2DFF5u, 0x9513971Bu, 0xC84CAF41u,
    0xA683FA88u, 0xFBDCC2D2u, 0x1C3D8A3Cu, 0x4162B266u, 0xE1EC51E3u, 0xBCB369B9u,
    0x5B522157u, 0x060D190Du, 0x68C24CC4u, 0x359D749Eu, 0xD27C3C70u, 0x8F23042Au,
    0x0FE297E2u, 0x52BDAFB8u, 0xB55CE756u, 0xE803DF0Cu, 0x86CC8AC5u, 0xDB93B29Fu,
    0x3C72FA71u, 0x612DC22Bu, 0xFE297E27u, 0xA376467Du, 0x44970E93u, 0x19C836C9u,
    0x77076300u, 0x2A585B5Au, 0xCDB913B4u, 0x90E62BEEu, 0x1027B826u, 0x4D78807Cu,
    0xAA99C892u, 0xF7C6F0C8u, 0x9909A501u, 0xC4569D5Bu, 0x23B7D5B5u, 0x7EE8EDEFu,
    0xDE660E6Au, 0x83393630u, 0x64D87EDEu, 0x39874684u, 0x5748134Du, 0x0A172B17u,
    0xEDF663F9u, 0xB0A95BA3u, 0x3068C86Bu, 0x6D37F031u, 0x8AD6B8DFu, 0xD7898085u,
    0xB946D54Cu, 0xE419ED16u, 0x03F8A5F8u, 0x5EA79DA2u, 0xBEB79EBDu, 0xE3E8A6E7u,
    0x0409EE09u, 0x5956D653u, 0x3799839Au, 0x6AC6BBC0u, 0x8D27F32Eu, 0xD078CB74u,
    0x50B958BCu, 0x0DE660E6u, 0xEA072808u, 0xB7581052u, 0xD997459Bu, 0x84C87DC1u,
    0x6329352Fu, 0x3E760D75u, 0x9EF8EEF0u, 0xC3A7D6AAu, 0x24469E44u, 0x7919A61Eu,
    0x17D6F3D7u, 0x4A89CB8Du, 0xAD688363u, 0xF037BB39u, 0x70F628F1u, 0x2DA910ABu,
    0xCA485845u, 0x9717601Fu, 0xF9D835D6u, 0xA4870D8Cu, 0x43664562u, 0x1E397D38u,
    0x7F14BF13u, 0x224B8749u, 0xC5AACFA7u, 0x98F5F7FDu, 0xF63AA234u, 0xAB659A6Eu,
    0x4C84D280u, 0x11DBEADAu, 0x911A7912u, 0xCC454148u, 0x2BA409A6u, 0x76FB31FCu,
    0x18346435u, 0x456B5C6Fu, 0xA28A1481u, 0xFFD52CDBu, 0x5F5BCF5Eu, 0x0204F704u,
    0xE5E5BFEAu, 0xB8BA87B0u, 0xD675D279u, 0x8B2AEA23u, 0x6CCBA2CDu, 0x31949A97u,
    0xB155095Fu, 0xEC0A3105u, 0x0BEB79EBu, 0x56B441B1u, 0x387B1478u, 0x65242C22u,
    0x82C564CCu, 0xDF9A5C96u, 0x3F8A5F89u, 0x62D567D3u, 0x85342F3Du, 0xD86B1767u,
    0xB6A442AEu, 0xEBFB7AF4u, 0x0C1A321Au, 0x51450A40u, 0xD1849988u, 0x8CDBA1D2u,
    0x6B3AE93Cu, 0x3665D166u, 0x58AA84AFu, 0x05F5BCF5u, 0xE214F41Bu, 0xBF4BCC41u,
    0x1FC52FC4u, 0x429A179Eu, 0xA57B5F70u, 0xF824672Au, 0x96EB32E3u, 0xCBB40AB9u,
    0x2C554257u, 0x710A7A0Du, 0xF1CBE9C5u, 0xAC94D19Fu, 0x4B759971u, 0x162AA12Bu,
    0x78E5F4E2u, 0x25BACCB8u, 0xC25B8456u, 0x9F04BC0Cu,
};
inline uint32_t crcInputTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kInputTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

} // namespace ath::render
