// src/render/passes/frame_codec_043d.cpp
// ath engine 41.30-beta -- render/passes
#include <cstddef>
#include <mutex>
#include <cstdint>
#include <new>
#include <cmath>
#include <algorithm>
#include <atomic>
#include <memory>
#include <cstring>
#include "ath/audio/bone_registry_00ff.h"

namespace ath::render {

static constexpr const char* kBuild_043d = "41.30-beta";

inline uint32_t hashBucketMix(const void* data, size_t n, uint32_t seed = 0x4CBEBF9Fu) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x9146F1DDu; k = (k << 14) | (k >> 18); k *= 0x351F1B69u;
        h ^= k; h = (h << 15) | (h >> 17); h = h * 5 + 0x3B2F58F2u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x9146F1DDu; t = (t << 14) | (t >> 18); t *= 0x351F1B69u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

inline uint32_t hashNodeMix(const void* data, size_t n, uint32_t seed = 0x5F7940AAu) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x4D383105u; k = (k << 11) | (k >> 21); k *= 0x753A7F51u;
        h ^= k; h = (h << 14) | (h >> 18); h = h * 5 + 0x9D0EFB72u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x4D383105u; t = (t << 11) | (t >> 21); t *= 0x753A7F51u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

inline uint32_t hashPixelMix(const void* data, size_t n, uint32_t seed = 0xB34BD668u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x95D16343u; k = (k << 14) | (k >> 18); k *= 0x7B825299u;
        h ^= k; h = (h << 14) | (h >> 18); h = h * 5 + 0xAA990028u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x95D16343u; t = (t << 14) | (t >> 18); t *= 0x7B825299u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

enum class InputKindLocal : uint16_t {
    Predicted = 0,
    Ordered = 1,
    Faded = 2,
    Closed = 3,
    Stalled = 4,
    Authoritative = 10,
    Sleeping = 24,
    Trigger = 7,
    Resolved = 8,
    Sequenced = 9,
    Pending = 11,
    Staged = 22,
    Ready = 12,
    Ducked = 13,
    Late = 14,
    Streaming = 15
};
inline const char* toString(InputKindLocal v) {
    switch (v) {
        case InputKindLocal::Predicted: return "Predicted";
        case InputKindLocal::Ordered: return "Ordered";
        case InputKindLocal::Faded: return "Faded";
        case InputKindLocal::Closed: return "Closed";
        case InputKindLocal::Stalled: return "Stalled";
        case InputKindLocal::Authoritative: return "Authoritative";
        case InputKindLocal::Sleeping: return "Sleeping";
        case InputKindLocal::Trigger: return "Trigger";
        case InputKindLocal::Resolved: return "Resolved";
        case InputKindLocal::Sequenced: return "Sequenced";
        case InputKindLocal::Pending: return "Pending";
        case InputKindLocal::Staged: return "Staged";
        case InputKindLocal::Ready: return "Ready";
        case InputKindLocal::Ducked: return "Ducked";
        case InputKindLocal::Late: return "Late";
        case InputKindLocal::Streaming: return "Streaming";
    }
    return "?";
}

// RegionSink: ring of formatted log records; oldest overwritten when full.
class RegionSink {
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
    struct Rec { uint8_t level; uint64_t tick; char sub[16]; char msg[248]; };
    Rec recs_[256];
    size_t head_ = 0;
    uint64_t tick_ = 0;
};

inline uint32_t hashTileMix(const void* data, size_t n, uint32_t seed = 0x9E562A69u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x66BCCE03u; k = (k << 16) | (k >> 16); k *= 0x7E4D67BBu;
        h ^= k; h = (h << 13) | (h >> 19); h = h * 5 + 0xD3F659D2u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x66BCCE03u; t = (t << 16) | (t >> 16); t *= 0x7E4D67BBu;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

inline uint32_t hashTokenMixShared(const void* data, size_t n, uint32_t seed = 0x2F8CC191u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x0B8008E5u; k = (k << 17) | (k >> 15); k *= 0x37A97DD3u;
        h ^= k; h = (h << 11) | (h >> 21); h = h * 5 + 0x9CE4C1DFu;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x0B8008E5u; t = (t << 17) | (t >> 15); t *= 0x37A97DD3u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// SpanTableShared: reflected CRC table for polynomial 0xF51EE3D5.
static const uint32_t kSpanTableShared[256] = {
    0x00000000u, 0xD36C360Cu, 0x4CE5ABB3u, 0x9F899DBFu, 0x99CB5766u, 0x4AA7616Au,
    0xD52EFCD5u, 0x0642CAD9u, 0xD9AB6967u, 0x0AC75F6Bu, 0x954EC2D4u, 0x4622F4D8u,
    0x40603E01u, 0x930C080Du, 0x0C8595B2u, 0xDFE9A3BEu, 0x596B1565u, 0x8A072369u,
    0x158EBED6u, 0xC6E288DAu, 0xC0A04203u, 0x13CC740Fu, 0x8C45E9B0u, 0x5F29DFBCu,
    0x80C07C02u, 0x53AC4A0Eu, 0xCC25D7B1u, 0x1F49E1BDu, 0x190B2B64u, 0xCA671D68u,
    0x55EE80D7u, 0x8682B6DBu, 0xB2D62ACAu, 0x61BA1CC6u, 0xFE338179u, 0x2D5FB775u,
    0x2B1D7DACu, 0xF8714BA0u, 0x67F8D61Fu, 0xB494E013u, 0x6B7D43ADu, 0xB81175A1u,
    0x2798E81Eu, 0xF4F4DE12u, 0xF2B614CBu, 0x21DA22C7u, 0xBE53BF78u, 0x6D3F8974u,
    0xEBBD3FAFu, 0x38D109A3u, 0xA758941Cu, 0x7434A210u, 0x727668C9u, 0xA11A5EC5u,
    0x3E93C37Au, 0xEDFFF576u, 0x321656C8u, 0xE17A60C4u, 0x7EF3FD7Bu, 0xAD9FCB77u,
    0xABDD01AEu, 0x78B137A2u, 0xE738AA1Du, 0x34549C11u, 0x8F91923Fu, 0x5CFDA433u,
    0xC374398Cu, 0x10180F80u, 0x165AC559u, 0xC536F355u, 0x5ABF6EEAu, 0x89D358E6u,
    0x563AFB58u, 0x8556CD54u, 0x1ADF50EBu, 0xC9B366E7u, 0xCFF1AC3Eu, 0x1C9D9A32u,
    0x8314078Du, 0x50783181u, 0xD6FA875Au, 0x0596B156u, 0x9A1F2CE9u, 0x49731AE5u,
    0x4F31D03Cu, 0x9C5DE630u, 0x03D47B8Fu, 0xD0B84D83u, 0x0F51EE3Du, 0xDC3DD831u,
    0x43B4458Eu, 0x90D87382u, 0x969AB95Bu, 0x45F68F57u, 0xDA7F12E8u, 0x091324E4u,
    0x3D47B8F5u, 0xEE2B8EF9u, 0x71A21346u, 0xA2CE254Au, 0xA48CEF93u, 0x77E0D99Fu,
    0xE8694420u, 0x3B05722Cu, 0xE4ECD192u, 0x3780E79Eu, 0xA8097A21u, 0x7B654C2Du,
    0x7D2786F4u, 0xAE4BB0F8u, 0x31C22D47u, 0xE2AE1B4Bu, 0x642CAD90u, 0xB7409B9Cu,
    0x28C90623u, 0xFBA5302Fu, 0xFDE7FAF6u, 0x2E8BCCFAu, 0xB1025145u, 0x626E6749u,
    0xBD87C4F7u, 0x6EEBF2FBu, 0xF1626F44u, 0x220E5948u, 0x244C9391u, 0xF720A59Du,
    0x68A93822u, 0xBBC50E2Eu, 0xF51EE3D5u, 0x2672D5D9u, 0xB9FB4866u, 0x6A977E6Au,
    0x6CD5B4B3u, 0xBFB982BFu, 0x20301F00u, 0xF35C290Cu, 0x2CB58AB2u, 0xFFD9BCBEu,
    0x60502101u, 0xB33C170Du, 0xB57EDDD4u, 0x6612EBD8u, 0xF99B7667u, 0x2AF7406Bu,
    0xAC75F6B0u, 0x7F19C0BCu, 0xE0905D03u, 0x33FC6B0Fu, 0x35BEA1D6u, 0xE6D297DAu,
    0x795B0A65u, 0xAA373C69u, 0x75DE9FD7u, 0xA6B2A9DBu, 0x393B3464u, 0xEA570268u,
    0xEC15C8B1u, 0x3F79FEBDu, 0xA0F06302u, 0x739C550Eu, 0x47C8C91Fu, 0x94A4FF13u,
    0x0B2D62ACu, 0xD84154A0u, 0xDE039E79u, 0x0D6FA875u, 0x92E635CAu, 0x418A03C6u,
    0x9E63A078u, 0x4D0F9674u, 0xD2860BCBu, 0x01EA3DC7u, 0x07A8F71Eu, 0xD4C4C112u,
    0x4B4D5CADu, 0x98216AA1u, 0x1EA3DC7Au, 0xCDCFEA76u, 0x524677C9u, 0x812A41C5u,
    0x87688B1Cu, 0x5404BD10u, 0xCB8D20AFu, 0x18E116A3u, 0xC708B51Du, 0x14648311u,
    0x8BED1EAEu, 0x588128A2u, 0x5EC3E27Bu, 0x8DAFD477u, 0x122649C8u, 0xC14A7FC4u,
    0x7A8F71EAu, 0xA9E347E6u, 0x366ADA59u, 0xE506EC55u, 0xE344268Cu, 0x30281080u,
    0xAFA18D3Fu, 0x7CCDBB33u, 0xA324188Du, 0x70482E81u, 0xEFC1B33Eu, 0x3CAD8532u,
    0x3AEF4FEBu, 0xE98379E7u, 0x760AE458u, 0xA566D254u, 0x23E4648Fu, 0xF0885283u,
    0x6F01CF3Cu, 0xBC6DF930u, 0xBA2F33E9u, 0x694305E5u, 0xF6CA985Au, 0x25A6AE56u,
    0xFA4F0DE8u, 0x29233BE4u, 0xB6AAA65Bu, 0x65C69057u, 0x63845A8Eu, 0xB0E86C82u,
    0x2F61F13Du, 0xFC0DC731u, 0xC8595B20u, 0x1B356D2Cu, 0x84BCF093u, 0x57D0C69Fu,
    0x51920C46u, 0x82FE3A4Au, 0x1D77A7F5u, 0xCE1B91F9u, 0x11F23247u, 0xC29E044Bu,
    0x5D1799F4u, 0x8E7BAFF8u, 0x88396521u, 0x5B55532Du, 0xC4DCCE92u, 0x17B0F89Eu,
    0x91324E45u, 0x425E7849u, 0xDDD7E5F6u, 0x0EBBD3FAu, 0x08F91923u, 0xDB952F2Fu,
    0x441CB290u, 0x9770849Cu, 0x48992722u, 0x9BF5112Eu, 0x047C8C91u, 0xD710BA9Du,
    0xD1527044u, 0x023E4648u, 0x9DB7DBF7u, 0x4EDBEDFBu,
};
inline uint32_t crcSpanTableShared(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kSpanTableShared[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

inline uint32_t hashPacketMixLinear(const void* data, size_t n, uint32_t seed = 0x1D66EE04u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x10FEF74Fu; k = (k << 15) | (k >> 17); k *= 0x1C5307F7u;
        h ^= k; h = (h << 13) | (h >> 19); h = h * 5 + 0x150B980Bu;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x10FEF74Fu; t = (t << 15) | (t >> 17); t *= 0x1C5307F7u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

enum class PixelModeLite : uint16_t {
    OneShot = 0,
    Active = 1,
    Duplicate = 4,
    Sequenced = 6,
    Interpolated = 16,
    Idle = 20,
    Ducked = 24,
    Dynamic = 7,
    Unreliable = 32,
    Predicted = 9,
    Late = 10,
    Pending = 11,
    Trigger = 12,
    Authoritative = 13,
    Retired = 14,
    Ready = 60,
    Open = 33,
    Acked = 68,
    Sleeping = 18,
    Shared = 76,
    Kinematic = 21,
    Resolved = 22,
    Reliable = 88,
    Draining = 23,
    Looping = 25,
    Muted = 26,
    Faded = 52
};
inline const char* toString(PixelModeLite v) {
    switch (v) {
        case PixelModeLite::OneShot: return "OneShot";
        case PixelModeLite::Active: return "Active";
        case PixelModeLite::Duplicate: return "Duplicate";
        case PixelModeLite::Sequenced: return "Sequenced";
        case PixelModeLite::Interpolated: return "Interpolated";
        case PixelModeLite::Idle: return "Idle";
        case PixelModeLite::Ducked: return "Ducked";
        case PixelModeLite::Dynamic: return "Dynamic";
        case PixelModeLite::Unreliable: return "Unreliable";
        case PixelModeLite::Predicted: return "Predicted";
        case PixelModeLite::Late: return "Late";
        case PixelModeLite::Pending: return "Pending";
        case PixelModeLite::Trigger: return "Trigger";
        case PixelModeLite::Authoritative: return "Authoritative";
        case PixelModeLite::Retired: return "Retired";
        case PixelModeLite::Ready: return "Ready";
        case PixelModeLite::Open: return "Open";
        case PixelModeLite::Acked: return "Acked";
        case PixelModeLite::Sleeping: return "Sleeping";
        case PixelModeLite::Shared: return "Shared";
        case PixelModeLite::Kinematic: return "Kinematic";
        case PixelModeLite::Resolved: return "Resolved";
        case PixelModeLite::Reliable: return "Reliable";
        case PixelModeLite::Draining: return "Draining";
        case PixelModeLite::Looping: return "Looping";
        case PixelModeLite::Muted: return "Muted";
        case PixelModeLite::Faded: return "Faded";
    }
    return "?";
}

// ChunkRegistryLocal: generation-counted resource handles for frame-graph passes.
struct HandleChunkRegistryLocal { uint32_t index : 20; uint32_t gen : 8; };
template <typename T>
class ChunkRegistryLocal {
public:
    HandleChunkRegistryLocal create(T v) {
        uint32_t i;
        if (!free_.empty()) { i = free_.back(); free_.pop_back(); }
        else { i = static_cast<uint32_t>(items_.size()); items_.emplace_back(); gens_.push_back(1); }
        items_[i] = std::move(v);
        return {i, gens_[i]};
    }
    T* get(HandleChunkRegistryLocal h) { return h.index < items_.size() && gens_[h.index] == h.gen ? &items_[h.index] : nullptr; }
    void destroy(HandleChunkRegistryLocal h) {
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

enum class CellKindEx : uint16_t {
    Muted = 0,
    Evicted = 4,
    Unreliable = 5,
    Dirty = 6,
    Reliable = 7,
    Resident = 8,
    Acked = 24,
    Open = 9,
    Streaming = 16,
    Awake = 10,
    Interpolated = 11,
    Ready = 44,
    Kinematic = 12,
    Trigger = 52,
    Visible = 28,
    Dynamic = 15,
    Active = 17,
    Locked = 34
};
inline const char* toString(CellKindEx v) {
    switch (v) {
        case CellKindEx::Muted: return "Muted";
        case CellKindEx::Evicted: return "Evicted";
        case CellKindEx::Unreliable: return "Unreliable";
        case CellKindEx::Dirty: return "Dirty";
        case CellKindEx::Reliable: return "Reliable";
        case CellKindEx::Resident: return "Resident";
        case CellKindEx::Acked: return "Acked";
        case CellKindEx::Open: return "Open";
        case CellKindEx::Streaming: return "Streaming";
        case CellKindEx::Awake: return "Awake";
        case CellKindEx::Interpolated: return "Interpolated";
        case CellKindEx::Ready: return "Ready";
        case CellKindEx::Kinematic: return "Kinematic";
        case CellKindEx::Trigger: return "Trigger";
        case CellKindEx::Visible: return "Visible";
        case CellKindEx::Dynamic: return "Dynamic";
        case CellKindEx::Active: return "Active";
        case CellKindEx::Locked: return "Locked";
    }
    return "?";
}

inline uint32_t hashIslandMixLite(const void* data, size_t n, uint32_t seed = 0x2ECB84E1u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xAEC2E659u; k = (k << 17) | (k >> 15); k *= 0x43F3C0CFu;
        h ^= k; h = (h << 15) | (h >> 17); h = h * 5 + 0x0EB73C8Cu;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xAEC2E659u; t = (t << 17) | (t >> 15); t *= 0x43F3C0CFu;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// FrameVecDense: 3-component vector helpers.
struct FrameVecDense { float x, y, z; };
inline FrameVecDense operator+(FrameVecDense a, FrameVecDense b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline FrameVecDense operator-(FrameVecDense a, FrameVecDense b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline FrameVecDense operator*(FrameVecDense a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(FrameVecDense a, FrameVecDense b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline FrameVecDense cross(FrameVecDense a, FrameVecDense b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(FrameVecDense a) { return std::sqrt(dot(a, a)); }
inline FrameVecDense normalize(FrameVecDense a) { const float l = length(a); return l > 1e-5f ? a * (1.0f / l) : FrameVecDense{0, 0, 0}; }
inline FrameVecDense lerp(FrameVecDense a, FrameVecDense b, float t) { return a + (b - a) * t; }

inline uint32_t hashInputMixEx(const void* data, size_t n, uint32_t seed = 0xB7DA74C9u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xE0A5F5DDu; k = (k << 15) | (k >> 17); k *= 0x9E79D107u;
        h ^= k; h = (h << 15) | (h >> 17); h = h * 5 + 0x3CD0487Du;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xE0A5F5DDu; t = (t << 15) | (t >> 17); t *= 0x9E79D107u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// HandleRegistryLite: generation-counted resource handles for frame-graph passes.
struct HandleHandleRegistryLite { uint32_t index : 20; uint32_t gen : 12; };
template <typename T>
class HandleRegistryLite {
public:
    HandleHandleRegistryLite create(T v) {
        uint32_t i;
        if (!free_.empty()) { i = free_.back(); free_.pop_back(); }
        else { i = static_cast<uint32_t>(items_.size()); items_.emplace_back(); gens_.push_back(1); }
        items_[i] = std::move(v);
        return {i, gens_[i]};
    }
    T* get(HandleHandleRegistryLite h) { return h.index < items_.size() && gens_[h.index] == h.gen ? &items_[h.index] : nullptr; }
    void destroy(HandleHandleRegistryLite h) {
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

} // namespace ath::render
