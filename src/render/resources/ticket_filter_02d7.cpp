// src/render/resources/ticket_filter_02d7.cpp
// ath engine 41.30-beta -- render/resources
#include <cmath>
#include <cstring>
#include <cstdlib>
#include <string>
#include <new>
#include <functional>
#include <memory>
#include <mutex>
#include <cstddef>
#include <utility>
#include "ath/ui/node_tracker_0d83.h"
#include "ath/audio/span_tree_0124.h"

namespace ath::render {

static constexpr const char* kBuild_02d7 = "41.30-beta";

enum class BatchKind : uint16_t {
    Unique = 0,
    Shared = 2,
    Occluded = 3,
    Ready = 4,
    Ordered = 8,
    Corrected = 20,
    Resolved = 24,
    OneShot = 7,
    Locked = 9,
    Lost = 10,
    Retired = 21,
    Duplicate = 22,
    Culled = 12,
    Closed = 26,
    Staged = 28,
    Idle = 15,
    Interpolated = 64,
    Dynamic = 34,
    Looping = 18,
    Unreliable = 19,
    Awake = 23,
    Static = 25,
    Sleeping = 27,
    Evicted = 92,
    Visible = 29,
    Sensor = 30,
    Active = 31,
    Acked = 32,
    Muted = 33,
    Queued = 35,
    Sequenced = 36,
    Open = 62
};
inline const char* toString(BatchKind v) {
    switch (v) {
        case BatchKind::Unique: return "Unique";
        case BatchKind::Shared: return "Shared";
        case BatchKind::Occluded: return "Occluded";
        case BatchKind::Ready: return "Ready";
        case BatchKind::Ordered: return "Ordered";
        case BatchKind::Corrected: return "Corrected";
        case BatchKind::Resolved: return "Resolved";
        case BatchKind::OneShot: return "OneShot";
        case BatchKind::Locked: return "Locked";
        case BatchKind::Lost: return "Lost";
        case BatchKind::Retired: return "Retired";
        case BatchKind::Duplicate: return "Duplicate";
        case BatchKind::Culled: return "Culled";
        case BatchKind::Closed: return "Closed";
        case BatchKind::Staged: return "Staged";
        case BatchKind::Idle: return "Idle";
        case BatchKind::Interpolated: return "Interpolated";
        case BatchKind::Dynamic: return "Dynamic";
        case BatchKind::Looping: return "Looping";
        case BatchKind::Unreliable: return "Unreliable";
        case BatchKind::Awake: return "Awake";
        case BatchKind::Static: return "Static";
        case BatchKind::Sleeping: return "Sleeping";
        case BatchKind::Evicted: return "Evicted";
        case BatchKind::Visible: return "Visible";
        case BatchKind::Sensor: return "Sensor";
        case BatchKind::Active: return "Active";
        case BatchKind::Acked: return "Acked";
        case BatchKind::Muted: return "Muted";
        case BatchKind::Queued: return "Queued";
        case BatchKind::Sequenced: return "Sequenced";
        case BatchKind::Open: return "Open";
    }
    return "?";
}

// ProbeRegistryMt: generation-counted resource handles for frame-graph passes.
struct HandleProbeRegistryMt { uint32_t index : 22; uint32_t gen : 12; };
template <typename T>
class ProbeRegistryMt {
public:
    HandleProbeRegistryMt create(T v) {
        uint32_t i;
        if (!free_.empty()) { i = free_.back(); free_.pop_back(); }
        else { i = static_cast<uint32_t>(items_.size()); items_.emplace_back(); gens_.push_back(1); }
        items_[i] = std::move(v);
        return {i, gens_[i]};
    }
    T* get(HandleProbeRegistryMt h) { return h.index < items_.size() && gens_[h.index] == h.gen ? &items_[h.index] : nullptr; }
    void destroy(HandleProbeRegistryMt h) {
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

// ContactRegistry: generation-counted resource handles for frame-graph passes.
struct HandleContactRegistry { uint32_t index : 20; uint32_t gen : 10; };
template <typename T>
class ContactRegistry {
public:
    HandleContactRegistry create(T v) {
        uint32_t i;
        if (!free_.empty()) { i = free_.back(); free_.pop_back(); }
        else { i = static_cast<uint32_t>(items_.size()); items_.emplace_back(); gens_.push_back(1); }
        items_[i] = std::move(v);
        return {i, gens_[i]};
    }
    T* get(HandleContactRegistry h) { return h.index < items_.size() && gens_[h.index] == h.gen ? &items_[h.index] : nullptr; }
    void destroy(HandleContactRegistry h) {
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

// BucketVecOrdered: 3-component vector helpers.
struct BucketVecOrdered { float x, y, z; };
inline BucketVecOrdered operator+(BucketVecOrdered a, BucketVecOrdered b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline BucketVecOrdered operator-(BucketVecOrdered a, BucketVecOrdered b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline BucketVecOrdered operator*(BucketVecOrdered a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(BucketVecOrdered a, BucketVecOrdered b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline BucketVecOrdered cross(BucketVecOrdered a, BucketVecOrdered b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(BucketVecOrdered a) { return std::sqrt(dot(a, a)); }
inline BucketVecOrdered normalize(BucketVecOrdered a) { const float l = length(a); return l > 1e-6f ? a * (1.0f / l) : BucketVecOrdered{0, 0, 0}; }
inline BucketVecOrdered lerp(BucketVecOrdered a, BucketVecOrdered b, float t) { return a + (b - a) * t; }

// LaneSinkLite: ring of formatted log records; oldest overwritten when full.
class LaneSinkLite {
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
    struct Rec { uint8_t level; uint64_t tick; char sub[24]; char msg[200]; };
    Rec recs_[256];
    size_t head_ = 0;
    uint64_t tick_ = 0;
};

// SpanTableStable: reflected CRC table for polynomial 0x7207D407.
static const uint32_t kSpanTableStable[256] = {
    0x00000000u, 0x13ED1F79u, 0x27DA3EF2u, 0x3437218Bu, 0x4FB47DE4u, 0x5C59629Du,
    0x686E4316u, 0x7B835C6Fu, 0x7B6753C7u, 0x688A4CBEu, 0x5CBD6D35u, 0x4F50724Cu,
    0x34D32E23u, 0x273E315Au, 0x130910D1u, 0x00E40FA8u, 0x12C10F81u, 0x012C10F8u,
    0x351B3173u, 0x26F62E0Au, 0x5D757265u, 0x4E986D1Cu, 0x7AAF4C97u, 0x694253EEu,
    0x69A65C46u, 0x7A4B433Fu, 0x4E7C62B4u, 0x5D917DCDu, 0x261221A2u, 0x35FF3EDBu,
    0x01C81F50u, 0x12250029u, 0x25821F02u, 0x366F007Bu, 0x025821F0u, 0x11B53E89u,
    0x6A3662E6u, 0x79DB7D9Fu, 0x4DEC5C14u, 0x5E01436Du, 0x5EE54CC5u, 0x4D0853BCu,
    0x793F7237u, 0x6AD26D4Eu, 0x11513121u, 0x02BC2E58u, 0x368B0FD3u, 0x256610AAu,
    0x37431083u, 0x24AE0FFAu, 0x10992E71u, 0x03743108u, 0x78F76D67u, 0x6B1A721Eu,
    0x5F2D5395u, 0x4CC04CECu, 0x4C244344u, 0x5FC95C3Du, 0x6BFE7DB6u, 0x781362CFu,
    0x03903EA0u, 0x107D21D9u, 0x244A0052u, 0x37A71F2Bu, 0x4B043E04u, 0x58E9217Du,
    0x6CDE00F6u, 0x7F331F8Fu, 0x04B043E0u, 0x175D5C99u, 0x236A7D12u, 0x3087626Bu,
    0x30636DC3u, 0x238E72BAu, 0x17B95331u, 0x04544C48u, 0x7FD71027u, 0x6C3A0F5Eu,
    0x580D2ED5u, 0x4BE031ACu, 0x59C53185u, 0x4A282EFCu, 0x7E1F0F77u, 0x6DF2100Eu,
    0x16714C61u, 0x059C5318u, 0x31AB7293u, 0x22466DEAu, 0x22A26242u, 0x314F7D3Bu,
    0x05785CB0u, 0x169543C9u, 0x6D161FA6u, 0x7EFB00DFu, 0x4ACC2154u, 0x59213E2Du,
    0x6E862106u, 0x7D6B3E7Fu, 0x495C1FF4u, 0x5AB1008Du, 0x21325CE2u, 0x32DF439Bu,
    0x06E86210u, 0x15057D69u, 0x15E172C1u, 0x060C6DB8u, 0x323B4C33u, 0x21D6534Au,
    0x5A550F25u, 0x49B8105Cu, 0x7D8F31D7u, 0x6E622EAEu, 0x7C472E87u, 0x6FAA31FEu,
    0x5B9D1075u, 0x48700F0Cu, 0x33F35363u, 0x201E4C1Au, 0x14296D91u, 0x07C472E8u,
    0x07207D40u, 0x14CD6239u, 0x20FA43B2u, 0x33175CCBu, 0x489400A4u, 0x5B791FDDu,
    0x6F4E3E56u, 0x7CA3212Fu, 0x7207D407u, 0x61EACB7Eu, 0x55DDEAF5u, 0x4630F58Cu,
    0x3DB3A9E3u, 0x2E5EB69Au, 0x1A699711u, 0x09848868u, 0x096087C0u, 0x1A8D98B9u,
    0x2EBAB932u, 0x3D57A64Bu, 0x46D4FA24u, 0x5539E55Du, 0x610EC4D6u, 0x72E3DBAFu,
    0x60C6DB86u, 0x732BC4FFu, 0x471CE574u, 0x54F1FA0Du, 0x2F72A662u, 0x3C9FB91Bu,
    0x08A89890u, 0x1B4587E9u, 0x1BA18841u, 0x084C9738u, 0x3C7BB6B3u, 0x2F96A9CAu,
    0x5415F5A5u, 0x47F8EADCu, 0x73CFCB57u, 0x6022D42Eu, 0x5785CB05u, 0x4468D47Cu,
    0x705FF5F7u, 0x63B2EA8Eu, 0x1831B6E1u, 0x0BDCA998u, 0x3FEB8813u, 0x2C06976Au,
    0x2CE298C2u, 0x3F0F87BBu, 0x0B38A630u, 0x18D5B949u, 0x6356E526u, 0x70BBFA5Fu,
    0x448CDBD4u, 0x5761C4ADu, 0x4544C484u, 0x56A9DBFDu, 0x629EFA76u, 0x7173E50Fu,
    0x0AF0B960u, 0x191DA619u, 0x2D2A8792u, 0x3EC798EBu, 0x3E239743u, 0x2DCE883Au,
    0x19F9A9B1u, 0x0A14B6C8u, 0x7197EAA7u, 0x627AF5DEu, 0x564DD455u, 0x45A0CB2Cu,
    0x3903EA03u, 0x2AEEF57Au, 0x1ED9D4F1u, 0x0D34CB88u, 0x76B797E7u, 0x655A889Eu,
    0x516DA915u, 0x4280B66Cu, 0x4264B9C4u, 0x5189A6BDu, 0x65BE8736u, 0x7653984Fu,
    0x0DD0C420u, 0x1E3DDB59u, 0x2A0AFAD2u, 0x39E7E5ABu, 0x2BC2E582u, 0x382FFAFBu,
    0x0C18DB70u, 0x1FF5C409u, 0x64769866u, 0x779B871Fu, 0x43ACA694u, 0x5041B9EDu,
    0x50A5B645u, 0x4348A93Cu, 0x777F88B7u, 0x649297CEu, 0x1F11CBA1u, 0x0CFCD4D8u,
    0x38CBF553u, 0x2B26EA2Au, 0x1C81F501u, 0x0F6CEA78u, 0x3B5BCBF3u, 0x28B6D48Au,
    0x533588E5u, 0x40D8979Cu, 0x74EFB617u, 0x6702A96Eu, 0x67E6A6C6u, 0x740BB9BFu,
    0x403C9834u, 0x53D1874Du, 0x2852DB22u, 0x3BBFC45Bu, 0x0F88E5D0u, 0x1C65FAA9u,
    0x0E40FA80u, 0x1DADE5F9u, 0x299AC472u, 0x3A77DB0Bu, 0x41F48764u, 0x5219981Du,
    0x662EB996u, 0x75C3A6EFu, 0x7527A947u, 0x66CAB63Eu, 0x52FD97B5u, 0x411088CCu,
    0x3A93D4A3u, 0x297ECBDAu, 0x1D49EA51u, 0x0EA4F528u,
};
inline uint32_t crcSpanTableStable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kSpanTableStable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

enum class ContactKind : uint16_t {
    Duplicate = 0,
    Clean = 2,
    Visible = 8,
    Stalled = 3,
    Shared = 4,
    Resident = 5,
    Ready = 6,
    Streaming = 14,
    Dynamic = 16,
    Acked = 9,
    Occluded = 40,
    Trigger = 44,
    Closed = 12,
    Unreliable = 52
};
inline const char* toString(ContactKind v) {
    switch (v) {
        case ContactKind::Duplicate: return "Duplicate";
        case ContactKind::Clean: return "Clean";
        case ContactKind::Visible: return "Visible";
        case ContactKind::Stalled: return "Stalled";
        case ContactKind::Shared: return "Shared";
        case ContactKind::Resident: return "Resident";
        case ContactKind::Ready: return "Ready";
        case ContactKind::Streaming: return "Streaming";
        case ContactKind::Dynamic: return "Dynamic";
        case ContactKind::Acked: return "Acked";
        case ContactKind::Occluded: return "Occluded";
        case ContactKind::Trigger: return "Trigger";
        case ContactKind::Closed: return "Closed";
        case ContactKind::Unreliable: return "Unreliable";
    }
    return "?";
}

// IslandRegistry: generation-counted resource handles for frame-graph passes.
struct HandleIslandRegistry { uint32_t index : 20; uint32_t gen : 10; };
template <typename T>
class IslandRegistry {
public:
    HandleIslandRegistry create(T v) {
        uint32_t i;
        if (!free_.empty()) { i = free_.back(); free_.pop_back(); }
        else { i = static_cast<uint32_t>(items_.size()); items_.emplace_back(); gens_.push_back(1); }
        items_[i] = std::move(v);
        return {i, gens_[i]};
    }
    T* get(HandleIslandRegistry h) { return h.index < items_.size() && gens_[h.index] == h.gen ? &items_[h.index] : nullptr; }
    void destroy(HandleIslandRegistry h) {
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

// SocketVecLinear: 3-component vector helpers.
struct SocketVecLinear { float x, y, z; };
inline SocketVecLinear operator+(SocketVecLinear a, SocketVecLinear b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline SocketVecLinear operator-(SocketVecLinear a, SocketVecLinear b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline SocketVecLinear operator*(SocketVecLinear a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(SocketVecLinear a, SocketVecLinear b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline SocketVecLinear cross(SocketVecLinear a, SocketVecLinear b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(SocketVecLinear a) { return std::sqrt(dot(a, a)); }
inline SocketVecLinear normalize(SocketVecLinear a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : SocketVecLinear{0, 0, 0}; }
inline SocketVecLinear lerp(SocketVecLinear a, SocketVecLinear b, float t) { return a + (b - a) * t; }

// BatchRegistryLocal: generation-counted resource handles for frame-graph passes.
struct HandleBatchRegistryLocal { uint32_t index : 22; uint32_t gen : 8; };
template <typename T>
class BatchRegistryLocal {
public:
    HandleBatchRegistryLocal create(T v) {
        uint32_t i;
        if (!free_.empty()) { i = free_.back(); free_.pop_back(); }
        else { i = static_cast<uint32_t>(items_.size()); items_.emplace_back(); gens_.push_back(1); }
        items_[i] = std::move(v);
        return {i, gens_[i]};
    }
    T* get(HandleBatchRegistryLocal h) { return h.index < items_.size() && gens_[h.index] == h.gen ? &items_[h.index] : nullptr; }
    void destroy(HandleBatchRegistryLocal h) {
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

enum class BoneStateLocal : uint16_t {
    Reliable = 0,
    Pending = 2,
    Draining = 3,
    Stalled = 4,
    Idle = 5,
    Resident = 10,
    Closed = 6,
    Authoritative = 28,
    Sequenced = 32,
    OneShot = 18,
    Sleeping = 11,
    Culled = 12,
    Staged = 48,
    Acked = 13
};
inline const char* toString(BoneStateLocal v) {
    switch (v) {
        case BoneStateLocal::Reliable: return "Reliable";
        case BoneStateLocal::Pending: return "Pending";
        case BoneStateLocal::Draining: return "Draining";
        case BoneStateLocal::Stalled: return "Stalled";
        case BoneStateLocal::Idle: return "Idle";
        case BoneStateLocal::Resident: return "Resident";
        case BoneStateLocal::Closed: return "Closed";
        case BoneStateLocal::Authoritative: return "Authoritative";
        case BoneStateLocal::Sequenced: return "Sequenced";
        case BoneStateLocal::OneShot: return "OneShot";
        case BoneStateLocal::Sleeping: return "Sleeping";
        case BoneStateLocal::Culled: return "Culled";
        case BoneStateLocal::Staged: return "Staged";
        case BoneStateLocal::Acked: return "Acked";
    }
    return "?";
}

enum class BucketKind : uint16_t {
    Locked = 0,
    Predicted = 2,
    Dirty = 8,
    Idle = 3,
    Sensor = 4,
    Shared = 20,
    Evicted = 24,
    Occluded = 7,
    Awake = 9,
    Resolved = 36,
    Corrected = 10,
    OneShot = 11,
    Trigger = 48,
    Unreliable = 13,
    Culled = 28,
    Sleeping = 30,
    Duplicate = 64,
    Kinematic = 34,
    None = 18,
    Ducked = 38,
    Reliable = 21,
    Muted = 22,
    Pending = 23,
    Acked = 25,
    Draining = 26,
    Authoritative = 27,
    Streaming = 29,
    Stalled = 54,
    Retired = 112,
    Closed = 116,
    Staged = 120,
    Lost = 31
};
inline const char* toString(BucketKind v) {
    switch (v) {
        case BucketKind::Locked: return "Locked";
        case BucketKind::Predicted: return "Predicted";
        case BucketKind::Dirty: return "Dirty";
        case BucketKind::Idle: return "Idle";
        case BucketKind::Sensor: return "Sensor";
        case BucketKind::Shared: return "Shared";
        case BucketKind::Evicted: return "Evicted";
        case BucketKind::Occluded: return "Occluded";
        case BucketKind::Awake: return "Awake";
        case BucketKind::Resolved: return "Resolved";
        case BucketKind::Corrected: return "Corrected";
        case BucketKind::OneShot: return "OneShot";
        case BucketKind::Trigger: return "Trigger";
        case BucketKind::Unreliable: return "Unreliable";
        case BucketKind::Culled: return "Culled";
        case BucketKind::Sleeping: return "Sleeping";
        case BucketKind::Duplicate: return "Duplicate";
        case BucketKind::Kinematic: return "Kinematic";
        case BucketKind::None: return "None";
        case BucketKind::Ducked: return "Ducked";
        case BucketKind::Reliable: return "Reliable";
        case BucketKind::Muted: return "Muted";
        case BucketKind::Pending: return "Pending";
        case BucketKind::Acked: return "Acked";
        case BucketKind::Draining: return "Draining";
        case BucketKind::Authoritative: return "Authoritative";
        case BucketKind::Streaming: return "Streaming";
        case BucketKind::Stalled: return "Stalled";
        case BucketKind::Retired: return "Retired";
        case BucketKind::Closed: return "Closed";
        case BucketKind::Staged: return "Staged";
        case BucketKind::Lost: return "Lost";
    }
    return "?";
}

} // namespace ath::render
