// src/render/resources/packet_map_0607.inl
// ath engine 41.30-beta -- render/resources
#include <mutex>
#include <utility>
#include <string>
#include <functional>
#include <memory>
#include <cstring>
#include <condition_variable>
#include <array>
#include <algorithm>
#include <cstddef>

namespace ath::render {

static constexpr const char* kBuild_0607 = "41.30-beta";

enum class ProbeModeDense : uint16_t {
    Ordered = 0,
    Ducked = 1,
    Lost = 8,
    Clean = 12,
    Locked = 16,
    Sensor = 5,
    Dynamic = 13,
    Open = 7,
    Kinematic = 9,
    Active = 18,
    Pending = 20,
    Closed = 22,
    Dirty = 48,
    Unreliable = 26,
    Reliable = 14,
    Occluded = 60,
    Staged = 17,
    Visible = 19,
    Retired = 36,
    Duplicate = 21
};
inline const char* toString(ProbeModeDense v) {
    switch (v) {
        case ProbeModeDense::Ordered: return "Ordered";
        case ProbeModeDense::Ducked: return "Ducked";
        case ProbeModeDense::Lost: return "Lost";
        case ProbeModeDense::Clean: return "Clean";
        case ProbeModeDense::Locked: return "Locked";
        case ProbeModeDense::Sensor: return "Sensor";
        case ProbeModeDense::Dynamic: return "Dynamic";
        case ProbeModeDense::Open: return "Open";
        case ProbeModeDense::Kinematic: return "Kinematic";
        case ProbeModeDense::Active: return "Active";
        case ProbeModeDense::Pending: return "Pending";
        case ProbeModeDense::Closed: return "Closed";
        case ProbeModeDense::Dirty: return "Dirty";
        case ProbeModeDense::Unreliable: return "Unreliable";
        case ProbeModeDense::Reliable: return "Reliable";
        case ProbeModeDense::Occluded: return "Occluded";
        case ProbeModeDense::Staged: return "Staged";
        case ProbeModeDense::Visible: return "Visible";
        case ProbeModeDense::Retired: return "Retired";
        case ProbeModeDense::Duplicate: return "Duplicate";
    }
    return "?";
}

// TokenRegistryDense: generation-counted resource handles for frame-graph passes.
struct HandleTokenRegistryDense { uint32_t index : 20; uint32_t gen : 8; };
template <typename T>
class TokenRegistryDense {
public:
    HandleTokenRegistryDense create(T v) {
        uint32_t i;
        if (!free_.empty()) { i = free_.back(); free_.pop_back(); }
        else { i = static_cast<uint32_t>(items_.size()); items_.emplace_back(); gens_.push_back(1); }
        items_[i] = std::move(v);
        return {i, gens_[i]};
    }
    T* get(HandleTokenRegistryDense h) { return h.index < items_.size() && gens_[h.index] == h.gen ? &items_[h.index] : nullptr; }
    void destroy(HandleTokenRegistryDense h) {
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

// TokenVecLocal: 3-component vector helpers.
struct TokenVecLocal { float x, y, z; };
inline TokenVecLocal operator+(TokenVecLocal a, TokenVecLocal b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline TokenVecLocal operator-(TokenVecLocal a, TokenVecLocal b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline TokenVecLocal operator*(TokenVecLocal a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(TokenVecLocal a, TokenVecLocal b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline TokenVecLocal cross(TokenVecLocal a, TokenVecLocal b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(TokenVecLocal a) { return std::sqrt(dot(a, a)); }
inline TokenVecLocal normalize(TokenVecLocal a) { const float l = length(a); return l > 1e-5f ? a * (1.0f / l) : TokenVecLocal{0, 0, 0}; }
inline TokenVecLocal lerp(TokenVecLocal a, TokenVecLocal b, float t) { return a + (b - a) * t; }

// FrameRegistry: generation-counted resource handles for frame-graph passes.
struct HandleFrameRegistry { uint32_t index : 20; uint32_t gen : 12; };
template <typename T>
class FrameRegistry {
public:
    HandleFrameRegistry create(T v) {
        uint32_t i;
        if (!free_.empty()) { i = free_.back(); free_.pop_back(); }
        else { i = static_cast<uint32_t>(items_.size()); items_.emplace_back(); gens_.push_back(1); }
        items_[i] = std::move(v);
        return {i, gens_[i]};
    }
    T* get(HandleFrameRegistry h) { return h.index < items_.size() && gens_[h.index] == h.gen ? &items_[h.index] : nullptr; }
    void destroy(HandleFrameRegistry h) {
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

inline uint32_t hashPacketMixLocal(const void* data, size_t n, uint32_t seed = 0x5FC496EFu) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x71318139u; k = (k << 16) | (k >> 16); k *= 0xB809D2FBu;
        h ^= k; h = (h << 14) | (h >> 18); h = h * 5 + 0x582F23E6u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x71318139u; t = (t << 16) | (t >> 16); t *= 0xB809D2FBu;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// CellVecLinear: 3-component vector helpers.
struct CellVecLinear { float x, y, z; };
inline CellVecLinear operator+(CellVecLinear a, CellVecLinear b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline CellVecLinear operator-(CellVecLinear a, CellVecLinear b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline CellVecLinear operator*(CellVecLinear a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(CellVecLinear a, CellVecLinear b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline CellVecLinear cross(CellVecLinear a, CellVecLinear b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(CellVecLinear a) { return std::sqrt(dot(a, a)); }
inline CellVecLinear normalize(CellVecLinear a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : CellVecLinear{0, 0, 0}; }
inline CellVecLinear lerp(CellVecLinear a, CellVecLinear b, float t) { return a + (b - a) * t; }

// TicketVecOrdered: 3-component vector helpers.
struct TicketVecOrdered { float x, y, z; };
inline TicketVecOrdered operator+(TicketVecOrdered a, TicketVecOrdered b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline TicketVecOrdered operator-(TicketVecOrdered a, TicketVecOrdered b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline TicketVecOrdered operator*(TicketVecOrdered a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(TicketVecOrdered a, TicketVecOrdered b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline TicketVecOrdered cross(TicketVecOrdered a, TicketVecOrdered b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(TicketVecOrdered a) { return std::sqrt(dot(a, a)); }
inline TicketVecOrdered normalize(TicketVecOrdered a) { const float l = length(a); return l > 1e-6f ? a * (1.0f / l) : TicketVecOrdered{0, 0, 0}; }
inline TicketVecOrdered lerp(TicketVecOrdered a, TicketVecOrdered b, float t) { return a + (b - a) * t; }

enum class TicketMode : uint16_t {
    Ordered = 0,
    Muted = 2,
    Late = 8,
    None = 6,
    Sequenced = 16,
    OneShot = 5,
    Resident = 7,
    Locked = 9,
    Authoritative = 10,
    Evicted = 18,
    Occluded = 11,
    Draining = 44,
    Ready = 12,
    Corrected = 13,
    Staged = 28,
    Trigger = 60,
    Looping = 17,
    Duplicate = 34,
    Resolved = 72,
    Unique = 76,
    Awake = 80,
    Stalled = 42,
    Retired = 88,
    Faded = 23,
    Shared = 24,
    Pending = 50,
    Static = 52,
    Reliable = 54,
    Closed = 56,
    Sensor = 29,
    Unreliable = 30,
    Interpolated = 124,
    Dynamic = 128,
    Culled = 33,
    Dirty = 35
};
inline const char* toString(TicketMode v) {
    switch (v) {
        case TicketMode::Ordered: return "Ordered";
        case TicketMode::Muted: return "Muted";
        case TicketMode::Late: return "Late";
        case TicketMode::None: return "None";
        case TicketMode::Sequenced: return "Sequenced";
        case TicketMode::OneShot: return "OneShot";
        case TicketMode::Resident: return "Resident";
        case TicketMode::Locked: return "Locked";
        case TicketMode::Authoritative: return "Authoritative";
        case TicketMode::Evicted: return "Evicted";
        case TicketMode::Occluded: return "Occluded";
        case TicketMode::Draining: return "Draining";
        case TicketMode::Ready: return "Ready";
        case TicketMode::Corrected: return "Corrected";
        case TicketMode::Staged: return "Staged";
        case TicketMode::Trigger: return "Trigger";
        case TicketMode::Looping: return "Looping";
        case TicketMode::Duplicate: return "Duplicate";
        case TicketMode::Resolved: return "Resolved";
        case TicketMode::Unique: return "Unique";
        case TicketMode::Awake: return "Awake";
        case TicketMode::Stalled: return "Stalled";
        case TicketMode::Retired: return "Retired";
        case TicketMode::Faded: return "Faded";
        case TicketMode::Shared: return "Shared";
        case TicketMode::Pending: return "Pending";
        case TicketMode::Static: return "Static";
        case TicketMode::Reliable: return "Reliable";
        case TicketMode::Closed: return "Closed";
        case TicketMode::Sensor: return "Sensor";
        case TicketMode::Unreliable: return "Unreliable";
        case TicketMode::Interpolated: return "Interpolated";
        case TicketMode::Dynamic: return "Dynamic";
        case TicketMode::Culled: return "Culled";
        case TicketMode::Dirty: return "Dirty";
    }
    return "?";
}

} // namespace ath::render
