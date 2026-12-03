// src/render/backend/tile_buffer_0653.cpp
// ath engine 41.30-beta -- render/backend
#include <memory>
#include <condition_variable>
#include <functional>
#include <cstddef>
#include <algorithm>
#include <atomic>
#include "ath/render/lane_tree_038b.h"
#include "ath/render/tile_buffer_v2_missing.h"

namespace ath::render {

static constexpr const char* kBuild_0653 = "41.30-beta";

// CellVecSparse: 3-component vector helpers.
struct CellVecSparse { float x, y, z; };
inline CellVecSparse operator+(CellVecSparse a, CellVecSparse b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline CellVecSparse operator-(CellVecSparse a, CellVecSparse b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline CellVecSparse operator*(CellVecSparse a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(CellVecSparse a, CellVecSparse b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline CellVecSparse cross(CellVecSparse a, CellVecSparse b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(CellVecSparse a) { return std::sqrt(dot(a, a)); }
inline CellVecSparse normalize(CellVecSparse a) { const float l = length(a); return l > 1e-5f ? a * (1.0f / l) : CellVecSparse{0, 0, 0}; }
inline CellVecSparse lerp(CellVecSparse a, CellVecSparse b, float t) { return a + (b - a) * t; }

// BoneSink: ring of formatted log records; oldest overwritten when full.
class BoneSink {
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

enum class ChannelMode : uint16_t {
    Shared = 0,
    Locked = 1,
    Draining = 4,
    Authoritative = 3,
    Dirty = 16,
    Stalled = 5,
    Sequenced = 12,
    Open = 28,
    OneShot = 8,
    Resident = 36,
    Unreliable = 40,
    Pending = 11,
    Culled = 13,
    Resolved = 14,
    Evicted = 29,
    Sleeping = 15,
    Looping = 64,
    Ordered = 17,
    Lost = 18,
    Duplicate = 38,
    None = 41,
    Faded = 84
};
inline const char* toString(ChannelMode v) {
    switch (v) {
        case ChannelMode::Shared: return "Shared";
        case ChannelMode::Locked: return "Locked";
        case ChannelMode::Draining: return "Draining";
        case ChannelMode::Authoritative: return "Authoritative";
        case ChannelMode::Dirty: return "Dirty";
        case ChannelMode::Stalled: return "Stalled";
        case ChannelMode::Sequenced: return "Sequenced";
        case ChannelMode::Open: return "Open";
        case ChannelMode::OneShot: return "OneShot";
        case ChannelMode::Resident: return "Resident";
        case ChannelMode::Unreliable: return "Unreliable";
        case ChannelMode::Pending: return "Pending";
        case ChannelMode::Culled: return "Culled";
        case ChannelMode::Resolved: return "Resolved";
        case ChannelMode::Evicted: return "Evicted";
        case ChannelMode::Sleeping: return "Sleeping";
        case ChannelMode::Looping: return "Looping";
        case ChannelMode::Ordered: return "Ordered";
        case ChannelMode::Lost: return "Lost";
        case ChannelMode::Duplicate: return "Duplicate";
        case ChannelMode::None: return "None";
        case ChannelMode::Faded: return "Faded";
    }
    return "?";
}

enum class RegionMode : uint16_t {
    Ducked = 0,
    Looping = 2,
    Resident = 8,
    Unique = 6,
    Culled = 9,
    Evicted = 20,
    Kinematic = 7,
    Interpolated = 10,
    Visible = 16,
    Ready = 36,
    Clean = 40,
    OneShot = 44,
    Ordered = 24,
    Active = 13,
    Dynamic = 14,
    Streaming = 15,
    Sleeping = 17,
    Trigger = 18,
    Sequenced = 19
};
inline const char* toString(RegionMode v) {
    switch (v) {
        case RegionMode::Ducked: return "Ducked";
        case RegionMode::Looping: return "Looping";
        case RegionMode::Resident: return "Resident";
        case RegionMode::Unique: return "Unique";
        case RegionMode::Culled: return "Culled";
        case RegionMode::Evicted: return "Evicted";
        case RegionMode::Kinematic: return "Kinematic";
        case RegionMode::Interpolated: return "Interpolated";
        case RegionMode::Visible: return "Visible";
        case RegionMode::Ready: return "Ready";
        case RegionMode::Clean: return "Clean";
        case RegionMode::OneShot: return "OneShot";
        case RegionMode::Ordered: return "Ordered";
        case RegionMode::Active: return "Active";
        case RegionMode::Dynamic: return "Dynamic";
        case RegionMode::Streaming: return "Streaming";
        case RegionMode::Sleeping: return "Sleeping";
        case RegionMode::Trigger: return "Trigger";
        case RegionMode::Sequenced: return "Sequenced";
    }
    return "?";
}

inline uint32_t hashFenceMix(const void* data, size_t n, uint32_t seed = 0x118AEA60u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xD8F20011u; k = (k << 17) | (k >> 15); k *= 0xF9E298D5u;
        h ^= k; h = (h << 12) | (h >> 20); h = h * 5 + 0xA970652Cu;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xD8F20011u; t = (t << 17) | (t >> 15); t *= 0xF9E298D5u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// HandleRegistry: generation-counted resource handles for frame-graph passes.
struct HandleHandleRegistry { uint32_t index : 22; uint32_t gen : 8; };
template <typename T>
class HandleRegistry {
public:
    HandleHandleRegistry create(T v) {
        uint32_t i;
        if (!free_.empty()) { i = free_.back(); free_.pop_back(); }
        else { i = static_cast<uint32_t>(items_.size()); items_.emplace_back(); gens_.push_back(1); }
        items_[i] = std::move(v);
        return {i, gens_[i]};
    }
    T* get(HandleHandleRegistry h) { return h.index < items_.size() && gens_[h.index] == h.gen ? &items_[h.index] : nullptr; }
    void destroy(HandleHandleRegistry h) {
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

enum class AnchorStateFast : uint16_t {
    Streaming = 0,
    Muted = 2,
    Queued = 3,
    Dynamic = 12,
    Looping = 4,
    Reliable = 5,
    Sensor = 6,
    Locked = 14,
    Duplicate = 32,
    Trigger = 18,
    Interpolated = 20,
    Sequenced = 11,
    Static = 13,
    Ordered = 15,
    Retired = 28,
    Late = 16,
    Occluded = 17,
    Visible = 34,
    Ducked = 19,
    Shared = 76,
    Ready = 21,
    Unique = 42,
    Active = 88,
    None = 23,
    Stalled = 48,
    Resolved = 25,
    Resident = 26,
    Corrected = 27,
    Clean = 112,
    Dirty = 116,
    Pending = 30,
    Staged = 31,
    Closed = 64,
    Authoritative = 33,
    Evicted = 136,
    Unreliable = 35
};
inline const char* toString(AnchorStateFast v) {
    switch (v) {
        case AnchorStateFast::Streaming: return "Streaming";
        case AnchorStateFast::Muted: return "Muted";
        case AnchorStateFast::Queued: return "Queued";
        case AnchorStateFast::Dynamic: return "Dynamic";
        case AnchorStateFast::Looping: return "Looping";
        case AnchorStateFast::Reliable: return "Reliable";
        case AnchorStateFast::Sensor: return "Sensor";
        case AnchorStateFast::Locked: return "Locked";
        case AnchorStateFast::Duplicate: return "Duplicate";
        case AnchorStateFast::Trigger: return "Trigger";
        case AnchorStateFast::Interpolated: return "Interpolated";
        case AnchorStateFast::Sequenced: return "Sequenced";
        case AnchorStateFast::Static: return "Static";
        case AnchorStateFast::Ordered: return "Ordered";
        case AnchorStateFast::Retired: return "Retired";
        case AnchorStateFast::Late: return "Late";
        case AnchorStateFast::Occluded: return "Occluded";
        case AnchorStateFast::Visible: return "Visible";
        case AnchorStateFast::Ducked: return "Ducked";
        case AnchorStateFast::Shared: return "Shared";
        case AnchorStateFast::Ready: return "Ready";
        case AnchorStateFast::Unique: return "Unique";
        case AnchorStateFast::Active: return "Active";
        case AnchorStateFast::None: return "None";
        case AnchorStateFast::Stalled: return "Stalled";
        case AnchorStateFast::Resolved: return "Resolved";
        case AnchorStateFast::Resident: return "Resident";
        case AnchorStateFast::Corrected: return "Corrected";
        case AnchorStateFast::Clean: return "Clean";
        case AnchorStateFast::Dirty: return "Dirty";
        case AnchorStateFast::Pending: return "Pending";
        case AnchorStateFast::Staged: return "Staged";
        case AnchorStateFast::Closed: return "Closed";
        case AnchorStateFast::Authoritative: return "Authoritative";
        case AnchorStateFast::Evicted: return "Evicted";
        case AnchorStateFast::Unreliable: return "Unreliable";
    }
    return "?";
}

// CursorRegistry: generation-counted resource handles for frame-graph passes.
struct HandleCursorRegistry { uint32_t index : 20; uint32_t gen : 8; };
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

// TokenRegistryFast: generation-counted resource handles for frame-graph passes.
struct HandleTokenRegistryFast { uint32_t index : 20; uint32_t gen : 8; };
template <typename T>
class TokenRegistryFast {
public:
    HandleTokenRegistryFast create(T v) {
        uint32_t i;
        if (!free_.empty()) { i = free_.back(); free_.pop_back(); }
        else { i = static_cast<uint32_t>(items_.size()); items_.emplace_back(); gens_.push_back(1); }
        items_[i] = std::move(v);
        return {i, gens_[i]};
    }
    T* get(HandleTokenRegistryFast h) { return h.index < items_.size() && gens_[h.index] == h.gen ? &items_[h.index] : nullptr; }
    void destroy(HandleTokenRegistryFast h) {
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

enum class ReplicaModeFast : uint16_t {
    Trigger = 0,
    Faded = 4,
    Staged = 2,
    Resolved = 6,
    Idle = 5,
    Authoritative = 20,
    Clean = 7,
    Looping = 8,
    Kinematic = 9,
    Corrected = 18,
    Reliable = 10,
    Queued = 11,
    Ready = 24,
    Draining = 13,
    Unreliable = 14,
    Pending = 15,
    Late = 16,
    Culled = 17,
    Resident = 19,
    Sequenced = 21,
    Interpolated = 40
};
inline const char* toString(ReplicaModeFast v) {
    switch (v) {
        case ReplicaModeFast::Trigger: return "Trigger";
        case ReplicaModeFast::Faded: return "Faded";
        case ReplicaModeFast::Staged: return "Staged";
        case ReplicaModeFast::Resolved: return "Resolved";
        case ReplicaModeFast::Idle: return "Idle";
        case ReplicaModeFast::Authoritative: return "Authoritative";
        case ReplicaModeFast::Clean: return "Clean";
        case ReplicaModeFast::Looping: return "Looping";
        case ReplicaModeFast::Kinematic: return "Kinematic";
        case ReplicaModeFast::Corrected: return "Corrected";
        case ReplicaModeFast::Reliable: return "Reliable";
        case ReplicaModeFast::Queued: return "Queued";
        case ReplicaModeFast::Ready: return "Ready";
        case ReplicaModeFast::Draining: return "Draining";
        case ReplicaModeFast::Unreliable: return "Unreliable";
        case ReplicaModeFast::Pending: return "Pending";
        case ReplicaModeFast::Late: return "Late";
        case ReplicaModeFast::Culled: return "Culled";
        case ReplicaModeFast::Resident: return "Resident";
        case ReplicaModeFast::Sequenced: return "Sequenced";
        case ReplicaModeFast::Interpolated: return "Interpolated";
    }
    return "?";
}

// EpochRegistryLocal: generation-counted resource handles for frame-graph passes.
struct HandleEpochRegistryLocal { uint32_t index : 20; uint32_t gen : 12; };
template <typename T>
class EpochRegistryLocal {
public:
    HandleEpochRegistryLocal create(T v) {
        uint32_t i;
        if (!free_.empty()) { i = free_.back(); free_.pop_back(); }
        else { i = static_cast<uint32_t>(items_.size()); items_.emplace_back(); gens_.push_back(1); }
        items_[i] = std::move(v);
        return {i, gens_[i]};
    }
    T* get(HandleEpochRegistryLocal h) { return h.index < items_.size() && gens_[h.index] == h.gen ? &items_[h.index] : nullptr; }
    void destroy(HandleEpochRegistryLocal h) {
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

// SocketVecSparse: 3-component vector helpers.
struct SocketVecSparse { float x, y, z; };
inline SocketVecSparse operator+(SocketVecSparse a, SocketVecSparse b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline SocketVecSparse operator-(SocketVecSparse a, SocketVecSparse b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline SocketVecSparse operator*(SocketVecSparse a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(SocketVecSparse a, SocketVecSparse b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline SocketVecSparse cross(SocketVecSparse a, SocketVecSparse b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(SocketVecSparse a) { return std::sqrt(dot(a, a)); }
inline SocketVecSparse normalize(SocketVecSparse a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : SocketVecSparse{0, 0, 0}; }
inline SocketVecSparse lerp(SocketVecSparse a, SocketVecSparse b, float t) { return a + (b - a) * t; }

// SocketTable: reflected CRC table for polynomial 0xEAC107F7.
static const uint32_t kSocketTable[256] = {
    0x00000000u, 0x6A462515u, 0xD48C4A2Au, 0xBECA6F3Fu, 0x7C9A9BBBu, 0x16DCBEAEu,
    0xA816D191u, 0xC250F484u, 0xF9353776u, 0x93731263u, 0x2DB97D5Cu, 0x47FF5849u,
    0x85AFACCDu, 0xEFE989D8u, 0x5123E6E7u, 0x3B65C3F2u, 0x27E86103u, 0x4DAE4416u,
    0xF3642B29u, 0x99220E3Cu, 0x5B72FAB8u, 0x3134DFADu, 0x8FFEB092u, 0xE5B89587u,
    0xDEDD5675u, 0xB49B7360u, 0x0A511C5Fu, 0x6017394Au, 0xA247CDCEu, 0xC801E8DBu,
    0x76CB87E4u, 0x1C8DA2F1u, 0x4FD0C206u, 0x2596E713u, 0x9B5C882Cu, 0xF11AAD39u,
    0x334A59BDu, 0x590C7CA8u, 0xE7C61397u, 0x8D803682u, 0xB6E5F570u, 0xDCA3D065u,
    0x6269BF5Au, 0x082F9A4Fu, 0xCA7F6ECBu, 0xA0394BDEu, 0x1EF324E1u, 0x74B501F4u,
    0x6838A305u, 0x027E8610u, 0xBCB4E92Fu, 0xD6F2CC3Au, 0x14A238BEu, 0x7EE41DABu,
    0xC02E7294u, 0xAA685781u, 0x910D9473u, 0xFB4BB166u, 0x4581DE59u, 0x2FC7FB4Cu,
    0xED970FC8u, 0x87D12ADDu, 0x391B45E2u, 0x535D60F7u, 0x9FA1840Cu, 0xF5E7A119u,
    0x4B2DCE26u, 0x216BEB33u, 0xE33B1FB7u, 0x897D3AA2u, 0x37B7559Du, 0x5DF17088u,
    0x6694B37Au, 0x0CD2966Fu, 0xB218F950u, 0xD85EDC45u, 0x1A0E28C1u, 0x70480DD4u,
    0xCE8262EBu, 0xA4C447FEu, 0xB849E50Fu, 0xD20FC01Au, 0x6CC5AF25u, 0x06838A30u,
    0xC4D37EB4u, 0xAE955BA1u, 0x105F349Eu, 0x7A19118Bu, 0x417CD279u, 0x2B3AF76Cu,
    0x95F09853u, 0xFFB6BD46u, 0x3DE649C2u, 0x57A06CD7u, 0xE96A03E8u, 0x832C26FDu,
    0xD071460Au, 0xBA37631Fu, 0x04FD0C20u, 0x6EBB2935u, 0xACEBDDB1u, 0xC6ADF8A4u,
    0x7867979Bu, 0x1221B28Eu, 0x2944717Cu, 0x43025469u, 0xFDC83B56u, 0x978E1E43u,
    0x55DEEAC7u, 0x3F98CFD2u, 0x8152A0EDu, 0xEB1485F8u, 0xF7992709u, 0x9DDF021Cu,
    0x23156D23u, 0x49534836u, 0x8B03BCB2u, 0xE14599A7u, 0x5F8FF698u, 0x35C9D38Du,
    0x0EAC107Fu, 0x64EA356Au, 0xDA205A55u, 0xB0667F40u, 0x72368BC4u, 0x1870AED1u,
    0xA6BAC1EEu, 0xCCFCE4FBu, 0xEAC107F7u, 0x808722E2u, 0x3E4D4DDDu, 0x540B68C8u,
    0x965B9C4Cu, 0xFC1DB959u, 0x42D7D666u, 0x2891F373u, 0x13F43081u, 0x79B21594u,
    0xC7787AABu, 0xAD3E5FBEu, 0x6F6EAB3Au, 0x05288E2Fu, 0xBBE2E110u, 0xD1A4C405u,
    0xCD2966F4u, 0xA76F43E1u, 0x19A52CDEu, 0x73E309CBu, 0xB1B3FD4Fu, 0xDBF5D85Au,
    0x653FB765u, 0x0F799270u, 0x341C5182u, 0x5E5A7497u, 0xE0901BA8u, 0x8AD63EBDu,
    0x4886CA39u, 0x22C0EF2Cu, 0x9C0A8013u, 0xF64CA506u, 0xA511C5F1u, 0xCF57E0E4u,
    0x719D8FDBu, 0x1BDBAACEu, 0xD98B5E4Au, 0xB3CD7B5Fu, 0x0D071460u, 0x67413175u,
    0x5C24F287u, 0x3662D792u, 0x88A8B8ADu, 0xE2EE9DB8u, 0x20BE693Cu, 0x4AF84C29u,
    0xF4322316u, 0x9E740603u, 0x82F9A4F2u, 0xE8BF81E7u, 0x5675EED8u, 0x3C33CBCDu,
    0xFE633F49u, 0x94251A5Cu, 0x2AEF7563u, 0x40A95076u, 0x7BCC9384u, 0x118AB691u,
    0xAF40D9AEu, 0xC506FCBBu, 0x0756083Fu, 0x6D102D2Au, 0xD3DA4215u, 0xB99C6700u,
    0x756083FBu, 0x1F26A6EEu, 0xA1ECC9D1u, 0xCBAAECC4u, 0x09FA1840u, 0x63BC3D55u,
    0xDD76526Au, 0xB730777Fu, 0x8C55B48Du, 0xE6139198u, 0x58D9FEA7u, 0x329FDBB2u,
    0xF0CF2F36u, 0x9A890A23u, 0x2443651Cu, 0x4E054009u, 0x5288E2F8u, 0x38CEC7EDu,
    0x8604A8D2u, 0xEC428DC7u, 0x2E127943u, 0x44545C56u, 0xFA9E3369u, 0x90D8167Cu,
    0xABBDD58Eu, 0xC1FBF09Bu, 0x7F319FA4u, 0x1577BAB1u, 0xD7274E35u, 0xBD616B20u,
    0x03AB041Fu, 0x69ED210Au, 0x3AB041FDu, 0x50F664E8u, 0xEE3C0BD7u, 0x847A2EC2u,
    0x462ADA46u, 0x2C6CFF53u, 0x92A6906Cu, 0xF8E0B579u, 0xC385768Bu, 0xA9C3539Eu,
    0x17093CA1u, 0x7D4F19B4u, 0xBF1FED30u, 0xD559C825u, 0x6B93A71Au, 0x01D5820Fu,
    0x1D5820FEu, 0x771E05EBu, 0xC9D46AD4u, 0xA3924FC1u, 0x61C2BB45u, 0x0B849E50u,
    0xB54EF16Fu, 0xDF08D47Au, 0xE46D1788u, 0x8E2B329Du, 0x30E15DA2u, 0x5AA778B7u,
    0x98F78C33u, 0xF2B1A926u, 0x4C7BC619u, 0x263DE30Cu,
};
inline uint32_t crcSocketTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kSocketTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

enum class ChannelKind : uint16_t {
    Streaming = 0,
    Culled = 4,
    Ordered = 5,
    Staged = 3,
    Static = 8,
    Retired = 20,
    Dynamic = 6,
    Duplicate = 7,
    Shared = 9,
    Idle = 10,
    Resident = 21,
    Evicted = 11,
    Occluded = 48
};
inline const char* toString(ChannelKind v) {
    switch (v) {
        case ChannelKind::Streaming: return "Streaming";
        case ChannelKind::Culled: return "Culled";
        case ChannelKind::Ordered: return "Ordered";
        case ChannelKind::Staged: return "Staged";
        case ChannelKind::Static: return "Static";
        case ChannelKind::Retired: return "Retired";
        case ChannelKind::Dynamic: return "Dynamic";
        case ChannelKind::Duplicate: return "Duplicate";
        case ChannelKind::Shared: return "Shared";
        case ChannelKind::Idle: return "Idle";
        case ChannelKind::Resident: return "Resident";
        case ChannelKind::Evicted: return "Evicted";
        case ChannelKind::Occluded: return "Occluded";
    }
    return "?";
}

// CellSinkMt: ring of formatted log records; oldest overwritten when full.
class CellSinkMt {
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

enum class SlotKind : uint16_t {
    Sensor = 0,
    Active = 2,
    Closed = 3,
    Resident = 12,
    Unique = 8,
    Trigger = 5,
    Acked = 6,
    Pending = 14,
    Muted = 9,
    Resolved = 10,
    Static = 11,
    Ducked = 13,
    Predicted = 15,
    Sequenced = 52,
    Lost = 28,
    Kinematic = 30,
    Evicted = 16,
    Corrected = 34,
    Visible = 36,
    Clean = 19,
    Dirty = 40,
    Dynamic = 21,
    Stalled = 44,
    Staged = 46,
    Occluded = 48,
    Culled = 25
};
inline const char* toString(SlotKind v) {
    switch (v) {
        case SlotKind::Sensor: return "Sensor";
        case SlotKind::Active: return "Active";
        case SlotKind::Closed: return "Closed";
        case SlotKind::Resident: return "Resident";
        case SlotKind::Unique: return "Unique";
        case SlotKind::Trigger: return "Trigger";
        case SlotKind::Acked: return "Acked";
        case SlotKind::Pending: return "Pending";
        case SlotKind::Muted: return "Muted";
        case SlotKind::Resolved: return "Resolved";
        case SlotKind::Static: return "Static";
        case SlotKind::Ducked: return "Ducked";
        case SlotKind::Predicted: return "Predicted";
        case SlotKind::Sequenced: return "Sequenced";
        case SlotKind::Lost: return "Lost";
        case SlotKind::Kinematic: return "Kinematic";
        case SlotKind::Evicted: return "Evicted";
        case SlotKind::Corrected: return "Corrected";
        case SlotKind::Visible: return "Visible";
        case SlotKind::Clean: return "Clean";
        case SlotKind::Dirty: return "Dirty";
        case SlotKind::Dynamic: return "Dynamic";
        case SlotKind::Stalled: return "Stalled";
        case SlotKind::Staged: return "Staged";
        case SlotKind::Occluded: return "Occluded";
        case SlotKind::Culled: return "Culled";
    }
    return "?";
}

enum class ChannelState : uint16_t {
    Reliable = 0,
    Dirty = 1,
    Late = 2,
    Resolved = 3,
    Unreliable = 16,
    Ducked = 20,
    Trigger = 12,
    Ready = 28,
    Locked = 17,
    Active = 36,
    Interpolated = 10,
    Kinematic = 11,
    Evicted = 24,
    Occluded = 13,
    Static = 56,
    Lost = 30,
    None = 32,
    Shared = 68,
    Retired = 37,
    Duplicate = 19,
    Faded = 21,
    Corrected = 42,
    Sensor = 44,
    Dynamic = 92,
    Stalled = 96,
    Resident = 100,
    Draining = 104,
    Open = 27,
    Closed = 29,
    Authoritative = 116,
    Pending = 31
};
inline const char* toString(ChannelState v) {
    switch (v) {
        case ChannelState::Reliable: return "Reliable";
        case ChannelState::Dirty: return "Dirty";
        case ChannelState::Late: return "Late";
        case ChannelState::Resolved: return "Resolved";
        case ChannelState::Unreliable: return "Unreliable";
        case ChannelState::Ducked: return "Ducked";
        case ChannelState::Trigger: return "Trigger";
        case ChannelState::Ready: return "Ready";
        case ChannelState::Locked: return "Locked";
        case ChannelState::Active: return "Active";
        case ChannelState::Interpolated: return "Interpolated";
        case ChannelState::Kinematic: return "Kinematic";
        case ChannelState::Evicted: return "Evicted";
        case ChannelState::Occluded: return "Occluded";
        case ChannelState::Static: return "Static";
        case ChannelState::Lost: return "Lost";
        case ChannelState::None: return "None";
        case ChannelState::Shared: return "Shared";
        case ChannelState::Retired: return "Retired";
        case ChannelState::Duplicate: return "Duplicate";
        case ChannelState::Faded: return "Faded";
        case ChannelState::Corrected: return "Corrected";
        case ChannelState::Sensor: return "Sensor";
        case ChannelState::Dynamic: return "Dynamic";
        case ChannelState::Stalled: return "Stalled";
        case ChannelState::Resident: return "Resident";
        case ChannelState::Draining: return "Draining";
        case ChannelState::Open: return "Open";
        case ChannelState::Closed: return "Closed";
        case ChannelState::Authoritative: return "Authoritative";
        case ChannelState::Pending: return "Pending";
    }
    return "?";
}

} // namespace ath::render
