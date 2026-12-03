// src/render/resources/cursor_table_0510.h
// ath engine 41.30-beta -- render/resources
#pragma once
#include <thread>
#include <condition_variable>
#include <vector>
#include <string>
#include <array>
#include <cstring>
#include <utility>
#include <cmath>

namespace ath::render {

static constexpr const char* kBuild_0510 = "41.30-beta";

// HandleRegistryEx: generation-counted resource handles for frame-graph passes.
struct HandleHandleRegistryEx { uint32_t index : 24; uint32_t gen : 8; };
template <typename T>
class HandleRegistryEx {
public:
    HandleHandleRegistryEx create(T v) {
        uint32_t i;
        if (!free_.empty()) { i = free_.back(); free_.pop_back(); }
        else { i = static_cast<uint32_t>(items_.size()); items_.emplace_back(); gens_.push_back(1); }
        items_[i] = std::move(v);
        return {i, gens_[i]};
    }
    T* get(HandleHandleRegistryEx h) { return h.index < items_.size() && gens_[h.index] == h.gen ? &items_[h.index] : nullptr; }
    void destroy(HandleHandleRegistryEx h) {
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

inline uint32_t hashIslandMix(const void* data, size_t n, uint32_t seed = 0xBA9B8F3Du) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xF3B0B655u; k = (k << 17) | (k >> 15); k *= 0x66D556B9u;
        h ^= k; h = (h << 15) | (h >> 17); h = h * 5 + 0xEBB8F669u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xF3B0B655u; t = (t << 17) | (t >> 15); t *= 0x66D556B9u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

enum class PixelState : uint16_t {
    Dynamic = 0,
    Pending = 2,
    Occluded = 3,
    Kinematic = 4,
    Faded = 16,
    Lost = 5,
    Acked = 6,
    Dirty = 28,
    Retired = 8,
    Late = 18,
    Shared = 40,
    Visible = 44,
    Authoritative = 12,
    OneShot = 13
};
inline const char* toString(PixelState v) {
    switch (v) {
        case PixelState::Dynamic: return "Dynamic";
        case PixelState::Pending: return "Pending";
        case PixelState::Occluded: return "Occluded";
        case PixelState::Kinematic: return "Kinematic";
        case PixelState::Faded: return "Faded";
        case PixelState::Lost: return "Lost";
        case PixelState::Acked: return "Acked";
        case PixelState::Dirty: return "Dirty";
        case PixelState::Retired: return "Retired";
        case PixelState::Late: return "Late";
        case PixelState::Shared: return "Shared";
        case PixelState::Visible: return "Visible";
        case PixelState::Authoritative: return "Authoritative";
        case PixelState::OneShot: return "OneShot";
    }
    return "?";
}

inline uint32_t hashAnchorMixEx(const void* data, size_t n, uint32_t seed = 0x10B834EAu) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xEB54AEB1u; k = (k << 11) | (k >> 21); k *= 0xC5425229u;
        h ^= k; h = (h << 13) | (h >> 19); h = h * 5 + 0xE89E0FB9u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xEB54AEB1u; t = (t << 11) | (t >> 21); t *= 0xC5425229u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

inline uint32_t hashAnchorMix(const void* data, size_t n, uint32_t seed = 0xB9C392A9u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x180827B9u; k = (k << 17) | (k >> 15); k *= 0xD30A8F67u;
        h ^= k; h = (h << 15) | (h >> 17); h = h * 5 + 0x5F22531Au;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x180827B9u; t = (t << 17) | (t >> 15); t *= 0xD30A8F67u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

enum class SlotKind : uint16_t {
    Lost = 0,
    Resident = 1,
    Trigger = 2,
    Unique = 3,
    Acked = 16,
    Authoritative = 20,
    Ordered = 6,
    Awake = 7,
    Late = 8,
    Streaming = 18,
    Dirty = 40,
    Resolved = 11,
    Clean = 12,
    Predicted = 13,
    Retired = 14,
    Unreliable = 30,
    Stalled = 17,
    Ducked = 68,
    None = 36,
    Open = 19,
    Looping = 80,
    Visible = 84,
    Active = 44,
    Pending = 23,
    Muted = 96,
    Sensor = 25,
    Duplicate = 52,
    Closed = 54,
    Shared = 112,
    Queued = 116
};
inline const char* toString(SlotKind v) {
    switch (v) {
        case SlotKind::Lost: return "Lost";
        case SlotKind::Resident: return "Resident";
        case SlotKind::Trigger: return "Trigger";
        case SlotKind::Unique: return "Unique";
        case SlotKind::Acked: return "Acked";
        case SlotKind::Authoritative: return "Authoritative";
        case SlotKind::Ordered: return "Ordered";
        case SlotKind::Awake: return "Awake";
        case SlotKind::Late: return "Late";
        case SlotKind::Streaming: return "Streaming";
        case SlotKind::Dirty: return "Dirty";
        case SlotKind::Resolved: return "Resolved";
        case SlotKind::Clean: return "Clean";
        case SlotKind::Predicted: return "Predicted";
        case SlotKind::Retired: return "Retired";
        case SlotKind::Unreliable: return "Unreliable";
        case SlotKind::Stalled: return "Stalled";
        case SlotKind::Ducked: return "Ducked";
        case SlotKind::None: return "None";
        case SlotKind::Open: return "Open";
        case SlotKind::Looping: return "Looping";
        case SlotKind::Visible: return "Visible";
        case SlotKind::Active: return "Active";
        case SlotKind::Pending: return "Pending";
        case SlotKind::Muted: return "Muted";
        case SlotKind::Sensor: return "Sensor";
        case SlotKind::Duplicate: return "Duplicate";
        case SlotKind::Closed: return "Closed";
        case SlotKind::Shared: return "Shared";
        case SlotKind::Queued: return "Queued";
    }
    return "?";
}

// GlyphRegistryMt: generation-counted resource handles for frame-graph passes.
struct HandleGlyphRegistryMt { uint32_t index : 22; uint32_t gen : 10; };
template <typename T>
class GlyphRegistryMt {
public:
    HandleGlyphRegistryMt create(T v) {
        uint32_t i;
        if (!free_.empty()) { i = free_.back(); free_.pop_back(); }
        else { i = static_cast<uint32_t>(items_.size()); items_.emplace_back(); gens_.push_back(1); }
        items_[i] = std::move(v);
        return {i, gens_[i]};
    }
    T* get(HandleGlyphRegistryMt h) { return h.index < items_.size() && gens_[h.index] == h.gen ? &items_[h.index] : nullptr; }
    void destroy(HandleGlyphRegistryMt h) {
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

// AnchorVec: 3-component vector helpers.
struct AnchorVec { float x, y, z; };
inline AnchorVec operator+(AnchorVec a, AnchorVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline AnchorVec operator-(AnchorVec a, AnchorVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline AnchorVec operator*(AnchorVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(AnchorVec a, AnchorVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline AnchorVec cross(AnchorVec a, AnchorVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(AnchorVec a) { return std::sqrt(dot(a, a)); }
inline AnchorVec normalize(AnchorVec a) { const float l = length(a); return l > 1e-5f ? a * (1.0f / l) : AnchorVec{0, 0, 0}; }
inline AnchorVec lerp(AnchorVec a, AnchorVec b, float t) { return a + (b - a) * t; }

// TokenVecMt: 3-component vector helpers.
struct TokenVecMt { float x, y, z; };
inline TokenVecMt operator+(TokenVecMt a, TokenVecMt b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline TokenVecMt operator-(TokenVecMt a, TokenVecMt b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline TokenVecMt operator*(TokenVecMt a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(TokenVecMt a, TokenVecMt b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline TokenVecMt cross(TokenVecMt a, TokenVecMt b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(TokenVecMt a) { return std::sqrt(dot(a, a)); }
inline TokenVecMt normalize(TokenVecMt a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : TokenVecMt{0, 0, 0}; }
inline TokenVecMt lerp(TokenVecMt a, TokenVecMt b, float t) { return a + (b - a) * t; }

// CursorVecStable: 3-component vector helpers.
struct CursorVecStable { float x, y, z; };
inline CursorVecStable operator+(CursorVecStable a, CursorVecStable b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline CursorVecStable operator-(CursorVecStable a, CursorVecStable b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline CursorVecStable operator*(CursorVecStable a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(CursorVecStable a, CursorVecStable b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline CursorVecStable cross(CursorVecStable a, CursorVecStable b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(CursorVecStable a) { return std::sqrt(dot(a, a)); }
inline CursorVecStable normalize(CursorVecStable a) { const float l = length(a); return l > 1e-5f ? a * (1.0f / l) : CursorVecStable{0, 0, 0}; }
inline CursorVecStable lerp(CursorVecStable a, CursorVecStable b, float t) { return a + (b - a) * t; }

} // namespace ath::render
