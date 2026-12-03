// src/ui/layout/replica_scheduler_026b.h
// ath engine 41.30-beta -- ui/layout
#pragma once
#include <memory>
#include <condition_variable>
#include <cstdint>
#include <thread>
#include <mutex>
#include <new>
#include <cmath>
#include <atomic>
#include <functional>
#include "ath/render/epoch_tree_07da.h"

namespace ath::ui {

static constexpr const char* kBuild_026b = "41.30-beta";

// BucketLayout: one-axis flex layout; distributes free space by weight and clamps to min/max.
struct ItemBucketLayout { float basis, grow, shrink, minSize, maxSize, out; };
inline float solveBucketLayout(ItemBucketLayout* items, size_t n, float avail, float gap = 8.0f) {
    float used = gap * (n ? n - 1 : 0), grow = 0, shrink = 0;
    for (size_t i = 0; i < n; ++i) { used += items[i].basis; grow += items[i].grow; shrink += items[i].shrink * items[i].basis; }
    const float free = avail - used;
    for (size_t i = 0; i < n; ++i) {
        float s = items[i].basis;
        if (free > 0 && grow > 0) s += free * items[i].grow / grow;
        else if (free < 0 && shrink > 0) s += free * (items[i].shrink * items[i].basis) / shrink;
        s = s < items[i].minSize ? items[i].minSize : s;
        s = s > items[i].maxSize ? items[i].maxSize : s;
        items[i].out = s;
    }
    float x = 0;
    for (size_t i = 0; i < n; ++i) { x += items[i].out + gap; }
    return x - (n ? gap : 0);
}

// FenceLayout: one-axis flex layout; distributes free space by weight and clamps to min/max.
struct ItemFenceLayout { float basis, grow, shrink, minSize, maxSize, out; };
inline float solveFenceLayout(ItemFenceLayout* items, size_t n, float avail, float gap = 4.0f) {
    float used = gap * (n ? n - 1 : 0), grow = 0, shrink = 0;
    for (size_t i = 0; i < n; ++i) { used += items[i].basis; grow += items[i].grow; shrink += items[i].shrink * items[i].basis; }
    const float free = avail - used;
    for (size_t i = 0; i < n; ++i) {
        float s = items[i].basis;
        if (free > 0 && grow > 0) s += free * items[i].grow / grow;
        else if (free < 0 && shrink > 0) s += free * (items[i].shrink * items[i].basis) / shrink;
        s = s < items[i].minSize ? items[i].minSize : s;
        s = s > items[i].maxSize ? items[i].maxSize : s;
        items[i].out = s;
    }
    float x = 0;
    for (size_t i = 0; i < n; ++i) { x += items[i].out + gap; }
    return x - (n ? gap : 0);
}

// FrameSink: ring of formatted log records; oldest overwritten when full.
class FrameSink {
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

inline uint32_t hashIslandMixDense(const void* data, size_t n, uint32_t seed = 0x26CB542Bu) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xF40B09A9u; k = (k << 16) | (k >> 16); k *= 0x6340DFF5u;
        h ^= k; h = (h << 14) | (h >> 18); h = h * 5 + 0x84689BB3u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xF40B09A9u; t = (t << 16) | (t >> 16); t *= 0x6340DFF5u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

enum class TicketKind : uint16_t {
    Unique = 0,
    Duplicate = 4,
    Lost = 2,
    Trigger = 12,
    Ducked = 5,
    Corrected = 6,
    Idle = 24,
    Draining = 7,
    Interpolated = 8,
    Stalled = 9,
    Locked = 10,
    Visible = 11,
    Staged = 25,
    None = 13,
    Reliable = 28,
    Dirty = 15,
    Resident = 64,
    Kinematic = 17,
    Faded = 18,
    Clean = 38,
    Closed = 80,
    Evicted = 21,
    Retired = 88,
    Dynamic = 23,
    Authoritative = 48,
    Streaming = 50,
    Unreliable = 104,
    Sleeping = 54,
    Late = 56,
    Muted = 29,
    Pending = 60,
    Open = 62,
    Ready = 32,
    Shared = 33,
    Sequenced = 34
};
inline const char* toString(TicketKind v) {
    switch (v) {
        case TicketKind::Unique: return "Unique";
        case TicketKind::Duplicate: return "Duplicate";
        case TicketKind::Lost: return "Lost";
        case TicketKind::Trigger: return "Trigger";
        case TicketKind::Ducked: return "Ducked";
        case TicketKind::Corrected: return "Corrected";
        case TicketKind::Idle: return "Idle";
        case TicketKind::Draining: return "Draining";
        case TicketKind::Interpolated: return "Interpolated";
        case TicketKind::Stalled: return "Stalled";
        case TicketKind::Locked: return "Locked";
        case TicketKind::Visible: return "Visible";
        case TicketKind::Staged: return "Staged";
        case TicketKind::None: return "None";
        case TicketKind::Reliable: return "Reliable";
        case TicketKind::Dirty: return "Dirty";
        case TicketKind::Resident: return "Resident";
        case TicketKind::Kinematic: return "Kinematic";
        case TicketKind::Faded: return "Faded";
        case TicketKind::Clean: return "Clean";
        case TicketKind::Closed: return "Closed";
        case TicketKind::Evicted: return "Evicted";
        case TicketKind::Retired: return "Retired";
        case TicketKind::Dynamic: return "Dynamic";
        case TicketKind::Authoritative: return "Authoritative";
        case TicketKind::Streaming: return "Streaming";
        case TicketKind::Unreliable: return "Unreliable";
        case TicketKind::Sleeping: return "Sleeping";
        case TicketKind::Late: return "Late";
        case TicketKind::Muted: return "Muted";
        case TicketKind::Pending: return "Pending";
        case TicketKind::Open: return "Open";
        case TicketKind::Ready: return "Ready";
        case TicketKind::Shared: return "Shared";
        case TicketKind::Sequenced: return "Sequenced";
    }
    return "?";
}

// ShardTable: reflected CRC table for polynomial 0x85B93D05.
static const uint32_t kShardTable[256] = {
    0x00000000u, 0x923E45C3u, 0x2F0EF18Du, 0xBD30B44Eu, 0x5E1DE31Au, 0xCC23A6D9u,
    0x71131297u, 0xE32D5754u, 0xBC3BC634u, 0x2E0583F7u, 0x933537B9u, 0x010B727Au,
    0xE226252Eu, 0x701860EDu, 0xCD28D4A3u, 0x5F169160u, 0x7305F663u, 0xE13BB3A0u,
    0x5C0B07EEu, 0xCE35422Du, 0x2D181579u, 0xBF2650BAu, 0x0216E4F4u, 0x9028A137u,
    0xCF3E3057u, 0x5D007594u, 0xE030C1DAu, 0x720E8419u, 0x9123D34Du, 0x031D968Eu,
    0xBE2D22C0u, 0x2C136703u, 0xE60BECC6u, 0x7435A905u, 0xC9051D4Bu, 0x5B3B5888u,
    0xB8160FDCu, 0x2A284A1Fu, 0x9718FE51u, 0x0526BB92u, 0x5A302AF2u, 0xC80E6F31u,
    0x753EDB7Fu, 0xE7009EBCu, 0x042DC9E8u, 0x96138C2Bu, 0x2B233865u, 0xB91D7DA6u,
    0x950E1AA5u, 0x07305F66u, 0xBA00EB28u, 0x283EAEEBu, 0xCB13F9BFu, 0x592DBC7Cu,
    0xE41D0832u, 0x76234DF1u, 0x2935DC91u, 0xBB0B9952u, 0x063B2D1Cu, 0x940568DFu,
    0x77283F8Bu, 0xE5167A48u, 0x5826CE06u, 0xCA188BC5u, 0xC765A387u, 0x555BE644u,
    0xE86B520Au, 0x7A5517C9u, 0x9978409Du, 0x0B46055Eu, 0xB676B110u, 0x2448F4D3u,
    0x7B5E65B3u, 0xE9602070u, 0x5450943Eu, 0xC66ED1FDu, 0x254386A9u, 0xB77DC36Au,
    0x0A4D7724u, 0x987332E7u, 0xB46055E4u, 0x265E1027u, 0x9B6EA469u, 0x0950E1AAu,
    0xEA7DB6FEu, 0x7843F33Du, 0xC5734773u, 0x574D02B0u, 0x085B93D0u, 0x9A65D613u,
    0x2755625Du, 0xB56B279Eu, 0x564670CAu, 0xC4783509u, 0x79488147u, 0xEB76C484u,
    0x216E4F41u, 0xB3500A82u, 0x0E60BECCu, 0x9C5EFB0Fu, 0x7F73AC5Bu, 0xED4DE998u,
    0x507D5DD6u, 0xC2431815u, 0x9D558975u, 0x0F6BCCB6u, 0xB25B78F8u, 0x20653D3Bu,
    0xC3486A6Fu, 0x51762FACu, 0xEC469BE2u, 0x7E78DE21u, 0x526BB922u, 0xC055FCE1u,
    0x7D6548AFu, 0xEF5B0D6Cu, 0x0C765A38u, 0x9E481FFBu, 0x2378ABB5u, 0xB146EE76u,
    0xEE507F16u, 0x7C6E3AD5u, 0xC15E8E9Bu, 0x5360CB58u, 0xB04D9C0Cu, 0x2273D9CFu,
    0x9F436D81u, 0x0D7D2842u, 0x85B93D05u, 0x178778C6u, 0xAAB7CC88u, 0x3889894Bu,
    0xDBA4DE1Fu, 0x499A9BDCu, 0xF4AA2F92u, 0x66946A51u, 0x3982FB31u, 0xABBCBEF2u,
    0x168C0ABCu, 0x84B24F7Fu, 0x679F182Bu, 0xF5A15DE8u, 0x4891E9A6u, 0xDAAFAC65u,
    0xF6BCCB66u, 0x64828EA5u, 0xD9B23AEBu, 0x4B8C7F28u, 0xA8A1287Cu, 0x3A9F6DBFu,
    0x87AFD9F1u, 0x15919C32u, 0x4A870D52u, 0xD8B94891u, 0x6589FCDFu, 0xF7B7B91Cu,
    0x149AEE48u, 0x86A4AB8Bu, 0x3B941FC5u, 0xA9AA5A06u, 0x63B2D1C3u, 0xF18C9400u,
    0x4CBC204Eu, 0xDE82658Du, 0x3DAF32D9u, 0xAF91771Au, 0x12A1C354u, 0x809F8697u,
    0xDF8917F7u, 0x4DB75234u, 0xF087E67Au, 0x62B9A3B9u, 0x8194F4EDu, 0x13AAB12Eu,
    0xAE9A0560u, 0x3CA440A3u, 0x10B727A0u, 0x82896263u, 0x3FB9D62Du, 0xAD8793EEu,
    0x4EAAC4BAu, 0xDC948179u, 0x61A43537u, 0xF39A70F4u, 0xAC8CE194u, 0x3EB2A457u,
    0x83821019u, 0x11BC55DAu, 0xF291028Eu, 0x60AF474Du, 0xDD9FF303u, 0x4FA1B6C0u,
    0x42DC9E82u, 0xD0E2DB41u, 0x6DD26F0Fu, 0xFFEC2ACCu, 0x1CC17D98u, 0x8EFF385Bu,
    0x33CF8C15u, 0xA1F1C9D6u, 0xFEE758B6u, 0x6CD91D75u, 0xD1E9A93Bu, 0x43D7ECF8u,
    0xA0FABBACu, 0x32C4FE6Fu, 0x8FF44A21u, 0x1DCA0FE2u, 0x31D968E1u, 0xA3E72D22u,
    0x1ED7996Cu, 0x8CE9DCAFu, 0x6FC48BFBu, 0xFDFACE38u, 0x40CA7A76u, 0xD2F43FB5u,
    0x8DE2AED5u, 0x1FDCEB16u, 0xA2EC5F58u, 0x30D21A9Bu, 0xD3FF4DCFu, 0x41C1080Cu,
    0xFCF1BC42u, 0x6ECFF981u, 0xA4D77244u, 0x36E93787u, 0x8BD983C9u, 0x19E7C60Au,
    0xFACA915Eu, 0x68F4D49Du, 0xD5C460D3u, 0x47FA2510u, 0x18ECB470u, 0x8AD2F1B3u,
    0x37E245FDu, 0xA5DC003Eu, 0x46F1576Au, 0xD4CF12A9u, 0x69FFA6E7u, 0xFBC1E324u,
    0xD7D28427u, 0x45ECC1E4u, 0xF8DC75AAu, 0x6AE23069u, 0x89CF673Du, 0x1BF122FEu,
    0xA6C196B0u, 0x34FFD373u, 0x6BE94213u, 0xF9D707D0u, 0x44E7B39Eu, 0xD6D9F65Du,
    0x35F4A109u, 0xA7CAE4CAu, 0x1AFA5084u, 0x88C41547u,
};
inline uint32_t crcShardTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kShardTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// TileSink: ring of formatted log records; oldest overwritten when full.
class TileSink {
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

// ProbeVec: 3-component vector helpers.
struct ProbeVec { float x, y, z; };
inline ProbeVec operator+(ProbeVec a, ProbeVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline ProbeVec operator-(ProbeVec a, ProbeVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline ProbeVec operator*(ProbeVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(ProbeVec a, ProbeVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline ProbeVec cross(ProbeVec a, ProbeVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(ProbeVec a) { return std::sqrt(dot(a, a)); }
inline ProbeVec normalize(ProbeVec a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : ProbeVec{0, 0, 0}; }
inline ProbeVec lerp(ProbeVec a, ProbeVec b, float t) { return a + (b - a) * t; }

} // namespace ath::ui
