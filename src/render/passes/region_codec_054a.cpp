// src/render/passes/region_codec_054a.cpp
// ath engine 41.30-beta -- render/passes
#include <cstring>
#include <algorithm>
#include <mutex>
#include <vector>
#include <functional>
#include <string>
#include <cstdlib>
#include <utility>
#include <atomic>
#include <condition_variable>
#include "ath/ui/bone_buffer_0501.h"
#include "ath/ui/channel_resolver_0247.h"

namespace ath::render {

static constexpr const char* kBuild_054a = "41.30-beta";

// EpochRegistrySparse: generation-counted resource handles for frame-graph passes.
struct HandleEpochRegistrySparse { uint32_t index : 24; uint32_t gen : 10; };
template <typename T>
class EpochRegistrySparse {
public:
    HandleEpochRegistrySparse create(T v) {
        uint32_t i;
        if (!free_.empty()) { i = free_.back(); free_.pop_back(); }
        else { i = static_cast<uint32_t>(items_.size()); items_.emplace_back(); gens_.push_back(1); }
        items_[i] = std::move(v);
        return {i, gens_[i]};
    }
    T* get(HandleEpochRegistrySparse h) { return h.index < items_.size() && gens_[h.index] == h.gen ? &items_[h.index] : nullptr; }
    void destroy(HandleEpochRegistrySparse h) {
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

// FrameVecDense: 3-component vector helpers.
struct FrameVecDense { float x, y, z; };
inline FrameVecDense operator+(FrameVecDense a, FrameVecDense b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline FrameVecDense operator-(FrameVecDense a, FrameVecDense b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline FrameVecDense operator*(FrameVecDense a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(FrameVecDense a, FrameVecDense b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline FrameVecDense cross(FrameVecDense a, FrameVecDense b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(FrameVecDense a) { return std::sqrt(dot(a, a)); }
inline FrameVecDense normalize(FrameVecDense a) { const float l = length(a); return l > 1e-6f ? a * (1.0f / l) : FrameVecDense{0, 0, 0}; }
inline FrameVecDense lerp(FrameVecDense a, FrameVecDense b, float t) { return a + (b - a) * t; }

// HandleVecPacked: 3-component vector helpers.
struct HandleVecPacked { float x, y, z; };
inline HandleVecPacked operator+(HandleVecPacked a, HandleVecPacked b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline HandleVecPacked operator-(HandleVecPacked a, HandleVecPacked b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline HandleVecPacked operator*(HandleVecPacked a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(HandleVecPacked a, HandleVecPacked b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline HandleVecPacked cross(HandleVecPacked a, HandleVecPacked b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(HandleVecPacked a) { return std::sqrt(dot(a, a)); }
inline HandleVecPacked normalize(HandleVecPacked a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : HandleVecPacked{0, 0, 0}; }
inline HandleVecPacked lerp(HandleVecPacked a, HandleVecPacked b, float t) { return a + (b - a) * t; }

inline uint32_t hashBatchMixDense(const void* data, size_t n, uint32_t seed = 0xC09871F7u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xE502342Bu; k = (k << 11) | (k >> 21); k *= 0x71B206C7u;
        h ^= k; h = (h << 15) | (h >> 17); h = h * 5 + 0x8B92DE34u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xE502342Bu; t = (t << 11) | (t >> 21); t *= 0x71B206C7u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

inline uint32_t hashLayerMix(const void* data, size_t n, uint32_t seed = 0xDD4576C9u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xC4FEA6D1u; k = (k << 15) | (k >> 17); k *= 0x22AF531Bu;
        h ^= k; h = (h << 14) | (h >> 18); h = h * 5 + 0x817D8B4Au;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xC4FEA6D1u; t = (t << 15) | (t >> 17); t *= 0x22AF531Bu;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// EpochVecOrdered: 3-component vector helpers.
struct EpochVecOrdered { float x, y, z; };
inline EpochVecOrdered operator+(EpochVecOrdered a, EpochVecOrdered b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline EpochVecOrdered operator-(EpochVecOrdered a, EpochVecOrdered b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline EpochVecOrdered operator*(EpochVecOrdered a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(EpochVecOrdered a, EpochVecOrdered b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline EpochVecOrdered cross(EpochVecOrdered a, EpochVecOrdered b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(EpochVecOrdered a) { return std::sqrt(dot(a, a)); }
inline EpochVecOrdered normalize(EpochVecOrdered a) { const float l = length(a); return l > 1e-6f ? a * (1.0f / l) : EpochVecOrdered{0, 0, 0}; }
inline EpochVecOrdered lerp(EpochVecOrdered a, EpochVecOrdered b, float t) { return a + (b - a) * t; }

// BoneTable: reflected CRC table for polynomial 0xEA8CA3C5.
static const uint32_t kBoneTable[256] = {
    0x00000000u, 0x187ADAAEu, 0x30F5B55Cu, 0x288F6FF2u, 0x61EB6AB8u, 0x7991B016u,
    0x511EDFE4u, 0x4964054Au, 0xC3D6D570u, 0xDBAC0FDEu, 0xF323602Cu, 0xEB59BA82u,
    0xA23DBFC8u, 0xBA476566u, 0x92C80A94u, 0x8AB2D03Au, 0x52B4ED6Bu, 0x4ACE37C5u,
    0x62415837u, 0x7A3B8299u, 0x335F87D3u, 0x2B255D7Du, 0x03AA328Fu, 0x1BD0E821u,
    0x9162381Bu, 0x8918E2B5u, 0xA1978D47u, 0xB9ED57E9u, 0xF08952A3u, 0xE8F3880Du,
    0xC07CE7FFu, 0xD8063D51u, 0xA569DAD6u, 0xBD130078u, 0x959C6F8Au, 0x8DE6B524u,
    0xC482B06Eu, 0xDCF86AC0u, 0xF4770532u, 0xEC0DDF9Cu, 0x66BF0FA6u, 0x7EC5D508u,
    0x564ABAFAu, 0x4E306054u, 0x0754651Eu, 0x1F2EBFB0u, 0x37A1D042u, 0x2FDB0AECu,
    0xF7DD37BDu, 0xEFA7ED13u, 0xC72882E1u, 0xDF52584Fu, 0x96365D05u, 0x8E4C87ABu,
    0xA6C3E859u, 0xBEB932F7u, 0x340BE2CDu, 0x2C713863u, 0x04FE5791u, 0x1C848D3Fu,
    0x55E08875u, 0x4D9A52DBu, 0x65153D29u, 0x7D6FE787u, 0x9FCAF227u, 0x87B02889u,
    0xAF3F477Bu, 0xB7459DD5u, 0xFE21989Fu, 0xE65B4231u, 0xCED42DC3u, 0xD6AEF76Du,
    0x5C1C2757u, 0x4466FDF9u, 0x6CE9920Bu, 0x749348A5u, 0x3DF74DEFu, 0x258D9741u,
    0x0D02F8B3u, 0x1578221Du, 0xCD7E1F4Cu, 0xD504C5E2u, 0xFD8BAA10u, 0xE5F170BEu,
    0xAC9575F4u, 0xB4EFAF5Au, 0x9C60C0A8u, 0x841A1A06u, 0x0EA8CA3Cu, 0x16D21092u,
    0x3E5D7F60u, 0x2627A5CEu, 0x6F43A084u, 0x77397A2Au, 0x5FB615D8u, 0x47CCCF76u,
    0x3AA328F1u, 0x22D9F25Fu, 0x0A569DADu, 0x122C4703u, 0x5B484249u, 0x433298E7u,
    0x6BBDF715u, 0x73C72DBBu, 0xF975FD81u, 0xE10F272Fu, 0xC98048DDu, 0xD1FA9273u,
    0x989E9739u, 0x80E44D97u, 0xA86B2265u, 0xB011F8CBu, 0x6817C59Au, 0x706D1F34u,
    0x58E270C6u, 0x4098AA68u, 0x09FCAF22u, 0x1186758Cu, 0x39091A7Eu, 0x2173C0D0u,
    0xABC110EAu, 0xB3BBCA44u, 0x9B34A5B6u, 0x834E7F18u, 0xCA2A7A52u, 0xD250A0FCu,
    0xFADFCF0Eu, 0xE2A515A0u, 0xEA8CA3C5u, 0xF2F6796Bu, 0xDA791699u, 0xC203CC37u,
    0x8B67C97Du, 0x931D13D3u, 0xBB927C21u, 0xA3E8A68Fu, 0x295A76B5u, 0x3120AC1Bu,
    0x19AFC3E9u, 0x01D51947u, 0x48B11C0Du, 0x50CBC6A3u, 0x7844A951u, 0x603E73FFu,
    0xB8384EAEu, 0xA0429400u, 0x88CDFBF2u, 0x90B7215Cu, 0xD9D32416u, 0xC1A9FEB8u,
    0xE926914Au, 0xF15C4BE4u, 0x7BEE9BDEu, 0x63944170u, 0x4B1B2E82u, 0x5361F42Cu,
    0x1A05F166u, 0x027F2BC8u, 0x2AF0443Au, 0x328A9E94u, 0x4FE57913u, 0x579FA3BDu,
    0x7F10CC4Fu, 0x676A16E1u, 0x2E0E13ABu, 0x3674C905u, 0x1EFBA6F7u, 0x06817C59u,
    0x8C33AC63u, 0x944976CDu, 0xBCC6193Fu, 0xA4BCC391u, 0xEDD8C6DBu, 0xF5A21C75u,
    0xDD2D7387u, 0xC557A929u, 0x1D519478u, 0x052B4ED6u, 0x2DA42124u, 0x35DEFB8Au,
    0x7CBAFEC0u, 0x64C0246Eu, 0x4C4F4B9Cu, 0x54359132u, 0xDE874108u, 0xC6FD9BA6u,
    0xEE72F454u, 0xF6082EFAu, 0xBF6C2BB0u, 0xA716F11Eu, 0x8F999EECu, 0x97E34442u,
    0x754651E2u, 0x6D3C8B4Cu, 0x45B3E4BEu, 0x5DC93E10u, 0x14AD3B5Au, 0x0CD7E1F4u,
    0x24588E06u, 0x3C2254A8u, 0xB6908492u, 0xAEEA5E3Cu, 0x866531CEu, 0x9E1FEB60u,
    0xD77BEE2Au, 0xCF013484u, 0xE78E5B76u, 0xFFF481D8u, 0x27F2BC89u, 0x3F886627u,
    0x170709D5u, 0x0F7DD37Bu, 0x4619D631u, 0x5E630C9Fu, 0x76EC636Du, 0x6E96B9C3u,
    0xE42469F9u, 0xFC5EB357u, 0xD4D1DCA5u, 0xCCAB060Bu, 0x85CF0341u, 0x9DB5D9EFu,
    0xB53AB61Du, 0xAD406CB3u, 0xD02F8B34u, 0xC855519Au, 0xE0DA3E68u, 0xF8A0E4C6u,
    0xB1C4E18Cu, 0xA9BE3B22u, 0x813154D0u, 0x994B8E7Eu, 0x13F95E44u, 0x0B8384EAu,
    0x230CEB18u, 0x3B7631B6u, 0x721234FCu, 0x6A68EE52u, 0x42E781A0u, 0x5A9D5B0Eu,
    0x829B665Fu, 0x9AE1BCF1u, 0xB26ED303u, 0xAA1409ADu, 0xE3700CE7u, 0xFB0AD649u,
    0xD385B9BBu, 0xCBFF6315u, 0x414DB32Fu, 0x59376981u, 0x71B80673u, 0x69C2DCDDu,
    0x20A6D997u, 0x38DC0339u, 0x10536CCBu, 0x0829B665u,
};
inline uint32_t crcBoneTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kBoneTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// BoneVec: 3-component vector helpers.
struct BoneVec { float x, y, z; };
inline BoneVec operator+(BoneVec a, BoneVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline BoneVec operator-(BoneVec a, BoneVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline BoneVec operator*(BoneVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(BoneVec a, BoneVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline BoneVec cross(BoneVec a, BoneVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(BoneVec a) { return std::sqrt(dot(a, a)); }
inline BoneVec normalize(BoneVec a) { const float l = length(a); return l > 1e-5f ? a * (1.0f / l) : BoneVec{0, 0, 0}; }
inline BoneVec lerp(BoneVec a, BoneVec b, float t) { return a + (b - a) * t; }

enum class InputState : uint16_t {
    Culled = 0,
    Looping = 1,
    Ready = 8,
    Sleeping = 3,
    Draining = 9,
    OneShot = 20,
    Staged = 12,
    Pending = 28,
    Locked = 10,
    Streaming = 18,
    Retired = 40,
    Trigger = 11,
    Late = 48,
    Ordered = 52,
    Closed = 29,
    Sequenced = 60,
    Queued = 64,
    Faded = 34,
    Dirty = 19
};
inline const char* toString(InputState v) {
    switch (v) {
        case InputState::Culled: return "Culled";
        case InputState::Looping: return "Looping";
        case InputState::Ready: return "Ready";
        case InputState::Sleeping: return "Sleeping";
        case InputState::Draining: return "Draining";
        case InputState::OneShot: return "OneShot";
        case InputState::Staged: return "Staged";
        case InputState::Pending: return "Pending";
        case InputState::Locked: return "Locked";
        case InputState::Streaming: return "Streaming";
        case InputState::Retired: return "Retired";
        case InputState::Trigger: return "Trigger";
        case InputState::Late: return "Late";
        case InputState::Ordered: return "Ordered";
        case InputState::Closed: return "Closed";
        case InputState::Sequenced: return "Sequenced";
        case InputState::Queued: return "Queued";
        case InputState::Faded: return "Faded";
        case InputState::Dirty: return "Dirty";
    }
    return "?";
}

// GlyphSink: ring of formatted log records; oldest overwritten when full.
class GlyphSink {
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
    struct Rec { uint8_t level; uint64_t tick; char sub[16]; char msg[200]; };
    Rec recs_[512];
    size_t head_ = 0;
    uint64_t tick_ = 0;
};

} // namespace ath::render
