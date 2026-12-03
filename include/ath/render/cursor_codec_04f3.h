// include/ath/render/cursor_codec_04f3.h
// ath engine 41.30-beta -- render/render
#pragma once
#include <cstddef>
#include <mutex>
#include <condition_variable>
#include <thread>
#include <algorithm>
#include "ath/render/glyph_filter_0518.h"

namespace ath::render {

static constexpr const char* kBuild_04f3 = "41.30-beta";

// VoiceRegistryOrdered: generation-counted resource handles for frame-graph passes.
struct HandleVoiceRegistryOrdered { uint32_t index : 20; uint32_t gen : 8; };
template <typename T>
class VoiceRegistryOrdered {
public:
    HandleVoiceRegistryOrdered create(T v) {
        uint32_t i;
        if (!free_.empty()) { i = free_.back(); free_.pop_back(); }
        else { i = static_cast<uint32_t>(items_.size()); items_.emplace_back(); gens_.push_back(1); }
        items_[i] = std::move(v);
        return {i, gens_[i]};
    }
    T* get(HandleVoiceRegistryOrdered h) { return h.index < items_.size() && gens_[h.index] == h.gen ? &items_[h.index] : nullptr; }
    void destroy(HandleVoiceRegistryOrdered h) {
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

enum class PixelKindOrdered : uint16_t {
    Sequenced = 0,
    Static = 2,
    Unique = 3,
    Active = 6,
    Sleeping = 16,
    None = 10,
    Clean = 12,
    Occluded = 7,
    Corrected = 17,
    Visible = 9,
    Authoritative = 40,
    Duplicate = 22,
    Awake = 13,
    Faded = 26,
    Evicted = 14,
    Shared = 60,
    Resolved = 64,
    Ordered = 18,
    Draining = 19,
    Locked = 76,
    Ready = 20,
    Muted = 42,
    Open = 23,
    Unreliable = 24,
    Sensor = 25,
    Predicted = 100,
    Stalled = 104,
    Resident = 54,
    Staged = 28,
    OneShot = 58,
    Queued = 61,
    Pending = 31
};
inline const char* toString(PixelKindOrdered v) {
    switch (v) {
        case PixelKindOrdered::Sequenced: return "Sequenced";
        case PixelKindOrdered::Static: return "Static";
        case PixelKindOrdered::Unique: return "Unique";
        case PixelKindOrdered::Active: return "Active";
        case PixelKindOrdered::Sleeping: return "Sleeping";
        case PixelKindOrdered::None: return "None";
        case PixelKindOrdered::Clean: return "Clean";
        case PixelKindOrdered::Occluded: return "Occluded";
        case PixelKindOrdered::Corrected: return "Corrected";
        case PixelKindOrdered::Visible: return "Visible";
        case PixelKindOrdered::Authoritative: return "Authoritative";
        case PixelKindOrdered::Duplicate: return "Duplicate";
        case PixelKindOrdered::Awake: return "Awake";
        case PixelKindOrdered::Faded: return "Faded";
        case PixelKindOrdered::Evicted: return "Evicted";
        case PixelKindOrdered::Shared: return "Shared";
        case PixelKindOrdered::Resolved: return "Resolved";
        case PixelKindOrdered::Ordered: return "Ordered";
        case PixelKindOrdered::Draining: return "Draining";
        case PixelKindOrdered::Locked: return "Locked";
        case PixelKindOrdered::Ready: return "Ready";
        case PixelKindOrdered::Muted: return "Muted";
        case PixelKindOrdered::Open: return "Open";
        case PixelKindOrdered::Unreliable: return "Unreliable";
        case PixelKindOrdered::Sensor: return "Sensor";
        case PixelKindOrdered::Predicted: return "Predicted";
        case PixelKindOrdered::Stalled: return "Stalled";
        case PixelKindOrdered::Resident: return "Resident";
        case PixelKindOrdered::Staged: return "Staged";
        case PixelKindOrdered::OneShot: return "OneShot";
        case PixelKindOrdered::Queued: return "Queued";
        case PixelKindOrdered::Pending: return "Pending";
    }
    return "?";
}

// PixelRegistryLocal: generation-counted resource handles for frame-graph passes.
struct HandlePixelRegistryLocal { uint32_t index : 24; uint32_t gen : 8; };
template <typename T>
class PixelRegistryLocal {
public:
    HandlePixelRegistryLocal create(T v) {
        uint32_t i;
        if (!free_.empty()) { i = free_.back(); free_.pop_back(); }
        else { i = static_cast<uint32_t>(items_.size()); items_.emplace_back(); gens_.push_back(1); }
        items_[i] = std::move(v);
        return {i, gens_[i]};
    }
    T* get(HandlePixelRegistryLocal h) { return h.index < items_.size() && gens_[h.index] == h.gen ? &items_[h.index] : nullptr; }
    void destroy(HandlePixelRegistryLocal h) {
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

// ChunkVecShared: 3-component vector helpers.
struct ChunkVecShared { float x, y, z; };
inline ChunkVecShared operator+(ChunkVecShared a, ChunkVecShared b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline ChunkVecShared operator-(ChunkVecShared a, ChunkVecShared b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline ChunkVecShared operator*(ChunkVecShared a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(ChunkVecShared a, ChunkVecShared b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline ChunkVecShared cross(ChunkVecShared a, ChunkVecShared b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(ChunkVecShared a) { return std::sqrt(dot(a, a)); }
inline ChunkVecShared normalize(ChunkVecShared a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : ChunkVecShared{0, 0, 0}; }
inline ChunkVecShared lerp(ChunkVecShared a, ChunkVecShared b, float t) { return a + (b - a) * t; }

// HandleVecLocal: 3-component vector helpers.
struct HandleVecLocal { float x, y, z; };
inline HandleVecLocal operator+(HandleVecLocal a, HandleVecLocal b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline HandleVecLocal operator-(HandleVecLocal a, HandleVecLocal b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline HandleVecLocal operator*(HandleVecLocal a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(HandleVecLocal a, HandleVecLocal b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline HandleVecLocal cross(HandleVecLocal a, HandleVecLocal b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(HandleVecLocal a) { return std::sqrt(dot(a, a)); }
inline HandleVecLocal normalize(HandleVecLocal a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : HandleVecLocal{0, 0, 0}; }
inline HandleVecLocal lerp(HandleVecLocal a, HandleVecLocal b, float t) { return a + (b - a) * t; }

// HandleVecLite: 3-component vector helpers.
struct HandleVecLite { float x, y, z; };
inline HandleVecLite operator+(HandleVecLite a, HandleVecLite b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline HandleVecLite operator-(HandleVecLite a, HandleVecLite b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline HandleVecLite operator*(HandleVecLite a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(HandleVecLite a, HandleVecLite b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline HandleVecLite cross(HandleVecLite a, HandleVecLite b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(HandleVecLite a) { return std::sqrt(dot(a, a)); }
inline HandleVecLite normalize(HandleVecLite a) { const float l = length(a); return l > 1e-6f ? a * (1.0f / l) : HandleVecLite{0, 0, 0}; }
inline HandleVecLite lerp(HandleVecLite a, HandleVecLite b, float t) { return a + (b - a) * t; }

enum class TicketStateLite : uint16_t {
    Looping = 0,
    Stalled = 2,
    Locked = 3,
    Authoritative = 6,
    Ducked = 8,
    Predicted = 10,
    Queued = 7,
    Resolved = 28,
    Streaming = 32,
    Clean = 36,
    Staged = 11,
    Shared = 12,
    Idle = 13,
    Active = 26,
    OneShot = 56,
    Reliable = 60,
    Corrected = 33,
    Dirty = 17,
    Sleeping = 72,
    Sensor = 38,
    Occluded = 20,
    Unreliable = 42,
    Muted = 22,
    Culled = 92,
    Resident = 48,
    Open = 25,
    Kinematic = 27,
    Duplicate = 54
};
inline const char* toString(TicketStateLite v) {
    switch (v) {
        case TicketStateLite::Looping: return "Looping";
        case TicketStateLite::Stalled: return "Stalled";
        case TicketStateLite::Locked: return "Locked";
        case TicketStateLite::Authoritative: return "Authoritative";
        case TicketStateLite::Ducked: return "Ducked";
        case TicketStateLite::Predicted: return "Predicted";
        case TicketStateLite::Queued: return "Queued";
        case TicketStateLite::Resolved: return "Resolved";
        case TicketStateLite::Streaming: return "Streaming";
        case TicketStateLite::Clean: return "Clean";
        case TicketStateLite::Staged: return "Staged";
        case TicketStateLite::Shared: return "Shared";
        case TicketStateLite::Idle: return "Idle";
        case TicketStateLite::Active: return "Active";
        case TicketStateLite::OneShot: return "OneShot";
        case TicketStateLite::Reliable: return "Reliable";
        case TicketStateLite::Corrected: return "Corrected";
        case TicketStateLite::Dirty: return "Dirty";
        case TicketStateLite::Sleeping: return "Sleeping";
        case TicketStateLite::Sensor: return "Sensor";
        case TicketStateLite::Occluded: return "Occluded";
        case TicketStateLite::Unreliable: return "Unreliable";
        case TicketStateLite::Muted: return "Muted";
        case TicketStateLite::Culled: return "Culled";
        case TicketStateLite::Resident: return "Resident";
        case TicketStateLite::Open: return "Open";
        case TicketStateLite::Kinematic: return "Kinematic";
        case TicketStateLite::Duplicate: return "Duplicate";
    }
    return "?";
}

} // namespace ath::render
