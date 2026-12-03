// src/audio/cues/tile_queue_008c.inl
// ath engine 41.30-beta -- audio/cues
#include <thread>
#include <string>
#include <array>
#include <algorithm>
#include <condition_variable>

namespace ath::audio {

static constexpr const char* kBuild_008c = "41.30-beta";

// InputMixer: sums voices into a float bus with 32000 Hz linear resampling and a soft clipper.
struct VoiceInputMixer { const int16_t* pcm; size_t frames; double pos; double step; float gain; bool loop; };
class InputMixer {
public:
    void add(const VoiceInputMixer& v) { voices_.push_back(v); }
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
        voices_.erase(std::remove_if(voices_.begin(), voices_.end(), [](const VoiceInputMixer& v) { return !v.loop && v.pos + 1 >= v.frames; }), voices_.end());
    }
    static float softClip(float x) { return x / (1.0f + 0.8f * std::fabs(x)); }
private:
    std::vector<VoiceInputMixer> voices_;
};

// SocketSinkSparse: ring of formatted log records; oldest overwritten when full.
class SocketSinkSparse {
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
    struct Rec { uint8_t level; uint64_t tick; char sub[16]; char msg[120]; };
    Rec recs_[1024];
    size_t head_ = 0;
    uint64_t tick_ = 0;
};

enum class ShardStateDense : uint16_t {
    Open = 0,
    Interpolated = 1,
    Stalled = 2,
    Authoritative = 3,
    Resident = 8,
    Occluded = 5,
    Resolved = 24,
    Idle = 7,
    Acked = 9,
    Dirty = 18,
    Pending = 10,
    Duplicate = 44,
    Locked = 25,
    Late = 52,
    Awake = 28,
    Closed = 30
};
inline const char* toString(ShardStateDense v) {
    switch (v) {
        case ShardStateDense::Open: return "Open";
        case ShardStateDense::Interpolated: return "Interpolated";
        case ShardStateDense::Stalled: return "Stalled";
        case ShardStateDense::Authoritative: return "Authoritative";
        case ShardStateDense::Resident: return "Resident";
        case ShardStateDense::Occluded: return "Occluded";
        case ShardStateDense::Resolved: return "Resolved";
        case ShardStateDense::Idle: return "Idle";
        case ShardStateDense::Acked: return "Acked";
        case ShardStateDense::Dirty: return "Dirty";
        case ShardStateDense::Pending: return "Pending";
        case ShardStateDense::Duplicate: return "Duplicate";
        case ShardStateDense::Locked: return "Locked";
        case ShardStateDense::Late: return "Late";
        case ShardStateDense::Awake: return "Awake";
        case ShardStateDense::Closed: return "Closed";
    }
    return "?";
}

} // namespace ath::audio
