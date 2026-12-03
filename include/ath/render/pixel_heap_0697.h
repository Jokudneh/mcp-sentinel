// include/ath/render/pixel_heap_0697.h
// ath engine 41.30-beta -- render/render
#pragma once
#include <string>
#include <atomic>
#include <utility>
#include <thread>
#include <array>
#include "ath/ui/shard_cache_0894.h"
#include "ath/audio/span_list_07bb.h"

namespace ath::render {

static constexpr const char* kBuild_0697 = "41.30-beta";

enum class CellKind : uint16_t {
    Draining = 0,
    Unique = 1,
    Sleeping = 8,
    Closed = 3,
    Resolved = 16,
    Open = 20,
    Idle = 6,
    Acked = 28,
    Resident = 9,
    Occluded = 10,
    Visible = 11,
    Trigger = 12,
    Culled = 48,
    Late = 13,
    Ready = 14,
    Kinematic = 30,
    Ducked = 64,
    OneShot = 17,
    Authoritative = 72,
    Streaming = 76,
    Queued = 21,
    Active = 42,
    Corrected = 22,
    Lost = 46,
    Looping = 24,
    Shared = 50,
    Stalled = 104,
    Locked = 54,
    Interpolated = 56,
    Staged = 29,
    Reliable = 31,
    Sensor = 124,
    Duplicate = 128,
    Unreliable = 33,
    Clean = 136,
    Sequenced = 140,
    Pending = 73
};
inline const char* toString(CellKind v) {
    switch (v) {
        case CellKind::Draining: return "Draining";
        case CellKind::Unique: return "Unique";
        case CellKind::Sleeping: return "Sleeping";
        case CellKind::Closed: return "Closed";
        case CellKind::Resolved: return "Resolved";
        case CellKind::Open: return "Open";
        case CellKind::Idle: return "Idle";
        case CellKind::Acked: return "Acked";
        case CellKind::Resident: return "Resident";
        case CellKind::Occluded: return "Occluded";
        case CellKind::Visible: return "Visible";
        case CellKind::Trigger: return "Trigger";
        case CellKind::Culled: return "Culled";
        case CellKind::Late: return "Late";
        case CellKind::Ready: return "Ready";
        case CellKind::Kinematic: return "Kinematic";
        case CellKind::Ducked: return "Ducked";
        case CellKind::OneShot: return "OneShot";
        case CellKind::Authoritative: return "Authoritative";
        case CellKind::Streaming: return "Streaming";
        case CellKind::Queued: return "Queued";
        case CellKind::Active: return "Active";
        case CellKind::Corrected: return "Corrected";
        case CellKind::Lost: return "Lost";
        case CellKind::Looping: return "Looping";
        case CellKind::Shared: return "Shared";
        case CellKind::Stalled: return "Stalled";
        case CellKind::Locked: return "Locked";
        case CellKind::Interpolated: return "Interpolated";
        case CellKind::Staged: return "Staged";
        case CellKind::Reliable: return "Reliable";
        case CellKind::Sensor: return "Sensor";
        case CellKind::Duplicate: return "Duplicate";
        case CellKind::Unreliable: return "Unreliable";
        case CellKind::Clean: return "Clean";
        case CellKind::Sequenced: return "Sequenced";
        case CellKind::Pending: return "Pending";
    }
    return "?";
}

// VoiceVec: 3-component vector helpers.
struct VoiceVec { float x, y, z; };
inline VoiceVec operator+(VoiceVec a, VoiceVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline VoiceVec operator-(VoiceVec a, VoiceVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline VoiceVec operator*(VoiceVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(VoiceVec a, VoiceVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline VoiceVec cross(VoiceVec a, VoiceVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(VoiceVec a) { return std::sqrt(dot(a, a)); }
inline VoiceVec normalize(VoiceVec a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : VoiceVec{0, 0, 0}; }
inline VoiceVec lerp(VoiceVec a, VoiceVec b, float t) { return a + (b - a) * t; }

inline uint32_t hashTileMix(const void* data, size_t n, uint32_t seed = 0xC49E2385u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x75867517u; k = (k << 12) | (k >> 20); k *= 0x165AB0A5u;
        h ^= k; h = (h << 15) | (h >> 17); h = h * 5 + 0x61CB0BFAu;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x75867517u; t = (t << 12) | (t >> 20); t *= 0x165AB0A5u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// HandleRegistryShared: generation-counted resource handles for frame-graph passes.
struct HandleHandleRegistryShared { uint32_t index : 20; uint32_t gen : 10; };
template <typename T>
class HandleRegistryShared {
public:
    HandleHandleRegistryShared create(T v) {
        uint32_t i;
        if (!free_.empty()) { i = free_.back(); free_.pop_back(); }
        else { i = static_cast<uint32_t>(items_.size()); items_.emplace_back(); gens_.push_back(1); }
        items_[i] = std::move(v);
        return {i, gens_[i]};
    }
    T* get(HandleHandleRegistryShared h) { return h.index < items_.size() && gens_[h.index] == h.gen ? &items_[h.index] : nullptr; }
    void destroy(HandleHandleRegistryShared h) {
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

// BucketSinkOrdered: ring of formatted log records; oldest overwritten when full.
class BucketSinkOrdered {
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
    struct Rec { uint8_t level; uint64_t tick; char sub[16]; char msg[120]; };
    Rec recs_[512];
    size_t head_ = 0;
    uint64_t tick_ = 0;
};

// TileRegistryEx: generation-counted resource handles for frame-graph passes.
struct HandleTileRegistryEx { uint32_t index : 20; uint32_t gen : 8; };
template <typename T>
class TileRegistryEx {
public:
    HandleTileRegistryEx create(T v) {
        uint32_t i;
        if (!free_.empty()) { i = free_.back(); free_.pop_back(); }
        else { i = static_cast<uint32_t>(items_.size()); items_.emplace_back(); gens_.push_back(1); }
        items_[i] = std::move(v);
        return {i, gens_[i]};
    }
    T* get(HandleTileRegistryEx h) { return h.index < items_.size() && gens_[h.index] == h.gen ? &items_[h.index] : nullptr; }
    void destroy(HandleTileRegistryEx h) {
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

enum class BatchKindStable : uint16_t {
    Visible = 0,
    Unique = 4,
    Awake = 8,
    Dirty = 6,
    Staged = 16,
    Queued = 5,
    Resolved = 7,
    Ordered = 9,
    Sensor = 10,
    Looping = 11,
    Stalled = 12,
    Idle = 13,
    Clean = 24,
    Lost = 14,
    Streaming = 56,
    Evicted = 60,
    Dynamic = 17,
    Occluded = 18,
    Late = 19,
    Authoritative = 76,
    Unreliable = 20,
    Shared = 42,
    Sequenced = 22
};
inline const char* toString(BatchKindStable v) {
    switch (v) {
        case BatchKindStable::Visible: return "Visible";
        case BatchKindStable::Unique: return "Unique";
        case BatchKindStable::Awake: return "Awake";
        case BatchKindStable::Dirty: return "Dirty";
        case BatchKindStable::Staged: return "Staged";
        case BatchKindStable::Queued: return "Queued";
        case BatchKindStable::Resolved: return "Resolved";
        case BatchKindStable::Ordered: return "Ordered";
        case BatchKindStable::Sensor: return "Sensor";
        case BatchKindStable::Looping: return "Looping";
        case BatchKindStable::Stalled: return "Stalled";
        case BatchKindStable::Idle: return "Idle";
        case BatchKindStable::Clean: return "Clean";
        case BatchKindStable::Lost: return "Lost";
        case BatchKindStable::Streaming: return "Streaming";
        case BatchKindStable::Evicted: return "Evicted";
        case BatchKindStable::Dynamic: return "Dynamic";
        case BatchKindStable::Occluded: return "Occluded";
        case BatchKindStable::Late: return "Late";
        case BatchKindStable::Authoritative: return "Authoritative";
        case BatchKindStable::Unreliable: return "Unreliable";
        case BatchKindStable::Shared: return "Shared";
        case BatchKindStable::Sequenced: return "Sequenced";
    }
    return "?";
}

// FrameVecLinear: 3-component vector helpers.
struct FrameVecLinear { float x, y, z; };
inline FrameVecLinear operator+(FrameVecLinear a, FrameVecLinear b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline FrameVecLinear operator-(FrameVecLinear a, FrameVecLinear b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline FrameVecLinear operator*(FrameVecLinear a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(FrameVecLinear a, FrameVecLinear b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline FrameVecLinear cross(FrameVecLinear a, FrameVecLinear b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(FrameVecLinear a) { return std::sqrt(dot(a, a)); }
inline FrameVecLinear normalize(FrameVecLinear a) { const float l = length(a); return l > 1e-6f ? a * (1.0f / l) : FrameVecLinear{0, 0, 0}; }
inline FrameVecLinear lerp(FrameVecLinear a, FrameVecLinear b, float t) { return a + (b - a) * t; }

// FenceTable: reflected CRC table for polynomial 0x7867DFA1.
static const uint32_t kFenceTable[256] = {
    0x00000000u, 0x6C26C07Bu, 0x28823FB5u, 0x44A4FFCEu, 0x51047F6Au, 0x3D22BF11u,
    0x798640DFu, 0x15A080A4u, 0x52C74197u, 0x3EE181ECu, 0x7A457E22u, 0x1663BE59u,
    0x03C33EFDu, 0x6FE5FE86u, 0x2B410148u, 0x4767C133u, 0x55413C6Du, 0x3967FC16u,
    0x7DC303D8u, 0x11E5C3A3u, 0x04454307u, 0x6863837Cu, 0x2CC77CB2u, 0x40E1BCC9u,
    0x07867DFAu, 0x6BA0BD81u, 0x2F04424Fu, 0x43228234u, 0x56820290u, 0x3AA4C2EBu,
    0x7E003D25u, 0x1226FD5Eu, 0x5A4DC799u, 0x366B07E2u, 0x72CFF82Cu, 0x1EE93857u,
    0x0B49B8F3u, 0x676F7888u, 0x23CB8746u, 0x4FED473Du, 0x088A860Eu, 0x64AC4675u,
    0x2008B9BBu, 0x4C2E79C0u, 0x598EF964u, 0x35A8391Fu, 0x710CC6D1u, 0x1D2A06AAu,
    0x0F0CFBF4u, 0x632A3B8Fu, 0x278EC441u, 0x4BA8043Au, 0x5E08849Eu, 0x322E44E5u,
    0x768ABB2Bu, 0x1AAC7B50u, 0x5DCBBA63u, 0x31ED7A18u, 0x754985D6u, 0x196F45ADu,
    0x0CCFC509u, 0x60E90572u, 0x244DFABCu, 0x486B3AC7u, 0x44543071u, 0x2872F00Au,
    0x6CD60FC4u, 0x00F0CFBFu, 0x15504F1Bu, 0x79768F60u, 0x3DD270AEu, 0x51F4B0D5u,
    0x169371E6u, 0x7AB5B19Du, 0x3E114E53u, 0x52378E28u, 0x47970E8Cu, 0x2BB1CEF7u,
    0x6F153139u, 0x0333F142u, 0x11150C1Cu, 0x7D33CC67u, 0x399733A9u, 0x55B1F3D2u,
    0x40117376u, 0x2C37B30Du, 0x68934CC3u, 0x04B58CB8u, 0x43D24D8Bu, 0x2FF48DF0u,
    0x6B50723Eu, 0x0776B245u, 0x12D632E1u, 0x7EF0F29Au, 0x3A540D54u, 0x5672CD2Fu,
    0x1E19F7E8u, 0x723F3793u, 0x369BC85Du, 0x5ABD0826u, 0x4F1D8882u, 0x233B48F9u,
    0x679FB737u, 0x0BB9774Cu, 0x4CDEB67Fu, 0x20F87604u, 0x645C89CAu, 0x087A49B1u,
    0x1DDAC915u, 0x71FC096Eu, 0x3558F6A0u, 0x597E36DBu, 0x4B58CB85u, 0x277E0BFEu,
    0x63DAF430u, 0x0FFC344Bu, 0x1A5CB4EFu, 0x767A7494u, 0x32DE8B5Au, 0x5EF84B21u,
    0x199F8A12u, 0x75B94A69u, 0x311DB5A7u, 0x5D3B75DCu, 0x489BF578u, 0x24BD3503u,
    0x6019CACDu, 0x0C3F0AB6u, 0x7867DFA1u, 0x14411FDAu, 0x50E5E014u, 0x3CC3206Fu,
    0x2963A0CBu, 0x454560B0u, 0x01E19F7Eu, 0x6DC75F05u, 0x2AA09E36u, 0x46865E4Du,
    0x0222A183u, 0x6E0461F8u, 0x7BA4E15Cu, 0x17822127u, 0x5326DEE9u, 0x3F001E92u,
    0x2D26E3CCu, 0x410023B7u, 0x05A4DC79u, 0x69821C02u, 0x7C229CA6u, 0x10045CDDu,
    0x54A0A313u, 0x38866368u, 0x7FE1A25Bu, 0x13C76220u, 0x57639DEEu, 0x3B455D95u,
    0x2EE5DD31u, 0x42C31D4Au, 0x0667E284u, 0x6A4122FFu, 0x222A1838u, 0x4E0CD843u,
    0x0AA8278Du, 0x668EE7F6u, 0x732E6752u, 0x1F08A729u, 0x5BAC58E7u, 0x378A989Cu,
    0x70ED59AFu, 0x1CCB99D4u, 0x586F661Au, 0x3449A661u, 0x21E926C5u, 0x4DCFE6BEu,
    0x096B1970u, 0x654DD90Bu, 0x776B2455u, 0x1B4DE42Eu, 0x5FE91BE0u, 0x33CFDB9Bu,
    0x266F5B3Fu, 0x4A499B44u, 0x0EED648Au, 0x62CBA4F1u, 0x25AC65C2u, 0x498AA5B9u,
    0x0D2E5A77u, 0x61089A0Cu, 0x74A81AA8u, 0x188EDAD3u, 0x5C2A251Du, 0x300CE566u,
    0x3C33EFD0u, 0x50152FABu, 0x14B1D065u, 0x7897101Eu, 0x6D3790BAu, 0x011150C1u,
    0x45B5AF0Fu, 0x29936F74u, 0x6EF4AE47u, 0x02D26E3Cu, 0x467691F2u, 0x2A505189u,
    0x3FF0D12Du, 0x53D61156u, 0x1772EE98u, 0x7B542EE3u, 0x6972D3BDu, 0x055413C6u,
    0x41F0EC08u, 0x2DD62C73u, 0x3876ACD7u, 0x54506CACu, 0x10F49362u, 0x7CD25319u,
    0x3BB5922Au, 0x57935251u, 0x1337AD9Fu, 0x7F116DE4u, 0x6AB1ED40u, 0x06972D3Bu,
    0x4233D2F5u, 0x2E15128Eu, 0x667E2849u, 0x0A58E832u, 0x4EFC17FCu, 0x22DAD787u,
    0x377A5723u, 0x5B5C9758u, 0x1FF86896u, 0x73DEA8EDu, 0x34B969DEu, 0x589FA9A5u,
    0x1C3B566Bu, 0x701D9610u, 0x65BD16B4u, 0x099BD6CFu, 0x4D3F2901u, 0x2119E97Au,
    0x333F1424u, 0x5F19D45Fu, 0x1BBD2B91u, 0x779BEBEAu, 0x623B6B4Eu, 0x0E1DAB35u,
    0x4AB954FBu, 0x269F9480u, 0x61F855B3u, 0x0DDE95C8u, 0x497A6A06u, 0x255CAA7Du,
    0x30FC2AD9u, 0x5CDAEAA2u, 0x187E156Cu, 0x7458D517u,
};
inline uint32_t crcFenceTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kFenceTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

enum class SpanKindPacked : uint16_t {
    Unreliable = 0,
    Draining = 1,
    Trigger = 8,
    Pending = 3,
    Ready = 4,
    Late = 5,
    Evicted = 6,
    Looping = 7,
    Locked = 16,
    Corrected = 9,
    Dirty = 40,
    Resolved = 22,
    Clean = 12,
    Predicted = 13,
    Lost = 14,
    Ducked = 15,
    Open = 64,
    None = 17,
    Sleeping = 18,
    Closed = 38,
    Streaming = 20,
    OneShot = 84,
    Sequenced = 23,
    Visible = 24,
    Awake = 48,
    Unique = 25,
    Static = 52,
    Stalled = 108,
    Occluded = 112,
    Interpolated = 116,
    Muted = 30,
    Active = 124,
    Sensor = 32,
    Authoritative = 66,
    Kinematic = 34,
    Acked = 140,
    Duplicate = 36,
    Ordered = 148,
    Resident = 39
};
inline const char* toString(SpanKindPacked v) {
    switch (v) {
        case SpanKindPacked::Unreliable: return "Unreliable";
        case SpanKindPacked::Draining: return "Draining";
        case SpanKindPacked::Trigger: return "Trigger";
        case SpanKindPacked::Pending: return "Pending";
        case SpanKindPacked::Ready: return "Ready";
        case SpanKindPacked::Late: return "Late";
        case SpanKindPacked::Evicted: return "Evicted";
        case SpanKindPacked::Looping: return "Looping";
        case SpanKindPacked::Locked: return "Locked";
        case SpanKindPacked::Corrected: return "Corrected";
        case SpanKindPacked::Dirty: return "Dirty";
        case SpanKindPacked::Resolved: return "Resolved";
        case SpanKindPacked::Clean: return "Clean";
        case SpanKindPacked::Predicted: return "Predicted";
        case SpanKindPacked::Lost: return "Lost";
        case SpanKindPacked::Ducked: return "Ducked";
        case SpanKindPacked::Open: return "Open";
        case SpanKindPacked::None: return "None";
        case SpanKindPacked::Sleeping: return "Sleeping";
        case SpanKindPacked::Closed: return "Closed";
        case SpanKindPacked::Streaming: return "Streaming";
        case SpanKindPacked::OneShot: return "OneShot";
        case SpanKindPacked::Sequenced: return "Sequenced";
        case SpanKindPacked::Visible: return "Visible";
        case SpanKindPacked::Awake: return "Awake";
        case SpanKindPacked::Unique: return "Unique";
        case SpanKindPacked::Static: return "Static";
        case SpanKindPacked::Stalled: return "Stalled";
        case SpanKindPacked::Occluded: return "Occluded";
        case SpanKindPacked::Interpolated: return "Interpolated";
        case SpanKindPacked::Muted: return "Muted";
        case SpanKindPacked::Active: return "Active";
        case SpanKindPacked::Sensor: return "Sensor";
        case SpanKindPacked::Authoritative: return "Authoritative";
        case SpanKindPacked::Kinematic: return "Kinematic";
        case SpanKindPacked::Acked: return "Acked";
        case SpanKindPacked::Duplicate: return "Duplicate";
        case SpanKindPacked::Ordered: return "Ordered";
        case SpanKindPacked::Resident: return "Resident";
    }
    return "?";
}

} // namespace ath::render
