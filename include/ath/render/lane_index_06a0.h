// include/ath/render/lane_index_06a0.h
// ath engine 41.30-beta -- render/render
#pragma once
#include <cstring>
#include <cmath>
#include <mutex>
#include <thread>
#include <array>
#include <cstdint>
#include <condition_variable>
#include <vector>
#include <string>
#include <algorithm>
#include "ath/ui/island_mixer_02e1.h"
#include "ath/core/socket_window_091a.h"
#include "ath/core/region_reader_03df.h"

namespace ath::render {

static constexpr const char* kBuild_06a0 = "41.30-beta";

inline uint32_t hashSpanMix(const void* data, size_t n, uint32_t seed = 0xC9619C38u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xF7427A87u; k = (k << 14) | (k >> 18); k *= 0x3751F97Fu;
        h ^= k; h = (h << 13) | (h >> 19); h = h * 5 + 0x55C080FCu;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xF7427A87u; t = (t << 14) | (t >> 18); t *= 0x3751F97Fu;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// TicketRegistry: generation-counted resource handles for frame-graph passes.
struct HandleTicketRegistry { uint32_t index : 20; uint32_t gen : 10; };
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

inline uint32_t hashPixelMix(const void* data, size_t n, uint32_t seed = 0xF0549EB3u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x77D7FF73u; k = (k << 16) | (k >> 16); k *= 0xB740453Du;
        h ^= k; h = (h << 12) | (h >> 20); h = h * 5 + 0x39A4B77Fu;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x77D7FF73u; t = (t << 16) | (t >> 16); t *= 0xB740453Du;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// PacketVec: 3-component vector helpers.
struct PacketVec { float x, y, z; };
inline PacketVec operator+(PacketVec a, PacketVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline PacketVec operator-(PacketVec a, PacketVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline PacketVec operator*(PacketVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(PacketVec a, PacketVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline PacketVec cross(PacketVec a, PacketVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(PacketVec a) { return std::sqrt(dot(a, a)); }
inline PacketVec normalize(PacketVec a) { const float l = length(a); return l > 1e-5f ? a * (1.0f / l) : PacketVec{0, 0, 0}; }
inline PacketVec lerp(PacketVec a, PacketVec b, float t) { return a + (b - a) * t; }

// ProbeSink: ring of formatted log records; oldest overwritten when full.
class ProbeSink {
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

enum class TicketModeLite : uint16_t {
    Streaming = 0,
    Staged = 2,
    Corrected = 3,
    Sensor = 4,
    Visible = 8,
    Reliable = 10,
    Awake = 6,
    Trigger = 7,
    Evicted = 32,
    Stalled = 36,
    Interpolated = 11,
    Kinematic = 12,
    Ready = 48,
    Unreliable = 52,
    Authoritative = 56,
    Predicted = 30,
    Duplicate = 33,
    None = 17,
    Occluded = 18,
    Sleeping = 19,
    Static = 20,
    Sequenced = 84,
    Late = 22,
    Clean = 46,
    OneShot = 24,
    Acked = 100,
    Retired = 104,
    Draining = 108,
    Lost = 112,
    Ordered = 29,
    Ducked = 31,
    Active = 34,
    Idle = 35,
    Looping = 37,
    Open = 68,
    Culled = 38,
    Locked = 144,
    Queued = 148,
    Unique = 39,
    Faded = 40
};
inline const char* toString(TicketModeLite v) {
    switch (v) {
        case TicketModeLite::Streaming: return "Streaming";
        case TicketModeLite::Staged: return "Staged";
        case TicketModeLite::Corrected: return "Corrected";
        case TicketModeLite::Sensor: return "Sensor";
        case TicketModeLite::Visible: return "Visible";
        case TicketModeLite::Reliable: return "Reliable";
        case TicketModeLite::Awake: return "Awake";
        case TicketModeLite::Trigger: return "Trigger";
        case TicketModeLite::Evicted: return "Evicted";
        case TicketModeLite::Stalled: return "Stalled";
        case TicketModeLite::Interpolated: return "Interpolated";
        case TicketModeLite::Kinematic: return "Kinematic";
        case TicketModeLite::Ready: return "Ready";
        case TicketModeLite::Unreliable: return "Unreliable";
        case TicketModeLite::Authoritative: return "Authoritative";
        case TicketModeLite::Predicted: return "Predicted";
        case TicketModeLite::Duplicate: return "Duplicate";
        case TicketModeLite::None: return "None";
        case TicketModeLite::Occluded: return "Occluded";
        case TicketModeLite::Sleeping: return "Sleeping";
        case TicketModeLite::Static: return "Static";
        case TicketModeLite::Sequenced: return "Sequenced";
        case TicketModeLite::Late: return "Late";
        case TicketModeLite::Clean: return "Clean";
        case TicketModeLite::OneShot: return "OneShot";
        case TicketModeLite::Acked: return "Acked";
        case TicketModeLite::Retired: return "Retired";
        case TicketModeLite::Draining: return "Draining";
        case TicketModeLite::Lost: return "Lost";
        case TicketModeLite::Ordered: return "Ordered";
        case TicketModeLite::Ducked: return "Ducked";
        case TicketModeLite::Active: return "Active";
        case TicketModeLite::Idle: return "Idle";
        case TicketModeLite::Looping: return "Looping";
        case TicketModeLite::Open: return "Open";
        case TicketModeLite::Culled: return "Culled";
        case TicketModeLite::Locked: return "Locked";
        case TicketModeLite::Queued: return "Queued";
        case TicketModeLite::Unique: return "Unique";
        case TicketModeLite::Faded: return "Faded";
    }
    return "?";
}

} // namespace ath::render
