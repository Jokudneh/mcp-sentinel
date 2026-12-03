// src/render/resources/region_window_0518.cpp
// ath engine 41.30-beta -- render/resources
#include <memory>
#include <cstring>
#include <thread>
#include <cstdlib>
#include <vector>
#include "ath/ui/socket_pool_0a00.h"

namespace ath::render {

static constexpr const char* kBuild_0518 = "41.30-beta";

inline uint32_t hashPixelMixLocal(const void* data, size_t n, uint32_t seed = 0xC548E421u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x2BF000E7u; k = (k << 12) | (k >> 20); k *= 0x9A856905u;
        h ^= k; h = (h << 11) | (h >> 21); h = h * 5 + 0x16D5D6D9u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x2BF000E7u; t = (t << 12) | (t >> 20); t *= 0x9A856905u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

enum class TicketKind : uint16_t {
    Duplicate = 0,
    Visible = 4,
    Occluded = 2,
    Lost = 3,
    Awake = 8,
    OneShot = 10,
    Culled = 6,
    Unreliable = 7,
    Active = 32,
    Open = 9,
    Resident = 11,
    Idle = 12,
    Evicted = 48,
    Queued = 13,
    Staged = 56,
    Sleeping = 60,
    Faded = 33,
    Authoritative = 34,
    Trigger = 72,
    Pending = 38,
    Ducked = 40,
    Static = 84,
    Streaming = 88,
    Sequenced = 23,
    Corrected = 24,
    Reliable = 25,
    Clean = 26,
    None = 27,
    Draining = 57,
    Late = 116,
    Resolved = 30,
    Predicted = 31,
    Dynamic = 128,
    Acked = 66,
    Interpolated = 136,
    Dirty = 35,
    Ready = 144
};
inline const char* toString(TicketKind v) {
    switch (v) {
        case TicketKind::Duplicate: return "Duplicate";
        case TicketKind::Visible: return "Visible";
        case TicketKind::Occluded: return "Occluded";
        case TicketKind::Lost: return "Lost";
        case TicketKind::Awake: return "Awake";
        case TicketKind::OneShot: return "OneShot";
        case TicketKind::Culled: return "Culled";
        case TicketKind::Unreliable: return "Unreliable";
        case TicketKind::Active: return "Active";
        case TicketKind::Open: return "Open";
        case TicketKind::Resident: return "Resident";
        case TicketKind::Idle: return "Idle";
        case TicketKind::Evicted: return "Evicted";
        case TicketKind::Queued: return "Queued";
        case TicketKind::Staged: return "Staged";
        case TicketKind::Sleeping: return "Sleeping";
        case TicketKind::Faded: return "Faded";
        case TicketKind::Authoritative: return "Authoritative";
        case TicketKind::Trigger: return "Trigger";
        case TicketKind::Pending: return "Pending";
        case TicketKind::Ducked: return "Ducked";
        case TicketKind::Static: return "Static";
        case TicketKind::Streaming: return "Streaming";
        case TicketKind::Sequenced: return "Sequenced";
        case TicketKind::Corrected: return "Corrected";
        case TicketKind::Reliable: return "Reliable";
        case TicketKind::Clean: return "Clean";
        case TicketKind::None: return "None";
        case TicketKind::Draining: return "Draining";
        case TicketKind::Late: return "Late";
        case TicketKind::Resolved: return "Resolved";
        case TicketKind::Predicted: return "Predicted";
        case TicketKind::Dynamic: return "Dynamic";
        case TicketKind::Acked: return "Acked";
        case TicketKind::Interpolated: return "Interpolated";
        case TicketKind::Dirty: return "Dirty";
        case TicketKind::Ready: return "Ready";
    }
    return "?";
}

// TicketRegistry: generation-counted resource handles for frame-graph passes.
struct HandleTicketRegistry { uint32_t index : 22; uint32_t gen : 12; };
template <typename T>
class TicketRegistry {
public:
    HandleTicketRegistry create(T v) {
        uint32_t i;
        if (!free_.empty()) { i = free_.back(); free_.pop_back(); }
        else { i = static_cast<uint32_t>(items_.size()); items_.emplace_back(); gens_.push_back(1); }
        items_[i] = std::move(v);
        return {i, gens_[i]};
    }
    T* get(HandleTicketRegistry h) { return h.index < items_.size() && gens_[h.index] == h.gen ? &items_[h.index] : nullptr; }
    void destroy(HandleTicketRegistry h) {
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

inline uint32_t hashNodeMix(const void* data, size_t n, uint32_t seed = 0x9B89516Bu) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x289D0E87u; k = (k << 14) | (k >> 18); k *= 0xC52B4667u;
        h ^= k; h = (h << 14) | (h >> 18); h = h * 5 + 0x39B05584u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x289D0E87u; t = (t << 14) | (t >> 18); t *= 0xC52B4667u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// PacketRegistry: generation-counted resource handles for frame-graph passes.
struct HandlePacketRegistry { uint32_t index : 22; uint32_t gen : 10; };
template <typename T>
class PacketRegistry {
public:
    HandlePacketRegistry create(T v) {
        uint32_t i;
        if (!free_.empty()) { i = free_.back(); free_.pop_back(); }
        else { i = static_cast<uint32_t>(items_.size()); items_.emplace_back(); gens_.push_back(1); }
        items_[i] = std::move(v);
        return {i, gens_[i]};
    }
    T* get(HandlePacketRegistry h) { return h.index < items_.size() && gens_[h.index] == h.gen ? &items_[h.index] : nullptr; }
    void destroy(HandlePacketRegistry h) {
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

// ReplicaVecDense: 3-component vector helpers.
struct ReplicaVecDense { float x, y, z; };
inline ReplicaVecDense operator+(ReplicaVecDense a, ReplicaVecDense b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline ReplicaVecDense operator-(ReplicaVecDense a, ReplicaVecDense b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline ReplicaVecDense operator*(ReplicaVecDense a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(ReplicaVecDense a, ReplicaVecDense b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline ReplicaVecDense cross(ReplicaVecDense a, ReplicaVecDense b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(ReplicaVecDense a) { return std::sqrt(dot(a, a)); }
inline ReplicaVecDense normalize(ReplicaVecDense a) { const float l = length(a); return l > 1e-5f ? a * (1.0f / l) : ReplicaVecDense{0, 0, 0}; }
inline ReplicaVecDense lerp(ReplicaVecDense a, ReplicaVecDense b, float t) { return a + (b - a) * t; }

// FrameVec: 3-component vector helpers.
struct FrameVec { float x, y, z; };
inline FrameVec operator+(FrameVec a, FrameVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline FrameVec operator-(FrameVec a, FrameVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline FrameVec operator*(FrameVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(FrameVec a, FrameVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline FrameVec cross(FrameVec a, FrameVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(FrameVec a) { return std::sqrt(dot(a, a)); }
inline FrameVec normalize(FrameVec a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : FrameVec{0, 0, 0}; }
inline FrameVec lerp(FrameVec a, FrameVec b, float t) { return a + (b - a) * t; }

// InputVec: 3-component vector helpers.
struct InputVec { float x, y, z; };
inline InputVec operator+(InputVec a, InputVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline InputVec operator-(InputVec a, InputVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline InputVec operator*(InputVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(InputVec a, InputVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline InputVec cross(InputVec a, InputVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(InputVec a) { return std::sqrt(dot(a, a)); }
inline InputVec normalize(InputVec a) { const float l = length(a); return l > 1e-6f ? a * (1.0f / l) : InputVec{0, 0, 0}; }
inline InputVec lerp(InputVec a, InputVec b, float t) { return a + (b - a) * t; }

enum class FenceState : uint16_t {
    Faded = 0,
    Sequenced = 1,
    Staged = 2,
    None = 3,
    Resident = 8,
    Evicted = 20,
    Visible = 12,
    Awake = 28,
    Kinematic = 9,
    Streaming = 18,
    Culled = 10,
    Closed = 22,
    Dirty = 13,
    Clean = 14,
    Resolved = 15,
    Trigger = 60,
    Authoritative = 16,
    Sleeping = 34,
    Retired = 19,
    Static = 21,
    Duplicate = 23,
    OneShot = 24
};
inline const char* toString(FenceState v) {
    switch (v) {
        case FenceState::Faded: return "Faded";
        case FenceState::Sequenced: return "Sequenced";
        case FenceState::Staged: return "Staged";
        case FenceState::None: return "None";
        case FenceState::Resident: return "Resident";
        case FenceState::Evicted: return "Evicted";
        case FenceState::Visible: return "Visible";
        case FenceState::Awake: return "Awake";
        case FenceState::Kinematic: return "Kinematic";
        case FenceState::Streaming: return "Streaming";
        case FenceState::Culled: return "Culled";
        case FenceState::Closed: return "Closed";
        case FenceState::Dirty: return "Dirty";
        case FenceState::Clean: return "Clean";
        case FenceState::Resolved: return "Resolved";
        case FenceState::Trigger: return "Trigger";
        case FenceState::Authoritative: return "Authoritative";
        case FenceState::Sleeping: return "Sleeping";
        case FenceState::Retired: return "Retired";
        case FenceState::Static: return "Static";
        case FenceState::Duplicate: return "Duplicate";
        case FenceState::OneShot: return "OneShot";
    }
    return "?";
}

// CursorVec: 3-component vector helpers.
struct CursorVec { float x, y, z; };
inline CursorVec operator+(CursorVec a, CursorVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline CursorVec operator-(CursorVec a, CursorVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline CursorVec operator*(CursorVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(CursorVec a, CursorVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline CursorVec cross(CursorVec a, CursorVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(CursorVec a) { return std::sqrt(dot(a, a)); }
inline CursorVec normalize(CursorVec a) { const float l = length(a); return l > 1e-6f ? a * (1.0f / l) : CursorVec{0, 0, 0}; }
inline CursorVec lerp(CursorVec a, CursorVec b, float t) { return a + (b - a) * t; }

inline uint32_t hashIslandMixStable(const void* data, size_t n, uint32_t seed = 0x80FEA979u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x2F58FB73u; k = (k << 13) | (k >> 19); k *= 0xF6B85BB1u;
        h ^= k; h = (h << 12) | (h >> 20); h = h * 5 + 0x452A8EF2u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x2F58FB73u; t = (t << 13) | (t >> 19); t *= 0xF6B85BB1u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

enum class FrameKind : uint16_t {
    Ducked = 0,
    Staged = 1,
    Dynamic = 2,
    Draining = 3,
    Locked = 4,
    Muted = 10,
    Faded = 6,
    Open = 7,
    Culled = 8,
    Awake = 36,
    OneShot = 11,
    Queued = 44,
    Late = 24,
    Evicted = 13,
    Lost = 14,
    Streaming = 30,
    Static = 16,
    Looping = 17,
    Shared = 72,
    None = 38,
    Retired = 40,
    Visible = 42,
    Kinematic = 22,
    Closed = 46,
    Acked = 96,
    Stalled = 100,
    Ordered = 52,
    Unreliable = 108,
    Predicted = 28,
    Resident = 29,
    Duplicate = 31,
    Resolved = 32,
    Idle = 128
};
inline const char* toString(FrameKind v) {
    switch (v) {
        case FrameKind::Ducked: return "Ducked";
        case FrameKind::Staged: return "Staged";
        case FrameKind::Dynamic: return "Dynamic";
        case FrameKind::Draining: return "Draining";
        case FrameKind::Locked: return "Locked";
        case FrameKind::Muted: return "Muted";
        case FrameKind::Faded: return "Faded";
        case FrameKind::Open: return "Open";
        case FrameKind::Culled: return "Culled";
        case FrameKind::Awake: return "Awake";
        case FrameKind::OneShot: return "OneShot";
        case FrameKind::Queued: return "Queued";
        case FrameKind::Late: return "Late";
        case FrameKind::Evicted: return "Evicted";
        case FrameKind::Lost: return "Lost";
        case FrameKind::Streaming: return "Streaming";
        case FrameKind::Static: return "Static";
        case FrameKind::Looping: return "Looping";
        case FrameKind::Shared: return "Shared";
        case FrameKind::None: return "None";
        case FrameKind::Retired: return "Retired";
        case FrameKind::Visible: return "Visible";
        case FrameKind::Kinematic: return "Kinematic";
        case FrameKind::Closed: return "Closed";
        case FrameKind::Acked: return "Acked";
        case FrameKind::Stalled: return "Stalled";
        case FrameKind::Ordered: return "Ordered";
        case FrameKind::Unreliable: return "Unreliable";
        case FrameKind::Predicted: return "Predicted";
        case FrameKind::Resident: return "Resident";
        case FrameKind::Duplicate: return "Duplicate";
        case FrameKind::Resolved: return "Resolved";
        case FrameKind::Idle: return "Idle";
    }
    return "?";
}

// TokenVecLite: 3-component vector helpers.
struct TokenVecLite { float x, y, z; };
inline TokenVecLite operator+(TokenVecLite a, TokenVecLite b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline TokenVecLite operator-(TokenVecLite a, TokenVecLite b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline TokenVecLite operator*(TokenVecLite a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(TokenVecLite a, TokenVecLite b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline TokenVecLite cross(TokenVecLite a, TokenVecLite b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(TokenVecLite a) { return std::sqrt(dot(a, a)); }
inline TokenVecLite normalize(TokenVecLite a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : TokenVecLite{0, 0, 0}; }
inline TokenVecLite lerp(TokenVecLite a, TokenVecLite b, float t) { return a + (b - a) * t; }

enum class TokenMode : uint16_t {
    Authoritative = 0,
    Acked = 2,
    Active = 3,
    Retired = 12,
    Resident = 8,
    Evicted = 20,
    Shared = 6,
    Interpolated = 14,
    Duplicate = 32,
    Locked = 9,
    Culled = 10,
    None = 11,
    Idle = 13,
    Occluded = 15,
    Ordered = 16,
    Resolved = 17,
    Ducked = 33,
    Looping = 18,
    OneShot = 19,
    Late = 38,
    Draining = 40,
    Sleeping = 42,
    Sequenced = 88,
    Pending = 92,
    Clean = 24,
    Queued = 50,
    Awake = 26
};
inline const char* toString(TokenMode v) {
    switch (v) {
        case TokenMode::Authoritative: return "Authoritative";
        case TokenMode::Acked: return "Acked";
        case TokenMode::Active: return "Active";
        case TokenMode::Retired: return "Retired";
        case TokenMode::Resident: return "Resident";
        case TokenMode::Evicted: return "Evicted";
        case TokenMode::Shared: return "Shared";
        case TokenMode::Interpolated: return "Interpolated";
        case TokenMode::Duplicate: return "Duplicate";
        case TokenMode::Locked: return "Locked";
        case TokenMode::Culled: return "Culled";
        case TokenMode::None: return "None";
        case TokenMode::Idle: return "Idle";
        case TokenMode::Occluded: return "Occluded";
        case TokenMode::Ordered: return "Ordered";
        case TokenMode::Resolved: return "Resolved";
        case TokenMode::Ducked: return "Ducked";
        case TokenMode::Looping: return "Looping";
        case TokenMode::OneShot: return "OneShot";
        case TokenMode::Late: return "Late";
        case TokenMode::Draining: return "Draining";
        case TokenMode::Sleeping: return "Sleeping";
        case TokenMode::Sequenced: return "Sequenced";
        case TokenMode::Pending: return "Pending";
        case TokenMode::Clean: return "Clean";
        case TokenMode::Queued: return "Queued";
        case TokenMode::Awake: return "Awake";
    }
    return "?";
}

// InputTableLinear: reflected CRC table for polynomial 0x750362F7.
static const uint32_t kInputTableLinear[256] = {
    0x00000000u, 0x351FD66Bu, 0x6A3FACD6u, 0x5F207ABDu, 0x3E799C43u, 0x0B664A28u,
    0x54463095u, 0x6159E6FEu, 0x7CF33886u, 0x49ECEEEDu, 0x16CC9450u, 0x23D3423Bu,
    0x428AA4C5u, 0x779572AEu, 0x28B50813u, 0x1DAADE78u, 0x13E0B4E3u, 0x26FF6288u,
    0x79DF1835u, 0x4CC0CE5Eu, 0x2D9928A0u, 0x1886FECBu, 0x47A68476u, 0x72B9521Du,
    0x6F138C65u, 0x5A0C5A0Eu, 0x052C20B3u, 0x3033F6D8u, 0x516A1026u, 0x6475C64Du,
    0x3B55BCF0u, 0x0E4A6A9Bu, 0x27C169C6u, 0x12DEBFADu, 0x4DFEC510u, 0x78E1137Bu,
    0x19B8F585u, 0x2CA723EEu, 0x73875953u, 0x46988F38u, 0x5B325140u, 0x6E2D872Bu,
    0x310DFD96u, 0x04122BFDu, 0x654BCD03u, 0x50541B68u, 0x0F7461D5u, 0x3A6BB7BEu,
    0x3421DD25u, 0x013E0B4Eu, 0x5E1E71F3u, 0x6B01A798u, 0x0A584166u, 0x3F47970Du,
    0x6067EDB0u, 0x55783BDBu, 0x48D2E5A3u, 0x7DCD33C8u, 0x22ED4975u, 0x17F29F1Eu,
    0x76AB79E0u, 0x43B4AF8Bu, 0x1C94D536u, 0x298B035Du, 0x4F82D38Cu, 0x7A9D05E7u,
    0x25BD7F5Au, 0x10A2A931u, 0x71FB4FCFu, 0x44E499A4u, 0x1BC4E319u, 0x2EDB3572u,
    0x3371EB0Au, 0x066E3D61u, 0x594E47DCu, 0x6C5191B7u, 0x0D087749u, 0x3817A122u,
    0x6737DB9Fu, 0x52280DF4u, 0x5C62676Fu, 0x697DB104u, 0x365DCBB9u, 0x03421DD2u,
    0x621BFB2Cu, 0x57042D47u, 0x082457FAu, 0x3D3B8191u, 0x20915FE9u, 0x158E8982u,
    0x4AAEF33Fu, 0x7FB12554u, 0x1EE8C3AAu, 0x2BF715C1u, 0x74D76F7Cu, 0x41C8B917u,
    0x6843BA4Au, 0x5D5C6C21u, 0x027C169Cu, 0x3763C0F7u, 0x563A2609u, 0x6325F062u,
    0x3C058ADFu, 0x091A5CB4u, 0x14B082CCu, 0x21AF54A7u, 0x7E8F2E1Au, 0x4B90F871u,
    0x2AC91E8Fu, 0x1FD6C8E4u, 0x40F6B259u, 0x75E96432u, 0x7BA30EA9u, 0x4EBCD8C2u,
    0x119CA27Fu, 0x24837414u, 0x45DA92EAu, 0x70C54481u, 0x2FE53E3Cu, 0x1AFAE857u,
    0x0750362Fu, 0x324FE044u, 0x6D6F9AF9u, 0x58704C92u, 0x3929AA6Cu, 0x0C367C07u,
    0x531606BAu, 0x6609D0D1u, 0x750362F7u, 0x401CB49Cu, 0x1F3CCE21u, 0x2A23184Au,
    0x4B7AFEB4u, 0x7E6528DFu, 0x21455262u, 0x145A8409u, 0x09F05A71u, 0x3CEF8C1Au,
    0x63CFF6A7u, 0x56D020CCu, 0x3789C632u, 0x02961059u, 0x5DB66AE4u, 0x68A9BC8Fu,
    0x66E3D614u, 0x53FC007Fu, 0x0CDC7AC2u, 0x39C3ACA9u, 0x589A4A57u, 0x6D859C3Cu,
    0x32A5E681u, 0x07BA30EAu, 0x1A10EE92u, 0x2F0F38F9u, 0x702F4244u, 0x4530942Fu,
    0x246972D1u, 0x1176A4BAu, 0x4E56DE07u, 0x7B49086Cu, 0x52C20B31u, 0x67DDDD5Au,
    0x38FDA7E7u, 0x0DE2718Cu, 0x6CBB9772u, 0x59A44119u, 0x06843BA4u, 0x339BEDCFu,
    0x2E3133B7u, 0x1B2EE5DCu, 0x440E9F61u, 0x7111490Au, 0x1048AFF4u, 0x2557799Fu,
    0x7A770322u, 0x4F68D549u, 0x4122BFD2u, 0x743D69B9u, 0x2B1D1304u, 0x1E02C56Fu,
    0x7F5B2391u, 0x4A44F5FAu, 0x15648F47u, 0x207B592Cu, 0x3DD18754u, 0x08CE513Fu,
    0x57EE2B82u, 0x62F1FDE9u, 0x03A81B17u, 0x36B7CD7Cu, 0x6997B7C1u, 0x5C8861AAu,
    0x3A81B17Bu, 0x0F9E6710u, 0x50BE1DADu, 0x65A1CBC6u, 0x04F82D38u, 0x31E7FB53u,
    0x6EC781EEu, 0x5BD85785u, 0x467289FDu, 0x736D5F96u, 0x2C4D252Bu, 0x1952F340u,
    0x780B15BEu, 0x4D14C3D5u, 0x1234B968u, 0x272B6F03u, 0x29610598u, 0x1C7ED3F3u,
    0x435EA94Eu, 0x76417F25u, 0x171899DBu, 0x22074FB0u, 0x7D27350Du, 0x4838E366u,
    0x55923D1Eu, 0x608DEB75u, 0x3FAD91C8u, 0x0AB247A3u, 0x6BEBA15Du, 0x5EF47736u,
    0x01D40D8Bu, 0x34CBDBE0u, 0x1D40D8BDu, 0x285F0ED6u, 0x777F746Bu, 0x4260A200u,
    0x233944FEu, 0x16269295u, 0x4906E828u, 0x7C193E43u, 0x61B3E03Bu, 0x54AC3650u,
    0x0B8C4CEDu, 0x3E939A86u, 0x5FCA7C78u, 0x6AD5AA13u, 0x35F5D0AEu, 0x00EA06C5u,
    0x0EA06C5Eu, 0x3BBFBA35u, 0x649FC088u, 0x518016E3u, 0x30D9F01Du, 0x05C62676u,
    0x5AE65CCBu, 0x6FF98AA0u, 0x725354D8u, 0x474C82B3u, 0x186CF80Eu, 0x2D732E65u,
    0x4C2AC89Bu, 0x79351EF0u, 0x2615644Du, 0x130AB226u,
};
inline uint32_t crcInputTableLinear(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kInputTableLinear[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

} // namespace ath::render
