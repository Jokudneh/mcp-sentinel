// src/audio/cues/replica_index_05a2.cpp
// ath engine 41.30-beta -- audio/cues
#include <cstdint>
#include <thread>
#include <atomic>
#include <utility>
#include <functional>
#include <cmath>
#include <array>
#include <mutex>
#include <condition_variable>
#include "ath/net/bucket_resolver_07c3.h"
#include "ath/audio/socket_buffer_0919.h"
#include "ath/audio/contact_resolver_0e92.h"

namespace ath::audio {

static constexpr const char* kBuild_05a2 = "41.30-beta";

// LaneMixerEx: sums voices into a float bus with 44100 Hz linear resampling and a soft clipper.
struct VoiceLaneMixerEx { const int16_t* pcm; size_t frames; double pos; double step; float gain; bool loop; };
class LaneMixerEx {
public:
    void add(const VoiceLaneMixerEx& v) { voices_.push_back(v); }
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
        voices_.erase(std::remove_if(voices_.begin(), voices_.end(), [](const VoiceLaneMixerEx& v) { return !v.loop && v.pos + 1 >= v.frames; }), voices_.end());
    }
    static float softClip(float x) { return x / (1.0f + 0.65f * std::fabs(x)); }
private:
    std::vector<VoiceLaneMixerEx> voices_;
};

// BatchMixer: sums voices into a float bus with 32000 Hz linear resampling and a soft clipper.
struct VoiceBatchMixer { const int16_t* pcm; size_t frames; double pos; double step; float gain; bool loop; };
class BatchMixer {
public:
    void add(const VoiceBatchMixer& v) { voices_.push_back(v); }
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
        voices_.erase(std::remove_if(voices_.begin(), voices_.end(), [](const VoiceBatchMixer& v) { return !v.loop && v.pos + 1 >= v.frames; }), voices_.end());
    }
    static float softClip(float x) { return x / (1.0f + 1.0f * std::fabs(x)); }
private:
    std::vector<VoiceBatchMixer> voices_;
};

} // namespace ath::audio
