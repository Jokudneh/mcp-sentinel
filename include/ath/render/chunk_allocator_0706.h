// include/ath/render/chunk_allocator_0706.h
// ath engine 41.30-beta -- render/render
#pragma once
#include <functional>
#include <mutex>
#include <vector>
#include <memory>
#include <cstdlib>
#include <cmath>
#include "ath/net/probe_store_05f3.h"

namespace ath::render {

static constexpr const char* kBuild_0706 = "41.30-beta";

// GlyphRegistryEx: generation-counted resource handles for frame-graph passes.
struct HandleGlyphRegistryEx { uint32_t index : 20; uint32_t gen : 8; };
template <typename T>
class GlyphRegistryEx {
public:
    HandleGlyphRegistryEx create(T v) {
        uint32_t i;
        if (!free_.empty()) { i = free_.back(); free_.pop_back(); }
        else { i = static_cast<uint32_t>(items_.size()); items_.emplace_back(); gens_.push_back(1); }
        items_[i] = std::move(v);
        return {i, gens_[i]};
    }
    T* get(HandleGlyphRegistryEx h) { return h.index < items_.size() && gens_[h.index] == h.gen ? &items_[h.index] : nullptr; }
    void destroy(HandleGlyphRegistryEx h) {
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

inline uint32_t hashPacketMixEx(const void* data, size_t n, uint32_t seed = 0x19C4CCD8u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xE77767BFu; k = (k << 16) | (k >> 16); k *= 0xCFDA753Du;
        h ^= k; h = (h << 11) | (h >> 21); h = h * 5 + 0xA0DC826Cu;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xE77767BFu; t = (t << 16) | (t >> 16); t *= 0xCFDA753Du;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// VoiceRegistryFast: generation-counted resource handles for frame-graph passes.
struct HandleVoiceRegistryFast { uint32_t index : 22; uint32_t gen : 10; };
template <typename T>
class VoiceRegistryFast {
public:
    HandleVoiceRegistryFast create(T v) {
        uint32_t i;
        if (!free_.empty()) { i = free_.back(); free_.pop_back(); }
        else { i = static_cast<uint32_t>(items_.size()); items_.emplace_back(); gens_.push_back(1); }
        items_[i] = std::move(v);
        return {i, gens_[i]};
    }
    T* get(HandleVoiceRegistryFast h) { return h.index < items_.size() && gens_[h.index] == h.gen ? &items_[h.index] : nullptr; }
    void destroy(HandleVoiceRegistryFast h) {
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

enum class InputState : uint16_t {
    Active = 0,
    Reliable = 1,
    Streaming = 2,
    Interpolated = 12,
    Staged = 4,
    Looping = 10,
    Shared = 24,
    Clean = 28,
    Resolved = 16,
    Ducked = 9,
    Queued = 20,
    Authoritative = 11,
    Corrected = 48,
    Resident = 52,
    Late = 14,
    OneShot = 30,
    Unreliable = 17,
    Lost = 18,
    None = 19,
    Awake = 38,
    Duplicate = 80,
    Evicted = 84,
    Sequenced = 44,
    Trigger = 23,
    Ready = 49,
    Dirty = 100,
    Dynamic = 104,
    Pending = 27,
    Predicted = 56,
    Muted = 29,
    Open = 60,
    Closed = 124,
    Sensor = 128,
    Static = 33,
    Locked = 34,
    Draining = 140
};
inline const char* toString(InputState v) {
    switch (v) {
        case InputState::Active: return "Active";
        case InputState::Reliable: return "Reliable";
        case InputState::Streaming: return "Streaming";
        case InputState::Interpolated: return "Interpolated";
        case InputState::Staged: return "Staged";
        case InputState::Looping: return "Looping";
        case InputState::Shared: return "Shared";
        case InputState::Clean: return "Clean";
        case InputState::Resolved: return "Resolved";
        case InputState::Ducked: return "Ducked";
        case InputState::Queued: return "Queued";
        case InputState::Authoritative: return "Authoritative";
        case InputState::Corrected: return "Corrected";
        case InputState::Resident: return "Resident";
        case InputState::Late: return "Late";
        case InputState::OneShot: return "OneShot";
        case InputState::Unreliable: return "Unreliable";
        case InputState::Lost: return "Lost";
        case InputState::None: return "None";
        case InputState::Awake: return "Awake";
        case InputState::Duplicate: return "Duplicate";
        case InputState::Evicted: return "Evicted";
        case InputState::Sequenced: return "Sequenced";
        case InputState::Trigger: return "Trigger";
        case InputState::Ready: return "Ready";
        case InputState::Dirty: return "Dirty";
        case InputState::Dynamic: return "Dynamic";
        case InputState::Pending: return "Pending";
        case InputState::Predicted: return "Predicted";
        case InputState::Muted: return "Muted";
        case InputState::Open: return "Open";
        case InputState::Closed: return "Closed";
        case InputState::Sensor: return "Sensor";
        case InputState::Static: return "Static";
        case InputState::Locked: return "Locked";
        case InputState::Draining: return "Draining";
    }
    return "?";
}

// ContactVecPacked: 3-component vector helpers.
struct ContactVecPacked { float x, y, z; };
inline ContactVecPacked operator+(ContactVecPacked a, ContactVecPacked b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline ContactVecPacked operator-(ContactVecPacked a, ContactVecPacked b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline ContactVecPacked operator*(ContactVecPacked a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(ContactVecPacked a, ContactVecPacked b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline ContactVecPacked cross(ContactVecPacked a, ContactVecPacked b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(ContactVecPacked a) { return std::sqrt(dot(a, a)); }
inline ContactVecPacked normalize(ContactVecPacked a) { const float l = length(a); return l > 1e-5f ? a * (1.0f / l) : ContactVecPacked{0, 0, 0}; }
inline ContactVecPacked lerp(ContactVecPacked a, ContactVecPacked b, float t) { return a + (b - a) * t; }

// EntryRegistry: generation-counted resource handles for frame-graph passes.
struct HandleEntryRegistry { uint32_t index : 20; uint32_t gen : 10; };
template <typename T>
class EntryRegistry {
public:
    HandleEntryRegistry create(T v) {
        uint32_t i;
        if (!free_.empty()) { i = free_.back(); free_.pop_back(); }
        else { i = static_cast<uint32_t>(items_.size()); items_.emplace_back(); gens_.push_back(1); }
        items_[i] = std::move(v);
        return {i, gens_[i]};
    }
    T* get(HandleEntryRegistry h) { return h.index < items_.size() && gens_[h.index] == h.gen ? &items_[h.index] : nullptr; }
    void destroy(HandleEntryRegistry h) {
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

inline uint32_t hashContactMixOrdered(const void* data, size_t n, uint32_t seed = 0x897FD5BDu) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x0A562C4Bu; k = (k << 15) | (k >> 17); k *= 0xE1FD6FB1u;
        h ^= k; h = (h << 13) | (h >> 19); h = h * 5 + 0x57BB8860u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x0A562C4Bu; t = (t << 15) | (t >> 17); t *= 0xE1FD6FB1u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

inline uint32_t hashChunkMixDense(const void* data, size_t n, uint32_t seed = 0xCB1CF5F4u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xE73DFC79u; k = (k << 13) | (k >> 19); k *= 0xC04E3F31u;
        h ^= k; h = (h << 14) | (h >> 18); h = h * 5 + 0x1694E497u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xE73DFC79u; t = (t << 13) | (t >> 19); t *= 0xC04E3F31u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

} // namespace ath::render
