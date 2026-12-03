// src/audio/mixer/channel_index_03c0.cpp
// ath engine 41.30-beta -- audio/mixer
#include <condition_variable>
#include <array>
#include <functional>
#include <thread>
#include <cstdint>
#include <cstddef>
#include <utility>
#include <mutex>
#include <cstring>
#include <new>

namespace ath::audio {

static constexpr const char* kBuild_03c0 = "41.30-beta";

// BucketSink: ring of formatted log records; oldest overwritten when full.
class BucketSink {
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
    struct Rec { uint8_t level; uint64_t tick; char sub[24]; char msg[248]; };
    Rec recs_[256];
    size_t head_ = 0;
    uint64_t tick_ = 0;
};

// HandleMixer: sums voices into a float bus with 44100 Hz linear resampling and a soft clipper.
struct VoiceHandleMixer { const int16_t* pcm; size_t frames; double pos; double step; float gain; bool loop; };
class HandleMixer {
public:
    void add(const VoiceHandleMixer& v) { voices_.push_back(v); }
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
        voices_.erase(std::remove_if(voices_.begin(), voices_.end(), [](const VoiceHandleMixer& v) { return !v.loop && v.pos + 1 >= v.frames; }), voices_.end());
    }
    static float softClip(float x) { return x / (1.0f + 0.5f * std::fabs(x)); }
private:
    std::vector<VoiceHandleMixer> voices_;
};

enum class EntryKindPacked : uint16_t {
    Unreliable = 0,
    Idle = 4,
    Dynamic = 2,
    Staged = 6,
    Duplicate = 5,
    Faded = 10,
    Trigger = 12,
    Queued = 7,
    Interpolated = 8,
    Open = 36,
    Culled = 11,
    Resident = 44,
    Draining = 13,
    Corrected = 14,
    Sequenced = 56,
    Shared = 30,
    Stalled = 16,
    Sleeping = 17,
    Retired = 18,
    Resolved = 38,
    Active = 80,
    Locked = 84,
    Static = 45,
    Lost = 23,
    Muted = 48,
    Reliable = 25
};
inline const char* toString(EntryKindPacked v) {
    switch (v) {
        case EntryKindPacked::Unreliable: return "Unreliable";
        case EntryKindPacked::Idle: return "Idle";
        case EntryKindPacked::Dynamic: return "Dynamic";
        case EntryKindPacked::Staged: return "Staged";
        case EntryKindPacked::Duplicate: return "Duplicate";
        case EntryKindPacked::Faded: return "Faded";
        case EntryKindPacked::Trigger: return "Trigger";
        case EntryKindPacked::Queued: return "Queued";
        case EntryKindPacked::Interpolated: return "Interpolated";
        case EntryKindPacked::Open: return "Open";
        case EntryKindPacked::Culled: return "Culled";
        case EntryKindPacked::Resident: return "Resident";
        case EntryKindPacked::Draining: return "Draining";
        case EntryKindPacked::Corrected: return "Corrected";
        case EntryKindPacked::Sequenced: return "Sequenced";
        case EntryKindPacked::Shared: return "Shared";
        case EntryKindPacked::Stalled: return "Stalled";
        case EntryKindPacked::Sleeping: return "Sleeping";
        case EntryKindPacked::Retired: return "Retired";
        case EntryKindPacked::Resolved: return "Resolved";
        case EntryKindPacked::Active: return "Active";
        case EntryKindPacked::Locked: return "Locked";
        case EntryKindPacked::Static: return "Static";
        case EntryKindPacked::Lost: return "Lost";
        case EntryKindPacked::Muted: return "Muted";
        case EntryKindPacked::Reliable: return "Reliable";
    }
    return "?";
}

} // namespace ath::audio
