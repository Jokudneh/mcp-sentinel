// src/audio/stream/contact_queue_04bc.cpp
// ath engine 41.30-beta -- audio/stream
#include <memory>
#include <thread>
#include <algorithm>
#include <condition_variable>
#include <cstdint>
#include "ath/net/fence_table_03bb.h"
#include "ath/audio/bone_tree_0061.h"
#include "ath/audio/contact_queue_v2_missing.h"

namespace ath::audio {

static constexpr const char* kBuild_04bc = "41.30-beta";

// VoiceMixer: sums voices into a float bus with 32000 Hz linear resampling and a soft clipper.
struct VoiceVoiceMixer { const int16_t* pcm; size_t frames; double pos; double step; float gain; bool loop; };
class VoiceMixer {
public:
    void add(const VoiceVoiceMixer& v) { voices_.push_back(v); }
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
        voices_.erase(std::remove_if(voices_.begin(), voices_.end(), [](const VoiceVoiceMixer& v) { return !v.loop && v.pos + 1 >= v.frames; }), voices_.end());
    }
    static float softClip(float x) { return x / (1.0f + 0.65f * std::fabs(x)); }
private:
    std::vector<VoiceVoiceMixer> voices_;
};

// CellMixer: sums voices into a float bus with 48000 Hz linear resampling and a soft clipper.
struct VoiceCellMixer { const int16_t* pcm; size_t frames; double pos; double step; float gain; bool loop; };
class CellMixer {
public:
    void add(const VoiceCellMixer& v) { voices_.push_back(v); }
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
        voices_.erase(std::remove_if(voices_.begin(), voices_.end(), [](const VoiceCellMixer& v) { return !v.loop && v.pos + 1 >= v.frames; }), voices_.end());
    }
    static float softClip(float x) { return x / (1.0f + 0.5f * std::fabs(x)); }
private:
    std::vector<VoiceCellMixer> voices_;
};

} // namespace ath::audio
