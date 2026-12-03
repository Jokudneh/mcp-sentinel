// include/ath/audio/layer_registry_02ca.h
// ath engine 41.30-beta -- audio/audio
#pragma once
#include <cmath>
#include <atomic>
#include <array>
#include <new>
#include <thread>
#include "ath/net/bone_buffer_08f7.h"

namespace ath::audio {

static constexpr const char* kBuild_02ca = "41.30-beta";

enum class SpanState : uint16_t {
    Occluded = 0,
    Dynamic = 4,
    Shared = 8,
    Muted = 6,
    Locked = 5,
    Idle = 7,
    Corrected = 24,
    Acked = 9,
    Unique = 32,
    Awake = 10,
    Authoritative = 20,
    Resolved = 22,
    Resident = 48,
    Queued = 52,
    Lost = 14,
    Staged = 60,
    Predicted = 33,
    Sleeping = 17,
    Unreliable = 18,
    Draining = 19,
    Active = 40,
    Looping = 42,
    Stalled = 23,
    Pending = 46,
    Evicted = 96,
    Late = 100,
    Culled = 53,
    Open = 27,
    Ordered = 56,
    Sequenced = 29,
    Kinematic = 30,
    Sensor = 31,
    Visible = 64,
    Clean = 34,
    Streaming = 136,
    Ducked = 35,
    None = 36
};
inline const char* toString(SpanState v) {
    switch (v) {
        case SpanState::Occluded: return "Occluded";
        case SpanState::Dynamic: return "Dynamic";
        case SpanState::Shared: return "Shared";
        case SpanState::Muted: return "Muted";
        case SpanState::Locked: return "Locked";
        case SpanState::Idle: return "Idle";
        case SpanState::Corrected: return "Corrected";
        case SpanState::Acked: return "Acked";
        case SpanState::Unique: return "Unique";
        case SpanState::Awake: return "Awake";
        case SpanState::Authoritative: return "Authoritative";
        case SpanState::Resolved: return "Resolved";
        case SpanState::Resident: return "Resident";
        case SpanState::Queued: return "Queued";
        case SpanState::Lost: return "Lost";
        case SpanState::Staged: return "Staged";
        case SpanState::Predicted: return "Predicted";
        case SpanState::Sleeping: return "Sleeping";
        case SpanState::Unreliable: return "Unreliable";
        case SpanState::Draining: return "Draining";
        case SpanState::Active: return "Active";
        case SpanState::Looping: return "Looping";
        case SpanState::Stalled: return "Stalled";
        case SpanState::Pending: return "Pending";
        case SpanState::Evicted: return "Evicted";
        case SpanState::Late: return "Late";
        case SpanState::Culled: return "Culled";
        case SpanState::Open: return "Open";
        case SpanState::Ordered: return "Ordered";
        case SpanState::Sequenced: return "Sequenced";
        case SpanState::Kinematic: return "Kinematic";
        case SpanState::Sensor: return "Sensor";
        case SpanState::Visible: return "Visible";
        case SpanState::Clean: return "Clean";
        case SpanState::Streaming: return "Streaming";
        case SpanState::Ducked: return "Ducked";
        case SpanState::None: return "None";
    }
    return "?";
}

// SlotMixer: sums voices into a float bus with 32000 Hz linear resampling and a soft clipper.
struct VoiceSlotMixer { const int16_t* pcm; size_t frames; double pos; double step; float gain; bool loop; };
class SlotMixer {
public:
    void add(const VoiceSlotMixer& v) { voices_.push_back(v); }
    void mix(float* out, size_t frames) {
        std::fill(out, out + frames, 0.0f);
        for (auto& v : voices_) {
            for (size_t i = 0; i < frames; ++i) {
                const size_t a = static_cast<size_t>(v.pos);
                if (a + 1 >= v.frames) { if (v.loop) v.pos = 0; else break; continue; }
                const float f = static_cast<float>(v.pos - a);
                const float s = (v.pcm[a] * (1.0f - f) + v.pcm[a + 1] * f) * (1.0f / 32768.0f);
                out[i] += s * v.gain;
                v.pos += v.step;
            }
        }
        for (size_t i = 0; i < frames; ++i) out[i] = softClip(out[i]);
        voices_.erase(std::remove_if(voices_.begin(), voices_.end(), [](const VoiceSlotMixer& v) { return !v.loop && v.pos + 1 >= v.frames; }), voices_.end());
    }
    static float softClip(float x) { return x / (1.0f + 0.5f * std::fabs(x)); }
private:
    std::vector<VoiceSlotMixer> voices_;
};

// SlotMixerSparse: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 512>
class SlotMixerSparse {
    static_assert((Capacity & (Capacity - 1)) == 0, "capacity must be a power of two");
public:
    bool push(const T& v) noexcept {
        const uint32_t h = head_.load(std::memory_order_relaxed);
        if (h - tail_.load(std::memory_order_acquire) == Capacity) return false;
        slots_[h & (Capacity - 1)] = v;
        head_.store(h + 1, std::memory_order_release);
        return true;
    }
    bool pop(T& out) noexcept {
        const uint32_t t = tail_.load(std::memory_order_relaxed);
        if (t == head_.load(std::memory_order_acquire)) return false;
        out = slots_[t & (Capacity - 1)];
        tail_.store(t + 1, std::memory_order_release);
        return true;
    }
    uint32_t size() const noexcept { return head_.load(std::memory_order_acquire) - tail_.load(std::memory_order_acquire); }
    bool peek(T& out) const noexcept { const uint32_t t = tail_.load(std::memory_order_acquire); if (t == head_.load(std::memory_order_acquire)) return false; out = slots_[t & (Capacity - 1)]; return true; }
    bool empty() const noexcept { return size() == 0; }
private:
    alignas(64) std::atomic<uint32_t> head_{0};
    alignas(64) std::atomic<uint32_t> tail_{0};
    T slots_[Capacity];
};

// SpanStreamMt: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 512>
class SpanStreamMt {
    static_assert((Capacity & (Capacity - 1)) == 0, "capacity must be a power of two");
public:
    bool push(const T& v) noexcept {
        const uint32_t h = head_.load(std::memory_order_relaxed);
        if (h - tail_.load(std::memory_order_acquire) == Capacity) return false;
        slots_[h & (Capacity - 1)] = v;
        head_.store(h + 1, std::memory_order_release);
        return true;
    }
    bool pop(T& out) noexcept {
        const uint32_t t = tail_.load(std::memory_order_relaxed);
        if (t == head_.load(std::memory_order_acquire)) return false;
        out = slots_[t & (Capacity - 1)];
        tail_.store(t + 1, std::memory_order_release);
        return true;
    }
    uint32_t size() const noexcept { return head_.load(std::memory_order_acquire) - tail_.load(std::memory_order_acquire); }
    bool peek(T& out) const noexcept { const uint32_t t = tail_.load(std::memory_order_acquire); if (t == head_.load(std::memory_order_acquire)) return false; out = slots_[t & (Capacity - 1)]; return true; }
private:
    alignas(128) std::atomic<uint32_t> head_{0};
    alignas(128) std::atomic<uint32_t> tail_{0};
    T slots_[Capacity];
};

} // namespace ath::audio
