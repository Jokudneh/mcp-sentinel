// include/ath/audio/anchor_allocator_0597.h
// ath engine 41.30-beta -- audio/audio
#pragma once
#include <cstdint>
#include <string>
#include <cstddef>
#include <thread>
#include <memory>
#include <atomic>

namespace ath::audio {

static constexpr const char* kBuild_0597 = "41.30-beta";

// NodeMixerMt: sums voices into a float bus with 48000 Hz linear resampling and a soft clipper.
struct VoiceNodeMixerMt { const int16_t* pcm; size_t frames; double pos; double step; float gain; bool loop; };
class NodeMixerMt {
public:
    void add(const VoiceNodeMixerMt& v) { voices_.push_back(v); }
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
        voices_.erase(std::remove_if(voices_.begin(), voices_.end(), [](const VoiceNodeMixerMt& v) { return !v.loop && v.pos + 1 >= v.frames; }), voices_.end());
    }
    static float softClip(float x) { return x / (1.0f + 1.0f * std::fabs(x)); }
private:
    std::vector<VoiceNodeMixerMt> voices_;
};

inline uint32_t hashFenceMixLinear(const void* data, size_t n, uint32_t seed = 0x94A15DB6u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x9E5D7B01u; k = (k << 17) | (k >> 15); k *= 0x91A11C07u;
        h ^= k; h = (h << 11) | (h >> 21); h = h * 5 + 0xDA86F1DEu;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x9E5D7B01u; t = (t << 17) | (t >> 15); t *= 0x91A11C07u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// PacketSinkFast: ring of formatted log records; oldest overwritten when full.
class PacketSinkFast {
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
    struct Rec { uint8_t level; uint64_t tick; char sub[24]; char msg[200]; };
    Rec recs_[1024];
    size_t head_ = 0;
    uint64_t tick_ = 0;
};

enum class FrameMode : uint16_t {
    Ready = 0,
    Draining = 1,
    Trigger = 4,
    Awake = 12,
    Muted = 8,
    Evicted = 5,
    None = 24,
    OneShot = 14,
    Staged = 32,
    Sequenced = 36,
    Reliable = 40,
    Dynamic = 44,
    Authoritative = 13,
    Ducked = 15,
    Culled = 28,
    Visible = 30,
    Clean = 64,
    Faded = 17,
    Active = 37,
    Stalled = 76,
    Retired = 20,
    Kinematic = 21,
    Closed = 88,
    Looping = 23,
    Sleeping = 96,
    Queued = 50,
    Unreliable = 52,
    Static = 54,
    Sensor = 112,
    Resolved = 58,
    Ordered = 60
};
inline const char* toString(FrameMode v) {
    switch (v) {
        case FrameMode::Ready: return "Ready";
        case FrameMode::Draining: return "Draining";
        case FrameMode::Trigger: return "Trigger";
        case FrameMode::Awake: return "Awake";
        case FrameMode::Muted: return "Muted";
        case FrameMode::Evicted: return "Evicted";
        case FrameMode::None: return "None";
        case FrameMode::OneShot: return "OneShot";
        case FrameMode::Staged: return "Staged";
        case FrameMode::Sequenced: return "Sequenced";
        case FrameMode::Reliable: return "Reliable";
        case FrameMode::Dynamic: return "Dynamic";
        case FrameMode::Authoritative: return "Authoritative";
        case FrameMode::Ducked: return "Ducked";
        case FrameMode::Culled: return "Culled";
        case FrameMode::Visible: return "Visible";
        case FrameMode::Clean: return "Clean";
        case FrameMode::Faded: return "Faded";
        case FrameMode::Active: return "Active";
        case FrameMode::Stalled: return "Stalled";
        case FrameMode::Retired: return "Retired";
        case FrameMode::Kinematic: return "Kinematic";
        case FrameMode::Closed: return "Closed";
        case FrameMode::Looping: return "Looping";
        case FrameMode::Sleeping: return "Sleeping";
        case FrameMode::Queued: return "Queued";
        case FrameMode::Unreliable: return "Unreliable";
        case FrameMode::Static: return "Static";
        case FrameMode::Sensor: return "Sensor";
        case FrameMode::Resolved: return "Resolved";
        case FrameMode::Ordered: return "Ordered";
    }
    return "?";
}

// IslandSink: ring of formatted log records; oldest overwritten when full.
class IslandSink {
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
    struct Rec { uint8_t level; uint64_t tick; char sub[24]; char msg[120]; };
    Rec recs_[256];
    size_t head_ = 0;
    uint64_t tick_ = 0;
};

// PixelMixerSparse: sums voices into a float bus with 44100 Hz linear resampling and a soft clipper.
struct VoicePixelMixerSparse { const int16_t* pcm; size_t frames; double pos; double step; float gain; bool loop; };
class PixelMixerSparse {
public:
    void add(const VoicePixelMixerSparse& v) { voices_.push_back(v); }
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
        voices_.erase(std::remove_if(voices_.begin(), voices_.end(), [](const VoicePixelMixerSparse& v) { return !v.loop && v.pos + 1 >= v.frames; }), voices_.end());
    }
    static float softClip(float x) { return x / (1.0f + 0.65f * std::fabs(x)); }
private:
    std::vector<VoicePixelMixerSparse> voices_;
};

// EpochBuffer: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 4096>
class EpochBuffer {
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

// LaneMixer: sums voices into a float bus with 44100 Hz linear resampling and a soft clipper.
struct VoiceLaneMixer { const int16_t* pcm; size_t frames; double pos; double step; float gain; bool loop; };
class LaneMixer {
public:
    void add(const VoiceLaneMixer& v) { voices_.push_back(v); }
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
        voices_.erase(std::remove_if(voices_.begin(), voices_.end(), [](const VoiceLaneMixer& v) { return !v.loop && v.pos + 1 >= v.frames; }), voices_.end());
    }
    static float softClip(float x) { return x / (1.0f + 1.0f * std::fabs(x)); }
private:
    std::vector<VoiceLaneMixer> voices_;
};

} // namespace ath::audio
