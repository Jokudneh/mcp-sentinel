// include/ath/render/voice_cache_0577.h
// ath engine 41.30-beta -- render/render
#pragma once
#include <condition_variable>
#include <new>
#include <cstddef>
#include <utility>
#include <vector>
#include <string>
#include <functional>
#include <memory>
#include "ath/audio/channel_tree_0548.h"

namespace ath::render {

static constexpr const char* kBuild_0577 = "41.30-beta";

inline uint32_t hashLaneMixOrdered(const void* data, size_t n, uint32_t seed = 0x95C36879u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x88A5A90Bu; k = (k << 17) | (k >> 15); k *= 0x6BA31209u;
        h ^= k; h = (h << 15) | (h >> 17); h = h * 5 + 0xF72377D6u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x88A5A90Bu; t = (t << 17) | (t >> 15); t *= 0x6BA31209u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// ChunkSink: ring of formatted log records; oldest overwritten when full.
class ChunkSink {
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
    struct Rec { uint8_t level; uint64_t tick; char sub[16]; char msg[120]; };
    Rec recs_[1024];
    size_t head_ = 0;
    uint64_t tick_ = 0;
};

enum class AnchorModeDense : uint16_t {
    Dirty = 0,
    Closed = 1,
    Ordered = 2,
    Visible = 3,
    Resident = 8,
    Late = 20,
    Retired = 24,
    Duplicate = 14,
    Dynamic = 9,
    Stalled = 18,
    Draining = 21,
    Streaming = 11,
    Static = 48,
    Interpolated = 52,
    OneShot = 15,
    Sleeping = 60,
    Predicted = 16
};
inline const char* toString(AnchorModeDense v) {
    switch (v) {
        case AnchorModeDense::Dirty: return "Dirty";
        case AnchorModeDense::Closed: return "Closed";
        case AnchorModeDense::Ordered: return "Ordered";
        case AnchorModeDense::Visible: return "Visible";
        case AnchorModeDense::Resident: return "Resident";
        case AnchorModeDense::Late: return "Late";
        case AnchorModeDense::Retired: return "Retired";
        case AnchorModeDense::Duplicate: return "Duplicate";
        case AnchorModeDense::Dynamic: return "Dynamic";
        case AnchorModeDense::Stalled: return "Stalled";
        case AnchorModeDense::Draining: return "Draining";
        case AnchorModeDense::Streaming: return "Streaming";
        case AnchorModeDense::Static: return "Static";
        case AnchorModeDense::Interpolated: return "Interpolated";
        case AnchorModeDense::OneShot: return "OneShot";
        case AnchorModeDense::Sleeping: return "Sleeping";
        case AnchorModeDense::Predicted: return "Predicted";
    }
    return "?";
}

enum class BucketKind : uint16_t {
    Occluded = 0,
    Ready = 1,
    Kinematic = 8,
    Queued = 6,
    Predicted = 4,
    Resolved = 5,
    Unique = 12,
    Pending = 14,
    Sensor = 9,
    Shared = 10,
    Stalled = 20,
    None = 44,
    Evicted = 13,
    Closed = 26,
    Dynamic = 28,
    Clean = 15,
    Interpolated = 16,
    Active = 17,
    OneShot = 18,
    Lost = 38,
    Reliable = 21,
    Ordered = 84,
    Trigger = 88,
    Acked = 46
};
inline const char* toString(BucketKind v) {
    switch (v) {
        case BucketKind::Occluded: return "Occluded";
        case BucketKind::Ready: return "Ready";
        case BucketKind::Kinematic: return "Kinematic";
        case BucketKind::Queued: return "Queued";
        case BucketKind::Predicted: return "Predicted";
        case BucketKind::Resolved: return "Resolved";
        case BucketKind::Unique: return "Unique";
        case BucketKind::Pending: return "Pending";
        case BucketKind::Sensor: return "Sensor";
        case BucketKind::Shared: return "Shared";
        case BucketKind::Stalled: return "Stalled";
        case BucketKind::None: return "None";
        case BucketKind::Evicted: return "Evicted";
        case BucketKind::Closed: return "Closed";
        case BucketKind::Dynamic: return "Dynamic";
        case BucketKind::Clean: return "Clean";
        case BucketKind::Interpolated: return "Interpolated";
        case BucketKind::Active: return "Active";
        case BucketKind::OneShot: return "OneShot";
        case BucketKind::Lost: return "Lost";
        case BucketKind::Reliable: return "Reliable";
        case BucketKind::Ordered: return "Ordered";
        case BucketKind::Trigger: return "Trigger";
        case BucketKind::Acked: return "Acked";
    }
    return "?";
}

// GlyphSink: ring of formatted log records; oldest overwritten when full.
class GlyphSink {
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

// ChunkRegistryLocal: generation-counted resource handles for frame-graph passes.
struct HandleChunkRegistryLocal { uint32_t index : 24; uint32_t gen : 10; };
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

enum class TokenState : uint16_t {
    Authoritative = 0,
    Interpolated = 1,
    Muted = 4,
    Ready = 6,
    Late = 5,
    Locked = 10,
    Duplicate = 12,
    Occluded = 7,
    Unreliable = 8,
    Retired = 18,
    Staged = 11,
    Reliable = 44,
    Queued = 24,
    Ducked = 13,
    Draining = 14,
    Predicted = 15,
    Sensor = 16,
    Closed = 68,
    Kinematic = 36,
    Streaming = 19,
    Shared = 20,
    Dirty = 84,
    Active = 22,
    Corrected = 46,
    Resolved = 48,
    Awake = 25,
    None = 26,
    Acked = 108,
    Lost = 28,
    Resident = 29,
    Pending = 30,
    Idle = 124,
    Stalled = 32,
    Dynamic = 132
};
inline const char* toString(TokenState v) {
    switch (v) {
        case TokenState::Authoritative: return "Authoritative";
        case TokenState::Interpolated: return "Interpolated";
        case TokenState::Muted: return "Muted";
        case TokenState::Ready: return "Ready";
        case TokenState::Late: return "Late";
        case TokenState::Locked: return "Locked";
        case TokenState::Duplicate: return "Duplicate";
        case TokenState::Occluded: return "Occluded";
        case TokenState::Unreliable: return "Unreliable";
        case TokenState::Retired: return "Retired";
        case TokenState::Staged: return "Staged";
        case TokenState::Reliable: return "Reliable";
        case TokenState::Queued: return "Queued";
        case TokenState::Ducked: return "Ducked";
        case TokenState::Draining: return "Draining";
        case TokenState::Predicted: return "Predicted";
        case TokenState::Sensor: return "Sensor";
        case TokenState::Closed: return "Closed";
        case TokenState::Kinematic: return "Kinematic";
        case TokenState::Streaming: return "Streaming";
        case TokenState::Shared: return "Shared";
        case TokenState::Dirty: return "Dirty";
        case TokenState::Active: return "Active";
        case TokenState::Corrected: return "Corrected";
        case TokenState::Resolved: return "Resolved";
        case TokenState::Awake: return "Awake";
        case TokenState::None: return "None";
        case TokenState::Acked: return "Acked";
        case TokenState::Lost: return "Lost";
        case TokenState::Resident: return "Resident";
        case TokenState::Pending: return "Pending";
        case TokenState::Idle: return "Idle";
        case TokenState::Stalled: return "Stalled";
        case TokenState::Dynamic: return "Dynamic";
    }
    return "?";
}

// BoneRegistry: generation-counted resource handles for frame-graph passes.
struct HandleBoneRegistry { uint32_t index : 22; uint32_t gen : 12; };
template <typename T>
class BoneRegistry {
public:
    HandleBoneRegistry create(T v) {
        uint32_t i;
        if (!free_.empty()) { i = free_.back(); free_.pop_back(); }
        else { i = static_cast<uint32_t>(items_.size()); items_.emplace_back(); gens_.push_back(1); }
        items_[i] = std::move(v);
        return {i, gens_[i]};
    }
    T* get(HandleBoneRegistry h) { return h.index < items_.size() && gens_[h.index] == h.gen ? &items_[h.index] : nullptr; }
    void destroy(HandleBoneRegistry h) {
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

// ShardRegistry: generation-counted resource handles for frame-graph passes.
struct HandleShardRegistry { uint32_t index : 24; uint32_t gen : 8; };
template <typename T>
class ShardRegistry {
public:
    HandleShardRegistry create(T v) {
        uint32_t i;
        if (!free_.empty()) { i = free_.back(); free_.pop_back(); }
        else { i = static_cast<uint32_t>(items_.size()); items_.emplace_back(); gens_.push_back(1); }
        items_[i] = std::move(v);
        return {i, gens_[i]};
    }
    T* get(HandleShardRegistry h) { return h.index < items_.size() && gens_[h.index] == h.gen ? &items_[h.index] : nullptr; }
    void destroy(HandleShardRegistry h) {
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

// BoneVecFast: 3-component vector helpers.
struct BoneVecFast { float x, y, z; };
inline BoneVecFast operator+(BoneVecFast a, BoneVecFast b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline BoneVecFast operator-(BoneVecFast a, BoneVecFast b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline BoneVecFast operator*(BoneVecFast a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(BoneVecFast a, BoneVecFast b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline BoneVecFast cross(BoneVecFast a, BoneVecFast b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(BoneVecFast a) { return std::sqrt(dot(a, a)); }
inline BoneVecFast normalize(BoneVecFast a) { const float l = length(a); return l > 1e-5f ? a * (1.0f / l) : BoneVecFast{0, 0, 0}; }
inline BoneVecFast lerp(BoneVecFast a, BoneVecFast b, float t) { return a + (b - a) * t; }

// FenceVecStable: 3-component vector helpers.
struct FenceVecStable { float x, y, z; };
inline FenceVecStable operator+(FenceVecStable a, FenceVecStable b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline FenceVecStable operator-(FenceVecStable a, FenceVecStable b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline FenceVecStable operator*(FenceVecStable a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(FenceVecStable a, FenceVecStable b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline FenceVecStable cross(FenceVecStable a, FenceVecStable b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(FenceVecStable a) { return std::sqrt(dot(a, a)); }
inline FenceVecStable normalize(FenceVecStable a) { const float l = length(a); return l > 1e-6f ? a * (1.0f / l) : FenceVecStable{0, 0, 0}; }
inline FenceVecStable lerp(FenceVecStable a, FenceVecStable b, float t) { return a + (b - a) * t; }

// GlyphTable: reflected CRC table for polynomial 0x6E01E5C1.
static const uint32_t kGlyphTable[256] = {
    0x00000000u, 0x25B4A206u, 0x4B69440Cu, 0x6EDDE60Au, 0x4AD1439Bu, 0x6F65E19Du,
    0x01B80797u, 0x240CA591u, 0x49A14CB5u, 0x6C15EEB3u, 0x02C808B9u, 0x277CAABFu,
    0x03700F2Eu, 0x26C4AD28u, 0x48194B22u, 0x6DADE924u, 0x4F4152E9u, 0x6AF5F0EFu,
    0x042816E5u, 0x219CB4E3u, 0x05901172u, 0x2024B374u, 0x4EF9557Eu, 0x6B4DF778u,
    0x06E01E5Cu, 0x2354BC5Au, 0x4D895A50u, 0x683DF856u, 0x4C315DC7u, 0x6985FFC1u,
    0x075819CBu, 0x22ECBBCDu, 0x42816E51u, 0x6735CC57u, 0x09E82A5Du, 0x2C5C885Bu,
    0x08502DCAu, 0x2DE48FCCu, 0x433969C6u, 0x668DCBC0u, 0x0B2022E4u, 0x2E9480E2u,
    0x404966E8u, 0x65FDC4EEu, 0x41F1617Fu, 0x6445C379u, 0x0A982573u, 0x2F2C8775u,
    0x0DC03CB8u, 0x28749EBEu, 0x46A978B4u, 0x631DDAB2u, 0x47117F23u, 0x62A5DD25u,
    0x0C783B2Fu, 0x29CC9929u, 0x4461700Du, 0x61D5D20Bu, 0x0F083401u, 0x2ABC9607u,
    0x0EB03396u, 0x2B049190u, 0x45D9779Au, 0x606DD59Cu, 0x59011721u, 0x7CB5B527u,
    0x1268532Du, 0x37DCF12Bu, 0x13D054BAu, 0x3664F6BCu, 0x58B910B6u, 0x7D0DB2B0u,
    0x10A05B94u, 0x3514F992u, 0x5BC91F98u, 0x7E7DBD9Eu, 0x5A71180Fu, 0x7FC5BA09u,
    0x11185C03u, 0x34ACFE05u, 0x164045C8u, 0x33F4E7CEu, 0x5D2901C4u, 0x789DA3C2u,
    0x5C910653u, 0x7925A455u, 0x17F8425Fu, 0x324CE059u, 0x5FE1097Du, 0x7A55AB7Bu,
    0x14884D71u, 0x313CEF77u, 0x15304AE6u, 0x3084E8E0u, 0x5E590EEAu, 0x7BEDACECu,
    0x1B807970u, 0x3E34DB76u, 0x50E93D7Cu, 0x755D9F7Au, 0x51513AEBu, 0x74E598EDu,
    0x1A387EE7u, 0x3F8CDCE1u, 0x522135C5u, 0x779597C3u, 0x194871C9u, 0x3CFCD3CFu,
    0x18F0765Eu, 0x3D44D458u, 0x53993252u, 0x762D9054u, 0x54C12B99u, 0x7175899Fu,
    0x1FA86F95u, 0x3A1CCD93u, 0x1E106802u, 0x3BA4CA04u, 0x55792C0Eu, 0x70CD8E08u,
    0x1D60672Cu, 0x38D4C52Au, 0x56092320u, 0x73BD8126u, 0x57B124B7u, 0x720586B1u,
    0x1CD860BBu, 0x396CC2BDu, 0x6E01E5C1u, 0x4BB547C7u, 0x2568A1CDu, 0x00DC03CBu,
    0x24D0A65Au, 0x0164045Cu, 0x6FB9E256u, 0x4A0D4050u, 0x27A0A974u, 0x02140B72u,
    0x6CC9ED78u, 0x497D4F7Eu, 0x6D71EAEFu, 0x48C548E9u, 0x2618AEE3u, 0x03AC0CE5u,
    0x2140B728u, 0x04F4152Eu, 0x6A29F324u, 0x4F9D5122u, 0x6B91F4B3u, 0x4E2556B5u,
    0x20F8B0BFu, 0x054C12B9u, 0x68E1FB9Du, 0x4D55599Bu, 0x2388BF91u, 0x063C1D97u,
    0x2230B806u, 0x07841A00u, 0x6959FC0Au, 0x4CED5E0Cu, 0x2C808B90u, 0x09342996u,
    0x67E9CF9Cu, 0x425D6D9Au, 0x6651C80Bu, 0x43E56A0Du, 0x2D388C07u, 0x088C2E01u,
    0x6521C725u, 0x40956523u, 0x2E488329u, 0x0BFC212Fu, 0x2FF084BEu, 0x0A4426B8u,
    0x6499C0B2u, 0x412D62B4u, 0x63C1D979u, 0x46757B7Fu, 0x28A89D75u, 0x0D1C3F73u,
    0x29109AE2u, 0x0CA438E4u, 0x6279DEEEu, 0x47CD7CE8u, 0x2A6095CCu, 0x0FD437CAu,
    0x6109D1C0u, 0x44BD73C6u, 0x60B1D657u, 0x45057451u, 0x2BD8925Bu, 0x0E6C305Du,
    0x3700F2E0u, 0x12B450E6u, 0x7C69B6ECu, 0x59DD14EAu, 0x7DD1B17Bu, 0x5865137Du,
    0x36B8F577u, 0x130C5771u, 0x7EA1BE55u, 0x5B151C53u, 0x35C8FA59u, 0x107C585Fu,
    0x3470FDCEu, 0x11C45FC8u, 0x7F19B9C2u, 0x5AAD1BC4u, 0x7841A009u, 0x5DF5020Fu,
    0x3328E405u, 0x169C4603u, 0x3290E392u, 0x17244194u, 0x79F9A79Eu, 0x5C4D0598u,
    0x31E0ECBCu, 0x14544EBAu, 0x7A89A8B0u, 0x5F3D0AB6u, 0x7B31AF27u, 0x5E850D21u,
    0x3058EB2Bu, 0x15EC492Du, 0x75819CB1u, 0x50353EB7u, 0x3EE8D8BDu, 0x1B5C7ABBu,
    0x3F50DF2Au, 0x1AE47D2Cu, 0x74399B26u, 0x518D3920u, 0x3C20D004u, 0x19947202u,
    0x77499408u, 0x52FD360Eu, 0x76F1939Fu, 0x53453199u, 0x3D98D793u, 0x182C7595u,
    0x3AC0CE58u, 0x1F746C5Eu, 0x71A98A54u, 0x541D2852u, 0x70118DC3u, 0x55A52FC5u,
    0x3B78C9CFu, 0x1ECC6BC9u, 0x736182EDu, 0x56D520EBu, 0x3808C6E1u, 0x1DBC64E7u,
    0x39B0C176u, 0x1C046370u, 0x72D9857Au, 0x576D277Cu,
};
inline uint32_t crcGlyphTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kGlyphTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// InputRegistry: generation-counted resource handles for frame-graph passes.
struct HandleInputRegistry { uint32_t index : 20; uint32_t gen : 10; };
template <typename T>
class InputRegistry {
public:
    HandleInputRegistry create(T v) {
        uint32_t i;
        if (!free_.empty()) { i = free_.back(); free_.pop_back(); }
        else { i = static_cast<uint32_t>(items_.size()); items_.emplace_back(); gens_.push_back(1); }
        items_[i] = std::move(v);
        return {i, gens_[i]};
    }
    T* get(HandleInputRegistry h) { return h.index < items_.size() && gens_[h.index] == h.gen ? &items_[h.index] : nullptr; }
    void destroy(HandleInputRegistry h) {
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

// PacketVecLite: 3-component vector helpers.
struct PacketVecLite { float x, y, z; };
inline PacketVecLite operator+(PacketVecLite a, PacketVecLite b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline PacketVecLite operator-(PacketVecLite a, PacketVecLite b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline PacketVecLite operator*(PacketVecLite a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(PacketVecLite a, PacketVecLite b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline PacketVecLite cross(PacketVecLite a, PacketVecLite b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(PacketVecLite a) { return std::sqrt(dot(a, a)); }
inline PacketVecLite normalize(PacketVecLite a) { const float l = length(a); return l > 1e-6f ? a * (1.0f / l) : PacketVecLite{0, 0, 0}; }
inline PacketVecLite lerp(PacketVecLite a, PacketVecLite b, float t) { return a + (b - a) * t; }

enum class TokenKindShared : uint16_t {
    Acked = 0,
    Late = 4,
    Muted = 8,
    Draining = 6,
    Queued = 5,
    Visible = 7,
    Active = 9,
    Reliable = 10,
    Open = 11,
    Clean = 12,
    Stalled = 13,
    Ducked = 14,
    Pending = 48,
    None = 15,
    Culled = 16,
    Dirty = 17,
    Static = 64,
    Ready = 18,
    Sleeping = 36,
    Resolved = 19,
    Locked = 20
};
inline const char* toString(TokenKindShared v) {
    switch (v) {
        case TokenKindShared::Acked: return "Acked";
        case TokenKindShared::Late: return "Late";
        case TokenKindShared::Muted: return "Muted";
        case TokenKindShared::Draining: return "Draining";
        case TokenKindShared::Queued: return "Queued";
        case TokenKindShared::Visible: return "Visible";
        case TokenKindShared::Active: return "Active";
        case TokenKindShared::Reliable: return "Reliable";
        case TokenKindShared::Open: return "Open";
        case TokenKindShared::Clean: return "Clean";
        case TokenKindShared::Stalled: return "Stalled";
        case TokenKindShared::Ducked: return "Ducked";
        case TokenKindShared::Pending: return "Pending";
        case TokenKindShared::None: return "None";
        case TokenKindShared::Culled: return "Culled";
        case TokenKindShared::Dirty: return "Dirty";
        case TokenKindShared::Static: return "Static";
        case TokenKindShared::Ready: return "Ready";
        case TokenKindShared::Sleeping: return "Sleeping";
        case TokenKindShared::Resolved: return "Resolved";
        case TokenKindShared::Locked: return "Locked";
    }
    return "?";
}

inline uint32_t hashIslandMixFast(const void* data, size_t n, uint32_t seed = 0xEC08FC4Au) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x73EEC6B1u; k = (k << 13) | (k >> 19); k *= 0x338EDE9Fu;
        h ^= k; h = (h << 13) | (h >> 19); h = h * 5 + 0xC4C9CC5Bu;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x73EEC6B1u; t = (t << 13) | (t >> 19); t *= 0x338EDE9Fu;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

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

enum class BoneMode : uint16_t {
    Muted = 0,
    Queued = 4,
    OneShot = 2,
    Static = 6,
    Resolved = 5,
    Awake = 7,
    Looping = 8,
    Dynamic = 9,
    Ready = 16,
    Acked = 36,
    Staged = 40,
    Visible = 22,
    Pending = 12,
    Predicted = 13,
    Authoritative = 14,
    Sleeping = 15,
    Retired = 64,
    Duplicate = 17,
    Ordered = 72,
    Faded = 19,
    Lost = 80,
    Resident = 21,
    Ducked = 88,
    Draining = 23,
    Sequenced = 48,
    Streaming = 25,
    Closed = 104,
    Trigger = 54,
    Culled = 112,
    Idle = 116,
    Corrected = 30
};
inline const char* toString(BoneMode v) {
    switch (v) {
        case BoneMode::Muted: return "Muted";
        case BoneMode::Queued: return "Queued";
        case BoneMode::OneShot: return "OneShot";
        case BoneMode::Static: return "Static";
        case BoneMode::Resolved: return "Resolved";
        case BoneMode::Awake: return "Awake";
        case BoneMode::Looping: return "Looping";
        case BoneMode::Dynamic: return "Dynamic";
        case BoneMode::Ready: return "Ready";
        case BoneMode::Acked: return "Acked";
        case BoneMode::Staged: return "Staged";
        case BoneMode::Visible: return "Visible";
        case BoneMode::Pending: return "Pending";
        case BoneMode::Predicted: return "Predicted";
        case BoneMode::Authoritative: return "Authoritative";
        case BoneMode::Sleeping: return "Sleeping";
        case BoneMode::Retired: return "Retired";
        case BoneMode::Duplicate: return "Duplicate";
        case BoneMode::Ordered: return "Ordered";
        case BoneMode::Faded: return "Faded";
        case BoneMode::Lost: return "Lost";
        case BoneMode::Resident: return "Resident";
        case BoneMode::Ducked: return "Ducked";
        case BoneMode::Draining: return "Draining";
        case BoneMode::Sequenced: return "Sequenced";
        case BoneMode::Streaming: return "Streaming";
        case BoneMode::Closed: return "Closed";
        case BoneMode::Trigger: return "Trigger";
        case BoneMode::Culled: return "Culled";
        case BoneMode::Idle: return "Idle";
        case BoneMode::Corrected: return "Corrected";
    }
    return "?";
}

enum class SlotKindFast : uint16_t {
    Resolved = 0,
    Pending = 1,
    Evicted = 4,
    Staged = 6,
    Corrected = 5,
    Streaming = 7,
    Clean = 8,
    OneShot = 28,
    Reliable = 32,
    Ducked = 36,
    Lost = 20,
    Sensor = 11
};
inline const char* toString(SlotKindFast v) {
    switch (v) {
        case SlotKindFast::Resolved: return "Resolved";
        case SlotKindFast::Pending: return "Pending";
        case SlotKindFast::Evicted: return "Evicted";
        case SlotKindFast::Staged: return "Staged";
        case SlotKindFast::Corrected: return "Corrected";
        case SlotKindFast::Streaming: return "Streaming";
        case SlotKindFast::Clean: return "Clean";
        case SlotKindFast::OneShot: return "OneShot";
        case SlotKindFast::Reliable: return "Reliable";
        case SlotKindFast::Ducked: return "Ducked";
        case SlotKindFast::Lost: return "Lost";
        case SlotKindFast::Sensor: return "Sensor";
    }
    return "?";
}

inline uint32_t hashLayerMix(const void* data, size_t n, uint32_t seed = 0x817EF0A0u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x7D0B754Du; k = (k << 17) | (k >> 15); k *= 0x6FDD3043u;
        h ^= k; h = (h << 13) | (h >> 19); h = h * 5 + 0x81A0696Eu;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x7D0B754Du; t = (t << 17) | (t >> 15); t *= 0x6FDD3043u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

inline uint32_t hashProbeMix(const void* data, size_t n, uint32_t seed = 0x8EAEF5C3u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x1B1D6037u; k = (k << 13) | (k >> 19); k *= 0x1F383855u;
        h ^= k; h = (h << 15) | (h >> 17); h = h * 5 + 0x73B4D9D3u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x1B1D6037u; t = (t << 13) | (t >> 19); t *= 0x1F383855u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// CellRegistry: generation-counted resource handles for frame-graph passes.
struct HandleCellRegistry { uint32_t index : 20; uint32_t gen : 8; };
template <typename T>
class CellRegistry {
public:
    HandleCellRegistry create(T v) {
        uint32_t i;
        if (!free_.empty()) { i = free_.back(); free_.pop_back(); }
        else { i = static_cast<uint32_t>(items_.size()); items_.emplace_back(); gens_.push_back(1); }
        items_[i] = std::move(v);
        return {i, gens_[i]};
    }
    T* get(HandleCellRegistry h) { return h.index < items_.size() && gens_[h.index] == h.gen ? &items_[h.index] : nullptr; }
    void destroy(HandleCellRegistry h) {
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

// FenceTable: reflected CRC table for polynomial 0xB2AAFC33.
static const uint32_t kFenceTable[256] = {
    0x00000000u, 0x327AB141u, 0x64F56282u, 0x568FD3C3u, 0xC9EAC504u, 0xFB907445u,
    0xAD1FA786u, 0x9F6516C7u, 0xF680726Fu, 0xC4FAC32Eu, 0x927510EDu, 0xA00FA1ACu,
    0x3F6AB76Bu, 0x0D10062Au, 0x5B9FD5E9u, 0x69E564A8u, 0x88551CB9u, 0xBA2FADF8u,
    0xECA07E3Bu, 0xDEDACF7Au, 0x41BFD9BDu, 0x73C568FCu, 0x254ABB3Fu, 0x17300A7Eu,
    0x7ED56ED6u, 0x4CAFDF97u, 0x1A200C54u, 0x285ABD15u, 0xB73FABD2u, 0x85451A93u,
    0xD3CAC950u, 0xE1B07811u, 0x75FFC115u, 0x47857054u, 0x110AA397u, 0x237012D6u,
    0xBC150411u, 0x8E6FB550u, 0xD8E06693u, 0xEA9AD7D2u, 0x837FB37Au, 0xB105023Bu,
    0xE78AD1F8u, 0xD5F060B9u, 0x4A95767Eu, 0x78EFC73Fu, 0x2E6014FCu, 0x1C1AA5BDu,
    0xFDAADDACu, 0xCFD06CEDu, 0x995FBF2Eu, 0xAB250E6Fu, 0x344018A8u, 0x063AA9E9u,
    0x50B57A2Au, 0x62CFCB6Bu, 0x0B2AAFC3u, 0x39501E82u, 0x6FDFCD41u, 0x5DA57C00u,
    0xC2C06AC7u, 0xF0BADB86u, 0xA6350845u, 0x944FB904u, 0xEBFF822Au, 0xD985336Bu,
    0x8F0AE0A8u, 0xBD7051E9u, 0x2215472Eu, 0x106FF66Fu, 0x46E025ACu, 0x749A94EDu,
    0x1D7FF045u, 0x2F054104u, 0x798A92C7u, 0x4BF02386u, 0xD4953541u, 0xE6EF8400u,
    0xB06057C3u, 0x821AE682u, 0x63AA9E93u, 0x51D02FD2u, 0x075FFC11u, 0x35254D50u,
    0xAA405B97u, 0x983AEAD6u, 0xCEB53915u, 0xFCCF8854u, 0x952AECFCu, 0xA7505DBDu,
    0xF1DF8E7Eu, 0xC3A53F3Fu, 0x5CC029F8u, 0x6EBA98B9u, 0x38354B7Au, 0x0A4FFA3Bu,
    0x9E00433Fu, 0xAC7AF27Eu, 0xFAF521BDu, 0xC88F90FCu, 0x57EA863Bu, 0x6590377Au,
    0x331FE4B9u, 0x016555F8u, 0x68803150u, 0x5AFA8011u, 0x0C7553D2u, 0x3E0FE293u,
    0xA16AF454u, 0x93104515u, 0xC59F96D6u, 0xF7E52797u, 0x16555F86u, 0x242FEEC7u,
    0x72A03D04u, 0x40DA8C45u, 0xDFBF9A82u, 0xEDC52BC3u, 0xBB4AF800u, 0x89304941u,
    0xE0D52DE9u, 0xD2AF9CA8u, 0x84204F6Bu, 0xB65AFE2Au, 0x293FE8EDu, 0x1B4559ACu,
    0x4DCA8A6Fu, 0x7FB03B2Eu, 0xB2AAFC33u, 0x80D04D72u, 0xD65F9EB1u, 0xE4252FF0u,
    0x7B403937u, 0x493A8876u, 0x1FB55BB5u, 0x2DCFEAF4u, 0x442A8E5Cu, 0x76503F1Du,
    0x20DFECDEu, 0x12A55D9Fu, 0x8DC04B58u, 0xBFBAFA19u, 0xE93529DAu, 0xDB4F989Bu,
    0x3AFFE08Au, 0x088551CBu, 0x5E0A8208u, 0x6C703349u, 0xF315258Eu, 0xC16F94CFu,
    0x97E0470Cu, 0xA59AF64Du, 0xCC7F92E5u, 0xFE0523A4u, 0xA88AF067u, 0x9AF04126u,
    0x059557E1u, 0x37EFE6A0u, 0x61603563u, 0x531A8422u, 0xC7553D26u, 0xF52F8C67u,
    0xA3A05FA4u, 0x91DAEEE5u, 0x0EBFF822u, 0x3CC54963u, 0x6A4A9AA0u, 0x58302BE1u,
    0x31D54F49u, 0x03AFFE08u, 0x55202DCBu, 0x675A9C8Au, 0xF83F8A4Du, 0xCA453B0Cu,
    0x9CCAE8CFu, 0xAEB0598Eu, 0x4F00219Fu, 0x7D7A90DEu, 0x2BF5431Du, 0x198FF25Cu,
    0x86EAE49Bu, 0xB49055DAu, 0xE21F8619u, 0xD0653758u, 0xB98053F0u, 0x8BFAE2B1u,
    0xDD753172u, 0xEF0F8033u, 0x706A96F4u, 0x421027B5u, 0x149FF476u, 0x26E54537u,
    0x59557E19u, 0x6B2FCF58u, 0x3DA01C9Bu, 0x0FDAADDAu, 0x90BFBB1Du, 0xA2C50A5Cu,
    0xF44AD99Fu, 0xC63068DEu, 0xAFD50C76u, 0x9DAFBD37u, 0xCB206EF4u, 0xF95ADFB5u,
    0x663FC972u, 0x54457833u, 0x02CAABF0u, 0x30B01AB1u, 0xD10062A0u, 0xE37AD3E1u,
    0xB5F50022u, 0x878FB163u, 0x18EAA7A4u, 0x2A9016E5u, 0x7C1FC526u, 0x4E657467u,
    0x278010CFu, 0x15FAA18Eu, 0x4375724Du, 0x710FC30Cu, 0xEE6AD5CBu, 0xDC10648Au,
    0x8A9FB749u, 0xB8E50608u, 0x2CAABF0Cu, 0x1ED00E4Du, 0x485FDD8Eu, 0x7A256CCFu,
    0xE5407A08u, 0xD73ACB49u, 0x81B5188Au, 0xB3CFA9CBu, 0xDA2ACD63u, 0xE8507C22u,
    0xBEDFAFE1u, 0x8CA51EA0u, 0x13C00867u, 0x21BAB926u, 0x77356AE5u, 0x454FDBA4u,
    0xA4FFA3B5u, 0x968512F4u, 0xC00AC137u, 0xF2707076u, 0x6D1566B1u, 0x5F6FD7F0u,
    0x09E00433u, 0x3B9AB572u, 0x527FD1DAu, 0x6005609Bu, 0x368AB358u, 0x04F00219u,
    0x9B9514DEu, 0xA9EFA59Fu, 0xFF60765Cu, 0xCD1AC71Du,
};
inline uint32_t crcFenceTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kFenceTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

inline uint32_t hashSpanMix(const void* data, size_t n, uint32_t seed = 0x189E6154u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xB6A1D385u; k = (k << 14) | (k >> 18); k *= 0xC47F463Fu;
        h ^= k; h = (h << 14) | (h >> 18); h = h * 5 + 0x47F617ACu;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xB6A1D385u; t = (t << 14) | (t >> 18); t *= 0xC47F463Fu;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// InputVecEx: 3-component vector helpers.
struct InputVecEx { float x, y, z; };
inline InputVecEx operator+(InputVecEx a, InputVecEx b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline InputVecEx operator-(InputVecEx a, InputVecEx b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline InputVecEx operator*(InputVecEx a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(InputVecEx a, InputVecEx b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline InputVecEx cross(InputVecEx a, InputVecEx b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(InputVecEx a) { return std::sqrt(dot(a, a)); }
inline InputVecEx normalize(InputVecEx a) { const float l = length(a); return l > 1e-5f ? a * (1.0f / l) : InputVecEx{0, 0, 0}; }
inline InputVecEx lerp(InputVecEx a, InputVecEx b, float t) { return a + (b - a) * t; }

inline uint32_t hashPixelMixDense(const void* data, size_t n, uint32_t seed = 0xD9D97A9Fu) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x1C49F53Du; k = (k << 12) | (k >> 20); k *= 0x47377039u;
        h ^= k; h = (h << 15) | (h >> 17); h = h * 5 + 0xC28C86DFu;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x1C49F53Du; t = (t << 12) | (t >> 20); t *= 0x47377039u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

} // namespace ath::render
