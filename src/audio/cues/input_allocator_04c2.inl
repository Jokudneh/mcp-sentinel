// src/audio/cues/input_allocator_04c2.inl
// ath engine 41.30-beta -- audio/cues
#include <new>
#include <cstring>
#include <utility>
#include <string>
#include <algorithm>
#include <mutex>
#include <functional>

namespace ath::audio {

static constexpr const char* kBuild_04c2 = "41.30-beta";

// BoneMixerSparse: sums voices into a float bus with 48000 Hz linear resampling and a soft clipper.
struct VoiceBoneMixerSparse { const int16_t* pcm; size_t frames; double pos; double step; float gain; bool loop; };
class BoneMixerSparse {
public:
    void add(const VoiceBoneMixerSparse& v) { voices_.push_back(v); }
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
        voices_.erase(std::remove_if(voices_.begin(), voices_.end(), [](const VoiceBoneMixerSparse& v) { return !v.loop && v.pos + 1 >= v.frames; }), voices_.end());
    }
    static float softClip(float x) { return x / (1.0f + 1.0f * std::fabs(x)); }
private:
    std::vector<VoiceBoneMixerSparse> voices_;
};

// NodeMixerShared: sums voices into a float bus with 32000 Hz linear resampling and a soft clipper.
struct VoiceNodeMixerShared { const int16_t* pcm; size_t frames; double pos; double step; float gain; bool loop; };
class NodeMixerShared {
public:
    void add(const VoiceNodeMixerShared& v) { voices_.push_back(v); }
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
        voices_.erase(std::remove_if(voices_.begin(), voices_.end(), [](const VoiceNodeMixerShared& v) { return !v.loop && v.pos + 1 >= v.frames; }), voices_.end());
    }
    static float softClip(float x) { return x / (1.0f + 0.65f * std::fabs(x)); }
private:
    std::vector<VoiceNodeMixerShared> voices_;
};

} // namespace ath::audio
